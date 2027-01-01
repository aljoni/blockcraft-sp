/* Estuary still camera. All lighting paths use the same voxel field.
   Distance and direction Q12, position Q8, colour in display code units. */
#include "tracer.h"
#include "world.h"
#if !defined(__arm__)
#undef FAST
#define FAST
#endif
extern const int8_t grain[32][256];
extern const u32 delta[6145];
typedef struct { int x,y,z; } V;
typedef struct { V p,n; int m,t; } Surface;
static struct {
    Optics o;
    V eye,sun,haze,blue,light,ambient,cloud;
    int cx,cz,sn,cs,noon,night,apGain,gain;
    V lamps[24];
    int n;
} lens;
static inline int ab(int a){return a<0?-a:a;}
static inline int low(int a,int b){return a<b?a:b;}
static inline int high(int a,int b){return a>b?a:b;}
static inline int clip(int a,int b,int c){return low(c,high(a,b));}
static inline int dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V add(V a,V b){return (V){a.x+b.x,a.y+b.y,a.z+b.z};}
static inline V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V mul(V a,int k){return (V){a.x*k,a.y*k,a.z*k};}
static inline V shift(V a,int n){return (V){a.x>>n,a.y>>n,a.z>>n};}
static inline V times(V a,int k){return shift(mul(a,k),8);}
static inline V product(V a,V b){return (V){a.x*b.x>>8,a.y*b.y>>8,a.z*b.z>>8};}
static inline V mix(V a,V b,int t){return add(a,times(sub(b,a),clip(t,0,256)));}
static inline u32 hash(u32 a){
    a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;return a^(a>>16);
}
/* Round the norm to the nearest fixed-point unit. */
static FAST unsigned root(unsigned n){
    unsigned q=0;
    for(unsigned b=1u<<28;b;b>>=2){
        if(n>=q+b){n-=q+b;q=(q>>1)+b;}
        else q>>=1;
    }
    return q+(n>q);
}
static FAST V unit(V v){
    unsigned w=root(dot(v,v));
    if(!w)return (V){0,4096,0};
    unsigned inv=w<=6144?delta[w]:(1u<<24)/w;
    return shift(mul(v,(int)inv),12);
}
static inline int inside(int x,int z){
    return (unsigned)(x-lens.cx+40)<=80 && (unsigned)(z-lens.cz+40)<=80;
}
static inline int column(int x,int z){return ((z&127)<<7)|(x&127);}
static inline int block(int i,int y){return (vox[i][y>>1]>>((y&1)*4))&15;}
static inline int sampleAt(V p){
    int x=p.x>>8,y=p.y>>8,z=p.z>>8;
    if(!inside(x,z)||(unsigned)y>=24)return 0;
    return block(column(x,z),y);
}
static inline int opaque(V p){int m=sampleAt(p);return m&&m!=WATER;}
static inline int edge(int origin,int v,int dt){
    if(!v)return 1<<26;
    unsigned d=v<0?(origin&255):256-(origin&255);
    return d==256?dt:(int)((d*(unsigned)dt)>>8);
}
/* Walk all three axes, stopping at the independently bounded cache window.
   Exact face position on the crossed axis prevents secondary self hits. */
