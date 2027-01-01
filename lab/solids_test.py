"""Independent, non-imaging ARM optical geometry checks. Python >=3.9 and clang.
Run in lab or from repository with python3 -IB lab/solids_test.py.
Coordinates sent to the C routines are quantised first; the double-precision
reference interprets exactly that line (directions need not have exact norm 1).
"""
from pathlib import Path
import argparse, hashlib, struct, ctypes as C, json, math, random, subprocess, tempfile

ROOT=Path(__file__).resolve().parent
Q=4096
class V(C.Structure):
    _fields_=[(k,C.c_int) for k in 'xyz']
    def xyz(self):return self.x,self.y,self.z
def dot(x,y): return x[0]*y[0]+x[1]*y[1]+x[2]*y[2]
def add(a,b,s=1):return tuple(a[i]+s*b[i] for i in range(3))
def scale(a,s):return tuple(i*s for i in a)
def unit(a):return scale(a,1/math.sqrt(dot(a,a)))
def cross(a,b):return tuple(a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3] for i in range(3))
def cube(x):return math.copysign(abs(x)**(1/3),x)
def turning(p,q):
    # All real roots of x^3 + p*x + q; the derivative of a centred quartic.
    disc=q*q/4+(p/3)**3
    if disc>=0:
        a=math.sqrt(disc)
        return [cube(-q/2+a)+cube(-q/2-a)]
    v=math.sqrt(-p/3)
    theta=math.acos(max(-1,min(1,-q/(2*v**3))))/3
    return [2*v*math.cos(theta+i*math.tau/3) for i in range(3)]
def torusref(v,d,limit,axis,R,r):
    axis=unit(axis)
    mag=math.sqrt(dot(d,d))
    d=scale(d,1/mag)
    tmid=-dot(v,d)
    p=add(v,d,tmid)
    k=dot(p,p)
    if k>(R+r)**2+1e-12:return []
    h=dot(axis,p)
    slope=dot(d,axis)
    # Along the line centred on its closest approach to the origin, extrema
    # of the standard torus implicit function are roots of a depressed cubic.
    xs=turning(k-R*R-r*r+2*R*R*slope*slope,2*R*R*h*slope)
    begin,end=-tmid,limit*mag-tmid
    zs=sorted([begin,end]+[x for x in xs if begin<x<end])
    def inside(x):
        z=h+slope*x
        rho=math.sqrt(max(0,k+x*x-z*z))
        return (rho-R)**2+z*z<r*r
    roots=[]
    for a,b in zip(zs,zs[1:]):
        sign=inside(a)
        if sign==inside(b):continue
        for _ in range(48):
            m=(a+b)/2
            if inside(m)==sign:a=m
            else:b=m
        t=((a+b)*.5+tmid)/mag
        hit=add(v,d,t*mag)
        lateral=add(hit,axis,-dot(hit,axis))
        roots.append((t,unit(add(hit,unit(lateral),-R))))
    return roots
def ballref(v,d,limit,r):
    a,b,c=dot(d,d),dot(d,v),dot(v,v)-r*r
    discr=b*b-a*c
    if discr<=1e-15:return []
    t=math.sqrt(discr)
    return [(s,unit(add(v,d,s))) for s in [(-b-t)/a,(-b+t)/a] if 0<s<limit]
