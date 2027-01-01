#include "game.h"
unsigned lastKey;
int lastMaterial,vy,grounded,wet,notice;
static int stride;
void home(void){
    int x,y,z;worldSpawn(game.seed,&x,&y,&z);
    game.x=x*256+128;game.y=y*256;game.z=z*256+128;
    game.yaw=48;game.pitch=-21;vy=grounded=wet=0;
}
void fresh(unsigned seed){
    game.count=0;game.seed=seed;game.day=24*512;
    game.selected=PLANK;game.sfx=game.music=1;
    home();
}
Camera view(int step){
    return (Camera){game.x,game.y+400,game.z,game.yaw,game.pitch,game.day>>9,step,step==3?26:38,game.day>>2};
}
#define KEY 0x07ffffffu
// A reversible sorted delta list. Replacing base terrain refunds an entry.
static unsigned lower(unsigned key,unsigned a){
    unsigned b=game.count;
    while(a<b){
        unsigned mid=(a+b)/2;
        if((game.edits[mid]&KEY)<key)a=mid+1;
        else b=mid;
    }
    return a;
}
/* The list already sorts by y, then z, then x. Start each search at the
   last result. Skip absent layers, and in dense layers binary-skip the
   columns outside this tile instead of scanning them. */
void worldOverlay(int x,int z){
    unsigned i=0;
    while(i<game.count){
        unsigned layer=(game.edits[i]&KEY)&~((1u<<22)-1);
        unsigned start=layer|(z<<11)|x, end=start+(7<<11)+8;
        i=lower(start,i);
        while(i<game.count){
            unsigned w=game.edits[i],k=w&KEY;
            if(k>=end)break;
            int cx=w&2047,cz=(w>>11)&2047,y=layer>>22;
            if((unsigned)(cx-x)<8){
                worldRemember(cx,y,cz,worldGet(cx,y,cz));
                worldPut(cx,y,cz,w>>27);
                i++;
            }else{
                unsigned next=layer|((cz+(cx>x))<<11)|x;
                i=lower(next,i+1);
            }
        }
        if(i<game.count && (game.edits[i]&KEY)<layer+(1u<<22))
            i=lower(layer+(1u<<22),i+1);
    }
}
/* Shift the suffix of an overlapping, sorted edit list. Read each group
   before writing and use decrement-before for insertion. Unlike a single
   DMA of up to 16 KiB, the register bursts leave IRQ service points. */
