import sys,struct
from pathlib import Path
sys.path.insert(0,str(Path('tools').resolve()))
from diffstate import first
raw=Path('media/stills/09390.state').read_bytes()
assert first(raw,Path('media/plus/09390.state').read_bytes()) is None
for word,name in [(3,'tick'),(7,'player.x'),(19,'scripts.seed'),(25,'vm[0].rng'),(29,'vm[0].state[0]'),(45,'vm[0].timer[0].due'),(54,'vm[1].packCRC'),(-1,'edits[353]')]:
    copy=bytearray(raw)
    copy[word*4]^=1
    change=first(raw,copy)
    assert change[0]==name,(change,name)
print('PASS eight named divergences and exact Film vs Experiment+ state')
