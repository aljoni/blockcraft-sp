#pragma once
#include <stdint.h>
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint8_t u8;
#define IO16(x) (*(volatile u16*)(0x4000000+(x)))
#define IO32(x) (*(volatile u32*)(0x4000000+(x)))
#ifdef __arm__
#define FAST __attribute__((section(".iwram.hot")))
#define HOTDATA __attribute__((section(".iwram.data")))
#else
#define FAST
#define HOTDATA
#endif
extern volatile u32 keyLatch,meter[80];
extern volatile u16 *page;
enum {A=1,B=2,SELECT=4,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128,R=256,L=512};
void audioFrame(void);
void enable_keys(void);
void videoInit(void);
void flip(int step,int phase);
void flipPalette(int step,int phase,const u16 *world);
unsigned keys(void);
void span(int x,int y,int n,int c);
void rect(int x,int y,int w,int h,int c);
void text(int x,int y,int c,const char *s);
void number(int x,int y,int c,int v,int places,const char *suffix);
void big(int x,int y,const char *s);
extern const u16 palettes[128][256];
static inline unsigned cycles(void){
    unsigned h,l;
    do{h=IO16(0x104);l=IO16(0x100);}while(h!=IO16(0x104));
    return (h<<16)+l;
}
extern volatile u16 heldHistory[256];
void hudBegin(void);
void hudText(int x,int y,int c,const char *s);
void hudNumber(int x,int y,int c,unsigned v);
void hudBox(int x,int y,int w,int h,int c);
void hudApply(int cross);
void hudOff(void);
void waitBlank(void);
void word(int x,int y,const char *s,int scale,int c);
void commitHud(void);