static void moveEdits(unsigned at,unsigned n,int insert){
    uint32_t *p=game.edits+at;
    if(insert){
        p+=n;
#if defined(__arm__) && !defined(__thumb__) && !defined(OPENSP_C_SHIFTS)
        uint32_t *q=p+1;
        while(n>=8){
            __asm__ volatile("ldmdb %0!, {r2-r8,r12}\n\tstmdb %1!, {r2-r8,r12}"
                : "+&r"(p), "+&r"(q) : : "r2","r3","r4","r5","r6","r7","r8","r12","memory");
            n-=8;
        }
#endif
        while(n--){*p=p[-1];p--;}
    }else{
#if defined(__arm__) && !defined(__thumb__) && !defined(OPENSP_C_SHIFTS)
        uint32_t *q=p+1;
        while(n>=8){
            __asm__ volatile("ldmia %0!, {r2-r8,r12}\n\tstmia %1!, {r2-r8,r12}"
                : "+&r"(q), "+&r"(p) : : "r2","r3","r4","r5","r6","r7","r8","r12","memory");
            n-=8;
        }
#endif
        while(n--){*p=p[1];p++;}
    }
}
static int solid(int m){return m&&m!=WATER;}
enum {HALF=71,BODY=450};
static int blocked(int x,int y,int z){
    if(y<0)return 1;
    for(int j=(y+BODY-1)>>8;j>=y>>8;j--)
    for(int i=(x-HALF)>>8;i<=(x+HALF)>>8;i++)
    for(int k=(z-HALF)>>8;k<=(z+HALF)>>8;k++)
        if(solid(worldGet(i,j,k)))return 1;
    return 0;
}
int change(int x,int y,int z,int m){
    if((unsigned)x>=2048||(unsigned)z>=2048||y<=0||y>=24||(unsigned)m>15)return 0;
    if(solid(m)&&game.x+HALF>=x*256&&game.x-HALF<(x+1)*256&&
       game.z+HALF>=z*256&&game.z-HALF<(z+1)*256&&
       game.y+BODY>y*256&&game.y<(y+1)*256)return 0;
    unsigned key=x|(z<<11)|(y<<22),i=lower(key,0);
    int found=i<game.count&&(game.edits[i]&KEY)==key;
    int original=worldGet(x,y,z);
    if(original==m)return 1;
    if(found && worldBase(x,y,z)==m){
        --game.count;
        moveEdits(i,game.count-i,0);
    }else{
        if(!found){
            unsigned limit=SAVE_MAX_EDITS;
#ifdef OPENSP_LANDS
            if(landKey[0])limit-=9;
#endif
            if(game.count>=limit){notice=3;return 0;}
            worldRemember(x,y,z,original);
            moveEdits(i,game.count-i,1);
            game.count++;
        }
        game.edits[i]=key|((u32)m<<27);
    }
    worldPut(x,y,z,m);
    return 1;
}
int interact(int build){
    Hit h=build==2?scoop(view(1)):pick(view(1));
    if(build==2){
        if(h.m!=WATER){notice=2;return 0;}
        build=0;
    }
    int m=build?(int)game.selected:AIR;
    if(!h.m){notice=1;return 0;}
    if(!change(h.x+build*h.dx,h.y+build*h.dy,h.z+build*h.dz,m)){
        if(!notice)notice=2;
        return 0;
    }
    lastKey=(h.x+build*h.dx)|((h.z+build*h.dz)<<11)|((h.y+build*h.dy)<<22);
    lastMaterial=build?m:h.m;
    fx(build?PLACE:BREAK,lastMaterial);return 1;
}
void locate(void){
    if(game.x<HALF)game.x=HALF;
    if(game.z<HALF)game.z=HALF;
    if(game.x>=524288-HALF)game.x=524287-HALF;
    if(game.z>=524288-HALF)game.z=524287-HALF;
    while(blocked(game.x,game.y,game.z)&&game.y<24*256)game.y=(game.y&~255)+256;
    grounded=blocked(game.x,game.y-1,game.z);vy=0;
}
static int walk(int dx,int dz){
    int x=game.x+dx,z=game.z+dz;
    if(x<HALF||z<HALF||x>=524288-HALF||z>=524288-HALF)return 0;
    if(blocked(x,game.y,z)){
        if(!grounded||blocked(x,game.y+256,z)||blocked(game.x,game.y+256,game.z))return 0;
        game.y+=256;
    }
    game.x=x;game.z=z;
    return 1;
}
int stepPlayer(unsigned k,unsigned edge){
    int turn=!!(k&RIGHT)-!!(k&LEFT),move=!!(k&UP)-!!(k&DOWN);
    int changed=0;
    game.day=(game.day+4)&65535;
    if(k&R){
        int p=game.pitch+move*3;
        game.pitch=p>128?128:p< -128?-128:p;
        changed|=move!=0;move=0;
    }else{
        game.yaw=(game.yaw+turn*4)&1023;
        changed|=turn!=0;turn=0;
    }
    int x=game.x>>8,z=game.z>>8;
    int water=worldGet(x,(game.y+50)>>8,z)==WATER;
    if(water&&!wet)fx(SPLASH,WATER);
    wet=water;
    if(((edge&L)&&grounded)||(water&&(k&L))){
        vy=water?17:31;if(!water)fx(JUMP,0);grounded=0;
    }
    if(move||turn){
        int speed=water?10:17;
        int dx=(SIN(game.yaw)*move+COS(game.yaw)*turn)*speed>>12;
        int dz=(COS(game.yaw)*move-SIN(game.yaw)*turn)*speed>>12;
        int ok=0;
        if(dx)ok=walk(dx,0);
        if(dz)ok|=walk(0,dz);
        changed|=ok;
        if(ok&&grounded&&++stride>=20){
            stride=0;fx(STEP,worldGet(x,(game.y-1)>>8,z));
        }
    }
    vy-=1;
    if(water&&vy< -6)vy=-6;
    if(vy< -64)vy=-64;
    if(blocked(game.x,game.y+vy,game.z)){
        grounded=vy<0;
        int snap=grounded?(game.y&~255):(((game.y+BODY+255)&~255)-BODY);
        if(snap!=game.y&&!blocked(game.x,snap,game.z)){game.y=snap;changed=1;}
        vy=0;
    }else{
        game.y+=vy;grounded=0;changed=1;
    }
    isNight=game.day>35200&&game.day<63300;
    inCave=top[(x&127)|((z&127)<<7)]>(game.y>>8)+2;
    byWater=wet||worldGet(x,5,z+2)==WATER||worldGet(x,5,z-2)==WATER;
    return changed;
}
