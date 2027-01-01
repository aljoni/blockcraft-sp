// No host writes to emulated memory. All selection and exposure by key input.
// stdin: one frame index per line. stdout: one receipt per completed frame.
#include "core.h"
#include <time.h>
static double clock_s(void){
    struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1e-9*t.tv_nsec;
}
static FILE *trace;
static unsigned last;
static void advance(unsigned key){
    g->setKeys(g,key);g->runFrame(g);frame++;
    if(probe(4)==15){
        fprintf(stderr,"reel failed, group %u at tick %u\n",probe(73),probe(74));exit(3);
    }
    if(trace && probe(4)==13){
        unsigned end=probe(69);
        assert(end>=last&&end-last<128);
        while(last<end){
            unsigned pos=probe(71)+20*(last++%128);
            for(int i=0;i<5;i++){u32 h=g->busRead32(g,pos+i*4);fwrite(&h,4,1,trace);}
        }
    }
    if(frame%256==0)usleep(1000);
}
static void press(unsigned key){advance(key);advance(0);advance(0);}
static void until(unsigned id){
    int limit=frame+(id==14?900000:4000);
    while(probe(4)!=id&&frame<limit)advance(0);
    if(frame>=limit){
        fprintf(stderr,"timeout at %u for %u, frame %u, tick %u\n",probe(4),id,probe(72),probe(69));exit(4);
    }
    advance(0);
}
static unsigned size;
static void selectFrame(unsigned n){
    if(n>=size){fprintf(stderr,"frame out of range\n");exit(5);}
    unsigned d=(size+n-probe(72))%size;
    if(d<=15){while(d--)press(RIGHT);}
    else {
        for(int j=0;j<5 && d;j++,d/=10){
            if(!(d%10))continue;
            for(int k=0;k<5&&probe(78)!=j;k++)press(SELECT);
            for(unsigned i=0;i<d%10;i++)press(UP);
        }
    }
    assert(probe(72)==n);
}
static unsigned stack(unsigned a,unsigned end){
    while(a<end&&g->busRead32(g,a)==0xa15c7349)a+=4;
    return end-a;
}
static void capture(unsigned n,unsigned mode,double began,int start){
    char file[64];snprintf(file,sizeof file,"%05u.rgb555",n);
    FILE *f=fopen(file,"wb");assert(f);
    u32 h=2166136261;
    unsigned io=g->busRead16(g,0x4000000);
    unsigned front=0x6000000+(io&16?0xa000:0);
    for(int y=0;y<160;y++)for(int x=0;x<240;x++){
        u16 rgb;
        if((io&7)==3)rgb=g->busRead16(g,0x6000000+2*(y*240+x));
        else{
            assert((io&7)==4);
            unsigned i=mode==7?((y*85+42)/256)*240+(x*85+42)/256:y*240+x;
            unsigned c=g->busRead8(g,front+i);
            rgb=g->busRead16(g,0x5000000+2*c);
        }
        fwrite(&rgb,2,1,f);h=(h^rgb)*16777619u;
    }
    fclose(f);
    if(h!=probe(75)||(probe(76)&&h!=probe(76))){
        fprintf(stderr,"image mismatch %08x ROM %08x print %08x\n",h,probe(75),probe(76));exit(6);
    }
    snprintf(file,sizeof file,"%05u.state",n);f=fopen(file,"wb");assert(f);
    assert(probe(81)<224&&probe(18)<=4080);
    for(int i=0;i<2;i++){
        unsigned count=probe(i?18:81),addr=probe(80+i*2);fwrite(&count,4,1,f);
        for(unsigned j=0;j<count;j++){u32 w=g->busRead32(g,addr+4*j);fwrite(&w,4,1,f);}
    }
    fclose(f);
    printf("{\"frame\":%u,\"tick\":%u,\"edits\":%u,\"refused\":%u,\"state_id\":%u,\"image_id\":%u,\"print_id\":%u,\"medium\":%u,\"emulated_cycles\":%llu,\"scans\":%d,\"render_seconds\":%.6f,\"stack\":%u,\"irq\":%u,\"collisions\":%u,\"last_collision\":%u}\n",
        n,probe(69),probe(18),probe(83),probe(70),h,probe(76),probe(79),
        280896ull*probe(27),frame-start,clock_s()-began,stack(0x3006800,0x3007e00),stack(0x3007e00,0x3007f98),probe(86),probe(85));
    fflush(stdout);
}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    memset(ram,255,sizeof ram);
    boot(argv[1]);
    if(!getenv("FULL_LCD")&&!getenv("SNAPS")){
        ((struct GBA*)g->board)->video.frameskip=999;
        g->setAVStream(g,NULL);
    }
    size=g->busRead32(g,0x0810000c);
    int mode=atoi(argv[2]);assert(mode>=0&&mode<8);
    if(getenv("TRACE")){trace=fopen("ticks.bin","wb");assert(trace);}
    until(1);press(SELECT);until(12);
    if(getenv("SNAPS"))snap("selector");
    for(int i=0;i<mode;i++)press(R);
    assert(probe(77)==mode);
    unsigned n;
    while(scanf("%u",&n)==1){
        double t=clock_s();int start=frame;
        selectFrame(n);
        press(A);
        if(getenv("CANCEL")){
            until(8);advance(B);until(12);puts("PASS cancelled");break;
        }
        until(14);
        capture(n,mode,t,start);
        if(getenv("TAKE")){
            press(L|START);until(16);
            run(R|DOWN,48);run(A,3);run(0,2);run(B,3);run(UP,79);
            run(RIGHT|L,20);run(SELECT,8);
            until(18);printf("PASS %u sampled inputs, replay identical\n",probe(74));break;
        }
        if(getenv("SNAPS")){
            press(SELECT);run(0,4);snap("receipt");
            press(START);until(5);run(0,120);snap("playback");
            assert(probe(14));break;
        }
        press(B);until(12);
    }
    if(trace)fclose(trace);
    closeCore();
    for(int i=0;i<32768;i++)assert(ram[i]==255);
    return 0;
}
