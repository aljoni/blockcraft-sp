"""Generate synthetic OSPK banks for the desktop decoder and native runtime.

Run python3 -IB tests/script_banks.py build/hostile/registry
The native verifier receives compact slot records over stdin. It does not use
desktop validation results to construct, reject or repair its ROM view.
"""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import modpack as mp
import bytecode as bc

cases = bytearray()
ret = ("RET", 0)
push = ("CONST", 0)
pop = ("SAVE", 0)


def test(label, kinds, *slots):
    """s = script, p = palette, x = rejected, . = erased or absent."""
    assert len(kinds) == len(slots) <= 4 and len(label) < 80
    sizes = [len(s) for s in slots] + [0]*(4-len(slots))
    cases.extend(f"{label} {kinds:.<4} {' '.join(map(str, sizes))}\n".encode("ascii"))
    cases.extend(b"".join(slots))


def seal(raw):
    p = bytearray(raw)
    struct.pack_into("<I", p, 124, mp.checksum(p))
    return bytes(p)


def change(pack, at, replacement):
    replacement = bytes([replacement]) if isinstance(replacement, int) else replacement
    return seal(pack[:at] + replacement + pack[at+len(replacement):])


def reject(label, func, *args):
    try:
        func(*args)
    except ValueError:
        return
    raise AssertionError(f"{label} accepted by desktop")


def script(key="oak.bell", deps=(), functions=None):
    m = dict(id=key.replace(".", ":"), name="Bell", author="Oak", version="1.0.0",
             type="script", api=1, requires=list(deps))
    if functions is None:
        functions = [[push, ("STORE", 0), ("LOCAL", 0), ("JZ", 7), ("STATE", 0),
                      ("NEG", 0), pop, ("CONST", 1), ("EVERY", 1), ret],
                     [push, ("EFFECT", 0), ret]]
    return bc.assemble(m, [-2147483648, 120], [-1], 1, [(11, 11, 32767)],
                       [0, 255, 255, 255], functions)


def palette(key):
    head = mp.HEADER.pack(b"OSPK", 1, 128, 1, 1, 480, 1, 240, 1, 2, 3,
                          key.encode(), b"Oak", b"Studio", 0)
    return seal(head+bytes(480))


def banks():
    # An inert prefix with a valid ABI seal exercises the packager without
    # requiring a game build. There is no executable code in this fixture.
    rom = bytearray(2*mp.BANK)
    rom[:9] = b"SRAM_V113"
    rom[mp.BANK-48:mp.BANK-32] = mp.ABI
    rom[mp.BANK-32:mp.BANK] = hashlib.sha256(rom[:mp.BANK-32]).digest()
    a, b = palette("oak.red"), palette("oak.deep.blue")
    full = script(deps=["oak.deep.blue", "oak.red"])
    twin = script(key="oak.red")
    normal = script()
    spare = script("oak.spare")
    for label, kinds, slots in [
        ("before", "pps", [a, b, full]), ("after", "sspp", [full, spare, a, b]),
        ("split", "psp", [a, full, b]), ("four", "ssss", [normal, spare, twin, script("oak.nut")])
    ]:
        packaged = mp.repackage(rom, slots)
        assert packaged[mp.BANK:].startswith(b"".join(p.ljust(mp.SLOT, b"\xff") for p in slots))
        test(label, kinds, *slots)
    # Repack rejects the entire invalid request. The console instead isolates
    # invalid slots, preferring valid palettes regardless of installation order.
    for label, kinds, slots in [
        ("duplicate", "sxs", [normal, normal, spare]),
        ("cross-before", "pxs", [a, twin, spare]),
        ("cross-after", "xsp", [twin, spare, a]),
        ("missing", "xps", [full, a, spare]),
        ("missing-other", "pxs", [b, full, spare]),
        ("script-instead", "sxps", [twin, full, b, spare]),
        ("bad-dependency", "xxps", [full, a[:-1]+b"\1", b, spare]),
        ("bad-twin", "sxs", [twin, a[:-1]+b"\1", spare]),
        ("rejected-first", "xss", [full, normal, spare]),
    ]:
        reject(label, mp.repackage, rom, slots)
        test(label, kinds, *slots)
    test("gap", "s.pp", full, b"", b, a)
    for label, at, value in [("dep-repeat", 160, full[192:224]),
                             ("dep-self", 160, b"oak.bell".ljust(32, b"\0")),
                             ("dep-format", 160, ord("A")), ("dep-pad", 191, 1)]:
        broken = change(full, at, value)
        reject(label, mp.decode, broken)
        test(label, "xpps", broken, a, b, spare)


