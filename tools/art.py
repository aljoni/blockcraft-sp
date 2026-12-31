"""Estuary. Original 16x16 face patterns, colour keys, sky and fixed point tables."""
from math import sin,cos,pi,atan,sqrt
import random
out=open('build/art.inc','w')
def table(t,name,values):
    def row(v):
        if type(v)==list:return '{'+','.join(row(a) for a in v)+'}'
        return str(v)
    print('const '+t+' '+name+'='+row(values)+';',file=out)
def col(h):return tuple(bytes.fromhex(h))
def mix(a,b,w):
    w=max(0,min(1,w))
    return tuple(x+(y-x)*w for x,y in zip(a,b))
def rgb(c):
    return sum(max(0,min(31,int(x/8)))<<(5*i) for i,x in enumerate(c))
def scale(a,m):return tuple(x*y for x,y in zip(a,m))
def grad(keys,n):
    a=[col(i) for i in keys.split()]
    return [mix(a[int(i)],a[int(i)+1],i%1) for i in (j*(len(a)-1.00001)/(n-1) for j in range(n))]
materials=list(map(col,'2b324e 93bf4b b87548 97949a f3d389 38b4bd 9a5f34 4f9942 e1a25d c35c43 f7fffe ffbd3c f9a53b b65e3a 2e7871 79768a'.split()))
def pal(t):
    # Dawn 0, high sun 32, sunset 64, midnight 96.
    s=sin(t*pi/64); day=max(0,min(1,.5+s*1.8)); dusk=max(0,1-abs(s)*2.65)
    sky=mix(mix(col('0b1538'),col('368ace'),day),col('4f529a'),dusk)
    horizon=mix(mix(col('52648d'),col('ffefca'),day),col('ff9668'),dusk)
    fog=mix(horizon,sky,.27)
    light=mix(mix((.34,.42,.62),(1.02,1,.96),day),(1.13,.67,.55),dusk)
    shadow=mix(col('14132b'),col('293256'),day)
    p=list(map(col,'0c1c31 122037 243752 37536b 466770 668b99 8db3be cce2dc ff9650 ffcc63 fff3d4 ffffff 62e3bd 379f9f ee725e 784867'.split()))
    for i,c in enumerate(materials):
        for j in range(12):
            if i==11:
                v=mix(col('d05325'),col('fff9bc'),j/6)
            else:
                v=mix(shadow,scale(c,light),min(1,(j+.4)/6.2))
                if j==7:v=mix(v,scale(col('fffac4'),light),.29)
                if j>=8:v=mix(mix(shadow,v,.67 if j%2==0 else .97),fog,[.18,.21,.47,.5][j-8])
            p.append(v)
    p+=[mix(horizon,sky,(i/23)**.73) for i in range(24)]
    p+=[mix(fog,scale(col('516d97'),light),i/12) for i in range(1,9)]
    p+=[mix(sky,mix(col('7884aa'),col('fffce8'),day),.36+.09*i) for i in range(7)]
    p+=[mix(horizon,col('fffaaf') if day>.25 else col('d9fbff'),i/8) for i in range(1,10)]
    assert len(p)==256
    return list(map(rgb,p))
table('u16','palettes[128][256]',[pal(t) for t in range(128)])
rng=random.Random(9611)
def tile(m,side):
    pixels=[]
    for v in range(16):
        for u in range(16):
            k=rng.randrange(9)
            a=(k>6)-(k==0)
            if m==1:
                if side and v>2+(u*7%5)//2:
                    a=12-1+a
                elif (u+v*5)%23==2:a=-1
            if m in (3,15):
                a+=((u//5+v//4)%2)-1
                if (v+(u//4)*2)%13==0:a=-2
            if m==4:a+=int(v%6==1)
            if m==5:a=1 if (v*7+u//5)%13==2 else -int((v+u//9)%6==0)
            if m==6:
                if side:a+=((u*3+v//10)%5)//2-1
                else:a+=int(sqrt((u-7)**2+(v-8)**2))%3-1
            if m in (7,14):a+=(u//2*9+v//3*5)%3-1
            if m==8:a=-2 if v%4==0 or (u+v//4*8)%16==1 else a+int(v%4==1)
            if m==9:a=-2 if v%5==0 or (u+v//5*4)%8==0 else a
            if m==11:a=-4 if u in (0,15) or v in (0,15) else 2
            if m==12:a=1 if (u//3+v//4)%3 else -2
            if m==13:a=(v//3)%3-1
            if a<8:a=max(-2,min(2,a))
            pixels.append(a)
    return pixels
table('int8_t','grain[32][256]',[tile(i%16,i//16) for i in range(32)])
table('int16_t','sine[1024]',[round(sin(i*pi/512)*4096) for i in range(1024)])
table('int16_t','angles[240]',[round(atan((i-119.5)/144)*512/pi) for i in range(240)])
table('u32','inv[12289]',[int(144*16384/max(9,i)) for i in range(12289)])
table('u32','delta[6145]',[(1<<24)//i if i else 1<<26 for i in range(6145)])
table('int','slope[1024]',[int(144*8192/(i-511.5)) for i in range(1024)])
def ridge(i,k):
    return round(12+sum(sin((i+13*k)*pi*j/512+k*j)*a for a,j in [(5,6),(4,13),(2.8,24),(2,47),(1,86),(.7,204)]))
table('int8_t','ridges[3][1024]',[[ridge(i,k) for i in range(1024)] for k in range(3)])
