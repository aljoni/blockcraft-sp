/* Headless emulation only. Input is the keypad or a previously saved mGBA core.
 * stdout goes to expose.py, each ASCII event header precedes its binary payload.
 * No host writes to emulated RAM. No disk save, no external BIOS.
 */
#include "../tests/core.h"
#include <signal.h>
#include <errno.h>
#include <limits.h>

#define MAGIC 0x42564c31u
enum { MENU=1, BUSY, FINISHED, PAUSED };
static volatile sig_atomic_t stop;
static void requestStop(int signo) { (void)signo; stop=1; }

static void fail(const char *message) {
    fprintf(stderr,"labgrab: %s (scan %d)\n",message,frame);
    exit(2);
}
static unsigned integer(const char *s) {
    char *end;
    errno=0;
    unsigned long x=strtoul(s,&end,10);
    if(errno||!*s||*end||x>INT_MAX)fail("bad numeric argument");
    return (unsigned)x;
}
static void advance(unsigned key) { g->setKeys(g,key);g->runFrame(g);frame++; }
static void tap(unsigned key) { advance(key);advance(key);advance(0);advance(0); }
/* Repainting the menu can outlast a tap. Wait until the ROM acknowledges
 * each arrow before sending another edge to the key latch. */
static void option(unsigned key,int index,unsigned value) {
    tap(key);
    for(unsigned i=0;i<240;i++){
        if(probe(index)==value)return;
        advance(0);
    }
    fail("selection outside menu");
}
static void until(unsigned state) {
    for(unsigned i=0;i<2000;i++){
        if(probe(0)==MAGIC&&probe(2)==state)return;
        advance(0);
    }
    fail("timed out waiting for ROM state");
}
static unsigned stack(unsigned start,unsigned end) {
    unsigned p=start;
    while(p<end&&g->busRead32(g,p)==0xa15c7349u)p+=4;
    if(p==start)fail("stack guard touched");
    return end-p;
}
static void sendEvent(const char *name,const void *data,size_t size) {
    unsigned sys=stack(0x3006800,0x3007e00),irq=stack(0x3007e00,0x3007f98);
    printf("%s %d %u %u %zu",name,frame,sys,irq,size);
    for(int i=0;i<32;i++)printf(" %u",probe(i));
    putchar('\n');
    if((size&&fwrite(data,1,size,stdout)!=size)||fflush(stdout))fail("output interrupted");
}
static void snapshot(const char *kind) {
    size_t n=g->stateSize(g);
    void *state=calloc(n,1);
    if(!state||!g->saveState(g,state))fail("core state export failed");
    sendEvent(kind,state,n);
    free(state);
}
static void picture(void) {
    if((g->busRead16(g,0x04000000)&7)!=3)fail("expected Mode 3");
    static u8 raw[76800];
    u32 digest=2166136261u;
    for(unsigned i=0;i<38400;i++){
        u16 rgb=g->busRead16(g,0x06000000+2*i);
        if(rgb&0x8000)fail("unused high bit set in RGB555");
        raw[2*i]=rgb&255;raw[2*i+1]=rgb>>8;
        digest=(digest^rgb)*16777619u;
    }
    if(digest!=probe(11))fail("framebuffer checksum disagrees with ROM");
    sendEvent("complete",raw,sizeof raw);
}
int main(int argc,char **argv) {
    if(argc!=9)return 2;
    unsigned scene=integer(argv[2]),preset=integer(argv[3]);
    unsigned interval=integer(argv[4]),stop_at=integer(argv[5]),pause_at=integer(argv[6]);
    unsigned full=integer(argv[7]),restore=integer(argv[8]);
    if(scene>127||preset>4||interval<1)return 2;
    signal(SIGINT,requestStop);
    signal(SIGTERM,requestStop);
    withoutFile=2;
    boot(argv[1]);
    g->setAVStream(g,NULL);
    if(!full)((struct GBA*)g->board)->video.frameskip=999;
    if(restore){
        if(restore!=g->stateSize(g))fail("mGBA core snapshot size mismatch");
        void *state=malloc(restore);
        if(!state||fread(state,1,restore,stdin)!=restore||!g->loadState(g,state))
            fail("cannot load checkpoint");
        free(state);
        if(probe(0)!=MAGIC||probe(2)!=BUSY)fail("invalid checkpoint state");
    }else{
        until(MENU);
        for(int i=0;i<4;i++)advance(0);
        for(unsigned i=0;i<scene;i++)option(RIGHT,3,i+1);
        for(unsigned i=0;i<preset;i++)option(UP,4,i+1);
        if(probe(3)!=scene||probe(4)!=preset)fail("selection outside menu");
        tap(A);until(BUSY);
    }
    if(probe(3)!=scene||probe(4)!=preset)fail("ROM scene or preset mismatch");
    sendEvent(restore?"resume":"start",NULL,0);
    unsigned active=0;
    while(probe(2)!=FINISHED){
        if(probe(0)!=MAGIC||probe(2)!=BUSY)fail("unexpected ROM state");
        if(stop||(stop_at&&active>=stop_at)){
            snapshot("interrupted");
            g->deinit(g);return 0;
        }
        if(pause_at&&active>=pause_at){
            tap(B);until(PAUSED);advance(0);
            sendEvent("pause",NULL,0);
            unsigned p=probe(5);
            for(int i=0;i<36;i++)advance(0);
            if(probe(5)!=p||probe(2)!=PAUSED)fail("render advanced during pause");
            tap(A);until(BUSY);pause_at=0;
            sendEvent("unpause",NULL,0);
        }
        if(active&&!(active%interval))snapshot("checkpoint");
        advance(0);active++;
        if(frame>=INT_MAX-10000)fail("session scan limit");
    }
    picture();
    g->deinit(g);return 0;
}
