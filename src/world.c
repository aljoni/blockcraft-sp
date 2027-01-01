#include "world.h"

/* The world is a torus in RAM only. Edges of the actual island open to
   non-editable sea. No procedural decisions depend on cache contents. */
uint8_t vox[16384][12] __attribute__((aligned(4)));
uint8_t top[16384];
static unsigned worldSeed;
static int staged;
/* Direct-mapped pristine material memo. Key zero is invalid (y>=1).
   Entries never enter the save, checksum or simulation. A collision only
   sends us back to the ordinary generator. */
static uint32_t pristine[128];
static int tileX,tileZ;
static void invalidate(void) {
    for(int i=0;i<128;i++)pristine[i]=0;
    tileX=-1;
}
void worldStage(int on){staged=!!on;invalidate();}
static inline unsigned slot(int x,int y,int z){
    return (x+17*y+43*z)&127;
}
void worldRemember(int x,int y,int z,int original) {
    pristine[slot(x,y,z)]=x|(z<<11)|(y<<22)|((uint32_t)original<<27);
}
static uint8_t tile[64][12] __attribute__((aligned(4)));

static inline int absval(int x) { return x<0 ? -x : x; }
static inline int larger(int a,int b) { return a>b ? a : b; }
static inline int smaller(int a,int b) { return a<b ? a : b; }
static inline int clamp(int n,int lo,int hi) { return smaller(larger(n,lo),hi); }
static inline unsigned mix(unsigned a) {
    a^=a>>16; a*=0x7feb352du;
    a^=a>>15; a*=0x846ca68bu;
    return a^(a>>16);
}
static inline unsigned hash(unsigned seed,int x,int z) {
    return mix(seed+(unsigned)x*0x9e3779b9u+(unsigned)z*0x632be5abu);
}
static inline int interp(int a,int b,int f,int shift) {return a+(((b-a)*f)>>shift);}
static int noise2(unsigned seed,int x,int z,int shift) {
    int i=x>>shift,j=z>>shift,mask=(1<<shift)-1;
    int a=interp(hash(seed,i,j)>>24,hash(seed,i+1,j)>>24,x&mask,shift);
    int b=interp(hash(seed,i,j+1)>>24,hash(seed,i+1,j+1)>>24,x&mask,shift);
    return interp(a,b,z&mask,shift);
}
static inline int line(unsigned seed,int x,int shift) {
    int i=x>>shift;
    return interp(hash(seed,i,0)>>24,hash(seed,i+1,0)>>24,x&((1<<shift)-1),shift)-128;
}

/* Four corner values per 8x8 tile suffice for all three aligned octaves.
   Q8 heights, before river incision. */
static int highland(int x,int z) {
    int broad=noise2(worldSeed+31,x,z,5)-128;
    int shoulder=noise2(worldSeed+87,x,z,4)-128;
    int rock=(hash(worldSeed+217,x>>3,z>>3)>>24)-128;
    return 13*256+broad*12+shoulder*7+rock*5;
}

typedef struct { int centre,width,cut; } River;
static River river(int x) {
    int distance=absval(x-1030);
    int bend=line(worldSeed+13,x,6)+line(worldSeed+5,x,4)/2;
    int width=5+(line(worldSeed+23,x,4)>>6);
    if(distance<24) {
        bend=(bend*larger(distance-4,0))/20;
        width=5+((width-5)*distance)/24;
    }
    River r={1040+(bend>>3),width,3+(line(worldSeed+97,x,5)>>6)};
    return r;
}

static inline void put(uint8_t *c,int y,unsigned m) {
    unsigned shift=(y&1)*4;
    c[y>>1]=(c[y>>1]&~(15u<<shift))|(m<<shift);
}
static inline int readVoxel(const uint8_t *c,int y) {
    return (c[y>>1]>>((y&1)*4))&15;
}
static inline int highest(const uint8_t *c) {
    int n=11;
    while(n&&!c[n]) n--;
    return n*2+!!(c[n]&240);
}
static inline int address(int x,int z) {
    return ((z&127)<<7)|(x&127);
}
int worldGet(int x,int y,int z) {
    if(y>=24)return AIR;
    if(y<0||(unsigned)x>=2048||(unsigned)z>=2048)return STONE;
    return readVoxel(vox[address(x,z)],y);
}
void worldPut(int x,int y,int z,int m) {
    if((unsigned)x>=2048||(unsigned)z>=2048||(unsigned)y>=24||!y||(unsigned)m>=16)return;
    int p=address(x,z);
    put(vox[p],y,m);
    if(m&&y>top[p])top[p]=y;
    if(!m&&y==top[p])top[p]=highest(vox[p]);
}

