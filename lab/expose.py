"""Drive a local mGBA worker and archive the ROM's native 240 x 160 image."""
import argparse, contextlib, fcntl, hashlib, json, os, signal, struct
import subprocess, tempfile, time, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WORKER = ROOT/'build/labgrab'
HZ = 16777216
SWEEP = 280896
N = 240*160
MAGIC = 0x42564c31

def sha(data):
    return hashlib.sha256(data).hexdigest()

def require(ok, msg):
    if not ok:
        raise SystemExit(msg)

def document(info):
    return (json.dumps(info, indent=2, sort_keys=True)+'\n').encode()

def atomic(path, data):
    with tempfile.NamedTemporaryFile(prefix='.lab-',dir=path.parent,delete=False) as f:
        name = f.name
        try:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
            f.close()
            os.replace(name,path)
        finally:
            Path(name).unlink(missing_ok=True)

def rows(raw, scale):
    """Expand 5-bit channels. Integer pixel replication only, filter byte zero."""
    def channel(c):
        x = c&31
        return (x<<3)|(x>>2)
    pixels = [bytes((channel(c),channel(c>>5),channel(c>>10)))*scale
              for c, in struct.iter_unpack('<H',raw)]
    return b''.join((b'\0'+b''.join(pixels[i:i+240]))*scale for i in range(0,N,240))

def png(raw, scale):
    def chunk(tag, data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    scan = rows(raw,scale)
    header = struct.pack('>II5B',240*scale,160*scale,8,2,0,0,0)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(scan,6))+chunk(b'IEND',b'')

def digest(raw):
    require(len(raw)==N*2, 'Invalid RGB555 sample count.')
    h = 2166136261
    for c, in struct.iter_unpack('<H',raw):
        require(c<=32767, 'Bad RGB555 high bit.')
        h = ((h^c)*16777619)&0xffffffff
    return h

def suffix(prefix, ext):
    return Path(str(prefix)+ext)

def counters(m):
    """Quantised exposure duration, measured in whole emulated refresh intervals."""
    require(len(m)==32 and m[0]==MAGIC and m[2]==3 and m[8]==N and m[16]==N and
            0<=m[4]<=4 and m[13]==m[18]==(1,4,24,128,128)[m[4]] and 0<=m[23]<=N and
            m[5]==m[17]==(24*N+104*m[23] if m[4]==4 else N*m[13]), 'Incomplete photograph.')
    return dict(scene=m[3], preset=m[4], scene_checksum=f'{m[10]:08X}',
                framebuffer_checksum=f'{m[11]:08X}',seed=m[12],
                sample_cap=m[13],refined_pixels=m[23],visibility_rays=m[24],light_paths=m[19],deposits=m[21],depth_limits=m[22],hits=m[14],internal_reflections=m[15],
                primary_rays=m[5],secondary_rays=m[6],shadow_rays=m[7],
                exposure_refreshes=m[9],emulated_cycles=SWEEP*m[9],gba_seconds=SWEEP*m[9]/HZ,
                clock_hz=HZ,cycles_per_refresh=SWEEP,resolution=[240,160])

def verify(prefix):
    info = json.loads(suffix(prefix,'.json').read_bytes())
    raw = suffix(prefix,'.rgb555').read_bytes()
    require(sha(raw)==info['framebuffer_sha256'] and digest(raw)==info['meter'][11],
            'Native buffer or ROM checksum differs.')
    require(all(info.get(k)==v for k,v in counters(info['meter']).items()), 'Invalid receipt.')
    for scale, ext, field in [(1,'.png','png_sha256'), (4,'-4x.png','review_sha256')]:
        data = suffix(prefix,ext).read_bytes()
        # Compare the actual RGB rows. zlib versions need not produce identical streams.
        require(sha(data)==info[field] and data[:8]==b'\x89PNG\r\n\x1a\n' and
                data[16:24]==struct.pack('>II',240*scale,160*scale) and
                data[37:41]==b'IDAT' and zlib.decompress(data[41:-16])==rows(raw,scale),
                'Export differs from native file: '+ext)
    return info

