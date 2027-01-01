// Independent wire fixtures. Run on the host with ASan and UBSan.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mods.h"

enum { SLOT_BYTES = 65536, HEADER_BYTES = 128, ROW = 480,
       SINGLE = HEADER_BYTES + ROW, DAY = HEADER_BYTES + 128 * ROW };
_Alignas(4) static uint8_t bank[5 * SLOT_BYTES];
static ModRegistry reg;

static void le32(uint8_t *p, uint32_t x) {
    for (int i=0; i<4; i++) p[i]=(uint8_t)(x >> (8*i));
}
static void seal(uint8_t *p, size_t bytes) {
    uint32_t crc=UINT32_MAX;
    for (size_t i=0; i<bytes; i++) {
        if (i>=124 && i<128) continue;
        crc^=p[i];
        for (int b=0; b<8; b++) crc=(crc>>1)^((crc&1) ? 0xedb88320u : 0u);
    }
    le32(p+124,~crc);
}
static void fixture(uint8_t *p, const char *id, int frames) {
    memset(p,0,HEADER_BYTES);
    memcpy(p,"OSPK",4);
    p[4]=1; p[6]=HEADER_BYTES; p[8]=1; p[10]=1;
    le32(p+12,frames*ROW);
    p[16]=frames; p[18]=240;
    p[20]=255; p[21]=3; p[22]=19;
    strcpy((char *)p+24,id);
    strcpy((char *)p+56,"Copper #1");
    strcpy((char *)p+88,"A-B's Studio + Co./2!");
    for (int j=0; j<frames; j++) {
        uint8_t *q=p+HEADER_BYTES+ROW*j;
        memset(q,j,ROW);
        q[ROW-2]=255; q[ROW-1]=127;
    }
    seal(p,HEADER_BYTES+frames*ROW);
}
static void empty(void) {
    assert(!reg.count && !reg.active && !modColors(&reg,0));
    assert(!modSelect(&reg,1) && modSelect(&reg,0));
}
static void truncated(size_t n, unsigned expected) {
    // An exact allocation makes even a one-byte lookahead visible to ASan.
    uint8_t *p=malloc(n);
    assert(p);
    memcpy(p,bank,n);
    modsScan(&reg,p,n);
    assert(reg.count==expected && !reg.active);
    assert(!memcmp(p,bank,n));
    free(p);
}
static void reject(int reseal) {
    if (reseal) seal(bank,SINGLE);
    modsScan(&reg,bank,SINGLE);
    empty();
    assert(reg.rejected==1);
}
int main(void) {
    memset(bank,255,sizeof bank);
    modsScan(&reg,NULL,0); empty();
    modsScan(&reg,bank,4*SLOT_BYTES); empty(); assert(!reg.rejected);
    fixture(bank,"field.a",1);
    fixture(bank+SLOT_BYTES,"field.b",128);
    for (unsigned n=1; n<SINGLE; n++) truncated(n,0);
    truncated(SINGLE,1);
    for (int i=1; i<=4; i++) {
        truncated(SLOT_BYTES+i,1);
        truncated(SLOT_BYTES+HEADER_BYTES-i,1);
        truncated(SLOT_BYTES+DAY-i,1);
    }
    truncated(SLOT_BYTES+DAY,2);
    fixture(bank+2*SLOT_BYTES,"field.a",128);
    fixture(bank+3*SLOT_BYTES,"field.c",1);
    modsScan(&reg,bank,4*SLOT_BYTES);
    assert(reg.count==3 && reg.rejected==1 && reg.packs[0]==bank);
    assert(reg.packs[1]==bank+SLOT_BYTES && reg.packs[2]==bank+3*SLOT_BYTES);
    for (unsigned i=0; i<256; i++) {
        assert(modSelect(&reg,1) && modColors(&reg,i)[0]==0);
        assert(modSelect(&reg,2) && reg.active==2);
        assert(!modSelect(&reg,4) && !modSelect(&reg,~0u) && reg.active==2);
        const uint16_t *row=modColors(&reg,i);
        assert(row[0]==(i&127)*257 && row[239]==32767);
        assert(modSelect(&reg,0) && !modColors(&reg,i));
    }
    assert(modSelect(&reg,3));
    bank[0]^=1; // A rejected first record does not claim its identifier.
    modsScan(&reg,bank,4*SLOT_BYTES);
    assert(!reg.active && reg.count==3 && reg.packs[1]==bank+2*SLOT_BYTES);
    fixture(bank,"field.d",1);
    fixture(bank+4*SLOT_BYTES,"field.e",1);
    modsScan(&reg,bank,4*SLOT_BYTES);
    assert(reg.count==4 && !reg.rejected && modSelect(&reg,4));
    modsScan(&reg,bank,sizeof bank);
    assert(!reg.active && (reg.count==0 || (reg.count==5 && reg.packs[3]==bank+3*SLOT_BYTES)));

    // Corrupt one bit at each byte position without repairing the CRC.
    for (unsigned i=0; i<SINGLE; i++) {
        bank[i]^=1; reject(0); bank[i]^=1;
    }
    // Then deliberately repair CRCs. Structure and content still have to pass.
    const unsigned bad[]={0,4,5,6,7,8,9,10,11,12,14,16,17,18,19,23,120,123};
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        bank[bad[i]]^=3; reject(1); bank[bad[i]]^=3;
    }
    le32(bank+12,UINT32_MAX); reject(1);
    const char *ids[]={"","a","a.b.","a..b",".b","A.b","a.9","a.b-","a-.b","a.b/c"};
    for (size_t i=0; i<sizeof ids/sizeof *ids; i++) {
        fixture(bank,ids[i],1); reject(0);
    }
    for (int k=24; k<=88; k+=32) {
        fixture(bank,"field.d",1); bank[k+31]=1; reject(1);
        memset(bank+k,'x',32); reject(1);
        bank[k+31]=0; bank[k]=255; reject(1);
        bank[k]=' '; reject(1);
        bank[k]='x'; bank[k+30]=' '; reject(1);
    }
    fixture(bank,"field.d",1);
    bank[SINGLE-1]|=128; reject(1);
    puts("PASS exact truncated allocations, independent CRC, invalid fields and RGB555, duplicate isolation, capacity and 256 switch cycles");
    return 0;
}
