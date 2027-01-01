// GBA integration through the same mGBA and synthetic-save harness as the alpha.
#define main suiteMain
#include "suite.c"
#undef main
#include "art.inc"
static void bootBank(const char *file,int n,int bad) {
    rom=file; opening();
    printf("%s discovery=%u cycles palettes=%u scripts=%u rejected=%u\n",
        rom,probe(39),probe(40),probe(45),probe(41));
    assert(probe(45)==n && probe(41)==bad && !probe(46) && !probe(47));
    begin(A);
}
static void rack(void) {
    menu(0); tap(UP); tap(A); until(10,130); run(0,5);
    assert(probe(43)==probe(42));
}
static void resume(void) {
    tap(B); until(2,40); tap(B); until(5,60);
}
static void seek(unsigned mask) {
    for(int i=0;i<160 && probe(47)!=mask;i++) run(0,1);
    printf("effect mask=%u at tick=%u, state=%u\n",probe(47),probe(48),probe(53));
    assert(probe(47)==mask && probe(53)==(mask&1) && !probe(54));
    run(0,8);
}
static void lamps(int rgb) {
    for(int i=151;i<160;i++) {
        unsigned c=g->busRead16(g,0x05000000+2*i);
        if(rgb>=0) assert(c==(unsigned)rgb);
        else assert(c!=0x7c1f && c!=0x33ff);
    }
    for (int i=0;i<16;i++) assert(g->busRead16(g,0x05000200+2*i)==palettes[0][i]);
}
static void picture(const char *name) {
    char label[80];snprintf(label,sizeof label,"script/%s",name);mark(label);
}
static void demo(void) {
    bootBank("build/compat.gba",2,0);
    film=fopen("build/script.raw","wb"); pcm=fopen("build/script.pcm","wb");
    assert(film && pcm);
    run(0,55);
    rack();tap(RIGHT);run(0,45);tap(A);until(2,30);run(0,15);
    assert(probe(42)==1);
    tap(A);until(10,130);run(0,5);
    tap(RIGHT);run(0,48);picture("pulse-off");tap(A);run(0,64);
    assert(probe(46)==1 && !probe(48));picture("pulse-on");
    tap(RIGHT);run(0,30);tap(A);run(0,60);picture("signal");
    assert(probe(46)==3 && !probe(48));resume();
    run(0,90);picture("bridge");seek(1);lamps(0x7c1f);picture("pink");
    run(0,54);tap(SELECT);until(3,40);tap(RIGHT);tap(RIGHT);run(0,34);tap(A);until(5,30);
    run(R|DOWN,40);run(0,92);assert(probe(19)==11);
    tap(A);run(0,12);assert(probe(18)==1 && (probe(47)&16));lamps(0x33ff);picture("flare");
    run(0,65);assert(!(probe(47)&16));
    run(R|UP,19);run(0,85);
    seek(0);lamps(-1);run(0,36);picture("base");
    seek(1);lamps(0x7c1f);run(0,36);picture("lit");
    seek(0);lamps(-1);run(0,55);
    fclose(film);film=NULL;fclose(pcm);pcm=NULL;
    printf("demo ticks=%u peak=%u ops reserved=%u\n",probe(48),probe(52),probe(50));
    assert(probe(48)==probe(49));
    rack();tap(RIGHT);
    for(unsigned i=0;i<12;i++){
        tap(A);assert(probe(46)==(i%2?3:2));
        assert(!probe(48) && !probe(53) && !(probe(47)&1));
    }
    resume();run(0,150);assert(probe(47)==1);
    menu(9);tap(A);until(5,420);run(0,75);
    assert(probe(46)==3 && probe(48)<120 && probe(49)==probe(48) && !probe(47));
    saveGame();stack();closeCore();
    unsigned char copy[32768];memcpy(copy,ram,sizeof copy);
    bootBank("build/compat.gba",2,0);
    assert(probe(18)==1 && probe(13)==1 && !probe(42)); closeCore();
    assert(!memcmp(copy,ram,sizeof copy));
    puts("PASS presentation, placement, timer, 6 disable/enable cycles, lookout reset, SRAM reboot");
}

