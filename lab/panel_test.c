/* Regression of the GBA controls without injecting any state into memory. */
#define main snapshot_main
#include "capture.c"
#undef main
static void wait_frames(int n){while(n-->0)advance(0);}
static u32 buffer(const char *name){
    u32 h=2166136261u;
    FILE *f=name?fopen(name,"wb"):NULL;
    if(name)assert(f);
    for(int i=0;i<38400;i++){
        u16 c=g->busRead16(g,0x6000000+2*i);
        if(f){putc(c&255,f);putc(c>>8,f);}
        h=(h^c)*16777619u;
    }
    if(f)fclose(f);
    return h;
}
static void finish(void){
    int left=12000;
    while(probe(2)!=FINISHED && --left)advance(0);
    assert(left>0);
    assert(buffer(NULL)==probe(11));
}
int main(int argc,char**argv){
    assert(argc==2);
    withoutFile=2;boot(argv[1]);until(MENU);wait_frames(10);
    buffer("build/panel.bin");
    option(LEFT,3,10);wait_frames(10);option(DOWN,4,4);wait_frames(10);
    buffer("build/auto.bin");
    option(UP,4,0);wait_frames(10);option(RIGHT,3,0);wait_frames(10);
    tap(A);until(BUSY);wait_frames(100);
    tap(B);until(PAUSED);wait_frames(30);buffer("build/paused.bin");
    tap(B);until(MENU);wait_frames(10);
    option(RIGHT,3,1);wait_frames(10);tap(A);until(BUSY);wait_frames(116);
    tap(4);wait_frames(50);tap(4);wait_frames(60);buffer("build/exposing.bin");
    finish();assert(probe(11)==0xA977A0AAu);
    tap(4);wait_frames(12);buffer("build/receipt.bin");
    tap(4);wait_frames(12);assert(buffer(NULL)==probe(11));
    tap(B);until(MENU);wait_frames(15);
    option(LEFT,3,0);wait_frames(10);tap(A);until(BUSY);wait_frames(45);
    tap(4);finish();assert(probe(11)==0xC8C025D9u);
    printf("PASS wrap, cancel, expose, overlay restoration, consecutive cold-equivalent pictures. %08X in %d scans.\n",probe(11),frame);
    g->deinit(g);return 0;
}