static FAST int march(V p,V d,int limit,int clearWater,Surface *h){
    int x=p.x>>8,y=p.y>>8,z=p.z>>8;
    int dx=delta[ab(d.x)],dy=delta[ab(d.y)],dz=delta[ab(d.z)];
    int tx=edge(p.x,d.x,dx),ty=edge(p.y,d.y,dy),tz=edge(p.z,d.z,dz);
    int sx=d.x<0?-1:1,sy=d.y<0?-1:1,sz=d.z<0?-1:1;
    int t,face,m;
    for(;;){
        if(ty<=tx&&ty<=tz){t=ty;ty+=dy;y+=sy;face=2;}
        else if(tx<=tz){t=tx;tx+=dx;x+=sx;face=1;}
        else{t=tz;tz+=dz;z+=sz;face=3;}
        if(t>limit||!inside(x,z)||y<0)return 0;
        if(y>=24){if(sy>0)return 0;continue;}
        m=block(column(x,z),y);
        if(m&&(!clearWater||m!=WATER))break;
    }
    if(h){
        V q=add(p,shift(mul(d,t),16));
        V n={face==1?-sx:0,face==2?-sy:0,face==3?-sz:0};
        q.x=n.x?(x+(sx<0))*256:clip(q.x,x*256,x*256+255);
        q.y=n.y?(y+(sy<0))*256:clip(q.y,y*256,y*256+255);
        q.z=n.z?(z+(sz<0))*256:clip(q.z,z*256,z*256+255);
        *h=(Surface){q,n,m,t};
    }
    return 1;
}
static V timeMix(V dark,V day,V dusk,int warmth){
    return mix(mix(dark,day,lens.noon),dusk,warmth);
}
void lensSetup(Optics o){
    o.focus=clip(o.focus,2,30);
    o.aperture=clip(o.aperture,0,4);
    o.exposure=clip(o.exposure,-3,3);
    o.fov=clip(o.fov,100,240);
    Camera c=o.cam;
    lens.o=o;
    lens.eye=(V){c.x,c.eye,c.z};lens.cx=c.x>>8;lens.cz=c.z>>8;
    lens.sn=SIN(c.yaw);lens.cs=COS(c.yaw);
    lens.apGain=(4096/o.focus);
    static const int gain[]={128,161,203,256,323,406,512};
    lens.gain=gain[o.exposure+3];
    int s=SIN(c.phase*8),a=(c.phase-64)*4+18;
    lens.noon=clip(128+(s*460>>12),0,256);
    lens.night=c.phase>67&&c.phase<125;
    lens.sun=unit((V){SIN(a),high(340,ab(s)*5/12),COS(a)});
    int w=high(0,256-(ab(s)*419>>12));
    lens.haze=timeMix((V){68,91,146},(V){255,240,205},(V){255,155,104},w);
    lens.blue=timeMix((V){6,13,42},(V){43,125,198},(V){78,81,151},w);
    lens.cloud=timeMix((V){49,67,115},(V){255,253,236},(V){255,201,155},w);
    lens.light=timeMix((V){59,72,115},(V){204,185,138},(V){249,121,48},w);
    lens.ambient=timeMix((V){42,53,89},(V){144,162,192},(V){129,93,126},w);
    lens.n=0;
    if(o.quality){
        for(int z=lens.cz-40;z<=lens.cz+40&&lens.n<24;z++){
#ifdef __arm__
            if(keyLatch&(B<<16))return;
#endif
            for(int x=lens.cx-40;x<=lens.cx+40&&lens.n<24;x++){
                int i=column(x,z);
                for(int j=top[i]>>1;j>=0&&lens.n<24;j--){
                    unsigned pair=vox[i][j];
                    if((pair>>4)==LAMP)
                        lens.lamps[lens.n++]=(V){256*x+128,512*j+384,256*z+128};
                    if((pair&15)==LAMP&&lens.n<24)
                        lens.lamps[lens.n++]=(V){256*x+128,512*j+128,256*z+128};
                }
            }
        }
    }
}
static inline int blend(int a,int b,int f){return a+((b-a)*f>>8);}
static inline int speck(int x,int y){return hash((u32)x*11383u+(u32)y*4051u)>>24;}
static FAST int smooth(int u,int v){
    int x=u>>8,z=v>>8;
    int a=blend(speck(x,z),speck(x+1,z),u&255);
    int b=blend(speck(x,z+1),speck(x+1,z+1),u&255);
    return blend(a,b,v&255);
}
static FAST V skyLight(V d){
    int el=clip(d.y,0,2048);
    int fade=256-(((2048-el)*(2048-el))>>14);
    V col=mix(lens.haze,lens.blue,fade);
    V separation=sub(d,lens.sun);
    int sq=dot(separation,separation);
    int t=4096-(sq>>13);
    if(d.y>270){
        if(lens.night){
            u32 s=hash((u32)(d.x>>5)*1619u+(u32)(d.z>>5)*3457u+(u32)(d.y>>5)*911u);
            if((s&511)==27)col=(V){190,215,255};
        }
        if(lens.o.quality){
            /* World-anchored cloud sheet sampled at two frequencies. */
            int k=delta[d.y]>>4;
            int u=(d.x*k>>11)+(lens.o.cam.clock>>2),v=(d.z*k>>10);
            int h=(smooth(u,v)*3+smooth(3*u,3*v))>>2;
            int cover=clip((h-152)*4,0,224)*low(256,d.y-270)>>8;
            col=mix(col,times(lens.cloud,clip(150+(h>>1),192,265)),cover);
        }
    }
    if(t>3712){
        V glint=lens.night?(V){210,243,255}:(V){255,213,134};
        int halo=t-3712;halo=halo*halo>>10;
        col=mix(col,glint,halo);
        if(t>=4050)col=mix(col,glint,(t-4050)*4);
        if(sq<176*176)col=lens.night?(V){218,242,255}:(V){310,304,259};
    }
    return col;
}
static inline V mist(V c,int t){
    int d=high(0,(t>>8)-60);
    return mix(c,mix(lens.haze,lens.blue,62),low(245,d*d*d>>20));
}
/* Colour ramps keep detail at full native resolution. Grass sides use
   the texture generator's reserved dirt marker. */
