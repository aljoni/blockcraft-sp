/* Estuary | an original six-eight miniature for the four legacy voices.
   One VBlank clock, no CPU sample mixing. Only initialisation and the
   interrupt handler write to the hardware. Gameplay queues requests. */
#include <stdint.h>
#include "audio.h"

#define PORT(n) (*(volatile uint16_t *)(0x04000000u + (n)))
volatile int musicOn,sfxOn,byWater,isNight,inCave;
static volatile uint16_t stepBox,eventBox;
static unsigned bar,beat,untilBeat,bassGate,birdIn,windIn,flicker;
static unsigned ornament,life,stepFoot,oldMusic,oldFX;
static uint32_t breeze;

enum {
    O, C3,Cs3,D3,Ds3,E3,F3,Fs3,G3,Gs3,A3,As3,B3,
    C4,Cs4,D4,Ds4,E4,F4,Fs4,G4,Gs4,A4,As4,B4,
    C5,Cs5,D5,Ds5,E5,F5,Fs5,G5,Gs5,A5,As5,B5,
    C6,Cs6,D6,Ds6,E6,F6,Fs6,G6,Gs6,A6,As6,B6
};
/* round(131072/f). Wave voice in 32-sample mode uses the entry 12 higher. */
static const uint16_t period[]={
    0,1002,946,893,843,795,751,709,669,631,596,562,531,
    501,473,446,421,398,375,354,334,316,298,281,265,
    250,236,223,211,199,188,177,167,158,149,141,133,
    125,118,112,105,99,94,89,84,79,74,70,66
};

