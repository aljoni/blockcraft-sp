#define main suiteMain
#include "suite.c"
#undef main
static void hold(int k,int t){run(k,t);run(0,100);}
int main(int argc,char **argv){
    int rec=argc==1;
    (void)argv;
    if(rec){
        film=fdopen(dup(1),"wb");assert(film);
        assert(dup2(2,1)>=0);
        pcm=fopen("build/tour.pcm","wb");assert(pcm);
    }
    memset(ram,255,sizeof ram);
    opening();run(0,105);mark("welcome");
    begin(A);run(0,65);mark("outlook");
    hold(LEFT,15);mark("west");
    hold(RIGHT,15);
    hold(R|DOWN,42);mark("dig");
    tap(A);run(0,105);mark("timber");
    tap(B);run(0,105);mark("dug");
    tap(A);run(0,85);
    tap(SELECT);until(3,50);run(0,35);mark("materials");
    tap(RIGHT);run(0,18);tap(RIGHT);run(0,35);tap(A);until(5,35);
    run(0,75);tap(A);run(0,148);mark("beacon");
    hold(R|UP,36);mark("camp");
    menu(2);run(0,28);mark("pause");
    tap(A);until(4,30);run(0,135);mark("guide");tap(B);until(2,45);run(0,12);
    tap(UP);tap(A);run(0,100);mark("archive");tap(B);tap(B);run(0,85);
    hold(LEFT,12);hold(R|RIGHT,89);mark("deck");
    hold(UP,142);mark("bridge");
    hold(RIGHT,59);mark("east");
    hold(LEFT,59);run(UP,30);run(UP|L,10);hold(UP,74);mark("crossing");
    hold(LEFT,52);mark("hill");
    menu(9);tap(A);until(5,400);run(0,140);mark("return");
    menu(4);
    for(int i=0;i<2;i++){tap(RIGHT);run(0,14);}
    tap(B);run(0,140);mark("evening");
    camera();run(0,60);
    for(int i=0;i<170&&probe(33)<12*256+400+3*256;i++)run(UP|L,1);
    for(int i=0;i<170&&probe(32)<262272+510;i++)run(RIGHT|R,1);
    run(0,130);mark("compose");
    printf("Photo phase %d\n",probe(35));
    if(rec){
        tap(A);until(8,45);run(0,550);mark("progress");
        until(9,2400);run(0,220);mark("afterglow");
        printf("Frames %d audio changes %u\n",frame,changes);
        fclose(pcm);fclose(film);pcm=film=0;
    }
    stack();closeCore();
    return 0;
}
