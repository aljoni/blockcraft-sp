/* A photographic pavilion at the edge of the sea. All transport runs on ARM. */
#include "lab.h"
#define Q 4096
#define FAR (12*Q)
enum {ORB,RING,KLEIN,EGG,PRISM,COLUMN};
enum {GOLD,GLASS,JADE,VEIL,SILVER,ROSE,STONE,FLOOR};
typedef struct {V c,n;int r,m,shape,mat;} Object;
typedef struct {
    char name[20];V eye,f;int focus,lens,aperture,sx,sy,seed,set;
    unsigned id;int count;Object objects[4];
} Scene;
typedef struct {int16_t jx,jy,lx,ly,ax,ay;} Sample;
#include "survey.inc"
static Scene s;
static V up,light;
static Sample scatter;
static uint8_t varying[4800];
static uint16_t mean[38400][3], flux[80][96];
static int apertureScale;
static inline int min(int a,int b){return a<b?a:b;}
static inline int max(int a,int b){return a>b?a:b;}
static inline int abs1(int a){return a<0?-a:a;}
static inline int sat(int a){return max(0,min(a,Q));}
static inline int mul(int a,int b){return (a*b+2048)>>12;}
static inline int sq(int a){return mul(a,a);}
static inline V v(int x,int y,int z){return (V){x,y,z};}
static inline V neg(V a){return v(-a.x,-a.y,-a.z);}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V sub(V a,V b){return add(a,neg(b));}
static inline V scale(V a,int b){return v(mul(a.x,b),mul(a.y,b),mul(a.z,b));}
static inline V filter(V a,V b){return v(mul(a.x,b.x),mul(a.y,b.y),mul(a.z,b.z));}
static inline V mix(V a,V b,int u){return add(a,scale(sub(b,a),sat(u)));}
static inline int dot(V a,V b){return (a.x*b.x+a.y*b.y+a.z*b.z+2048)>>12;}
static inline int sinq(int a){return wave[a&1023];}
static inline unsigned hash(unsigned a){
    a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;return a^(a>>16);
}
static HOT int root(unsigned x){
    unsigned a=0;
    for(unsigned b=1u<<30;b;b>>=2){
        if(x>=a+b){x-=a+b;a=(a>>1)+b;}else a>>=1;
    }
    return a+(x>a);
}
static int length(V a){
    if(abs1(a.x)>36000||abs1(a.y)>36000||abs1(a.z)>36000){
        int x=a.x>>1,y=a.y>>1,z=a.z>>1;
        return root((unsigned)x*x+(unsigned)y*y+(unsigned)z*z)*2;
    }
    return root((unsigned)a.x*a.x+(unsigned)a.y*a.y+(unsigned)a.z*a.z);
}
static HOT V unit(V a){
    int t=length(a);
    if(!t)return v(0,Q,0);
    int q=(Q*Q+t/2)/(unsigned)t;
    V d=scale(a,q);
    return scale(d,(3*Q-dot(d,d))/2);
}
static V mirror(V d,V n){return unit(sub(d,scale(n,2*dot(d,n))));}
/* Normal points into the incident medium. A negative discriminant means TIR. */
static int bend(V d,V n,int eta,V *out){
    /* Keep the sign test exact for n=3/2 despite rounded lengths.
       Normalise the radicand by the first two terms of 1/(1+epsilon). */
    int dn=d.x*n.x+d.y*n.y+d.z*n.z;
    int dd=d.x*d.x+d.y*d.y+d.z*d.z,nn=n.x*n.x+n.y*n.y+n.z*n.z;
    int64_t den=(int64_t)dd*nn,num=(int64_t)dn*dn;
    int64_t disc=eta>Q?9*num-5*den:5*den+4*num;
    if(disc<0)return 0;
    int k=eta>Q?(int)(disc>>26):(int)(disc>>24)/9;
    int err=(int)(den>>24)-Q*Q;
    k-=(int)(((int64_t)k*err)>>24);
    int c=sat((-dn+2048)>>12);
    *out=unit(add(scale(d,eta),scale(n,mul(eta,c)-root(k))));
    return 1;
}
static int fresnel(int cosi){
    int x=Q-sat(cosi);return 164+mul(3932,mul(x,sq(sq(x))));
}
static inline V step(V o,V d,int t){return add(o,scale(d,t));}

