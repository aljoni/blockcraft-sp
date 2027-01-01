/* Non-imaging test. The cartridge contains input rays only.
 * The host collects distance, three normal components and elapsed ticks.
 * The ring buffer never holds source pixels, colours or expected answers. */
#define RECORDS 8192
#define MAGIC 0x53505242u
#ifdef __arm__
#include "lab.h"
typedef struct {V origin,direction;int limit;V centre,axis;int major,minor,ring;} Request;
extern const Request requests[];
extern const unsigned count;
volatile uint32_t meter[32];
static volatile int records[RECORDS][5];
#define CLOCK(i) (*(volatile uint16_t*)(0x4000100+2*(i)))
static inline unsigned cycles(void){
    unsigned h=CLOCK(2),lo=CLOCK(0);
    if(h!=CLOCK(2)){h=CLOCK(2);lo=CLOCK(0);}
    return (h<<16)+lo;
}
static HOT void runBatch(void){
    for(unsigned i=0;i<count;i++){
        Request q=requests[i];
        V n={0};
        unsigned start=cycles();
        int t=q.ring?torus(q.origin,q.direction,q.limit,&n,q.centre,q.axis,q.major,q.minor)
                    :sphere(q.origin,q.direction,q.limit,&n,q.centre,q.minor);
        unsigned elapsed=cycles()-start;
        volatile int *r=records[i&(RECORDS-1)];
        r[0]=t;r[1]=n.x;r[2]=n.y;r[3]=n.z;r[4]=elapsed;
        meter[1]=i+1;
    }
}
void openSP(void){
    CLOCK(0)=0;CLOCK(2)=0;CLOCK(3)=0x84;CLOCK(1)=0x80;
    meter[2]=(unsigned)records;
    meter[0]=MAGIC;
    runBatch();
    while(1)__asm__ volatile("nop");
}
#else
#include "../tests/core.h"
int main(int argc,char **argv){
    if(argc!=3)return 2;
    unsigned count=(unsigned)atoi(argv[2]),done=0;
    withoutFile=2;
    boot(argv[1]);
    g->setAVStream(g,NULL);
    ((struct GBA *)g->board)->video.frameskip=999;
    while(done<count){
        if(++frame>1000+count/4)return 3;
        g->runFrame(g);
        if(probe(0)!=MAGIC)continue;
        unsigned n=probe(1),a=probe(2);
        if(n>count||n<done||n-done>RECORDS)return 4;
        while(done<n){
            unsigned addr=a+(done&(RECORDS-1))*20;
            unsigned rec[5];
            for(int i=0;i<5;i++)rec[i]=g->busRead32(g,addr+4*i);
            if(fwrite(rec,sizeof rec,1,stdout)!=1)return 5;
            done++;
        }
    }
    g->deinit(g);
}
#endif
