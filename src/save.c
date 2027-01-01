/* OpenSP v1. Standard 8-bit save bus only. No flash commands or SD access. */
#include "save.h"
#include <stddef.h>
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "The v1 wire representation needs a little-endian target"
#endif

enum { SLOT = 16384, HEAD = 20, FIXED = 44, MARK = 19,
       RESERVED = 0x39, PENDING = 0x18, COMMITTED = 0xa6, GENERATOR = 1 };
static const uint8_t magic[8] = {'O','P','S','P','M','A','P',1};
_Static_assert(offsetof(GameSave, edits) == FIXED && sizeof(GameSave) == SLOT-HEAD,
               "Save layout changed, add a migration before changing the writer");
GameSave game;
uint8_t landKey[36];

#ifndef OPENSP_SAVE_TEST
#define SRAM ((volatile uint8_t *)0x0e000000u)
static void store(unsigned a, uint8_t b) { SRAM[a] = b; }
#endif
static uint32_t stamps[2], generation;
static int active, writable;

/* Byte loads even at aligned addresses. The cartridge bus is 8 bits wide. */
static uint32_t read32(const volatile uint8_t *p) {
    uint32_t a=p[0], b=p[1], c=p[2], d=p[3];
    return a | b<<8 | c<<16 | d<<24;
}
static void put32(uint8_t *p, uint32_t v) {
    for (int i=0; i<4; ++i) p[i]=(uint8_t)(v>>(i*8));
}
static uint32_t crc(uint32_t c,const volatile uint8_t *p,unsigned n) {
    /* Reflected CRC-32/ISO-HDLC, four bits per step. */
    static const uint32_t table[16]={
        0,0x1db71064,0x3b6e20c8,0x26d930ac,0x76dc4190,0x6b6b51f4,0x4db26158,0x5005713c,
        0xedb88320,0xf00f9344,0xd6d6a3e8,0xcb61b38c,0x9b64c2b0,0x86d3d2d4,0xa00ae278,0xbdbdf21c
    };
    for (unsigned i=0; i<n; ++i) {
        c^=p[i];
        c=(c>>4)^table[c&15];
        c=(c>>4)^table[c&15];
    }
    return c;
}
static uint32_t checksum(const volatile uint8_t *hdr,const volatile uint8_t *payload,unsigned size) {
    return ~crc(crc(crc(~0u,hdr,12),hdr+16,3),payload,size);
}
static int semantic(const volatile uint8_t *p,unsigned n) {
    if (n<FIXED || n>SLOT-HEAD || (n&3) || read32(p+40)!=(n-FIXED)/4) return 0;
    int32_t pitch=(int32_t)read32(p+20);
    if (read32(p+4)>=2048u*256 || read32(p+12)>=2048u*256 ||
        read32(p+8)>28u*256 || read32(p+16)>1023 || pitch < -128 || pitch > 128 ||
        read32(p+24)>65535 || read32(p+28)-1>=15 ||
        read32(p+32)>1 || read32(p+36)>1) return 0;
    uint32_t prev=0;
    for (unsigned i=FIXED; i<n; i+=4) {
        uint32_t word=read32(p+i), key=word&0x7ffffff, y=key>>22;
        if ((word>>31) || y==0 || y>23 || key<=prev) return 0;
        prev=key;
    }
    return 1;
}
static int equal(const volatile uint8_t *p,const uint8_t *q,unsigned n) {
    while (n--) if (*p++!=*q++) return 0;
    return 1;
}
/* These two sequential scans dominate boot-time reads on empty media. */
#if defined(__arm__) && !defined(OPENSP_SAVE_TEST) && !defined(SAVE_ROM_SCANS)
#define SAVE_SCAN __attribute__((section(".iwram.save"),noinline))
#else
#define SAVE_SCAN
#endif
static SAVE_SCAN int fill(const volatile uint8_t *p,unsigned n) {
    int b=*p;
    if (b!=0 && b!=255) return -1;
    while (n--) if (*p++!=b) return -1;
    return b;
}
/* Includes inactive bytes. A second scan guards against unstable reads
   and a preflight before each transaction guards against changed media. */
static SAVE_SCAN uint32_t stamp(int slot) {
    volatile uint8_t *p=SRAM+slot*SLOT;
    uint32_t h=2166136261u;
    for (unsigned i=0; i<SLOT; ++i) h=(h^p[i])*16777619u;
#ifdef OPENSP_SAVE_TEST
    afterScan(slot);
#endif
    return h;
}
static int unchanged(void) {
    return stamp(0)==stamps[0] && stamp(1)==stamps[1];
}
enum SlotKind { FOREIGN, SPARE, DAMAGED, VALID };
static enum SlotKind identify(int i) {
    volatile uint8_t *p=SRAM+i*SLOT;
    if (!equal(p,magic,8) || (p[18]!=GENERATOR && p[18]!=2)) return FOREIGN;
    if (p[MARK]==RESERVED && i==1 && read32(p+8)==0 && read32(p+12)==0 &&
        !p[16] && !p[17] && fill(p+HEAD,SLOT-HEAD)>=0) return SPARE;
    if (p[MARK]!=COMMITTED) return DAMAGED;
    unsigned n=p[16]+256u*p[17];
    unsigned footer=p[18]==2?36:0;
    if (n<FIXED+footer || n>SLOT-HEAD ||
        (footer && (!p[HEAD+n-footer] || p[HEAD+n-5])) ||
        ((read32(p+8)&1u)==(unsigned)i) || !semantic(p+HEAD,n-footer)) return DAMAGED;
    return checksum(p,p+HEAD,n)==read32(p+12) ? VALID : DAMAGED;
}
void saveLock(void) { writable=0; }

