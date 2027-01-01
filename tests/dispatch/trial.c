#include "ops.h"
const char tag[] __attribute__((section(".marker"),used,aligned(4)))="SRAM_V113";
volatile u32 meter[64] __attribute__((section(".bss.meter")));
static State state;
#define S(op,a) ((op)|((a)<<8))
static const u16 stackFlip[]={S(GET,1),S(IMM,1),XOR,S(SET,1),RET};
static const Instruction registerFlip[]={
    {GET,0,1,0},{IMM,1,1,0},{XOR,0,0,1},{SET,1,0,0},{RET,0,0,0}
};
// s[0]+=3; if s[0]>=17 then s[0]=0; s[1]^=1 end; s[2]=s[2]*13+s[0]
static const u16 stackCycle[]={
    S(GET,0),S(IMM,3),ADD,S(SET,0),
    S(GET,0),S(IMM,17),GE,S(JFALSE,14),
    S(IMM,0),S(SET,0),S(GET,1),S(IMM,1),XOR,S(SET,1),
    S(GET,2),S(IMM,13),MUL,S(GET,0),ADD,S(SET,2),RET
};
static const Instruction registerCycle[]={
    {GET,0,0,0},{IMM,1,3,0},{ADD,0,0,1},{SET,0,0,0},
    {IMM,1,17,0},{GE,1,0,1},{JFALSE,1,13,0},
    {IMM,0,0,0},{SET,0,0,0},{GET,1,1,0},{IMM,2,1,0},{XOR,1,1,2},{SET,1,1,0},
    {GET,1,2,0},{IMM,2,13,0},{MUL,1,1,2},{ADD,1,1,0},{SET,2,1,0},{RET,0,0,0}
};
#define BATCH(n,run,program) do { \
    state[0]=state[1]=0; state[2]=7; \
    u32 t=cycles(); \
    for (int i=0;i<REPEATS;i++) run(program,state); \
    meter[n]=cycles()-t; meter[n+1]=sizeof(program); \
    for (int i=0;i<3;i++) meter[n+2+i]=state[i]; \
} while(0)
void openSP(void) {
    IO32(0x104)=0x840000; IO32(0x100)=0x800000;
    BATCH(1,stackRun,stackFlip);
    BATCH(6,registerRun,registerFlip);
    BATCH(11,stackRun,stackCycle);
    BATCH(16,registerRun,registerCycle);
    meter[0]=READY;
    for (;;) {}
}
