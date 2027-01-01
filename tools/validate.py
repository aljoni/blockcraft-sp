"""Private release audit. Can run on either rebuilt sources or the production archive."""
import argparse, hashlib, json, subprocess, sys, time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import farm, produce, cut, rgb555
from farm import require, load, sha

def verify_media(reel):
    root=Path('media')
    seen={}
    high=[0,0]
    captured=cycles=0
    for group,ids in produce.jobs.items():
        folder=root/group
        q=load(folder/'queue.json')
        preset=produce.presets.get(group,group)
        require(q['frames']==sorted(ids) and q['rom_sha256']==reel.identifier and
                q['preset']==preset and q['done']==len(ids) and not any(q[k] for k in
                ('paused','failed','active','errors')),group+' queue')
        unique=set()
        for n in sorted(ids):
            require(farm.validate(folder,n,reel,preset),f'{group} failed frame {n}')
            r=load(farm.files(folder,n)[3])
            require(not r['refused'] and not r['collisions'],f'{group} shot fault at {n}')
            key=(r['world_state_sha256'],r['pose_hex'])
            require(seen.setdefault(n,key)==key,f'cross-pass drift at {n}')
            unique.add(r['framebuffer_sha256'])
            cycles+=r['emulated_cycles']
            high=[max(k,r[i]) for k,i in zip(high,('stack','irq'))]
            captured+=1
            if captured%20==0: time.sleep(.03)
        if group=='sunrise':require(len(unique)==600,'duplicate exposure')
        print('PASS',group,len(ids),'receipts, raw, PNG, pose and state;',len(unique),'unique images',flush=True)
    print(captured,'captures at',len(seen),'timeline positions,',cycles,'GBA cycles. Observed stack maxima',*high)
    for name,edit in produce.edit.items():
        spec=load(root/(name+'.json'))
        require(all(spec[k]==v for k,v in edit.items()),'edit mismatch')
        records=[]
        pixels=hashlib.sha256()
        for group,a,b,c in edit['cuts']:
            for i in range(a,b,c):
                raw,_,_,record=farm.files(root/group,i)
                records.append([str(record.relative_to(root)),sha(record.read_bytes())])
                pixels.update(rgb555.rgb(raw.read_bytes()))
        require(spec['records']==records and spec['master_rgb_sha256']==pixels.hexdigest(),'master input')
        movie=root/(name+'.mkv')
        cut.probe(movie,len(records))
        rate=cut.probe(root/(name+'.mp4'),len(records)+spec['head']+spec['tail'])
        require(rate=='%d/%d'%tuple(edit['fps']),'screening fps')
        dec=subprocess.Popen(cut.ff+['-i',str(movie),'-f','rawvideo','-pix_fmt','rgb24','-threads','1','-'],stdout=subprocess.PIPE)
        result=hashlib.sha256()
        for data in iter(lambda: dec.stdout.read(1024*1024),b''): result.update(data)
        require(dec.wait()==0 and result.digest()==pixels.digest(),'lossless master diverged')
        print('PASS',name,len(records),'lossless native frames decoded, exact order and RGB, silent video',rate)
    print('PASS production audit')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--media',action='store_true')
    opt=parser.parse_args()
    subprocess.run(['shasum','-a','256','-c','SHA256SUMS'],check=True)
    subprocess.run([sys.executable,'-IB','tools/rom.py','OpenSP-Cinema.gba'],check=True)
    reel=farm.Reel(Path('OpenSP-Cinema.gba'))
    require(reel.image==Path('OpenSP.gba').read_bytes()+Path('build/A-World-Awakens.oscn').read_bytes(),'attachment')
    for row in Path('reports/v03/SHA256SUMS').read_text().splitlines():
        h,path=row.split()
        if path.endswith('.ospk'):require(sha(Path(path).read_bytes())==h,path)
    print('PASS original ten packs, reel, proofs and ROM',reel.identifier)
    if opt.media:verify_media(reel)
