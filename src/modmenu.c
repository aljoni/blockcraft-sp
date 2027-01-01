// Session-only palette rack. The linker supplies the start of a fixed ROM window.
#include "game.h"
#include "mods.h"
#include "modmenu.h"

extern const uint8_t __mod_bank[];
static ModRegistry mods;

void discoverMods(void) {
    u32 t=cycles();
    modsScan(&mods,__mod_bank,MOD_SLOTS*MOD_SLOT_BYTES);
    meter[39]=cycles()-t;
    meter[40]=mods.count;
    meter[41]=mods.rejected;
    meter[42]=mods.active;
}

void worldFlip(int step,int phase) {
    flipPalette(step,phase,modColors(&mods,phase));
}

const char *modsStatus(void) {
    if (mods.active) return "CUSTOM";
    return mods.count ? "ORIGINAL" : mods.rejected ? "CHECK PACKS" : "NO PACKS";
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
    const u8 *p=index ? mods.packs[index-1] : NULL;
    rect(0,0,240,18,1);
    text(8,5,12,"MODS /"); text(51,5,11,times[light]);
    if (mods.rejected) {
        number(109,5,14,mods.rejected,0," SKIPPED");
    }
    text(184,5,7,"<   /  >");
    number(196,5,11,index+1,0,"");
    number(214,5,11,mods.count+1,0,"");
    span(0,17,240,13);
    rect(0,105,240,55,1);
    // A strip of real palette indices from this scene's colour table.
    const u8 samples[]={229,225,221,217,213,208,255,154,83,86,105,34,90,54,198,196};
    for (int i=0; i<16; ++i) rect(i*15,105,15,4,samples[i]);
    if (p) {
        caption(8,112,11,p+MOD_NAME);
        text(8,122,7,"BY"); caption(26,122,10,p+MOD_AUTHOR);
        version(p+MOD_VERSION);
    } else {
        text(8,112,11,"ORIGINAL COLOURS");
        text(8,122,7,mods.count?"OPENSP / ESTUARY":"NO COMPATIBLE PACKS");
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
        panel(preview.active,light);
        flipPalette(1,cam.phase,modColors(&preview,cam.phase));
        if (redraw) {
            const volatile u16 *front=(volatile u16 *)((uintptr_t)page ^ 0xa000);
            for (int i=18*120; i<105*120; ++i) page[i]=front[i];
            redraw=0;
        }
        meter[4]=10; meter[43]=preview.active; meter[44]=cam.phase;
        unsigned k;
        do { waitBlank(); k=keys()>>16; } while (!k);
        if (k&(B|START)) return;
        if (k&A) {
            modSelect(&mods,preview.active);
            meter[42]=mods.active;
            return;
        }
        if (k&(L|R)) {
            light=(light+(k&R?1:4))%5;
            redraw=1;
            fx(SWAP,0);
        } else if (k&(LEFT|UP|RIGHT|DOWN)) {
            unsigned direction=(k&(LEFT|UP)) ? mods.count : 1;
            modSelect(&preview,(preview.active+direction)%(mods.count+1));
            fx(SWAP,0);
        }
    }
}