static u32 base[16][9];
static color_t photo[38400];
static void equalState(int active,int n) {
    const int ids[]={10,11,12,16,17,18,19,20,21};
    for(int i=0;i<9;i++) {
        u32 x=probe(ids[i]);
        if(!active)base[n][i]=x;
        else if(x!=base[n][i]) {
            if (i==7 && n>0 && n<10) {
                int lag=((int)x-(int)base[n][i])/4;
                printf("point %d transient clock delta %d scans at LCD boundary\n",n,lag);
                assert(abs(lag)<=6);
                continue;
            }
            fprintf(stderr,"probe mismatch scene %d meter %d %u vs %u\n",n,ids[i],x,base[n][i]);
            abort();
        }
    }
}
static void compare(int active) {
    memset(ram,255,sizeof ram); frame=0;
    bootBank("build/compat.gba",2,0);
    rack(); tap(RIGHT);tap(RIGHT);tap(active?A:0);
    tap(RIGHT);tap(active?A:0);resume();run(0,90);
    assert(probe(46)==(active?3:0));equalState(active,0);
    unsigned start=probe(1), initial=probe(51),patch=probe(56);
    const int moves[]={RIGHT,R|UP,LEFT,R|DOWN,RIGHT,R|UP,UP,UP|L,RIGHT};
    const int lengths[]={256,58,256,94,256,36,200,200,256};
    const char *const names[]={"turn","tilt up","open sky","tilt down","ground","return","walk","swim","riverbed"};
    for(int i=0;i<9;i++) {
        record(moves[i],lengths[i],names[i]);run(0,100);
        equalState(active,i+1);
    }
    unsigned scans=probe(1)-start, cost=probe(51)-initial, updates=probe(56)-patch;
    printf("active=%d scans=%u vm=%u palette=%u cycles combined=%.4f%% peakTick=%u drops=%u\n",
        active,scans,cost,updates,100.*(cost+updates)/(scans*280896.),probe(52),probe(55));
    assert(!probe(55) && !probe(54));
    run(0,26);
    equalState(active,11); // require exact resynchronization after all nine segments
    menu(9);tap(A);until(5,440);run(0,184);
    equalState(active,10);
    assert(probe(47)==(unsigned)active);
    camera();quality(0,0);unsigned t=probe(48);
    tap(A);until(8,80);run(0,48);tap(B);until(6,50);run(0,80);
    assert(probe(48)==t);
    tap(A);until(9,2000);run(0,6);
    assert(probe(48)==t && (g->busRead16(g,0x04000000)&7)==3);
    printf("cancel and completion, %u scans for %u samples, script tick held at %u\n",
           probe(27),probe(26),t);
    if(active){assert(!memcmp(photo,pixels,sizeof photo));picture("photo");}
    else memcpy(photo,pixels,sizeof photo);
    tap(B);until(6,80);run(0,75);tap(B);until(5,150);run(0,75);
    if(active)assert(probe(48)>t);
    stack();closeCore();
}
static void fixtures(void) {
    bootBank("build/wrong.gba",1,3);
    rack();tap(RIGHT);tap(A);resume();
    for (int j=0;j<90 && probe(48)<70;j++) run(0,1);
    assert(probe(46)==1 && probe(47)==0 && probe(48)>=70 && probe(48)<85);
    // Same engine, independently recompiled 30-tick green Pulse.
    run(0,30);assert(probe(47)==1);lamps(0x03e0);
    run(0,32);assert(!probe(47));lamps(-1);closeCore();
    bootBank("build/fault.gba",2,0);
    rack();tap(RIGHT);tap(A);tap(RIGHT);tap(A);resume();run(0,160);
    assert(probe(54)==2 && probe(46)==1 && probe(47)==1);lamps(0x7c1f);closeCore();
    puts("PASS missing dependency, CRC-correct invalid jump, duplicate and changed source, isolated zero-divisor fault");
}
static void loadTest(void) {
    bootBank("build/integer.gba",1,0);
    rack();tap(RIGHT);tap(A);resume();
    unsigned seen=0, prev=0;
    for(unsigned j=0;j<640;j++) {
        run(0,1);
        unsigned t=probe(48);
        if (t<2 || t==prev) continue;
        prev=t;
        int32_t n=(int32_t)(t*100000003u-2000000000u);
        int32_t expected=n/-7-(n>0 && n%7!=0)+(n%13+13)%13;
        assert((int32_t)probe(53)==expected);
        seen++;
    }
    assert(seen>300 && !probe(54));
    printf("PASS %u ARM signed wrap, DIV, MOD sample points through tick %u\n",seen,prev);
    closeCore();
    bootBank("build/load.gba",4,0);
    rack();for(int i=0;i<4;i++){tap(RIGHT);tap(A);}
    assert(probe(46)==15);resume();
    run(0,90);
    unsigned t=probe(48), ops=probe(50), c=probe(51);
    record(RIGHT,240,"saturation");
    run(0,85);
    unsigned dt=probe(48)-t;
    uint32_t x=1000000000;
    for(int j=0;j<15;j++)x=x/3+1000000000;
    assert(probe(53)==x && probe(55)>0 && !probe(54) && probe(50)-ops==64*dt);
    printf("PASS four scripts under overload, %u ticks, %u reserved slots, %u drops, mean %u cycles, peak %u\n",
           dt,probe(50)-ops,probe(55),(probe(51)-c)/dt,probe(52));
    stack();closeCore();
}

int main(int argc,char **argv){
    setbuf(stdout,NULL);memset(ram,255,sizeof ram);
    if(argc>1 && !strcmp(argv[1],"film")) demo();
    else if(argc>1 && !strcmp(argv[1],"fixtures")) {fixtures();loadTest();}
    else {
        compare(0);compare(1);
        puts("PASS matched inputs, player state, clock, camera pause, cancellation and identical Mode 3 pixels");
    }
    return 0;
}
