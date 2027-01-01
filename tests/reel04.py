"""Exercise the OSC4 compiler, independent wire checks and cartridge validator.

Run after make cinema build/capture. The mGBA child changes only the keys and
uses its synthetic SRAM fixture. Each temporary ROM lives in build and is
discarded when its test ends. No exposure stronger than Preview is required.
"""
import copy
from fractions import Fraction as F
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import cinema

MIB = 1 << 20
PROOFS = 0xd0000
BANK = 0xe0000
POSE = struct.Struct('<hhhhHHBBBB')
DOC = {
    'title': 'Test reel', 'fps': [60, 1], 'duration': 2, 'seed': 4217,
    'markers': [[1, 'Midway']], 'sections': [[0, 'Start']],
    'beats': {'origin': 0, 'meter': 4, 'bpm': [120, 1]},
    'buttons': [[0, '+1/60', 'RIGHT+L']],
    'builders': [['1/4', 'Span'], ['3/2', 'Hamlet']],
    'phase': [[0, 100], [2, 132]],
    'shots': [
        {'at': 0, 'name': 'Wrap', 'keys': [
            [0, [1020, 20, 1030], {'yaw': 1020, 'pitch': -20}, 2, 4, 100, -3],
            [1, [1030, 20, 1030], {'yaw': 4, 'pitch': 40}, 30, 0, 240, 3]]},
        {'at': '+1', 'name': 'Cut', 'orbit': {
            'centre': [1030, 10, 1040], 'degrees': [0, 180],
            'radius': [4, 6], 'height': [10, 12]}}
    ]
}


def u32(data, pos):
    return int.from_bytes(data[pos:pos + 4], 'little')


def digest(data):
    # Independent word-by-word implementation, also used to make a valid
    # checksum after changing a semantic field in the test ROM.
    assert len(data) % 4 == 0
    h = 2166136261
    for p in range(0, len(data), 4):
        h = (h ^ u32(data, p)) * 16777619 % (1 << 32)
    return h


def pose(data, i):
    return POSE.unpack_from(data, 1024 + i * 16)


def author_tests():
    buf, meta = cinema.author(DOC)
    assert (meta['frames'], meta['ticks']) == (120, 120)
    assert meta['beat_frames'] == [0, 30, 60, 90]
    assert meta['shots'][1] == {'first': 60, 'name': 'Cut'}
    assert pose(buf, 0) == (-2560, 5120, -2560, -20, 1020, 1, 2, 4, 100, 0)
    assert pose(buf, 30) == (-1280, 5120, -2560, 10, 0, 31, 16, 2, 170, 3)
    assert pose(buf, 60)[:6] == (0, 2560, 1024, 0, 512, 61)
    assert pose(buf, 90)[:6] == (1280, 2816, 0, -29, 768, 91)
    assert pose(buf, 15)[0] == -2160  # 3u^2 - 2u^3 at u = 1/4
    cues = list(struct.iter_unpack('<HH', buf[1024 + 16 * 120:]))
    assert [(i, k) for i, (k, _) in enumerate(cues) if k] == [(0, 528), (15, 1024), (90, 2048)]
    assert [cues[i][1] for i in (0, 60, 105)] == [100 * 512, 116 * 512, 0]
    assert cinema.author(DOC) == (buf, meta)
    # Retiming accepts beat origins expressed on the unscaled timeline.
    # Beats rounding to the first out-of-range frame are excluded.
    for offset, expected in [('3/2', [45]), ('199/100', [])]:
        _, timing = cinema.author(dict(DOC, beats=dict(DOC['beats'], origin=offset)), F(1, 2))
        assert timing['beat_frames'] == expected
    for rate in (F(24000, 1001), F(12), F(120)):
        for scale in (F(1, 2), F(1), F(3, 2)):
            data, timing = cinema.author(dict(DOC, fps=[rate.numerator, rate.denominator]), scale)
            count = math.ceil(rate * scale * 2)
            assert timing['frames'] == count and timing['ticks'] == 120 * scale
            assert timing['shots'][1]['first'] == math.ceil(rate * scale)
            assert [pose(data, i)[5] for i in range(count)] == [
                int(60 * i / rate) + 1 for i in range(count)]
    print('PASS two-shot analytic fixture, cubic, yaw wrap, animated lens, hard cut, orbit,')
    print('     phase wrap, button edges, cues, nine rational rate and duration combinations')


