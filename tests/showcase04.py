"""Manual stills only. No encoder, no movie frames retained, no real save media."""
from pathlib import Path
import argparse,json,subprocess as sp,sys,tempfile,zlib
sys.path.insert(0,str(Path('tools').resolve()))
import farm,rgb555

# Zero-based frame number, selector mode, documentation picture, state and RGB codes.
views=[
    (9390,7,'bridge-play',0x678B3E83,0x58EAE9D4),
    (9390,2,None,0x678B3E83,0x9F7BB44B),
    (0,2,'dawn',0x6711E9FB,0x9D524800),
    (2520,2,'underwater',0x19FBC9BB,0x51FB2FFB),
    (5930,2,'hamlet',0x54C5600C,0x4A93ADBC),
    (10890,2,'valley',0xF2616834,0xCF180EC4),
    (9390,4,'bridge-photo',0x678B3E83,0xA3DEC399)]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('rom',type=Path)
p.add_argument('--include-plus',action='store_true',help='also run the long 128-sample exposure')
args=p.parse_args()
reel=farm.Reel(args.rom)
farm.require(reel.identifier=='2ea2a4ba66f99878ad076087b3559e65f1b505b7c4aacb0beed676fbb5d31827','use stock 0.4.0 ROM')
Path('build').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir='build') as t:
    folder=Path(t).resolve()
    exe=folder/'showcase'
    sp.run(['clang','-O2','-Isrc','-I.local/mgba-0.10.5/include','-DOPENSP_TEST_REST_US=150',
        '-DMINIMAL_CORE=1','-DDISABLE_THREADING','-DM_CORE_GBA','-DBUILD_STATIC','tests/showcase04.c',
        '.local/libmgba.a','-framework','CoreFoundation','-o',str(exe)],check=True)
    receipts=json.loads(Path('docs/assets/receipts.json').read_text())
    same=None
    for n,k,name,state,c in views:
        if k==4 and not args.include_plus:continue
        run=sp.run([str(exe),str(reel.rom),str(n),str(k)],cwd=folder,check=True,timeout=1800,
                   stdout=sp.PIPE,text=True)
        result=json.loads(run.stdout)
        a,b,_,_=farm.files(folder,n)
        raw,serial=a.read_bytes(),b.read_bytes()
        calc=reel.check(n,serial,raw)
        farm.require((result['state_id'],result['image_id'])==(state,c)==(calc['state_id'],calc['image_id']),'receipt')
        if n==9390:
            if same is not None:farm.require(same==serial,'simulation state changed')
            same=serial
        if name:
            expected=Path('docs/assets',name+'.png').read_bytes()
            farm.require([farm.sha(serial),farm.sha(raw)]==receipts[name],'raw state or RGB differs')
            # These six PNGs use rgb555.py's single IDAT and filter type zero.
            # Compare uncompressed samples so a zlib upgrade cannot change the result.
            def scanlines(png):
                farm.require(png[37:41]==b'IDAT','unexpected PNG layout')
                return zlib.decompress(png[41:41+int.from_bytes(png[33:37],'big')])
            farm.require(scanlines(expected)==scanlines(rgb555.png(raw)),'different pixels for '+name)
        print('PASS %05d %s %08X %08X %.3fs'%(n,farm.MODES[k],state,c,result['emulated_cycles']/farm.CLOCK),
              farm.sha(raw),'volatile handoff',flush=True)
