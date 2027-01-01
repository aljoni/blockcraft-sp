"""Cinema reel compiler. Pure data, no Lua or host code execution from timelines."""
import argparse,json,math,re,struct,sys,hashlib
from fractions import Fraction as F
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import modpack

def check(ok,msg):
    if not ok: raise ValueError(msg)

def label(name,length):
    data=name.upper().encode('ascii')
    check(re.fullmatch(rb'[A-Z0-9 ./+-]+',data) and len(data)<length,'invalid caption '+name)
    return data.ljust(length,b'\0')

def digest(data):
    v=2166136261
    for (n,) in struct.iter_unpack('<I',data):
        v=((v^n)*16777619)&0xffffffff
    return v

def ratio(value):
    return F(str(value))

def moment(v,prev=0):
    return ratio(v)+(prev if str(v).startswith('+') else 0)

def mix(a,b,t):
    return a+(b-a)*t

def ease(t):
    return t*t*(3-2*t)

def sample(keys,t):
    if t<=keys[0][0]: return keys[0][1]
    for (u,a),(v,b) in zip(keys,keys[1:]):
        if u<=t<=v:return mix(a,b,(t-u)/(v-u))
    return keys[-1][1]

def spline(keys,t,slow):
    # Nonuniform cubic Hermite. Adjacent segments share a tangent.
    i=next((j for j in range(len(keys)-1) if keys[j+1][0]>=t),len(keys)-2)
    a,b=keys[i:i+2]
    p,n=keys[max(i-1,0)],keys[min(i+2,len(keys)-1)]
    dt=b[0]-a[0]
    u=max(0,min(1,(t-a[0])/dt))
    def coord(j):
        s=0 if slow and i==0 else dt*(b[j]-p[j])/(b[0]-p[0])
        d=0 if slow and n is b else dt*(n[j]-a[j])/(n[0]-a[0])
        return mix(a[j],b[j],ease(u))+u*(1-u)*((1-u)*s-u*d)
    return [coord(j) for j in range(1,len(a))]

def track(shot,duration):
    slow=shot.get('ease','smooth')=='smooth'
    if 'orbit' in shot:
        o=shot['orbit']
        x,y,z=o['centre']
        def orbit(t):
            u=t/duration
            if slow:u=ease(u)
            a=math.radians(mix(*o['degrees'],u))
            r=mix(*o['radius'],u)
            return x+r*math.sin(a),mix(*o['height'],u),z+r*math.cos(a),x,y,z,12,0,144,0
        return orbit,False
    keys=[]
    explicit=isinstance(shot['keys'][0][2],dict)
    for when,pos,aim,*opts in shot['keys']:
        if explicit:
            yaw=aim['yaw']
            if keys:yaw=keys[-1][4]+(yaw-keys[-1][4]+512)%1024-512
            aim=[yaw,aim['pitch'],0]
        check(len(pos)==len(aim)==3 and len(opts)<=4,'key dimensions')
        key=[float(ratio(when)),*pos,*aim,*opts,*[10,0,144,0][len(opts):]]
        check(2<=key[7]<=30 and 0<=key[8]<=4 and 100<=key[9]<=240 and abs(key[10])<=3,'key lens limits')
        check(not keys or keys[-1][0]<key[0],'key order')
        keys.append(key)
    check(len(keys)>1 and keys[0][0]==0 and abs(keys[-1][0]-duration)<1e-5,'key span '+shot['name'])
    return lambda t:spline(keys,t,slow),explicit