static int hill(int x,int z,int h) {
    /* Two craggy skyline landmarks across the footbridge. */
    if((unsigned)(x-980)<85 && (unsigned)(z-1040)<45) {
        int a=22*256-absval(x-1022)*296-absval(z-1059)*368;
        int b=21*256-absval(x-1042)*248-absval(z-1057)*312;
        h=larger(h,larger(a,b)+(h>>4)-208);
    }
    return clamp(h,7*256,21*256);
}

/* Shape the approach as a series of one-block steps. Keep the shore and
   spawn terrace dependent on world coordinates, even after eviction. */
static inline int altitude(int x,int z,int h,int d,int bank) {
    int y=6;
    if(bank<=0)y=bank>=-1?4:3;
    else if(bank>=2) {
        int rise=bank-1;
        int f=smaller(16,rise+((rise*clamp((h>>8)-13,0,5))>>3));
        y=6+((f*(h-6*256)+2048)>>12);
    }
    int dx=absval(x-1024),dz=z-1024;
    if(dx<18&&dz>=-10&&dz<11) {
        int weight=clamp(smaller(18-dx,smaller(10+dz,11-dz)*2),0,8);
        int landing=clamp(11-((dz+1)>>1),6,14);
        y=interp(y,landing,weight,3);
    }
    int bridge=absval(x-1030);
    if(bridge<=3&&absval(z-1040)<=13&&d>=7) {
        int ramp=clamp(d-2,6,8);
        y=bridge<3?ramp:(ramp+y+1)>>1;
    }
    if((unsigned)(z-1030)<7) {
        int west=larger(absval(x-1020),absval(z-1034));
        int east=larger(absval(x-1037),absval(z-1032));
        int d2=smaller(west,east);
        if(d2<=2)y=larger(y,8-(d2==2));
    }
    int edge=smaller(smaller(x,z),2047-larger(x,z));
    if(edge<16)y=smaller(y,edge+3);
    return clamp(y,3,21);
}

/* Meandering north-south and east-west galleries have independent floors
   and ceilings. Cut into hillsides to make entrances. */
static void geology(int x0,int z0) {
    int a=highland(x0,z0),b=highland(x0+8,z0);
    int c=highland(x0,z0+8),d=highland(x0+8,z0+8);
    River r[8];
    for(int i=0;i<8;i++)r[i]=river(x0+i);
    int rust=noise2(worldSeed+711,x0,z0,6);
    for(int j=0;j<8;j++) {
        int z=z0+j,left=interp(a,c,j,3),right=interp(b,d,j,3);
        int tunnel=line(worldSeed+29,z,4)>>4;
        int floor=7+(line(worldSeed+231,z,5)>>6);
        if(absval(z-1053)<18) {
            int fade=larger(0,absval(z-1053)-10);
            tunnel=tunnel*fade/8;
            floor=7+(floor-7)*fade/8;
        }
        int centre=1018+tunnel;
        for(int i=0;i<8;i++) {
            int x=x0+i;
            int ridged=hill(x,z,interp(left,right,i,3));
            int dist=absval(((z-r[i].centre+64)&127)-64);
            int bank=dist-r[i].width;
            int y=altitude(x,z,ridged,dist,bank);
            unsigned n=hash(worldSeed+1231,x,z);
            int cliff=absval(((x-centre+16)&31)-16);
            int shore=y<=6;
            int approach=absval(x-1028)<=10&&absval(z-1027)<=8;
            int crag=y>15 || (!approach&&cliff<=2&&bank>0&&bank<=9&&y>=10);
            int cover=shore?SAND:y>=19?SNOW:crag?(n&8?STONE:COBBLE):GRASS;
            int soil=shore?SAND:crag?STONE:DIRT;
            uint8_t *col=tile[j*8+i];
            for(int k=0;k<12;k++)col[k]=k<=(y>>1)?0x33:0;
            if(!(y&1))col[y>>1]&=15;
            if(rust>153 && y>=10) {
                put(col,7,CLAY);
                if(n&4)put(col,6,CLAY);
            }
            if((n&7)==0&&y>7)put(col,1+((n>>3)&3),COBBLE);
            put(col,y,cover);
            put(col,y-1,soil);
            if(n&1)put(col,y-2,soil);
            if(y<5) {
                put(col,4,WATER); put(col,5,WATER);
            }
            if(bank>0&&cliff<=2&&!approach) {
                int lo=floor+(cliff==2);
                int hi=smaller(y,floor+3-(cliff==2));
                for(int k=lo;k<=hi;k++)put(col,k,AIR);
            }
            /* Paired patches of willow scrub along the high-water mark.
               Keep the footbridge approaches clear. */
            if(y>=7&&y<=9&&cover==GRASS&&bank<6&&
               (absval(x-1030)>2||absval(z-1040)>15)&&readVoxel(col,y)) {
                unsigned grove=hash(worldSeed+12,x>>1,z>>1);
                if((grove&15)==0)
                    put(col,y+1,((n>>5)&31)==0?FLOWER:LEAVES);
                if((x==1026||x==1027||x==1034||x==1035)&&z==1048)
                    put(col,y+1,LEAVES);
            }
            int low=absval(((z-r[i].centre+32)&63)-32);
            if(bank>=12&&low>=23&&low<=27) {
                int lo=r[i].cut+absval(low-25)/2;
                int hi=smaller(y,lo+3);
                for(int k=lo;k<=hi;k++)put(col,k,AIR);
            }
        }
    }
}

