"""Check published research data without launching an emulator or rendering images."""
from pathlib import Path
import hashlib, json, struct, re
base=Path(__file__).resolve().parents[1]
root=base/'docs/research'
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
m=json.loads((root/'manifest.json').read_text())
rom='fe6ca237032121c8f24c4cd27c9287b3a2e020331d4c06d3b53adda0b7fae6c7'
assert m['rom_sha256']==rom and not m['hardware_verified']
assert digest(base/'lab/scenes.json')==m['scene_file_sha256']
ref=json.loads((root/'evidence/release-refraction.json').read_text())
for key,val in ref['compiled_inputs_sha256'].items():
    if key.startswith('lab/'):assert digest(base/key)==val,key
data=m['exposures']
assert len(data)==len({(r['scene'],r['preset']) for r in data})==27
gallery=(root/'README.md').read_text()
report=(root/'Report.md').read_text()
main=(base/'README.md').read_text()
for name in ['veil','the-fold','darkroom','mercury']:
    assert f'docs/research/plates/{name}.png' in main
for f in re.findall(r'<img src="([^"]+)"',main):
    assert (base/f).is_file()
for r in data:
    assert r['verified'] and r['rom_sha256']==rom and r['resolution']==[240,160]
    assert r['emulated_cycles']==r['exposure_refreshes']*280896
    assert r['gba_seconds']==r['emulated_cycles']/16777216
    assert r['primary_rays']==r['meter'][17]==r['meter'][5]
    assert r['framebuffer_checksum']==f"{r['meter'][11]:08X}"
plates=[r for r in data if r['preset']==3]
assert [r['scene'] for r in plates]==list(range(11))
assert {p.stem for p in (root/'plates').glob('*.png')}=={r['file'] for r in plates}
for r in plates:
    p=root/'plates'/(r['file']+'.png')
    assert digest(p)==r['png_sha256']
    assert struct.unpack('>II',p.read_bytes()[16:24])==(240,160)
    assert r['primary_rays']==240*160*128 and r['sample_cap']==128
    assert p.name in gallery and r['framebuffer_checksum'] in report
for field,value in [('primary_rays',54067200),('secondary_rays',71153601),('shadow_rays',37131738)]:
    assert sum(r[field] for r in plates)==value and f'{value:,}' in main
assert round(sum(r['gba_seconds'] for r in plates))==64547
print('PASS R1 source hashes, 11 native plates, 27 receipts and emulated totals')
