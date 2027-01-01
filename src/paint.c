// OpenSP. Positive Z forward, positive Y up, Q8 coordinates. A screen
// column shares one XZ grid walk. No floating point and no polygon lists.
#include "paint.h"
#include "world.h"
#include "art.inc"
typedef struct {int x,z,sx,sz,dx,dz,tx,tz,ix,iz;} Walk;
static Camera c HOTDATA;
static int submerged HOTDATA;
static int rowD[160] HOTDATA;
static u8 gradient[160] HOTDATA;
static int horizon HOTDATA, width HOTDATA,height HOTDATA;
static u8 lanes[2][160] HOTDATA;
static int sunlight[4] HOTDATA;
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define ABS(a) ((a)<0?-(a):(a))
static inline int indexAt(int x,int z){return (x&127)|((z&127)<<7);}
static inline int mat(int i,int y){return (vox[i][y>>1]>>((y&1)*4))&15;}
static inline int initial(int pos,int dir,int step){
    unsigned d=dir>0?256-(pos&255):pos&255;
    // d=256, step=2^24 is exactly one more than UINT32_MAX.
    return d==256?step:(int)((d*(unsigned)step)>>8);
}
static inline Walk begin(int offset){
    int si=SIN(c.yaw),co=COS(c.yaw);
    int dx=si+((co*offset)>>12),dz=co-((si*offset)>>12);
    int ix=delta[ABS(dx)],iz=delta[ABS(dz)];
    return (Walk){c.x>>8,c.z>>8,dx<0?-1:1,dz<0?-1:1,dx,dz,
        dx?initial(c.x,dx,ix):1<<26,dz?initial(c.z,dz,iz):1<<26,ix,iz};
}
static inline int tex(int m,int side,int u,int v){
    return grain[m+side*16][(v&15)*16+(u&15)];
}
void texture(int m,int x,int y,int w){
    for(int j=0;j<w;j++)for(int i=0;i<w;i++)
        span(x+i,y+j,1,16+12*m+5+tex(m,0,i*16/w,j*16/w));
}
void setup(Camera cam){
    c=cam;
    submerged=(unsigned)c.eye<6144&&mat(indexAt(c.x>>8,c.z>>8),c.eye>>8)==WATER;
    width=240/c.step;height=(159/c.step)+1;
    horizon=(80+c.pitch)/c.step;
    for(int j=0;j<height;j++){
        rowD[j]=slope[511+horizon-j]/c.step;
        gradient[j]=208+MIN(23,MAX(0,(horizon-j)*c.step*23>>6));
    }
    sunlight[0]=COS(c.phase*8)>0?1:-1;
    sunlight[1]=-sunlight[0];
    sunlight[2]=SIN(c.phase*8)>0?0:-1;
    sunlight[3]=0;
}
// Scalar 3-axis ray, used both as benchmark and accurate reach query.
static FAST Hit cast(Walk w,int dy,int limit,int *color,int throughWater){
    int sy=dy<0?-1:1,y=c.eye>>8;
    int iy=delta[ABS(dy)],ty=dy?initial(c.eye,dy,iy):1<<26;
    int dx=0,dz=0,hy=0,t=0;
    for(;;){
        if(ty<w.tx&&ty<w.tz){t=ty;ty+=iy;y+=sy;hy=-sy;dx=dz=0;}
        else if(w.tx<w.tz){t=w.tx;w.tx+=w.ix;w.x+=w.sx;dx=-w.sx;hy=dz=0;}
        else{t=w.tz;w.tz+=w.iz;w.z+=w.sz;dz=-w.sz;hy=dx=0;}
        if(t>limit*4096||y<0||(y>=24&&sy>0))break;
        if(y>=24)continue;
        int m=mat(indexAt(w.x,w.z),y);
        if(!m||(throughWater&&m==WATER))continue;
        if(color){
            int u=(c.x+((t*w.dx)>>16))>>4,v=(c.z+((t*w.dz)>>16))>>4;
            int h=(c.eye+((t*dy)>>16))>>4;
            *color=16+12*m+(hy?5:dx?3:4)+tex(m,!hy,dx?v:u,hy?v:15-h);
        }
        return (Hit){w.x,y,w.z,dx,hy,dz,m};
    }
    return (Hit){0};
}
Hit pick(Camera cam){setup(cam);return cast(begin(0),c.pitch*4096/144,6,0,1);}
Hit scoop(Camera cam){setup(cam);return cast(begin(0),c.pitch*4096/144,6,0,0);}
static FAST void sky(u8 *line,int i,int end){
    if(end<=0)return;
    int a=(c.yaw+angles[i*c.step])&1023;
    int sa=((c.phase-64)*4+18)&1023;
    int moon=(c.phase>67&&c.phase<125);
    int sunx=(((a-sa+512)&1023)-512);
    int sy=MAX(22,ABS(SIN(c.phase*8))*60/4096);
    int far=8+ridges[0][a],mid=3+ridges[1][a],near=ridges[2][a]/2;
    int wind=(a+(c.clock>>6))&1023;
    int cloud=ridges[2][wind]+ridges[0][wind];
    int drift=((a-(c.clock>>2)+512)&1023)-512;
    int flock=ABS(drift)<20 && c.phase<64;
    for(int j=0;j<end;j++){
        if(line[j])continue;
        int y=(horizon-j)*c.step;
        int col=gradient[j];
        if(y<=near)col=239;
        else if(y<=mid)col=236;
        else if(y<=far)col=233;
        else{
            if(moon&&((a*121+y*29+a*y)&511)==7)col=254;
            if(ABS(sunx)<24&&ABS(y-sy)<24){
                int r=sunx*sunx+(y-sy)*(y-sy);
                if(r<49)col=255;
                else if(r<324)col=253-r/54;
            }
            if(cloud>26&&y>39&&y<33+(cloud>>2)+(cloud-26)/2)
                col=241+MIN(5,(y-40)>>1);
            if(flock){
                int wing=((c.clock>>5)&1)?1:-1;
                for(int k=-1;k<=1;k++){
                    int d=ABS(drift-k*10);
                    if(d<=3&&y==31+3*k+wing*((d+1)>>1))col=2;
                }
            }
        }
        line[j]=submerged?80:col;
    }
}
static FAST void reference(u8 *line,Walk w){
    for(int j=0;j<height;j++){
        int dy=((2*(horizon-j)-1)*c.step*4096)/288;
        if(ABS(dy)<=6144){int col=0;cast(w,dy,c.range,&col,0);if(col)line[j]=submerged?80:col;}
    }
}
static inline int row(int y,int scale){return horizon+(((c.eye-y*256)*scale+8192)>>14);}
// Clip vertical intervals to unfilled rows. A zero pixel means still open.
static inline __attribute__((always_inline)) int column(u8 *line,Walk w,int terrain,int scale){
    int lo=0,hi=height,face=0,d=0;
    int first=1;
    int enter=inv[0]/scale;
    int open=0;
    for(;d<c.range*256;){
        int i=indexAt(w.x,w.z),h=top[i];
        int next=MIN(w.tx,w.tz)>>4;
        int leave=inv[MIN(next,12288)];
        if(scale==2)leave>>=1;else if(scale==3)leave/=3;
        int rt=row(h+1,leave);
        if(rt<hi||c.eye<(h+1)*256){
            int edge=row(h+1,enter);
            for(int y=h;y>=0;y--){
                int bottom=row(y,enter);
                int base=row(y,leave);
                if(MIN(edge,rt)>=hi)break;
                int m=mat(i,y);
                if(m&&!(submerged&&m==WATER)&&MAX(bottom,base)>lo){
                    int a=MAX(lo,MIN(rt,edge)),b=MIN(hi,MAX(bottom,base));
                    int lit=16+12*m;
                    int shade=d>256*23?8+((d>7900)?2:0):0;
                    int spot=((w.x*5+w.z*7+y)&7)==3;
                    int under=h>y&&h-y>=2;
                    int dark=under?2:0;
                    if(scale==1&&m!=WATER&&m!=LAMP&&!under&&d<5888){
                        int dir=sunlight[0],neighbour=top[indexAt(w.x-dir,w.z)];
                        if(neighbour>y)dark=1;
                        if(neighbour>y+1||top[indexAt(w.x-dir*2,w.z)]>y+2)dark=2;
                    }
                    int start=a;
                    if(rt<edge){
                        int e=MIN(b,edge);
                        for(;start<e;start++){
                            if(line[start])continue;
                            int t=(((y+1)*256-c.eye)*rowD[start])>>13;
                            int u=(c.x+((w.dx*t)>>12))>>4,v=(c.z+((w.dz*t)>>12))>>4;
                            int l=shade?shade+1:5-dark-spot+tex(m,0,u,v+(m==WATER?(c.clock>>4):0));
                            if(m==WATER&&scale==1){
                                int wave=(u+(v>>1)+(c.clock>>3))&15;
                                if((v&3)==2&&wave<4)l=7;
                                if((u&15)<3&&wave>=9)l=3;
                                if(c.phase>53&&c.phase<68&&ABS(w.dx)<470&&w.dz>0&&wave<6){line[start]=251;continue;}
                            }
                            line[start]=lit+l;
                        }
                    }
                    if(!first&&start<bottom){
                        int e=MIN(bottom,b);
                        int u=(face<2?c.z+((w.dz*d)>>12):c.x+((w.dx*d)>>12))>>4;
                        int l=MAX(2,3+sunlight[face]-dark);
                        int inc=d*scale*256/144;
                        int v=(c.eye*256+(horizon-start)*inc)-(inc>>1);
                        for(;start<e;start++,v-=inc)if(!line[start])
                            line[start]=lit+(shade?shade:l+tex(m,1,u,15-(v>>12)));
                    }
                    if(base>bottom){
                        for(;start<b;start++)if(!line[start])line[start]=lit+2;
                    }
                    if(a<=lo)while(lo<hi&&line[lo])lo++;
                    if(b>=hi)while(hi>lo&&line[hi-1])hi--;
                    if(lo>=hi)return 0;
                }
                if(terrain&&y==h){for(int r=MAX(0,rt);r<hi;r++)if(!line[r])line[r]=54;hi=MIN(hi,MAX(lo,rt));break;}
                edge=bottom;rt=base;
            }
        }
        if(w.tx<w.tz){w.x+=w.sx;w.tx+=w.ix;face=w.sx>0;}
        else{w.z+=w.sz;w.tz+=w.iz;face=2+(w.sz>0);}
        d=next;enter=leave;first=0;
        if(++open>108)break;
    }
    return hi;
}
FAST void render(int first,int last,int method){
    for(int x=first;x<last;x+=2){
        for(int k=0;k<2;k++){
            int i=x+k;
            Walk w=begin(((2*i+1)*c.step-240)*4096/288);
            u8 *l=lanes[k];
            for(int j=0;j<height;j++)l[j]=0;
            if(method==1){sky(l,i,height);reference(l,w);}
            else{
                int end=c.step==3&&!method?column(l,w,0,3):column(l,w,method==2,c.step);
                sky(l,i,end);
            }
        }
        volatile u16 *dst=page+x/2;
        for(int j=0;j<height;j++,dst+=120)*dst=lanes[0][j]|(lanes[1][j]<<8);
    }
}
