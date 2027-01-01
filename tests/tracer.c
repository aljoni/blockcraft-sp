/* Native optics tests. The scene is the actual mutable voxel cache. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(__APPLE__)
#include <pthread/qos.h>
#endif
#include "tracer.h"
#include "world.h"
#include "art.inc"
void worldProgress(int n){(void)n;}
void worldOverlay(int x,int z){(void)x;(void)z;}
static Optics base={
    .cam={.x=262272,.z=262272,.eye=12*256+400,.yaw=48,.pitch=-21,.phase=24,.clock=24*128},
    .fov=144,.focus=12,.quality=2
};
static unsigned draws;
static u16 pixel(int x,int y,int n){
    u16 a=tracePixel(x,y,n);draws++;
    assert(a<32768);
    return a;
}
static unsigned sweep(Optics o,int n){
    unsigned h=2166136261u;
    lensSetup(o);
    for(int y=0;y<160;y+=3)for(int x=0;x<240;x+=3)h=(h^pixel(x,y,n))*16777619u;
    return h;
}
static int energy(u16 p){return (p&31)+((p>>5)&31)+(p>>10);}
static u16 centre(Optics o){lensSetup(o);return pixel(120,80,0);}
static void fixtures(void){
    memset(vox,0,sizeof vox);memset(top,0,sizeof top);
    Optics o=base;
    o.quality=1;o.cam.yaw=512;o.cam.pitch=0;o.cam.eye=12*256+128;o.cam.phase=64;
    /* Looking down -Z at a stone face. The low sun passes through a
       different column. An off-axis blocker must darken the same pixel. */
    worldPut(1024,12,1016,STONE);
    int sun=energy(centre(o));
    worldPut(1025,12,1022,STONE);
    int shade=energy(centre(o));
    assert(shade<sun);
    worldPut(1025,12,1018,LAMP);
    int lamp=energy(centre(o));assert(lamp>shade);
    printf("Sun / external blocker / local lamp: %d %d %d (sum of RGB555 channels)\n",sun,shade,lamp);
    memset(vox,0,sizeof vox);memset(top,0,sizeof top);
    o.cam.yaw=0;o.cam.pitch=-36;o.cam.phase=24;
    for(int x=1022;x<=1026;x++)for(int z=1027;z<1042;z++){
        worldPut(x,10,z,WATER);worldPut(x,9,z,STONE);
    }
    o.quality=0;int dry=centre(o);
    o.quality=1;int lake=centre(o);
    /* This wall intersects the upward reflection only. */
    for(int y=11;y<=16;y++)for(int x=1022;x<=1026;x++)worldPut(x,y,1036,CLAY);
    int reflected=centre(o);assert(reflected!=lake);
    o.quality=0;assert(centre(o)==dry);
    o.quality=1;
    for(int z=1027;z<1036;z++)worldPut(1024,9,z,SNOW);
    int bed=centre(o);assert(bed!=reflected);
    printf("Water / reflected clay / changed bed: %04x %04x %04x\n",lake,reflected,bed);
    /* A wall is just outside the eye ray. Its geometry remains constant
       while the material changes. Test only indirect colour transfer. */
    int bounce[2]={0},single[2];
    for(int side=0;side<2;side++){
        for(int z=1027;z<1036;z++){
            worldPut(1024,10,z,STONE);
            for(int y=11;y<=16;y++)worldPut(1023,y,z,side?SNOW:CLAY);
        }
        o.quality=1;single[side]=centre(o);
        o.quality=4;lensSetup(o);
        for(int s=0;s<64;s++)bounce[side]+=energy(pixel(120,80,s));
    }
    assert(single[0]==single[1]&&bounce[1]>bounce[0]);
    printf("Off-axis clay / snow: direct unchanged, experimental sums %d %d\n",bounce[0],bounce[1]);
    /* Poison outside the lens window. Any read beyond the guaranteed area
       must not affect the rendered sample or steal a local light slot. */
    o.quality=4;unsigned before=sweep(o,27);
    for(int x=960;x<1088;x++)for(int z=960;z<1088;z++)
        if(abs(x-1024)>40||abs(z-1024)>40)for(int y=1;y<24;y++)worldPut(x,y,z,LAMP);
    assert(before==sweep(o,27));
}
#include "depth.h"
static void validate(void){
    unsigned first=sweep(base,0);
    for(int q=0;q<6;q++){
        for(int t=0;t<8;t++){
            Optics o=base;
            o.cam.phase=t*16;o.cam.clock=t*2048;
            o.cam.pitch=t&1?128:-128;
            o.cam.yaw=t*128;
            o.cam.eye=t&2?8192:970;
            o.quality=q;
            o.fov=t&4?100:240;
            o.focus=t&1?2:30;
            o.aperture=t&2?4:0;o.exposure=t&4?-3:3;
            unsigned h=sweep(o,t*9);
            assert(h==sweep(o,t*9));
        }
    }
    assert(first==sweep(base,0));
    int old=worldGet(1025,13,1027);
    assert(old==AIR);
    worldPut(1025,13,1027,LAMP);
    assert(first!=sweep(base,0));
    worldPut(1025,13,1027,old);
    assert(first==sweep(base,0));
    fixtures();depthFixtures();
    printf("Optics %u pixel calls, deterministic, mutable lamp, pitch and parameter boundaries pass. Spawn %08x\n",draws,first);
}
int main(int argc,char **argv){
#if defined(__APPLE__)
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    worldInit(4217,1024,1024);
    if(argc==1){validate();return 0;}
    /* Optional RGB stream. Phase quality sample-count yaw pitch fov aperture focus dx dy dz. */
    if(argc<4)return 1;
    Optics o=base;
    o.cam.phase=atoi(argv[1])&127;o.cam.clock=o.cam.phase*128;
    o.quality=atoi(argv[2]);int n=atoi(argv[3]);if(n<1||n>128||o.quality<0||o.quality>5)return 1;
    if(argc>4)o.cam.yaw=atoi(argv[4])&1023;
    if(argc>5){o.cam.pitch=atoi(argv[5]);if(o.cam.pitch< -128||o.cam.pitch>128)return 1;}
    if(argc>6)o.fov=atoi(argv[6]);
    if(argc>7)o.aperture=atoi(argv[7]);
    if(argc>8)o.focus=atoi(argv[8]);
    if(argc==12){
        int dx=atoi(argv[9]),dy=atoi(argv[10]),dz=atoi(argv[11]);
        if(dx< -8||dx>8||dy< -8||dy>8||dz< -8||dz>8)return 1;
        o.cam.x+=dx*256;o.cam.eye+=dy*256;o.cam.z+=dz*256;
    }
    lensSetup(o);
    for(int y=0;y<160;y++)for(int x=0;x<240;x++){
        int c[3]={0};
        for(int k=0;k<n;k++){
            unsigned w=pixel(x,y,k);
            for(int i=0;i<3;i++)c[i]+=(w>>(5*i))&31;
        }
        for(int i=0;i<3;i++)putchar(c[i]*255/(n*31));
    }
    return 0;
}
