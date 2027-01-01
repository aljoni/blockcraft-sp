"""Independent host tests of exact mesh intersections; no rendered pixels."""
from pathlib import Path
import math
import tempfile
import subprocess
import runpy

REF = r"""
#include "lab.h"
#include "klein.inc"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#define COUNT ((int)(sizeof ktri / sizeof ktri[0]))
typedef struct { double n[3]; int a,b; } Face;
static Face planes[COUNT];

static void planes_init(void){
    for(int i=0;i<COUNT;i++){
        int axis=0;
        for(int j=0;j<3;j++){
            const int16_t *e=ktri[i]+3,*f=e+3;
            int a=(j+1)%3,b=(j+2)%3;
            planes[i].n[j]=(double)e[a]*f[b]-(double)e[b]*f[a];
            if(fabs(planes[i].n[j])>fabs(planes[i].n[axis]))axis=j;
        }
        planes[i].a=(axis+1)%3;planes[i].b=(axis+2)%3;
    }
}
/* Intersect each plane in double precision, project the hit onto the two
 * strongest axes, then evaluate barycentric coordinates in that projection.
 * Independent of the ROM's determinants, grid traversal and span clips. */
static int reference(V o,V d,int limit,double *out,int *ties){
    int q[3]={o.x,o.y,o.z},r[3]={d.x,d.y,d.z};
    int best=limit;
    *ties=0;
    for(int i=0;i<COUNT;i++){
        Face *p=planes+i;
        const int16_t *v=ktri[i];
        const double *n=p->n;
        double den=n[0]*r[0]+n[1]*r[1]+n[2]*r[2];
        if(!den)continue;
        double t=(n[0]*(v[0]-q[0])+n[1]*(v[1]-q[1])+n[2]*(v[2]-q[2]))/den;
        if(t*4096<.5 || t*4096>=best+.5)continue;
        int a=p->a,b=p->b;
        double x=q[a]-v[a]+t*r[a],y=q[b]-v[b]+t*r[b];
        double area=n[3-a-b];
        double u=(x*v[b+6]-y*v[a+6])/area;
        double w=(y*v[a+3]-x*v[b+3])/area;
        if(u< -1.e-10||w< -1.e-10||u+w>1.0000000001)continue;
        int hit=(int)floor(t*4096+.5);
        if(hit==best){(*ties)++;continue;}
        best=hit;*ties=0;
        for(int j=0;j<3;j++)out[j]=v[9+j]+u*v[12+j]+w*v[15+j];
    }
    return best;
}
static unsigned rnd=4217;
static int random_i(int lo,int hi){
    rnd=rnd*1664525u+1013904223u;
    return lo+(int)(((uint64_t)(hi-lo+1)*rnd)>>32);
}
static V towards(V o,V p) {
    double x=p.x-o.x,y=p.y-o.y,z=p.z-o.z;
    double mag=sqrt(x*x+y*y+z*z);
    if(!mag)return(V){0,4096,0};
    return(V){lround(x*4096/mag),lround(y*4096/mag),lround(z*4096/mag)};
}
static double longest=0,maxangle=0;
static int compared,hits,tied,inside;
extern unsigned cell_visits,triangle_tests;
extern int klein_counted(V,V,int,V*);
static unsigned peak_visits,peak_tests,without_visit;
static void check(V o,V d,int limit){
    double ideal[3]={0};
    V n={0};
    int ties=0,t=reference(o,d,limit,ideal,&ties);
    int got=klein(o,d,limit,&n);
    unsigned before=cell_visits,before_tests=triangle_tests;
    int counter=klein_counted(o,d,limit,NULL);
    unsigned nc=cell_visits-before,nt=triangle_tests-before_tests;
    if(!nc)without_visit++;
    if(nc>peak_visits)peak_visits=nc;
    if(nt>peak_tests)peak_tests=nt;
    if(t!=got || got!=klein(o,d,limit,NULL) || got!=counter) {
        fprintf(stderr,"distance mismatch %d %d | %d %d %d | %d %d %d | limit %d\n",got,t,o.x,o.y,o.z,d.x,d.y,d.z,limit);
        exit(1);
    }
    compared++;
    if(t<limit){
        hits++;
        if(o.x> -5120&&o.x<5120&&o.y>=0&&o.y<13824&&o.z> -4096&&o.z<4096)inside++;
        double a=sqrt((double)n.x*n.x+n.y*n.y+n.z*n.z);
        double normerr=fabs(a-4096);
        if(normerr>longest)longest=normerr;
        if(n.x*d.x+n.y*d.y+n.z*d.z>0 || normerr>3)exit(2);
        if(ties)tied++;
        else{
            double b=sqrt(ideal[0]*ideal[0]+ideal[1]*ideal[1]+ideal[2]*ideal[2]);
            double c=fabs(n.x*ideal[0]+n.y*ideal[1]+n.z*ideal[2])/(a*b);
            double angle=acos(fmin(c,1.0))*57.29577951308232;
            if(angle>maxangle)maxangle=angle;
            if(angle>.12)exit(3);
        }
    }
}
int main(void){
    planes_init();
    for(int i=0;i<7500;i++){
        V p={random_i(-6000,6000),random_i(-1000,14400),random_i(-4400,4400)};
        V eye={random_i(-256,256),random_i(6700,9100),-24576};
        V in={random_i(-5119,5119),random_i(0,13700),random_i(-4095,4095)};
        V far={random_i(-98304,98304),random_i(-98304,98304),random_i(-98304,98304)};
        check(eye,towards(eye,p),100000);
        check(in,towards(in,p),random_i(50,21000));
        check(far,towards(far,p),196608);
    }
    for(int i=0;i<1250;i++){
        /* Exact cell boundaries and axes. */
        V v={512*random_i(-10,10),512*random_i(0,27),512*random_i(-8,8)};
        check(v,(V){4096,0,0},55000);
        check(v,(V){0,-4096,0},55000);
        check(v,(V){0,0,4096},55000);
        check(v,(V){2896,-2896,0},55000);
        check(v,(V){-2365,2365,-2365},55000);
    }
    for(int i=0;i<COUNT;i+=11) {
        const int16_t *f=ktri[i];
        /* Aim directly at shared vertices to exercise inclusive edges. */
        V from={f[0],f[1],-24576};
        check(from,(V){0,0,4096},62000);
        V row={f[0],22000,f[2]};
        check(row,(V){0,-4096,0},62000);
    }
    printf("%d rays against all %d triangles. Exact Q12 distances including misses. Hits %d, within grid %d, rounded ties %d\n",
           compared,COUNT,hits,inside,tied);
    printf("Cell visits %u (peak %u, no visits %u). Triangle tests %u (peak %u) vs exhaustive %u.\n",
           cell_visits,peak_visits,without_visit,triangle_tests,peak_tests,COUNT*compared);
    printf("Maximum normal length error %.6f Q12 counts. Maximum untied normal-axis error %.6f degrees.\n",longest,maxangle);
}
"""

