#include "lab.h"
#define DESK
#include "survey.inc"
#include "glyph.inc"

#define IO(n) (*(volatile uint16_t*)(0x04000000+(n)))
#define LCD ((volatile uint16_t*)0x06000000)
#define INK 0x1883
#define PAPER 0x77de
#define MINT 0x6baa
#define GOLDEN 0x3adf
#define N ((int)(sizeof(labels)/sizeof(labels[0])))
#define BAR (240*148)
static uint16_t strip[38400-BAR];
volatile uint32_t keyLatch;
volatile uint32_t meter[32] __attribute__((section(".bss.meter")));
extern void enable_keys(void);
extern void begin(int scene);
extern int refine(int pixel);
extern void photon(int i);
extern uint16_t renderPixel(int x,int y,int pass);
void onRefresh(void){meter[1]++;}
static unsigned keys(void){
    IO(0x208)=0;
    unsigned k=keyLatch;
    keyLatch=k&1023;
    IO(0x208)=1;
    return k>>16;
}
static const int spp[5]={1,4,24,128,128};
static const char *const names[5]={"PROOF","STUDY","PRINT","PLATE","AUTO"};
static void fill(int i,int end,int col){while(i<end)LCD[i++]=col;}
static void type(int x,int y,const char *s,int col){
    for(;*s;s++,x+=6)for(int k=0;k<5;k++){
        unsigned b=glyph[(unsigned char)*s][k];
        for(int j=0;b;b>>=1,j++)if(b&1)LCD[x+k+240*(y+j)]=col;
    }
}
static void number(int x,int y,unsigned n,int width,int hex){
    char str[12]; str[width]=0;
    while(width>0){
        str[--width]="0123456789ABCDEF"[hex?n%16:n%10];
        n=hex?n/16:n/10;
    }
    type(x,y,str,GOLDEN);
}
static void menu(void){
    int id=meter[3],q=meter[4];
    fill(0,38400,INK);
    type(12,11,"OPENSP   /   OPTICAL LABORATORY",MINT);
    fill(25*240,26*240,0x4188);
    type(12,37,"BEYOND THE VOXEL",PAPER);
    type(12,58,"<  >",MINT);number(48,58,id+1,2,0);
    type(72,58,labels[id],PAPER);
    type(12,74,"^  _",MINT);type(48,74,names[q],PAPER);
    if(q==4)type(116,74,"24-",PAPER);
    number(134,74,spp[q],3,0);type(158,74,"SAMPLES",PAPER);
    type(12,104,"A   EXPOSE       B   PAUSE",GOLDEN);
    type(12,119,"SELECT   HIDE / SHOW DATA",PAPER);
    type(12,142,"240 X 160   /   NO CARTRIDGE SAVE",MINT);
    meter[2]=1;
}
static void reveal(void){
    for(int i=BAR;i<38400;i++)LCD[i]=strip[i-BAR];
}
static unsigned seconds(unsigned v){return (unsigned)(((uint64_t)v*4389)>>18);}
static void status(int state){
    fill(BAR,38400,INK);
    if(state==4){type(6,151,"PAUSED    A RESUME    B DISCARD",GOLDEN);return;}
    if(state==3){
        type(5,151,"ID",MINT);number(22,151,meter[10],8,1);
        type(75,151,"RGB",MINT);number(98,151,meter[11],8,1);
        number(160,151,seconds(meter[9]),6,0);type(198,151,"S",PAPER);return;
    }
    unsigned sec=seconds(meter[9]),r=meter[5]>>8;
    type(4,151,meter[19]>meter[20]?"LIGHT":"PASS",MINT);
    number(38,151,meter[18]+1,3,0);
    type(57,151,"/",MINT);number(64,151,meter[13],3,0);
    number(90,151,sec,6,0);type(128,151,"S",PAPER);
    if(r&&sec<200000){
        type(143,151,"LEFT",MINT);
        number(172,151,sec*((meter[17]>>8)-r)/r,6,0);type(210,151,"S",PAPER);
    }
}
static unsigned start,last;
static int show;
static int service(void){
    unsigned k=keys();
    meter[9]=meter[1]-start;
    if(k&2){
        unsigned pause=meter[1];status(4);meter[2]=4;
        do{k=keys();}while(!(k&3));
        if(k&2)return 0;
        start+=meter[1]-pause;meter[2]=2;
        if(!show)reveal();
        last=meter[1]-60;
    }
    if(k&4){show=!show;if(!show)reveal();last=meter[1]-60;}
    if(show&&meter[1]-last>=30){status(2);last=meter[1];}
    return 1;
}
static void expose(void){
    for(int i=5;i<32;i++)meter[i]=0;
    meter[13]=spp[meter[4]];meter[16]=38400;meter[17]=38400*meter[13];
    begin(meter[3]);
    meter[2]=2;
    fill(0,38400,INK);
    for(int i=0;i<38400-BAR;i++)strip[i]=INK;
    show=1;start=meter[1];last=start-60;
    for(unsigned i=0;i<meter[19];i++){
        photon(i);meter[20]=i+1;
        if(!(i&15)&&!service())return;
    }
    for(unsigned p=0;p<meter[13];p++){
        int i=0;
        for(int y=0;y<160;y++)for(int x=0;x<240;x++,i++){
            if(p>=24&&meter[4]==4&&!refine(i)){
                if(!(i&127)&&!service())return;
                continue;
            }
            uint16_t value=renderPixel(x,y,p);
            if(i>=BAR)strip[i-BAR]=value;
            if(i<BAR||!show)LCD[i]=value;
            if(!(i&7)&&!service())return;
        }
        if(p==23&&meter[4]==4)meter[17]=24*38400+104*meter[23];
        meter[18]=p+1;meter[8]=38400;
    }
    reveal();
    meter[9]=meter[1]-start;
    uint32_t h=2166136261u;
    for(int i=0;i<38400;i++)h=(h^LCD[i])*16777619u;
    meter[11]=h;meter[2]=3;show=0;
    for(;;){
        int k=keys();if(k&2)return;
        if(k&4){show=!show;if(show)status(3);else reveal();}
    }
}
void openSP(void){
    IO(0x20)=IO(0x26)=256;IO(0x22)=IO(0x24)=0;
    IO(0x28)=IO(0x2a)=IO(0x2c)=IO(0x2e)=0;
    IO(0)=0x403;meter[0]=0x42564c31;
    enable_keys();menu();
    for(;;){
        unsigned k=keys();
        if(k&16)meter[3]=(meter[3]+1)%N;
        if(k&32)meter[3]=(meter[3]+N-1)%N;
        if(k&64)meter[4]=(meter[4]+1)%5;
        if(k&128)meter[4]=(meter[4]+4)%5;
        if(k&1)expose();
        if(k&241)menu();
    }
}
