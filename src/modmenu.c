// Session-only palette and script rack. The linker supplies the start of a fixed ROM window.
#include "game.h"
#include "mods.h"
#include "modmenu.h"
#include "vm.h"

extern const uint8_t __mod_bank[];
static ModRegistry mods;

static Scripts scripts;
unsigned liveScripts,pendingPalette;
static unsigned shownPhase,currentEffects;
_Static_assert(sizeof(Scripts)<=1800,"script bank EWRAM budget");

static unsigned effectMask(void) {
    unsigned mask=0;
    for(unsigned i=0;i<mods.scriptCount;i++) mask|=(unsigned)scripts.vm[i].effects<<(4*i);
    return mask;
}
static void status(void) {
    liveScripts=scripts.active;
    meter[46]=liveScripts;
    currentEffects=effectMask();
    meter[47]=currentEffects;
    meter[48]=scripts.vm[0].ticks;
    meter[49]=scripts.vm[1].ticks;
    meter[53]=scripts.vm[0].state[0];
    unsigned faults=0,drops=0;
    for(unsigned i=0;i<mods.scriptCount;i++){
        faults|=!!scripts.vm[i].fault<<i;
        drops+=scripts.vm[i].dropped;
    }
    meter[54]=faults;meter[55]=drops;
}
static int query(unsigned op,int x,int y,int z){
    int h=top[((z&127)<<7)|(x&127)];
    if(op==Q_HEIGHT)return h;
    int m=worldGet(x,op==Q_SURFACE?h:y,z);
    return op==Q_SOLID?m!=AIR&&m!=WATER:op==Q_WATER?m==WATER:m;
}
static void setEnabled(unsigned i,int enable) {
    scripts.seed=game.seed;scripts.query=query;
    vmSet(&scripts,i,enable?mods.scripts[i]+MOD_HEADER:NULL);
    status();
}
void scriptsReset(void) {
    unsigned mask=liveScripts;
    scripts=(Scripts){0};
    for (unsigned i=0;i<mods.scriptCount;i++) setEnabled(i,mask>>i&1);
    pendingPalette=0;
}
void scriptsEdit(int placed,int material) {
    extern unsigned lastKey;
    vmEventAt(&scripts,placed?VM_PLACE:VM_REMOVE,material,lastKey);
    meter[66]=lastKey;
}
static int commit(void){
    // A restored cell may regenerate an entire tile and move 4079 deltas.
    // Space expensive commits even under a continuous stream of writes.
    if(scripts.cooldown){scripts.cooldown--;return 0;}
    if(!scripts.pending)return 0;
    scripts.cooldown=7;
    unsigned t=cycles(),e=scripts.edits[0];
    for(unsigned k=1;k<scripts.pending;k++){
        scripts.edits[k-1]=scripts.edits[k];
        scripts.owner[k-1]=scripts.owner[k];
    }
    scripts.pending--;
    int x=e&2047,y=(e>>22)&31,z=(e>>11)&2047,m=e>>27;
    int ok=(unsigned)(x+24-(game.x>>8))<=48 && (unsigned)(z+24-(game.z>>8))<=48 &&
           change(x,y,z,m);
    if(ok){meter[58]++;meter[67]=e;}
    else scripts.refused++;
    unsigned dt=cycles()-t;
    meter[59]+=dt;
    if(meter[65]<dt)meter[65]=dt;
    return ok;
}
int scriptsStep(void) {
    unsigned t=cycles();
    Inputs in={game.day,{game.x>>8,game.y>>8,game.z>>8,game.selected}};
    unsigned time=game.day&~3u;
    if(time==49152)vmEvent(&scripts,VM_DAY,0);
    if(time==0||time==32768)vmEvent(&scripts,time?VM_SET:VM_RISE,0);
    unsigned water=worldGet(in.player[0],(game.y+400)>>8,in.player[2])==WATER;
    if(water!=scripts.wet)vmEvent(&scripts,water?VM_DIVE:VM_EMERGE,0);
    scripts.wet=water;
    unsigned cost=vmTick(&scripts,&in);
    int changed=commit();
    meter[60]=scripts.refused;
    meter[64]+=scripts.weight;
    if (cost || scripts.active!=liveScripts) {
        unsigned old=currentEffects;
        status();
        if (old!=currentEffects) pendingPalette=1;
        meter[50]+=cost;
    } else {
        meter[48]=scripts.vm[0].ticks;
        meter[49]=scripts.vm[1].ticks;
    }
    unsigned elapsed=cycles()-t;
    meter[51]+=elapsed;
    if (meter[52]<elapsed) meter[52]=elapsed;
    return changed;
}

