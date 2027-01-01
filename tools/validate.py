"""Local integrity checks for the package before exporting the release."""
from pathlib import Path
import hashlib,struct,re,zlib
base=Path.cwd()
for md in [Path('README.md'),*Path('reports').glob('*.md'),*Path('docs').glob('*.md')]:
    for ref in re.findall(r'\]\(([^)]+)\)',md.read_text()):
        if ref.startswith('https://'): continue
        assert (md.parent/ref.split('#')[0]).is_file(),(md,ref)
frames=sorted(Path('gallery').glob('*.png'))
for f in frames:
    b=f.read_bytes()
    assert struct.unpack('>II',b[16:24])==(240,160)
    n=struct.unpack('>I',b[33:37])[0]
    assert b[37:41]==b'IDAT'
    raw=zlib.decompress(b[41:41+n])
    assert len(raw)==160*721 and max(raw[::721])==0
    assert f.name in Path('gallery/index.html').read_text()
print(len(frames),'native captures checked. Local Markdown links present.')
image=Path('OpenSP.gba')
digest=hashlib.sha256(image.read_bytes()).hexdigest()
assert digest in Path('reports/Results.md').read_text() and digest in Path('reports/Cartridge.txt').read_text()
for q in range(5):
    report=Path(f'reports/lens-{q}.txt').read_text()
    assert f'preset {q} / {38400*[1,1,4,16,64][q]} samples' in report
print('Five complete exposures. Candidate hash agrees with reports.')
