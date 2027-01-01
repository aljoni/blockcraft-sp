#include "core.h"
int main(int argc,char **argv) {
    assert(argc==3);
    unsigned digest=(unsigned)strtoul(argv[2],NULL,10);
    boot(argv[1]);
    for(int i=0;i<200 && probe(0)!=0xFEED3456;i++) run(0,1);
    assert(probe(0)==0xFEED3456);
    const char *labels[]={"raw","packed","delta","runs"};
    for(int i=0;i<4;i++) {
        assert(probe(2+i*2)==digest);
        printf("%-6s %8u cycles = %6.2f cycles/height, digest %08x PASS\n",
               labels[i],probe(1+i*2),probe(1+i*2)/65536.0,digest);
    }
    g->deinit(g);
}