/* Clip the ray against a triangular prism, r = half-width and m = height.
   The two top planes meet at the apex. */
static int prism(V o,V d,int limit,V *normal,const Object *b){
    V side=v(3750,0,-1648),along=v(1648,0,3750);
    V sl=scale(side,b->m);sl.y=b->r;sl=unit(sl);
    V planes[5]={v(0,-Q,0),along,neg(along),sl,v(-sl.x,sl.y,-sl.z)};
    int h=mul(sl.y,b->m);
    int distances[5]={-8,2440,2440,h,h};
    int low=-FAR,high=FAR,lo=0,hi=0;
    o=sub(o,b->c);
    for(int i=0;i<5;i++){
        int a=distances[i]-dot(o,planes[i]),slope=dot(d,planes[i]);
        if(!slope){if(a<0)return limit;continue;}
        int t=a*Q/slope;
        if(slope>0){if(t<high){high=t;hi=i;}}
        else if(t>low){low=t;lo=i;}
        if(low>high)return limit;
    }
    int t=low>1?low:high;
    if(t<2||t>=limit)return limit;
    if(normal)*normal=planes[low>1?lo:hi];
    return t;
}
static int egg(V o,V d,int limit,V *normal,const Object *b){
    int k=b->r*Q/b->m;
    o=sub(o,b->c);o.y=mul(o.y,k);d.y=mul(d.y,k);
    int len=length(d),last=mul(limit,len);
    V n;
    int t=sphere(o,unit(d),last,&n,v(0,0,0),b->r);
    if(t==last)return limit;
    t=t*Q/len;
    if(t>=limit)return limit;
    n.y=mul(n.y,k);if(normal)*normal=unit(n);
    return t;
}
static int column(V o,V d,int limit,V *normal,const Object *b){
    o=sub(o,b->c);
    if(d.y)for(int sign=-1;sign<=1;sign+=2){
        int t=(sign*b->m-o.y)*Q/d.y;
        if(t>1&&t<limit){
            V p=step(o,d,t);
            if(abs1(p.x)<=b->r&&abs1(p.z)<=b->r&&p.x*p.x+p.z*p.z<=b->r*b->r){
                limit=t;if(normal)*normal=v(0,sign*Q,0);
            }
        }
    }
    V h=v(d.x,0,d.z),a=v(o.x,0,o.z),n;int l=length(h);
    if(l<16)return limit;
    h=unit(scale(h,l<360?32768:4096));
    int end=mul(limit,l);
    int t=sphere(a,h,end,&n,v(0,0,0),b->r);
    if(t==end)return limit;
    t=t*Q/l;
    if(t<limit&&abs1(o.y+mul(t,d.y))<=b->m){
        if(normal)*normal=n;return t;
    }
    return limit;
}
static int find(V o,V d,int limit,V *normal,int *mat){
    *mat=-1;
    for(int i=0;i<s.count;i++){
        const Object *b=s.objects+i;
        int t;
        switch(b->shape){
            case ORB:t=sphere(o,d,limit,normal,b->c,b->r);break;
            case RING:t=torus(o,d,limit,normal,b->c,b->n,b->r,b->m);break;
            case EGG:t=egg(o,d,limit,normal,b);break;
            case COLUMN:t=column(o,d,limit,normal,b);break;
            case PRISM:t=prism(o,d,limit,normal,b);break;
            default:t=klein(o,d,limit,normal);break;
        }
        if(t<limit){limit=t;*mat=b->mat;}
    }
    return limit;
}

/* A distant environment evaluated in the direction of every escaping ray.
   Low banks of islands, a broken reflection over the sea and windows behind us. */
/* A dark studio. Narrow emitting strips, a graduated silk behind the lens,
   and a separate row of distant lamps for the wide aperture study. */
