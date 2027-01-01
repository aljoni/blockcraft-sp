"""Produce four independently decodable height streams from identical data."""
import sys, json
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools'))
import terrain

out=Path('build/landlab')
folder=Path('mods')/sys.argv[1]
pack=terrain.compile_pack(folder)
raw=terrain.field(folder,{**terrain.DEFAULTS,**json.loads((folder/'terrain.json').read_text())})
assert pack[192:]==terrain.five(raw)
(out/(folder.name+'.ospk')).write_bytes(pack)
(out/(folder.name+'.raw')).write_bytes(raw)

# Single continuous stream. No row offsets in these two competitors.
nibbles=[]
prev=0
runs=bytearray()
digest=0
for s in raw:
    digest=(digest*33+s)&0xffffffff
    diff=s-prev
    if -7<=diff<=7: nibbles.append(diff+7)
    else: nibbles.extend([15,s&15,s>>4])
    if runs and prev==s and runs[-1]<224: runs[-1]+=32
    else: runs.append(s)
    prev=s
nibbles.append(0)
deltas=bytes(lo+16*hi for lo,hi in zip(nibbles[::2],nibbles[1::2]))
streams={"raw": raw,"packed": pack[192:],"delta":deltas,"runs":runs}
with (out/'data.s').open('w') as f:
    print('.section .rodata,"a"',file=f)
    for label,data in streams.items():
        path=out/(label+'.bin')
        path.write_bytes(data)
        print(f'.balign 4\n.global {label}\n{label}:\n.incbin "{path}"',file=f)
        print(label,len(data),"bytes")
(out/'expected').write_text(str(digest))