def reject_tests():
    bad = [
        ('fps', [0, 1]), ('fps', [121, 1]), ('fps', [60, 0]),
        ('duration', -1), ('duration', 533), ('duration', 532), ('shots.1.at', 3),
        ('title', 'X' * 24), ('title', 'DEL!'), ('shots', []),
        ('shots', DOC['shots'] * 21), ('shots.0.at', 1), ('shots.1.at', 0),
        ('shots.1.name', 'X' * 20), ('shots.0.keys.1.0', 0),
        ('shots.0.keys.1.0', '3/4'), ('shots.0.keys.0.1', [1024, 10]),
        ('shots.0.keys.0.1.0', 1051), ('shots.0.keys.0.1.1', 0),
        ('shots.0.keys.0.1.2', 1019), ('shots.0.keys.0.2.pitch', -129),
        ('shots.0.keys.1.3', 31), ('shots.0.keys.1.4', -1), ('shots.0.keys.0.5', 241), ('shots.0.keys.0.6', 4),
        ('shots.1.orbit.radius', [0, 2]), ('phase', [[0, 1], [0, 2]]),
        ('beats.meter', 0), ('markers.0.0', 2), ('sections.0.0', -1),
        ('builders', []), ('builders.1.1', 'Span'), ('builders.0.1', '../Span'), ('builders.1.0', 2),
        ('buttons.0.2', 'SELECT'), ('buttons.0.2', '-'), ('buttons.0.1', 3)]
    for path, value in bad:
        d = copy.deepcopy(DOC)
        p = d
        fields = [int(k) if k.isdecimal() else k for k in path.split('.')]
        for f in fields[:-1]:
            p = p[f]
        p[fields[-1]] = value
        try:
            cinema.author(d)
        except (ValueError, ZeroDivisionError):
            continue
        raise AssertionError(f'Unexpected acceptance of {path} = {value!r}')
    invalid = [(bytes(2399), {}), (bytes(2401), {}), (None, {'120/2': 1}),
               (None, {'1/8': 1}), (None, {'-1/2': 1}), (None, {'1/2': 0})]
    for ticks, proofs in invalid:
        try:
            cinema.pack(DOC, ticks, proofs, F(1))
        except ValueError:
            continue
        raise AssertionError('Accepted incorrect ticks or out-of-reel checksum')
    print(f'PASS rejected {len(bad)} authoring errors and {len(invalid)} invalid tick or proof inputs')


def cli_tests(rom):
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
        wd = Path(tmp)
        bank = wd / 'build'
        bank.mkdir()
        for name in ('Span.ospk', 'Hamlet.ospk'):
            (bank / name).write_bytes((ROOT / 'build' / name).read_bytes())
        cmd = [sys.executable, '-IB', str(ROOT / 'tools/cinema.py')]
        base = ['--rom', str(ROOT / 'OpenSP.gba'), '-o', 'repeat.gba']
        args = ['compile', str(ROOT / 'cinema/awakens.json'), '--ticks', str(ROOT / 'cinema/ticks.bin'),
                '--proofs', str(ROOT / 'cinema/proofs.json'), '--pack', 'reel.oscn']
        for trial in range(2):
            subprocess.run(cmd + args + base, cwd=wd, stdout=subprocess.PIPE, check=True,
                           env=dict(os.environ, PYTHONHASHSEED=str(17 + trial)))
            assert (wd / 'repeat.gba').read_bytes() == rom
            assert (wd / 'reel.oscn').read_bytes() == rom[MIB:]
            metadata = (bank / 'timing.json').read_bytes()
            if trial:
                assert metadata == first
            first = metadata
        subprocess.run(cmd + ['attach', 'reel.oscn'] + base, cwd=wd, check=True, stdout=subprocess.PIPE)
        assert (wd / 'repeat.gba').read_bytes() == rom
        for data in (rom[MIB:-1], b'JUNK' + rom[MIB + 4:]):
            (wd / 'bad.oscn').write_bytes(data)
            result = subprocess.run(cmd + ['attach', 'bad.oscn'] + base, cwd=wd, capture_output=True)
            assert result.returncode and b'cinema:' in result.stderr
    print('PASS two full CLI compilations and attach reproduce candidate, timing bytes agree,')
    print('     bad magic and truncated independent reel rejected')


def run(label, rom, requested=0, expected=3, reason='group 9 at tick 0'):
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
        wd = Path(tmp)
        cart = wd / 'test.gba'
        cart.write_bytes(rom)
        env = {k: v for k, v in os.environ.items() if k not in ('FULL_LCD', 'TRACE', 'SNAPS', 'CANCEL', 'TAKE')}
        result = subprocess.run([str(ROOT / 'build/capture'), str(cart), '0'],
                                cwd=wd, input=f'{requested}\n', text=True, capture_output=True,
                                env=env, timeout=15)
        if result.returncode != expected or reason not in result.stderr:
            raise AssertionError((label, result.returncode, result.stderr, result.stdout))
        if expected:
            assert not result.stdout and not list(wd.glob('*.rgb555')) and not list(wd.glob('*.state'))
        else:
            assert (wd / f'{requested:05d}.rgb555').stat().st_size == 76800
            assert (wd / f'{requested:05d}.state').stat().st_size
            receipt = json.loads(result.stdout)
            assert receipt['frame'] == requested
    print('PASS', label, result.stderr.strip() or 'preview receipt and state')
    if not expected:
        return receipt


