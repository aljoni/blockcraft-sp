"""Local Cinema dispatcher. mGBA is the only producer of pixel or world state."""
import argparse,concurrent.futures as futures,fcntl,hashlib,json,os,queue,shutil,struct,subprocess,sys,tempfile,threading,time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import rgb555,cinema
MODES='preview draft film ultra plus depth normals gameplay'.split()
SAMPLES=(0,1,1,4,128,1,1,0)
CLOCK=16777216
def require(value,msg):
    if not value:raise ValueError(msg)
def sha(data):return hashlib.sha256(data).hexdigest()
def put(path,data):
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as tmp:
        tmp.write(data)
        tmp.flush()
        os.fsync(tmp.fileno())
    os.replace(tmp.name,path)
def write(path,obj):
    put(path,(json.dumps(obj,sort_keys=True,indent=1)+'\n').encode())
def load(path):return json.loads(path.read_text())
def parse(frames,n):
    ids=set()
    for v in frames.split(','):
        if ':' in v:
            args=list(map(int,v.split(':')))
            require(len(args) in [2,3] and args[0]>=0 and args[1]<=n and (len(args)==2 or args[2]>0),'range')
            ids.update(range(*args))
        else:ids.add(int(v))
    require(ids and min(ids)>=0 and max(ids)<n,'frame out of range')
    return sorted(ids)
