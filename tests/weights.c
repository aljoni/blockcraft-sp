#define EMBED_SUITE
#include "shelter.c"
#undef EMBED_SUITE
int main(void){
    setbuf(stdout,NULL);
    const char *cases[]={"idle","add","mul","div","get","restore","restore"};
    for(unsigned i=0;i<7;i++){
        memset(ram,255,sizeof ram);
        if(i==6){
            assert(saveLoad()==SAVE_EMPTY);
            game=(GameSave){.seed=4217,.x=1024*256+128,.y=12*256,.z=1024*256+128,.yaw=48,
                .pitch=-21,.day=24*512,.selected=PLANK,.music=1,.sfx=1,.count=4070};
            for(unsigned k=0;k<4070;k++)game.edits[k]=(23u<<22)|k;
            assert(saveWrite());
        }
        char path[64];snprintf(path,sizeof path,"build/%s.gba",cases[i]);rom=path;
        opening();begin(START);assert(probe(45)==1);
        menu(0);tap(UP);tap(A);until(10,150);run(0,6);
        tap(RIGHT);tap(A);
        if(i>=5){until(11,40);tap(START);until(10,40);}
        tap(B);until(2,50);tap(B);until(5,90);run(0,60);
        unsigned t=probe(48),start=probe(51),w=probe(64),acc=probe(59),n=probe(58);
        record(RIGHT,256,cases[i]);run(0,45);
        unsigned dt=probe(48)-t;
        assert(dt>=280 && !probe(54) && !probe(55));
        printf("Workload %s, %u ticks, mean %u, peak %u cycles, charge %u, edits %u cycles %u peak %u refusals %u\n",
               cases[i],dt,(probe(51)-start)/dt,probe(52),(probe(64)-w)/dt,probe(58)-n,probe(59)-acc,probe(65),probe(60));
        if(i>=5)assert(probe(58)-n>=34);
        stack();closeCore();
    }
}