def malformed():
    good = script()
    # OSVM header starts at 128. One effect at 160. Two constants, one state.
    # Two function descriptors at 176. Code at 184. One pad halfword at 210.
    assert len(good) == 212 and mp.decode(good)["id"] == "oak.bell"
    spare = script("oak.spare")
    for n in range(1, len(good)):
        label = f"truncated-{n}"
        reject(label, mp.decode, good[:n])
        test(label, "x", good[:n])
    for at in range(len(good)):
        label = f"stale-crc-{at}"
        altered = bytearray(good)
        altered[at] ^= 1
        reject(label, mp.decode, altered)
        test(label, "xs", altered, spare)

    repaired = 0

    def bad(label, pack):
        nonlocal repaired
        assert mp.checksum(pack) == int.from_bytes(pack[124:128], "little")
        reject(label, mp.decode, pack)
        test(label, "xs", pack, spare)
        test(label+"-exact", "x", pack)
        repaired += 1

    for at, value in [
        (0, 0), (4, 2), (6, 124), (8, 1), (10, 3), (12, b"\xff"*4), (12, 85),
        (16, 1), (18, 1), (23, 1), (24, b"a.b.c".ljust(32, b"\0")), (55, 1),
        (56, 1), (88, 32), (122, 1), (128, 0), (132, 2), (133, 2),
        (134, 0), (135, 33), (136, 17), (137, 17), (138, 0), (138, 2),
        (139, 5), (140, b"\xff\xff"), (142, 3), (143, 9), (143, 11),
        (144, 2), (144, 255), (147, 2), (148, 1), (159, 1),
        (160, 0), (160, 16), (161, 12), (163, 128),
        (176, 1), (178, 0), (179, 1), (180, 9), (180, 11), (182, 4), (183, 1),
        (184, 255), (185, 2), (187, 1), (189, 1), (193, 1), (195, 1),
        (197, 1), (201, 2), (207, 1), (209, 1), (210, 1),
    ]:
        bad(f"at-{at}-trial-{repaired}", change(good, at, value))

    for label, pc, op, arg in [
        ("early-return", 0, "RET", 0), ("no-return", 9, "TIME", 0),
        ("return-with-value", 8, "NOT", 0), ("player-range", 0, "PLAYER", 4),
        ("self-jump", 3, "JZ", 3), ("back-jump", 3, "JZ", 0),
        ("cross-function", 3, "JZ", 10), ("past-program", 3, "JZ", 255),
        ("merge", 3, "JZ", 6), ("unreachable", 3, "JMP", 7),
        ("pop-empty", 0, "SAVE", 0), ("unary-empty", 0, "NEG", 0),
        ("binary-empty", 0, "ADD", 0), ("binary-one", 1, "MUL", 0),
        ("invalid-timer", 8, "AFTER", 2), ("unused-operand", 0, "TIME", 1),
    ]:
        bad(label, change(good, 184+2*pc, bytes([bc.OPS.index(op), arg])))
    deep = script(functions=[[push]*16 + [pop]*16 + [push, pop, ret]])
    assert mp.decode(deep)
    test("depth-16", "s", deep)
    # Move a push ahead of the first pop. Net change stays zero.
    deep = change(deep, 180+2*16, bytes([bc.OPS.index("CONST"), 0]))
    bad("depth-17", change(deep, 180+2*32, bytes([bc.OPS.index("SAVE"), 0])))
    print(f"PASS desktop {len(good)-1} truncated, {len(good)} stale CRC, {repaired} CRC-repaired invalid scripts")


def differential():
    # Sweep both complete bytes separately. Legal aliases of the instruction
    # at PC 0 and legal forward targets must survive alongside rejections.
    good = script()
    accepted = 0
    for at in (184, 191):
        for value in range(256):
            p = change(good, at, value)
            try:
                mp.decode(p)
            except ValueError:
                expected = "x"
            else:
                expected = "s"
                accepted += 1
            test(f"decode-{at}-{value}", expected, p)
    assert 2 < accepted < 512
    print(f"Desktop opcode and target sweep: {accepted} valid, {512-accepted} rejected")


def capacity():
    m = dict(id="oak:large", name="Large", author="Oak", version="1.0.0", api=1,
             type="script", requires=["oak.red", "oak.deep.blue"])
    body = [("CONST", 31)]*16+[("SAVE", 15)]*16
    functions = []
    for size in [64, 56, 48, 40, 14, 10, 5, 3]:
        prefix = body if size>32 else []
        functions.append(prefix+[("JMP", i+1) for i in range(len(prefix), size-1)]+[ret])
    full = bc.assemble(m, list(range(32)), [2147483647]*16, 16,
                       [(15, i, 32767) for i in range(4)], [0, 1, 2, 7], functions)
    assert len(full) == 944 and mp.decode(full)
    a, b = palette("oak.red"), palette("oak.deep.blue")
    test("all-max", "pps", a, b, full)
    test("max-truncated", "ppx", a, b, full[:-1])
    for key, value in [(134, 9), (135, 33), (136, 17), (137, 17), (138, 17),
                       (139, 5), (140, 241), (142, 3), (143, 65), (434, 65)]:
        broken = change(full, key, value)
        reject(f"capacity-{key}", mp.decode, broken)
        test(f"capacity-{key}", "ppx", a, b, broken)


if __name__ == "__main__":
    banks()
    malformed()
    differential()
    capacity()
    assert len(sys.argv) == 2, "expected path to native script_registry test"
    sys.stdout.flush()
    subprocess.run([sys.argv[1]], input=cases, check=True)
