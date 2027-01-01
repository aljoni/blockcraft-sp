// Photographs of the imported and procedural worlds, plus a real mod build.
#define EMBED_SUITE
#include "world_play.c"
#undef EMBED_SUITE
static void framePair(const char *colour,const char *depth){
    unsigned time=probe(20),cnt=probe(18);
    unsigned x=probe(32),z=probe(34),y=probe(33),a=probe(36),b=probe(37),phase=probe(35);
    for(int j=0;j<2;j++){
        if(j){
            tap(SELECT);until(7,150);run(0,8);
            for(int k=0;k<4;k++)tap(R);
            tap(A);until(6,90);run(0,95);
        }
        assert(probe(61)==(unsigned)(4*j));
        tap(A);until(9,8000);run(0,6);
        assert(probe(20)==time && cnt==probe(18) && x==probe(32) && y==probe(33) &&
               z==probe(34) && a==probe(36) && b==probe(37) && phase==probe(35));
        mark(j?depth:colour);
        printf("Tripod %u %u %u angles %u %d phase %u centre %u scans %u\n",x,y,z,a,(int)b,phase,probe(63),probe(27));
        tap(B);until(6,95);run(0,85);
    }
    closeCore();
}
int main(void){
    setbuf(stdout,NULL);
    for(unsigned i=1;i<=2;i++){
        memset(ram,255,sizeof ram);opening();begin(START);map(i);camera();
        unsigned h=probe(33)+3*256;
        for(int k=0;k<150 && probe(33)<h;k++)run(L|UP,1);
        run(0,95);tap(SELECT);until(7,130);run(0,7);
        tap(UP);for(int k=0;k<(i==1?8:5);k++)tap(RIGHT);
        tap(A);until(6,100);run(0,98);
        if(i==1)framePair("world/summit","world/summit-range");
        else framePair("world/atoll","world/atoll-range");
    }
    memset(ram,255,sizeof ram);opening();begin(START);
    rack();enable(5);exitRack();run(R|DOWN,44);run(0,90);tap(A);
    run(0,22);run(R|UP,42);run(DOWN|RIGHT,13);run(DOWN,42);run(0,210);
    assert(probe(18)==14);camera();quality(1,1);
    framePair("world/portico","world/portico-range");
    return 0;
}
