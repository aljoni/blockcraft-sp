/* Analytic axis-aligned fixtures. Depth is checked before RGB555 transfer. */
#include <math.h>
static void depthFixtures(void){
    memset(vox,0,sizeof vox);memset(top,0,sizeof top);
    Optics o=base;
    o.cam.yaw=0;o.cam.pitch=0;o.cam.eye=12*256+128;
    o.quality=1;
    for(int p=PLATE_RANGE;p<PLATE_COUNT;p++){
        o.output=p;
        assert(!centre(o) && !lensDepth(120,80));
    }
    for(int x=990;x<1060;x++)for(int y=1;y<24;y++)worldPut(x,y,1030,STONE);
    o.output=PLATE_RANGE;
    int range=centre(o);
    double max=0,mean=0;
    unsigned changed=0;
    for(int y=0;y<160;y++)for(int x=0;x<240;x++){
        double u=(x+.5-120)/144.,v=(79.5-y)/144.;
        double truth=5.5*sqrt(1.+u*u+v*v);
        double error=fabs(lensDepth(x,y)/4096.-truth);
        if(error>max)max=error;
        mean+=error;
        if(pixel(x,y,0)!=range)changed++;
    }
    printf("5.5 block plane 38400 rays, mean %.7f max %.7f blocks vs analytical range\n",mean/38400,max);
    assert(max<0.02&&changed>100);
    o.output=PLATE_Z;
    int z=centre(o);
    for(int y=0;y<160;y++)for(int x=0;x<240;x++)assert(pixel(x,y,0)==z);
    o.output=PLATE_NORMAL;assert(centre(o)==16+32*16); /* face towards -Z */
    o.output=PLATE_ID;int id=centre(o);
    o.output=PLATE_AO;assert(centre(o)==32767);
    o.output=PLATE_INVERSE;int inv=centre(o);
    o.output=PLATE_FALSE;int far=centre(o);
    o.quality=5;o.aperture=4;o.focus=2;o.exposure=-3;
    assert(centre(o)==far&&pixel(120,80,127)==far);
    worldPut(1024,12,1027,WOOD);
    assert(centre(o)!=far);
    o.output=PLATE_ID;assert(centre(o)!=id);
    o.output=PLATE_INVERSE;assert(centre(o)>inv);
    o.output=PLATE_RANGE;assert(centre(o)>range);
    unsigned d=lensDepth(120,80);assert(d>10230 && d<10255);
    worldPut(1024,12,1027,AIR);
    o.output=PLATE_AO;
    worldPut(1023,12,1029,STONE);assert(centre(o)<32767);
    worldPut(1023,12,1029,AIR);
    o.output=PLATE_COLOUR;o.quality=1;o.exposure=0;o.aperture=0;
    int dry=centre(o);
    for(int z0=1024;z0<1030;z0++)worldPut(1024,12,z0,WATER);
    int wet=centre(o);
    assert(wet!=dry);
    d=lensDepth(120,80);assert(d>22510&&d<22545);
    worldPut(1024,12,1030,AIR); /* exit at the same geometric depth */
    assert(centre(o)!=wet && lensDepth(120,80)==d);
    o.output=PLATE_GREY;
    int grey=centre(o);
    assert((grey&31)==(grey>>10) && ((grey>>5)&31)==(grey&31));
    o.output=PLATE_COLOUR;o.quality=5;o.aperture=4;
    o.cam.pitch=64;
    lensSetup(o);
    for(int s=0;s<128;s++)for(int x=0;x<240;x+=9)
        assert(pixel(x,80,s)==pixel(x,80,s));
    /* The shallow and steep rays hit the same kind of horizontal water
       interface. Only the steep one can see material above the water. */
    memset(vox,0,sizeof vox);memset(top,0,sizeof top);
    for(int x=1016;x<1032;x++)for(int z0=1018;z0<1044;z0++){
        worldPut(x,4,z0,SAND);
        worldPut(x,5,z0,WATER);worldPut(x,6,z0,WATER);
    }
    o.cam.eye=5*256+128;o.cam.pitch=128;o.quality=1;o.aperture=0;
    int steep[2],shallow[2];
    for(int side=0;side<2;side++){
        for(int x=1021;x<1028;x++)for(int z0=1024;z0<1043;z0++)
            worldPut(x,9,z0,side?SNOW:CLAY);
        lensSetup(o);
        steep[side]=pixel(120,0,0);
        shallow[side]=pixel(120,140,0);
    }
    printf("Submerged changing ceiling, steep %04x / %04x, shallow %04x / %04x\n",
           steep[0],steep[1],shallow[0],shallow[1]);
    assert(steep[0]!=steep[1] && shallow[0]==shallow[1]);
    puts("PASS mode separation, centre pinhole optics, plane Z, normals, ID, occlusion, submerged interface and 128 spp repeatability");
}
