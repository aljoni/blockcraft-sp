"""Compile a bent, self-crossing tube with a reversed seam. No camera or shading."""
import math
import sys
from collections import defaultdict, Counter

Q = 4096
U = 48   # entries around a section
S = 512  # 1/8 laboratory unit
DIMS = (20, 27, 16)
LOW = (-5120, 0, -4096)
MARGIN = 4
# The outside rises vertically from the rounded lip. On the shoulder its
# centre and radius both change. The upper return uses an exact semicircle.
# The narrower descending branch enters the shoulder then widens inside.
SEG = (10, 25, 25, 27, 7, 13)
ROWS = sum(SEG)
PI = math.pi

def smooth(x): return x*x*(3-2*x)

def ring(p):
    # Return centre x,y, and two perpendicular radius vectors (ax,ay,0),(0,0,r).
    # p=0 at bottom outer wall, p=ROWS back at that wall facing the other way.
    for j,count in enumerate(SEG):
        if p<=count: break
        p-=count
    t=p/count
    if j==0:
        r=.886+.072*smooth(t)
        return -.179,.211+.572*t,r,0,r
    if j==1:
        k=smooth(t)
        r=.958-.748*k
        return -.179-.435*k,.783+1.551*t,r,0,r
    if j==2:
        c=math.cos(PI*t)
        s=math.sin(PI*t)
        return .108-.722*c,2.334+.722*s,.210*c,-.210*s,.210
    if j==3:
        k=smooth(t)
        r=.210+.045*k
        return .830-1.009*k,2.334-1.784*t,-r,0,r
    if j==4:
        r=.255+.239*smooth(t)
        return -.179,.550-.339*t,-r,0,r
    r=.690-.196*math.cos(PI*t)
    return -.179,.211-.196*math.sin(PI*t),-r,0,r

def diff(a,b): return tuple(x-y for x,y in zip(a,b))
def cross(a,b): return tuple(a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3] for i in range(3))
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def quant(a): return tuple(round(x*Q) for x in a)

def vertex(k,i):
    r=ring(k)
    c,s=math.cos(i*2*PI/U),math.sin(i*2*PI/U)
    def pos(t):return t[0]+t[2]*c,t[1]+t[3]*c,t[4]*s
    # Outside section at p=0 and descending section at p=ROWS share vertical
    # tangent direction up to sign. Sample either side in the interior.
    dy=diff(pos(ring(min(k+.001,ROWS))),pos(ring(max(0,k-.001))))
    dv=(-r[2]*s,-r[3]*s,r[4]*c)
    n=cross(dy,dv)
    length=math.sqrt(dot(n,n))
    assert length>1e-7
    return quant(pos(r)),quant([v/length for v in n])

def build():
    rings=[[vertex(k,i) for i in range(U)] for k in range(ROWS+1)]
    for i,(p,n) in enumerate(rings[-1]):
        first,n0=rings[0][(U//2-i)%U]
        assert p==first and dot(n,n0)<-4095**2
    triangles=[]
    cell=[[] for _ in range(math.prod(DIMS))]
    edges=defaultdict(list)
    # Identity at the reversed seam belongs to the same abstract triangle
    # complex. At a self-crossing, only positions cross, never indices.
    def index(k,i):
        return ((U//2-i)%U if k==ROWS else k*U+i%U)
    maxdet=0
    for k in range(ROWS):
        for i in range(U):
            for pattern in (((0,0),(1,0),(0,1)), ((1,1),(0,1),(1,0))):
                p,n=zip(*(rings[k+dk][(i+di)%U] for dk,di in pattern))
                ids=[index(k+dk,i+di) for dk,di in pattern]
                for a,b in zip(ids,ids[1:]+ids[:1]):
                    edges[min(a,b),max(a,b)].append((len(triangles),1 if a<b else -1))
                e=diff(p[1],p[0])
                f=diff(p[2],p[0])
                fn=cross(e,f)
                maxdet=max(maxdet,sum(map(abs,fn))*4100)
                assert all(dot(fn,v)>0 for v in n), (k,i)
                ranges=[]
                for axis,coords in enumerate(zip(*p)):
                    lo=(min(coords)-LOW[axis]-MARGIN)//S
                    hi=(max(coords)-LOW[axis]+MARGIN)//S
                    assert 0<=lo<=hi<DIMS[axis]
                    ranges.append(range(lo,hi+1))
                for z in ranges[2]:
                    for y in ranges[1]:
                        for x in ranges[0]:
                            cell[(z*DIMS[1]+y)*DIMS[0]+x].append(len(triangles))
                triangles.append(p[0]+e+f+n[0]+diff(n[1],n[0])+diff(n[2],n[0]))
    assert maxdet<2**31 and len(triangles)<65536
    assert len(edges)*2==3*len(triangles) and all(len(v)==2 for v in edges.values())
    assert ROWS*U-len(edges)+len(triangles)==0
    links=defaultdict(list)
    for (a,u),(b,v) in edges.values():
        links[a].append((b,-u*v))
        links[b].append((a,-u*v))
    orientation={0:1}
    todo=[0]
    conflict=False
    while todo:
        i=todo.pop()
        for j,sign in links[i]:
            target=orientation[i]*sign
            if j in orientation:
                if target!=orientation[j]:conflict=True
            else:
                orientation[j]=target
                todo.append(j)
    assert len(orientation)==len(triangles) and conflict
    return triangles,cell,maxdet

def write_array(f,decl,rows,cols):
    f.write(decl+' = {\n')
    for j in range(0,len(rows),cols):
        f.write(','.join(map(str,rows[j:j+cols]))+',\n')
    f.write('};\n')

def compile_geometry(path):
    tri,cells,maxdet=build()
    refs=[]
    prefixes=[]
    for bucket in cells:
        prefixes.append(len(refs))
        refs.extend(bucket)
    prefixes.append(len(refs))
    with open(path,'w',encoding='ascii') as f:
        f.write('#define KX %d\n#define KY %d\n#define KZ %d\n'%DIMS)
        f.write('#define KX0 (%d)\n#define KY0 (%d)\n#define KZ0 (%d)\n'%LOW)
        f.write('static const int16_t ktri[][18] = {\n')
        for rec in tri:f.write('{'+','.join(map(str,rec))+'},\n')
        f.write('};\n')
        write_array(f,'static const uint16_t kref[]',refs,16)
        write_array(f,'static const uint32_t kstart[]',prefixes,12)
        write_array(f,'static const uint32_t kinv[]',[0]+[((1<<30)+d//2)//d for d in range(1,4101)],12)
    print('Klein: %d vertices, %d triangles, %d cells, %d references, peak bin %d, geometry %d bytes, det bound %d' %(
         ROWS*U,len(tri),len(cells),len(refs),max(map(len,cells)),
         36*len(tri)+2*len(refs)+4*len(prefixes)+4101*4,maxdet))

if __name__=='__main__':
    compile_geometry(sys.argv[1] if len(sys.argv)>1 else 'build/klein.inc')
