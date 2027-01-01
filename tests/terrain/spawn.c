/* Standalone instrumentation ROM. No menu, save, audio or scripting. */
#include "world.h"
#include "paint.h"
extern const u8 alpine[],archipelago[];
void worldProgress(int n){(void)n;}
void worldOverlay(int x,int z){(void)x;(void)z;}
void audioFrame(void){}
void openSP(void){
    videoInit();
    for(int scene=0;scene<3;scene++) {
        const u8 *p=scene==0?0:scene==1?alpine+128:archipelago+128;
        if(p&&!terrainValid(p,41024))for(;;){}
        terrainSet(p);
        int x,y,z;
        worldSpawn(4217,&x,&y,&z);
        unsigned t=cycles();
        worldInit(4217,x,z);
        meter[3]=cycles()-t;
        Camera v={x*256+128,y*256+400,z*256+128,48,-21,24,1,38,3072};
        t=cycles();
        setup(v);
        render(0,240,0);
        meter[4]=cycles()-t;
        flip(1,v.phase);
        while(!(keys()&A)){}
        while(keys()&A){}
    }
    for(;;){}
}
