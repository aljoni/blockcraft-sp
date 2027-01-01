/* Optical lab. Q12 ray/normal interface, Q16 chord, Q20 local positions.
   Axis and direction lengths within 0.5% of one. See solids.md for bounds. */
#include "lab.h"
typedef int64_t Wide;
#define ONE24 16777216
static inline int smaller(int x,int y){return x<y?x:y;}
static inline int bigger(int x,int y){return x>y?x:y;}
static inline int posdot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline int hi24(Wide x){return (int)((x+8388608)>>24);}
static inline int sq24(int a){return hi24((Wide)a*a);}
static inline int mul12(int a,int b){return (a*b+2048)>>12;}
static inline V svsub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V svscale(V a,int s){return (V){mul12(a.x,s),mul12(a.y,s),mul12(a.z,s)};}
static inline int xyz20(int a,int b,int t){return a*256+(int)(((Wide)b*t+128)>>8);}
static inline V ray20(V v,V d,int t){
    return (V){xyz20(v.x,d.x,t),xyz20(v.y,d.y,t),xyz20(v.z,d.z,t)};
}
static inline V ray14(V v,V d,int t){
    return (V){v.x*4+mul12(d.x,t*4),v.y*4+mul12(d.y,t*4),v.z*4+mul12(d.z,t*4)};
}
static inline int wideDot(V a,V b){
    return (int)(((Wide)a.x*b.x+(Wide)a.y*b.y+(Wide)a.z*b.z+32768)>>16);
}
/* Taylor expansion about a unit direction, dot product in Q24.
   Preserves accuracy over long camera rays even if unit d is rounded. */
static inline int invlen(int q){
    int e=q-ONE24;
    int e2=sq24(e);
    return ONE24-(e>>1)+((6*e2-5*hi24((Wide)e2*e)+8)>>4);
}
static inline V unitGiven(V a,int scale){
    int recip=(ONE24+scale/2)/(unsigned)scale;
    V n=svscale(a,recip);
    return svscale(n,(3*ONE24-posdot(n,n)+4096)>>13);
}
/* Restoring square root. The final remainder decides rounding to nearest. */
static HOT int roundedRoot(unsigned n){
    unsigned q=0;
#if defined(__arm__)
    unsigned k;
    __asm__(
        ".set bvlb,0x40000000\n"
        ".rept 16\n"
        "add %[k],%[q],#bvlb\n"
        "cmp %[n],%[k]\n"
        "subhs %[n],%[n],%[k]\n"
        "mov %[q],%[q],lsr#1\n"
        "addhs %[q],%[q],#bvlb\n"
        ".set bvlb,bvlb/4\n"
        ".endr\n"
        : [n]"+&r"(n),[q]"+&r"(q),[k]"=&r"(k)::"cc");
#else
    for(unsigned b=1u<<30;b;b>>=2){
        if(n>=q+b){n-=q+b;q=(q>>1)+b;}
        else q>>=1;
    }
#endif
    return q+(n>q);
}
typedef struct {int mid16,width16;} Chord;
/* Solve the sphere by projection, without subtracting two distant squares.
   Check cheap bounds before squaring the perpendicular vector. */
static HOT int chord(V v,V d,int r,int limit,Chord *out){
    int proj=-posdot(v,d), margin=r+256;
    if(proj < -margin*4096 || proj > (limit+margin+1024)*4096)return 0;
    int inv=invlen(posdot(d,d));
    int mid=(int)(((Wide)proj*sq24(inv)+(1LL<<31))>>32);
    V pos=ray20(v,d,mid);
    int extent=256*r+2;
    if((unsigned)(pos.x+extent)>2u*extent ||
       (unsigned)(pos.y+extent)>2u*extent ||
       (unsigned)(pos.z+extent)>2u*extent)return 0;
    int gap=r*r-wideDot(pos,pos);
    if(gap<0)return 0;
    int width=(int)(((Wide)roundedRoot((unsigned)gap<<4)*inv+2097152)>>22);
    out->mid16=mid;out->width16=width;
    return mid+width>0 && mid-width<limit*16;
}
HOT int sphere(V o,V d,int limit,V *normal,V centre,int radius){
    V v=svsub(o,centre);Chord c;
    if(!chord(v,d,radius,limit,&c))return limit;
    int t=(c.mid16-c.width16+8)>>4;
    if(t<1)t=(c.mid16+c.width16+8)>>4;
    if(t<1||t>=limit)return limit;
    if(normal)*normal=unitGiven(ray14(v,d,t),radius*4);
    return t;
}
/* Torus as a degree-four polynomial in Bernstein form. Axis is the
   symmetry direction. q = p.p - R^2 - r^2, h = 2R(p.axis).
   Inside the tube q^2 + h^2 - (2Rr)^2 < 0.  A quadratic (q,h)
   along a ray has three controls, so its squared norm has five. */
