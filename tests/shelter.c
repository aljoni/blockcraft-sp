// A construction fixture. Inject only a synthetic 32 KiB SRAM image at boot.
// No saved rendering, game-specific ROM changes, host geometry or direct RAM edits.
#define main suiteMain
#include "suite.c"
#undef main
#include "world.h"
static void store(unsigned i,uint8_t b){ram[i]=b;}
static void afterScan(int slot){(void)slot;}
#define SRAM ((volatile uint8_t*)ram)
#define OPENSP_SAVE_TEST
#include "../src/save.c"

static void fixture(void){
    memset(ram,255,sizeof ram);
    assert(saveLoad()==SAVE_EMPTY);
    game=(GameSave){.seed=4217,.x=1025*256+128,.y=16*256,.z=1019*256+128,
        .yaw=1016,.pitch=-26,.day=62*512,.selected=PLANK,.music=1,.sfx=1};
    for(int y=2;y<=17;y++)for(int z=1030;z<=1040;z++)for(int x=1014;x<=1027;x++){
        int u=x-1020,w=abs(u),v=z-1033;
        int m=-1;
        if(w<=5 && v<=6){
            if(y>=9)m=AIR;
            if(y==8)m=PLANK;
            if(y<8&&(w==4||w==2)&&(v==-2||v==5))m=WOOD;
        }
        if(w<=3&&v>=0&&v<=5){
            if(y>=9&&y<=12&&(v==0||v==5||w==3)){
                m=PLANK;
                if((v==0||v==5)&&w==3)m=WOOD;
                if((w==3&&(v==2||v==3)||v==0&&w==2)&&y==10)m=AIR;
                if(v==0&&w==0&&y<12)m=AIR;
            }
            if(y>=12 && y<15-w)m=WOOD;
        }
        if(w<5&&v>=-1&&v<=6&&y==15-w)m=BRICK;
        if(u==-2&&v==3&&y>=12&&y<=16)m=COBBLE;
        if(u==0&&v==2&&y==11)m=LAMP;
        if(w==4&&v==-2&&y==9)m=WOOD;
        if(w==4&&v==-2&&y==10)m=LAMP;
        if(w==5&&v>=1&&v<=5&&y==9)m=LEAVES;
        if(m>=0)game.edits[game.count++]=(u32)x|(z<<11)|(y<<22)|((u32)m<<27);
    }
    assert(saveWrite());printf("Synthetic construction fixture contains %u absolute overrides including air.\n",game.count);
}
#ifndef EMBED_SUITE
int main(void){
    fixture();opening();assert(probe(13)==1);
    begin(A);run(0,70);assert(probe(18)==game.count);mark("shelter");
    camera();tap(SELECT);until(7,110);run(0,5);tap(RIGHT);tap(A);until(6,60);run(0,95);mark("shelter-focus");
    tap(A);until(9,9600);run(0,5);mark("shelter-print");
    printf("Development %.2fs\n",probe(27)/hz);stack();closeCore();
    return 0;
}

#endif