// Only on a world page. Never alter the HUD, menu ink, sky or Mode 3.
static void composite(void) {
    unsigned start=cycles();
    volatile u16 *bg=(volatile u16*)0x05000000;
    for (unsigned i=0;i<mods.scriptCount;i++) {
        const VM *v=&scripts.vm[i];
        if (!v->effects) continue;
        for (unsigned k=0;k<v->header[11];k++) if (v->effects>>k&1) {
            const u8 *f=v->fx+4*k;
            unsigned first=16+12*f[0];
            u16 rgb=f[2]+256*f[3];
            for (unsigned j=f[1];j<12;j++) bg[first+j]=rgb;
        }
    }
    meter[56]+=cycles()-start;
}
void refreshEffects(void) {
    waitBlank();
    unsigned t=cycles();
    const u16 *row=modColors(&mods,shownPhase);
    if (!row) row=palettes[shownPhase]+16;
    volatile u16 *bg=(volatile u16*)0x05000000;
    for (int i=0;i<240;i++) bg[16+i]=row[i];
    meter[56]+=cycles()-t;
    if (currentEffects) composite();
    pendingPalette=0;
}

void discoverMods(void) {
    u32 t=cycles();
    modsScan(&mods,__mod_bank,MOD_SLOTS*MOD_SLOT_BYTES);
    meter[39]=cycles()-t;
    meter[40]=mods.count;
    meter[45]=mods.scriptCount;
    meter[41]=mods.rejected;
    meter[42]=mods.active;
}

void worldFlip(int step,int phase) {
    flipPalette(step,phase,modColors(&mods,phase));
    shownPhase=phase&127;
    pendingPalette=0;
    if (currentEffects) composite();
}

const char *modsStatus(void) {
    if (meter[54]) return "SCRIPT FAULT";
    if (liveScripts) return mods.active?"MIXED":"SCRIPTS ON";
    if (mods.active) return "CUSTOM";
    return (mods.count || mods.scriptCount) ? "ORIGINAL" : mods.rejected ? "CHECK PACKS" : "NO PACKS";
}

// Validated printable ASCII, converted to the cartridge's uppercase typeface.
static void caption(int x,int y,int ink,const u8 *src) {
    char line[32];
    int i=0;
    for (; i<31 && src[i]; ++i) {
        int ch=src[i];
        line[i]=(ch>='a' && ch<='z') ? ch-'a'+'A' : ch;
    }
    line[i]=0;
    text(x,y,ink,line);
}

static void version(const u8 *v) {
    int x=8;
    text(x,132,7,"V"); x+=6;
    for (int i=0; i<3; ++i) {
        number(x,132,7,v[i],0,i==2?"":".");
        x+=12+6*(v[i]>=10)+6*(v[i]>=100);
    }
}

