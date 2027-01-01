"""Host-only transport checks. No host image export. Run from the repository root."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

CHECK = r"""
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "optics.c"
volatile uint32_t meter[32];

#define SCENES (int)(sizeof scenes / sizeof scenes[0])
static double norm(V a){return hypot(hypot(a.x,a.y),a.z);}

/* Test the scale and sign of several independent geometric primitives.
   Use points on principal axes so distances follow from the construction. */
static void shapes(void) {
    /* Regression for a long floor-to-lamp segment whose squared length
       cannot fit in a 32-bit accumulator, even when unsigned. */
    V far=v(-69834,18900,4117);
    assert(fabs(length(far)-norm(far))<=3);
    assert(fabs(norm(unit(far))-Q)<3);
    V n;
    Object b={.c={0,0,0},.r=Q,.m=2*Q};
    V down={0,-Q,0},right={Q,0,0};
    int t=egg(v(0,4*Q,0),down,FAR,&n,&b);
    assert(abs(t-2*Q)<=3 && n.y>=Q-2);
    t=egg(v(0,0,0),right,FAR,&n,&b);
    assert(abs(t-Q)<=3 && n.x>=Q-2);
    t=column(v(0,4*Q,0),down,FAR,&n,&b);
    assert(t==2*Q && n.y==Q);
    t=column(v(-3*Q,0,0),right,FAR,&n,&b);
    assert(t==2*Q && n.x<=-Q+2);
    t=column(v(-3*Q,3*Q,0),right,FAR,&n,&b);
    assert(t==FAR);
    /* A cap exactly 16 units off axis has squared radius 2^32 in
       integer counts. A 32-bit comparison alone would report a hit. */
    t=column(v(65536,4*Q,0),down,FAR,&n,&b);
    assert(t==FAR);
    t=prism(v(0,4*Q,0),down,FAR,&n,&b);
    assert(abs(t-2*Q)<=3 && n.y>0);
    t=prism(v(0,Q,0),down,FAR,&n,&b);
    assert(t==Q-8 && n.y==-Q);
    t=prism(v(3*Q,4*Q,0),down,FAR,&n,&b);
    assert(t==FAR);
}
/* Compare the computed Snell direction against double precision in the
   incident plane, including a sweep through total internal reflection. */
static void optics(void){
    int count=0,tir=0,near=0;
    double maxerr=0,mirrorerr=0;
    for(int m=0;m<2;m++)for(int i=0;i<9000;i++){
        double a=i*3.141592653589793/18000.;
        V d=v(lround(Q*sin(a)),0,-lround(Q*cos(a))),n=v(0,0,Q),out;
        V refl=mirror(d,n);
        double e=hypot(refl.x/(double)Q-sin(a),refl.z/(double)Q-cos(a));
        if(e>mirrorerr)mirrorerr=e;
        int pass=bend(d,n,m?6144:2731,&out);
        /* The engine receives a rounded incident vector. Compare against
           Snell's law for this actual vector, including the critical region. */
        double x=(m?1.5:1./1.5)*d.x/norm(d),k=1-x*x;
        count++;
        if(!pass)tir++;
        if(fabs(k)<.002)near++;
        assert((k>=0)==pass);
        if(pass){
            assert(fabs(norm(out)-Q)<3 && !out.y);
            e=hypot(out.x/(double)Q-x,out.z/(double)Q+sqrt(k));
            if(e>maxerr)maxerr=e;
        }
    }
    assert(maxerr<.012 && mirrorerr<.001);
    printf("Snell: %d incidence cases, %d TIR, %d near critical included (|k|<.002), max direction differences %.8f transmitted, %.8f reflected\n",count,tir,near,maxerr,mirrorerr);
}
/* A direct sum in 64 bits gives an exact mean before quantisation. Check
   both arithmetic bounds and the observed drift of the online estimate. */
