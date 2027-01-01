// Observe a stock mGBA core. Inputs are buttons, pristine ROMs or test banks,
// and synthetic SRAM. No hooks into instructions and no emulated RAM writes.
#define main originalSuite
#include "suite.c"
#undef main
#include "art.inc"

static void launch(const char *path,int count,int rejected) {
    rom=path;
    opening();
    printf("%s registered %u skipped %u selected %u discovery %u cycles\n",
           rom,probe(40),probe(41),probe(42),probe(39));
    assert(probe(40)==count && probe(41)==rejected && !probe(42));
    begin(A);
}

static void rack(void) {
    menu(0);tap(UP);run(0,4);
    int start=frame;
    tap(A);until(10,140);run(0,3);
    assert(probe(43)==probe(42));
    printf("Mods ready in %d scans including 3 settling scans\n",frame-start);
}

static void apply(int index) {
    assert(probe(43)==index);
    tap(A);until(2,30);run(0,4);
    assert(probe(42)==index);
    tap(B);until(5,40);run(0,82);
    assert(probe(21)==1);
}

// Read the entire hardware palette. Compare the BG directly to built-in
// colours or the source row on the Game Pak bus. Check OBJ independently.
static unsigned palette(int slot) {
    assert((g->busRead16(g,0x04000000)&7)==4);
    int row=-1;
    int preview=probe(4)==10;
    for (int f=preview?probe(44):0; f<(preview?(int)probe(44)+1:128); f++) {
        int match=1;
        for (int i=0; i<256; i++) {
            u16 expected=palettes[f][i];
            if (i>=16 && slot>=0) {
                unsigned p=0x08040000+slot*65536;
                int line=g->busRead16(g,p+16)==1?0:f;
                expected=g->busRead16(g,p+128+line*480+2*(i-16));
            }
            if (g->busRead16(g,0x05000000+i*2)!=expected) { match=0; break; }
        }
        if (match) { row=f; break; }
    }
    assert(row>=0);
    for (int i=0; i<16; i++) assert(g->busRead16(g,0x05000200+i*2)==palettes[0][i]);
    return row;
}

static void trials(void) {
    launch("build/empty.gba",0,0);rack();tap(RIGHT);apply(0);palette(-1);closeCore();
    launch("build/damaged.gba",0,4);rack();snap("mods-rejected");apply(0);palette(-1);closeCore();
    launch("build/mixed.gba",2,2);rack();tap(RIGHT);palette(0);tap(RIGHT);palette(3);
    snap("mods-mixed");apply(2);palette(3);closeCore();
    launch("build/two.gba",2,0);rack();tap(RIGHT);apply(1);palette(0);
    tap(SELECT);until(3,40);run(0,10);palette(0);snap("mods-ink");tap(B);run(0,85);
    rack();tap(RIGHT);apply(2);palette(1);closeCore();
    launch("build/full.gba",4,0);rack();
    for (int i=0; i<4; ++i) { tap(RIGHT);assert(probe(43)==i+1);palette(i); }
    tap(RIGHT);assert(!probe(43));palette(-1);tap(LEFT);apply(4);palette(3);stack();closeCore();
    puts("PASS empty, four malformed, duplicate and future with valid neighbours, static black, two and four packs");
}

static void browse(void) {
    launch("build/palette.gba",1,0);
    palette(-1);
    menu(0);tap(UP);run(0,8);snap("mods-camp");tap(A);until(10,130);run(0,4);
    unsigned frozen=probe(20);
    snap("mods-original");palette(-1);tap(RIGHT);snap("mods-preview");
    assert(palette(0)==probe(44) && probe(42)==0);
    int start=frame;
    run(R,1);int limit=100;
    while (probe(44)!=64 && limit-->0) run(0,1);
    printf("Live to sunset preview %d scans\n",frame-start);
    run(0,3);assert(palette(0)==64);snap("mods-sky");
    tap(LEFT);assert(palette(-1)==64);snap("mods-sky-stock");
    tap(RIGHT);assert(palette(0)==64);
    for (int i=0; i<3; ++i) { tap(R);run(0,62);assert(probe(44)==((96+i*32)&127));palette(0); }
    tap(B);until(2,30);assert(!probe(42) && frozen==probe(20));
    tap(B);until(5,40);run(0,85);palette(-1);
    for (int i=0; i<12; ++i) {
        rack();tap(RIGHT);apply(!(i&1));palette((i&1)?-1:0);
    }
    assert(!probe(42));stack();closeCore();
    puts("PASS 6 complete enable/restore cycles, preview-only light, B discards");
}

