#include "hw.h"
volatile u32 meter[88] __attribute__((section(".bss.meter")));
volatile u32 keyLatch;
volatile u16 heldHistory[256];
const char tag[] __attribute__((section(".marker"),used,aligned(4)))="SRAM_V113";
volatile u16 *page;
FAST void onRefresh(void){
    unsigned start=cycles();
    heldHistory[(meter[1]+1)&255]=keyLatch;meter[1]++;
    audioFrame();
    meter[2]+=cycles()-start;
}
unsigned keys(void){
    IO16(0x208)=0;
    u32 k=keyLatch;keyLatch=k&1023;
    IO16(0x208)=1;
    return k;
}
void videoInit(void){
    IO16(0)=128; IO16(0xc)=0;
    IO16(0x22)=IO16(0x24)=0; IO32(0x28)=IO32(0x2c)=0;
    page=(volatile u16*)0x0600a000;
    IO32(0x104)=0x840000; IO32(0x100)=0x800000;
    enable_keys();
}
static int deliver;

void flip(int step,int phase){flipPalette(step,phase,0);}
void flipPalette(int step,int phase,const u16 *world){
    const u16 *stock=palettes[phase&127];
    if(!world)world=stock+16;
    while(IO16(6)>=160){}
    while(IO16(6)<160){}
    if(deliver)commitHud();
    // The first sixteen colours and all OBJ colours always belong to the engine.
    volatile u16 *bg=(volatile u16*)0x05000000;
    for(int i=0;i<16;i++)bg[i]=stock[i];
    for(int i=0;i<240;i++)bg[16+i]=world[i];
    IO16(0x20)=IO16(0x26)=256/step;
    int back=(uintptr_t)page==0x0600a000;
    IO32(0x28)=IO32(0x2c)=step==3?42:0; IO16(0)=0x444|(back<<4)|(IO16(0)&0x1000);
    page=(volatile u16*)(0x06000000+(!back*0xa000));
    meter[0]++;
}
FAST void span(int x,int y,int n,int c){
    if((unsigned)y>=160 || x>=240)return;
    if(x<0){n+=x;x=0;}
    if(x+n>240)n=240-x;
    if(n<=0)return;
    volatile u16 *p=page+y*120+(x>>1);
    if(x&1){*p=(*p&255)|(c<<8);p++;n--;}
    u32 pair=c|(c<<8);
    if(n&1){p[n>>1]=(p[n>>1]&0xff00)|c;}
    n>>=1;
    if(n && ((uintptr_t)p&2)){*p++=pair;n--;}
    volatile u32 *q=(volatile u32*)p;
    u32 word=pair|(pair<<16);
    while(n>=8){q[0]=word;q[1]=word;q[2]=word;q[3]=word;q+=4;n-=8;}
    while(n>=2){*q++=word;n-=2;}
    if(n)*(volatile u16*)q=pair;
}
FAST void rect(int x,int y,int w,int h,int c){for(int i=0;i<h;i++)span(x,y+i,w,c);}
// Hand-lettered 5 x 7 capitals, by column. Bit zero is the cap line.
static const uint8_t glyph[96][5]={
 ['#']={20,62,20,62,20},[39]={0,0,3,0,0},[',']={0,64,32,0,0},
 ['A']={126,9,9,9,126},['B']={127,73,73,73,54},['C']={62,65,65,65,34},
 ['D']={127,65,65,34,28},['E']={127,73,73,73,65},['F']={127,9,9,9,1},
 ['G']={62,65,73,73,122},['H']={127,8,8,8,127},['I']={65,65,127,65,65},
 ['J']={32,64,65,63,1},['K']={127,8,20,34,65},['L']={127,64,64,64,64},
 ['M']={127,2,12,2,127},['N']={127,4,8,16,127},['O']={62,65,65,65,62},
 ['P']={127,9,9,9,6},['Q']={62,65,81,33,94},['R']={127,9,25,41,70},
 ['S']={38,73,73,73,50},['T']={1,1,127,1,1},['U']={63,64,64,64,63},
 ['V']={31,32,64,32,31},['W']={127,32,24,32,127},['X']={99,20,8,20,99},
 ['Y']={3,4,120,4,3},['Z']={97,81,73,69,67},
 ['0']={62,81,73,69,62},['1']={0,66,127,64,0},['2']={98,81,73,73,70},
 ['3']={34,65,73,73,54},['4']={24,20,18,127,16},['5']={39,69,69,69,57},
 ['6']={62,73,73,73,50},['7']={1,1,113,9,7},['8']={54,73,73,73,54},
 ['9']={38,73,73,73,62},[':']={0,0,54,0,0},['.']={0,96,96,0,0},
 ['+']={8,8,62,8,8},['-']={8,8,8,8,8},['/']={96,16,8,4,3},
 ['%']={99,19,8,100,99},['>']={0,65,34,20,8},['<']={8,20,34,65,0},
 ['!']={0,0,95,0,0},['?']={2,1,81,9,6},['*']={0,2,5,2,0},
 ['^']={4,2,127,2,4},['_']={16,32,127,32,16},['=']={20,20,20,20,20}
};
static FAST int put(int x,int y,int c,int ch,int bold){
    const uint8_t *g=glyph[ch];
    if(ch!=' ')for(int r=0;r<7;r++){
        int start=-1;
        for(int j=0;j<=5;j++){
            if(j<5 && ((g[j]>>r)&1)){if(start<0)start=j;}
            else if(start>=0){span(x+start,y+r,j-start+bold,c);start=-1;}
        }
    }
    return x+6+bold;
}
FAST void text(int x,int y,int c,const char *p){while(*p)x=put(x,y,c,*p++,0);}
void label(int x,int y,int c,const char *p){while(*p)x=put(x,y,c,*p++,1);}
void number(int x,int y,int c,int v,int places,const char *suffix){
    char a[14];int n=0;
    if(v<0){x=put(x,y,c,'-',0);v=-v;}
    do {if(n==places && places)a[n++]='.';a[n++]='0'+v%10;v/=10;}while(v||n<=places);
    while(n)x=put(x,y,c,a[--n],0);
    text(x,y,c,suffix);
}
void badge(int x,int y,int w,int bg,int fg,const char *p){
    rect(x,y+1,w,11,bg);span(x+2,y,w-4,bg);span(x+2,y+12,w-4,bg);
    text(x+4,y+3,fg,p);
}
void bar(int x,int y,int w,int v,int c){
    rect(x,y,w,3,7);rect(x,y,w*(v<0?0:v>1000?1000:v)/1000,3,c);
}
void big(int x,int y,const char *t){
    for(;*t;t++,x+=13){
        const uint8_t *g=glyph[(int)*t];
        for(int z=2;z>=0;z--)for(int i=0;i<5;i++)for(int j=0;j<7;j++)
           if(g[i]&(1<<j))rect(x+i*2-z,y+j*2-z,3+2*z,2+2*z,z?2:j>=5?13:15);
    }
}
// Four 64x32 OBJ strips and one 16x16 reticle. Their resolution stays
// independent of the affine scale used for the world or the photo sensor.
static u32 strip[1040];
void word(int x,int y,const char *s,int scale,int c){
    for(;*s;s++,x+=6*scale)
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            if((glyph[(int)*s][i]>>j)&1)rect(x+i*scale,y+j*scale,scale,scale,c);
}
void waitBlank(void){while(IO16(6)>=160){}while(IO16(6)<160){}}
void hudBegin(void){for(int i=0;i<1040;i++)strip[i]=0;}
void hudBox(int x,int y,int w,int h,int c){
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        int k=(i>>6)*256+(j>>3)*64+(i&56)+(j&7);
        if((unsigned)i>=240||(unsigned)j>=32)continue;
        int shift=(i&7)*4;
        strip[k]=(strip[k]&~(15u<<shift))|((u32)c<<shift);
    }
}
void hudText(int x,int y,int c,const char *s){
    for(;*s;s++,x+=6)
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
           if((glyph[(int)*s][i]>>j)&1)hudBox(x+i,y+j,1,1,c);
}
void hudNumber(int x,int y,int c,unsigned v){
    char buf[12];int n=11;buf[n]=0;
    do{buf[--n]='0'+v%10;v/=10;}while(v);
    hudText(x,y,c,buf+n);
}
void hudOff(void){deliver=0;IO16(0)&=~0x1000;}
void hudApply(int cross){
    deliver=1;



    if(cross){
        deliver=2;
        strip[1024+0]=strip[1024+6]=0x00011000;
        strip[1024+1]=strip[1024+5]=0x001ff100;
        strip[1024+2]=strip[1024+4]=0x11100111;
        strip[1024+3]=0x1ff00ff1;
        for(int i=0;i<7;i++){
            u32 word=strip[1024+i];
            for(int j=0;j<8;j++)if(((word>>(4*j))&15)==15)
                strip[1024+i]-=(u32)(15-cross)<<(4*j);
        }
    }
}
void commitHud(void){
    volatile u16 *o=(volatile u16*)0x07000000;
    for(int i=0;i<128;i++)o[4*i]=0x200;
    for(int i=0;i<4;i++){
        o[4*i]=0x4000+128;o[4*i+1]=0xc000+64*i;o[4*i+2]=512+i*32;
    }
    if(deliver==2){o[16]=76;o[17]=116;o[18]=640;}
    deliver=0;
    for(int i=0;i<16;i++)((volatile u16*)0x05000200)[i]=palettes[0][i];
    IO32(0xd4)=(uintptr_t)strip;IO32(0xd8)=0x06014000;IO32(0xdc)=0x84000410;
    IO16(0)|=0x1040;
}