/* Derive a tree's centre using the *same* bilinear interpolation as the
   containing tile. Neighbours can reconstruct the crown independently. */
static int trunkBase(int x,int z) {
    int a=x&~7,b=z&~7;
    int l=interp(highland(a,b),highland(a,b+8),z&7,3);
    int r=interp(highland(a+8,b),highland(a+8,b+8),z&7,3);
    River flow=river(x);
    int d=absval(((z-flow.centre+64)&127)-64);
    int y=altitude(x,z,hill(x,z,interp(l,r,x&7,3)),d,d-flow.width);
    if((x==1020&&z==1034)||(x==1037&&z==1032))return y;
    if(y<8||y>15||d<9)return 0;
    int u=line(worldSeed+29,z,4)>>4;
    if(absval(z-1053)<18)u=u*larger(0,absval(z-1053)-10)/8;
    if(absval(((x-1018-u+16)&31)-16)<=2)return 0;
    return y;
}
static void crown(int x0,int z0,int x,int z,unsigned n,int pine,int ground) {
    int stem=3+((n>>7)&1);
    if((unsigned)(x-x0)<8&&(unsigned)(z-z0)<8) {
        uint8_t *c=tile[(z-z0)*8+(x-x0)];
        for(int k=1;k<=stem;k++)put(c,ground+k,WOOD);
    }
    for(int j=larger(-2,z0-z);j<=smaller(2,z0+7-z);j++)
    for(int i=larger(-2,x0-x);i<=smaller(2,x0+7-x);i++) {
        int rad=absval(i)+absval(j);
        if(rad==4)continue;
        uint8_t *c=tile[(z+j-z0)*8+(x+i-x0)];
        for(int k=0;k<=(pine?3:2);k++) {
            int edge=pine?3-k:3-(k==2?2:0);
            if(rad>edge)continue;
            int h=ground+stem+k;
            if(h<24&&!readVoxel(c,h))put(c,h,pine?PINE:LEAVES);
        }
    }
}
static void tree(int x0,int z0,int x,int z,unsigned n,int pine) {
    if(x<x0-2||x>x0+9||z<z0-2||z>z0+9)return;
    int ground=trunkBase(x,z);
    if(ground)crown(x0,z0,x,z,n,pine,ground);
}
static void foliage(int x0,int z0) {
    for(int j=z0-8;j<=z0+8;j+=8)for(int i=x0-8;i<=x0+8;i+=8) {
        if((unsigned)i>=2048||(unsigned)j>=2048)continue;
        unsigned n=hash(worldSeed+11,i,j);
        int x=i+((n>>12)&7),z=j+((n>>20)&7);
        if(x<x0-2||x>x0+9||z<z0-2||z>z0+9)continue;
        if(absval(x-1024)<=13&&z>=1020&&z<=1055)continue;
        int density=noise2(worldSeed+911,i,j,6);
        if((int)(n&255)<density+24)
            tree(x0,z0,x,z,n,density>165||((n>>10)&3)==0);
    }
    if(absval(x0-1024)<=24&&absval(z0-1032)<=24) {
        tree(x0,z0,1020,1034,128,1);
        tree(x0,z0,1037,1032,128,0);
        tree(x0,z0,1025,1051,0,1);
        tree(x0,z0,1036,1050,128,1);
        tree(x0,z0,1043,1050,128,0);
    }
}
static void bridge(int x0,int z0) {
    if(x0<1024||x0>1031||z0<1024||z0>1050)return;
    for(int j=0;j<8;j++) {
        int z=z0+j,span=absval(z-1040);
        if(span>10)continue;
        for(int x=1029;x<=1031;x++) {
            uint8_t *c=tile[8*j+x-x0];
            put(c,8,PLANK);
            if(x==1030)continue;
            if(span==0||span==8||span==4) {
                for(int k=3;k<=9;k++)put(c,k,WOOD);
                if(span==8)put(c,10,LAMP);
            }
        }
    }
}

