#include "core.h"
#include "ops.h"
int main(int argc,char **argv) {
    assert(argc==2);
    boot(argv[1]);
    for(int i=0;i<200 && probe(0)!=READY;i++) run(0,1);
    assert(probe(0)==READY);
    for(int p=0;p<4;p++) {
        unsigned n=1+p*5;
        State expected={0,0,7};
        for(int i=0;i<REPEATS;i++) {
            if(p<2) expected[1]^=1;
            else {
                expected[0]+=3;
                if(expected[0]>=17) { expected[0]=0; expected[1]^=1; }
                expected[2]=expected[2]*13+expected[0];
            }
        }
        for(int j=0;j<3;j++) assert(probe(n+2+j)==expected[j]);
        printf("%-5s %-8s %2u bytes, %7u cycles / %d = %7.2f, final state %u %u %08x PASS\n",
            p<2?"flip":"cycle",p&1?"register":"stack",probe(n+1),probe(n),REPEATS,
            probe(n)/(double)REPEATS,probe(n+2),probe(n+3),probe(n+4));
    }
    g->deinit(g);
}