def compare(prefix, other):
    info = verify(prefix)
    ref = verify(other)
    for name in ('rom_sha256','scene','preset','scene_checksum','seed','primary_rays',
                 'secondary_rays','shadow_rays','hits','internal_reflections','framebuffer_sha256'):
        require(info[name]==ref[name], 'Divergence in '+name)
    require(suffix(prefix,'.rgb555').read_bytes()==suffix(other,'.rgb555').read_bytes(),
            'RGB555 buffers differ.')
    print('Matched scene, ray counts and all 76,800 native bytes. Exposure scans',
          info['exposure_refreshes'],ref['exposure_refreshes'])

def archive(prefix, info, raw, m):
    info.update(counters(m))
    h = digest(raw)
    require(m[11]==h,'Native checksum mismatch.')
    png1, png4 = png(raw,1), png(raw,4)
    info.update(framebuffer_sha256=sha(raw),png_sha256=sha(png1),review_sha256=sha(png4),verified=True)
    for ext,data in [('.rgb555',raw),('.png',png1),('-4x.png',png4),('.json',document(info))]:
        atomic(suffix(prefix,ext),data)
    print(f"Completed {prefix}.png, scene {m[10]:08X}, image {h:08X}, "
          f"{m[5]:,} primary rays, {info['gba_seconds']:.3f} emulated seconds.",flush=True)

def run(a):
    prefix = a.prefix
    checkpoint = suffix(prefix,'.checkpoint')
    receipt = suffix(prefix,'.json')
    rom = a.rom.read_bytes()
    ident = dict(format='BVLAB1',rom_sha256=sha(rom),scene=a.scene,preset=a.preset)
    if receipt.exists():
        info = verify(prefix)
        require(all(info.get(k)==v for k,v in ident.items()), 'Different exposure already under this prefix.')
        print('Verified existing exposure',prefix)
        return
    if a.verify:
        raise SystemExit('Missing completed receipt.')
    ident.update(worker_sha256=sha(WORKER.read_bytes()),full_lcd=a.full_lcd)
    state, prior, elapsed, restores = b'',0,0,0
    old = None
    if checkpoint.exists():
        blob = checkpoint.read_bytes()
        require(sha(blob[64:]).encode()==blob[:64], 'Checkpoint checksum mismatch. File preserved.')
        header,state = blob[64:].split(b'\n',1)
        old = json.loads(header)
        require(state and old.get('meter',[])[:1]==[MAGIC] and old['meter'][2]==2,
                'Incomplete checkpoint. File preserved.')
        require(all(old.get(k)==v for k,v in ident.items()), 'Checkpoint identity mismatch. File preserved.')
        prior, elapsed, restores = old['total_scans'],old['host_seconds'],old['restores']+1
        print(f"Restoring {checkpoint} at {old['meter'][5]:,} samples.",flush=True)
    else:
        require(not any(suffix(prefix,x).exists() for x in ('.rgb555','.png','-4x.png')),
                'Unclaimed output files already present. Choose a different prefix.')
    # A development rebuild can truncate a memory-mapped ROM during a long exposure.
    # Run the exact bytes we hashed on a private inode instead.
    with tempfile.TemporaryDirectory(prefix='lab-rom-') as directory:
        image = Path(directory)/'Beyond.gba'
        image.write_bytes(rom)
        command = [WORKER,image,a.scene,a.preset,a.checkpoint_every,a.stop_at,a.pause_at,
                   int(a.full_lcd),len(state)]
        capture(a,command,ident,checkpoint,state,old,prior,elapsed,restores)