def q(v):return V(*(round(i*Q) for i in v))
def val(v):return scale(v.xyz(),1/Q)
def trial(obj,kind,ct,requests,answers):
    data={'rays':ct,'mismatches':0,'large_distance':0,'matched_hits':0,'reference_hits':0}
    diffs=[];angle=[];examples=[];surface_errors=[];lengths=[]
    seed=random.Random(900+ct+len(kind))
    rand=seed.uniform
    def direction():
        phi=rand(0,math.tau)
        z=rand(-1,1);r=math.sqrt(max(0,1-z*z))
        return r*math.cos(phi),r*math.sin(phi),z
    for i in range(ct):
        a=(0,0,1) if i%8==0 else direction()
        u=unit(cross(a,direction()))
        theta=rand(-math.pi,math.pi)
        n=add(scale(u,math.cos(theta)),a,math.sin(theta))
        R=round(rand(.66,1.50)*Q)/Q
        r=round(rand(.19,.455)*Q)/Q
        ring=kind.startswith('torus')
        if not ring:r=round(rand(.06,2.9)*Q)/Q
        center=scale(direction(),rand(0,2))
        local=scale(u,R) if ring else (0,0,0)
        target=add(local,n,r)
        L=12
        if kind.endswith('tangent'):
            # A random tangent with small positive or negative offsets.
            d=unit(cross(n,direction()))
            o=add(add(target,n,rand(-5,5)/Q),d,-rand(.05,5.4))
        elif kind.endswith('interior'):
            d=direction()
            o=add(local,n,r*rand(.01,.99))
        elif kind.endswith('bias'):
            side=seed.choice((-1,1))
            o=add(target,n,side*12/Q)
            d=direction()
            if side*dot(n,d)<0:d=scale(d,-1)
        elif kind.endswith('clipped'):
            o=scale(direction(),rand(2.1,8))
            d=unit(add(add(target,direction(),rand(0,.9)),o,-1))
            L=rand(.5,9)
        else:
            o=scale(direction(),rand(3,10))
            d=unit(add(scale(direction(),rand(.05,3.7)),o,-1))
        D=q(d);O=q(add(o,center));A=q(a);K=q(center);N=V()
        d=val(D);o=add(val(O),val(K),-1);a=val(A)
        mx=round(L*Q)
        if ring:
            roots=torusref(o,d,mx/Q,a,R,r)
            t=obj.torus(O,D,mx,N,K,A,round(R*Q),round(r*Q))
        else:
            roots=ballref(o,d,mx/Q,r)
            t=obj.sphere(O,D,mx,N,K,round(r*Q))
        assert 1<=t<=mx
        requests.extend(struct.pack('<16i',*O.xyz(),*D.xyz(),mx,*K.xyz(),*A.xyz(),round(R*Q),round(r*Q),ring))
        answers.append((t,*N.xyz()))
        # Closest representable event in the open line interval.
        visible=[(z,w) for z,w in roots if .5<z*Q<mx-.5]
        truth=visible[0] if visible else None
        data['reference_hits']+=bool(truth)
        if (t<mx)!=bool(truth):data['mismatches']+=1
        if t<mx:
            at=add(o,d,t/Q)
            if ring:
                h=dot(at,unit(a));rho=math.sqrt(max(0,dot(at,at)-h*h))
                surface=math.hypot(rho-R,h)-r
            else:surface=math.sqrt(dot(at,at))-r
            surface_errors.append(abs(surface)*Q)
            lengths.append(abs(math.sqrt(dot(val(N),val(N)))-1))
            if truth:
                data['matched_hits']+=1
                diffs.append(abs(truth[0]*Q-t))
                angle.append(math.degrees(math.acos(min(1,max(-1,dot(unit(val(N)),truth[1]))))))
                if diffs[-1]>4:data['large_distance']+=1
        if len(examples)<4 and ((t<mx)!=bool(truth) or (truth and abs(truth[0]*Q-t)>4)):
            examples.append(dict(O=O.xyz(),D=D.xyz(),L=mx,C=K.xyz(),A=A.xyz(),R=R,r=r,c=t,roots=[t*Q for t,n in roots]))
    for name,values in [('distance_Q12',diffs),('angle_degrees',angle),('surface_Q12',surface_errors),('unit_length',lengths)]:
        if values:
            values.sort()
            data[name]={k:round(x,8) for k,x in [('max',values[-1]),('mean',sum(values)/len(values)),('p99',values[int(.99*len(values))])]}
    print(kind, 'rays',ct, 'hit/miss differences',data['mismatches'],
          'max paired travel difference',data.get('distance_Q12',{}).get('max','-'))
    if ct>=1000:
        assert data['mismatches']<=max(1,ct//(500 if kind.endswith('tangent') else 2000))
        assert data['large_distance']<=max(1,ct//500)
        assert data['distance_Q12']['p99']<=1
        assert data['angle_degrees']['p99']<=.25
        assert data['surface_Q12']['max']<=2
        assert data['unit_length']['max']<=.001
    data['examples']=examples
    return data
def cartridge(requests,answers,out):
    base=ROOT.parent
    (base/'build').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=base/'build',prefix='solids-') as td:
        folder=Path(td)
        (folder/'cases.bin').write_bytes(requests)
        (folder/'cases.s').write_text(f"""
.section .rodata
.balign 4
.global count
count: .word {len(answers)}
.global requests
requests: .incbin "{folder.relative_to(base)}/cases.bin"
""")
        # Keep all objects independent of the scene ROM and its build products.
        recipe="""include Makefile
B := """+str(folder.relative_to(base))+"""
probe:
	$(CC) $(FLAGS) -c lab/solids.c -o $(B)/math.o
	$(CC) $(FLAGS) -c lab/solids_probe.c -o $(B)/driver.o
	$(CC) $(ARM) -c $(B)/cases.s -o $(B)/cases.o
	$(CC) $(ARM) -c src/boot.s -o $(B)/boot.o
	$(CC) $(ARM) -c src/runtime.s -o $(B)/div.o
	$(CC) $(FLAGS) -c src/runtime.c -o $(B)/memory.o
	$(LDARM) --threads=1 -T lab/cart.ld --gc-sections $(B)/*.o -o $(B)/probe.elf
	python3 -IB lab/pack.py $(B)/probe.elf $(B)/probe.gba
	$(CC) $(MGBA) lab/solids_probe.c .local/libmgba.a -framework CoreFoundation -o $(B)/probe
"""
        subprocess.run(['make','-s','-f','-','probe'],input=recipe,text=True,cwd=base,check=True)
        rom=folder/'probe.gba'
        result=subprocess.check_output([folder/'probe',rom,str(len(answers))],timeout=120)
        assert len(result)==len(answers)*20
        records=iter(struct.iter_unpack('<iiiiI',result))
        i=0
        for name,data in out.items():
            costs={'hit':[],'miss':[]}
            for j in range(data['rays']):
                rec=next(records)
                assert rec[:4]==answers[i],(name,j,rec,answers[i])
                costs['hit' if any(rec[1:4]) else 'miss'].append(rec[-1])
                i+=1
            summary={}
            for key,times in costs.items():
                if not times: continue
                times.sort()
                summary[key]={'mean':round(sum(times)/len(times),2),
                    'p99':times[int(len(times)*.99)],'max':times[-1]}
            data['emulated_probe_cycles']=summary
            print(name,summary)
        out['arm_probe']={'records_compared':i,'bitwise_differences':0,
            'rom_sha256':hashlib.sha256(rom.read_bytes()).hexdigest(),
            'records_with_cycles_sha256':hashlib.sha256(result).hexdigest(),
            'solids_sha256':hashlib.sha256((ROOT/'solids.c').read_bytes()).hexdigest()}

def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('--count',type=int,default=5000)
    cli.add_argument('--out',type=Path)
    cli.add_argument('--san',action='store_true')
    cli.add_argument('--arm',action='store_true',help='also build a separate test cartridge and compare each distance and normal in mGBA')
    requests=bytearray()
    answers=[]
    args=cli.parse_args()
    if not 0<args.count<=50000:cli.error('use 1..50000 rays per trial')
    out={}
    with tempfile.TemporaryDirectory() as td:
        lib=Path(td)/'primitives.so'
        # Avoid ABI-specific placement of V by value across the register/stack split.
        helper=Path(td)/'access.c'
        helper.write_text("""
#include "lab.h"
int shoot_t(const V *v,const V *d,int l,V *n,const V *c,const V *a,int R,int r){
    return torus(*v,*d,l,n,*c,*a,R,r);
}
int shoot_s(const V *v,const V *d,int l,V *n,const V *c,int r){
    return sphere(*v,*d,l,n,*c,r);
}
""")
        cmd=['clang','-I',str(ROOT),str(helper),'-O2','-fPIC','-shared','-Wall','-Werror',str(ROOT/'solids.c'),'-o',str(lib)]
        if args.san:cmd+=['-fsanitize=undefined,bounds','-fsanitize-trap=all']
        subprocess.run(cmd,check=True)
        obj=C.CDLL(str(lib))
        p=C.POINTER(V)
        common=[p,p,C.c_int,p,p]
        obj.torus=obj.shoot_t
        obj.sphere=obj.shoot_s
        obj.sphere.argtypes=common+[C.c_int]
        obj.torus.argtypes=common+[p,C.c_int,C.c_int]
        for prim in ['sphere','torus']:
            for test in ['random','interior','bias','clipped','tangent']:
                kind=prim+'_'+test
                out[kind]=trial(obj,kind,args.count,requests,answers)
        # Exact centre bore; through both lobes; within glass; and air miss.
        for x,z,expect in [(0,-3,None),(1,-3,2.75),(1,0,.25),(1.5,-3,None)]:
            t=obj.torus(q((x,0,z)),V(0,0,Q),12*Q,None,V(),V(0,0,Q),Q,Q//4)
            assert t==(round(expect*Q) if expect else 12*Q),(x,z,t)
        for start,expect in [(-3,1.75),(-1,0.25),(0,.75),(1,.25),(2,None)]:
            t=obj.torus(q((start,0,0)),V(Q,0,0),12*Q,None,V(),V(0,0,Q),Q,Q//4)
            assert t==(round(expect*Q) if expect else 12*Q),(start,t)
    if args.arm:cartridge(requests,answers,out)
    if args.out:args.out.write_text(json.dumps(out,indent=2)+'\n')
if __name__=='__main__':main()
