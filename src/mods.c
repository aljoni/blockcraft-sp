// Data only. The registry stores ROM references, never pointers supplied by packs.
#include "mods.h"
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "Memory-mapped RGB555 requires a little-endian target"
#endif

static unsigned get16(const uint8_t *p) { return p[0] | (unsigned)p[1]<<8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | (uint32_t)get16(p+2)<<16; }

// Reflected CRC-32/ISO-HDLC. Computed only during discovery.
// Build the 1 KiB byte table on the system stack. No persistent table or scratch.
#ifdef __arm__
__attribute__((section(".iwram.mods"),noinline,minsize))
#endif
static int intact(const uint8_t *p, unsigned length) {
    uint32_t table[256];
    for (unsigned i=0; i<256; ++i) {
        unsigned x=i;
        for (int j=0; j<8; ++j) x=(x>>1)^((x&1)?0xedb88320u:0);
        table[i]=x;
    }
    uint32_t c=~0u, top=0;
    for (unsigned part=0; part<2; ++part) {
        unsigned size=part ? length : 124;
        const uint8_t *q=p+(part?MOD_HEADER:0);
        for (unsigned i=0; i<size; i+=4) {
            uint32_t w;
            __builtin_memcpy(&w,__builtin_assume_aligned(q+i,4),4);
            top|=w;
            c^=w;
            // Four explicit steps keep the inner loop unrolled in the small build.
            c=(c>>8)^table[c&255];
            c=(c>>8)^table[c&255];
            c=(c>>8)^table[c&255];
            c=(c>>8)^table[c&255];
        }
        if (!part) top=0;
    }
    return !(top&0x80008000u) && ~c==get32(p+124);
}

static int field(const uint8_t *p, int id) {
    unsigned i=0, dots=0;
    for (; i<32 && p[i]; ++i) {
        unsigned c=p[i], prev=i?p[i-1]:0;
        int lower=c>='a' && c<='z', digit=c>='0' && c<='9';
        if (id) {
            if ((!i || prev=='.') && !lower) return 0;
            if (c=='.') {
                if (prev=='-') return 0;
                ++dots;
            } else if (!lower && !digit && c!='-') return 0;
        } else if (!lower && !digit && !(c>='A' && c<='Z') &&
                   c!=' ' && c!='+' && c!='-' && c!='.' && c!='/' &&
                   c!=39 && c!='!' && c!='#') return 0;
    }
    if (!i || i==32 || p[0]==' ' || p[i-1]==' ') return 0;
    if (id && (!dots || p[i-1]=='.' || p[i-1]=='-')) return 0;
    for (; i<32; ++i) if (p[i]) return 0;
    return 1;
}

static int valid(const uint8_t *p, size_t available) {
    if (available<MOD_HEADER || get32(p)!=0x4b50534fu || get16(p+4)!=1 ||
        get16(p+6)!=MOD_HEADER || get16(p+8)!=1 || get16(p+10)!=1 ||
        get16(p+18)!=MOD_COLORS || p[23] || get32(p+120)) return 0;
    unsigned frames=get16(p+MOD_FRAMES);
    uint32_t length=get32(p+12);
    if ((frames!=1 && frames!=128) || length!=frames*MOD_COLORS*2 ||
        length>available-MOD_HEADER) return 0;
    if (!field(p+MOD_ID,1) || !field(p+MOD_NAME,0) || !field(p+MOD_AUTHOR,0)) return 0;
    return intact(p,length);
}

static int duplicate(const ModRegistry *r, const uint8_t *p) {
    for (unsigned i=0; i<r->count; ++i) {
        unsigned j=0;
        while (j<32 && p[MOD_ID+j]==r->packs[i][MOD_ID+j]) ++j;
        if (j==32) return 1;
    }
    return 0;
}

void modsScan(ModRegistry *r, const uint8_t *bank, size_t bytes) {
    *r=(ModRegistry){0};
    if (!bank || ((uintptr_t)bank&3)) return;
    for (size_t at=0; at<MOD_SLOTS*MOD_SLOT_BYTES && at<bytes; at+=MOD_SLOT_BYTES) {
        const uint8_t *p=bank+at;
        size_t n=bytes-at;
        if (n>MOD_SLOT_BYTES) n=MOD_SLOT_BYTES;
        if (n>=4 && get32(p)==UINT32_MAX) continue;
        if (!valid(p,n) || duplicate(r,p)) ++r->rejected;
        else r->packs[r->count++]=p;
    }
}

unsigned modSelect(ModRegistry *r, unsigned index) {
    if (index>r->count) return 0;
    r->active=index;
    return 1;
}

const uint16_t *modColors(const ModRegistry *r, unsigned phase) {
    if (!r->active) return NULL;
    const uint8_t *p=r->packs[r->active-1];
    unsigned frame=p[MOD_FRAMES]==1 ? 0 : phase&127;
    return (const uint16_t *)(p+MOD_HEADER+frame*(MOD_COLORS*2));
}