static V studio(V d){
    int x=d.x,y=d.y;
    int edge=sat(Q-abs1(x+650));
    V bg=mix(v(11,18,46),v(74,229,436),mul(edge,sat(2800-y*2)));
    if(s.set==3){
        int a=x+sinq(y/6)/9;
        int leaf=mul(sat(3000-y),sat(2100+sinq((a>>1)+sinq(y/5)/27)/2+sinq(y-2*x)/4));
        bg=mix(v(8,26,45),v(231,616,426),leaf);
    }
    if(s.set==4){
        bg=mix(v(12,16,70),v(410,79,120),sat(1600-y*3));
        int cell=(x+4300)/312;
        int col=(x+4300)%312-156;
        int row=y-190-sinq(cell*74)/14;
        int hot=sq(col)+sq(row);
        if(d.z>0&&hot<2)return cell%3==1?v(3840,12900,13200):v(24500,8200,950);
        if(d.z>0&&hot<120)bg=add(bg,scale(v(1420,310,50),trans[hot*2]));
    }
    if(d.z<0)bg=scale(bg,360);
    if(y> -2400&&y<3000){
        if(x< -2920&&x> -3530)return v(9000,5900,3780);
        if(x>3250&&x<3410)return v(1970,5340,8100);
        if(d.z<0&&x>1380&&x<2060)return v(1170,2290,3750);
    }
    if(s.set==2&&d.z>0){
        int beam=abs1(x+930+(y>>1));
        bg=add(bg,scale(v(130,475,1030),trans[min(255,beam>>3)]));
        if(beam<33)return v(3350,6350,9200);
        if(abs1(x-1260)<44)return v(8600,2920,820);
    }
    return bg;
}
static V horizon(V d){
    if(s.set>=2&&s.set<5)return studio(d);
    int x=d.x,y=d.y;
    int dx=x-s.sx,dy=y-s.sy;
    int rr=sq(dx)+sq(dy);
    if(d.z<0)rr+=Q;
    int haze=trans[min(255,rr>>1)];
    V sky=mix(v(5050,1590,690),v(590,835,1620),y*5);
    sky=mix(sky,v(70,154,470),y*2-640);
    int cirrus=sinq((x>>3)+y*2+s.seed)+sinq((x>>2)+y*5)/2+sinq(y*11+(x>>1))/4;
    if(s.set==5)sky=filter(sky,v(3350,1750,2600));
    sky=add(sky,scale(v(1960,590,310),mul(sat(cirrus-1300),sat(4300-y*4))));
    sky=add(sky,scale(v(6430,2340,690),haze));
    if(s.set==1)sky=mix(sky,v(245,765,1250),sat(2600+dy));
    if(rr<5)sky=v(31500,22800,13100);
    if(d.z<0){
        sky=mix(sky,v(57,116,249),-d.z*3);
        if(y>360&&y<2750&&x>-3630&&x< -1130){
            if((x+3750)%810>114&&abs1(y-2120)>61)
                sky=mix(v(300,870,2530),v(4100,2930,1230),Q-y*2);
        }
        if(x>2200&&x<2990&&y>50&&y<3080)sky=v(490,2010,4170);
        if(y>780&&y<2100&&abs1(x)<2230)sky=add(sky,scale(v(460,410,390),sat(4096-abs1(y-1440)*6)));
    }
    if(abs1(d.z)<1280&&y>220&&y<2540){
        if(x>0&&d.z>410&&d.z<770)return v(7100,10200,15700);
        if(x<0&&d.z> -1210&&d.z< -820)return v(13400,8590,4150);
    }
    if(y>510)return sky;
    for(int i=0;i<2;i++){
        int a=(x>>3)+s.seed*2+430*i;
        int peak=165+sinq(a)/26+sinq(a*3)/80+sinq(a*7)/166+sinq(a*15)/420+sinq(3*x)/1010;
        peak=mul(peak,sat(abs1(dx)*5+660))-i*92;
        if(y<peak){
            V rock=i?v(55,102,214):v(280,290,536);
            sky=add(rock,scale(i?v(460,138,74):v(1400,425,145),haze));
        }
    }
    if(y>=0)return sky;
    int ripple=sinq((x>>4)+y*17+sinq((x>>1)+y*6)/42);
    int crest=sinq(y*6+(x>>3)+sinq(y*2+x/5)/42);
    int streak=abs1(dx+ripple/23+sinq(x+y*6)/43);
    V water=mix(v(370,490,770),v(31,105,223),-y*6);
    water=add(water,scale(v(246,185,149),sat(400+ripple+crest/2)));
    if(d.z>0){
        water=add(water,scale(v(3250,1100,329),trans[min(255,(streak*3)>>3)]));
        if(streak<105&&ripple>800)water=add(water,v(8340,4670,1280));
    }
    if(s.set==5)water=filter(water,v(2730,1620,2500));
    return water;
}

