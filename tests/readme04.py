"""Check documentation targets and the original screenshot files without networking."""
import hashlib
from pathlib import Path
import re
import struct

root = Path(__file__).resolve().parents[1]
readme = (root / 'README.md').read_text()
sections = re.findall(r'^## (.+)$', readme, re.M)
assert sections[:2] == ['A World Awakens', 'Reproduce it yourself']
assert readme.index('> [!NOTE]') < readme.index('Download the latest playable') < readme.index('![Sunrise')
for target in re.findall(r'\]\((#[^)]+)\)', readme):
    assert target[1:] in [s.lower().replace(' ', '-') for s in sections], target
docs = [f for f in root.glob('*.md')]
for d in ('docs', 'reports', 'mods', 'cinema', 'lab'):
    docs.extend((root / d).rglob('*.md'))
checked = 0
for doc in docs:
    text = re.sub(r'```.*?```|`[^`\n]*`', '', doc.read_text(), flags=re.S)
    for path in re.findall(r'!?\[[^\]\n]+\]\(([^)\n]+)\)', text):
        if path.startswith(('https://', 'http://', '#', 'mailto:')):
            continue
        target = (doc.parent / path.split('#')[0]).resolve()
        assert root in target.parents and target.exists(), (doc, path)
        checked += 1
assets = root / 'docs' / 'assets'
names = set()
for line in (assets / 'SHA256SUMS').read_text().splitlines():
    digest, name = line.split()
    data = (assets / name).read_bytes()
    assert hashlib.sha256(data).hexdigest() == digest, name
    assert data[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II', data[16:24]) == (240, 160)
    names.add(name)
assert names == set(re.findall(r'!\[[^\]]+\]\(docs/assets/([^)]+)\)', readme))
assert names == {p.name for p in assets.glob('*.png')}
print(f'PASS {len(docs)} documents, {checked} local targets, {len(names)} native PNGs and README navigation')

import runpy
runpy.run_path(str(root/'tests/research01.py'))
