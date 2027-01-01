// Round-trip a disposable two-generation world through the actual previous ROM.
#define main oldTests
#include "suite.c"
#undef main

int main(int argc,char **argv) {
    assert(argc==2||argc==3);memset(ram,255,sizeof ram);
    rom=argv[1]; opening();begin(A);
    run(R|DOWN,45);run(0,84);tap(A);run(0,92);assert(probe(18)==1);
    saveGame();closeCore();
    unsigned char copy[32768];memcpy(copy,ram,sizeof copy);
    rom=argc==3?argv[2]:"OpenSP.gba";opening();begin(A);
    assert(probe(13)==1 && probe(18)==1 && probe(45)==6);
    menu(0);tap(UP);tap(A);until(10,130);run(0,6);
    tap(RIGHT);tap(RIGHT);tap(A);tap(RIGHT);tap(A);tap(B);until(2,30);
    tap(B);until(5,40);run(0,150);assert(probe(46)==3 && probe(47)==1);
    tap(B);run(0,90);assert(!probe(18));
    void *mem=NULL;assert(g->savedataClone(g,&mem)==sizeof ram);
    assert(!memcmp(copy,mem,sizeof ram));free(mem);
    saveGame();closeCore();
    rom=argv[1];opening();begin(A);assert(probe(13)==1 && !probe(18));closeCore();
    printf("PASS %s edit -> current active scripts unchanged SRAM until Save World -> original reload\n",argv[1]);
}
