"""Double-precision checks of the actual Q12 optical functions. No image output.
Build the research target first. Requires Python 3.9+ and Clang with UBSan.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import random
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
Q = 4096
CRITICAL = math.degrees(math.asin(2/3))
INPUT = struct.Struct('=7i')
OUTPUT = struct.Struct('=8i')
# Compile the cartridge functions themselves in a private host diagnostic.
# Optical samples never pass between this test and a production exposure.
HARNESS = r"""
#include <stdio.h>
#include <stdlib.h>
#include "optics.c"
volatile uint32_t meter[32];

static int check_ray(void){
    int32_t a[7];
    if(fread(a,sizeof a,1,stdin)!=1)return 0;
    V d=v(a[0],a[1],a[2]),n=v(a[3],a[4],a[5]),r=v(0,0,0);
    int ok=bend(d,n,a[6],&r);
    V m=mirror(d,n);
    int fr=ok?fresnel(-dot(n,a[6]>Q?r:d)):Q;
    int32_t b[8]={ok,r.x,r.y,r.z,m.x,m.y,m.z,fr};
    if(fwrite(b,sizeof b,1,stdout)!=1)exit(2);
    return 1;
}
static void stress(unsigned count){
    /* Undefined-behaviour diagnostics on isolated directions within the camera
     * cone. Discard radiance without accumulating, displaying or saving it. */
    for(unsigned i=0;i<sizeof(scenes)/sizeof(*scenes);i++){
        for(int j=0;j<32;j++)meter[j]=0;
        begin(i);
        for(unsigned j=0;j<meter[19];j++)photon(j);
        for(unsigned j=0;j<count;j++){
            unsigned h=hash(j*13u+57u);
            int dx=((int)(h%240u)-120)*Q/s.lens;
            int dy=((int)((h>>16)%160u)-80)*Q/s.lens;
            V d=unit(add(s.f,add(v(dx,0,0),scale(up,dy))));
            light=source((int)(h&8191u)-4096,(int)(h>>19)-4096);
            (void)trace(s.eye,d,0,0);
        }
    }
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    /* Cover squares and both sides of each nearest-root boundary. */
    for(unsigned k=0;k<=Q;k++){
        uint32_t a[4]={root(k*k),root(k*k+k),root(k*k+k+1),root(k*Q)};
        if(fwrite(a,sizeof a,1,stdout)!=1)return 2;
    }
    while(check_ray()){}
    if(ferror(stdin))return 2;
    unsigned count=atoi(argv[1]);
    if(count)stress(count);
    return fflush(stdout)!=0;
}
"""

def dot(a,b):
    return sum(x*y for x,y in zip(a,b))

def scaled(a,k):
    return tuple(x*k for x in a)

def plus(a,b):
    return tuple(x+y for x,y in zip(a,b))

def unit(v):
    return scaled(v,1/math.hypot(*v))

def angle(a,b):
    return math.degrees(math.acos(max(-1,min(1,dot(unit(a),unit(b))))))

def quantise(a):
    return tuple(round(x*Q) for x in a)

def cases():
    # Principal plane, 0 through 90 degrees at 0.01 degree intervals.
    for i in range(9001):
        a=math.radians(i/100)
        yield quantise((math.sin(a),-math.cos(a),0)),(0,Q,0),'sweep'
    rand=random.Random(0x42564c31)
    def direction():
        return unit(tuple(rand.uniform(-1,1) for _ in range(3)))
    for kind,count in [('spatial',12000),('critical_band',10000)]:
        for _ in range(count):
            n=direction()
            u=direction()
            tangent=unit(plus(u,scaled(n,-dot(u,n))))
            deg=rand.uniform(0,89.95) if kind=='spatial' else CRITICAL+rand.uniform(-.25,.25)
            a=math.radians(deg)
            d=plus(scaled(tangent,math.sin(a)),scaled(n,-math.cos(a)))
            yield quantise(d),quantise(n),kind

def ensure(ok,message):
    if not ok:
        raise SystemExit(message)

def summary(values):
    values.sort()
    return dict(count=len(values),maximum=values[-1],p99=values[(99*len(values))//100],
                rms=math.sqrt(math.fsum(x*x for x in values)/len(values)))

def measure(tests,results,exiting):
    # Independent reference from angles and the plane of incidence. Work with
    # the same rounded incoming vectors as the cartridge and rescale to unit length.
    n1,n2 = (1.5,1.0) if exiting else (1.0,1.5)
    mirror_errors=[]
    transmit_errors=[]
    stable=[]
    lengths=[]
    schlick=[]
    polarised=[]
    misses={}
    max_offset=0
    tir_count=0
    near=.25
    for (d,n,group),out in zip(tests,results):
        d,n=unit(d),unit(n)
        ok=out[0]
        t=out[1:4]
        m=out[4:7]
        cos_i=max(0,min(1,-dot(n,d)))
        theta_i=math.acos(cos_i)
        offset=abs(math.degrees(theta_i)-CRITICAL)
        tangent=plus(d,scaled(n,cos_i))
        tangent=unit(tangent) if math.hypot(*tangent)>1e-12 else (0,0,0)
        expected_m=plus(scaled(n,cos_i),scaled(tangent,math.sin(theta_i)))
        mirror_errors.append(angle(m,expected_m))
        lengths.append(abs(1-math.hypot(*m)/Q))
        sin_t=(n1/n2)*math.sin(theta_i)
        tir=sin_t>1
        tir_count+=int(tir)
        if tir==bool(ok):
            misses[group]=misses.get(group,0)+1
            max_offset=max(offset,max_offset)
            continue
        if tir:
            continue
        theta_t=math.asin(sin_t)
        cos_t=math.cos(theta_t)
        expected_t=plus(scaled(tangent,sin_t),scaled(n,-cos_t))
        err=angle(t,expected_t)
        transmit_errors.append(err)
        lengths.append(abs(1-math.hypot(*t)/Q))
        if not exiting or offset>near:
            stable.append(err)
        cos_a=cos_t if exiting else cos_i
        schlick.append(abs(out[7]/Q-(.04+.96*(1-cos_a)**5)))
        rs=(n1*cos_i-n2*cos_t)/(n1*cos_i+n2*cos_t)
        rp=(n2*cos_i-n1*cos_t)/(n2*cos_i+n1*cos_t)
        polarised.append(abs(out[7]/Q-(rs**2+rp**2)/2))
    result=dict(
        incident_directions=len(tests),reference_tir=tir_count,
        classification_mismatches=sum(misses.values()),mismatches_by_set=misses,
        furthest_mismatch_from_critical_deg=max_offset,
        mirror_error_deg=summary(mirror_errors),
        transmitted_error_deg=summary(transmit_errors),
        transmitted_error_outside_exit_band_deg=summary(stable),
        exit_band_half_width_deg=near,
        absolute_length_error=summary(lengths),
        reflection_weight_error_vs_schlick=summary(schlick),
        reflection_weight_error_vs_exact_unpolarised=summary(polarised))
    return result

def main():
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--stress',type=int,default=10000,
                      help='isolated host arithmetic probes per scene, 0 to disable')
    a=args.parse_args()
    ensure(0<=a.stress<=100000,'Use a stress count from 0 to 100000.')
    tests=list(cases())
    input_data=b''.join(INPUT.pack(*d,*n,eta) for eta in (2731,6144) for d,n,_ in tests)
    files=['lab/optics.c','lab/lab.h','lab/solids.c','lab/klein.c',
           'build/survey.inc','build/klein.inc']
    def hashes():
        return {f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest() for f in files}
    sources=hashes()
    with tempfile.TemporaryDirectory(prefix='optical-check-') as tmp:
        binary=Path(tmp)/'probe'
        compile_command=['clang','-std=c11','-O2','-fsanitize=undefined',
                         '-fno-sanitize-recover=all','-Ilab','-Ibuild','-x','c','-',
                         'lab/solids.c','lab/klein.c','-o',str(binary)]
        subprocess.run(compile_command,input=HARNESS.encode(),cwd=ROOT,check=True)
        ensure(sources==hashes(),'The source changed during compilation. Rebuild and retry.')
        b=subprocess.run([binary,str(a.stress)],input=input_data,
                         stdout=subprocess.PIPE,check=True).stdout
    roots=struct.Struct('='+str(4*(Q+1))+'I')
    ensure(len(b)==roots.size+2*OUTPUT.size*len(tests),'Incomplete numeric output.')
    for k,r in enumerate(struct.iter_unpack('=4I',b[:roots.size])):
        xs=k*k,k*k+k,k*k+k+1,k*Q
        ensure(r==tuple(round(math.sqrt(x)) for x in xs),f'Incorrect nearest integer root at {k}.')
    results=OUTPUT.iter_unpack(b[roots.size:])
    report=dict(reference_critical_angle_deg=CRITICAL,
                test_sets=dict(sweep=9001,spatial=12000,critical_band=10000),
                nearest_root_checks=4*(Q+1),ubsan_stress_probes_per_scene=a.stress,
                optics_sha256=sources[files[0]],compiled_inputs_sha256=sources,
                air_to_glass=measure(tests,results,False),
                glass_to_air=measure(tests,results,True))
    print(json.dumps(report,indent=2))
    for name in ('air_to_glass','glass_to_air'):
        mode=report[name]
        ensure(mode['classification_mismatches']==0,'TIR classification mismatch')
        ensure(mode['mirror_error_deg']['maximum']<.08,'Large mirror error')
        ensure(mode['transmitted_error_deg']['maximum']<.08,'Large transmission error')
        ensure(mode['absolute_length_error']['maximum']<.001,'Non-unit direction')
        ensure(mode['reflection_weight_error_vs_schlick']['maximum']<.006,'Large Schlick error')
if __name__=='__main__':
    main()