def capture(a,command,ident,checkpoint,state,old,prior,elapsed,restores):
    prefix = a.prefix
    start = time.monotonic()
    process = subprocess.Popen(list(map(str,command)),stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def stop(sig, _):
        with contextlib.suppress(ProcessLookupError):
            process.send_signal(signal.SIGTERM)
    signal.signal(signal.SIGINT,stop)
    signal.signal(signal.SIGTERM,stop)
    ended = interrupted = False
    try:
        if state:
            process.stdin.write(state)
        process.stdin.close()
        while True:
            line = process.stdout.readline()
            if not line:
                break
            kind,*vals = line.decode().split()
            scans,stack,irq,size,*m = map(int,vals)
            require(len(m)==32 and m[0]==MAGIC and m[3:5]==[a.scene,a.preset] and 0<=size<=2000000,
                    'Invalid telemetry.')
            data = process.stdout.read(size)
            require(len(data)==size,'Truncated worker output.')
            if kind=='resume':
                require(old and m==old['meter'], 'Checkpoint telemetry diverged.')
            info = dict(ident,meter=m,stack_bytes=stack,irq_bytes=irq,total_scans=prior+scans,
                        host_seconds=elapsed+time.monotonic()-start,restores=restores)
            if kind=='complete':
                archive(prefix,info,data,m)
                verify(prefix)
                checkpoint.unlink(missing_ok=True)
                ended = True
            elif kind in ('checkpoint','interrupted'):
                require(m[2]==2 and size>0,'Bad checkpoint.')
                body = json.dumps(info,sort_keys=True).encode()+b'\n'+data
                atomic(checkpoint,sha(body).encode()+body)
                fraction = (m[5]/m[17] if m[17] else m[8]/N)
                eta = info['host_seconds']*(1-fraction)/fraction if fraction else float('inf')
                print(f"{kind} {prefix} {100*fraction:.1f}% {m[5]:,} samples, "
                      f"{info['host_seconds']:.1f}s elapsed, ~{eta:.0f}s remaining",flush=True)
                if kind=='interrupted':
                    ended = interrupted = True
            elif kind in ('start','resume','pause','unpause'):
                print(f"{kind} {prefix} scene {a.scene} preset {a.preset} at scan {scans}",flush=True)
            else:
                raise SystemExit('Unexpected worker output.')
        require(process.wait()==0 and ended, 'Capture did not complete. Last intact checkpoint preserved.')
        if interrupted and not a.stop_at:
            raise SystemExit(130)
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom',type=Path)
    parser.add_argument('scene',type=int,choices=range(128),metavar='scene',help='zero-based menu index')
    parser.add_argument('preset',type=int,choices=range(5),help='zero-based quality index')
    parser.add_argument('prefix',type=Path,help='output path without extension')
    parser.add_argument('--checkpoint-every',type=int,default=8192,metavar='SCANS',
                        help='checkpoint interval in emulated refreshes (8192 by default)')
    parser.add_argument('--stop-at',type=int,default=0,metavar='SCANS',
                        help='checkpoint and exit after this many active refreshes in this run')
    parser.add_argument('--pause-at',type=int,default=0,metavar='SCANS',
                        help='press B, check the sample count stays still and resume via A')
    parser.add_argument('--full-lcd',action='store_true',help='keep mGBA display presentation enabled')
    parser.add_argument('--compare',type=Path,help='also check against another completed prefix')
    parser.add_argument('--verify',action='store_true',help='check an existing exposure, read only')
    a = parser.parse_args()
    require(a.checkpoint_every>0 and min(a.stop_at,a.pause_at)>=0,'Invalid scan interval.')
    if a.verify:
        run(a)
        if a.compare:
            compare(a.prefix,a.compare)
        return
    a.prefix.parent.mkdir(parents=True,exist_ok=True)
    # A stable lock inode prevents concurrent writers on the same prefix.
    with suffix(a.prefix,'.lock').open('a') as lock:
        try:
            fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit('Another worker owns this prefix.')
        run(a)
        if a.compare:
            compare(a.prefix,a.compare)
if __name__=='__main__':
    main()