typedef struct {int a,b,c,d,e,lo,hi;} Span;
typedef struct {int q,h;} Pair;
static inline int height24(V p,V axis,int s){
    int h=(int)(((Wide)p.x*axis.x+(Wide)p.y*axis.y+(Wide)p.z*axis.z+128)>>8);
    return hi24((Wide)h*s);
}
static inline Wide bilinear(Pair a,Pair b,Wide k){
    return (Wide)a.q*b.q+(Wide)a.h*b.h-k;
}
static inline int compact(Wide w,int shift){return (int)((w+(1<<(shift-1)))>>shift);}
static inline int uniform(int a,int b,int c,int d,int e){
    return (a|b|c|d|e)>=0 || (a&b&c&d&e)<0;
}
/* Front-to-back dyadic splitting. A whole control polygon on one
   side of zero certifies a miss. Only retain possible right children.
   Dynamic rescaling limits roundoff near tangency. */
static HOT int firstRoot(Span *f,int limit){
    /* Retain eleven extra bits while bisecting the two Q16 times.
       A chord <=4.03 units needs <=17 halvings to a quarter Q12 step. */
    Span later[17];int top=0;
    int a=f->a,b=f->b,c=f->c,d=f->d,e=f->e,lo=f->lo*2048,hi=f->hi*2048;
    for(;;){
        if(!uniform(a,b,c,d,e)){
            if(hi-lo<=8192){
                int t=(lo+((hi-lo)>>1)+16384)>>15;
                if((a^e)<0 && t>0 && t<limit)return t;
            }else{
                int mask=(a^(a>>31))|(b^(b>>31))|(c^(c>>31))|(d^(d>>31))|(e^(e>>31));
                if(mask<1<<21){
                    a*=256;b*=256;c*=256;d*=256;e*=256;
                }
                int ab=(a+b)>>1,bc=(b+c)>>1,cd=(c+d)>>1,de=(d+e)>>1;
                int abc=(ab+bc)>>1,bcd=(bc+cd)>>1,cde=(cd+de)>>1;
                int l=(abc+bcd)>>1,r=(bcd+cde)>>1,m=(l+r)>>1,mid=lo+((hi-lo)>>1);
                if(!uniform(a,ab,abc,l,m)){
                    if(!uniform(m,r,cde,de,e)){
                        if(top==17)return limit;
                        later[top++]=(Span){m,r,cde,de,e,mid,hi};
                    }
                    b=ab;c=abc;d=l;e=m;hi=mid;
                }else{
                    a=m;b=r;c=cde;d=de;lo=mid;
                }
                continue;
            }
        }
        if(!top)return limit;
        const Span *g=&later[--top];
        a=g->a;b=g->b;c=g->c;d=g->d;e=g->e;lo=g->lo;hi=g->hi;
    }
}
HOT int torus(V o,V d,int limit,V *normal,V centre,V axis,int major,int minor){
    V v=svsub(o,centre);Chord ch;
    if(!chord(v,d,major+minor,limit,&ch))return limit;
    int lo=bigger(0,ch.mid16-ch.width16-32), hi=smaller(limit*16,ch.mid16+ch.width16+32);
    V p=ray20(v,d,lo),r=ray20(v,d,hi);
    int ia=invlen(posdot(axis,axis));
    int s=(int)(((Wide)major*ia+1024)>>11);
    int k=major*major+minor*minor,rad=2*major*minor;
    int hp=height24(p,axis,s),hr=height24(r,axis,s);
    if((hp>rad+4096&&hr>rad+4096)||(hp< -rad-4096&&hr< -rad-4096))return limit;
    Pair l={wideDot(p,p)-k,hp},m={wideDot(p,r)-k,(hp+hr)>>1},h={wideDot(r,r)-k,hr};
    Wide cap=(Wide)rad*rad;
    /* Allow one signed guard bit for de Casteljau sums. The initial
       controls scale as (R+r)^4 so smaller rings retain two extra bits. */
    int bits=major+minor<5900?24:26;
    Span curve={compact(3*bilinear(l,l,cap),bits),compact(3*bilinear(l,m,cap),bits),
        compact(bilinear(l,h,cap)+2*bilinear(m,m,cap),bits),
        compact(3*bilinear(m,h,cap),bits),compact(3*bilinear(h,h,cap),bits),lo,hi};
    int t=firstRoot(&curve,limit);
    if(t>=limit||!normal)return t;
    V u=ray14(v,d,t);
    int height=(int)(((Wide)posdot(axis,u)*sq24(ia)+(1LL<<35))>>36);
    V plane=svsub(u,svscale(axis,height));
    int rho=roundedRoot((unsigned)posdot(plane,plane));
    if(rho<=0)return limit;
    int ratio=(major*16384+rho/2)/(unsigned)rho;
    *normal=unitGiven(svsub(u,svscale(plane,ratio)),minor*4);
    return t;
}
