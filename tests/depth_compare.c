/* Read-only cross-check of unscaled emulator captures from optical_play.c.
   The shader is shared C. This separately checks host/ARM parity, progress
   accumulation, camera controls and RGB555 presentation. */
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
static void quantisation(void){
    const unsigned levels[]={14,254,65534};
    double errors[3]={0},worst[3]={0};
    unsigned count=0;
    for(int y=0;y<160;y++)for(int x=0;x<240;x++){
        unsigned range=lensDepth(x,y);
        if(!range)continue;
        count++;
        for(int i=0;i<3;i++){
            double scale=levels[i]/56.,d=range/4096.;
            double error=d-(int)(d*scale+.5)/scale;
            if(error<0)error=-error;
            errors[i]+=error;
            if(error>worst[i])worst[i]=error;
        }
    }
    assert(count);
    printf("Bridge %u surface hits, hypothetical uniform range codes reserving one for sky\n",count);
    for(int j=0;j<3;j++)printf("%u codes, mean %.6f max %.6f additional error in blocks\n",
        levels[j]+1,errors[j]/count,worst[j]);
}
static void compare(const char *name,Optics o,int spp){
    char path[120];snprintf(path,sizeof path,"build/plates/%s.rgb",name);
    FILE *f=fopen(path,"rb");assert(f);
    lensSetup(o);
    unsigned mismatches=0;
    for(int y=0;y<160;y++)for(int x=0;x<240;x++){
        int sum[3]={0};
        for(int s=0;s<spp;s++){
            u16 c=tracePixel(x,y,s);
            for(int i=0;i<3;i++)sum[i]+=(c>>(5*i))&31;
        }
        for(int i=0;i<3;i++){
            int v=getc(f);assert(v!=EOF);
            int coded=(sum[i]+spp/2)/spp;
            if(coded!=(v>>3))mismatches++;
        }
    }
    assert(getc(f)==EOF);fclose(f);
    printf("Host / ARM %-11s %3d spp, %u channel differences out of 115200\n",name,spp,mismatches);
    assert(!mismatches);
    if(o.output==PLATE_RANGE)quantisation();
}
int main(int argc,char **argv){
#if defined(__APPLE__)
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    assert(argc==2);setbuf(stdout,NULL);
    worldInit(4217,1024,1024);
    FILE *log=fopen(argv[1],"r");assert(log);
    Optics o={.fov=144,.focus=9};
    char line[512];
    int count=0;
    while(fgets(line,sizeof line,log)){
        if(!strncmp(line,"Lens Q8 ",8)){
            Camera *c=&o.cam;
            int n=sscanf(line,"Lens Q8 %d %d %d phase %d yaw %d pitch %d at clock %d",
                &c->x,&c->eye,&c->z,&c->phase,&c->yaw,&c->pitch,&c->clock);
            assert(n==7 && c->x>=256000 && c->x<270000 && c->z>=256000 && c->z<270000 &&
                   c->eye>=256 && c->eye<=8192 && (unsigned)c->phase<128 &&
                   (unsigned)c->yaw<1024 && c->pitch>=-128 && c->pitch<=128);
            c->clock>>=2;
        }
        char name[32];
        if(sscanf(line,"capture plates/%31s",name)!=1)continue;
        const char *plate[]={"colour","mono","range","inverse","false","normal","material","ao","light","forward"};
        Optics a=o;
        a.quality=1;
        int samples=1;
        if(!strcmp(name,"fine")||!strcmp(name,"focus")){
            a.quality=2;samples=4;
            if(!strcmp(name,"focus"))a.aperture=4;
        }else if(!strcmp(name,"night"))a.cam.phase=96;
        else if(!strcmp(name,"day"))a.cam.phase=40;
        else if(!strcmp(name,"plus")){a.quality=5;samples=128;}
        else if(!strcmp(name,"water-range"))a.output=PLATE_FALSE;
        else if(strcmp(name,"underwater")&&strcmp(name,"surface")){
            int i=0;
            while(i<PLATE_COUNT&&strcmp(plate[i],name))i++;
            if(i==PLATE_COUNT)continue;
            a.output=i;
        }
        compare(name,a,samples);
        count++;
    }
    fclose(log);
    assert(count>=17);
    printf("PASS %d full mGBA frames compared with native shader\n",count);
}
