#include "hw.h"
const char tag[] __attribute__((section(".marker"),used,aligned(4)))="SRAM_V113";
volatile u32 meter[88] __attribute__((section(".bss.meter")));
extern const u8 raw[],packed[],delta[],runs[];

static inline unsigned nibble(unsigned k) {
    return (delta[k>>1]>>((k&1)*4))&15;
}

static unsigned __attribute__((noinline)) rawRead(void) {
    unsigned h=0;
    for(unsigned i=0;i<65536;i++)h=h*33+raw[i];
    return h;
}
static unsigned __attribute__((noinline)) packedRead(void) {
    unsigned h=0;
    for(unsigned b=0;b<65536*5;b+=5) {
        const u8 *q=packed+(b>>3);
        unsigned w=q[0],shift=b&7;
        if(shift>3)w|=q[1]<<8;
        h=h*33+((w>>shift)&31);
    }
    return h;
}
static unsigned __attribute__((noinline)) deltaRead(void) {
    unsigned h=0,k=0,s=0;
    for(unsigned i=0;i<65536;i++) {
        unsigned d=nibble(k++);
        if(d==15){s=nibble(k++);s+=nibble(k++)<<4;}
        else s+=d-7;
        h=h*33+s;
    }
    return h;
}
static unsigned __attribute__((noinline)) runRead(void) {
    unsigned h=0,k=0;
    for(unsigned i=0;i<65536;) {
        unsigned byte=runs[k++];
        unsigned count=(byte>>5)+1;
        i+=count;
        while(count--)h=h*33+(byte&31);
    }
    return h;
}
#define TIME(n,fn) do { \
    unsigned t=cycles(),h=fn(); \
    meter[n]=cycles()-t; meter[n+1]=h; \
} while(0)
void openSP(void) {
    IO32(0x104)=0x840000; IO32(0x100)=0x800000;
    TIME(1,rawRead);
    TIME(3,packedRead);
    TIME(5,deltaRead);
    TIME(7,runRead);
    meter[0]=0xFEED3456;
    for (;;) {}
}
