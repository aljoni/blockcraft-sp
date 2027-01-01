#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "world.h"
#if defined(__APPLE__)
#include <pthread/qos.h>
#endif

static int override,loaded;
static unsigned checks;
#define check(condition) do { checks++; assert(condition); } while(0)
void worldProgress(int chunks) { check(chunks>0&&chunks<=256&&!(chunks&15)); }
void worldOverlay(int x,int z) {
    check(x>=0&&x<2048&&z>=0&&z<2048&&!(x&7)&&!(z&7));
    loaded++;
    if(override&&x==1024&&z==1024) {
        worldPut(1024,23,1024,LAMP);
        worldPut(1025,1,1026,AIR);
    }
}
static unsigned digest(int x0,int z0,unsigned *bins) {
    unsigned h=2166136261u;
    int caves=0;
    for(int z=z0-64;z<z0+64;z++)for(int x=x0-64;x<x0+64;x++) {
        int t=0,p=(x&127)+((z&127)<<7),gap=0;
        check(worldGet(x,0,z)==STONE);
        for(int y=0;y<24;y++) {
            int m=worldGet(x,y,z);
            h=(h^m)*16777619u;
            if(bins)bins[m]++;
            if(m)t=y;
            if(!m)gap++;
            else if(gap>=2&&(m==STONE||m==DIRT||m==GRASS))caves++;
            if(m)gap=0;
        }
        check(top[p]==t);
    }
    check(caves>0);
    return h;
}
static void compare(int x,int z,int y) {
    check(worldBase(x,y,z)==worldGet(x,y,z));
}
/* Host-only oracle. A separately populated area spans both axes of the
   cache twice. Compare every voxel of the guaranteed view while streaming. */
static uint8_t snapshot[256][256][12];
static unsigned compared;
static void cacheSurvey(void) {
    for(int v=0;v<256;v+=128)for(int u=0;u<256;u+=128) {
        worldInit(4217,960+u,960+v);
        for(int j=0;j<128;j++)for(int i=0;i<128;i++)
            memcpy(snapshot[v+j][u+i],vox[(j<<7)+i],12);
    }
    worldInit(4217,1024,1024);
    int x=1024,z=1024;
    static const int moves[][3]={
        {1,1,6},{-1,0,33},{1,-1,40},{1,1,32},{0,-1,54},{-1,1,120},
        {1,-1,120},{-2,1,60},{2,-1,60},{-1,0,44},{0,1,55}
    };
    for(unsigned t=0;t<sizeof moves/sizeof moves[0];t++) {
        for(int n=0;n<moves[t][2];n++) {
            x+=moves[t][0];z+=moves[t][1];
            worldStream(x,z);
            for(int j=z-50;j<=z+50;j++)for(int i=x-50;i<=x+50;i++) {
                check((unsigned)(j-896)<256&&(unsigned)(i-896)<256);
                check(!memcmp(snapshot[j-896][i-896],vox[(i&127)+128*(j&127)],12));
                compared+=24;
            }
        }
    }
    printf("Radius-50 sweep: %u cached voxel comparisons.\n",compared);
}
static unsigned rng=5;
static unsigned random16(void) {
    rng=rng*1664525u+1013904223u;
    return rng>>16;
}
static void step(int x,int z) {
    int old=loaded,n=worldStream(x,z);
    check(n==loaded-old);
    for(int i=0;i<10;i++) {
        int dx=(i&1)?50:-50,dz=(i&2)?50:-50;
        if(i>=4)dx=(int)(random16()%101)-50;
        if(i>=7)dz=(int)(random16()%101)-50;
        compare(x+dx,z+dz,random16()%24);
        compare(x+dx,z+dz,6+random16()%11);
    }
}

int main(void) {
#if defined(__APPLE__)
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
    unsigned bins[16]={0};
    unsigned seeds[]={0,1,0xffffffffu,17,0x12fa908u,0x725d1433u,0x80000000u,4217u};
    unsigned h[8]={0};
    for(int i=0;i<8;i++) {
        int x,y,z;
        worldSpawn(seeds[i],&x,&y,&z);
        loaded=0;
        worldInit(seeds[i],x,z);
        check(loaded==256);
        check(worldStream(x,z)==0);
        check(worldGet(x,y-1,z)==GRASS);
        check(!worldGet(x,y,z)&&!worldGet(x,y+1,z));
        check(worldGet(1030,8,1040)==PLANK&&worldGet(1030,5,1040)==WATER);
        check(worldGet(1030,7,1040)==AIR&&worldGet(1030,6,1040)==AIR);
        h[i]=digest(x,z,bins);
        printf("seed %08x spawn-region FNV-1a %08x\n",seeds[i],h[i]);
        for(int j=0;j<i;j++)check(h[i]!=h[j]);
        for(int j=0;j<160;j++)compare(x+(int)(random16()%128)-64,z+(int)(random16()%128)-64,random16()%24);
    }
    check(h[7]==0xff41b24fu); /* pins generator v1 spawn region for seed 4217 */
    printf("Eight 128x128x24 spawn-region material counts:");
    for(int i=0;i<16;i++)printf(" %u",bins[i]);
    puts("");
    for(int j=0;j<200;j++)step(1024+j,1024+j);
    for(int j=0;j<180;j++)step(1224-j*2,1224-j*3);
    for(int j=0;j<120;j++)step(864,684+j);
    step(1024,1024);
    while(worldStream(1024,1024)){}
    check(digest(1024,1024,NULL)==h[7]);
    check(worldGet(1024,-1,1024)==STONE);
    check(worldGet(1024,24,1024)==AIR);
    check(worldGet(-1,12,1024)==STONE);
    check(worldGet(2048,12,1024)==STONE);
    for(int i=0;i<16;i++)for(int y=1;y<24;y++) {
        worldPut(1024,y,1024,i);
        check(worldGet(1024,y,1024)==i);
        int t=23;
        while(t&&!worldGet(1024,t,1024))t--;
        check(top[0]==t);
    }
    worldPut(1024,0,1024,AIR);
    check(worldGet(1024,0,1024)==STONE);
    override=1;
    worldInit(0,1024,1024);
    for(int j=0;j<200;j++)worldStream(1024+j,1024);
    for(int j=200;j>=0;j--)worldStream(1024+j,1024);
    check(worldGet(1024,23,1024)==LAMP);
    check(worldGet(1025,1,1026)==AIR);
    check(worldBase(1024,23,1024)==AIR);
    check(worldBase(1025,1,1026)!=AIR);
    for(int j=0;j<4;j++) {
        int x=(j&1)?2047:0,z=(j&2)?2047:0;
        worldInit(470,x,z);
        for(int i=0;i<32;i++) {
            compare(x,z,random16()%24);
            worldStream(x,z);
            x+=j&1?-1:1;
            z+=j&2?-1:1;
        }
    }
    override=0;
    cacheSurvey();
    printf("PASS %u checks. Seed separation, bounds, cache/top, reversals, edits, bridge, cave and spawn.\n",checks);
    return 0;
}