enum { G, D_Fs, Em, C, Am, Bm, Csix, Dsus, D, Em_B, G_B, F, C_E };
/* Bass on 1 and 4, with three harmony pitches for the answering pulse. */
static const uint8_t voicing[][5]={
    {G3,D4, B3,D4,A4}, {Fs3,A3, D4,A4,Fs4}, {E3,B3, G4,B4,D4},
    {C3,G3, E4,G4,B4}, {A3,E4, C4,E4,G4}, {B3,Fs3, D4,A4,Fs4},
    {C3,G3, G4,A4,E4}, {D3,A3, G4,A4,E4}, {D3,A3, Fs4,A4,E4},
    {B3,E4, G4,E4,B4}, {B3,G3, D4,G4,A4}, {F3,C4, A4,C4,G4},
    {E3,G3, C4,G4,B4}
};
typedef struct { uint8_t chord,lead[6]; } Measure;
static const Measure score[] = {
    /* First bend. The empty eighths leave room for the answer. */
    {G,   {O, O,D5, B4,O,A4}}, {D_Fs,{Fs4,O,O, A4,O,D5}},
    {Em,  {E5,O,B4, O, G4,O}}, {C,   {O, A4,G4,E4,O,O}},
    {Am,  {C5,O,O, B4,O,G4}},  {G_B, {D5,O,B4,A4,O,O}},
    {Csix,{G4,O,A4, O,C5,O}},  {Dsus,{A4,O,O, O,O,O}},

    /* Pebbles. The second phrase spills across the bar. */
    {G,   {O,B4,D5, E5,O,D5}}, {D_Fs,{A4,O,Fs4,O,A4,O}},
    {Em,  {G4,O,O, B4,D5,O}},  {C,   {E5,O,O, O,D5,E5}},
    {Am,  {C5,O,A4,O,O,E4}},   {Bm,  {Fs4,O,A4,B4,O,O}},
    {Csix,{G4,O,E4, A4,O,G4}}, {D,   {Fs4,O,O, O,O,O}},

    /* Current. Drop under the melody, then turn toward F natural. */
    {Em,  {O,O,O, E4,G4,O}},   {Em_B,{B4,O, G4, E4,O,O}},
    {C,   {O, D4,E4,G4,O,B4}}, {G,   {A4,O,O, G4,O,D4}},
    {F,   {C5,O,A4, O,G4,O}},  {C_E, {E4,O,G4, O,E4,D4}},
    {Dsus,{A4,O,O, G4,O,E4}},  {D,   {Fs4,O,O, O,O,O}},

    /* The far bank. */
    {C,   {G4,O,B4, E5,O,O}},  {G_B, {D5,O,O, B4,O,A4}},
    {Am,  {O,E5,O, C5,A4,O}},  {Em,  {B4,O,O, O,O,G4}},
    {F,   {A4,O,C5, D5,O,O}},  {C,   {E5,O,D5,C5,O,G4}},
    {Am,  {A4,O,O, E4,O,D4}},  {D,   {Fs4,O,O, A4,O,O}},

    /* The opening figure returns with a higher crest. */
    {G,   {O,O,D5, B4,O,A4}},  {D_Fs,{Fs4,O,O, A4,O,D5}},
    {Em,  {E5,O,G5, O,Fs5,O}}, {C,   {E5,O,D5, B4,O,O}},
    {Am,  {C5,O,O, A4,O,E4}},  {Bm,  {D5,O,B4,A4,O,O}},
    {Csix,{G4,O,A4, O,C5,O}},  {D,   {D5,O,O, O,A4,O}},

    /* Backwater. Leave space for wind, water and birds. */
    {G,   {B4,O,A4, G4,O,O}},  {C_E, {O,O,O, E4,O,G4}},
    {Em,  {B4,O,O, O,O,O}},    {Am,  {O,O,A4, C5,O,O}},
    {C,   {E4,O,G4, B4,O,O}},  {Dsus,{A4,O,O, O,G4,O}},
    {G,   {G4,O,O, O,O,O}},    {G,   {O,O,O, O,O,O}}
};
static const uint8_t picks[][6]={
    {0,2,0,0,4,3}, {0,0,3,0,4,0}, {0,4,2,0,0,3}, {0,2,0,0,3,0}
};
static inline void pulse2(int pitch,int volume,int pace,int duty){
    PORT(0x68)=(volume<<12)|(pace<<8)|(duty<<6);
    PORT(0x6c)=0x8000|(2048-period[pitch]);
}
static inline void noise(int volume,int pace,int bits){
    PORT(0x78)=(volume<<12)|(pace<<8);
    PORT(0x7c)=0x8000|bits;
}
static void scoreTick(void){
    const Measure *m=score+bar;
    const uint8_t *v=voicing[m->chord];
    int note=m->lead[beat];
    if(note){
        int solo=(beat==0 || beat==3);
        int volume=(inCave?3:isNight?4:5)+solo;
        int duty=isNight||inCave?2:1;
        PORT(0x62)=(volume<<12)|((solo?5:3)<<8)|(duty<<6);
        PORT(0x64)=0x8000|(2048-period[note]);
    }
    if(!life && !inCave){
        int pick=picks[(bar+(bar>>3))&3][beat];
        if(pick && (!isNight || !note))pulse2(v[pick],note?2:3,4,2);
    }
    if(!beat || (beat==3 && !(bar&1) && !inCave)){
        int bass=v[beat==0?0:1];
        PORT(0x72)=2<<13;
        PORT(0x74)=0x8000|(2048-period[bass+12]);
        bassGate=42;
    }
    if(++beat==6){
        beat=0;
        if(++bar==sizeof score/sizeof score[0])bar=0;
    }
}