def cartridge_tests(rom):
    reel = rom[MIB:]
    n, ticks = u32(reel, 12), u32(reel, 16)
    pos = 1024 + 16*n
    chk = pos + 4*ticks
    end = chk + 20*ticks
    assert len(rom) == 2*MIB and u32(reel, 4) == end
    assert digest(reel[12:end]) == u32(reel, 8)
    assert u32(reel, 36) == 1 and reel[chk:end] == (ROOT / 'cinema/ticks.bin').read_bytes()
    count = u32(reel, PROOFS)
    prints = reel[PROOFS+8:PROOFS+8+8*count]
    assert count <= 8190 and digest(prints) == u32(reel, PROOFS+4)
    assert all(f < n and q < 8 and p for f, q, p in struct.iter_unpack('<HHI', prints))
    print(f'PASS independent OSC4 wire checks, {n} frames, {ticks} tick records, {count} receipts')
    run('last valid frame', rom, n - 1, 0, '')
    run('worker rejects upper bound', rom, n, 5, 'frame out of range')
    run('worker rejects negative input', rom, -1, 5, 'frame out of range')
    # Structural changes recompute OSC4 integrity over the original body,
    # forcing semantic checks on same-length payloads.
    def fixture(off, fmt, value, repair=True):
        data = bytearray(reel)
        struct.pack_into('<'+fmt, data, off, value)
        if repair:
            struct.pack_into('<I', data, 8, digest(data[12:end]))
        return rom[:MIB]+data
    run('bad checksum', fixture(8, 'I', u32(reel, 8)^1, False))
    # A damaged optional print index must never generate a false match.
    # This reader treats missing reference prints as unverified.
    missing = fixture(PROOFS, 'I', 0xffffffff, False)
    assert run('invalid print count ignored', missing, 0, 0, '')['print_id'] == 0
    cases = [
        ('length', 4, 'I', end+4), ('huge frame count', 12, 'I', 0xffffffff),
        ('tick count', 16, 'I', 0), ('rate', 24, 'I', 0), ('denominator', 28, 'I', 0),
        ('slate count', 32, 'I', 41), ('scout flag', 36, 'I', 2),
        ('title field', 40, '24s', b'Q'*24), ('start frame', 64, 'I', 1),
        ('shot order', 88, 'I', 0), ('shot caption', 68, 'B', 0),
        ('x', 1024, 'h', 5121), ('eye', 1026, 'h', 255), ('z', 1028, 'h', -5121),
        ('pitch', 1030, 'h', -129), ('yaw', 1032, 'H', 1024),
        ('tick zero', 1034, 'H', 0), ('tick beyond tape', 1034, 'H', ticks+1),
        ('rewind tick', 1066, 'H', 1), ('focus', 1036, 'B', 31),
        ('aperture', 1037, 'B', 5), ('focal length', 1038, 'B', 99),
        ('exposure', pos-1, 'B', 7), ('system key', chk-4, 'H', 4),
        ('builder CRC', BANK+128, 'B', reel[BANK+128]^1),
        ('duplicate builder', BANK+65536, '65536s', reel[BANK:BANK+65536])]
    for label, off, fmt, value in cases:
        run(label, fixture(off, fmt, value))
    # In-range eye but inside the terrain. Repaired reel and unmodified tape.
    run('solid camera', fixture(1026, 'h', 256), 0, 3, 'group 7 at tick 1')
    for group in range(5):
        at = chk + 20*4 + group*4
        run('repaired tick drift', fixture(at, 'I', u32(reel, at)^1), 4, 3,
            f'group {group+1} at tick 5')
    print(f'PASS {len(cases)} invalid structures, geometric guard and every first-divergence group')


if __name__ == '__main__':
    if not __debug__:
        raise SystemExit('Tests require Python assertions enabled')
    os.chdir(ROOT)
    candidate = (ROOT / 'OpenSP-Cinema.gba').read_bytes()
    print('ROM SHA-256', hashlib.sha256(candidate).hexdigest())
    author_tests()
    reject_tests()
    cli_tests(candidate)
    cartridge_tests(candidate)
    assert (ROOT / 'OpenSP-Cinema.gba').read_bytes() == candidate
    print('PASS OSC4 native + cold mGBA, synthetic SRAM only')
