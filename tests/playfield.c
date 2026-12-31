/* Native integration of production movement, editing, streaming and ray paths.
   Only cartridge, hardware framebuffer, input clock and sound are replaced. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#include "game.h"

GameSave game;
volatile u32 meter[64],keyLatch;
volatile int musicOn,sfxOn,byWater,isNight,inCave;
enum { GUARD=32, WORDS=240*160/2, X=1024, Z=1024, Y=14, Q=256 };
static u16 video[GUARD+WORDS+GUARD],whole[WORDS];
volatile u16 *page=video+GUARD;
static unsigned sounds[SPLASH+1], images;
void worldProgress(int n) { (void)n; }
void fx(int what,int material) {
    assert(what>=1 && what<=SPLASH && (unsigned)material<16);
    ++sounds[what];
}
void span(int x,int y,int w,int col) {
    assert(x>=0 && w>0 && x+w<=240 && y>=0 && y<160 && (unsigned)col<=255);
}
static void loadAt(int x,int z) {
    worldInit(game.seed,x,z);
    game.x=x*Q+128; game.z=z*Q+128;
}
static void start(void) {
    fresh(4217);
    worldInit(game.seed,game.x>>8,game.z>>8);
    locate();
    assert(grounded && game.count==0 && game.x/Q==X && game.z/Q==Z);
}
static void flat(void) {
    start();
    for(int z=Z-9;z<=Z+9;z++)for(int x=X-9;x<=X+9;x++) {
        worldPut(x,Y-1,z,STONE);
        for(int y=Y;y<24;y++)worldPut(x,y,z,AIR);
    }
    game.y=Y*Q;game.yaw=game.pitch=0;
    locate();assert(grounded);
}
static void hold(int k,int ticks) {
    for(int i=0;i<ticks;i++) stepPlayer(k,i?0:(unsigned)k);
}
static void motion(void) {
    flat();
    int x=game.x,z=game.z;
    game.day=65532;
    hold(LEFT,1);assert(game.yaw==1020 && game.day==0);
    hold(RIGHT,1);assert(!game.yaw);
    hold(R|UP,60);assert(game.pitch==128);
    hold(R|DOWN,100);assert(game.pitch==-128 && game.x==x && game.z==z);
    hold(UP,24);assert(game.z>z+Q && game.x==x && grounded && sounds[STEP]);
    hold(DOWN,24);assert(game.z==z);
    hold(R|RIGHT,18);assert(game.x>x+Q && game.z==z);
    hold(R|LEFT,18);assert(game.x==x);

    int high=game.y, jumps=sounds[JUMP];
    for(int t=0;t<90;t++){
        stepPlayer(L,L); /* even repeated presses cannot double-jump */
        if(game.y>high)high=game.y;
        if(t&&grounded)break;
    }
    assert(grounded && game.y==Y*Q && high>Y*Q+Q && high<Y*Q+2*Q);
    assert(sounds[JUMP]==(unsigned)jumps+1);
    worldPut(X,Y+2,Z,BRICK);
    for(int t=0;t<90;t++) {
        stepPlayer(L,t?0:L);
        assert(game.y+450<=(Y+2)*Q);
    }
    assert(grounded && game.y==Y*Q);
    worldPut(X,Y+2,Z,AIR);

    worldPut(X,Y,Z+1,STONE); worldPut(X,Y+1,Z+1,STONE);
    hold(UP,40);assert(game.z+71<(Z+1)*Q && game.y==Y*Q);
    worldPut(X,Y+1,Z+1,AIR);
    hold(UP,10);assert(game.z/Q==Z+1 && game.y==(Y+1)*Q && grounded);
    hold(UP,20);hold(0,50);assert(game.y==Y*Q && grounded);

    flat();
    worldPut(X,Y,Z,WATER);worldPut(X,Y+1,Z,WATER);
    hold(0,4);assert(wet && sounds[SPLASH]==1);
    hold(L,8);assert(game.y>Y*Q && !grounded);
    hold(0,100);assert(game.y==Y*Q && grounded);
    worldPut(X,Y,Z,STONE);locate();
    assert(game.y==(Y+1)*Q && grounded);
    puts("PASS walking, strafing, yaw wrap, pitch clamps, jump and ceiling, step and wall collision, water and safe spawn");
}
static void boundary(void) {
    fresh(42);
    for(int i=0;i<4;i++){
        int x=(i&1)?2047:0,z=(i&2)?2047:0;
        loadAt(x,z);
        worldPut(x,23,z,BRICK);
        game.y=24*Q;game.yaw=0;
        locate();
        assert(game.x/Q==x && game.z/Q==z && grounded);
        hold(x?R|RIGHT:R|LEFT,60);
        hold(z?UP:DOWN,60);
        int beforeX=game.x,beforeZ=game.z;
        assert(game.x>=71 && game.x<2048*Q-71 && game.z>=71 && game.z<2048*Q-71);
        locate();assert(game.x==beforeX && game.z==beforeZ);
        assert(change(x,22,z,LAMP));
        worldInit(game.seed,x,z);
        assert(worldGet(x,22,z)==LAMP);
    }
    assert(!change(-1,1,0,BRICK) && !change(0,1,-1,BRICK));
    assert(!change(2048,1,0,BRICK) && !change(1,1,2048,BRICK));
    assert(!change(2047,0,2047,AIR) && !change(2047,24,2047,STONE));
    puts("PASS four world corners, legal edge reloads, movement limits, immutable floor");
}
static void reach(void) {
    flat();
    assert(!change(X,Y,Z,BRICK) && !change(X,Y+1,Z,PLANK));
    assert(!change(X+1,Y,Z,16) && !change(X+1,Y,Z,-1));
    assert(!interact(1) && !interact(0));
    int dx[]={0,1,0,-1},dz[]={1,0,-1,0};
    for(int i=0;i<4;i++) {
        int u=dx[i],v=dz[i];
        game.yaw=i*256;
        worldPut(X+7*u,Y+1,Z+7*v,BRICK);
        assert(!pick(view(1)).m);
        worldPut(X+u,Y+1,Z+v,WATER);
        worldPut(X+3*u,Y+1,Z+3*v,BRICK);
        for(int scale=1;scale<=3;scale++){
            Hit a=pick(view(scale));
            assert(a.m==BRICK && a.x==X+3*u && a.z==Z+3*v && a.y==Y+1);
            assert(a.dx==-u && a.dz==-v && !a.dy);
        }
        assert(interact(1));assert(game.count==1);
        assert(worldGet(X+2*u,Y+1,Z+2*v)==PLANK);
        assert(interact(0));assert(!game.count);
        worldPut(X+u,Y+1,Z+v,AIR);worldPut(X+3*u,Y+1,Z+3*v,AIR);
    }
    assert(sounds[PLACE]==4 && sounds[BREAK]==4);
    game.yaw=0;
    worldPut(X,Y+1,Z+1,WATER);
    assert(interact(2)&&worldGet(X,Y+1,Z+1)==AIR);
    assert(!interact(2));
    game.yaw=768;
    game.pitch=-128;
    Hit down=pick(view(1));
    assert(down.y==Y-1 && down.dy==1 && down.m==STONE);
    game.pitch=128;
    for(int dx=-4;dx<=4;dx++) worldPut(X+dx,Y+3,Z,WOOD);
    Hit up=pick(view(1));
    assert(up.y==Y+3 && up.dy==-1 && up.m==WOOD);
    puts("PASS four cardinal pick directions at all scales, reach, water skip, top and underside, self-intersection, place and break");
}
static void sorted(void){
    for(unsigned i=1;i<game.count;i++)assert((game.edits[i-1]&0x7ffffff)<(game.edits[i]&0x7ffffff));
}
static void edits(void) {
    start();
    unsigned n=0;
    for(int t=0;t<64;t++){
        int x=X+(((13*t)&31)-16),z=Z+(((17*t)&63)-32),y=1+(t*7)%23;
        if(x==X && z==Z)continue;
        int m=worldBase(x,y,z)==AIR?PLANK:AIR;
        assert(change(x,y,z,m));assert(game.count==++n);sorted();
        if(m==PLANK){assert(change(x,y,z,LAMP));assert(game.count==n);}
    }
    static uint8_t original[16384][12],ceilings[16384];
    memcpy(original,vox,sizeof vox);memcpy(ceilings,top,sizeof top);
    static GameSave retained;
    retained=game;
    memset(&game,0,sizeof game);
    memset(vox,0,sizeof vox);memset(top,0,sizeof top);
    game=retained;
    worldInit(game.seed,X,Z);
    assert(!memcmp(original,vox,sizeof vox) && !memcmp(ceilings,top,sizeof top));
    for(int t=0;t<=152;t++)worldStream(X+t,Z+t);
    for(int t=152;t>=0;t--)worldStream(X+t,Z+t);
    for(int t=0;t<32;t++)worldStream(X,Z);
    for(unsigned i=0;i<n;i++){
        unsigned w=game.edits[i];
        assert((unsigned)worldGet(w&2047,(w>>22)&31,(w>>11)&2047)==w>>27);
    }
    while(game.count) {
        uint32_t w=game.edits[game.count/2];
        int x=w&2047,y=(w>>22)&31,z=(w>>11)&2047;
        unsigned before=game.count;
        assert(change(x,y,z,worldBase(x,y,z)) && game.count==before-1);sorted();
    }
    for(int i=0;i<SAVE_MAX_EDITS;i++){
        int x=X-32+(i&63),z=Z-32+(i>>6);
        assert(change(x,23,z,LAMP));
    }
    sorted();
    assert(game.count==SAVE_MAX_EDITS);
    int prior=worldGet(X+31,23,Z+31);
    assert(!change(X+31,23,Z+31,LAMP) && worldGet(X+31,23,Z+31)==prior);
    assert(change(X-32,23,Z-32,PLANK) && game.count==SAVE_MAX_EDITS);
    assert(change(X-32,23,Z-32,worldBase(X-32,23,Z-32)));
    assert(game.count==SAVE_MAX_EDITS-1);
    assert(change(X+31,23,Z+31,LAMP) && game.count==SAVE_MAX_EDITS);
    worldInit(game.seed,X,Z);
    assert(worldGet(X+31,23,Z+31)==LAMP);
    sorted();
    printf("PASS %u mixed deltas, cold reconstruction and eviction, replacement, full %u-edit cap, refund and reuse\n",n,game.count);
}
static void frame(Camera v,int method,int split){
    int width=240/v.step,height=159/v.step+1;
    memset(video,0x71,sizeof video);
    setup(v);
    if(split) {
        render(0,width/2,method);
        render(width/2,width,method);
    } else render(0,width,method);
    for(int i=0;i<GUARD;i++)assert(video[i]==0x7171 && video[GUARD+WORDS+i]==0x7171);
    for(int j=0;j<160;j++)for(int i=0;i<120;i++){
        u16 p=page[j*120+i];
        if(j>=height || i>=width/2) assert(p==0x7171);
        else if(method!=2)assert((p&255) && (p>>8));
    }
    images++;
}
static void renderCases(void) {
    start();
    int heights[]={0,256,Y*Q+400,24*Q+400,28*Q+400};
    int pitches[]={-128,-1,0,1,128};
    int yaws[]={0,113,256,512,768,1023};
    for(int scale=1;scale<=3;scale++){
        for(int i=0;i<5;i++)for(int j=0;j<5;j++)for(int k=0;k<6;k++){
            Camera v=view(scale);
            v.eye=heights[i];v.pitch=pitches[j];v.yaw=yaws[k];v.phase=(i+j+k)*9;
            v.x+=k&1?127:-128;v.z+=k&2?127:-128;
            v.range=k&1?48:26;
            frame(v,0,0);
            memcpy(whole,video+GUARD,sizeof whole);
            frame(v,0,1);
            assert(!memcmp(whole,video+GUARD,sizeof whole));
            if(j==0 || j==4) {
                frame(v,1,0);frame(v,2,0);
            }
        }
        for(int k=0;k<4;k++){
            loadAt(k&1?2047:0,k&2?2047:0);
            Camera v=view(scale);v.pitch=k&2?-128:128;v.yaw=(k*256)+123;
            v.eye=24*256+400;frame(v,0,0);
        }
        start();
    }
    printf("PASS %u guarded renders, scales 1/2/3, pitches +/-128, underground through above ceiling, whole vs split identity\n",images);
}
int main(void) {
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    motion();boundary();reach();edits();renderCases();
    return 0;
}
