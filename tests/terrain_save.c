/* Reuse the synthetic 32 KiB save bus, instrumented byte writes and fixtures.
   The binding uses a padded 32-byte pack ID and four checksum bytes. */
#define main stockSaveSuite
#include "save.c"
#undef main

enum { LAND_EDITS=SAVE_MAX_EDITS-36/4 };
static const uint8_t alpine[32]="field.alpine";
static const uint8_t islands[32]="field.archipelago";
static const uint8_t revA[4]={0x28,0,0xf9,0x22};
static const uint8_t revB[4]={0x28,0,0xf9,0x23};

static void expectAlpine(void) {
    assert(saveMatches(alpine,revA));
    assert(!saveMatches(alpine,revB));
    assert(!saveMatches(islands,revA));
    assert(!saveMatches(NULL,NULL));
}
static void protectBinding(void) {
    empty(255);
    assert(saveMatches(NULL,NULL));
    assert(saveBind(alpine,revA));
    commit(4217,LAND_EDITS);
    expectAlpine();
    assert(cart[18]==2 && cart[SLOT+18]==2);
    assert(!memcmp(cart+SLOT-36,alpine,32));
    assert(!memcmp(cart+SLOT-4,revA,4));
    assert(saveBind(alpine,revA));
    commit(4321,3);
    expectAlpine();

    memcpy(original,cart,sizeof cart);
    for (int i=0;i<3;i++) {
        calls=0;
        assert(saveLoad()==SAVE_OK);
        expectAlpine();
        int ok=i==0?saveBind(NULL,NULL):i==1?saveBind(islands,revA):saveBind(alpine,revB);
        assert(!ok && !saveWrite() && !calls);
        /* Re-selecting the original during a locked session cannot unlock it. */
        assert(!saveBind(alpine,revA) && !saveWrite() && !calls);
        assert(!memcmp(cart,original,sizeof cart));
    }
    assert(saveLoad()==SAVE_OK && saveBind(alpine,revA));
    game=sample(42,LAND_EDITS+1);
    assert(!saveWrite() && !calls && !memcmp(cart,original,sizeof cart));
    assert(saveLoad()==SAVE_OK);
    check(4321,3);

    /* An old stock world keeps its complete 4080-entry capacity. */
    empty(0); commit(13,SAVE_MAX_EDITS);
    assert(saveMatches(NULL,NULL));
    calls=0;
    assert(!saveBind(alpine,revA) && !saveWrite() && !calls);
    assert(saveLoad()==SAVE_OK && saveMatches(NULL,NULL));
    check(13,SAVE_MAX_EDITS);
    puts("PASS terrain binding, removal, wrong ID, changed CRC, sticky lock, stock and terrain capacity");
}
static void damagedIdentity(void) {
    empty(0);
    assert(saveBind(alpine,revA));
    commit(5,1); commit(6,3);
    unsigned footer=SLOT+HEAD+FIXED+3*4;
    memcpy(original,cart,sizeof cart);
    /* If one footer is damaged its CRC protects every byte of the identity. */
    for(unsigned i=0;i<36;i++){
        cart[footer+i]^=4;
        assert(saveLoad()==SAVE_RECOVERED);
        check(5,1);expectAlpine();
        cart[footer+i]^=4;
    }
    /* Different but individually well-formed slots are never combined. */
    memcpy(cart+footer,islands,32);
    updateCRC(1);locked();
    memcpy(cart,original,sizeof cart);
    memcpy(cart+footer+32,revB,4);
    updateCRC(1);locked();
    memcpy(cart,original,sizeof cart);
    cart[SLOT+18]=1;
    updateCRC(1);locked();

    /* Even with corrected checksums, invalid lengths and absent or
       unterminated IDs must never become the selected slot. */
    for(unsigned i=0;i<4;i++){
        memcpy(cart,original,sizeof cart);
        if(i==0)cart[footer]=0;
        if(i==1)cart[footer+31]='x';
        if(i==2)cart[SLOT+16]=FIXED;
        if(i==3)cart[SLOT+16]--;
        updateCRC(1);
        assert(saveLoad()==SAVE_RECOVERED);
        check(5,1);expectAlpine();
    }
    puts("PASS binding faults, mismatched valid slots, mixed formats, checksummed bad footer and length");
}

static void interrupted(int virgin) {
    empty(virgin?255:0);
    assert(saveBind(alpine,revA));
    if(!virgin){ commit(70,2);commit(71,3); }
    unsigned count=virgin?1:LAND_EDITS;
    memcpy(original,cart,sizeof cart);
    calls=0;trace=1;
    game=sample(72,count);
    assert(saveWrite());
    trace=0;
    unsigned total=calls;
    assert(addrs[total-1]==MARK && values[total-1]==COMMITTED);
    assert(addrs[total-2]==HEAD+FIXED+4*count+35);
    memcpy(cart,original,sizeof cart);
    for(unsigned n=0;n<=total;n++){
        memset(landKey,0,sizeof landKey);
        unsigned before=calls;
        int result=saveLoad();
        assert(calls==before);
        if(n==total){
            assert(result==SAVE_OK);
            expectAlpine();check(72,count);
        } else if(virgin){
            assert(result==(n?SAVE_LOCKED:SAVE_EMPTY));
            if(n)assert(!saveBind(alpine,revA)&&!saveWrite()&&calls==before);
        } else {
            assert(result==(n?SAVE_RECOVERED:SAVE_OK));
            expectAlpine();check(71,3);
        }
        if(n<total)cart[addrs[n]]=values[n];
    }
    printf("PASS terrain %s, %u cut points through final commit\n",
           virgin?"first save":"4071-edit overwrite",total+1);
}
int main(void){
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    protectBinding();damagedIdentity();interrupted(1);interrupted(0);
    return 0;
}
