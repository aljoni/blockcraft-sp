// Host-only companion to script_banks.py. Parse the *fixture* envelopes,
// then hand raw, exact-sized ROM views to the production registry unchanged.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mods.h"

static unsigned check(const char *kinds, const unsigned *sizes, ModRegistry *r) {
    unsigned bytes=0, palettes=0, scripts=0, rejected=0;
    for(unsigned i=0;i<4;i++) {
        assert(sizes[i]<MOD_SLOT_BYTES);
        if(sizes[i]) bytes=i*MOD_SLOT_BYTES+sizes[i];
    }
    assert(bytes);
    uint8_t *bank=malloc(bytes), *copy=malloc(bytes);
    assert(bank && copy);
    memset(bank,0xff,bytes);
    for(unsigned i=0;i<4;i++) {
        if(sizes[i]) assert(fread(bank+i*MOD_SLOT_BYTES,1,sizes[i],stdin)==sizes[i]);
    }
    memcpy(copy,bank,bytes);
    modsScan(r,bank,bytes);
    unsigned valid=!r->active && !modColors(r,0);
    for(unsigned i=0;i<4;i++) {
        if(kinds[i]=='.') continue; // a gap or absent
        const uint8_t *slot=bank+i*MOD_SLOT_BYTES;
        switch(kinds[i]) {
            case 'p': valid &= r->packs[palettes++]==slot; break;
            case 's': valid &= r->scripts[scripts++]==slot; break;
            case 'x': rejected++; break;
            default: abort();
        }
    }
    valid &= palettes==r->count && scripts==r->scriptCount && rejected==r->rejected;
    if(valid && palettes) {
        valid &= modSelect(r,palettes);
        valid &= modColors(r,0)==(const uint16_t *)(r->packs[palettes-1]+MOD_HEADER);
    }
    valid &= memcmp(copy,bank,bytes)==0;
    free(copy);
    free(bank);
    return valid;
}

int main(void) {
    ModRegistry r={0};
    char label[80], kinds[5];
    unsigned sizes[4], batches=0;
    int fields;
    while((fields=scanf("%79s %4s %u %u %u %u",label,kinds,
                       &sizes[0],&sizes[1],&sizes[2],&sizes[3]))!=EOF) {
        assert(fields==6 && strlen(kinds)==4 && getchar()=='\n');
        if(!check(kinds,sizes,&r)) {
            fprintf(stderr,"%s expected %s, got palettes=%u scripts=%u rejected=%u active=%u\n",
                    label,kinds,r.count,r.scriptCount,r.rejected,r.active);
            return 1;
        }
        ++batches;
    }
    assert(batches && !ferror(stdin));
    printf("PASS %u native registry scans, exact allocations, valid neighbour retention and ROM immutability\n",batches);
}
