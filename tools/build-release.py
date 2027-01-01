"""Export committed files, unpack source in a fresh directory, rebuild and compare."""
import hashlib,pathlib,subprocess as sp,zipfile,tempfile,os,shutil
P=pathlib.Path
def run(*a,**kw):return sp.run(a,check=True,**kw)
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert P('src/camera.c').exists()
run('git','diff','--quiet','HEAD','--')
run('python3','-IB','tools/validate.py')
run('shasum','-a','256','-c','SHA256SUMS')
out=P('release');out.mkdir(exist_ok=True)
P('build').mkdir(exist_ok=True)
prefix='OpenSP/'
source=out/'OpenSP-source.zip'
full=out/'OpenSP-Estuary.zip'
for path,parts in [(source,['Makefile','LICENSE','NOTICE','README.md','src','tools','tests','docs','gallery','reports','.gitignore']), (full,[])]:
    run('git','archive','--format=zip','--prefix='+prefix,'-o',str(path),'HEAD',*parts)
with tempfile.TemporaryDirectory(dir='build') as d:
    with zipfile.ZipFile(source) as z:z.extractall(d)
    root=P(d)/'OpenSP'
    assert not (root/'OpenSP.gba').exists()
    ld=os.environ.get('LDARM',str(P('.local/zig-macos-aarch64-0.13.0/zig').resolve())+' ld.lld')
    with (out/'Rebuild.txt').open('w') as log:
        print('Source SHA256',digest(source),file=log,flush=True)
        run('make','-s','-j1','LDARM='+ld,cwd=root,stdout=log)
        assert (root/'OpenSP.gba').read_bytes()==P('OpenSP.gba').read_bytes()
        print('PASS fresh source archive build identical byte for byte.',file=log)
with zipfile.ZipFile(full) as z:
    assert not z.testzip() and z.read(prefix+'OpenSP.gba')==P('OpenSP.gba').read_bytes()
shutil.copyfile('OpenSP.gba',out/'OpenSP.gba')
bundle=out/'OpenSP-history.bundle'
run('git','bundle','create',str(bundle),'--all')
run('git','bundle','verify',str(bundle))
files=[out/'OpenSP.gba',source,full,bundle,out/'Rebuild.txt']
(out/'SHA256SUMS').write_text(''.join(digest(f)+'  '+f.name+'\n' for f in files))
run('shasum','-a','256','-c','SHA256SUMS',cwd=out)