// OSHM 1: one immutable 256 x 256 map, packed five bits per sample.
// Validate before binding. A map governs the natural landscape only.
static const uint8_t *land;
static int terrainMaterial(unsigned m) {return m>0 && m<16 && m!=WATER;}
int terrainValid(const uint8_t *p,unsigned n) {
    if(!p || n!=64+40960 || p[0]!='O'||p[1]!='S'||p[2]!='H'||p[3]!='M'||
       p[4]!=1||p[5]>2||p[6]>20||!terrainMaterial(p[7])||
       !terrainMaterial(p[8])||p[9]>1||p[10]>100||p[11]>1||
       p[16]>22||p[17]>22||p[18]>2||!terrainMaterial(p[19])||p[22]||p[23])return 0;
    int i=24;
    for(;i<56&&p[i];i++){
        int c=p[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
            c==' '||c=='+'||c=='-'||c=='.'||c=='/'||c==39||c=='!'||c=='#'))return 0;
    }
    if(i==24||i==56||p[24]==' '||p[i-1]==' ')return 0;
    for(;i<64;i++)if(p[i])return 0;
    return 1;
}
void terrainSet(const uint8_t *payload){land=payload;invalidate();}
static unsigned terrainSalt(void) {
    return land[12]|((unsigned)land[13]<<8)|((unsigned)land[14]<<16)|((unsigned)land[15]<<24);
}
static inline int sampleHeight(int x,int z) {
    // 128 at the centre by default. No tail read past the final byte.
    int u=x-1024+land[20],v=z-1024+land[21];
    if(((unsigned)u|(unsigned)v)>255) {
        if(land[5]==2)return 1;
        if(land[5]==0){u=clamp(u,0,255);v=clamp(v,0,255);}
        else {u&=255;v&=255;}
    }
    unsigned bit=u*5;
    const uint8_t *q=land+64+160*v+(bit>>3);
    unsigned shift=bit&7, w=q[0];
    if(shift>3)w|=(unsigned)q[1]<<8;
    return clamp((w>>shift)&31,1,21);
}

static void mapped(int x0,int z0) {
    const int sea=land[6], cover=land[7], rock=land[8], fill=land[9], density=land[10];
    const int cliff=land[16],snow=land[17],shore=land[18],soil=land[19];
    const unsigned seed=terrainSalt()^worldSeed;
    for(int j=0;j<8;j++) {
        int z=z0+j;
        int bend=line(seed+81,z,4)>>5;
        for(int i=0;i<8;i++) {
            int x=x0+i,y=sampleHeight(x,z);
            uint8_t *c=tile[j*8+i];
            int beach=shore&&y<=sea+shore-1;
            int cap=beach?SAND:y>=snow?SNOW:y>=cliff?rock:cover;
            // Fill byte pairs, clearing high air even on odd-height land.
            unsigned lower=rock*17;
            for(int k=0;k<12;k++)c[k]=k<=(y>>1)?lower:0;
            if(!(y&1))c[y>>1]&=15;
            put(c,y,cap);
            if(y>=2)put(c,y-1,beach?SAND:y>=cliff?rock:soil);
            if(fill)for(int h=y+1;h<=sea;h++)put(c,h,WATER);
            // Excavated galleries never remove a map surface or immutable floor.
            if(land[11]) {
                int side=absval(((x+bend+16)&31)-16);
                int floor=3+(side==2);
                if(side<=2 && y>=floor+3) {
                    int roof=smaller(y-2,6-(side==2));
                    for(int h=floor;h<=roof;h++)put(c,h,AIR);
                }
            }
        }
    }
    if(!density)return;
    for(int j=z0-8;j<=z0+8;j+=8)for(int i=x0-8;i<=x0+8;i+=8) {
        if((unsigned)i>=2048||(unsigned)j>=2048)continue;
        unsigned n=hash(seed+11,i,j);
        if((n&255)*100>=256u*density)continue;
        int x=i+((n>>12)&7),z=j+((n>>20)&7);
        if(x<x0-2||x>x0+9||z<z0-2||z>z0+9)continue;
        if(absval(x-1024)<=4&&absval(z-1024)<=4)continue;
        int h=sampleHeight(x,z);
        if(h<=sea+1||h>=cliff||h>=snow||h>16)continue;
        crown(x0,z0,x,z,n,(n&0x100)||h>=10,h);
    }
}

