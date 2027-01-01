// Cinema 0.4 • OSC4, an independent 1 MiB reel after the stock ROM bank.
#include "game.h"
#include "modmenu.h"
#include "vm.h"
#include "tracer.h"
#include "cinema.h"

extern volatile u32 *replayScratch(void);
extern int develop(Optics);
extern Scripts *stageScripts(void);
extern int stageLoad(const u8 *);
extern void stageEnable(unsigned);
extern void stageStop(void);
extern unsigned lastKey;
typedef struct {
    int16_t x,y,z,pitch;
    u16 yaw,tick;
    u8 focus,iris,focal,ev;
} Pose;
typedef struct {u16 input,day;} Cue;
typedef struct {u32 first; char title[20];} Shot;
typedef struct {
    u32 magic,length,sum,count,ticks,seed,rate,den,shots,checked;
    char title[24];
    Shot slate[40];
} Header;
_Static_assert(sizeof(Header)==1024 && sizeof(Pose)==16 && sizeof(Cue)==4,"reel layout");
static const Header *const reel=(const Header*)0x08100000;
static const Pose *const frames=(const Pose*)0x08100400;
static const u32 *const proofs=(const u32*)0x081d0000;
static const char *const quality[]={"PREVIEW","DRAFT","FILM","ULTRA","EXPERIMENT+","DEPTH","NORMALS","GAMEPLAY"};
static const int spp[]={0,1,1,4,128,1,1,0};
static const int q[]={0,0,1,2,5,1,1,0};
static unsigned at,mode,tick,digit,previous,dirtyEdits,editSum;
static u32 hash[5];
#define FNV 2166136261u
static inline u32 fold(u32 h,u32 v){return (h^v)*16777619u;}
static unsigned sum32(const u32 *p,unsigned n){
    unsigned v=FNV;
    while(n--)v=fold(v,*p++);
    return v;
}
static int labelOK(const char *s,int n){
    for(int i=0;i<n;i++){
        if(!s[i])return i>0;
        if(s[i]<32||s[i]>90)return 0;
    }
    return 0;
}
static const Cue *inputs;
static const u32 *reference;
static unsigned shot(void){
    unsigned i=0;
    while(i+1<reel->shots&&reel->slate[i+1].first<=at)i++;
    return i;
}
static int valid(void){
    if(reel->magic!=0x3443534f || !reel->count || reel->count>32000 ||
       !reel->ticks || reel->ticks>32000 || reel->checked>1 ||
       !reel->rate || !reel->den || !reel->shots || reel->shots>40 ||
       reel->length!=1024+16*reel->count+24*reel->ticks || reel->length>0xd0000 ||
       !labelOK(reel->title,24)|| reel->slate[0].first)return 0;
    if(sum32((const u32*)0x0810000c,(reel->length-12)/4)!=reel->sum)return 0;
    for(unsigned i=0;i<reel->shots;i++){
        const Shot *s=&reel->slate[i];
        if(s->first>=reel->count||(i&&s->first<=s[-1].first)||!labelOK(s->title,20))return 0;
    }
    inputs=(const Cue*)(frames+reel->count);
    reference=(const u32*)(inputs+reel->ticks);
    unsigned last=0;
    for(unsigned i=0;i<reel->count;i++){
        const Pose *p=frames+i;
        if(!p->tick||p->tick>reel->ticks||p->tick<last||p->yaw>=1024||
           p->pitch< -128||p->pitch>128||p->x< -5120||p->x>5120||p->z< -5120||p->z>5120||
           p->y<256||p->y>8192||p->focus<2||p->focus>30||p->iris>4||p->focal<100||
           p->focal>240||p->ev>6)return 0;
        last=p->tick;
    }
    for(unsigned i=0;i<reel->ticks;i++)if(inputs[i].input&~0xff3u)return 0;
    return stageLoad((const u8*)0x081e0000);
}
static void reboot(void){
    saveLock();saveBind(0,0);terrainSet(NULL);worldStage(1);
    fresh(reel->seed);game.music=game.sfx=0;
    game.x=1030*256+128;
    game.z=1029*256+128;game.y=10*256;game.yaw=0;game.pitch=-6;
    stageLoad((const u8*)0x081e0000);
    worldInit(game.seed,1030,1037);locate();
    meter[84]=meter[85]=meter[86]=0;tick=previous=notice=0;dirtyEdits=1;
    meter[69]=meter[70]=meter[73]=meter[74]=0;
    meter[71]=(uintptr_t)replayScratch();
}
// Canonical little-endian word stream. No C addresses, padding, stale queue
// entries or host clock. Recompute the edit digest only after a real request.
static u32 serial[224];
static void checksum(void){
    u32 *dest=serial;
    Scripts *s=stageScripts();
    u32 h=FNV;
#define W(x) do{*dest=(u32)(x);h=fold(h,*dest++);}while(0)
    W(4);W(1);W(tick);W(previous);W(game.seed);W(game.day);W(game.x);W(game.y);W(game.z);
    W(game.yaw);W(game.pitch);W(game.selected);W(vy);W(grounded);W(wet);
    hash[0]=h;
    if(dirtyEdits){editSum=fold(sum32(game.edits,game.count),game.count);dirtyEdits=0;}
    hash[1]=editSum;
    h=FNV;W(s->active);W(s->cursor);W(s->wet);W(s->seed);W(s->refused);W(s->cooldown);W(s->pending);
    for(unsigned j=0;j<s->pending;j++){W(s->edits[j]);W(s->owner[j]);}
    hash[2]=h;
    for(unsigned i=0;i<2;i++){
        VM *v=s->vm+i;
        h=FNV;
        W(((const u32*)(0x081e0000u+i*65536))[31]); // identity/version/payload CRC
        W(v->ticks);W(v->random);W(v->effects);W(v->fault);W(v->dropped);
        for(unsigned j=0;j<16;j++){W(v->state[j]);}
        for(unsigned j=0;j<8;j++){W(v->due[j]|(u32)v->period[j]<<16);}
        W(v->pending);
        for(unsigned j=0;j<v->pending;j++){
            unsigned k=(v->head+j)&7;
            W(v->queue[k].function|(v->queue[k].block<<8));W(v->keys[k]);
        }
        hash[3+i]=h;
    }
    meter[80]=(uintptr_t)serial;meter[81]=dest-serial;
    meter[82]=(uintptr_t)game.edits;
    meter[83]=s->refused;
#undef W
}
static void simulate(int k,unsigned day){
    int edge=k&~previous;previous=k;
    game.day=(day-4)&65535;
    stepPlayer(k,edge);
    if(liveScripts&&scriptsStep())dirtyEdits=1;
    if(edge&(B|A)){
        int build=!(edge&B);
        if(interact(!build&&(k&R)?2:build)){
            dirtyEdits=1;
            if(liveScripts)scriptsEdit(build,lastMaterial);
        }
    }
    ++tick;checksum();
}
static int advance(unsigned target){
    if(target<tick)reboot();
    while(tick<target){
        Cue c=inputs[tick];
        if(c.input&1024)stageEnable(0);
        if(c.input&2048)stageEnable(1);
        simulate(c.input&1023,c.day);
        // A production reel stays inside the fixed, fully resident valley.
        if((game.x>>8)<1014||(game.x>>8)>1050||(game.z>>8)<1021||(game.z>>8)>1053){
            meter[73]=6;return 0;
        }
        for(unsigned i=0;i<5;i++){
            replayScratch()[((tick-1)&127)*5+i]=hash[i];
            if(reel->checked && hash[i]!=reference[5*(tick-1)+i]){
                meter[73]=i+1;meter[74]=tick;return 0;
            }
        }
        meter[69]=tick;
        if(!reel->checked) {
            // In scout mode audit every camera centre, even when skipping output.
            while(meter[84]<reel->count && frames[meter[84]].tick<=tick){
                const Pose *a=frames+meter[84];
                int material=worldGet(1030+(a->x>>8),a->y>>8,1040+(a->z>>8));
                if(material && material!=WATER){meter[85]=meter[84]+1;meter[86]++;}
                meter[84]++;
            }
        }
        if(!(tick&31)&&(keys()>>(16)&B))return -1;
    }
    meter[70]=sum32(hash,5);
    meter[18]=game.count;
    return 1;
}
static void hex(char *s,u32 h){
    for(int i=0;i<8;i++)s[i]="0123456789ABCDEF"[(h>>((7-i)*4))&15];
    s[8]=0;
}
static unsigned expected(void){
    if(proofs[0]>8190 || sum32(proofs+2,proofs[0]*2)!=proofs[1])return 0;
    for(unsigned i=0;i<proofs[0];i++)if(proofs[2+i*2]==(at|(mode<<16)))return proofs[3+i*2];
    return 0;
}
static int picture(void){
    const Pose *p=frames+at;
    Camera c={1030*256+p->x,p->y,1040*256+p->z,p->yaw,p->pitch,game.day>>9,1,38,tick};
    unsigned solid=worldGet(c.x>>8,c.eye>>8,c.z>>8);
    meter[79]=solid;
    if(solid && solid!=WATER){meter[73]=7;meter[74]=tick;return 0;}
    unsigned began=meter[1];
    hudOff();
    if(!spp[mode]){
        if(mode==7){c.step=3;c.range=26;}
        setup(c);render(0,240/c.step,0);worldFlip(c.step,c.phase);
        meter[27]=meter[1]-began;
    }else{
        Optics lens={c,p->focal,p->focus,p->iris,p->ev-3,q[mode],
            mode==5?PLATE_FALSE:mode==6?PLATE_NORMAL:0,0};
        if(!develop(lens))return -1;
    }
    u32 h=FNV;
    if(spp[mode]){
        volatile const u16 *image=(volatile const u16*)0x6000000;
        for(int i=0;i<38400;i++)h=fold(h,image[i]);
    }else{
        volatile const u16 *src=(volatile const u16*)((uintptr_t)page^0xa000);
        volatile const u16 *pal=(volatile const u16*)0x5000000;
        for(int y=0;y<160;y++)for(int x=0;x<240;x++){
            int a=mode==7?(y*85+42)/256:y,b=mode==7?(x*85+42)/256:x;
            h=fold(h,pal[(src[120*a+b/2]>>((b&1)*8))&255]);
        }
    }
    meter[75]=h;meter[76]=expected();
    u32 saved=meter[70];dirtyEdits=1;checksum();
    if(saved!=sum32(hash,5)){meter[73]=8;return 0;}
    return 1;
}
static void panel(void){
    hudOff();
    if((IO16(0)&7)==3){waitBlank();IO16(0)=128;page=(volatile u16*)0x0600a000;}
    rect(0,0,240,160,1);
    rect(0,0,240,20,2);span(0,20,240,13);
    text(9,7,12,"OPENSP / CINEMA");text(184,7,10,"04   REC");
    text(10,30,11,reel->title);
    unsigned j=shot();
    number(10,44,13,j+1,0," /");text(42,44,10,reel->slate[j].title);
    rect(8,59,224,43,2);
    text(14,65,7,"FRAME");
    char s[6];
    for(int i=0,n=at;i<5;i++,n/=10)s[4-i]='0'+n%10;
    s[5]=0;word(58,64,s,2,11);span(58+12*(4-digit),79,10,12);
    text(142,65,12,quality[mode]);
    text(14,88,10,"240 X 160");
    if(spp[mode])number(142,88,7,spp[mode],0," SPP");
    else text(142,88,7,"MODE 4");
    span(9,108,222,4);span(9,108,222*(at+1)/reel->count,12);
    text(10,116,10,"<> FRAME   UP/DOWN DIGIT   START CUT");
    text(10,129,7,"L/R QUALITY   SELECT NEXT DIGIT");
    text(10,144,12,"A EXPOSE  B BACK  START AFTER TO PLAY");
    flip(1,0);
    meter[72]=at;meter[77]=mode;meter[78]=digit;meter[4]=12;
}
static void failure(void){
    hudOff();rect(0,0,240,160,1);
    text(10,47,14,"REEL CHECK FAILED");
    number(10,66,10,meter[73],0," / FIELD");number(10,80,11,meter[74],0," / TICK");
    text(10,111,12,"B  TITLE");flip(1,0);meter[4]=15;
    do{waitBlank();}while(!(keys()>>16&B));
}
static void receipt(void){
    char s[9];hudBegin();hudBox(1,1,238,29,1);
    hudText(5,4,12,"FRAME");hudNumber(40,4,11,at);
    hudText(83,4,7,reel->checked?"STATE OK":"SCOUT");hex(s,meter[70]);hudText(146,4,10,s);
    hudText(5,16,7,"RGB");hex(s,meter[75]);hudText(28,16,11,s);
    hudText(82,16,12,!meter[76]?"NO PRINT":meter[75]==meter[76]?"MATCH":"DIFF");
    if(meter[76]){hex(s,meter[76]);hudText(122,16,10,s);}
    hudNumber(180,16,7,meter[27]*100/5973);hudText(214,16,7,"S");
    waitBlank();commitHud();
}
// A bounded live take starts at any verified exposure. Hardware VBlanks
// feed input, not draw completion. Playback ignores the live key history.
// 720 hashes fit beyond the replay ring in the idle photo scratchpad.
static u16 take[720];
static int audition(void){
    volatile u32 *checks=replayScratch()+640;
    hudOff();keys();
    unsigned len=720;
    for(int pass=0;pass<2;pass++){
        if(pass){
            reboot();keys();
            if(advance(frames[at].tick)!=1)return 0;
        }
        meter[4]=16+pass;
        unsigned last=meter[1],i=0;
        while(i<len){
            unsigned until=pass?i+8:meter[1]-last+i;
            if(until>i+255){meter[73]=11;return 0;}
            if(until==i){waitBlank();continue;}
            while(i<until && i<len){
                if(!pass){
                    unsigned k=heldHistory[++last&255];
                    if((k&SELECT)&&i>=12){len=i;break;}
                    take[i]=k&0x3f3;
                }
                simulate(take[i],game.day+4);
                worldStream(game.x>>8,game.z>>8);
                unsigned h=sum32(hash,5);
                if(pass && checks[i]!=h){meter[73]=10;meter[74]=tick;return 0;}
                checks[i++]=h;
            }
            Camera cam=view(3);setup(cam);render(0,80,0);
            hudBegin();hudBox(5,5,129,14,1);
            hudText(10,8,pass?12:14,pass?"REPLAY":"REC");
            hudNumber(56,8,11,i);hudText(82,8,7,pass?"CHECK":"SELECT");
            hudApply(12);worldFlip(3,cam.phase);
        }
    }
    hudOff();rect(0,0,240,160,1);text(10,28,12,"LIVE TAKE / VERIFIED");
    number(10,60,11,len,0," TICKS MATCH");text(10,118,7,"B RETURN");
    flip(1,0);keys();meter[4]=18;meter[74]=len;
    do{waitBlank();}while(!(keys()>>16&B));
    reboot();return 1;
}
int theatre(void){
    musicOn=sfxOn=0;
    if(!valid()){meter[73]=9;failure();stageStop();return 0;}
    reboot();at=digit=mode=0;keys();
    for(;;){
        panel();
        unsigned k;
        do{waitBlank();k=keys()>>16;}while(!k);
        if(k&B)break;
        if(k&SELECT)digit=(digit+1)%5;
        if(k&START)at=reel->slate[(shot()+1)%reel->shots].first;
        if(k&(L|R))mode=(mode+((k&L)?7:1))%8;
        if(k&(UP|DOWN|LEFT|RIGHT)){
            unsigned d=(k&(UP|DOWN))?((const unsigned[]){1,10,100,1000,10000})[digit]:1;
            at=(at+((k&(DOWN|LEFT))?reel->count-d%reel->count:d))%reel->count;
        }
        if(!(k&A))continue;
        rect(8,113,224,46,1);text(12,123,12,"RECONSTRUCTING / B CANCEL");
        number(12,138,10,frames[at].tick,0," TICKS");flip(1,0);
        meter[4]=13;
        int result=advance(frames[at].tick);
        if(result>0)result=picture();
        if(result==0){failure();break;}
        if(result>0){
            meter[4]=14;int info=0;
            for(;;){
                waitBlank();unsigned pressed=keys();k=pressed>>16;
                if((k&START)&&(pressed&L)){if(!audition()){failure();stageStop();worldStage(0);return 0;}break;}
                if(k&SELECT){info^=1;if(info)receipt();else hudOff();}
                if(k&START){
                    hudOff();stageStop();worldStream(game.x>>8,game.z>>8);
                    keys();return 1;
                }
                if(k&(A|B))break;
            }
        }
        hudOff();keys();
    }
    stageStop();terrainSet(NULL);worldStage(0);return 0;
}