const u8 *lensDefaults(void){
    return mods.lens?mods.lenses[mods.lens-1]+MOD_HEADER+4:NULL;
}
static unsigned pages(void){
    return 1+mods.count+mods.scriptCount+mods.lensCount+(mods.landCount?mods.landCount+1:0);
}
static void selectLand(unsigned n){
    mods.land=meter[57]=n;
    terrainSet(n?mods.terrains[n-1]+MOD_HEADER:NULL);
}
int bindSavedLand(void){
    if(!landKey[0])return 1;
    for(unsigned i=0;i<mods.landCount;i++){
        const u8 *p=mods.terrains[i];
        if(saveMatches(p+MOD_ID,p+124)){selectLand(i+1);return 1;}
    }
    return 0;
}
static void panel(unsigned index, int light,int confirm) {
    static const char *const times[]={"LIVE","SUNSET","NIGHT","DAWN","NOON"};
    unsigned lastLand=pages()-1-mods.lensCount;
    int lens=index>lastLand;
    int land=!lens && index>mods.count+mods.scriptCount;
    unsigned map=land && index!=lastLand?index-mods.count-mods.scriptCount:0;
    int script=!land && !lens && index>mods.count;
    unsigned which=script?index-mods.count-1:0;
    const u8 *p=lens?mods.lenses[index-lastLand-1]:land?(map?mods.terrains[map-1]:NULL):script?mods.scripts[which]:(index ? mods.packs[index-1] : NULL);
    rect(0,0,240,18,1);
    text(8,5,12,"MODS /"); text(51,5,11,times[light]);
    if (mods.rejected) {
        number(109,5,14,mods.rejected,0," SKIPPED");
    }
    text(184,5,7,"<   /  >");
    number(191,5,11,index+1,0,"");
    number(214,5,11,pages(),0,"");
    span(0,17,240,13);
    rect(0,105,240,55,1);
    // A strip of real palette indices from this scene's colour table.
    const u8 samples[]={229,225,221,217,213,208,255,154,83,86,105,34,90,54,198,196};
    for (int i=0; i<16; ++i) rect(i*15,105,15,4,samples[i]);
    rect(0,76,240,29,1);
    if(lens){
        unsigned id=index-lastLand;
        const u8 *q=p+MOD_HEADER+4;
        text(8,82,12,"LENS PRESET / CAMERA ONLY");
        number(8,94,10,q[1],0," PX");number(67,94,10,q[2],0," FOCUS");
        number(137,94,10,q[3],0," IRIS");number(188,94,10,q[5],0," SKY");
        caption(8,112,11,p+MOD_NAME);
        text(8,122,7,"BY");caption(26,122,10,p+MOD_AUTHOR);version(p+MOD_VERSION);
        text(101,132,7,"COMPATIBLE");
        text(184,132,id==mods.lens?12:9,id==mods.lens?"ON":"OFF");
        rect(0,142,240,18,2);text(8,147,10,"< > PACK    A TOGGLE    B BACK");
        return;
    }
    if(land){
        text(8,82,12,"TERRAIN /");text(76,82,7,p?"OSHM 1":"ENGINE");
        if(p){
            caption(8,94,10,p+MOD_HEADER+24);
            caption(8,112,11,p+MOD_NAME);
            text(8,122,7,"BY");caption(26,122,10,p+MOD_AUTHOR);version(p+MOD_VERSION);
        }else{
            text(8,94,10,"RIVER VALLEY / GENERATED");
            text(8,112,11,"ORIGINAL TERRAIN");
            text(8,122,7,"BY OPENSP");
        }
        text(101,132,7,"COMPATIBLE");
        text(184,132,map==mods.land?12:9,map==mods.land?"IN USE":"READY");
        if(confirm){
            rect(0,76,240,29,2);
            text(8,82,14,"LOSE UNSAVED EDITS / NEW WORLD");
            text(8,94,10,"EXISTING SAVES STAY PROTECTED");
        }
        rect(0,142,240,18,2);
        text(8,147,10,confirm?"START  NEW WORLD      B  CANCEL":"< > PACK    A NEW WORLD    B BACK");
        return;
    }
    if (script) {
        const VM *v=&scripts.vm[which];
        const u8 *code=p+MOD_HEADER;
        rect(0,89,240,16,1);
        if(code[4]==2){
            caption(8,81,10,code+32);
            text(8,94,12,(code[26]==3)?"SCRIPT 2 R+W":(code[26]&2)?"SCRIPT 2 WRITE":(code[26]&1)?"SCRIPT 2 READ":"SCRIPT 2 FX");
        }else text(8,94,12,"SCRIPT / API 1");
        number(110,94,7,code[8]*4,0," B");
        if(code[4]==2)number(158,94,7,code[28],0," WEIGHT");
        else number(158,94,7,code[15],0," OPS MAX");
        caption(8,112,11,p+MOD_NAME);
        text(8,122,7,"BY"); caption(26,122,10,p+MOD_AUTHOR);
        version(p+MOD_VERSION);
        if(v->dropped)number(93,132,14,v->dropped>999?999:v->dropped,0," DROPS");
        else if(v->header&&(code[26]&2))number(93,132,7,scripts.refused>999?999:scripts.refused,0," DENIED");
        else text(91,132,7,"COMPATIBLE");
        text(184,132,v->fault?14:v->header?12:9,v->fault?"FAULT":v->header?"ON":"OFF");
        rect(0,142,240,18,2);
        text(8,147,confirm?14:10,confirm?"START ALLOW WORLD EDITS    B CANCEL":"< > PACK  L/R SKY  A TOGGLE  B BACK");
        return;
    }
    if(mods.landCount)text(8,81,10,"WORLD + OPTICS / SELECT A PACK");
    if (mods.scriptCount) {
        rect(0,89,240,16,1);
        text(8,94,12,p?"PALETTE / API 1":"PALETTE / ENGINE");
        text(158,94,7,p?"COMPATIBLE":"DEFAULT");
    }
    if (p) {
        caption(8,112,11,p+MOD_NAME);
        text(8,122,7,"BY"); caption(26,122,10,p+MOD_AUTHOR);
        version(p+MOD_VERSION);
    } else {
        text(8,112,11,"ORIGINAL COLOURS");
        text(8,122,7,(mods.count || mods.scriptCount)?"OPENSP / ESTUARY":"NO COMPATIBLE PACKS");
        text(8,132,7,"BUILT IN");
    }
    text(89,132,7,p && p[MOD_FRAMES]==1?"STATIC":"DAY/NIGHT");
    text(184,132,index==mods.active?12:9,index==mods.active?"IN USE":"PREVIEW");
    rect(0,142,240,18,2);
    text(8,147,10,"< > PACK   L/R SKY   A APPLY   B BACK");
}

