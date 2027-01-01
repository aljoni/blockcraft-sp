#include "core.h"
int main(int argc,char **argv){
    assert(argc==2);
    boot(argv[1]);
    while(probe(3)<1&&frame<24000)run(0,3);
    assert(probe(3)==1 && probe(4)==5);
    for(int i=0;i<12;i++)printf("sampled %2d  %10u  %08x\n",i,probe(10+i*2),probe(11+i*2));
    for(int i=0;i<8;i++)printf("temporal %d  %u changed  %u SAD\n",i,probe(40+2*i),probe(41+2*i));
    printf("rays 65536  %u hits, cumulative digests",probe(68));
    for(int i=60;i<68;i++)printf(" %08x",probe(i));
    puts("");
    closeCore();
}
