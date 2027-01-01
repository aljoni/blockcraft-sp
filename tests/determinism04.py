"""Request out-of-order frames via only the public transport. Use synthetic saves."""
from pathlib import Path
import os, subprocess as sp, json,hashlib,sys,tempfile
sys.path.insert(0,str(Path('tools').resolve()))
from farm import files,sha,Reel,validate,load
exe=Path('build/capture').resolve()
rom=Path('OpenSP-Cinema.gba').resolve()
reel=Reel(rom)
def driver(path,numbers,mode,**flags):
    data=sp.check_output([str(exe),str(rom),str(mode)],cwd=path,input=''.join(f'{x}\n' for x in numbers),
        env={**os.environ,**flags},text=True)
    print(data.strip())
    return data
def checkpoint(folder,other):
    for n in other:
        x,y=files(folder,n)[:2]
        a,b=files(Path('media/stills'),n)[:2]
        assert x.read_bytes()==a.read_bytes() and y.read_bytes()==b.read_bytes()
print('ROM',reel.identifier)
with tempfile.TemporaryDirectory(dir='build') as tmp:
    loc=Path(tmp)
    print('Cold input to last frame only, with per-tick journal')
    driver(loc,[12599],0,TRACE='1')
    table=Path('cinema/ticks.bin').read_bytes()
    assert table==(loc/'ticks.bin').read_bytes()
    print('PASS',len(table)//20,'ticks, 5 groups,',sha(table))
    print('Render while scripts active, continue, rewind to dive, daylight')
    seq=[2099,5930,7490,2770,9390]
    driver(loc,seq,2)
    checkpoint(loc,seq)
    driver(loc,[9390],2)
    checkpoint(loc,[9390])
    assert 'PASS cancelled' in driver(loc,[5930],4,CANCEL='1')
    assert 'replay identical' in driver(loc,[5930],0,TAKE='1')
    assert 'replay identical' in driver(loc,[9390],0,TAKE='1')
    print('PASS interrupted, rewound and independently selected exposures')
for d in ['animatic','handoff','draft','ultra','depth','normals','plus']:
    ref=Path('media/stills')
    group=Path('media')/d
    common=sorted(set(load(ref/'queue.json')['frames'])&set(load(group/'queue.json')['frames']))
    assert common
    for n in common:
        src=files(ref,n)
        dst=files(group,n)
        assert src[1].read_bytes()==dst[1].read_bytes()
        assert load(src[3])['pose_hex']==load(dst[3])['pose_hex']
    print('PASS',len(common),d,'and Film, identical canonical state bytes and camera pose')
