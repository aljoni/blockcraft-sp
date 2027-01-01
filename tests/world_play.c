// ROM observer and cold-start event tape. No savestates or emulated RAM writes.
#define RECORD_INPUT
static void recordInput(int,int);
#define main priorSuite
#include "suite.c"
#undef main
static FILE *tape;
static int length,lastKey;
static void recordInput(int k,int n){
    if(!tape)return;
    if(k!=lastKey||!n){
        if(length)fprintf(tape,"%d %d\n",lastKey,length);
        lastKey=k;length=0;
    }
    length+=n;
}
static void rack(void){
    menu(0);tap(UP);tap(A);until(10,140);run(0,5);
}
static void choose(unsigned id){
    for(int i=0;i<12&&probe(43)!=id;i++)tap(RIGHT);
    assert(probe(43)==id);
}
static void map(unsigned i){
    rack();choose(i+7);run(0,25);tap(A);until(11,35);
    run(0,35);tap(START);until(5,850);run(0,115);
    assert(probe(57)==i && !probe(18));
    printf("Map %u init incl. progress %u cycles\n",i,probe(3));
}
static void enable(unsigned i){
    choose(i);tap(A);
    if(i>=5){until(11,35);tap(START);until(10,30);}
    assert(probe(46)&(1u<<(i-2)));
}
static void exitRack(void){
    tap(B);until(2,40);tap(B);until(5,60);run(0,80);
}
static void save(void){
    menu(1);tap(A);run(0,75);assert(probe(15)==1);
    tap(B);tap(B);until(5,120);run(0,85);
}
static void replay(void){
    static unsigned char expected[32768];
    static color_t image[38400];
    u32 end[80];
    for(unsigned i=0;i<80;i++)end[i]=probe(i);
    memcpy(image,pixels,sizeof image);
    recordInput(0,0);fclose(tape);tape=NULL;
    closeCore();memcpy(expected,ram,sizeof ram);
    memset(ram,255,sizeof ram);frame=0;
    boot(rom);
    FILE *f=fopen("reports/World.events","r");assert(f);
    int keys,n;
    while(fscanf(f,"%d%d",&keys,&n)==2){
        assert(n>0 && n<=5000 && keys>=0 && keys<1024);
        run(keys,n);
    }
    fclose(f);
    for(unsigned i=0;i<80;i++)assert(end[i]==probe(i));
    assert(!memcmp(image,pixels,sizeof image));
    closeCore();assert(!memcmp(ram,expected,sizeof ram));
    printf("PASS replay %d scans. 80 meters, final framebuffer and 32768 SRAM bytes identical\n",frame);
}
static void inventory(int steps){
    tap(SELECT);until(3,45);
    for(int i=0;i<steps;i++)tap(RIGHT);
    tap(A);until(5,60);run(0,85);
}
static void outdoor(void){
    memset(ram,255,sizeof ram);
    tape=fopen("reports/World.events","w");assert(tape);
    opening();begin(A);
    printf("Discovery 10 packs %u cycles\n",probe(39));
    assert(probe(45)==6 && !probe(41) && probe(40)==1);
    film=fopen("build/world.raw","wb");pcm=fopen("build/world.pcm","wb");assert(film&&pcm);
    mark("world/estuary");run(0,85);
    map(1);mark("world/alpine");run(0,80);
    record(LEFT,19,"alpine");run(0,100);
    mark("world/ridge");
    map(2);mark("world/archipelago");run(0,75);
    record(LEFT,80,"islands");run(0,90);mark("world/reef");
    rack();choose(10);tap(A);until(11,30);tap(START);until(5,850);run(0,100);
    assert(!probe(57));
    rack();
    for(unsigned j=2;j<=7;j++){
        enable(j);
        if(j==5){mark("world/rack");run(0,60);}
    }
    exitRack();
    assert(probe(46)==63);
    unsigned t=probe(1),vm=probe(51),fx=probe(56);
    run(R|DOWN,44);run(0,90);mark("world/aim");
    tap(A);run(0,22);mark("world/base");
    run(R|UP,42);run(DOWN|RIGHT,13);run(DOWN,42);run(0,3);mark("world/posts");
    run(0,67);mark("world/lintel");run(0,130);mark("world/arch");
    printf("Architect writes %u refusals %u delta count %u cycles %u high %u\n",
        probe(58),probe(60),probe(18),probe(59),probe(65));
    assert(probe(58)>=9 && !probe(54));
    record(RIGHT,256,"six active");run(0,105);
    unsigned elapsed=probe(1)-t;
    printf("6 active %u scans VM %u palette %u cost %.4f%% peak tick %u weighted %u drops %u\n",
        elapsed,probe(51)-vm,probe(56)-fx,100.*(probe(51)-vm+probe(56)-fx)/(280896.*elapsed),
        probe(52),probe(64),probe(55));
    menu(4);for(int j=0;j<4;j++)tap(RIGHT);tap(B);until(5,40);run(0,120);mark("world/dusk");
    run(0,70);
    menu(4);for(int j=0;j<4;j++)tap(RIGHT);tap(B);until(5,40);run(0,150);mark("world/night");
    run(0,85);
    fclose(film);fclose(pcm);film=pcm=NULL;
    save();stack();replay();
}
static void terrainSave(void){
    memset(ram,255,sizeof ram);
    opening();begin(A);map(1);
    run(R|DOWN,44);run(0,85);tap(A);run(0,90);assert(probe(18)==1);
    save();closeCore();
    unsigned char copy[32768];memcpy(copy,ram,sizeof copy);
    rom="build/compat.gba";opening();assert((int)probe(13)==-2);mark("world/missing");begin(A);
    assert(probe(14) && !probe(57));menu(1);tap(A);run(0,35);closeCore();assert(!memcmp(copy,ram,sizeof ram));
    rom="OpenSP.gba";opening();begin(A);
    assert(probe(57)==1 && probe(13)==1 && probe(18)==1 && !probe(46));
    map(2);assert(probe(14));closeCore();assert(!memcmp(copy,ram,sizeof ram));
    puts("PASS saved Alpine edits, protected missing pack, restored matching terrain, replacement volatile");
}
static void localWater(void){
    memset(ram,255,sizeof ram);opening();begin(START);
    rack();enable(7);exitRack();inventory(7);
    assert(probe(19)==4);
    run(R|DOWN,44);run(0,90);tap(A);run(0,100);
    mark("world/ebb");
    run(0,120);mark("world/flood");
    run(0,120);
    printf("Tides %u commits %u refused, cycles total %u peak %u\n",probe(58),probe(60),probe(59),probe(65));
    assert(probe(58)==2 && probe(18)==1);
    closeCore();
}
static void lensTest(void){
    memset(ram,255,sizeof ram);opening();begin(START);
    rack();tap(LEFT);assert(probe(43)==11);
    tap(A);assert(probe(68)==1);mark("world/lens");exitRack();
    camera();assert(probe(35)==64);
    tap(SELECT);until(7,110);run(0,8);mark("world/afterglow");
    tap(A);until(6,90);run(0,60);tap(A);until(8,80);run(0,75);
    assert(probe(24)==2 && probe(26)==192000);
    tap(B);until(6,90);run(0,95);tap(B);until(5,160);run(0,90);
    rack();tap(LEFT);tap(A);assert(!probe(68));exitRack();
    camera();assert(probe(35)!=64);
    closeCore();
    puts("PASS ten slots, Afterglow load, cancellation, default lens restoration");
}
#ifndef EMBED_SUITE
int main(int argc,char **argv){
    (void)argv;setbuf(stdout,NULL);
    if(argc<=1)outdoor();
    terrainSave();localWater();lensTest();
}

#endif