static void accumulation(void){
    double peak=0;
    int count=0;
    for(unsigned i=0;i<1000;i++){
        uint16_t current=65535;
        uint64_t sum=0;
        for(int p=0;p<128;p++){
            int l=i==0?65535:i==1?-8:i==2?((p%2)?0:70000):(int)(hash(i*128+p)%76000)-5000;
            int bounded=min(65535,max(0,l));
            int old=current;
            int c=channel(old,l,p,i&255,&current);
            if(!p)assert(current==bounded);
            else assert(min(old,bounded)<=current && current<=max(old,bounded));
            assert(c>=0&&c<=31);
            sum+=bounded;
            double error=fabs(current-(double)sum/(p+1));
            if(error>peak)peak=error;
            count++;
        }
    }
    assert(peak<16);
    printf("Accumulation: %d updates, max error %.6f stored counts vs exact average of clamped samples\n",count,peak);
}
static void start_scene(int id){
    for(int j=0;j<32;j++)meter[j]=0;
    begin(id);
    assert(s.count>=1 && s.count<=4);
    /* Probe traceable materials separately. Identical ranges and labels
       are required with and without requesting a smooth normal. */
    int visible=0;
    for(int y=4;y<160;y+=8)for(int x=4;x<240;x+=8){
        V d=unit(add(s.f,add(v((x-120)*Q/s.lens,0,0),scale(up,(80-y)*Q/s.lens))));
        V n;
        int mat=-1,shadow=-1,t=find(s.eye,d,FAR,&n,&mat);
        assert(t==find(s.eye,d,FAR,NULL,&shadow) && mat==shadow);
        assert((t==FAR)==(mat<0) && t>0 && t<=FAR);
        if(t!=FAR){
            assert(fabs(norm(n)-Q)<16);
            visible++;
        }
    }
    assert(visible);
    int ao=contact(v(54095,0,-44000));
    assert(ao>=0 && ao<=Q);
    for(unsigned i=0;i<meter[19];i++)photon(i);
    if(meter[19]){
        unsigned sum=0;
        for(int z=0;z<80;z++)for(int x=0;x<96;x++)sum+=flux[z][x];
        assert(sum==meter[21] && sum && sum<=meter[19]);
    }
    /* The production cartridge can reuse a previous exposure's state.
       The first sample must replace all stale means. */
    memset(mean,0xa5,sizeof(mean));
}
int main(int argc,char **argv){
    assert(argc==2);
    int passes=atoi(argv[1]);
    assert(passes>0 && passes<=128);
    shapes();optics();accumulation();
    for(int id=0;id<SCENES;id++){
        start_scene(id);
        for(int p=0;p<passes;p++){
            unsigned h=2166136261u;
            for(int i=0;i<38400;i++){
                unsigned c=renderPixel(i%240,i/240,p);
                assert(c<32768);
                h=(h^c)*16777619u;
            }
            assert(meter[5]==38400u*(p+1));
            assert(meter[7]<=meter[14] && meter[14]<=meter[5]+meter[6]);
            if(p==0||p==3||p==23||p+1==passes){
                printf("PASS %d %d %08X %08X %u %u %u %u %u %u %u %u\n",
                    id,p+1,meter[10],h,meter[5],meter[6],meter[7],meter[14],meter[15],meter[19],meter[21],meter[22]);
                fflush(stdout);
            }
        }
        for(int p=passes;p<128;p++)for(int j=0;j<384;j++){
            int i=(j*7919)%38400;
            assert(renderPixel(i%240,i/240,p)<32768);
        }
        assert(meter[5]==38400u*passes+384u*(128-passes));
    }
    /* Independent pixel-major order. At most one output word exists at
       a time. Compare the adaptive stop condition with the pass-major ARM run. */
    if(passes==128){
        start_scene(0);
        meter[4]=4;
        unsigned h=2166136261u,vary=0;
        memset(varying,0xff,sizeof varying);
        for(int i=0;i<38400;i++){
            unsigned w=0;
            for(int p=0;p<24;p++)w=renderPixel(i%240,i/240,p);
            if(refine(i)){
                vary++;
                for(int p=24;p<128;p++)w=renderPixel(i%240,i/240,p);
            }
            h=(h^w)*16777619u;
        }
        assert(vary==meter[23] && meter[5]==24*38400+104*vary);
        printf("PASS 0 -1 %08X %08X %u %u %u %u %u %u %u %u\n",
                meter[10],h,meter[5],meter[6],meter[7],meter[14],meter[15],meter[19],meter[21],meter[22]);
        printf("Auto order check for scene 0 refined %u pixels (-1 denotes Auto)\n",vary);
    }
    printf("PASS columns are scene, spp, scene ID, RGB555 checksum, primary, secondary, shadow, hits, TIR, launches, deposits, recursion cutoff\n");
    printf("%d scenes, %d whole passes and %d additional passes at 384 fixed pixels per scene\n",SCENES,passes,128-passes);
}
"""

def run(passes):
    lines=[]
    Path('build').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='paths-',dir='build') as tmp:
        root=Path(tmp)
        (root/'build').mkdir()
        (root/'lab').mkdir()
        for name in ('lab.h','optics.c','solids.c','klein.c','klein.py','prepare.py','scenes.json','desk.c'):
            shutil.copyfile(Path('lab')/name,root/'lab'/name)
        (root/'check.c').write_text(CHECK)
        for script in ('klein.py','prepare.py'):
            subprocess.run(['python3','-IB','lab/'+script],cwd=root,check=True)
        subprocess.run(['clang','-std=c11','-Wall','-Werror','-O2','-ffp-contract=off',
                        '-fsanitize=undefined,bounds,address','-fno-sanitize-recover=all',
                        '-Ilab','-Ibuild','check.c','lab/solids.c','lab/klein.c','-lm','-o','check'],cwd=root,check=True)
        with subprocess.Popen(['./check',str(passes)],cwd=root,text=True,stdout=subprocess.PIPE) as child:
            for line in child.stdout:
                print(line,end='',flush=True)
                lines.append(line)
            if child.wait():
                raise SystemExit(f'Host tests failed with status {child.returncode}')
    return lines


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    mode=ap.add_mutually_exclusive_group()
    mode.add_argument('--passes',type=int,choices=[1,4,24,128],default=4)
    mode.add_argument('--read-log',type=Path,help='Compare an existing successful host log without rerunning the host test')
    ap.add_argument('receipt',type=Path,nargs='*',help='Optional mGBA .json receipts at tested sample counts')
    args=ap.parse_args()
    if args.read_log:
        if not args.receipt:ap.error('--read-log requires a receipt')
        lines=args.read_log.read_text().splitlines()
        print('Using saved numeric checks only',args.read_log)
    else:
        lines=run(args.passes)
    measured={}
    complete=False
    for line in lines:
        if 'whole passes and' in line: complete=True
        if not line.startswith('PASS ') or line.startswith('PASS columns'): continue
        _,scene,passes,state,h,*counts=line.split()
        key=int(scene),int(passes)
        if key in measured:raise SystemExit(f'Duplicate host result {key}')
        measured[key]=state,h,list(map(int,counts))
    if not complete:raise SystemExit('Incomplete host log.')
    for item in args.receipt:
        doc=json.loads(item.read_text())
        key=doc['scene'],-1 if doc['preset']==4 else doc['sample_cap']
        if key not in measured:raise SystemExit(f'{item} requires --passes {key[1]}')
        expected=(doc['scene_checksum'],doc['framebuffer_checksum'],
                  [doc['meter'][i] for i in (5,6,7,14,15,19,21,22)])
        if measured[key]!=expected:
            raise SystemExit(f'{item} differs: host {measured[key]} versus archived {expected}')
        print('Matched',item.name)


if __name__=='__main__':main()
