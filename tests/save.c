/* Synthetic 32 KiB cartridge. The host executable never opens a save file. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif

static uint8_t cart[32768], original[32768];
static unsigned addrs[17000], calls;
static uint8_t values[17000];
static int trace, unstable, discard;
static void afterScan(int slot) {
    if (!slot && unstable) { cart[4096]^=8; unstable=0; }
}
static void store(unsigned a,uint8_t b) {
    assert(a<sizeof cart);
    if (trace) {
        assert(calls<sizeof values);
        addrs[calls]=a;
        values[calls]=b;
    }
    ++calls;
    if ((int)calls!=discard) cart[a]=b;
}
#define SRAM ((volatile uint8_t *)cart)
#define OPENSP_SAVE_TEST
#include "../src/save.c"

static GameSave sample(unsigned id,unsigned count) {
    GameSave g={.seed=id,.x=2048*256-1,.y=28*256,.z=10,.yaw=1023,.pitch=-128,
                .day=65535,.selected=15,.music=1,.sfx=1,.count=count};
    for (unsigned i=0; i<count; ++i) g.edits[i]=((1+i/200)<<22)|i|((i%16)<<27);
    return g;
}
static void check(unsigned id,unsigned count) {
    GameSave g=sample(id,count);
    assert(memcmp(&game,&g,FIXED+4*count)==0);
}
static void locked(void) {
    calls=0;
    assert(saveLoad()==SAVE_LOCKED);
    game=sample(1,2);
    assert(!saveWrite() && !calls);
}
static void empty(int fillByte) {
    memset(cart,fillByte,sizeof cart);
    calls=0;
    assert(saveLoad()==SAVE_EMPTY && !calls);
}
static void commit(unsigned id,unsigned count) {
    game=sample(id,count);
    assert(saveWrite());
    memset(&game,0,sizeof game);
    assert(saveLoad()==SAVE_OK);
    check(id,count);
}
static void updateCRC(unsigned slot) {
    uint8_t *h=cart+slot*SLOT;
    put32(h+12,checksum(h,h+HEAD,h[16]+256u*h[17]));
}
static void protection(void) {
    assert(~crc(~0u,(const uint8_t *)"123456789",9)==0xcbf43926u);
    memset(cart,0x41,sizeof cart);
    locked();
    memset(cart,0,SLOT); memset(cart+SLOT,255,SLOT);
    locked();
    memset(cart,255,sizeof cart);
    cart[17453]=0xfe;
    locked();
    for (unsigned i=0; i<sizeof cart; ++i) cart[i]=(uint8_t)(i*27u);
    locked();
    memset(cart,0,sizeof cart);
    unstable=1;
    locked();
    empty(255);
    saveLock();
    game=sample(1,3);
    assert(!saveWrite() && !calls);
    empty(0);
    commit(1,0);
    commit(2,5);
    unstable=1;   /* both records decode but a spare byte changed mid-scan */
    locked();
    assert(saveLoad()==SAVE_OK);
    saveLock();
    calls=0;
    assert(!saveWrite() && !calls);
    assert(saveLoad()==SAVE_OK);
    calls=0;
    cart[SLOT-1]^=1; /* even stale bytes are checked before a write */
    assert(!saveWrite() && !calls);
    cart[SLOT-1]^=1;
    assert(!saveWrite() && !calls);
    assert(saveLoad()==SAVE_OK);
    cart[SLOT+7]=2;
    updateCRC(1);
    locked();
    cart[SLOT+7]=1;
    cart[SLOT+18]=2;
    updateCRC(1);
    locked();
    cart[SLOT+18]=1;
    put32(cart+SLOT+8,6);
    updateCRC(1);
    locked();
    puts("PASS known CRC vector, locked demos, unsupported versions, changed and unstable SRAM");
}
static void prefixes(int first) {
    empty(first?255:0);
    if (!first) {
        commit(1,4); commit(2,8);
    }
    memcpy(original,cart,sizeof cart);
    calls=0;
    trace=1;
    unsigned n=first ? 1 : SAVE_MAX_EDITS;
    game=sample(3,n);
    assert(saveWrite());
    trace=0;
    unsigned all=calls;
    assert(addrs[all-1]==MARK && values[all-1]==COMMITTED);
    memcpy(cart,original,sizeof cart);
    for (unsigned i=0; i<=all; ++i) {
        /* Each prefix is the observable bus state at a possible power cut. */
        memset(&game,0,sizeof game);
        unsigned writes=calls;
        int state=saveLoad();
        assert(calls==writes);
        if (i==all) { assert(state==SAVE_OK); check(3,n); }
        else if (first) assert(state==(i ? SAVE_LOCKED : SAVE_EMPTY));
        else { assert(state==(i ? SAVE_RECOVERED : SAVE_OK)); check(2,8); }
        if (i<all) cart[addrs[i]]=values[i];
    }
    printf("PASS %s, %u byte prefixes including final commit\n",first?"virgin":"full 4080-edit transaction",all+1);
}
static void damage(void) {
    empty(255);
    commit(1,1); commit(2,2);
    unsigned flips=0;
    for (unsigned s=0;s<2;s++) {
        for (unsigned b=0;b<HEAD+FIXED+(s+1)*4;b++) for (int bit=0;bit<8;bit++) {
            unsigned a=s*SLOT+b;
            cart[a]^=1<<bit;
            if (b<8 || b==18) locked();
            else {
                assert(saveLoad()==SAVE_RECOVERED);
                check(2-s,2-s);
            }
            cart[a]^=1<<bit;
            ++flips;
        }
    }
    put32(cart+SLOT+HEAD+FIXED+4,read32(cart+SLOT+HEAD+FIXED)); /* duplicate */
    updateCRC(1);
    assert(saveLoad()==SAVE_RECOVERED);
    check(1,1);
    commit(3,3);
    for (unsigned i=0;i<4;i++) {
        uint8_t *p=cart+SLOT+HEAD;
        unsigned offsets[]={4,28,40,FIXED};
        uint32_t values2[]={1u<<20,0,~0u,23};
        put32(p+offsets[i],values2[i]);
        updateCRC(1);
        assert(saveLoad()==SAVE_RECOVERED);
        check(1,1);
        commit(3,3);
    }
    cart[12]^=1; cart[SLOT+12]^=2;
    locked();
    printf("PASS %u single-bit faults across both short records, semantic violations with valid CRC, both slots damaged\n",flips);
}
static void failures(void) {
    empty(0);
    commit(1,3);
    for (int i=0; i<2; ++i) {
        calls=0;
        discard=i ? 12+FIXED+3*4 : 1;
        game=sample(2,3);
        assert(!saveWrite());
        assert(calls==(unsigned)discard);
        assert(!saveWrite() && calls==(unsigned)discard);
        discard=0;
        assert(saveLoad()==(i?SAVE_RECOVERED:SAVE_OK));
        check(1,3);
    }
    calls=0;
    game.count=SAVE_MAX_EDITS+1;
    assert(!saveWrite() && !calls);
    assert(saveLoad()==SAVE_RECOVERED);
    commit(2,1);
    put32(cart+8,~0u); put32(cart+SLOT+8,0);
    updateCRC(0);updateCRC(1);
    assert(saveLoad()==SAVE_OK);
    check(2,1);
    for (unsigned i=0; i<256; ++i) commit(i+3,i);
    printf("PASS dropped first and last write, capacity, sequence wrap, 256 cold reloads, %zu-byte payload\n",sizeof game);
}
int main(void) {
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    protection(); damage(); failures(); prefixes(1); prefixes(0);
    return 0;
}
