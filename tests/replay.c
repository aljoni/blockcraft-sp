// Replay an archived button log without regenerating it or writing a save.
#include "core.h"
int main(int argc,char **argv) {
    if(argc!=3){fprintf(stderr,"usage: replay rom.gba events\n");return 2;}
    FILE *events=fopen(argv[2],"r");
    if(!events)return 2;
    memset(ram,255,sizeof ram);
    boot(argv[1]);
    int keys,n;
    while(fscanf(events,"%d%d",&keys,&n)==2){
        if((unsigned)keys>=1024 || n<1 || n>5000 || frame+n>100000)return 2;
        run(keys,n);
    }
    if(!feof(events))return 2;
    fclose(events);
    printf("%d scans, %u script commits, %u edits, %u save result\n",frame,probe(58),probe(18),probe(15));
    int ok=probe(58)==13 && probe(18)==14 && probe(15)==1 && !probe(54);
    closeCore();
    return !ok;
}