def author(doc,scale=F(1)):
    fps=F(*doc['fps'])
    length=ratio(doc['duration'])*scale
    check(0<fps<=120 and 0<length<=532,'duration/fps')
    nf,nt=math.ceil(length*fps),math.ceil(length*60)
    check(1024+16*nf+24*nt<=0xd0000 and 1<=nf<=32000,'reel exceeds bank')
    meta=dict(title=doc['title'],fps=[fps.numerator,fps.denominator],frames=nf,ticks=nt)
    for name in ['markers','sections']:
        meta[name]=[dict(frame=round(ratio(t)*scale*fps),name=s) for t,s in doc[name]]
        check(all(0<=m['frame']<nf for m in meta[name]),'marker bounds')
    beat=doc['beats']
    dt=60*scale*fps/F(*beat['bpm'])
    check(dt>=F(1,4) and beat['meter']>0 and 0<=ratio(beat['origin'])<length/scale,'beat grid')
    meta['beat_frames']=[round(i*dt+ratio(beat['origin'])*scale*fps) for i in range(math.ceil(length*fps/dt))
                         if round(i*dt+ratio(beat['origin'])*scale*fps)<nf]
    meta['meter']=beat['meter']
    meta['shots']=[]
    times=[]
    shots=doc['shots']
    check(1<=len(shots)<=40,'shot count')
    for s in shots:
        t=moment(s['at'],times[-1] if times else 0)
        check(t>times[-1] if times else t==0,'chronology')
        check(0<=t<length/scale,'outside duration')
        times.append(t)
    times.append(length/scale)
    data=bytearray(1024)
    for i,s in enumerate(shots):
        start,end=times[i:i+2]
        first,last=[math.ceil(v*scale*fps) for v in (start,end)]
        check(first<last,'empty shot')
        struct.pack_into('<I20s',data,64+24*i,first,label(s['name'],20))
        meta['shots'].append(dict(first=first,name=s['name']))
        camera,explicit=track(s,float(end-start))
        for frame in range(first,last):
            t=frame/fps
            x,y,z,u,v,w,focus,iris,focal,ev=camera(float(t/scale-start))
            if explicit:yaw,pitch=u,v
            else:
                d=math.hypot(u-x,w-z)
                check(d>0.1,'singular camera')
                yaw=math.atan2(u-x,w-z)*512/math.pi
                pitch=(v-y)*focal/d
            check(1010<=x<=1050 and 1020<=z<=1060 and 1<=y<=32 and abs(pitch)<=128.49,
                  f'frame {frame} outside camera limits {x} {y} {z} pitch {pitch}')
            focus=max(2,min(30,focus));iris=max(0,min(4,iris))
            check(2<=round(focus)<=30 and 0<=round(iris)<=4 and 100<=round(focal)<=240 and abs(round(ev))<=3,'lens')
            data+=struct.pack('<hhhhHHBBBB',round((x-1030)*256),round(y*256),round((z-1040)*256),
                              round(pitch),round(yaw)%1024,int(t*60)+1,round(focus),round(iris),round(focal),round(ev)+3)
    flags=[0]*nt
    check(len(doc['builders'])==2 and len(set(row[1] for row in doc['builders']))==2,'two OSVM banks required')
    for j,(t,name) in enumerate(doc['builders']):
        check(re.fullmatch('[A-Za-z0-9-]+',name) and 0<=ratio(t)*scale<length,'builder')
        flags[int(ratio(t)*60*scale)]|=1024<<j
    for a,b,buttons in doc.get('buttons',[]):
        a=ratio(a);b=moment(b,a)
        check(0<=a<b<=length/scale,'input interval')
        for k in buttons.split('+'):
            bit='A B - - RIGHT LEFT UP DOWN R L'.split().index(k)
            check(k!='-','system keys excluded')
            for j in range(int(a*60*scale),int(b*60*scale)): flags[j]|=1<<bit
    phase=doc['phase']
    check(phase and all(a[0]<b[0] for a,b in zip(phase,phase[1:])),'phase order')
    for i,mask in enumerate(flags):
        data+=struct.pack('<HH',mask,round(sample(phase,float(F(i,60)/scale))*512)%65536)
    struct.pack_into('<4s9I24s',data,0,b'OSC4',len(data)+nt*20,0,nf,nt,doc['seed'],fps.numerator,fps.denominator,len(shots),0,label(doc['title'],24))
    return data,meta

def pack(doc,ticks,proofs,scale):
    data,meta=author(doc,scale)
    if ticks is not None:
        check(len(ticks)==20*meta['ticks'],'tick table size')
        data[36]=1
    else:ticks=bytes(20*meta['ticks'])
    data+=ticks
    struct.pack_into('<I',data,8,digest(data[12:]))
    data+=b'\xff'*(0xd0000-len(data))
    records=bytearray()
    for name,num in sorted(proofs.items()):
        f,p=map(int,name.split('/'))
        check(0<=f<meta['frames'] and 0<=p<8 and num>0,'proof range')
        records+=struct.pack('<HHI',f,p,num)
    check(len(records)<=8190*8,'proof table')
    data+=struct.pack('<II',len(records)//8,digest(records))+records
    data+=b'\xff'*(0xe0000-len(data))
    for _,name in doc['builders']:
        script=Path('build',name+'.ospk').read_bytes()
        check(script[:4]==b'OSPK' and len(script)<=976 and script[10]==2,'script pack')
        data+=script.ljust(65536,b'\xff')
    return data,meta

def main():
    p=argparse.ArgumentParser()
    p.add_argument('command',choices=['compile','attach'])
    p.add_argument('source',type=Path)
    p.add_argument('--rom',type=Path,required=True)
    p.add_argument('--ticks',type=Path)
    p.add_argument('--proofs',type=Path)
    p.add_argument('--scout',action='store_true')
    p.add_argument('--scale',type=F,default=F(1))
    p.add_argument('--pack',type=Path)
    p.add_argument('-o',type=Path,required=True)
    a=p.parse_args()
    rom=a.rom.read_bytes()
    check(len(rom)==1048576 and rom[393168:393184]==modpack.ABI,'expected base engine')
    if a.command=='compile':
        check(bool(a.ticks)!=a.scout,'supply --ticks or --scout')
        data,meta=pack(json.loads(a.source.read_text()),a.ticks.read_bytes() if a.ticks else None,
                       json.loads(a.proofs.read_text()) if a.proofs else {},a.scale)
        if a.pack:a.pack.write_bytes(data)
        Path('build/timing.json').write_text(json.dumps(meta,indent=2)+'\n')
    else:data=a.source.read_bytes()
    check(len(data)==1048576 and data[:4]==b'OSC4','expected reel')
    a.o.write_bytes(rom+data)
    print(a.o,hashlib.sha256(rom+data).hexdigest())
if __name__=='__main__':
    try:main()
    except (ValueError,KeyError,IndexError,OverflowError,struct.error,OSError,TypeError,ZeroDivisionError) as e:
        sys.exit(f'cinema: {e}')
