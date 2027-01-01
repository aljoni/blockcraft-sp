#include "mods.h"
#include "vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static _Alignas(4) uint8_t data[MOD_SLOT_BYTES];
int main(int argc,char **argv) {
    assert(argc==3);
    FILE *src=fopen(argv[1],"rb");
    assert(src);
    ModRegistry r;
    modsScan(&r,data,fread(data,1,sizeof data,src));
    fclose(src);
    assert(r.scriptCount==1);
    Scripts s={0};
    vmSet(&s,0,r.scripts[0]+128);
    for(int t=1;t<=atoi(argv[2]);t++) {
        if(t==10 || t==26 || t==70) vmEvent(&s,VM_PLACE,t==70?8:11);
        if(t==120) vmEvent(&s,VM_REMOVE,11);
        if(t==240) vmEvent(&s,VM_DAY,0);
        Inputs in={(t*4)&65535,{1024,12,1025,11}};
        assert(vmTick(&s,&in)<=VM_GLOBAL && s.active==1);
        VM *v=s.vm;
        printf("%d %u",t,v->effects);
        for(int i=0;i<v->header[8];i++) printf(" %d",(int32_t)v->state[i]);
        puts("");
    }
}
