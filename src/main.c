#include "game.h"
#include "modmenu.h"
#ifndef BASE_GAME
#include "camera.h"
#include "cinema.h"
#endif
static int demo,status,stats,clean,seed,dirty;
static u32 messageEnd,last;
static const char *materials[]={"AIR","GRASS","LOAM","STONE","SAND","WATER","CEDAR","LEAVES",
    "PLANKS","BRICK","SNOW","LANTERN","BLOOM","CLAY","PINE","BASALT"};
static const int choices[]={PLANK,WOOD,LAMP,BRICK,STONE,COBBLE,CLAY,SAND,GRASS,DIRT,LEAVES,PINE,FLOWER,SNOW,WATER};
static void band(int x,int y,int w,int h,int bg){
    rect(x+2,y+2,w,h,1);rect(x,y,w,h,bg);span(x,y,w,6);
}
static void clear(void){hudOff();rect(0,0,240,160,1);}
static void logo(int y){
    word(70,y+2,"OPENSP",3,1);word(70,y,"OPENSP",3,10);
    word(142,y,"SP",3,12);
    for(int j=0;j<10;j++){
        span(49, y+6+j, 8,13);span(57,y+6+j,8,4);
        if(j<6)span(49,y+j,16,12);
    }
}
void worldProgress(int n){
    clear();logo(52);text(66,84,7,"GROWING THE VALLEY");
    rect(57,101,126,3,3);rect(57,101,n*126/256,3,12);
    flip(1,0);
}
static void loadMap(void){
    unsigned t=cycles();worldInit(game.seed,game.x>>8,game.z>>8);
    locate();meter[3]=cycles()-t;
}
static void title(void){
    audioInit();musicOn=sfxOn=0;videoInit();worldProgress(0);
    discoverMods();
    status=saveLoad();
    if(status>0&&!bindSavedLand()){status=-2;saveLock();saveBind(0,0);}
    meter[13]=status;
    if(status<=0)fresh(4217);
    seed=game.seed;musicOn=game.music;sfxOn=game.sfx;loadMap();
    int update=1;
    for(;;){
        if(update){
            Camera c=view(1);c.phase=55;c.pitch=-10;
            setup(c);render(0,240,0);
            rect(0,0,240,37,1);logo(8);
            span(0,36,240,12);
            if(*(volatile u32*)0x08100000==0x3443534f){rect(65,39,110,12,1);text(74,42,12,"SELECT / CINEMA");}
            rect(0,126,240,34,1);span(0,126,240,6);
            text(8,133,12,status>0?"A  CONTINUE":status<0?"A  DEMO ONLY":"A  EXPLORE");
            text(125,133,10,"START  VOLATILE");
            if(status==0){
                text(8,147,7,"< SEED");number(51,147,11,seed,0," >");
                text(125,147,7,"R  CONTROLS");
            }else text(8,147,7,status==-2?"TERRAIN MISSING / NO WRITES":status<0?"SAVE PROTECTED / NO WRITES":status==2?"BACKUP RECOVERED":"R  CONTROLS");
            flip(1,c.phase);update=0;keys();
            meter[4]=1;
        }
        waitBlank();
        unsigned k=keys()>>16;
        if(k&SELECT){
            musicOn=sfxOn=0;
            if(theatre()){demo=1;saveLock();seed=game.seed;break;}
            status=saveLoad();
            if(status>0&&!bindSavedLand()){status=-2;saveLock();saveBind(0,0);}
            if(status<=0)fresh(4217);
            seed=game.seed;musicOn=game.music;sfxOn=game.sfx;loadMap();update=1;continue;
        }
        if(k&(START|A)){
            demo=status<0||!!(k&START);
            if(demo)saveLock();
            if(status==0&&seed!=(int)game.seed){fresh(seed);loadMap();}
            break;
        }
        if((k&R)){extern void guide(void);guide();update=1;}
        if(!status&&(k&(LEFT|RIGHT))){seed=(seed+(k&RIGHT?1:9999))%10000;update=1;}
    }
    meter[14]=demo;keys();
}
static void header(const char *a,const char *b){
    clear();rect(0,0,240,21,2);text(8,7,12,a);text(172,7,10,b);
    span(0,20,240,13);
}
static int command(void){
    waitBlank();return keys()>>16;
}
void guide(void){
    meter[4]=4;
    header("FIELD GUIDE","OPENSP");
    const char *key[]={"UP / DOWN","LEFT / RIGHT","R + UP/DOWN","R + LEFT/RIGHT","L","B / A","SELECT","START"};
    const char *what[]={"WALK / BACK UP","TURN","LOOK UP / DOWN","SIDESTEP","JUMP / HOLD TO SWIM","DIG / BUILD","MATERIALS","PAUSE + SAVE"};
    for(int i=0;i<8;i++){
        if(!(i&1))rect(6,25+i*14,228,13,2);
        text(11,28+i*14,10,key[i]);text(108,28+i*14,11,what[i]);
    }
    text(9,146,7,"B  BACK           R + B  SCOOP WATER");
    flip(1,0);while(!(command()&(B|START|A))){}
}
static void inventory(void){
    int n=0;
    for(int i=0;i<15;i++)if(game.selected==(unsigned)choices[i])n=i;
    meter[4]=3;
    for(;;){
        header("MATERIALS","INFINITE");
        for(int i=0;i<15;i++){
            int x=16+i%5*43,y=26+i/5*32;
            band(x,y,35,29,i==n?12:2);
            texture(choices[i],x+7,y+4,21);
            span(x+7,y+25,21,3);
        }
        text(10,127,12,materials[choices[n]]);
        number(143,127,7,game.count,0,landKey[0]?" / 4071":" / 4080");
        text(10,146,11,"A  EQUIP              B  BACK");
        worldFlip(1,24);
        int k;do{k=command();}while(!k);
        if(k&(B|START))return;
        if(k&(A|SELECT)){game.selected=choices[n];fx(SWAP,0);return;}
        n=(n+15+!!(k&RIGHT)-!!(k&LEFT)+5*(!!(k&DOWN)-!!(k&UP)))%15;
        fx(SWAP,0);
    }
}
static void saveMenu(void){
    header("WORLD ARCHIVE","OPENSP");
    text(11,64,10,demo?"DEMO / NO CARTRIDGE WRITES":"SAVING / KEEP POWER ON");
    flip(1,0);
    if(!demo){
        game.music=musicOn;game.sfx=sfxOn;
        int ok=saveWrite();meter[15]=ok?1:2;
        if(!ok){demo=1;meter[14]=1;}
        header("WORLD ARCHIVE","OPENSP");
        text(11,64,ok?12:14,ok?"SAVED / READ BACK VERIFIED":"WRITE FAILED / RAM ONLY");
        if(ok)fx(SAVE,0);
        number(11,84,10,game.count,0," CHANGES");
        text(11,112,7,"A OR B   BACK");
        flip(1,0);
    }
    keys();while(!(command()&(B|A|START))){}
}
static void pauseMenu(void){
    int n=0;
    for(;;){
        meter[4]=2;
        header("RIDGE CAMP",demo?"DEMO":"FIELD KIT");
        const char *rows[]={"RESUME","SAVE WORLD","CONTROLS","CAMERA","TIME","MUSIC","SOUND FX","METERS","HIDE HUD","TO LOOKOUT","MODS"};
        for(int j=0;j<11;j++){
            int y=25+j*11;
            if(j==n)rect(8,y-2,224,11,3);
            text(12,y,j==n?12:7,j==n?">":" ");text(24,y,j==n?11:10,rows[j]);
            if(j==10)text(140,y,12,modsStatus());
            if(j==1&&demo)text(140,y,14,"RAM ONLY");
#ifdef BASE_GAME
            if(j==3)text(140,y,7,"PLANNED");
#endif
            if(j==4)number(140,y,12,(game.day*24/65536+6)%24,0," H  < >");
            if(j>=5&&j<=8)text(140,y,12,(j==5?musicOn:j==6?sfxOn:j==7?stats:clean)?"ON":"OFF");
        }
        text(11,150,7,"A  CHOOSE              B  RETURN");
        flip(1,0);
        int k;do{k=command();}while(!k);
        if(k&(B|START))return;
        if(k&(UP|DOWN))n=(n+(k&UP?10:1))%11;
        else if(k&(A|LEFT|RIGHT)){
            if(n<=3||n>=9){if(!(k&A))continue;}
            if(n==0)return;
            if(n==1)saveMenu();
            if(n==2)guide();
#ifndef BASE_GAME
            if(n==3){photography(view(1));return;}
#endif
            if(n==4)game.day=(game.day+((k&LEFT)?-4096:4096))&65535;
            if(n==5)musicOn^=1;
            if(n==6)sfxOn^=1;
            if(n==7)stats^=1;
            if(n==8)clean^=1;
            if(n==9){home();loadMap();scriptsReset();return;}
            if(n==10){
                int reset=modMenu();
                if(reset){
                    if(reset==2)demo=meter[14]=1;
                    worldStage(0);fresh(game.seed);loadMap();scriptsReset();return;
                }
            }
        }
        fx(SWAP,0);
    }
}
static void overlay(void){
    // A reticle colour or legend change is the only reason to rebuild OBJ tiles.
    static int old=-1;
    int cross=clean?0:pick(view(1)).m?12:11;
    int key=cross*512+game.selected*16+notice;
    if(!stats&&old==key&&(IO16(0)&0x1000))return;
    old=stats?-1:key;
    if(clean&&!notice){hudOff();return;}
    hudBegin();
    if(!clean){
        hudBox(4,16,64,13,1);hudBox(4,16,3,13,12);
        hudText(11,19,11,materials[game.selected]);
        if(demo){hudBox(174,16,62,13,1);hudText(179,19,9,"DEMO ONLY");}
    }
    if(stats){
        hudBox(4,1,232,13,1);
        hudText(9,4,12,"X");hudNumber(18,4,11,game.x>>8);
        hudText(48,4,12,"Y");hudNumber(57,4,11,game.y>>8);
        hudText(78,4,12,"Z");hudNumber(87,4,11,game.z>>8);
        hudText(117,4,12,"DRAW");hudNumber(147,4,11,meter[6]/1000);hudText(179,4,10,"K CYCLES");
    }
    if(notice){
        hudBox(71,16,101,13,1);
        hudText(76,19,10,notice==1?"OUT OF REACH":notice==2?"BLOCKED":notice==3?"JOURNAL FULL":notice==4?"PLACED":"REMOVED");
    }
    hudApply(cross);
}
static void play(void){
    int refine=0,col=0;
    unsigned started=0,settle=0,rendered=0,work=0;
    dirty=1;meter[4]=5;last=meter[1];
    for(;;){
        u32 start=cycles(),now=meter[1],input=keys(),press=input>>16;
        if(press&(START|SELECT)){
            if(press&START)pauseMenu();else inventory();
            meter[4]=5;last=meter[1];keys();dirty=1;notice=0;continue;
        }
        unsigned old=last;
        while(last!=now){
            last++;int k=heldHistory[last&255];
            if(stepPlayer(k,last==old+1?press:0))dirty=1;
            if(liveScripts&&scriptsStep())dirty=1;
        }
        if(notice&&(int)(now-messageEnd)>=0){notice=0;dirty=1;}
        if(press&(B|A)){
            int build=!(press&B);notice=0;
            if(interact(!build&&(input&R)?2:build)){
                notice=build?4:5;
                if(liveScripts)scriptsEdit(build,lastMaterial);
            }
            dirty=1;messageEnd=now+60;
        }
        meter[7]=cycles()-start;
        start=cycles();int chunks=worldStream(game.x>>8,game.z>>8);
        if(chunks){meter[8]+=chunks;meter[9]=cycles()-start;}
        meter[10]=game.x;meter[11]=game.y;meter[12]=game.z;meter[16]=game.yaw;meter[17]=game.pitch;
        meter[18]=game.count;meter[19]=game.selected;meter[20]=game.day;
        if(dirty){
            refine=0;col=0;dirty=0;
            start=cycles();Camera cam=view(3);setup(cam);render(0,80,0);
            meter[6]=cycles()-start;overlay();meter[38]=cycles()-start-meter[6];worldFlip(3,cam.phase);
            meter[5]++;meter[21]=3;settle=meter[1];continue;
        }
        if(pendingPalette)refreshEffects();
        if(!refine&&now-settle>5){refine=2;col=0;started=settle;}
        if(refine==1||refine==2){
            start=cycles();
            if(col==0){setup(view(refine));work=0;}
            int next=col+(refine==1?8:10);
            render(col,next,0);col=next;
            work+=cycles()-start;
            if(col*refine>=240){
                meter[6]=work;overlay();worldFlip(refine,game.day>>9);meter[21]=refine;
                col=0;
                if(refine==1){
                    meter[22]++;meter[23]=meter[1]-started;rendered=meter[1];refine=4;
                }else refine=1;
            }
        }else if(refine==4&&now-rendered>27){refine=1;started=now;}
        else waitBlank();
    }
}
void openSP(void){title();play();}