/* A narrow convergent bundle through the sphere. Each launch samples
   a small emitter and a target on the projected pupil independently. */
static V source(int a,int b){
    if(meter[19])return v(-12910+a/10,18900,10730+b/10);
    return v(-11100+mul(5760,a),18900,-5360+mul(3320,b));
}
void photon(int i){
    unsigned a=hash(i+173u),b=hash(i+97172u);
    V o=source((int)(b&8191)-4096,(int)(b>>19)-4096);
    V c=s.objects[0].c,n;
    V central=unit(sub(c,o));
    V r=unit(v(central.y,-central.x,0));
    V u=unit(v(-mul(central.z,r.y),mul(central.z,r.x),mul(central.x,r.y)-mul(central.y,r.x)));
    V d=unit(sub(step(step(c,r,(int)(a&8191)-4096),u,(int)(a>>19)-4096),o));
    for(int k=0;k<2;k++){
        int t=sphere(o,d,FAR,&n,c,s.objects[0].r);
        if(t==FAR)return;
        if(k)n=neg(n);
        o=step(o,d,t);
        if(!bend(d,n,k?6144:2731,&d))return;
        o=step(o,d,7);
    }
    if(d.y>=0||o.y<0)return;
    int t=-o.y*Q/d.y;
    if(t>FAR)return;
    V p=step(o,d,t);
    int x=(p.x>>8)+48,z=(p.z>>8)+40;
    if((unsigned)x>=96||(unsigned)z>=80)return;
    if(flux[z][x]<65535)flux[z][x]++;
    meter[21]++;
}
static int lookup(V p){
    int x=(p.x>>8)+48,z=(p.z>>8)+40;
    if((unsigned)x>=95||(unsigned)z>=79)return 0;
    int a=p.x&255,b=p.z&255;
    int l=flux[z][x]*(256-a)+flux[z][x+1]*a;
    int r=flux[z+1][x]*(256-a)+flux[z+1][x+1]*a;
    return ((256-b)*l+b*r)>>16;
}
static V tile(V p){
    int a=p.x+p.z+940,b=p.x-p.z-600;
    int da=abs1((a&8191)-4096),db=abs1((b&8191)-4096);
    int seam=4096-max(da,db);
    int vein=sinq((a>>1)+sinq((p.z>>2)+p.x/16)/35+sinq(b)/120);
    int grain=((int)(hash((unsigned)(p.x>>4)*12347u+(p.z>>4))&255)-128);
    if(s.set==2){
        if(abs1(seam-75)<19)return v(820,447,163);
        return scale(v(76,92,112),3650+vein/14+grain*6);
    }
    if(s.set==3){
        V g=meter[19]?v(557,386,252):v(132,214,216);
        return scale(g,3550+vein/9+grain*5+sinq(a/7+b/9)/7);
    }
    if(s.set==4)return scale(v(147,41,96),3840+vein/5);
    if(seam<24)return v(44,46,52);
    if(abs1(seam-112)<24||da+db>7590)return v(3200,1780,470);
    V base=((a^b)&8192)?v(180,435,559):v(67,164,264);
    if(meter[19])base=v(1560,1260,990);
    int brightness=3620+vein/16+sinq(a/5+b/9)/11+grain*3;
    if(vein>3930)brightness+=810;
    return scale(base,brightness);
}
static V marble(V p,V d){
    int sum=0;
    for(int j=0;j<6;j++){
        V a=step(p,d,j*98);
        int curl=sinq((a.y>>2)+(a.z>>3))+sinq(a.x/9-a.z/5)/2+sinq(a.y+a.x)/5;
        int thread=sinq(a.x/5-a.y/4+a.z/7+curl/14+sinq(a.x+a.y*2)/65);
        sum+=sat((thread-2310)*2);
    }
    return mix(v(124,584,828),v(3550,2880,2060),sum/6);
}
static V shadow(V p,V n){
    V a=sub(light,p);
    int len=length(a);
    V l=unit(a);int cosi=dot(l,n);
    if(cosi<=0)return v(0,0,0);
    meter[7]++;
    int blocker;
    find(step(p,n,13),l,min(len,FAR),0,&blocker);
    V power=v(7400,5180,3390);
    if(blocker==GLASS||blocker==VEIL)power=v(820,2100,1960);
    else if(blocker>=0)return v(0,0,0);
    return scale(power,mul(cosi,min(Q*2,20600*Q/max(8000,len))));
}
/* One cosine-weighted visibility sample on diffuse sculptures. */
static V indirect(V p,V n,V sky){
    int x=scatter.lx,y=scatter.ly,z=root(max(0,Q*Q-x*x-y*y));
    V u=unit(abs1(n.y)>3130?v(n.y,-n.x,0):v(n.z,0,-n.x));
    V w=v(mul(n.y,u.z)-mul(n.z,u.y),mul(n.z,u.x)-mul(n.x,u.z),mul(n.x,u.y)-mul(n.y,u.x));
    V d=unit(add(add(scale(u,x),scale(w,y)),scale(n,z)));
    int m;
    meter[24]++;
    int t=find(step(p,n,12),d,2*Q,0,&m);
    if(m>=0)return scale(sky,480+t/3);
    if(d.y<0&&p.y< -2*d.y)return filter(sky,v(1420,1850,2090));
    return sky;
}
static int contact(V p){
    int a=Q;
    for(int i=0;i<s.count;i++){
        const Object *b=s.objects+i;int x=p.x-b->c.x,z=p.z-b->c.z;
        if(b->shape==RING){
            int k=b->n.y;
            int t=(b->r*k)/max(1,root(Q*Q-k*k));
            x-=mul(b->n.x,t);z-=mul(b->n.z,t);
        }
        int r=b->shape==KLEIN?3100:b->r;
        int dist=(int)(((int64_t)x*x+(int64_t)z*z+32768)>>16);
        int fall=trans[min(255,(dist<<6)/max(60,sq(r)>>5))];
        a=mul(a,Q-mul(fall,3780));
    }
    return a;
}
/* Two branches at the first glass interface. Continue the transmitted
   branch, and always respect total reflection. Terminate at eight hits. */
