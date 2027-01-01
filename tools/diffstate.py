"""Compare two captured canonical states. Report the first named differing word."""
from pathlib import Path
import sys, argparse
sys.path.insert(0,str(Path(__file__).resolve().parent))
from farm import words,require

def decode(buf):
    w=words(buf)
    n=w[0]
    require(84<=n<=224 and len(w)>=n+2 and w[n+1]<=4080 and len(w)==n+2+w[n+1],'size')
    it=iter(w[1:1+n])
    out={}
    def add(name):
        x=next(it,None)
        require(x is not None,'short '+name)
        out[name]=x
        return x
    for field in ('format stage tick input seed day player.x player.y player.z player.yaw player.pitch '
                  'player.selected velocityY grounded wet scripts.active scripts.cursor scripts.wet '
                  'scripts.seed scripts.refused scripts.cooldown').split():add(field)
    count=add('scripts.pending')
    require(count<=16,'pending bound')
    for i in range(count):
        add(f'pending[{i}].edit')
        add(f'pending[{i}].owner')
    for i in range(2):
        pre=f'vm[{i}].'
        for field in ('packCRC','ticks','rng','effects','fault','dropped'):add(pre+field)
        for j in range(16):add(pre+f'state[{j}]')
        for j in range(8):
            name=pre+f'timer[{j}]'
            both=add(name)
            del out[name]
            out[name+'.due']=both&65535
            out[name+'.period']=both>>16
        events=add(pre+'pending')
        require(events<=8,'queue bound')
        for j in range(events):
            add(pre+f'event[{j}].functionBlock')
            add(pre+f'event[{j}].key')
    require(next(it,None) is None,'unused words')
    out['edits.count']=w[n+1]
    for i,v in enumerate(w[n+2:]):out[f'edits[{i}]']=v
    return out

def first(a,b):
    left,right=decode(a),decode(b)
    return next(((k,left[k],right.get(k)) for k in left if left[k]!=right.get(k)),None)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('a',type=Path)
    p.add_argument('b',type=Path)
    args=p.parse_args()
    result=first(args.a.read_bytes(),args.b.read_bytes())
    if result:sys.exit('%s differs: %s vs %s'%result)
    print('PASS canonical fields match')
