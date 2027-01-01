"""Summarise completed film queues. No estimation of CPU cycles from host time."""
import json,statistics
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from farm import CLOCK,load,files
root=Path('media')
out=Path('reports/cinema')
workers=load(out/'workers.json')
ids=workers['frames']
lines=[]
def line(s=''):lines.append(s)
def fmt(t):
    if t>=86400:return f'{t/86400:.2f} d'
    if t>=3600:return f'{t/3600:.2f} h'
    if t>=60:return f'{t/60:.1f} min'
    return f'{t:.2f} s'
def rows(d):
    return [load(files(root/d,n)[3]) for n in load(root/d/'queue.json')['frames']]
def rate(d):
    q=load(root/d/'queue.json')
    return q['elapsed']/q['done']
line('# Can the SP make a film?')
line()
line('## Measured on the Mac')
line()
line('The pilot established composition and cost before starting a finite 600-frame shot. Timing uses monotonic wall seconds for the host and LCD counts for emulated time. Two independent mGBA 0.10.5 processes shared an ascending queue. They ran at utility QoS with no visible emulator, no external BIOS and no mixed audio output to the host. Tests used synthetic SRAM. The worker suppresses intermediate LCD presentation while leaving display timing and the ROM active.')
line()
line(f"The same [16 Film exposures](workers.json) took {workers['single_s']:.3f} s with one worker and {workers['dual_s']:.3f} s with two, including process startup, output checks and publication. This is {workers['single']:.3f} vs {workers['dual']:.3f} photos per second, a {workers['dual']/workers['single']:.2f}× speedup. Raw images and world records matched byte for byte. This short comparison does not justify an extrapolation to all cores.")
line()
line('| Queue | Frames | Active wall | Output/s | Total GBA exposure | Mean GBA seconds | Distinct buffers |')
line('|---|---:|---:|---:|---:|---:|---:|')
names=['animatic','handoff','draft','stills','ultra','plus','depth','normals','sunrise','story','pull']
allrows={}
for name in names:
    q=load(root/name/'queue.json')
    data=allrows[name]=rows(name)
    assert len(data)==q['done'] and not q['failed']
    gba=sum(r['emulated_cycles'] for r in data)/CLOCK
    line(f"| {name} | {len(data)} | {q['elapsed']:.2f} s | {len(data)/q['elapsed']:.4f} | {fmt(gba)} | {gba/len(data):.3f} | {len(set(r['framebuffer_sha256'] for r in data))} |")
line()
line('Active wall excludes time paused. The preview batch dropped to one worker after a load spike. It includes throttle and restart checks. Gameplay is a short mixed-cadence batch. Static poses, coarse lighting and projection rounding can give identical pixels even at different ticks. The entire sunrise shot consists of distinct native frames. The story row includes the unblurred reference for the whole photographic edit. The short replaces 34 of those frames with the Ultra focus pull, then switches to the moving renderer. Read [the edit list](../../cinema/edit.json) for exact sampling.')
line()
line('## Matched exposures by scene')
line()
line('Cells are measured GBA seconds from the checked ROM, excluding reconstruction. The sparse views share the same tape ticks and camera keys. The separate 128-sample production test covers frame 09390 only.')
line()
line('| Frame | Shot | Edits | Draft | Film | Ultra |')
line('|---:|---|---:|---:|---:|---:|')
for i in ids:
    rr=[next(r for r in allrows[d] if r['frame']==i) for d in ('draft','stills','ultra')]
    assert len({r['world_state_sha256'] for r in rr})==1
    line(f"| {i:05} | {rr[0]['shot']} | {rr[0]['edits']} | "+' | '.join(f"{r['emulated_cycles']/CLOCK:.2f}" for r in rr)+' |')
line()
line('## Projected Mac production time')
line()
line('Every value below is an extrapolation. Each row uses the measured mean wall cost of its named queue, including its actual worker count and throttling. Film uses the 16-exposure benchmark in both configurations. The preview and gameplay estimates are particularly sensitive to small-batch overhead. The plus estimate repeats just one difficult view. These are planning scenarios, not guarantees. Encoding, offline periods, fault recovery and competing workloads can increase totals.')
line()
line('| Preset | 12 fps × 10 s | 24 fps × 30 s | 30 fps × 60 s | 60 fps × 210 s |')
line('|---|---:|---:|---:|---:|')
rates=[('Preview mixed',rate('animatic')),('Gameplay ×2',rate('handoff')),('Draft ×1',rate('draft')),('Film ×1',1/workers['single']),('Film ×2',1/workers['dual']),('Ultra ×1',rate('ultra')),('Experiment+ ×1',rate('plus')),('Depth ×1',rate('depth')),('Normals ×1',rate('normals'))]
for title,cost in rates:
    line('| '+title+' | '+' | '.join(fmt(cost*n) for n in (120,720,1800,12600))+' |')
line()
line('| Preset • 210 s | 12 fps | 24 fps | 30 fps | 60 fps |')
line('|---|---:|---:|---:|---:|')
for title,cost in rates:
    line('| '+title+' | '+' | '.join(fmt(cost*210*n) for n in (12,24,30,60))+' |')
line()
line(f"The 0.3 benchmark scales to {4179.733*12600/86400:.1f} console days, the isolated 0.4 bridge to {2342.455*12600/86400:.1f} days, and the harder 0.4 production sunrise to {allrows['plus'][0]['emulated_cycles']/CLOCK*12600/86400:.1f} days at 60 fps for 210 s. The raw frame store alone would be 967,680,000 bytes. Allow space for the duplicate PNGs, manifests, masters and archive as well.")
line()
line('**Recommendation.** Lock the cut and cue sheet in Preview. Use Film at 60 fps for motion, reserve Ultra for actual focus pulls and test each at its working speed before committing. Experiment+ is best reserved for verifiable hero frames. Re-measure on a sustained sequence after each change to the script mix. No full-length photographic job was queued.')
(out/'Feasibility.md').write_text('\n'.join(lines)+'\n')