static HOT V trace(V o,V d,int depth,int inside){
    if(depth)meter[6]++;
    if(depth>=8){meter[22]++;return scale(horizon(d),inside?1300:3050);}
    int limit=FAR,mat,back=-1;
    V n;
    if(d.y<0&&o.y>0){
        int t=-o.y*Q/d.y;
        if(t>0&&t<FAR&&o.z+mul(d.z,t)<13200){limit=t;back=FLOOR;}
    }else if(d.y>0&&o.y<18900){
        int t=(18900-o.y)*Q/d.y;
        if(t>0&&t<FAR){
            V a=step(o,d,t),c=source(0,0);
            if(abs1(a.x-c.x)<(meter[19]?410:5760)&&abs1(a.z-c.z)<(meter[19]?410:3320)){
                limit=t;back=-2;
            }
        }
    }
    int t=find(o,d,limit,&n,&mat);
    if(mat<0){
        if(back==-1)return horizon(d);
        if(back==-2)return v(25300,18300,10900);
        mat=FLOOR;n=v(0,Q,0);
    }
    meter[14]++;
    V p=step(o,d,t);
    int cosine=-dot(d,n),exiting=cosine<0;
    if(exiting){n=neg(n);cosine=-cosine;}
    V refl=mirror(d,n);
    int fr=fresnel(cosine);
    if(mat==GLASS||mat==VEIL){
        V thru=d,out;
        int sheet=mat==VEIL;
        int ok=sheet||bend(d,n,exiting?6144:2731,&thru);
        if(!ok){
            meter[15]++;
            out=trace(step(p,n,12),refl,depth+1,1);
        }else{
            if(exiting&&!sheet)fr=fresnel(-dot(n,thru));
            if(sheet)fr=2*fr*Q/(Q+fr);
            V col=trace(step(p,thru,sheet?9:13),thru,depth+1,!sheet&&!exiting);
            if(sheet)col=filter(col,v(2510,3820,3710));
            V bright;
            if(depth<2||(depth<4&&fr>600))bright=trace(step(p,n,14),refl,depth+1,exiting&&!sheet);
            else bright=exiting?col:horizon(refl);
            out=mix(col,bright,fr);
        }
        if(exiting&&!sheet){
            out=filter(out,v(trans[min(t>>7,255)],trans[min(t>>10,255)],trans[min(t>>9,255)]));
        }
        return out;
    }
    V incident=shadow(p,n);
    V ambient=mix(v(130,228,405),v(980,1510,2220),(n.y+Q)/2);
    if(s.set>=2)ambient=scale(ambient,1400);
    V reflected=trace(step(p,n,14),refl,depth+1,0);
    if(mat==FLOOR){
        int ao=contact(p);
        V base=filter(tile(p),add(ambient,incident));
        if(meter[19]){
            int f=min(27500,lookup(p)*27);
            base=add(base,v(f,f*4/5,f/3));
        }
        int sheen=s.set==2?1160:s.set==3?213:565;
        V tileColour=mix(base,reflected,sheen+mul(fr,2660));
        return scale(tileColour,ao);
    }
    if(mat==JADE||mat==STONE){
        V alb=mat==JADE?v(82,990,663):marble(p,d);
        V body=filter(alb,add(indirect(p,n,ambient),incident));
        int edge=sq(Q-sat(cosine));
        body=add(body,scale(v(350,1040,650),edge));
        return mix(body,reflected,fr+230);
    }
    V albedo=mat==GOLD?v(4030,1670,501):mat==ROSE?v(3910,1370,990):v(3430,3710,3930);
    V metal=add(scale(reflected,3570),scale(add(ambient,incident),140));
    return filter(metal,mix(albedo,v(Q,Q,Q),fr));
}
void begin(int scene){
    s=scenes[scene];
    up=v(0,s.f.z,-s.f.y);apertureScale=s.aperture*Q/s.focus;
    meter[10]=s.id;meter[12]=s.seed;
    if(s.objects[0].shape==ORB&&s.objects[0].mat==GLASS){
        meter[19]=32768;
        for(int z=0;z<80;z++)for(int x=0;x<96;x++)flux[z][x]=0;
    }
}
static inline int channel(int old,int now,int pass,int dither,uint16_t *keep){
    now=min(65535,max(0,now));
    if(pass){
        int diff=now-old;
        int step1=(int)(((uint64_t)abs1(diff)*rec[pass+1]+524288)>>20);
        now=old+(diff<0?-step1:step1);
    }
    *keep=now;
    return min(31,(film[now>>4]+dither)>>8);
}
HOT uint16_t renderPixel(int x,int y,int pass){
    int i=x+y*240;
    unsigned key=hash(i+547u*s.seed);
    Sample a=series[(pass+(key>>24))&255];
    V lens=add(v(a.lx,0,0),scale(up,a.ly));
    V o=step(s.eye,lens,s.aperture);
    int u=((x-120)*Q+2048+a.jx)/s.lens;
    int w=((79-y)*Q+2048+a.jy)/s.lens;
    V d=unit(sub(add(s.f,add(v(u,0,0),scale(up,w))),scale(lens,apertureScale)));
    light=source(a.ax,a.ay);
    meter[5]++;
    scatter=series[((key>>12)+pass*73)&255];
    V l=trace(o,d,0,0);
    int stops=Q-min(1160,(sq(u)+sq(w))*3/4);
    l=scale(l,stops);
    uint16_t *m=mean[i];
    if(meter[4]==4&&pass<24){
        int bit=1<<(i&7);
        if(!pass)varying[i>>3]&=~bit;
        else if(!(varying[i>>3]&bit)){
            int values[3]={l.x,l.y,l.z};
            for(int k=0;k<3;k++){
                int dr=film[min(4095,max(0,values[k]>>4))]-film[m[k]>>4];
                if(abs1(dr)>800){varying[i>>3]|=bit;meter[23]++;break;}
            }
        }
    }
    int noise=key&255;
    int r=channel(m[0],l.x,pass,noise,m);
    int g=channel(m[1],l.y,pass,noise,m+1);
    int b=channel(m[2],l.z,pass,noise,m+2);
    return r|(g<<5)|(b<<10);
}

int refine(int pixel){
    return varying[pixel>>3]&(1<<(pixel&7));
}
