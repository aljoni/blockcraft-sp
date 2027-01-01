"""Portable map-import, malformed-input and native cache parity tests."""
from pathlib import Path
import json
import struct
import sys
import zlib
import subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools'))
import terrain as t

out=Path('build/landlab')
out.mkdir(parents=True,exist_ok=True)

def rejects(fn,*args):
    try: fn(*args)
    except (ValueError,zlib.error): return
    raise AssertionError(f'{fn.__name__} accepted invalid input')

def chunk(tag,data):
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))

# Five identical rows using each PNG filter with independent residuals.
head=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',3,5,8,0,0,0,0))
rows=bytes([0,100,150,255,1,100,50,105,2,0,0,0,3,50,25,53,4,0,0,0])
trailer=chunk(b'IEND',b'')
image=head+chunk(b'IDAT',zlib.compress(rows))+trailer
assert t.png(image)==(3,5,bytes([100,150,255])*5)
for raw in (b'',rows[:-1],rows+b'!',b'\x05'+rows[1:]):
    rejects(t.png,head+chunk(b'IDAT',zlib.compress(raw))+trailer)
for raw in (image[:-1],image+b'!',image[:50]+image[51:],b''):
    rejects(t.png,raw)

(out/'tiny.raw').write_bytes(bytes((0,255,255,0)))
cfg=dict(t.DEFAULTS,source='tiny.raw',width=2,height=2)
a=t.samples(out,cfg)
assert (a[0],a[255],a[-256],a[-1])==(0,255,255,0)
assert all(a[x]==x for x in range(256))
assert a[128*256+128]==127
stairs=t.field(out,dict(cfg,terrace=3,offset=2,scale=18))
assert set(stairs)==set(range(2,21,3))
for other in [dict(width=1),dict(source='../x.raw'),dict(scale=True),dict(terrace=0)]:
    rejects(t.field,out,dict(cfg,**other))

for expr in ('return __import__("os")','return x.foo','return 2**63','local x = 1\nreturn x',
             'return noise(x,z,0)','return 1 // 0','return 65535*65535','while true do',''):
    rejects(t.expression,expr,1)
assert t.expression('return x+128',123)==bytes(range(256))*256
assert t.five([1,2,3,4,5,6,7,8])==bytes.fromhex("410c52cc41")

subprocess.run(['clang','-std=c11','-O1','-g','-fno-omit-frame-pointer',
                '-fsanitize=address,undefined','-fno-sanitize-recover=all',
                '-Wall','-Wextra','-Werror','-Isrc','tests/terrain/native.c',
                'src/world.c','-o',str(out/'native')],check=True)
for scene in ('alpine','archipelago'):
    folder=Path('mods')/scene
    pack=t.compile_pack(folder)
    assert t.verify(pack)['id']=='field.'+scene
    assert t.mp.decode(pack)==t.verify(pack)
    for invalid in (pack[:-1],pack+b'!',pack[:109],pack[:-1]+bytes((pack[-1]^1,))):
        rejects(t.verify,invalid)
    for offset in [0,4,6,7,8,9,10,11,16,17,18,19,22,23,24,55,56,63]:
        invalid=bytearray(pack)
        invalid[128+offset]=255
        struct.pack_into('<I',invalid,124,t.mp.checksum(invalid))
        rejects(t.verify,invalid)
    # Independent verification of deterministic build and cache import.
    ospk=out/(scene+'.ospk')
    raw=out/(scene+'.raw')
    if not ospk.exists() or not raw.exists():
        ospk.write_bytes(t.compile_pack(folder))
        raw.write_bytes(t.field(folder,{**t.DEFAULTS,**json.loads((folder/'terrain.json').read_text())}))
    assert pack==ospk.read_bytes()
    subprocess.run([out/'native',ospk,raw],check=True)
print("PASS PNG, raw, formula, pack integrity, deterministic build, boundaries and cache eviction")