def main():
    ops=runpy.run_path('lab/klein.py')
    triangles,cells,maxdet=ops['build']()
    assert max(max(abs(v) for v in tri[3:9]) for tri in triangles)<=512
    assert max(sum(abs(t[3+i])*(abs(t[6+(i+1)%3])+abs(t[6+(i+2)%3])) for i in range(3))*4100 for t in triangles)<2**31
    print('Two neighbours per edge, connected, Euler characteristic 0, global winding impossible.')
    print('Klein vertices',len(triangles)//2,'triangles',len(triangles),'cells',len(cells),'nonempty',sum(bool(b) for b in cells),'peak',max(map(len,cells)),'det bound',maxdet)
    # In the plane z=0, outer-right and descending tube edges are literal
    # mesh polylines. Locate their crossings by linear interpolation.
    crossings=[]
    U=ops['U']
    for side in (0,U//2):
        for i in range(35):
            for j in range(60,87):
                def xy(k,which):
                    return [n/4096 for n in ops['vertex'](k,which)[0][:2]]
                a,b=xy(i,0),xy(i+1,0)
                c,d=xy(j,side),xy(j+1,side)
                m=(b[0]-a[0])/(b[1]-a[1]);n=(d[0]-c[0])/(d[1]-c[1])
                if m==n:continue
                y=(c[0]-a[0]+m*a[1]-n*c[1])/(m-n)
                if a[1]<y<b[1] and d[1]<y<c[1]:
                    crossings.append((a[0]+m*(y-a[1]),y))
    assert len(crossings)==2,crossings
    print("Outer and return tube section crossings (x,y) at z=0:",crossings)
    maxerr=0
    for j,t in enumerate(triangles):
        k,i=divmod(j//2,U)
        frac=2/3 if j%2 else 1/3
        x,y,ax,ay,r=ops['ring'](k+frac)
        a=(i+frac)*2*math.pi/U
        exact=(x+ax*math.cos(a),y+ay*math.cos(a),r*math.sin(a))
        flat=[(t[h]+(t[3+h]+t[6+h])/3)/4096 for h in range(3)]
        maxerr=max(maxerr,math.dist(exact,flat))
    print('Sampled parametric triangle centroid discrepancy max %.8f scene units'%maxerr,flush=True)
    with tempfile.TemporaryDirectory() as root:
        p=Path(root)
        (p/'check.c').write_text(REF)
        # Count candidates in a temporary instrumented duplicate of the same
        # function. Compare the unmodified kernel, the duplicate and the oracle.
        counted=Path('lab/klein.c').read_text()
        for seek,add in (('KU from=kstart[idx]', 'cell_visits++;'),
                         ('const int16_t *a=ktri[', 'triangle_tests++;')):
            assert counted.count(seek)==1
            counted=counted.replace(seek,add+seek)
        (p/'counted.c').write_text('#define klein klein_counted\nunsigned cell_visits,triangle_tests;\n'+counted)
        ops['compile_geometry'](p/'klein.inc')
        subprocess.run(['clang','-std=c11','-Wall','-Werror','-O2','-ffp-contract=off','-fsanitize=undefined,bounds','-fno-sanitize-recover=all','-Ilab','-I'+str(p),str(p/'check.c'),str(p/'counted.c'),'lab/klein.c','-lm','-o',str(p/'check')],check=True)
        subprocess.run([str(p/'check')],check=True)
if __name__=='__main__':main()
