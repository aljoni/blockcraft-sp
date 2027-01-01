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
_Static_assert(sizeof(Scripts)<=640,"script bank EWRAM budget");

static unsigned effectMask(void) {
    return scripts.vm[0].effects|(scripts.vm[1].effects<<4)|
          (scripts.vm[2].effects<<8)|(scripts.vm[3].effects<<12);
}
static void status(void) {
    liveScripts=scripts.active;
    meter[46]=liveScripts;
    currentEffects=effectMask();
    meter[47]=currentEffects;
    meter[48]=scripts.vm[0].ticks;
    meter[49]=scripts.vm[1].ticks;
    meter[53]=scripts.vm[0].state[0];
    meter[54]=scripts.vm[0].fault|(scripts.vm[1].fault<<1)|
              (scripts.vm[2].fault<<2)|(scripts.vm[3].fault<<3);
    meter[55]=scripts.vm[0].dropped+scripts.vm[1].dropped+
              scripts.vm[2].dropped+scripts.vm[3].dropped;
}
static void setEnabled(unsigned i,int enable) {
    vmSet(&scripts,i,enable?mods.scripts[i]+MOD_HEADER:NULL);
    status();
}
void scriptsReset(void) {
    scripts.cursor=0;
    for (unsigned i=0;i<mods.scriptCount;i++) setEnabled(i,liveScripts>>i&1);
    pendingPalette=0;
}
void scriptsEdit(int placed,int material) {
    vmEvent(&scripts,placed?VM_PLACE:VM_REMOVE,material);
}
void scriptsStep(void) {
    unsigned t=cycles();
    Inputs in={game.day,{game.x>>8,game.y>>8,game.z>>8,game.selected}};
    if ((game.day&~3u)==49152) vmEvent(&scripts,VM_DAY,0);
    unsigned cost=vmTick(&scripts,&in);
    if (cost) {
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

static void panel(unsigned index, int light) {
    static const char *const times[]={"LIVE","SUNSET","NIGHT","DAWN","NOON"};
    int script=index>mods.count;
    unsigned which=script?index-mods.count-1:0;
    const u8 *p=script?mods.scripts[which]:(index ? mods.packs[index-1] : NULL);
    rect(0,0,240,18,1);
    text(8,5,12,"MODS /"); text(51,5,11,times[light]);
    if (mods.rejected) {
        number(109,5,14,mods.rejected,0," SKIPPED");
    }
    text(184,5,7,"<   /  >");
    number(196,5,11,index+1,0,"");
    number(214,5,11,mods.count+mods.scriptCount+1,0,"");
    span(0,17,240,13);
    rect(0,105,240,55,1);
    // A strip of real palette indices from this scene's colour table.
    const u8 samples[]={229,225,221,217,213,208,255,154,83,86,105,34,90,54,198,196};
    for (int i=0; i<16; ++i) rect(i*15,105,15,4,samples[i]);
    if (script) {
        const VM *v=&scripts.vm[which];
        const u8 *code=p+MOD_HEADER;
        rect(0,89,240,16,1);
        text(8,94,12,"SCRIPT / API 1");
        number(110,94,7,code[8]*4,0," B");
        number(158,94,7,code[15],0," OPS MAX");
        caption(8,112,11,p+MOD_NAME);
        text(8,122,7,"BY"); caption(26,122,10,p+MOD_AUTHOR);
        version(p+MOD_VERSION);
        text(91,132,7,v->dropped?"QUEUE DROP":"COMPATIBLE");
        text(184,132,v->fault?14:v->header?12:9,v->fault?"FAULT":v->header?"ON":"OFF");
        rect(0,142,240,18,2);
        text(8,147,10,"< > PACK  L/R SKY  A TOGGLE  B BACK");
        return;
    }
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

void modMenu(void) {
    hudOff();
    ModRegistry preview=mods;
    unsigned index=mods.active, total=1+mods.count+mods.scriptCount;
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
        panel(index,light);
        flipPalette(1,cam.phase,modColors(&preview,cam.phase));
        if (redraw) {
            const volatile u16 *front=(volatile u16 *)((uintptr_t)page ^ 0xa000);
            for (int i=18*120; i<105*120; ++i) page[i]=front[i];
            redraw=0;
        }
        meter[4]=10; meter[43]=index; meter[44]=cam.phase;
        unsigned k;
        do { waitBlank(); k=keys()>>16; } while (!k);
        if (k&(B|START)) return;
        if (k&A) {
            if (index>mods.count) {
                unsigned i=index-mods.count-1;
                setEnabled(i,!(liveScripts>>i&1));
                fx(SWAP,0);
                continue;
            }
            modSelect(&mods,preview.active);
            meter[42]=mods.active;
            return;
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
