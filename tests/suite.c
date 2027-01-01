// Real cartridge, scripted buttons, synthetic SRAM, read-only observations.
#include "core.h"
static const char *rom="OpenSP.gba";
static double hz=16777216./280896.;
static void tap(int k){run(k,4);run(0,5);}
static int until(int mode,int maximum){
    int n=0;
    while(probe(4)!=(unsigned)mode&&n<maximum){run(0,1);n++;}
    if(probe(4)!=(unsigned)mode){
        fprintf(stderr,"F %d timeout waiting for %d, in %d / %d\n",frame,mode,probe(4),probe(25));
        snap("fail");abort();
    }
    return n;
}
static void mark(const char *name){
    snap(name);
    printf("%s at scan %d  state %d  pos %.2f %.2f %.2f  view %d %d  edits %u  step %u\n",
        name,frame,probe(4),probe(10)/256.,probe(11)/256.,probe(12)/256.,
        probe(16),(int)probe(17),probe(18),probe(21));fflush(stdout);
}
static void opening(void){
    boot(rom);int n=until(1,1800);run(0,4);
    printf("Title after %d scans, world init incl. progress %u cycles, storage %d\n",n,probe(3),(int)probe(13));
}
static void begin(int key){
    tap(key);until(5,380);run(0,80);
}
static void menu(int n){
    tap(START);until(2,45);run(0,4);
    for(int i=0;i<n;i++)tap(DOWN);
}
static void camera(void){
    menu(3);tap(A);until(6,60);run(0,90);
}
static void quality(int q,int sunset){
    tap(SELECT);until(7,110);run(0,5);
    if(q==0)tap(LEFT);
    for(int i=1;i<q;i++)tap(RIGHT);
    if(sunset){tap(UP);for(int i=0;i<10;i++)tap(RIGHT);}
    mark("settings");
    tap(A);until(6,40);run(0,90);
}
static void stack(void){
    unsigned a=0x03006800,b=0x03007e00;
    while(a<0x03007e00&&g->busRead32(g,a)==0xa15c7349)a+=4;
    while(b<0x03007f98&&g->busRead32(g,b)==0xa15c7349)b+=4;
    printf("Deepest stack words, system %u of 5632 bytes  IRQ %u of 408\n",0x03007e00-a,0x03007f98-b);
    assert(a>0x03006c00 && b>0x03007e40);
}
static void shoot(int q,int sunset){
    char name[64];
    opening();begin(A);camera();quality(q,sunset);
    if(sunset){
        for(int i=0;i<160&&probe(33)<12*256+400+3*256;i++)run(UP|L,1);
        for(int i=0;i<160&&probe(32)<262272+510;i++)run(RIGHT|R,1);
        run(0,115);
    }
    printf("Lens position %.2f %.2f %.2f phase %u\n",probe(32)/256.,probe(33)/256.,probe(34)/256.,probe(35));

    snprintf(name,sizeof name,"compose%d",q);mark(name);
    unsigned day=probe(20);
    tap(A);until(8,80);assert(probe(24)==(unsigned)q);
    int mid=0;
    for(int n=0;n<220000 && probe(4)==8;n+=4){
        run(0,4);
        if(!mid&&probe(25)>18000){
            snprintf(name,sizeof name,"develop%d",q);mark(name);mid=1;
        }
        if(mid==1&&probe(25)>39200){
            snprintf(name,sizeof name,"sample%d",q);mark(name);mid=2;
        }
        if(mid==2&&probe(25)>probe(26)/2){
            snprintf(name,sizeof name,"half%d",q);mark(name);mid=3;
        }
    }
    until(9,1);run(0,4);snprintf(name,sizeof name,"finished%d",q);mark(name);
    printf("preset %d / %u samples / first %u scans %.3fs / total %u scans %.3fs\n",
        q,probe(26),probe(28),probe(28)/hz,probe(27),probe(27)/hz);
    assert(day==probe(20));
    tap(SELECT);run(0,6);snprintf(name,sizeof name,"stats%d",q);mark(name);
    tap(B);until(6,90);run(0,24);tap(B);until(5,160);run(0,80);
    assert(probe(20)-day<800);
    stack();closeCore();
}
static void record(int k,int n,const char *name){
    unsigned old=probe(5),time=probe(1),audio=probe(2),chunks=probe(8),sum=0,max=0,sim=0,slowSim=0,gen=0;
    int changes=0,delay=0,delta=0,gap=0,worst=0;
    static color_t before[240*160];
    memcpy(before,pixels,sizeof pixels);
    for(int i=0;i<n;i++){
        unsigned prevDraw=probe(5),prevChunks=probe(8);
        run(k,1);gap++;
        if(memcmp(before,pixels,sizeof pixels)){
            if(!delay)delay=i+1;
            changes++;memcpy(before,pixels,sizeof pixels);
        }
        if(probe(5)!=prevDraw){
            unsigned t=probe(6);if(t>max)max=t;sum+=t;
            if(gap>worst)worst=gap;
            gap=0;delta++;
        }
        if(probe(7)>slowSim)slowSim=probe(7);
        sim+=probe(7);
        if(probe(8)!=prevChunks && probe(9)>gen)gen=probe(9);
    }
    printf("%s LCD=%d polls=%u new_draws=%u changed=%d changed_Hz=%.2f firstChanged=%d maxGap=%d mean/maxRender=%u/%u peakSim=%u peakStreamBatch=%u chunks=%u audio=%.3f%%\n",
        name,n,probe(1)-time,probe(5)-old,changes,changes*hz/n,delay,worst,delta?sum/delta:0,max,slowSim,gen,probe(8)-chunks,(probe(2)-audio)*100./(n*280896));
    assert(probe(1)-time==(unsigned)n);
}
static void metrics(void){
    opening();begin(A);
    mark("standing");printf("Stationary settle %u scans, final pass %u cycles\n",probe(23),probe(6));
    record(RIGHT,256,"turn");run(0,90);
    record(R|UP,58,"tilt up");run(0,90);
    record(LEFT,256,"open sky");run(0,90);
    record(R|DOWN,94,"tilt down");run(0,90);
    record(RIGHT,256,"ground");run(0,85);
    run(R|UP,36);run(0,100);
    record(UP,200,"walk");run(0,130);mark("waterside");
    record(UP|L,200,"swim");run(0,90);mark("swim");
    record(RIGHT,256,"riverbed");stack();closeCore();
}
static void saveGame(void){
    menu(1);tap(A);run(0,65);assert(probe(15)==1);mark("verified");
    tap(B);tap(B);until(5,120);run(0,85);
}
static void persistence(void){
    opening();begin(A);run(R|DOWN,42);run(0,85);
    tap(A);run(0,80);assert(probe(18)==1);mark("build");saveGame();
    tap(B);run(0,80);assert(!probe(18));saveGame();
    stack();closeCore();
    opening();assert(probe(13)==1);begin(A);assert(!probe(18));closeCore();
    ram[16384+20]^=1;
    opening();assert(probe(13)==2);mark("recovery");begin(A);assert(probe(18)==1);mark("restored");closeCore();
    for(int i=0;i<32768;i++)ram[i]=(unsigned char)(i*173+15);
    opening();assert((int)probe(13)==-1);mark("protected");begin(A);
    run(R|DOWN,42);run(0,70);tap(A);run(0,85);assert(probe(18)==1);mark("volatile");
    menu(1);tap(A);run(0,20);tap(B);tap(B);run(0,70);closeCore();
    for(int i=0;i<32768;i++)assert(ram[i]==(unsigned char)(i*173+15));
    memset(ram,0,sizeof ram);
    opening();begin(START);assert(probe(14));closeCore();
    for(int i=0;i<32768;i++)assert(!ram[i]);
    puts("PASS cold reboot, corrupt latest, older generation, protected boot and manual volatile");
}
static void cancel(void){
    opening();begin(A);camera();quality(4,0);
    for(int i=0;i<3;i++){
        tap(A);until(8,80);run(0,i?100:1);
        int j=0;while(probe(4)==8&&j<100){run(B,1);j++;}
        printf("Cancel %d took %d scans\n",i,j);assert(probe(4)==6);
        run(0,55);
    }
    tap(B);until(5,60);run(0,85);
    menu(5);tap(A);tap(DOWN);tap(A);tap(B);run(0,90);
    unsigned start=changes;run(0,120);
    printf("Both channels muted / changes %u\n",changes-start);assert(changes==start);
    saveGame();stack();closeCore();
    changes=0;
    opening();run(0,65);
    printf("Saved mute reload: %u total mixer transitions at boot\n",changes);
    assert(changes<3);
    closeCore();
}
int main(int argc,char **argv){
    memset(ram,255,sizeof ram);assert(argc>1);
    if(argc==3&&strstr(argv[2],".gba"))rom=argv[2];
    if(!strcmp(argv[1],"metrics"))metrics();
    else if(!strcmp(argv[1],"save"))persistence();
    else if(!strcmp(argv[1],"cancel"))cancel();
    else shoot(atoi(argv[1]),argc>2);return 0;
}
