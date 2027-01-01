"""Build a private handoff from a clean tagged checkout. No publication or media creation."""
import argparse, hashlib, json, os, shutil, subprocess as sp, sys, tempfile, zipfile
from pathlib import Path
sys.path.insert(0,str(Path('tools').resolve().parent))
import farm, produce
from farm import require,sha

NAME='OpenSP-Cinema-0.4.0'
TAG='cinema-0.4.0'
PREFIX=NAME+'/'
ZIG=Path('.local/zig-macos-aarch64-0.13.0/zig').resolve()
def git(*args):
    return sp.check_output(['git',*args],text=True).strip()
def digest(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for part in iter(lambda:f.read(1024**2),b''):h.update(part)
    return h.hexdigest()
def source(out,revision):
    archive=out/(NAME+'-source.zip')
    git('archive','--format=zip','--prefix='+PREFIX,'-o',str(archive),revision)
    with tempfile.TemporaryDirectory(dir='build') as tmp:
        with zipfile.ZipFile(archive) as z:z.extractall(tmp)
        work=Path(tmp)/NAME
        require(not (work/'build').exists() and not (work/'OpenSP.gba').exists(),'unexpected generated files')
        with (out/'Rebuild.txt').open('w') as log:
            print('Archive',digest(archive),'commit',revision,file=log,flush=True)
            for cmd in (['make','-j1','cinema','LDARM='+str(ZIG)+' ld.lld'],
                        [sys.executable,'-IB','tools/validate.py'],
                        ['make','-j1','test','optics']):
                sp.run(cmd,cwd=work,stdout=log,stderr=sp.STDOUT,check=True)
            for row in Path('SHA256SUMS').read_text().splitlines():
                expected,name=row.split()
                require(digest(work/name)==expected==digest(Path(name)),name+' differs')
            print('PASS independent source rebuild, matched engine, cartridge, empty bank, twelve packs and reel',file=log)
    return archive

def production():
    root=Path('media')
    paths=[root/'timing.json',root/'index.html']
    for name in produce.edit:
        paths.extend(root/(name+'.'+s) for s in ['mkv','mp4','json'])
    for group,ids in produce.jobs.items():
        paths.append(root/group/'queue.json')
        for n in sorted(ids):paths.extend(farm.files(root/group,n))
    meta=dict(rom_sha256=digest(Path('OpenSP-Cinema.gba')),reel_sha256=digest(Path('build/A-World-Awakens.oscn')),
              timing='timing.json',edits=list(produce.edit),queues=list(produce.jobs),captures=sum(map(len,produce.jobs.values())),
              sha256={p.relative_to(root).as_posix():digest(p) for p in paths})
    farm.write(root/'manifest.json',meta)
    return paths+[root/'manifest.json']

def assemble(out,archive,revision,old):
    require(git('rev-parse',TAG+'^{commit}')==revision,'expected release tag on HEAD')
    require(digest(old)==Path('reports/v03/SHA256SUMS').read_text().split()[0],'comparison ROM')
    bundle=out/(NAME+'.bundle')
    git('bundle','create',str(bundle),'--all')
    git('bundle','verify',str(bundle))
    movies=production()
    files=[Path(row.split()[1]) for row in Path('SHA256SUMS').read_text().splitlines()]
    for p in files:
        if p.suffix in ['.ospk','.oscn']:shutil.copyfile(p,out/p.name)
    shutil.copyfile('OpenSP-Cinema.gba',out/(NAME+'.gba'))
    full=out/(NAME+'.zip')
    with zipfile.ZipFile(full,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=1) as z:
        with zipfile.ZipFile(archive) as src:
            for f in src.namelist():
                if not f.endswith('/'):z.writestr(f,src.read(f))
        for p in files+movies:z.write(p,PREFIX+p.as_posix())
        z.write(old,PREFIX+'comparison/OpenSP-World-Optics-0.3.0.gba')
        for f in (bundle,out/'Rebuild.txt'):z.write(f,PREFIX+f.name)
    with zipfile.ZipFile(full) as z:
        require(z.testzip() is None and len(z.namelist())==len(set(z.namelist())),'archive verification')
    sums=''.join(f'{digest(p)}  {p.name}\n' for p in sorted(out.iterdir()) if p.is_file() and p.name!='SHA256SUMS')
    (out/'SHA256SUMS').write_text(sums)
    sp.run(['shasum','-a','256','-c','SHA256SUMS'],cwd=out,check=True)
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--out',type=Path,default=Path('release'))
    ap.add_argument('--baseline',type=Path,default=Path('.local/original.gba'))
    ap.add_argument('--source-only',action='store_true')
    a=ap.parse_args()
    require(not git('status','--porcelain'),'clean checkout required')
    a.out.mkdir(parents=True,exist_ok=True)
    require(not any(a.out.iterdir()),'use an empty output directory')
    revision=git('rev-parse','HEAD')
    if not a.source_only:sp.run([sys.executable,'-IB','tools/validate.py','--media'],check=True)
    archive=source(a.out,revision)
    if not a.source_only:assemble(a.out,archive,revision,a.baseline)
