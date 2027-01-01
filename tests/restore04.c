// Same assertions against the C fallback (native sanitizers) and the
// ARM burst implementation (standalone synthetic cartridge under mGBA).
#ifdef __arm__
#include "game.h"
GameSave game;
volatile u32 meter[88] __attribute__((section(".bss.meter")));
const char tag[] __attribute__((used,section(".marker"),aligned(4)))="SRAM_V113";
volatile u32 keyLatch;
void onRefresh(void){}
void worldProgress(int n){ (void)n; }
#else
#define main playfield_main
#include "playfield.c"
#undef main
#endif
uint8_t landKey[36];
static uint8_t natural[SAVE_MAX_EDITS];
static unsigned hash=2166136261u;

#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static int exercise(void){
    fresh(4217);
    game.y=26*256;
    worldStage(0);
    worldInit(game.seed,1024,1024);
    CHECK(worldBase(1030,8,1040)==PLANK);
    worldStage(1);
    worldInit(game.seed,1024,1024);
    CHECK(worldBase(1030,8,1040)==AIR);
    CHECK(change(1030,8,1040,PLANK) && game.count==1);
    CHECK(change(1030,8,1040,AIR) && !game.count);
    // Repeated changes to two cells with identical hash slot and different bases.
    // 17*(1-8) + (1021-1030) = -128.
    int b=worldGet(1021,1,1040);
    CHECK(b!=AIR);
    for(int n=0;n<5;n++){
        CHECK(change(1030,8,1040,LAMP));
        CHECK(change(1021,1,1040,b==LAMP?PLANK:LAMP));
        CHECK(change(1030,8,1040,STONE));
        CHECK(worldBase(1030,8,1040)==AIR);
        CHECK(worldBase(1021,1,1040)==b);
        CHECK(change(1030,8,1040,AIR));
        CHECK(change(1021,1,1040,b) && !game.count);
    }
    worldStage(0);
    worldInit(game.seed,1024,1024);
    CHECK(worldBase(1030,8,1040)==PLANK);
    // One x/z per key, permuted. Exercise all layer boundaries, odd tails,
    // overlapping copies, dense rows, memo collisions and the last slot.
    for(unsigned n=0;n<SAVE_MAX_EDITS;n++){
        int k=(n*2053)&4095, x=992+(k&63),z=992+(k>>6),y=1+k*7%23;
        natural[n]=worldGet(x,y,z);
        CHECK(change(x,y,z,natural[n]==LAMP?BRICK:LAMP));
        CHECK(game.count==n+1);
    }
    unsigned prev=0;
    for(unsigned n=0;n<SAVE_MAX_EDITS;n++){
        unsigned key=game.edits[n]&0x7ffffff;
        CHECK(key>prev);
        prev=key;
        hash=(hash^game.edits[n])*16777619u;
    }
    worldInit(game.seed,1024,1024);
    for(unsigned n=0;n<SAVE_MAX_EDITS;n++){
        int k=(n*2053)&4095, x=992+(k&63),z=992+(k>>6),y=1+k*7%23;
        CHECK(worldGet(x,y,z)==(natural[n]==LAMP?BRICK:LAMP));
        CHECK(change(x,y,z,natural[n]));
        CHECK(game.count==SAVE_MAX_EDITS-n-1);
    }
    for(int z=992;z<1056;z++)for(int x=992;x<1056;x++){
        int y=23;
        while(y && !worldGet(x,y,z))y--;
        CHECK(top[((z&127)<<7)|(x&127)]==y);
    }
    unsigned restored=2166136261u;
    for(unsigned n=0;n<sizeof vox;n++)restored=(restored^((unsigned char*)vox)[n])*16777619u;
    worldInit(game.seed,1024,1024);
    unsigned cold=2166136261u;
    for(unsigned n=0;n<sizeof vox;n++)cold=(cold^((unsigned char*)vox)[n])*16777619u;
    CHECK(cold==restored);
    hash=(hash^cold)*16777619u;
    return 0;
}
#ifdef __arm__
void openSP(void){
    meter[1]=exercise();
    meter[2]=hash;
    meter[0]=0x04ed;
    for(;;){}
}
#else
int main(void){
    int line=exercise();
    if(line){fprintf(stderr,"restore assertion line %d\n",line);return 1;}
    printf("PASS staged bridge, collisions, 4080 inserts, reloaded overlay and 4080 refunds %08x\n",hash);
}
#endif