int saveMatches(const uint8_t *id,const uint8_t *crc32) {
    return id ? equal(landKey,id,32) && equal(landKey+32,crc32,4) : !landKey[0];
}
int saveBind(const uint8_t *id,const uint8_t *crc32) {
    if (active>=0 && !saveMatches(id,crc32)) saveLock();
    for (unsigned j=0;j<36;j++) landKey[j]=!id ? 0 : j<32 ? id[j] : crc32[j-32];
    return writable;
}
int saveLoad(void) {
    for (unsigned j=0;j<36;j++) landKey[j]=0;
    saveLock();
    stamps[0]=stamp(0);
    stamps[1]=stamp(1);
    active=-1;
    generation=0;
    int status=SAVE_EMPTY;
    if (fill(SRAM,2*SLOT)<0) {
        enum SlotKind a=identify(0), b=identify(1);
        if (SRAM[18]!=SRAM[SLOT+18] || a==FOREIGN || b==FOREIGN || (a!=VALID && b!=VALID)) return SAVE_LOCKED;
        uint32_t x=read32(SRAM+8), y=read32(SRAM+SLOT+8);
        status=SAVE_OK;
        if (a==VALID && b==VALID) {
            if (x-y==1) active=0;
            else if (y-x==1) active=1;
            else return SAVE_LOCKED;
        } else {
            active=(a==VALID)?0:1;
            if (b!=SPARE || x!=1) status=SAVE_RECOVERED;
        }
        generation=active?y:x;
        volatile uint8_t *p=SRAM+active*SLOT;
        unsigned n=p[16]+256u*p[17];
        if (n<FIXED || n>sizeof game) return SAVE_LOCKED;
        for (unsigned j=0; j<n; ++j) ((uint8_t *)&game)[j]=p[HEAD+j];
        unsigned footer=p[18]==2?36:0;
        if (n<FIXED+footer || !semantic((uint8_t *)&game,n-footer) || checksum(p,(uint8_t *)&game,n)!=read32(p+12))
            return SAVE_LOCKED;
        if (footer) {
            for (unsigned j=0;j<36;j++) landKey[j]=p[HEAD+n-footer+j];
            if (a==VALID && b==VALID) {
                const volatile uint8_t *q=SRAM+(1-active)*SLOT;
                unsigned size=q[16]+256u*q[17];
                if (size<FIXED+footer || size>SLOT-HEAD || !equal(q+HEAD+size-footer,landKey,36))
                    return SAVE_LOCKED;
            }
        }
    }
    if (!unchanged()) return SAVE_LOCKED;
    writable=1;
    return status;
}
static int writeByte(unsigned offset,uint8_t b) {
    store(offset,b);
    return SRAM[offset]==b;
}
static int writeBytes(unsigned offset,const uint8_t *src,unsigned n) {
    for (unsigned i=0; i<n; ++i) if (!writeByte(offset+i,src[i])) return 0;
    return 1;
}

int saveWrite(void) {
    if (!writable) return 0;
    saveLock();  /* Any failure leaves this session read-only. */
    if (game.count>SAVE_MAX_EDITS) return 0;
    unsigned n=FIXED+4*game.count;
    const uint8_t *bytes=(const uint8_t *)&game;
    if (!semantic(bytes,n) || !unchanged()) return 0;
    uint8_t hdr[HEAD]={0};
    for (unsigned j=0; j<8; ++j) hdr[j]=magic[j];
    hdr[18]=landKey[0]?2:GENERATOR;
    if (landKey[0]) {
        if (n>sizeof game-36) return 0;
        for(unsigned j=0;j<36;j++) ((uint8_t *)&game)[n++]=landKey[j];
    }
    int target=active==0?1:0;
    unsigned base=target*SLOT;
    volatile uint8_t *p=SRAM+base;
    if (active<0) {
        /* Preclaim both v1 headers on virgin media. A subsequent interrupted
           update never has to guess whether a partial signature belongs to us. */
        hdr[MARK]=RESERVED;
        if (!writeBytes(SLOT,hdr,HEAD) || identify(1)!=SPARE || stamp(0)!=stamps[0]) return 0;
        stamps[1]=stamp(1);
        if (!writeBytes(0,hdr,HEAD)) return 0;
    }
    put32(hdr+8,generation+1);
    hdr[16]=(uint8_t)n;
    hdr[17]=(uint8_t)(n>>8);
    hdr[MARK]=PENDING;
    put32(hdr+12,checksum(hdr,bytes,n));

    /* The old active record is never targeted. Invalidate the other one
       first. Read back the entire candidate before changing its commit byte. */
    if (!writeByte(base+MARK,PENDING) ||
        !writeBytes(base+8,hdr+8,10) || !writeBytes(base+HEAD,bytes,n) ||
        !equal(p,hdr,HEAD) || !equal(p+HEAD,bytes,n) ||
        stamp(1-target)!=stamps[1-target] || !writeByte(base+MARK,COMMITTED)) return 0;
    hdr[MARK]=COMMITTED;
    if (!equal(p,hdr,HEAD) || !equal(p+HEAD,bytes,n) || identify(target)!=VALID) return 0;

    stamps[target]=stamp(target);
    active=target;
    ++generation;
    writable=1;
    return 1;
}