static void generate(int x,int z) {
    tileX=x;tileZ=z;
    if((unsigned)x>=2048||(unsigned)z>=2048) {
        for(int i=0;i<64;i++)for(int j=0;j<12;j++)
            tile[i][j]=j==0?0x33:j<3?0x55:0;
        return;
    }
    if(land){mapped(x,z);return;}
    geology(x,z);
    foliage(x,z);
    if(!staged)bridge(x,z);
}

int worldBase(int x,int y,int z) {
    if(y>=24)return AIR;
    if(y<0||(unsigned)x>=2048||(unsigned)z>=2048)return STONE;
    if(y) {
        uint32_t entry=pristine[slot(x,y,z)];
        if((entry&0x07ffffffu)==(unsigned)(x|(z<<11)|(y<<22)))return entry>>27;
    }
    /* The 8 by 8 generator scratch tile is pristine even after overlay. */
    if((x&~7)!=tileX || (z&~7)!=tileZ)generate(x&~7,z&~7);
    int m=readVoxel(tile[(z&7)*8+(x&7)],y);
    if(y)worldRemember(x,y,z,m);
    return m;
}
static void loadTile(int x,int z) {
    generate(x,z);
    for(int j=0;j<8;j++) {
        int base=address(x,z+j);
        for(int i=0;i<8;i++) {
            uint8_t *src=tile[j*8+i];
            for(int k=0;k<12;k++)vox[base+i][k]=src[k];
            top[base+i]=highest(src);
        }
    }
    if((unsigned)x<2048&&(unsigned)z<2048)worldOverlay(x,z);
}

static int centreX,centreZ,strip,stepX,stepZ;
void worldSpawn(unsigned seed,int *x,int *y,int *z) {
    (void)seed;
    *x=1024;*y=12;*z=1024;
    if(land)*y=1+larger(sampleHeight(*x,*z),land[9]?land[6]:0);
}
void worldInit(unsigned seed,int x,int z) {
    worldSeed=seed;invalidate();
    centreX=(x+4)&~7;
    centreZ=(z+4)&~7;
    strip=stepX=stepZ=0;
    for(int j=-64;j<64;j+=8) {
        for(int i=-64;i<64;i+=8)loadTile(centreX+i,centreZ+j);
        worldProgress(2*(j+72));
    }
}

int worldStream(int x,int z) {
    int count=0;
    for(;;) {
        int dx=x-centreX,dz=z-centreZ;
        int far=larger(absval(dx),absval(dz));
        int reverse=(stepX>0&&dx < -6)||(stepX<0&&dx>5)||
                    (stepZ>0&&dz < -6)||(stepZ<0&&dz>5);
        if(count&&far<14&&!reverse)break;
        if(!strip) {
            if(far<=5)break;
            if(absval(dx)>=absval(dz))stepX=dx<0?-8:8;
            else stepZ=dz<0?-8:8;
        }
        /* The incoming strip aliases only the *outermost* retiring strip.
           If reversing before completion, finish it before changing axes. */
        int i=stepX?(stepX<0?-72:64):strip*8-64;
        int j=stepZ?(stepZ<0?-72:64):strip*8-64;
        loadTile(centreX+i,centreZ+j);
        count++;
        if(++strip==16) {
            centreX+=stepX;centreZ+=stepZ;
            strip=stepX=stepZ=0;
        }
    }
    return count;
}
