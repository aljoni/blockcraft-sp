/* Compare cache columns to independent uncompressed desktop samples. */
#include <assert.h>
#include <stdio.h>
#include "world.h"

static unsigned char pack[41152],raw[65536];
static int edited;
void worldProgress(int chunks){assert(chunks>=16&&chunks<=256);}
void worldOverlay(int x,int z){if(edited&&x==1024&&z==1024)worldPut(1024,23,1024,LAMP);}
static void load(const char *name,unsigned char *out,unsigned n){
    FILE *f=fopen(name,"rb");
    assert(f && fread(out,1,n,f)==n && fgetc(f)==EOF);
    fclose(f);
}
int main(int argc,char **argv){
    assert(argc==3);
    load(argv[1],pack,sizeof pack);
    load(argv[2],raw,sizeof raw);
    unsigned char *p=pack+128;
    unsigned n=sizeof pack-128;
    assert(terrainValid(p,n)&&!terrainValid(NULL,n));
    for(unsigned k=0;k<n;k++)assert(!terrainValid(p,k));
    for(unsigned i=0;i<64;i++){
        if((i>=12&&i<=15)||i==20||i==21)continue;
        int old=p[i];
        p[i]=255;
        assert(!terrainValid(p,n));
        p[i]=old;
    }
    terrainSet(p);
    int a,b,c;
    worldSpawn(4217,&a,&b,&c);
    assert(a==1024&&c==1024&&b==raw[128*257]+1&&b>p[6]+1);
    int trunks=0,air=0,wet=0;
    for(int v=0;v<256;v+=128)for(int u=0;u<256;u+=128){
        worldInit(4217,960+u,960+v);
        for(int j=v;j<v+128;j++)for(int i=u;i<u+128;i++){
            int x=896+i,z=896+j,h=raw[j*256+i],last=0;
            assert(h>=1&&h<=21);
            int expected=(p[18]&&h<p[6]+p[18])?SAND:h>=p[17]?SNOW:h>=p[16]?p[8]:p[7];
            assert(worldGet(x,h,z)==expected);
            assert(worldGet(x,0,z)==p[8]);
            for(int y=1;y<24;y++){
                int m=worldGet(x,y,z);
                if(y>h&&y<=p[6]&&p[9])assert(m==WATER);
                if(m==WATER){wet++;assert(y>h&&y<=p[6]);}
                if(m==WOOD){trunks++;assert(y>h);}
                if(y<h&&!m){air++;assert(y>=3&&y<=6&&y<=h-2);}
                if(m)last=y;
            }
            assert(last==top[((z&127)<<7)|(x&127)]);
            if(!(i&15)&&!(j&15))for(int y=0;y<24;y++)assert(worldGet(x,y,z)==worldBase(x,y,z));
        }
    }
    assert(air&&trunks&&wet);
    printf("%s PASS 65536 heights / 1572864 voxels, spawn (%d,%d,%d), %d trunk, %d cave, %d water voxels\n",
           argv[1],a,b,c,trunks,air,wet);
    edited=1;
    worldInit(4217,a,c);
    for(int x=a;x<=a+160;x++)worldStream(x,c);
    for(int x=a+160;x>=a;x--)worldStream(x,c);
    assert(worldGet(a,23,c)==LAMP&&worldBase(a,23,c)==AIR);
    assert(worldGet(a,b,c)==AIR&&worldGet(a,b+1,c)==AIR);
    edited=0;

    /* Isolate boundaries from foliage and water, check corners and last byte. */
    p[10]=p[9]=0;
    int points[]={0,128,895,896,1024,1151,1152,1537,2047};
    for(int mode=0;mode<3;mode++){
        // The fixture writes through a host alias of the immutable pack.
        // Rebind it like the real cartridge to retire memoised pristine cells.
        p[5]=mode;
        terrainSet(p);
        for(int j=0;j<9;j++)for(int i=0;i<9;i++){
            int x=points[i],z=points[j],u=x-896,v=z-896;
            int outside=u<0||u>255||v<0||v>255;
            if(mode==0){
                u=u<0?0:u>255?255:u;
                v=v<0?0:v>255?255:v;
            }
            int h=outside&&mode==2?1:raw[(v&255)*256+(u&255)];
            assert(worldBase(x,h,z)&&!worldBase(x,h+1,z));
        }
    }
    p[20]=p[21]=255;
    p[n-1]=255;terrainSet(p);
    worldSpawn(4217,&a,&b,&c);
    assert(b==22); /* reserved top code saturated */
    p[n-1]=0;terrainSet(p);
    worldSpawn(4217,&a,&b,&c);
    assert(b==2);
    terrainSet(NULL);
    worldSpawn(4217,&a,&b,&c);
    assert(a==1024&&b==12&&c==1024);
    return 0;
}
