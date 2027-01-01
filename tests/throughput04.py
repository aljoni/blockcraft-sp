"""End-to-end worker comparison and interruption rehearsal in disposable directories."""
from pathlib import Path
import hashlib,json,sys,subprocess,time,tempfile
import os
sys.path.insert(0,str(Path('tools').resolve()))
import farm
ids=[0,1210,2099,2770,4120,5930,7490,8200,8850,9140,9390,9630,9910,10890,11500,12330]
def execute(out,workers,cmd="render",extra=()):
    start=time.monotonic()
    subprocess.run([sys.executable,'-IB','tools/farm.py',cmd,'--out',str(out),'--preset','film','--frames',','.join(map(str,ids)),'--workers',str(workers),*extra],check=True)
    return time.monotonic()-start
def collect(out):
    return [farm.load(farm.files(out,n)[3]) for n in ids]
with tempfile.TemporaryDirectory(dir='build') as root:
    single,dual=Path(root)/'one',Path(root)/'two'
    seconds=execute(single,1);a=collect(single)
    pair=execute(dual,2);b=collect(dual)
    assert len(set(r['worker'] for r in b))==2
    for n in ids:
        for left,right in zip(farm.files(single,n)[:3],farm.files(dual,n)[:3]):
            assert left.read_bytes()==right.read_bytes()
    out=dict(single=len(ids)/seconds,dual=len(ids)/pair,single_s=seconds,dual_s=pair,rom_sha256=a[0]['rom_sha256'],frames=ids,
             single_receipts=a,dual_receipts=b)
    farm.write(Path('reports/cinema/workers.json'),out)
    print('PASS two workers, identical RGB555, PNG and states. Speed ratio',seconds/pair)
    dest=Path(root)/'break'
    execute(dest,1,extra=['--limit','2'])
    assert (dest/'PAUSE').exists() and farm.load(dest/'queue.json')['done']==2
    keep=farm.files(dest,ids[0])[3]
    before=keep.read_bytes()
    farm.files(dest,ids[1])[0].write_bytes(b'partial')
    execute(dest,2,'resume')
    assert before==keep.read_bytes()
    farm.files(dest,ids[2])[2].unlink()
    farm.files(dest,ids[3])[1].write_bytes(b'bad')
    execute(dest,1)
    assert before==keep.read_bytes()
    for n in ids:
        for left,right in zip(farm.files(single,n)[:3],farm.files(dest,n)[:3]):
            assert left.read_bytes()==right.read_bytes()
    print('PASS reopened paused batch, replaced torn RGB, missing PNG and corrupt state, retained valid output.')
