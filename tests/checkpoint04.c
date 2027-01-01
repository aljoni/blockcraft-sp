// Compare an uninterrupted exposure and two resumptions in newly booted cores.
// State buffers are made and consumed only here, never imported from disk.
#define main worker_main
#include "capture.c"
#undef main
static void cold(void){
    memset(ram,255,sizeof ram);boot("OpenSP-Cinema.gba");
    g->setAVStream(g,NULL);
    ((struct GBA*)g->board)->video.frameskip=999;
    size=g->busRead32(g,0x0810000c);
}
static unsigned rgb[19200],world[4400],len;
static void compare(int first){
    until(14);
    unsigned count=probe(81)+probe(18);
    assert(count<4400);
    if(first)len=count;
    assert(count==len);
    for(unsigned i=0;i<count;i++){
        unsigned addr=i<probe(81)?probe(80)+4*i:probe(82)+4*(i-probe(81));
        unsigned word=g->busRead32(g,addr);
        if(first)world[i]=word;
        assert(word==world[i]);
    }
    for(int i=0;i<19200;i++){
        u32 word=g->busRead32(g,0x06000000+4*i);
        if(first)rgb[i]=word;
        assert(word==rgb[i]);
    }
    printf("Tick %u RGB %08x state %08x exposure %u LCD scans\n",probe(69),probe(75),probe(70),probe(27));
}
static void *checkpoint(void){
    void *buf=malloc(g->stateSize(g));assert(buf&&g->saveState(g,buf));return buf;
}
int main(void){
    cold();until(1);press(SELECT);until(12);press(R);press(R);selectFrame(5930);
    press(A);compare(1);
    press(B);until(12);
    printf("mGBA core snapshot %zu bytes\n",g->stateSize(g));
    void *start=checkpoint();
    selectFrame(5940);press(A);until(8);
    while(probe(25)<18000)advance(0);
    printf("Interrupt at %u of %u samples\n",probe(25),probe(26));
    void *half=checkpoint();
    compare(1);closeCore();
    cold();assert(g->loadState(g,half));compare(0);closeCore();free(half);
    cold();assert(g->loadState(g,start));selectFrame(5940);press(A);compare(0);closeCore();free(start);
    cold();until(1);press(SELECT);until(12);press(R);press(R);selectFrame(5940);press(A);compare(0);closeCore();
    puts("PASS new cores at mid-exposure, post-tick boundary and independent selection. Complete RGB555 and serial words equal.");
}
