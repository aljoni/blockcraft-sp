#include "camera.h"
#include "tracer.h"
#include "audio.h"
#include "world.h"
static Optics o;
static const char *modes[]={"PREVIEW","PHOTO","FINE","ULTRA","EXPERIMENT"};
static const int spp[]={1,1,4,16,64};
static volatile u16 *const film=(volatile u16*)0x06000000;
static void video(void){
    waitBlank();IO16(0)=128;
    for(int i=0;i<38400;i++)film[i]=0;
    IO16(0x20)=IO16(0x26)=256;IO32(0x28)=IO32(0x2c)=0;
    IO16(0)=0x443;
}
static void reset(void){
    waitBlank();IO16(0)=128;page=(volatile u16*)0x0600a000;
}
static void composeInfo(void){
    hudBegin();hudBox(4,5,232,24,1);
    hudText(9,8,12,modes[o.quality]);hudText(82,8,10,"A SHOOT  SELECT SETTINGS");
    hudText(9,19,7,"L HEIGHT  R LOOK  B BACK");
    hudNumber(176,19,12,o.fov);hudText(197,19,11,"PX");
    waitBlank();commitHud();
}
static void options(void){
    int n=0;
    for(;;){
        rect(0,0,240,160,1);
        text(11,7,12,"OPENSP / DARKROOM");
        span(0,20,240,13);
        const char *name[]={"QUALITY","FOCAL LENGTH","FOCUS BLOCKS","APERTURE","EXPOSURE /3 EV","LIGHT PHASE"};
        int *v[]={&o.quality,&o.fov,&o.focus,&o.aperture,&o.exposure,&o.cam.phase};
        int inc[]={1,10,2,1,1,4};
        int low[]={0,100,2,0,-3,0},high[]={4,240,30,4,3,127};
        for(int i=0;i<6;i++){
            int y=28+i*15;
            if(n==i)rect(7,y-3,226,13,3);
            text(14,y,10,name[i]);
            if(i)number(152,y,11,*v[i],0,"");
            else text(152,y,12,modes[o.quality]);
        }
        number(11,121,12,spp[o.quality],0," RAYS/PIXEL    B CANCEL SHOT");
        text(11,135,7,"D-PAD  ADJUST      A  COMPOSE");
        text(11,147,7,"L/R   MOVE WITH D-PAD IN VIEW");
        flip(1,0);meter[4]=7;
        unsigned k;do{waitBlank();k=keys()>>16;}while(!k);
        if(k&(A|B|SELECT|START))return;
        if(k&(UP|DOWN))n=(n+(k&UP?5:1))%6;
        if(k&(LEFT|RIGHT)){
            int b=*v[n]+(k&LEFT?-1:1)*inc[n];
            if(n==5)*v[n]=b&127;
            else *v[n]=b<low[n]?high[n]:b>high[n]?low[n]:b;
        }
        fx(SWAP,0);
    }
}
static int preview(int step){
    Optics q=o;q.quality=0;
    lensSetup(q);
    for(int y=0;y<160;y+=step){
        for(int x=0;x<240;x+=step){
            u16 v=tracePixel(x+step/2,y+step/2,0);
            for(int j=y;j<y+step;j++)for(int i=x;i<x+step;i++)film[j*240+i]=v;
        }
        if(step==2&&(keyLatch&0xffff00ff))return 0;
    }
    return 1;
}
static int show,phase;
static u32 origin,refresh;
static int pollShot(unsigned done,unsigned total){
    unsigned k=keys()>>16;
    if(k&B)return 0;
    if(k&SELECT){show=!show;if(!show)hudOff();}
    unsigned now=meter[1];
    if(now-refresh>=15||done==total){
        refresh=now;meter[25]=done;meter[26]=total;meter[27]=now-origin;
        if(show){
            hudBegin();hudBox(4,15,232,14,1);
            hudText(9,18,12,modes[o.quality]);
            hudNumber(76,18,11,phase);hudText(90,18,7,"SPP");
            hudNumber(119,18,11,(now-origin)*100/5973);hudText(153,18,7,"S");
            hudText(169,18,10,"B CANCEL");
            hudBox(4,28,done*232/total,1,12);
            waitBlank();commitHud();
        }
    }
    return 1;
}
// The first sample lives in VRAM. Subsequent samples are summed in strips,
// holding three exact 11-bit channel sums per pixel until the final resolve.
static u16 sums[240*4][3];
static int printPlate(void){
    int samples=spp[o.quality];
    unsigned total=38400*samples,done=0;
    meter[4]=8;meter[24]=o.quality;
    meter[25]=0;meter[26]=total;meter[27]=0;
    origin=refresh=meter[1];show=1;phase=1;
    lensSetup(o);
    for(int i=0;i<38400;i++){
        film[i]=tracePixel(i%240,i/240,0);
        if((++done&15)==0&&!pollShot(done,total))return 0;
    }
    meter[28]=meter[1]-origin;
    if(samples>1){
        for(int row=0;row<160;row+=4){
            int base=row*240;
            for(int i=0;i<960;i++){
                u16 c=film[base+i];
                sums[i][0]=c&31;sums[i][1]=(c>>5)&31;sums[i][2]=c>>10;
            }
            for(int s=1;s<samples;s++){
                phase=s+1;
                for(int i=0;i<960;i++){
                    u16 c=tracePixel(i%240,row+i/240,s);
                    sums[i][0]+=c&31;sums[i][1]+=(c>>5)&31;sums[i][2]+=c>>10;
                    if((++done&15)==0&&!pollShot(done,total))return 0;
                }
                if(s==3||s==15||s==63){
                    int sh=s==3?2:s==15?4:6;
                    for(int i=0;i<960;i++){
                        int r=(sums[i][0]+s/2+1)>>sh;
                        int g=(sums[i][1]+s/2+1)>>sh;
                        int b=(sums[i][2]+s/2+1)>>sh;
                        film[base+i]=r|(g<<5)|(b<<10);
                    }
                }
            }
        }
    }
    hudOff();meter[4]=9;meter[27]=meter[1]-origin;
    for(;;){
        waitBlank();unsigned k=keys()>>16;
        if(k&(B|A|START))return 1;
        if(k&SELECT){
            if(IO16(0)&0x1000)hudOff();
            else{
                hudBegin();hudBox(4,15,232,14,1);hudText(9,18,12,"DONE");
                hudNumber(50,18,11,samples);hudText(69,18,7,"SPP");
                hudNumber(102,18,11,meter[27]*100/5973);hudText(137,18,7,"S");
                hudText(166,18,10,"B RETURN");waitBlank();commitHud();
            }
        }
    }
}
static int clamp(int q,int a,int b){return q<a?a:q>b?b:q;}
void photography(Camera start){
    o=(Optics){start,144,9,0,0,1};
    video();keys();
    int update=1,fine=0;unsigned last=0;
    for(;;){
        meter[4]=6;meter[32]=o.cam.x;meter[33]=o.cam.eye;meter[34]=o.cam.z;
        meter[35]=o.cam.phase;meter[36]=o.cam.yaw;meter[37]=o.cam.pitch;
        if(update){preview(8);composeInfo();update=0;last=meter[1];fine=0;}
        waitBlank();unsigned k=keys(),edge=k>>16;
        if(edge&B){reset();return;}
        if(edge&SELECT){reset();options();video();update=1;continue;}
        if(edge&A){
            hudOff();fx(SWAP,0);
            if(!printPlate())meter[29]++;
            keys();update=1;continue;
        }
        k|=edge;
        int turn=!!(k&RIGHT)-!!(k&LEFT),fwd=!!(k&UP)-!!(k&DOWN);
        if(turn||fwd){
            int strafe=0;
            if(k&R){o.cam.pitch=clamp(o.cam.pitch+fwd*4,-128,128);strafe=turn;fwd=0;}
            else{
                o.cam.yaw=(o.cam.yaw+turn*7)&1023;
                if(k&L){o.cam.eye=clamp(o.cam.eye+fwd*70,300,32*256);fwd=0;}
            }
            int dx=(SIN(o.cam.yaw)*fwd+COS(o.cam.yaw)*strafe)*87>>12;
            int dz=(COS(o.cam.yaw)*fwd-SIN(o.cam.yaw)*strafe)*87>>12;
            o.cam.x=clamp(o.cam.x+dx,start.x-2048,start.x+2048);
            o.cam.z=clamp(o.cam.z+dz,start.z-2048,start.z+2048);
            update=1;
        }else if(!fine&&meter[1]-last>10){fine=preview(2);}
    }
}
