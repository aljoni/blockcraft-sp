// Optional reproduction test. Use only a reviewed ROM and a disposable output directory.
// These are the button sequences in README.md, with a cold boot for each picture.
#define main capture_main
#include "capture.c"
#undef main
static void taps(unsigned k, int n) { while(n--)press(k); }
int main(int argc, char **argv) {
    assert(argc==4);
    unsigned n=atoi(argv[2]),mode=atoi(argv[3]);
    memset(ram,255,sizeof ram);
    boot(argv[1]);
    if(!getenv("FULL_LCD")){
        ((struct GBA*)g->board)->video.frameskip=999;
        g->setAVStream(g,NULL);
    }
    until(1);
    double began=clock_s();
    int start=frame;
    press(SELECT);until(12);
    switch(n){
        case 0:break;
        case 2520:taps(START,2);taps(SELECT,2);taps(UP,3);break;
        case 5930:taps(START,5);press(SELECT);press(DOWN);press(SELECT);press(DOWN);press(SELECT);press(UP);break;
        case 9390:taps(START,8);press(SELECT);taps(DOWN,3);press(SELECT);taps(UP,3);break;
        case 10890:taps(START,9);press(SELECT);press(UP);press(SELECT);taps(DOWN,2);press(SELECT);press(UP);break;
        default:return 2;
    }
    if(mode==7)press(L);
    else if(mode==4||mode==2)taps(R,mode);
    else return 2;
    assert(probe(72)==n&&probe(77)==mode);
    press(A);until(14);
    capture(n,mode,began,start);
    press(SELECT);run(0,4);
    press(START);until(5);run(0,90);
    assert(probe(14));
    closeCore();
    for(int i=0;i<32768;i++)assert(ram[i]==255);
    return 0;
}
