#include "core.h"
int main(int argc,char **argv){
    assert(argc==2);
    boot(argv[1]);
    const char *name[]={"landlab/stock","landlab/alpine","landlab/archipelago"};
    for(unsigned i=0;i<3;i++){
        for(int j=0;j<300 && probe(0)!=i+1;j++)run(0,1);
        assert(probe(0)==i+1);
        run(0,2);
        printf("%s cache %u cycles, native frame %u cycles\n",name[i],probe(3),probe(4));
        snap(name[i]);
        run(A,2);
    }
    g->deinit(g);
}