def words(raw):return struct.unpack('<%dI'%(len(raw)//4),raw)
def fold(vals):
    h=2166136261
    for v in vals:h=((h^v)*16777619)&0xffffffff
    return h

class Reel:
    def __init__(self,rom):
        self.rom=rom.resolve()
        image=rom.read_bytes()
        data=image[1048576:]
        require(len(data)==1048576 and data[:4]==b'OSC4','expected Cinema ROM')
        length,crc,self.n,self.nt,self.seed,r,d,self.count,checked=words(data[4:40])
        require(1<=self.n<=32000 and 1<=self.nt<=32000 and 1<=self.count<=40 and r*d and
                length==1024+16*self.n+24*self.nt and length<=0xd0000,'invalid reel bounds')
        self.image=image
        require(checked==1 and cinema.digest(data[12:length])==crc,'unverified timeline')
        num,sig=words(data[0xd0000:0xd0008])
        records=data[0xd0008:0xd0008+num*8]
        require(num<=8190 and cinema.digest(records)==sig,'invalid proof table')
        self.proofs=dict(struct.iter_unpack('<II',records))
        self.data=data
        self.fps=[r,d]
        self.identifier=sha(image)
        self.timeline=sha(data)
        self.shots=[(words(data[i:i+4])[0],data[i+4:i+24].split(b'\0')[0].decode()) for i in range(64,64+self.count*24,24)]
    def check(self,n,state,raw):
        # Compare all five logical groups against the calibration run, independently
        # of both the receipt and the ROM's post-exposure verification.
        vals=words(state)
        l=vals[0]
        v=vals[1:l+1]
        edits=vals[l+2:]
        require(len(edits)==vals[l+1] and len(edits)<=4080,'journal')
        pose=self.data[1024+16*n:1040+16*n]
        tick=int.from_bytes(pose[10:12],'little')
        require(v[2]==tick,'clock')
        tape=1024+16*self.n+4*self.nt+20*(tick-1)
        groups=words(self.data[tape:tape+20])
        j=22+2*v[21]
        dig=[fold(v[:15]),fold((*edits,len(edits))),fold(v[15:j])]
        for _ in range(2):
            k=j+31+2*v[j+30]
            dig.append(fold(v[j:k]));j=k
        require(tuple(dig)==groups and j==l,'state diverged at tick %d: %s'%(tick,[i for i,x in enumerate(dig) if x!=groups[i]]))
        require(len(raw)==76800,'RGB555 length')
        return dict(state_id=fold(groups),world_state_sha256=sha(state),image_id=fold(memoryview(raw).cast('H')),
            framebuffer_sha256=sha(raw),rom_sha256=self.identifier,timeline_sha256=self.timeline,frame=n,
            shot=next(name for f,name in reversed(self.shots) if f<=n),tick=tick,edits=len(edits),pose_hex=pose.hex(),
            sequence=self.data[40:64].split(b'\0')[0].decode(),fps=self.fps,resolution=[240,160],seed=self.seed)
def files(out,n):
    return [out/f'{n:05}.{ext}' for ext in ['rgb555','state','png','json']]
def receipt_ok(reel,n,preset,info):
    k=MODES.index(preset)
    expected=reel.proofs.get(n|(k<<16),0)
    return (info['samples']==SAMPLES[k] and info['print_id']==expected
            and (not expected or expected==info['image_id']) and info['stack'] in range(1,5100)
            and info['irq'] in range(1,360) and 0<info['render_seconds']<86400
            and info['emulated_cycles']%280896==0 and 0<info['emulated_cycles']<=280896*info['scans'])
def validate(out,n,reel,preset):
    a,b,c,d=files(out,n)
    try:
        info=load(d)
        if not (receipt_ok(reel,n,preset,info) and info['verified'] and info['preset']==preset and info['rom_sha256']==reel.identifier):return False
        raw=a.read_bytes();state=b.read_bytes()
        if sha(raw)!=info['framebuffer_sha256'] or sha(state)!=info['world_state_sha256'] or sha(c.read_bytes())!=info['png_sha256']:return False
        return all(info.get(k)==v for k,v in reel.check(n,state,raw).items()) and c.read_bytes()==rgb555.png(raw)
    except (OSError,IndexError,ValueError,KeyError,TypeError,struct.error):return False

class Worker:
    def __init__(self,a,reel,tmp):
        self.tmp=Path(tmp)
        pin=self.tmp/'production.gba'
        put(pin,reel.image)
        self.p=subprocess.Popen([str(a.worker.resolve()),str(pin.resolve()),str(MODES.index(a.preset))],
            cwd=tmp,env={k:v for k,v in os.environ.items() if k not in ('SNAPS','CANCEL','TAKE','TRACE')},stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def get(self,n,reel,preset):
        self.p.stdin.write(str(n)+'\n');self.p.stdin.flush()
        receipt=json.loads(self.p.stdout.readline())
        a,b,_,_=files(self.tmp,n)
        raw,state=a.read_bytes(),b.read_bytes()
        a.unlink();b.unlink()
        data=reel.check(n,state,raw)
        for k in ('state_id','image_id','tick','frame','edits'):require(receipt[k]==data[k],'bad worker '+k)
        require(receipt['stack']<5100 and receipt['irq']<360,'stack margin')
        require(receipt['print_id'] in [0,data['image_id']],'different from cartridge print')
        png=rgb555.png(raw)
        return raw,state,png,dict(receipt,**data,png_sha256=sha(png),verified=True,preset=preset,
            samples=SAMPLES[MODES.index(preset)],finished_ns=time.time_ns(),worker=self.p.pid)
    def close(self):
        self.p.stdin.close();self.p.stdout.close()
        return self.p.wait()

def run(a,reel,ids):
    out=a.out
    path=out/'queue.json'
    if path.exists():
        old=load(path)
        require((old['rom_sha256'],old['preset'],old['frames'])==(reel.identifier,a.preset,ids),'queue immutable, choose new directory')
    else:old={}
    done=set(n for n in ids if validate(out,n,reel,a.preset))
    jobs=queue.Queue()
    for n in ids:
        if n not in done:jobs.put(n)
    threads=min(a.workers,max(1,jobs.qsize()))
    lock=threading.Lock()
    busy={};errors={};times=[0.0]*threads
    start=time.monotonic();resume=len(done)
    stop=threading.Event()
    def publish():
        now=time.monotonic()-start
        rate=(len(done)-resume)/max(.001,now) if len(done)>resume else old.get('throughput',0)
        write(path,dict(frames=ids,preset=a.preset,workers=threads,active=list(busy.values()),done=len(done),failed=len(errors),
            elapsed=old.get('elapsed',0)+now,throughput=rate,eta=(len(ids)-len(done))/rate if rate else None,
            paused=(out/'PAUSE').exists() or stop.is_set(),rom_sha256=reel.identifier,errors=errors,
            utilization=[round(t/max(now,.001),3) for t in times]))
    def worker(i):
        with tempfile.TemporaryDirectory(dir=out,prefix='.worker-') as tmp:
            w=None
            try:
                while not stop.is_set() and not (out/'PAUSE').exists():
                    if shutil.disk_usage(out).free<a.reserve_mib*1048576:
                        (out/'PAUSE').touch();print('reserve reached',flush=True);break
                    try:n=jobs.get_nowait()
                    except queue.Empty:break
                    with lock:busy[i]=n;publish()
                    begin=time.monotonic()
                    for attempt in range(1,4):
                        try:
                            if not w:w=Worker(a,reel,tmp)
                            raw,state,png,record=w.get(n,reel,a.preset)
                            require(receipt_ok(reel,n,a.preset,record),'invalid receipt')
                            p,s,t,u=files(out,n)
                            put(p,raw);put(s,state);put(t,png);write(u,dict(record,attempt=attempt))
                            with lock:done.add(n)
                            break
                        except (ValueError,KeyError,IndexError,OSError,struct.error) as exc:
                            if w:w.close();w=None
                            if attempt==3:
                                with lock:errors[n]=str(exc);stop.set()
                    with lock:
                        times[i]+=time.monotonic()-begin;busy.pop(i);publish()
                        if len(done)%25==0 or len(done)==len(ids):print(out,len(done),'/',len(ids),flush=True)
                        if a.limit and len(done)-resume>=a.limit:(out/'PAUSE').touch()
                    if a.rest:time.sleep(a.rest)
            finally:
                if w:require(w.close()==0,'worker postflight failed')
    publish()
    if not jobs.empty() and not(out/'PAUSE').exists():
        with futures.ThreadPoolExecutor(max_workers=threads) as pool:
            tasks=[pool.submit(worker,i) for i in range(threads)]
            try:
                while not all(t.done() for t in tasks):
                    futures.wait(tasks,timeout=4)
                    if a.dashboard:
                        import dashboard
                        dashboard.write(out.parent,a.dashboard)
            except KeyboardInterrupt:stop.set();(out/'PAUSE').touch()
            for t in tasks:t.result()
        publish()
    print({k:v for k,v in load(path).items() if k!='frames'})
    require(not errors,str(errors))

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('command',choices=['render','pause','resume','verify','status'])
    ap.add_argument('--rom',type=Path,default=Path('OpenSP-Cinema.gba'))
    ap.add_argument('--worker',type=Path,default=Path('build/capture'))
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--preset',choices=MODES)
    ap.add_argument('--frames',help='zero-based, comma separated IDs or start:end:step')
    ap.add_argument('--workers',choices=['1','2','auto'],default='1')
    ap.add_argument('--benchmark',type=Path,default=Path('reports/cinema/workers.json'))
    ap.add_argument('--reserve-mib',type=int,default=4096)
    ap.add_argument('--limit',type=int,default=0,help='pause after this many new frames')
    ap.add_argument('--rest',type=float,default=.015)
    ap.add_argument('--dashboard',type=Path)
    a=ap.parse_args()
    out=a.out;out.mkdir(parents=True,exist_ok=True)
    path=out/'queue.json'
    if a.command=='pause': (out/'PAUSE').touch();return
    if a.command=='status':print({k:v for k,v in load(path).items() if k!='frames'});return
    with (out/'.lock').open('a') as f:
        fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
        reel=Reel(a.rom)
        if path.exists():
            s=load(path);a.preset=a.preset or s['preset']
        require(a.preset and (a.frames or path.exists()),'supply --frames and --preset to create queue')
        ids=parse(a.frames,reel.n) if a.frames else s['frames']
        require(ids and all(type(n)==int and 0<=n<reel.n for n in ids) and sorted(set(ids))==ids,'corrupt IDs')
        if a.command=='verify':
            invalid=[n for n in ids if not validate(out,n,reel,a.preset)]
            require(not invalid,'invalid frames '+str(invalid[:20]))
            print('PASS',out,len(ids),'canonical states, RGB555 and lossless PNG');return
        if a.command=='resume':(out/'PAUSE').unlink(missing_ok=True)
        require(a.rest>=0 and a.reserve_mib>=128,'resources')
        if a.workers=='auto':
            a.workers=1
            if a.benchmark.exists():
                b=load(a.benchmark)
                if b['rom_sha256']==reel.identifier and b['dual']>b['single']*1.2 and os.getloadavg()[0]<.85*(os.cpu_count() or 1):
                    a.workers=2
        a.workers=int(a.workers)
        run(a,reel,ids)
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,KeyError) as e:sys.exit('farm: '+str(e))
