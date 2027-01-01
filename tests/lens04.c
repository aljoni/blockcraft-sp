// Isolated cartridge lab. This deliberately includes the tracer for access to
// the traversal result. It shares no execution path with production extraction.
#include "../src/tracer.c"
void audioFrame(void){}
void worldProgress(int n){(void)n;}
void worldOverlay(int x,int z){(void)x;(void)z;}
enum {SIZE=80*54};
static u16 last[SIZE];
static Optics observation(int i){
    const int q[]={0,1,2,5,1,5,1,5,3,4,2,5};
    Camera c={1024*256+128,12*256+404,1024*256+128,48,-14,1,2,36,128};
    if(i>=4&&i<8){
        c.z=1040*256+128;
        c.eye=i>=6?5*256+128:11*256+60;
        c.yaw=512;
        c.pitch=i>=6?36:-64;
    }
    if(i>=10){c.eye=6201;c.pitch=92;}
    return (Optics){c,144,9,i&2?3:0,0,q[i],0,0};
}
static void timings(void){
    for(int i=0;i<12;i++){
        lensSetup(observation(i));
        u32 t=cycles(),h=2166136261u;
        for(int y=0;y<160;y+=3)for(int x=0;x<240;x+=3)
            h=(h^tracePixel(x,y,(y*13+x*29)&127))*16777619u;
        meter[10+i*2]=cycles()-t;
        meter[11+i*2]=h;
    }
}
// 1/256 block is a deliberate sub-pixel dolly. Hold the world clock and
// preserve the same four strata for both seed policies.
static void temporal(void){
    for(int j=0;j<2;j++)for(int pass=0;pass<5;pass++){
        Optics o=observation(2);
        o.aperture=3*j;
        o.cam.x+=pass>=3;
        lensSetup(o);
        unsigned sad=0,changed=0,i=0;
        int first=(pass==2||pass==4)?4:0;
        for(int y=0;y<160;y+=3)for(int x=0;x<240;x+=3){
            int r=2,g=2,b=2;
            for(int s=0;s<4;s++){
                u16 p=tracePixel(x,y,first+s);
                r+=p&31;g+=(p>>5)&31;b+=p>>10;
            }
            u16 p=(r>>2)|((g>>2)<<5)|((b>>2)<<10);
            if(!pass)last[i]=p;
            changed+=last[i]!=p;
            for(int ch=0;ch<15;ch+=5)sad+=ab(((p>>ch)&31)-((last[i]>>ch)&31));
            i++;
        }
        if(pass){
            meter[40+j*8+pass*2-2]=changed;
            meter[40+j*8+pass*2-1]=sad;
        }
    }
}
static u32 state=1;
static unsigned next(void){
    state=1664525*state+1013904223;
    return state;
}
static int dir(unsigned i){
    static const int axis[]={0,1,-1,4096,-4096,3072,-3072,1024};
    return (i&3)?axis[next()>>29]:(int)(next()%8193)-4096;
}
static void rays(void){
    unsigned sum=2166136261u,hit=0;
    for(int i=0;i<65536;i++){
        // Exercise the wrap at 127, a point one unit beyond the window,
        // axis-aligned rays, ties, above the ceiling and short shadow rays.
        lens.cx=950+next()%149;
        lens.cz=950+next()%149;
        int frac=(i&1)?0:(int)(next()&255);
        int x=lens.cx-41+(int)(next()%83);
        int z=lens.cz-41+(int)(next()%83);
        int y=(int)(next()%35)-1;
        int u=dir(i),v=dir(i),w=dir(i);
        if((i&7)==0)v=w=u;
        int limit=(i&1)?56*4096:(int)(next()%65536)-3850;
        Surface h;
        int found=march((V){x*256+frac,y*256+frac,z*256+frac},(V){u,v,w},limit,i%3,&h);
        hit+=found;
        sum=(sum^found)*16777619u;
        if(found){
            int fields[]={h.p.x,h.p.y,h.p.z,h.n.x,h.n.y,h.n.z,h.m,h.t};
            for(int k=0;k<8;k++)sum=(sum^fields[k])*16777619u;
        }
        if((i&8191)==8191)meter[60+(i>>13)]=sum;
    }
    meter[68]=hit;
}
void openSP(void){
    videoInit();
    worldInit(4217,1024,1024);
    for(int y=10;y<=15;y++)for(int x=1028;x<1033;x+=4)
        worldPut(x,y,1034,y==15?LAMP:WOOD);
    meter[4]=worldGet(1024,5,1040);
    timings();
    temporal();
    rays();
    meter[3]=1;
    for(;;)waitBlank();
}
