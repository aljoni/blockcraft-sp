#include "core.h"
int main(void){
    memset(ram,255,sizeof ram);
    boot("build/restore04.gba");
    for(int i=0;i<15000 && probe(0)!=0x04ed;i+=20)run(0,20);
    assert(probe(0)==0x04ed);
    if(probe(1)){fprintf(stderr,"restore assertion line %u\n",probe(1));return 1;}
    printf("PASS staged bridge, collisions, 4080 inserts, reloaded overlay and 4080 refunds %08x\n",probe(2));
    closeCore();
}
