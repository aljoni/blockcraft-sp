#include "core.h"
int main(int argc,char **argv){
    memset(ram,255,sizeof ram);
    boot(argv[1]);
    for(int i=2;i<argc;i++){
        int k,n;
        if(sscanf(argv[i],"%i:%d",&k,&n)==2)run(k,n);
        else if(!strcmp(argv[i],"movie")){
            film=fopen("build/game.raw","wb");pcm=fopen("build/game.pcm","wb");
        }else {
            snap(argv[i]);printf("%5d %-12s",frame,argv[i]);
            for(int j=0;j<26;j++)printf(" %u",probe(j));
            puts("");fflush(stdout);
        }
    }
    g->deinit(g);
}
