#include "world.h"
#include "paint.h"
void audioFrame(void){}
void worldProgress(int n){(void)n;}
void worldOverlay(int x,int z){(void)x;(void)z;}
void openSP(void){
    videoInit();
    u32 t=cycles();worldInit(4217,1024,1024);meter[3]=cycles()-t;
    int yaw=48,pitch=-14,m=0;
    for(;;){
        unsigned k=keys(),edge=k>>16;
        if(edge&A)m=(m+1)%5;
        if(k&LEFT)yaw-=17;
        if(k&RIGHT)yaw+=17;
        if((k&UP)&&pitch<120)pitch+=6;
        if((k&DOWN)&&pitch>-120)pitch-=6;
        int step=m==3?1:m==4?3:2;
        Camera v={1024*256+128,12*256+404,1024*256+128,yaw,pitch,19,step,36,0};
        t=cycles();setup(v);render(0,240/step,m>=3?0:m);meter[4+m]=cycles()-t;
        meter[11]=m;meter[9]=yaw;meter[10]=pitch;
        flip(step,v.phase);
    }
}
