/* Standalone OSVM2 fixtures. Only this harness consumes host files.
   Game-like test queries and commits use an isolated, small virtual voxel grid. */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#include "vm.h"
#include "mods.h"
#include "world.h"

enum { READ, WRITE, RNG, FAULT, EVENTS, ARCH, FORM, TIDE, LIGHT, BUSY, TOTAL=BUSY+8 };
static _Alignas(4) uint8_t valid[TOTAL][1024],invalid[1024];
static _Alignas(4) uint8_t bank[MOD_SLOTS*MOD_SLOT_BYTES];
static unsigned sizes[TOTAL];
static FILE *src;
static Scripts s;
static Inputs in;
static unsigned next(void) {
    uint32_t n;
    assert(fread(&n,sizeof n,1,src)==1);
    return n;
}
static void registry(void) {
    assert(next()==TOTAL);
    ModRegistry r;
    for(unsigned i=0;i<TOTAL;i++){
        unsigned n=sizes[i]=next();
        uint8_t *p=valid[i];
        assert(n<=1024 && fread(p,1,n,src)==n);
        for(unsigned k=0;k<n;k++){
            modsScan(&r,p,k);
            assert(!r.count&&!r.scriptCount&&!r.landCount);
            if(k>=128)assert(!vmValid(p+128,k-128));
        }
        modsScan(&r,p,n);
        assert(r.scriptCount==1&&!r.rejected&&r.scripts[0]==p);
    }
    unsigned bad=next();
    for(unsigned i=0;i<bad;i++){
        unsigned n=next();
        assert(n<=1024 && fread(invalid,1,n,src)==n);
        assert(!vmValid(invalid+128,n-128));
        modsScan(&r,invalid,n);
        assert(!r.scriptCount&&!r.count&&r.rejected==1);
    }
    memset(bank,255,sizeof bank);
    for(unsigned i=0;i<8;i++)memcpy(bank+i*MOD_SLOT_BYTES,valid[BUSY+i],sizes[BUSY+i]);
    memcpy(bank+8*MOD_SLOT_BYTES,valid[READ],sizes[READ]);
    memcpy(bank+9*MOD_SLOT_BYTES,invalid,sizeof invalid);
    modsScan(&r,bank,sizeof bank);
    assert(r.scriptCount==8&&r.rejected==2);
    for(unsigned i=0;i<8;i++)assert(r.scripts[i]==bank+i*MOD_SLOT_BYTES);
    printf("PASS C VM and registry validation, %u malformed, truncation, mixed and excess slots\n",bad);
}
static uint8_t grid[49][49][24];
static unsigned calls;
static uint8_t *column(int x,int z){
    assert(x>=1000&&x<=1048&&z>=1000&&z<=1048);
    return grid[x-1000][z-1000];
}
static int query(unsigned op,int x,int y,int z){
    uint8_t *col=column(x,z);
    assert(y>=0&&y<24);
    calls++;
    int h=23;
    while(h&&!col[h])h--;
    switch(op){
        case Q_GET: return col[y];
        case Q_HEIGHT: return h;
        case Q_SURFACE: return col[h];
        case Q_SOLID: return col[y]!=AIR&&col[y]!=WATER;
        case Q_WATER: return col[y]==WATER;
        default: assert(0);
    }
    return 0;
}
static uint32_t key(unsigned x,unsigned y,unsigned z){
    return x+(z<<11)+(y<<22);
}
static void setup(unsigned seed) {
    memset(grid,0,sizeof grid);
    calls=0;
    s=(Scripts){.query=query,.seed=seed};
    in=(Inputs){.day=12345,.player={1024,7,1024,BRICK}};
}
static void enable(unsigned slot,unsigned id){vmSet(&s,slot,valid[id]+MOD_HEADER);}
static void tick(void){
    unsigned ops=vmTick(&s,&in);
    assert(ops<=VM_GLOBAL&&s.weight<=VM_WEIGHT&&s.pending<=2*VM_COUNT);
    for(unsigned j=0;j<VM_COUNT;j++)assert(s.vm[j].pending<=VM_QUEUE);
}
static void dispatch(void){
    tick();
    if(!s.pending)return;
    uint32_t e=s.edits[0];
    unsigned y=(e>>22)&31;
    assert(y>0&&y<24&&(e>>27)<16);
    column(e&2047,(e>>11)&2047)[y]=e>>27;
    s.pending--;
    memmove(s.edits,s.edits+1,s.pending*sizeof s.edits[0]);
    memmove(s.owner,s.owner+1,s.pending);
}
static void rng(void) {
    for(int run=0;run<4;run++){
        unsigned seed=next();
        setup(seed);enable(0,RNG);
        for(unsigned t=1;t<=720;t++){
            tick();
            const uint32_t *v=s.vm[0].state;
            assert(v[0]==next()&&v[1]==next()&&v[2]==seed&&v[3]==t/60);
        }
    }
    puts("PASS independent Python RNG and checksum oracle, second events, 2880 draws including seed replay");
}
static void reads(void){
    setup(55);
    s.wet=1;
    enable(3,READ);
    uint8_t *c=column(1000,1048);
    c[4]=STONE;c[5]=WATER;c[6]=LAMP;
    vmEventAt(&s,VM_PLACE,CLAY,key(1000,5,1048));
    vmEventAt(&s,VM_PLACE,STONE,key(1000,4,1048));
    tick();
    unsigned expected[]={1000,5,1048,CLAY,55,WATER,6,LAMP,0,1,1,BRICK,12345,1};
    uint32_t *v=s.vm[3].state;
    assert(!memcmp(expected,v,sizeof expected)&&calls==5);
    tick();
    assert(v[1]==4&&v[3]==STONE&&v[5]==STONE&&v[8]&&!v[9]&&v[13]==1&&calls==10);
    vmEventAt(&s,VM_PLACE,CLAY,key(999,4,1024));tick();
    assert(v[5]==UINT32_MAX&&v[6]==UINT32_MAX&&v[7]==UINT32_MAX&&!v[8]&&!v[9]&&calls==10);
    vmEventAt(&s,VM_PLACE,CLAY,key(1024,24,1024));tick();
    assert(v[5]==UINT32_MAX&&v[6]==0&&v[7]==0&&!v[8]&&!v[9]&&calls==12);
    assert(v[13]==3);
    puts("PASS event coordinates, conditions, five world queries, inclusive radius, invalid Y and player state");
}
static void writes(void){
    setup(1);enable(0,WRITE);
    unsigned bad[]={key(999,2,1024),key(1049,2,1024),key(1024,0,1024),key(1024,24,1024)};
    for(unsigned i=0;i<4;i++){vmEventAt(&s,VM_REMOVE,STONE,bad[i]);tick();}
    vmEventAt(&s,VM_REMOVE,16,key(1024,7,1024));tick();
    assert(s.refused==5&&!s.pending);
    enable(5,WRITE);
    for(unsigned i=0;i<3;i++){
        vmEventAt(&s,VM_REMOVE,COBBLE,key(1024,6+i,1025));tick();
    }
    assert(s.pending==4&&s.refused==7);
    vmSet(&s,0,NULL);
    assert(s.pending==2&&s.owner[0]==5&&s.owner[1]==5);
    for(unsigned i=0;i<2;i++)assert(s.edits[i]==(key(1024,6+i,1025)|(COBBLE<<27)));
    vmSet(&s,5,NULL);
    assert(!s.pending&&!s.active);
    enable(0,FAULT);enable(1,RNG);
    in.day=0;tick();
    assert(s.vm[0].fault==1&&s.active==2&&!s.pending&&s.vm[1].state[2]==1);
    puts("PASS Y, radius, material and per-owner limits, FIFO compaction, fault cancellation and peer isolation");
}
static void stress(void){
    setup(22);
    for(unsigned i=0;i<8;i++)enable(i,BUSY+i);
    for(unsigned t=0;t<640;t++){
        tick();
        assert(s.weight>128);
        unsigned sum=0;
        for(unsigned i=0;i<8;i++)sum+=s.vm[i].state[0];
        assert(sum==t+1);
    }
    assert(s.pending==16&&s.refused==2*640-16);
    for(unsigned i=0;i<8;i++){
        assert(s.vm[i].state[0]==80&&!s.vm[i].fault);
        vmSet(&s,i,NULL);
        assert(s.pending==2*(7-i));
    }
    setup(55);enable(0,EVENTS);enable(1,RNG);
    for(unsigned event=0;event<10;event++)vmEvent(&s,VM_REMOVE,event+1);
    assert(s.vm[0].pending==8&&s.vm[0].dropped==2);
    for(int i=0;i<8;i++)tick();
    assert(s.vm[0].state[0]==12345678);
    for(unsigned e=VM_DAY;e<=VM_EMERGE;e++)vmEvent(&s,e,0);
    for(int i=0;i<5;i++)tick();
    assert(s.vm[0].state[0]==12347178);
    for(unsigned i=0;i<518;i++)vmEvent(&s,VM_REMOVE,7);
    assert(s.vm[0].dropped==512);
    tick();
    assert(s.active==2&&s.vm[0].fault==2&&!s.vm[0].pending&&s.vm[1].ticks==14);
    puts("PASS 640 weighted ticks, 80 grants each for 8 scripts, saturated queues, FIFO events and overload isolation");
}
static void demos(void){
    setup(1234);
    enable(0,ARCH);enable(1,FORM);enable(2,TIDE);enable(3,LIGHT);
    dispatch();
    vmEventAt(&s,VM_PLACE,PLANK,key(1026,5,1022));
    uint8_t *pier=column(1026,1022);
    pier[5]=PLANK;
    column(1030,1022)[6]=STONE;
    for(int i=0;i<235;i++) {
        if(i==120)vmEventAt(&s,VM_PLACE,PLANK,key(1022,6,1022));
        dispatch();
    }
    for(int i=1;i<4;i++)assert(pier[5+i]==WOOD);
    for(int i=0;i<4;i++)assert(column(1030,1022)[5+i]==(i==1?STONE:WOOD));
    for(int i=0;i<5;i++)assert(column(1026+i,1022)[9]==PLANK);
    assert(column(1028,1022)[8]==LAMP);

    uint8_t *soil=column(1013,1019);
    soil[3]=STONE;soil[4]=DIRT;
    unsigned actions[]={CLAY,GRASS,BRICK};
    for(int i=0;i<3;i++){
        vmEventAt(&s,VM_PLACE,actions[i],key(1012,5,1019));
        for(int t=0;t<8;t++)dispatch();
        assert(soil[4]==(i==0?AIR:i==1?GRASS:BRICK));
    }
    vmEventAt(&s,VM_PLACE,BRICK,key(1012,6,1019));
    for(int t=0;t<8;t++)dispatch();
    assert(soil[5]==BRICK);
    uint8_t *tide=column(1010,1009);
    tide[2]=WATER;
    vmEventAt(&s,VM_PLACE,SAND,key(1009,3,1009));
    for(int i=0;i<4;i++){
        for(int j=0;j<120;j++)dispatch();
        if(!i)dispatch(); /* first period begins at marker callback */
        assert(tide[3]==(i%2?AIR:WATER)&&tide[2]==WATER);
    }
    s.wet=1;vmEvent(&s,VM_DIVE,0);
    for(int i=0;i<4;i++)dispatch();
    assert(s.vm[3].effects==1);
    vmEventAt(&s,VM_PLACE,LAMP,key(1015,7,1015));
    for(int i=0;i<4;i++)dispatch();
    assert(s.vm[3].effects==2);
    for(int i=0;i<64;i++)dispatch();
    assert(s.vm[3].effects==1);
    assert(s.active==15&&!s.refused);
    puts("PASS four simultaneous Lua examples, timed arch, preserved obstruction, cut, lift, paving, two tide cycles and lamp effects");
}
int main(void){
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    src=fopen("cases","rb");
    assert(src);
    registry();rng();
    assert(fgetc(src)==EOF);fclose(src);
    reads();writes();stress();demos();
    return 0;
}
