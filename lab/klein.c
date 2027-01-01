/* Klein immersion. Geometry and the grid of bucket offsets live in ROM.
 * Limit, origin, direction, distance and the incident-facing normal use Q12.
 * See klein.md and the exhaustive double-precision comparison in klein_test.py. */
#include "lab.h"
#include "klein.inc"
typedef int64_t KI;
typedef uint32_t KU;
typedef struct { int p, speed, step, edge, t; KU inv; } Axis;
enum { KMAX = 48*4096 };
static inline int crossing(int delta, KU inv) {
    return (int)(((KI)delta*inv)>>18);
}
static inline int slab(Axis *a, int p, int d, int size, int stride,
                       int *first, int *last) {
    int length=size*512;
    if (d<0) { d=-d; p=length-p; stride=-stride; }
    if (p>=length || (!d && p<0)) return 0;
    KU inv=kinv[d];
    if (d) {
        int begin=crossing(-p,inv);
        int finish=crossing(length-p,inv)+2;
        if (begin>*first) *first=begin;
        if (finish<*last) *last=finish;
    }
    a->p=p;a->speed=d;a->step=stride;a->inv=inv;
    return *last>*first;
}
static inline int enter(Axis *a,int start,int size) {
    int i=(a->p+((a->speed*start)>>12))>>9;
    if(i<0)i=0;
    if(i>=size)i=size-1;
    a->edge=(i+1)*512-a->p;
    a->t=a->inv?crossing(a->edge,a->inv):KMAX+1;
    return a->step<0?size-1-i:i;
}
static inline void next_cell(Axis *a) {
    a->edge+=512;
    a->t=crossing(a->edge,a->inv);
}
/* Non-negative numerator; rounded Q12 quotient. No 64-bit division runtime. */
static HOT int quotient(KI n,int divisor) {
    n=n*4096+divisor/2;
    KI b=(KI)divisor<<17;
    int answer=0;
    do {
        answer+=answer;
        if(n>=b){n-=b;answer++;}
        b>>=1;
    } while(b>=divisor);
    return answer;
}
static inline V read3(const int16_t *a) {return (V){a[0],a[1],a[2]};}
static inline V cross3(V a,V b) {
    return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static inline int dot3(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline KI dot64(V a,V b){return (KI)a.x*b.x+(KI)a.y*b.y+(KI)a.z*b.z;}
static inline int knorm(int c,int scale) {return (c*scale+4096)>>13;}
static inline V knormal(const int16_t *a,int u,int v,V d) {
    V n={a[9]+((u*a[12]+v*a[15]+2048)>>12),
         a[10]+((u*a[13]+v*a[16]+2048)>>12),
         a[11]+((u*a[14]+v*a[17]+2048)>>12)};
    /* Project a near-unit interpolant onto the unit sphere in two steps. */
    for(int i=0;i<2;i++){
        int scale=12288-((dot3(n,n)+2048)>>12);
        n=(V){knorm(n.x,scale),knorm(n.y,scale),knorm(n.z,scale)};
    }
    return dot3(n,d)>0?(V){-n.x,-n.y,-n.z}:n;
}
int HOT klein(V o,V d,int limit,V *normal){
    /* Signed cross products use the Q12 bounds guaranteed by klein.py. */
    if(limit<2 || (unsigned)o.x+98304u>196608u ||
       (unsigned)o.y+98304u>196608u || (unsigned)o.z+98304u>196608u ||
       (unsigned)d.x+4100u>8200u || (unsigned)d.y+4100u>8200u ||
       (unsigned)d.z+4100u>8200u)return limit;
    int first=1, best=limit<KMAX?limit:KMAX, last=best;
    Axis x,y,z;
    if(!slab(&z,o.z-KZ0,d.z,KZ,KX*KY,&first,&last) ||
       !slab(&x,o.x-KX0,d.x,KX,1,&first,&last) ||
       !slab(&y,o.y-KY0,d.y,KY,KX,&first,&last))return limit;
    int ix=enter(&x,first,KX),iy=enter(&y,first,KY),iz=enter(&z,first,KZ);
    int idx=(iz*KY+iy)*KX+ix;
    const int16_t *selected=0;
    int nu=0,nv=0,den=1;
    /* Test complete triangles. A distant hit within an early bucket cannot
       stop the walk until the ray reaches that distance. */
    for(int steps=0;steps<KX+KY+KZ;steps++){
        KU from=kstart[idx],to=kstart[idx+1];
        for(;from<to;from++){
            const int16_t *a=ktri[kref[from]];
            V f=read3(a+6),e=read3(a+3),r=cross3(d,f);
            int det=dot3(e,r);
            if(!det)continue;
            V w={o.x-a[0],o.y-a[1],o.z-a[2]};
            KI u=dot64(w,r);
            int sign=det<0;
            if(sign){det=-det;u=-u;}
            if((uint64_t)u>(KU)det)continue;
            KI v=dot64(w,cross3(e,d));
            if(sign)v=-v;
            if((uint64_t)v>(KU)(det-(int)u))continue;
            KI n=dot64(w,cross3(e,f));
            if(sign)n=-n;
            if(n<=0 || n*4096+det/2>=(KI)best*det)continue;
            int t=quotient(n,det);
            if(!t)continue;
            selected=a;
            nu=(int)u;nv=(int)v;den=det;best=t;
        }
        int stop=best<last?best:last;
        if(x.t<=y.t && x.t<=z.t){
            if(x.t>=stop || (unsigned)(ix+=(x.step<0?-1:1))>=KX)break;
            idx+=x.step;next_cell(&x);
        }else if(y.t<=z.t){
            if(y.t>=stop || (unsigned)(iy+=(y.step<0?-1:1))>=KY)break;
            idx+=y.step;next_cell(&y);
        }else{
            if(z.t>=stop || (unsigned)(iz+=(z.step<0?-1:1))>=KZ)break;
            idx+=z.step;next_cell(&z);
        }
    }
    if(!selected)return limit;
    if(normal)*normal=knormal(selected,quotient(nu,den),quotient(nv,den),d);
    return best;
}