// Paired trials receive identical button schedules except for the highlighted
// choice. Compare all 38,400 visible indices and the exported simulation state.
static unsigned char bg[6][38400];
static u32 state[6][9];
static color_t shot[38400];
static void compareView(int custom,int n,const char *label) {
    for (int i=0; probe(21)!=1 && i<120; ++i) run(0,1);
    run(0,2);
    const int ids[]={10,11,12,16,17,18,19,20,21};
    unsigned front=0x06000000+(g->busRead16(g,0x04000000)&16?0xa000:0);
    for (int i=0; i<9; i++) {
        if (custom) assert(state[n][i]==probe(ids[i]));
        else state[n][i]=probe(ids[i]);
    }
    assert(probe(21)==1);
    for (int i=0; i<38400; i++) {
        unsigned char b=g->busRead8(g,front+i);
        if (custom) assert(bg[n][i]==b);
        else bg[n][i]=b;
    }
    char file[60];
    snprintf(file,sizeof file,"%s-%s",custom?"miami":"original",label);
    printf("%s palette matches row %u, %u edits, 38400 indices\n",file,palette(custom?0:-1),probe(18));
    snap(file);
}
static void jumpTime(int steps) {
    menu(4);
    while (steps--) tap(RIGHT);
    tap(B);until(5,40);run(0,84);
}
static void paired(int custom) {
    launch("build/palette.gba",1,0);rack();tap(RIGHT);tap(LEFT);
    // Return to Original. Commit one final step
    // in the custom trial and wait the same number of scans on the stock run.
    tap(custom?RIGHT:0);apply(custom);
    compareView(custom,0,"day");
    jumpTime(5);compareView(custom,1,"dusk");
    jumpTime(1);compareView(custom,2,"neon");
    jumpTime(3);compareView(custom,3,"night");
    run(R|DOWN,45);run(0,100);tap(A);run(0,98);
    assert(probe(18)==1);compareView(custom,4,"build");
    tap(B);run(0,98);assert(!probe(18));
    run(R|UP,37);run(0,96);run(UP,125);run(0,100);compareView(custom,5,"river");
    camera();quality(0,0);
    tap(A);until(9,2000);run(0,5);assert((g->busRead16(g,0x04000000)&7)==3);
    if (custom) assert(!memcmp(shot,pixels,sizeof shot)); else memcpy(shot,pixels,sizeof shot);
    snap(custom?"miami-photo":"original-photo");
    printf("Complete preview exposure %u scans\n",probe(27));
    tap(B);until(6,60);run(0,80);tap(B);until(5,150);run(0,85);
    assert(probe(42)==custom);palette(custom?0:-1);closeCore();
}

static void savePair(const char *alpha) {
    memset(ram,255,sizeof ram);
    rom=alpha;opening();begin(A);run(R|DOWN,45);run(0,90);
    tap(A);run(0,90);assert(probe(18)==1);saveGame();closeCore();
    unsigned char snapshot[32768];memcpy(snapshot,ram,sizeof ram);
    launch("build/palette.gba",1,0);assert(probe(13)==1 && probe(18)==1);
    rack();tap(RIGHT);apply(1);closeCore();assert(!memcmp(snapshot,ram,sizeof ram));
    launch("build/palette.gba",1,0);assert(probe(13)==1 && probe(18)==1);palette(-1);
    rack();tap(RIGHT);apply(1);tap(B);run(0,90);assert(!probe(18));saveGame();closeCore();
    rom=alpha;opening();assert(probe(13)==1);begin(A);assert(!probe(18));closeCore();
    puts("PASS synthetic SRAM round trip, session selection reset and no writes during switching");
}

static void speed(int custom) {
    launch("build/palette.gba",1,0);rack();tap(custom?RIGHT:0);apply(custom);palette(custom?0:-1);
    record(RIGHT,256,"turn");run(0,90);
    record(R|UP,58,"tilt up");run(0,90);
    record(LEFT,256,"open sky");run(0,90);
    record(R|DOWN,94,"tilt down");run(0,90);
    record(RIGHT,256,"ground");run(0,85);
    run(R|UP,36);run(0,100);
    record(UP,200,"walk");run(0,130);
    record(UP|L,200,"swim");run(0,90);
    record(RIGHT,256,"riverbed");stack();closeCore();
}

int main(int argc,char **argv) {
    memset(ram,255,sizeof ram);setbuf(stdout,NULL);
    if (argc>1 && !strcmp(argv[1],"pair")) {
        paired(0);paired(1);
        puts("PASS 230400 matching scene indices and simulation probes, identical Mode 3 photos");
    } else if (argc>1 && !strcmp(argv[1],"speed")) speed(1);
    else if (argc>1 && !strcmp(argv[1],"control")) speed(0);
    else if (argc>1 && !strcmp(argv[1],"save")) {
        const char *base=argc>2?argv[2]:"build/empty.gba";
        printf("Peer ROM %s\n",base);
        savePair(base);
    } else { trials();browse(); }
    return 0;
}
