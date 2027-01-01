"""Bounded review jobs. No full-feature queue. Work stays within media/."""
import argparse,json,subprocess,sys
from pathlib import Path
edit=json.loads(Path('cinema/edit.json').read_text())
anchors=[0,1210,2099,2770,4120,5930,7490,8200,8850,9140,9390,9630,9910,10890,11500,12330,12599]
jobs={}
for v in edit.values():
    for name,a,b,c in v['cuts']:
        jobs.setdefault(name,set()).update(range(a,b,c))
for group in ['animatic','handoff','draft','stills','depth','normals','ultra']:
    jobs.setdefault(group,set()).update(anchors)
jobs['plus']={9390}
# Include the matched unblurred pass on the focus-pull interval.
jobs['story'].update(jobs['pull'])
presets={'pull':'ultra','story':'film','sunrise':'film','stills':'film','animatic':'preview','handoff':'gameplay'}
def main():
    p=argparse.ArgumentParser()
    p.add_argument('queues',nargs='+',choices=list(jobs))
    p.add_argument('--workers',default='auto',choices=['auto','1','2'])
    a=p.parse_args()
    media=Path('media')
    media.mkdir(exist_ok=True)
    timing=Path('build/timing.json').read_bytes()
    if (media/'timing.json').exists() and (media/'timing.json').read_bytes()!=timing:
        sys.exit('Archive existing media first. Timing changed.')
    (media/'timing.json').write_bytes(timing)
    for group in a.queues:
        frames=','.join(map(str,sorted(jobs[group])))
        if group=='sunrise':frames='9120:9720'
        out=media/group
        subprocess.run([sys.executable,'-IB','tools/farm.py','render','--out',str(out),
            '--frames',frames,'--preset',presets.get(group,group),'--workers',a.workers,
            '--dashboard','media/index.html'],check=True)
        if (out/'PAUSE').exists():break
if __name__=='__main__':main()