static FAST V pigment(Surface h){
    static const uint8_t ink[][3]={
        {0,0,0},{138,181,61},{176,109,64},{166,158,153},
        {240,208,143},{41,158,173},{147,88,47},{79,142,48},
        {224,159,83},{196,86,55},{252,255,255},{255,223,131},
        {245,158,43},{179,95,58},{42,114,91},{118,116,133}
    };
    int u=((h.n.x?h.p.z:h.p.x)>>4)&15;
    int v=((h.n.y?h.p.z:~h.p.y)>>4)&15;
    int m=h.m,k=grain[m+(h.n.y?0:16)][v*16+u];
    if(m==GRASS&&k>6){k-=11;m=DIRT;}
    V b={ink[m][0],ink[m][1],ink[m][2]};
    V p=shift(sub(h.p,h.n),8);
    int scatter=speck(p.x+p.y*733,p.z);
    if(h.m==LAMP){
        int r=ab(u*2-15)+ab(v*2-15);
        if(k<0)return h.n.y?(V){219,117,42}:(V){119,58,33};
        return (V){350-r*2,313-r*3,230-r*5};
    }
    if(m==GRASS||m==LEAVES||m==PINE)b.x+=(scatter>>3)-16;
    return times(b,247+(scatter>>4)+k*(m==LEAVES?22:15));
}
static inline V lift(Surface h){return add(h.p,mul(h.n,2));}
/* Bilinear contact term from the three outward cells closest to a corner. */
static FAST int contact(Surface h){
    V p=lift(h);
    int u=(h.n.x?p.z:p.x)&255,v=(h.n.y?p.z:p.y)&255;
    int a=u<128?-256:256,b=v<128?-256:256;
    V i=h.n.x?(V){0,0,a}:(V){a,0,0},j=h.n.y?(V){0,0,b}:(V){0,b,0};
    int x=ab(128-u),y=ab(128-v);
    int left=opaque(add(p,i)),right=opaque(add(p,j)),corner=opaque(add(add(p,i),j));
    return 256-((x*x*left+y*y*right+x*y*corner)>>9);
}
/* Uniform disk. Mapping its area onto a hemisphere gives a cosine PDF. */
static FAST V disk(u32 a){
    int r=root((a&65535u)<<8);
    return (V){COS(a>>16)*r>>12,(int)root((65535u-(a&65535u))<<8),SIN(a>>16)*r>>12};
}
static inline V oriented(V n,V v){
    if(n.x)return (V){v.y*n.x,v.x,v.z};
    if(n.z)return (V){v.x,v.z,v.y*n.z};
    return (V){v.x,v.y*n.y,v.z};
}
static FAST V lamplight(V p,V n){
    V out={0,0,0};
    for(int i=0;i<lens.n;i++){
        V v=sub(lens.lamps[i],p);
        int h=dot(n,v);
        if(h<=0||ab(v.x)>1536||ab(v.z)>1536)continue;
        int dist=root(dot(v,v));
        if(dist>1536||dist<1)continue;
        V d=unit(v);
        if(march(p,d,dist*16-3850,1,0))continue;
        int k=(1536-dist)>>2;
        k=(k*k>>8)*dot(d,n)>>12;
        out=add(out,times((V){203,139,61},k));
    }
    return out;
}
static FAST V solar(Surface h,V dir,int q){
    V sky=times(lens.ambient,h.n.y>0?256:h.n.y<0?132:194);
    if(h.n.x)sky=times(sky,224);
    V p=lift(h);
    int i=column(p.x>>8,p.z>>8);
    if(inside(p.x>>8,p.z>>8)&&top[i]>(p.y>>8)+1)
        sky=times(sky,top[i]>(p.y>>8)+4?78:163);
    int facing=dot(dir,h.n);
    if(facing>0&&(!q||!march(p,dir,36*4096,1,0)))
        sky=add(sky,times(lens.light,36+(facing*293>>12)));
    if(h.m==LEAVES||h.m==PINE)
        sky=add(sky,times(lens.light,42+(high(0,-facing)>>6)));
    return sky;
}
static FAST V shade(Surface h,V dir,u32 seed,int q){
    V base=pigment(h);
    if(h.m==LAMP)return base;
    V lights=solar(h,dir,q);
    if(q>=1)lights=times(lights,contact(h));
    if(q>=3){
        V d=oriented(h.n,disk(seed));
        Surface b;
        if(march(lift(h),d,(q==4?9:4)*4096,0,&b)){
            int strength=high(0,82-(b.t>>8));
            lights=times(lights,256-strength);
            if(q==4){
                V incoming=pigment(b);
                if(b.m!=LAMP){
                    V incident=solar(b,dir,1);
                    if(lens.n)incident=add(incident,lamplight(lift(b),b.n));
                    incoming=product(incoming,incident);
                }
                lights=add(lights,times(incoming,strength));
            }
        }
    }
    if(lens.n)lights=add(lights,lamplight(lift(h),h.n));
    return product(base,lights);
}
static FAST V water(Surface h,V d,V sun,u32 seed){
    V blue=product((V){35,149,165},solar(h,sun,1));
    if(!lens.o.quality)return blue;
    int vx=dot(d,h.n);
    V reflected=sub(d,mul(h.n,2*vx));
    if(h.n.y){
        int a=lens.o.cam.clock>>1,x=h.p.x,z=h.p.z;
        V tilt=unit((V){SIN((x>>1)+z+a)>>5,h.n.y*4096,COS((z>>1)+a)>>6});
        int incidence=dot(d,tilt)>>12;
        reflected=sub(d,shift(mul(tilt,2*incidence),12));
        reflected.y=h.n.y*ab(reflected.y);
    }
    Surface b;
    V mirror;
    if(march(lift(h),reflected,29*4096,0,&b))
        mirror=mist(shade(b,sun,seed,1),b.t);
    else mirror=skyLight(reflected);
    if(h.n.y>0){
        /* Flat-interface Snell approximation, air / water = 3/4. */
        V down=times(d,192);
        down.y=-(int)root((1<<24)-down.x*down.x-down.z*down.z);
        if(march(sub(h.p,h.n),down,6*4096,1,&b)){
            V bottom=product(pigment(b),solar(h,sun,1));
            blue=mix(blue,bottom,high(0,90-(b.t>>7)));
        }
    }
    int glancing=clip(256+(vx>>4),0,256);
    int fresnel=78+(glancing*glancing*glancing>>17);
    return mix(blue,mirror,fresnel);
}
static inline int develop(int v,int grainOffset){
    v=(v*lens.gain)>>8;
    if(v>220)v=220+((v-220)*35)/(v-185);
    return clip(v+grainOffset,0,255)>>3;
}
FAST u16 tracePixel(int x,int y,int sample){
    Optics *o=&lens.o;
    int q=o->quality;
    u32 seed=hash((u32)y*240u+x+sample*103823u);
    /* Four interleaved strata, with finer subdivisions after each full set. */
    int jx=0,jy=0;
    if(q==2){
        static const int8_t j[]={-6,-2,6,2};
        jx=j[sample&3];jy=j[(sample+1)&3];
    }else if(q>=3){
        int s=sample&63;
        jx=(s&1)*8+(s&4)-6;
        jy=(s&2)*4+((s&8)>>1)-6;
        if(q==4){jx+=((s>>3)&2)-1;jy+=((s>>4)&2)-1;}
    }
    int xx=x*16-1912+jx,yy=(80+o->cam.pitch-y)*16-8+jy;
    V p=lens.eye;
    if(q>=2&&o->aperture){
        /* Golden-angle pupil, stratified area and per-pixel rotation. */
        int bits=q==2?2:q==3?4:6;
        u32 phase=hash((u32)y*240u+x+8u)+(u32)sample*(391u<<16);
        u32 area=(seed&65535u)>>bits;
        for(int i=0;i<bits;i++)area|=((sample>>i)&1u)<<(15-i);
        V a=disk((phase&0xffff0000u)|area);
        int r=a.x*o->aperture*3>>10,b=a.z*o->aperture*3>>10;
        p.x+=(r*lens.cs)>>12;p.z-=(r*lens.sn)>>12;p.y+=b;
        xx-=(r*o->fov*lens.apGain)>>16;yy-=(b*o->fov*lens.apGain)>>16;
    }
    int forward=o->fov*16;
    V d=unit((V){(forward*lens.sn+xx*lens.cs)>>12,yy,(forward*lens.cs-xx*lens.sn)>>12});
    Surface h;
    V light=lens.sun;
    if(q>=2){
        u32 a=hash(seed+2);
        light=add(light,(V){(int)(a&127)-64,(int)((a>>7)&127)-64,(int)((a>>14)&127)-64});
    }
    V rgb;
    if(!march(p,d,56*4096,0,&h))rgb=skyLight(d);
    else{
        rgb=h.m==WATER?water(h,d,light,seed):shade(h,light,seed,q);
        rgb=mist(rgb,h.t);
    }
    int bias=(seed>>29);
    int r=develop(rgb.x,bias),g=develop(rgb.y,bias),b=develop(rgb.z,bias);
    return r|(g<<5)|(b<<10);
}