int modMenu(void) {
    hudOff();
    ModRegistry preview=mods;
    unsigned index=mods.active, total=pages();
    int confirm=0;
    // Each light study has its own sun and shading. Browsing reuses both
    // VRAM pages, so changing a pack does not retrace a single column.
    Camera cam=view(1);
    if (cam.pitch>=-124) cam.pitch-=4;
    int redraw=1, light=0;
    for (;;) {
        if (redraw) {
            cam.phase=light ? ((light+1)*32)&127 : (int)(game.day>>9);
            setup(cam);
            render(0,240,0);
        }
        preview.active=index>mods.count?mods.active:index;
        panel(index,light,confirm);
        flipPalette(1,cam.phase,modColors(&preview,cam.phase));
        if (redraw) {
            const volatile u16 *front=(volatile u16 *)((uintptr_t)page ^ 0xa000);
            for (int i=18*120; i<76*120; ++i) page[i]=front[i];
            redraw=0;
        }
        meter[4]=confirm?11:10; meter[43]=index; meter[44]=cam.phase;
        unsigned k;
        do { waitBlank(); k=keys()>>16; } while (!k);
        if(confirm){
            if(k&B){confirm=0;continue;}
            if(!(k&START))continue;
            k=A;
        }else if (k&(B|START)) return 0;
        if (k&A) {
            if(index>=total-mods.lensCount){
                unsigned id=index+1+mods.lensCount-total;
                mods.lens=meter[68]=mods.lens==id?0:id;
                fx(SWAP,0);continue;
            }
            if(index>mods.count+mods.scriptCount){
                unsigned n=index+1+mods.lensCount==total?0:index-mods.count-mods.scriptCount;
                if(n==mods.land)continue;
                if(!confirm){confirm=1;continue;}
                const u8 *p=n?mods.terrains[n-1]:NULL;
                selectLand(n);
                return saveBind(p?p+MOD_ID:NULL,p?p+124:NULL)?1:2;
            }
            if (index>mods.count) {
                unsigned i=index-mods.count-1;
                if(!confirm && !(liveScripts>>i&1) && (mods.scripts[i][MOD_HEADER+26]&2)){
                    confirm=1;continue;
                }
                confirm=0;
                setEnabled(i,!(liveScripts>>i&1));
                fx(SWAP,0);
                continue;
            }
            modSelect(&mods,preview.active);
            meter[42]=mods.active;
            return 0;
        }
        if (k&(L|R)) {
            light=(light+(k&R?1:4))%5;
            redraw=1;
            fx(SWAP,0);
        } else if (k&(LEFT|UP|RIGHT|DOWN)) {
            index=(index+((k&(LEFT|UP))?total-1:1))%total;
            fx(SWAP,0);
        }
    }
}

// This temporary registry is discarded before returning to the title.
Scripts *stageScripts(void){return &scripts;}
int stageLoad(const u8 *bank){
    modsScan(&mods,bank,2*MOD_SLOT_BYTES);
    scripts=(Scripts){0};
    pendingPalette=liveScripts=currentEffects=0;
    return mods.scriptCount==2 && !mods.rejected;
}
void stageEnable(unsigned i){setEnabled(i,1);}
void stageStop(void){
    scripts=(Scripts){0};
    pendingPalette=liveScripts=currentEffects=0;
    status();discoverMods();
}
