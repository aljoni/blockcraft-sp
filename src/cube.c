#include "paint.h"
#include "world.h"
u8 vox[16384][12],top[16384];
void audioFrame(void){}
void openSP(void){
    videoInit();int a=0,m=1;
    int cell=64*128+64;
    for(;;){
        unsigned held=keys(),tap=held>>16;
        if(tap&A)m=m%15+1;
        top[cell]=4;vox[cell][2]=m;
        Camera view={64*256+128-(SIN(a)*535>>12),5*256+48,64*256+128-(COS(a)*535>>12),a,-45,25,1,6,0};
        setup(view);render(0,240,0);
        rect(0,0,240,14,1);text(7,4,12,"OPENSP   /   01     FIRST LIGHT");
        rect(0,146,240,14,1);text(7,150,11,"LEFT RIGHT   ORBIT       A   MATERIAL");
        flip(1,25);
        a=(a+((held&LEFT)?-16:(held&RIGHT)?16:3))&1023;
    }
}
