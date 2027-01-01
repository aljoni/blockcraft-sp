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
    int n,medium;
    V right,up;
} lens HOTDATA;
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
static FAST __attribute__((noinline)) unsigned root(unsigned n){
    unsigned q=0;
#if defined(__arm__) && !defined(OPENSP_C_DDA)
    /* A restoring radix-2 root. Conditional subtraction and bit insert
       preserve the same residue as the loop below. */
    unsigned test;
    __asm__(
        ".set bit04,0x10000000\n"
        ".rept 15\n"
        "add %[test],%[q],#bit04\n"
        "cmp %[n],%[test]\n"
        "subhs %[n],%[n],%[test]\n"
        "mov %[q],%[q],lsr#1\n"
        "addhs %[q],%[q],#bit04\n"
        ".set bit04,bit04/4\n"
        ".endr\n"
        : [n]"+&r"(n),[q]"+&r"(q),[test]"=&r"(test)::"cc");
#else
    for(unsigned b=1u<<28;b;b>>=2){
        if(n>=q+b){n-=q+b;q=(q>>1)+b;}
        else q>>=1;
    }
#endif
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
#if defined(__arm__) && !defined(OPENSP_C_DDA)
/* Register-resident DDA. Distance times four leaves two bits for a stable
   tie break (Y=0, X=1, Z=2). r6 packs the relative 8:8 X/Z coordinates
   and signed 16-bit Y. Only the changed horizontal axis needs testing.
   r7 offsets the relative horizontal pair for the toroidal cache.
   r10 is an occupancy mask for air, water and submerged traversals.
   Return hit packed cell, distance/axis and material via the input array.
   The push includes all callee-saved registers, even the frame pointer. */
static FAST __attribute__((naked,noinline)) int crossGrid(u32 *state){
    __asm__ volatile(
        "push {r0,r4-r11,lr}\n"
        "mov lr,r0\n"
        "ldmia lr,{r0-r10}\n"
        "add lr,lr,#44\n"
        "0:\n"
        "cmp r1,r0\n"
        "cmple r1,r2\n"
        "ble 2f\n"
        "cmp r0,r2\n"
        "ble 1f\n"

        "ldr r12,[lr,#8]\n"
        "mov r11,r2\n"
        "add r2,r2,r5\n"
        "add r6,r6,r12\n"
        "and r12,r6,#0xff00\n"
        "cmp r12,#0x5000\n"
        "bhi 8f\n"
        "b 3f\n"

        "1:\n"
        "ldr r12,[lr]\n"
        "mov r11,r0\n"
        "add r0,r0,r3\n"
        "add r6,r6,r12\n"
        "and r12,r6,#255\n"
        "cmp r12,#80\n"
        "bhi 8f\n"
        "b 3f\n"

        "2:\n"
        "ldr r12,[lr,#4]\n"
        "mov r11,r1\n"
        "add r1,r1,r4\n"
        "add r6,r6,r12\n"
        "3:\n"
        "cmp r11,r9\n"
        "bgt 8f\n"
        "cmp r6,#0x180000\n"
        "bhs 6f\n"

        "add r12,r6,r7\n"
        "and r3,r12,#0x7f00\n"
        "and r12,r12,#127\n"
        "orr r12,r12,r3,lsr#1\n"
        "add r12,r12,r12,lsl#1\n"
        "add r3,r8,r6,lsr#17\n"
        "ldrb r12,[r3,r12,lsl#2]\n"
        "tst r6,#65536\n"
        "lsrne r12,r12,#4\n"
        "and r12,r12,#15\n"
        "mov r3,r10,lsr r12\n"
        "tst r3,#1\n"
        "ldr r3,[lr,#-32]\n"
        "beq 0b\n"

        "7:\n"
        "ldr r0,[sp],#4\n"
        "stmia r0,{r6,r11,r12}\n"
        "mov r0,#1\n"
        "pop {r4-r11,lr}\n"
        "bx lr\n"

        "6:\n"
        "cmp r6,#0\n"
        "bmi 8f\n"
        "tst r10,#1\n"
        "movne r12,#0\n"
        "bne 7b\n"
        "ldr r12,[lr,#4]\n"
        "cmp r12,#0\n"
        "blt 0b\n"
        "8:\n"
        "add sp,sp,#4\n"
        "mov r0,#0\n"
        "pop {r4-r11,lr}\n"
        "bx lr\n");
}
#endif
static FAST int march(V p,V d,int limit,int clearWater,Surface *h){
    int x=p.x>>8,y=p.y>>8,z=p.z>>8;
    int dx=delta[ab(d.x)],dy=delta[ab(d.y)],dz=delta[ab(d.z)];
    int tx=edge(p.x,d.x,dx),ty=edge(p.y,d.y,dy),tz=edge(p.z,d.z,dz);
    int sx=d.x<0?-1:1,sy=d.y<0?-1:1,sz=d.z<0?-1:1;
    int t,face,m;
#if defined(__arm__) && !defined(OPENSP_C_DDA)
    /* A ray may originate a single unit outside the window after lifting
       a surface. It must step immediately inwards on its first crossing. */
    u32 rx=x-lens.cx+40,rz=z-lens.cz+40;
    if((rx>80||rz>80)&&!inside(x+(tx<ty&&tx<=tz?sx:0),z+(tz<ty&&tz<tx?sz:0)))return 0;
    u32 s[]={4*tx+1,4*ty,4*tz+2,4*dx,4*dy,4*dz,
             rx+(rz<<8)+((u32)y<<16),((lens.cx-40)&127)+(((lens.cz-40)&127)<<8),
             (u32)vox,4*limit+3,clearWater==2?0xffdfu:clearWater?0xffdeu:0xfffeu,
             sx,sy*65536,sz*256};
    if(!crossGrid(s))return 0;
    if(!h)return 1;
    x=(s[0]&255)+lens.cx-40;
    z=((s[0]>>8)&255)+lens.cz-40;
    y=(int)s[0]>>16;
    t=s[1]>>2;
    face=(s[1]&3)==2?3:2-(s[1]&1);
    m=s[2]?s[2]:WATER;
#else

    for(;;){
        if(ty<=tx&&ty<=tz){t=ty;ty+=dy;y+=sy;face=2;}
        else if(tx<=tz){t=tx;tx+=dx;x+=sx;face=1;}
        else{t=tz;tz+=dz;z+=sz;face=3;}
        if(t>limit||!inside(x,z)||y<0)return 0;
        if(y>=24 && clearWater!=2){if(sy>0)return 0;continue;}
        m=y>=24?AIR:block(column(x,z),y);
        if(clearWater==2){
            if(m==WATER)continue;
            if(!m)m=WATER;
            break;
        }
        if(m&&(!clearWater||m!=WATER))break;
    }
#endif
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
    lens.medium=sampleAt(lens.eye)==WATER?2:0;
    lens.sn=SIN(c.yaw);lens.cs=COS(c.yaw);
    lens.apGain=(4096/o.focus);
    static const int gain[]={128,161,203,256,323,406,512};
    lens.gain=gain[o.exposure+3];
    int s=SIN(c.phase*8),a=(c.phase-64)*4+18;
    lens.noon=clip(128+(s*460>>12),0,256);
    lens.night=c.phase>67&&c.phase<125;
    lens.sun=unit((V){SIN(a),high(340,ab(s)*5/12),COS(a)});
    if(o.quality==5){
        lens.right=(V){COS(a),0,-SIN(a)};
        lens.up=(V){-((SIN(a)*lens.sun.y)>>12),(SIN(a)*lens.sun.x+COS(a)*lens.sun.z)>>12,
                     -((COS(a)*lens.sun.y)>>12)};
    }
    int w=high(0,256-(ab(s)*419>>12));
    lens.haze=timeMix((V){68,91,146},(V){255,240,205},(V){255,155,104},w);
    lens.blue=timeMix((V){6,13,42},(V){43,125,198},(V){78,81,151},w);
    lens.cloud=timeMix((V){49,67,115},(V){255,253,236},(V){255,201,155},w);
    lens.light=timeMix((V){59,72,115},(V){204,185,138},(V){249,121,48},w);
    lens.ambient=timeMix((V){42,53,89},(V){144,162,192},(V){129,93,126},w);
    lens.n=0;
    if(o.output==PLATE_LIGHT||(o.quality&&o.output<=PLATE_GREY)){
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
        V d=shift(mul(v,(int)delta[dist]),12);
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
static FAST __attribute__((noinline)) V water(Surface h,V d,V sun,u32 seed){
    V lit=solar(h,sun,1); V blue=product((V){35,149,165},lit);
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
            V bottom=product(pigment(b),lit);
            blue=mix(blue,bottom,high(0,90-(b.t>>7)));
        }
    }
    int glancing=clip(256+(vx>>4),0,256);
    int fresnel=78+(glancing*glancing*glancing>>17);
    return mix(blue,mirror,fresnel);
}
/* For n < d*256 and n < 2^24 the Q24 reciprocal can undershoot the
   quotient by at most one. The residue comparison restores exact division. */
static inline int ratio(unsigned n,unsigned d){
    unsigned q=(n*delta[d])>>24;
    return q+(n-q*d>=d);
}
static inline int develop(int v,int grainOffset){
    v=(v*lens.gain)>>8;
    if(v>220){
        /* floor(35 - 1225/d) = 34 - floor(1224/d). */
        v=v>1409?254:254-ratio(1224,v-185);
    }
    return clip(v+grainOffset,0,255)>>3;
}
/* Exact primary traversal, fixed aperture, one pixel centre. Forward depth
   differs from range near the edges because the camera shifts its horizon. */
static int primary(int x,int y,Surface *h,V *ray){
    int xx=x*16-1912,yy=(80+lens.o.cam.pitch-y)*16-8;
    int f=lens.o.fov*16;
    *ray=unit((V){(f*lens.sn+xx*lens.cs)>>12,yy,(f*lens.cs-xx*lens.sn)>>12});
    return march(lens.eye,*ray,56*4096,lens.medium,h);
}
unsigned lensDepth(int x,int y){
    V d;
    Surface h;
    return primary(x,y,&h,&d)?high(1,h.t):0;
}
static inline u16 pack(V v){
    return (clip(v.x,0,255)>>3)|((clip(v.y,0,255)>>3)<<5)|((clip(v.z,0,255)>>3)<<10);
}
static __attribute__((noinline)) u16 plate(int x,int y){
    static const uint8_t ramp[][3]={
        {255,247,172},{255,153,71},{219,57,90},{123,43,140},
        {64,73,183},{48,151,192},{38,202,192},{160,232,198},{241,251,222}
    };
    static const uint8_t ids[16][3]={
        {0,0,0},{119,210,82},{157,77,59},{154,162,187},
        {246,206,133},{25,127,234},{164,96,40},{43,141,59},
        {216,144,81},{220,63,56},{239,250,255},{255,230,38},
        {235,56,140},{202,103,114},{35,111,105},{87,69,126}
    };
    Surface h;V d;
    if(!primary(x,y,&h,&d))return 0;
    int a,mode=lens.o.output,t=h.t;
    switch(mode){
    case PLATE_NORMAL:
        return pack(add(mul(h.n,127),(V){128,128,128}));
    case PLATE_ID:
        return pack((V){ids[h.m][0],ids[h.m][1],ids[h.m][2]});
    case PLATE_FALSE:{
        /* Transfer stops every seven blocks. Sky is black in all survey plates. */
        int k=low(2047,t/112);
        const uint8_t *stop=ramp[k>>8];
        return pack(mix((V){stop[0],stop[1],stop[2]},
                        (V){ramp[(k>>8)+1][0],ramp[(k>>8)+1][1],ramp[(k>>8)+1][2]},k&255));
    }
    case PLATE_AO:{
        int visibility=0;
        /* Cosine-weighted quadrature. Occluders past four blocks have no
           influence. Reuse the local contact test from photographic shading. */
        for(unsigned i=0;i<8;i++){
            Surface b;
            V r=oriented(h.n,disk((i*391u<<16)+(i*8192u+4096u)));
            visibility+=march(lift(h),r,16384,1,&b)?b.t>>6:256;
        }
        a=(visibility*contact(h)*31+262144)>>19;
        break;
    }
    case PLATE_LIGHT:{
        V l=times(solar(h,lens.sun,1),contact(h));
        if(lens.n)l=add(l,lamplight(lift(h),h.n));
        return pack(shift(l,1));
    }
    case PLATE_INVERSE:
        a=1+30*4*4096/(4*4096+t);
        break;
    case PLATE_Z:{
        int c=(d.x*lens.sn+d.z*lens.cs)>>12;
        t=t*c>>12;
        /* fall through */
    }
    default:
        a=31-low(30,(30*t+28*4096)/(56*4096));
    }
    return a*1057;
}

/* A second diffuse reflection has no dependency on a stored image. Limit
   branching to one secondary path, with a second independent estimate for
   high-contact corners. The total bounce count never exceeds two per path. */
static FAST __attribute__((noinline)) V extended(Surface h,V sun,u32 seed){
    V base=pigment(h);
    if(h.m==LAMP)return base;
    int c=contact(h);
    V direct=times(solar(h,sun,1),c);
    V l={0,0,0};
    int count=c<238?2:1;
    for(int k=0;k<count;k++){
        Surface b;
        V d=oriented(h.n,disk(seed));
        if(march(lift(h),d,9*4096,0,&b)){
            int strength=high(0,86-(b.t>>9));
            V incident=shade(b,sun,hash(seed+231),4);
            l=add(l,mix(direct,incident,strength));
        }else l=add(l,direct);
        seed=hash(seed+419);
    }
    if(count==2)l=shift(l,1);
    if(lens.n)l=add(l,lamplight(lift(h),h.n));
    return product(l,base);
}
static FAST __attribute__((noinline)) V softSun(u32 seed){
    V v=disk(seed);
    V dx=mul(lens.right,v.x),dy=mul(lens.up,v.z);
    return unit(add(lens.sun,shift(add(dx,dy),18)));
}

/* Longer underwater paths lose red sooner. The asymptote uses the selected
   phase's indirect illumination. RGB is still in display code units. */
static FAST V immerse(V colour,int t){
    int k=high(0,t>>8);
    V fog=product((V){24,143,177},lens.ambient);
    if(!k)return colour;
    V transmission={ratio(256*36,36+k),ratio(256*104,104+k),ratio(256*157,157+k)};
    return add(fog,product(sub(colour,fog),transmission));
}
static FAST __attribute__((noinline)) V wetExit(Surface h,V d,V sun,u32 seed){
    /* From inside water the normal points into water. Test the reflected
       bottom ray before applying Snell's law or total internal reflection. */
    Surface b;
    int vn=dot(d,h.n);
    V mirror=sub(d,mul(h.n,2*vn));
    V reflected=march(lift(h),mirror,12*4096,1,&b)?
        immerse(shade(b,sun,seed,1),b.t):immerse((V){0,0,0},30*4096);
    V tangent=times(sub(d,mul(h.n,vn)),341);
    int sq=(1<<24)-dot(tangent,tangent);
    if(sq<=0)return reflected;
    V out=sub(tangent,mul(h.n,root(sq)));
    V through=march(sub(h.p,h.n),out,30*4096,0,&b)?
        mist(shade(b,sun,seed,1),b.t):skyLight(out);
    int glancing=clip(256+(vn>>4),0,256);
    return mix(through,reflected,12+(glancing*glancing*glancing>>16));
}

FAST u16 tracePixel(int x,int y,int sample){
    Optics *o=&lens.o;
    if(o->output>=PLATE_RANGE)return plate(x,y);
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
        if(q>=4){jx+=((s>>3)&2)-1;jy+=((s>>4)&2)-1;}
        if(q==5){
            /* Two complementary 8x8 interleaves. Alternate diagonal per
               pixel and mirror alternate sensor points to avoid a DC shift. */
            int half=(sample>>6)&1;
            jx-=half;
            jy-=half^((x+y)&1);
            if(x&1)jx=-jx;
            if(y&1)jy=-jy;
        }
    }
    int xx=x*16-1912+jx,yy=(80+o->cam.pitch-y)*16-8+jy;
    V p=lens.eye;
    if(q>=2&&o->aperture){
        /* Golden-angle pupil, stratified area and per-pixel rotation. */
        int bits=q==2?2:q==3?4:q==4?6:7;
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
    V rgb;
    int wet=lens.medium;
    if(q>=2&&o->aperture)wet=sampleAt(p)==WATER?2:0;
    if(!march(p,d,56*4096,wet,&h))
        rgb=wet?immerse((V){0,0,0},56*4096):skyLight(d);
    else{
        if(q==5)light=softSun(hash(seed+2));
        else if(q>=2){
            u32 a=hash(seed+2);
            light=add(light,(V){(int)(a&127)-64,(int)((a>>7)&127)-64,(int)((a>>14)&127)-64});
        }
        if(h.m==WATER)rgb=wet?wetExit(h,d,light,seed):water(h,d,light,seed);
        else rgb=q==5?extended(h,light,seed):shade(h,light,seed,q);
        rgb=wet?immerse(rgb,h.t):mist(rgb,h.t);
    }
    if(o->output==PLATE_GREY){
        int v=(54*rgb.x+183*rgb.y+19*rgb.z+128)>>8;
        rgb=(V){v,v,v};
    }
    int bias=(seed>>29);
    int r=develop(rgb.x,bias),g=develop(rgb.y,bias),b=develop(rgb.z,bias);
    return r|(g<<5)|(b<<10);
}