void fx(int event,int material){
    if(!sfxOn || event<STEP || event>SPLASH)return;
    if(event==STEP)stepBox=(STEP<<8)|(material&15);
    else eventBox=(event<<8)|(material&15);
}
enum { BIRD=SPLASH+1, CRICKET, DROP };
static void sound(int e,int material){
    /* The clock divider colours the contact. Short LFSR for wood, long
       low noise for soil and a brighter brush for grass and foliage. */
    static const uint8_t grain[16]={
        0x55,0x43,0x65,0x36,0x56,0x34,0x3d,0x35,
        0x3e,0x37,0x57,0x2c,0x45,0x54,0x34,0x27
    };
    if(e==STEP){
        noise(material==5?3:2,material==5?3:2,grain[material]^(stepFoot^=1));
        windIn=16;
        return;
    }
    ornament=e;
    switch(e){
        case BREAK:
            noise(5,2,grain[material]);pulse2(D3,3,1,1);
            life=11;windIn=25;break;
        case PLACE:
            noise(3,1,grain[material]);pulse2(G3,5,1,2);
            life=9;windIn=20;break;
        case SWAP:pulse2(B4,3,1,2);life=5;break;
        case JUMP:pulse2(A3,3,2,2);life=8;break;
        case SAVE:pulse2(G4,4,2,2);life=22;break;
        case SPLASH:
            noise(5,3,0x35);pulse2(D5,2,2,2);
            life=17;windIn=26;break;
        case BIRD:pulse2(D6,2,2,1);life=16;break;
        case CRICKET:pulse2(A6,1,2,1);life=20;break;
        case DROP:pulse2(B5,2,3,2);life=12;break;
    }
}
/* Channel 2 belongs to the instrument only when life == 0. */
static inline void decay(void){
    if(!life)return;
    --life;
    switch(ornament){
        case BREAK:if(life==7)noise(3,2,0x34);break;
        case PLACE:if(life==6)pulse2(D4,3,1,1);break;
        case JUMP:if(life>3)PORT(0x6c)=2048-period[A3+8-life];break;
        case SAVE:
            if(life==17)pulse2(B4,4,2,2);
            if(life==12)pulse2(E5,4,3,2);
            break;
        case SPLASH:if(life==10)noise(2,4,0x45);break;
        case BIRD:
            if(life==14)PORT(0x6c)=2048-period[Fs6];
            if(life==9)pulse2(E6,2,2,1);
            if(life==7)PORT(0x6c)=2048-period[C6];
            break;
        case CRICKET:if(life==14||life==8)pulse2(A6,1,2,1);break;
        case DROP:if(life==9)PORT(0x6c)=2048-period[G5];break;
    }
    if(!life)PORT(0x68)=0;
}
void audioInit(void){
    PORT(0x84)=0;
    PORT(0x84)=0x80;PORT(0x80)=0x77;PORT(0x82)=2;
    PORT(0x60)=0;
    /* Four-bit rounded bass with an audible second harmonic. Wave RAM is
       addressed through the non-playing bank, high nibble first per byte. */
    static const uint16_t reed[]={
        0xcd8a,0xcced,0xa9ba,0x8898,0x7787,0x5566,0x3243,0x3512
    };
    PORT(0x70)=0x40;
    for(int i=0;i<8;i++)PORT(0x90+2*i)=reed[i];
    PORT(0x70)=0x80;
    musicOn=sfxOn=1;
    breeze=0x15f31u;windIn=44;birdIn=193;
}
void audioFrame(void){
    unsigned music=!!musicOn,fxOn=!!sfxOn;
    unsigned command=eventBox?eventBox:stepBox;
    eventBox=stepBox=0;
    if(!music && oldMusic){
        PORT(0x62)=0;PORT(0x72)=0;bassGate=0;
        if(!life)PORT(0x68)=0;
    }
    if(!fxOn && oldFX){
        PORT(0x78)=0;
        if(life)PORT(0x68)=0;
        life=0;
    }
    oldMusic=music;oldFX=fxOn;
    if(fxOn){
        decay();
        if(command)sound(command>>8,command&15);
        if(windIn)windIn--;
        else{
            breeze=breeze*1664525u+1013904223u;
            if(!inCave){
                if(byWater)noise(1+(flicker++&1),6,0x34+(breeze>>31));
                else noise(1,7,0x66+(breeze>>31));
            }
            windIn=byWater?15+(breeze>>29):120+(breeze>>25);
        }
        if(birdIn)birdIn--;
        else if(!life && !command){
            sound(inCave?DROP:isNight?CRICKET:BIRD,0);
            birdIn=290+(breeze>>23);
        }
    }
    if(music){
        if(bassGate && --bassGate==19)PORT(0x72)=3<<13;
        if(bassGate==1)PORT(0x72)=0;
        if(!untilBeat){scoreTick();untilBeat=18;}
        untilBeat--;
    }
    unsigned voices=(music?5:0)|(fxOn?8:0)|((life?fxOn:music)?2:0);
    PORT(0x80)=0x77|(voices*0x1100);
}
