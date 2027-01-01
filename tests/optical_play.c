/* Darkroom emulation, synthetic cartridge, ordinary controller input only. */
#define main suiteMain
#include "suite.c"
#undef main
#include "tracer.h"

static unsigned frozen,epoch,forward,spot[6],centre;
static int legacy;
static void capture(const char *name){
    char label[64];
    snprintf(label,sizeof label,"plates/%s",name);
    snap(label);
    printf("capture %s  scan %d  state %u  done %u / %u  strip spp %u\n",
       label,frame,probe(4),probe(25),probe(26),probe(62));
}
static void checkSpot(int clock){
    for(int i=0;i<6;i++)if(clock||i!=3)assert(probe(32+i)==spot[i]);
    assert(probe(20)==frozen && probe(48)==epoch);
}
static void lockSpot(void){
    for(int i=0;i<6;i++)spot[i]=probe(32+i);
    frozen=probe(20);epoch=probe(48);
    printf("Lens Q8 %u %u %u phase %u yaw %u pitch %d at clock %u script tick %u\n",
        spot[0],spot[1],spot[2],spot[3],spot[4],(int)spot[5],frozen,epoch);
}
static void setupPlate(void){
    tap(SELECT);until(7,160);run(0,7);
}
static void compose(void){
    tap(A);until(6,80);run(0,92);
}
static void openShutter(int view,int quality){
    assert(probe(61)==(unsigned)view);
    tap(A);until(8,140);
    assert(probe(24)==(unsigned)quality);
}
static void exitResult(void){
    tap(B);until(6,90);run(0,70);
}
static void results(const char *name,int holdPhase){
    until(9,9000);run(0,4);
    assert(probe(25)==probe(26));
    checkSpot(holdPhase);
    printf("plate %u q%u  centre Q12 %u  first %u scans  total %u scans = %.3fs\n",
       probe(61),probe(24),probe(63),probe(28),probe(27),probe(27)/hz);
    capture(name);
}
static void shot(const char *name,int plate,int q,int phase){
    openShutter(plate,q);
    results(name,phase);
    exitResult();
}
static void stop(void){
    unsigned prev=probe(29);
    int n=0;
    while(probe(4)==8 && n<45){run(B,1);n++;}
    printf("Cancelled after %u work units in %d LCD scans\n",probe(25),n);
    assert(probe(4)==6 && probe(29)==prev+1);
    run(0,80);
}
static void bridge(void){
    if(!legacy)capture("gameplay");
    camera();
    /* Reproduce the 0.2 lantern ridge view from tests/suite.c. */
    setupPlate();
    tap(UP);for(int i=0;i<10;i++)tap(RIGHT);
    compose();
    for(int i=0;i<460 && probe(33)<4032;i++)run(L|UP,1);
    for(int i=0;i<460 && probe(32)<262770;i++)run(R|RIGHT,1);
    run(0,170);
    lockSpot();
    assert(spot[3]==64 && spot[4]==48 && spot[1]==4032);
    assert(spot[0]==262770 && spot[2]==262116 && (int)spot[5]==-21);
    if(!legacy)capture("compose");
}
static void allPlates(void){
    static const char *name[]={"colour","mono","range","inverse","false","normal","material","ao","light","forward"};
    for(int view=0;view<PLATE_COUNT;view++){
        if(view){setupPlate();tap(R);if(view==PLATE_FALSE)capture("settings");compose();}
        shot(name[view],view,1,1);
        if(!view)centre=probe(63);
        assert(probe(63)==centre);
        if(view==PLATE_Z)forward=probe(27);
    }
    setupPlate();tap(R);tap(START);compose();
    shot("smooth",0,1,1);
    setupPlate();tap(START);compose();
    shot("glow",0,1,1);
    setupPlate();tap(START);compose();
    openShutter(0,1);
    for(int i=0;i<3500 && (probe(25)<42200||probe(62));i++)run(0,1);
    assert(probe(25)>=42200 && !probe(62) && probe(4)==8);
    capture("filter");stop();
    setupPlate();tap(START);tap(RIGHT);compose();
    openShutter(0,2);
    for(int i=0;i<7500&&probe(25)<40000;i++)run(0,1);
    capture("fine-first");assert(probe(4)==8);
    for(int i=0;i<7500&&probe(25)<76800;i++)run(0,1);
    capture("fine-half");
    results("fine",1);exitResult();
    setupPlate();tap(DOWN);tap(DOWN);
    /* Keep the focus at nine blocks, close to the near lamps. */
    tap(DOWN);tap(LEFT); /* aperture 4 */
    compose();
    shot("focus",0,2,1);
    setupPlate();tap(LEFT);tap(UP);for(int i=0;i<8;i++)tap(RIGHT);
    compose();assert(probe(35)==96);shot("night",0,1,0);
    setupPlate();tap(UP);for(int i=0;i<14;i++)tap(LEFT);
    compose();assert(probe(35)==40);shot("day",0,1,0);
    printf("Matched measurements pass, forward Z %u scans\n",forward);
}
static void immersion(void){
    tap(B);until(5,220);run(0,75);
    run(UP,200);run(0,140);
    camera();
    for(int i=0;i<240 && (int)probe(37)<80;i++)run(R|UP,1);
    run(0,140);
    lockSpot();assert(spot[1]<6*256 && spot[2]>=1035*256);
    shot("underwater",0,1,1);
    setupPlate();tap(R);tap(R);tap(R);tap(R);compose();
    shot("water-range",4,1,1);
    setupPlate();for(int i=0;i<4;i++)tap(L);compose();
    for(int i=0;i<1200 && (int)probe(37)<128;i++)run(R|UP,1);
    run(0,120);
    lockSpot();assert(spot[5]==128);
    shot("surface",0,1,1);
}
static void experimental(int full){
    setupPlate();tap(LEFT);tap(LEFT);
    capture("plus-settings");compose();checkSpot(1);
    openShutter(0,5);
    assert(probe(26)==4915200);
    run(0,55);stop();checkSpot(1);
    openShutter(0,5);
    int stage=0;
    for(int i=0;i<550000&&probe(4)==8;i+=4){
        run(0,4);
        if(!stage&&probe(25)>21000){capture("plus-develop");stage++;}
        if(stage==1&&probe(25)>39100){capture("plus-first");stage++;}
        if(stage==2&&probe(25)>163000){
            capture("plus-strip");stack();stage++;
            printf("Plus first %u scans, sampled %u rays after %u scans\n",probe(28),probe(25),probe(27));
            if(!full){stop();checkSpot(1);return;}
        }
        if(stage==3&&probe(25)>2457600){capture("plus-half");stage++;}
    }
    assert(stage==4);
    results("plus",1);assert(probe(62)==128);
}
int main(int argc,char **argv){
    assert(argc==3);setbuf(stdout,NULL);
    memset(ram,255,sizeof ram);rom=argv[1];
    boot(rom);until(1,1800);run(0,4);begin(A);
    legacy=!strcmp(argv[2],"baseline");
    bridge();
    if(legacy){
        shot("base-colour",0,1,1);
        setupPlate();tap(RIGHT);compose();
        shot("base-fine",0,2,1);
    }else if(!strcmp(argv[2],"plates")){allPlates();immersion();}
    else experimental(!strcmp(argv[2],"full"));
    stack();closeCore();
    for(int i=0;i<32768;i++)assert(ram[i]==255);
    puts("PASS frozen world, exposure checks, stack canaries, unchanged synthetic SRAM");
}
