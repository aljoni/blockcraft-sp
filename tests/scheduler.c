// Every program first goes through the same bank guard as on cartridge.
#include <stdio.h>
#include <assert.h>
#include "vm.h"
#include "mods.h"
static _Alignas(4) uint8_t buf[8][1024];
static const uint8_t *payload(const char *name) {
    static unsigned used;
    assert(used<8);
    uint8_t *p=buf[used++];
    char path[128];
    snprintf(path,sizeof path,"build/%s.ospk",name);
    FILE *f=fopen(path,"rb");assert(f);
    size_t n=fread(p,1,1024,f);fclose(f);
    ModRegistry r;
    modsScan(&r,p,n);assert(r.scriptCount==1);
    return r.scripts[0]+128;
}

int main(void) {
    Scripts s={0};
    Inputs in={0};
    const uint8_t *busy=payload("busy"), *pulse=payload("Pulse");
    for(unsigned i=0;i<VM_COUNT;i++) vmSet(&s,i,busy);
    for(unsigned j=1;j<=13;j++) vmEvent(&s,VM_PLACE,j);
    for(unsigned i=0;i<VM_COUNT;i++) {
        assert(s.vm[i].pending==VM_QUEUE && s.vm[i].dropped==5);
    }
    for(int t=0;t<32;t++) {
        assert(vmTick(&s,&in)==VM_GLOBAL);
        for(int i=0;i<VM_COUNT;i++) {
            VM *v=s.vm+i;
            assert(v->state[0]==VM_QUEUE-v->pending);
            assert(v->pending<=VM_QUEUE-(t+1)/8);
        }
    }
    assert(vmTick(&s,&in)==0);
    for(unsigned i=0;i<VM_COUNT;i++) vmSet(&s,i,NULL);
    assert(!s.active);
    puts("PASS 128-slot cap, 8 x 64-op handlers, ordered deferral, queue saturation, no starvation");
    vmSet(&s,0,pulse);vmSet(&s,1,payload("fault"));
    vmSet(&s,2,payload("zero"));vmSet(&s,3,payload("late"));
    vmTick(&s,&in);
    assert(s.active==1 && s.vm[1].fault && s.vm[2].fault && s.vm[3].fault);
    vmSet(&s,1,payload("extremes"));vmTick(&s,&in);
    assert(s.vm[1].state[0]==0x80000000u && !s.vm[1].state[1] && !s.vm[1].fault);
    puts("PASS zero divisor, invalid timer bounds, isolated faults and signed DIV/MOD wrap");
    vmSet(&s,2,payload("storm"));
    for(int j=0;j<100000;j++) assert(vmTick(&s,&in)<=VM_GLOBAL);
    assert(s.vm[2].pending==7 && s.vm[2].dropped==99992 && s.vm[2].state[0]>99980);
    assert(s.vm[0].effects==1 && !s.vm[0].dropped);
    for(int j=0;j<256;j++) {
        vmSet(&s,0,NULL);
        assert(!s.vm[0].effects && !s.vm[0].due[1] && !s.vm[0].pending && !s.vm[0].state[0]);
        vmSet(&s,0,pulse);
        for(int n=1;n<=121;n++) {
            vmTick(&s,&in);
            assert(s.vm[0].effects==(n==121));
        }
    }
    puts("PASS 100000 storm ticks, unaffected neighbour and 256 complete Pulse restarts");
}
