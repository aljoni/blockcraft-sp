"""Geometry, lens samples, colour transfer and fixed-point tables. No radiance maps."""
import math,json,hashlib,sys
from pathlib import Path
from math import sin,cos,pi,sqrt
Q=4096
out=open("build/survey.inc","w")
def emit(s):print(s,file=out)
def q(a):return round(a*Q)
def vec(v):return '{'+','.join(str(q(c)) for c in v)+'}'
def unit(v):return [c/math.hypot(*v) for c in v]
def series(name,values,per=24):
    emit('static const '+name+'={')
    for i in range(0,len(values),per):
        emit(','.join(str(x) for x in values[i:i+per])+',')
    emit('};')
def halton(i,b):
    a=0; t=1
    while i:
        i,n=divmod(i,b); t/=b; a+=n*t
    return a
scenes=json.load(open('lab/scenes.json'))
emit('#ifdef DESK')
series('char labels[][20]',[json.dumps(s['name']) for s in scenes],1)
emit('#else')
code=hashlib.sha256(b''.join(Path('lab/'+p).read_bytes() for p in ['optics.c','lab.h','solids.c','klein.c','klein.py','prepare.py','desk.c'])).digest()
emit('static const Scene scenes[]={')
for s in scenes:
    key=hashlib.sha256(code+json.dumps(s,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    objs=[]
    for kind,mat,*params in s['objects']:
        v,r,m,n=(params+[None]*4)[:4]
        v=v or [0,0,0]; n=unit(n or [0,1,0])
        if kind=='ring':
            bottom=v[1]-r*sqrt(1-n[1]**2)-m
            if abs(bottom)<.03:v[1]-=bottom-.002
        objs.append('{%s,%s,%s,%s,%s,%s}'%(vec(v),vec(n),q(r or 0),q(m or 0),kind.upper(),mat.upper()))
    f=unit([a-b for a,b in zip(s['target'],s['eye'])])
    assert f[0]==0
    emit('{"%s",%s,%s,%d,%d,%d,%d,%d,%d,%d,0x%su,%d,{%s}},'%(s['name'],vec(s['eye']),vec(f),q(s['focus']),s['lens'],q(s['aperture']),q(s['sun'][0]),q(s['sun'][1]),s['seed'],s['set'],key[:8],len(objs),','.join(objs)))
emit('};')
samples=[]
for i in range(1,257):
    a=halton(i,5)*2*pi;r=sqrt(halton(i,7))
    samples.append('{'+','.join(str(q(k)) for k in [halton(i,2)-.5,halton(i,3)-.5,r*cos(a),r*sin(a),2*halton(i,11)-1,2*halton(i,13)-1])+ '}')
series('Sample series[]',samples,4)
series('int16_t wave[1024]',[q(sin(2*pi*i/1024)) for i in range(1024)])
# 12 bits per channel. Extended soft compression and display transfer in 1/256 index units.
def tone(x):
    x*=1.2
    return round(7936*min(1,max(0,(x*(2.51*x+0.03)/(x*(2.43*x+0.59)+0.14))))**(1/2.2))
series('uint16_t film[4096]',[tone(i/256) for i in range(4096)])
series('uint16_t trans[256]',[q(math.exp(-i/64)) for i in range(256)])
series('uint32_t rec[129]',[0]+[round((1<<20)/i) for i in range(1,129)])
emit('#endif')
