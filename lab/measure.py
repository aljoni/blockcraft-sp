"""Append measured results to the release copy of the research notes."""
from pathlib import Path
import sys, json, runpy, subprocess
H=Path(__file__).resolve().parent
base=Path(sys.argv[1])
al=runpy.run_path(str(H/'album.py'))
al['main'](base)
m=json.loads((base/'manifest.json').read_text())
allrows=m['exposures']
plates=[r for r in allrows if r['preset']==3]
s=json.loads((H/'scenes.json').read_text())
clock=al['duration']
rawlog=base/'evidence/paths.log'
proc=subprocess.run([sys.executable,'-IB',str(H/'path_test.py'),'--read-log',str(rawlog)]+[str(base/'photographs'/(r['file']+'.json')) for r in allrows],check=True,capture_output=True,text=True)
(base/'evidence/matches.log').write_text('\n'.join(proc.stdout.splitlines()[1:])+'\n')
def total(k):
    return sum(r[k] for r in plates)
def maxbytes(k):
    return max(r[k] for r in allrows)
assert len(plates)==11
lines=[]
a=lines.append
a('## Exposure register')
a('')
a('Each row is a separate completed 128-sample exposure. Select a title for the native PNG or a checksum for its full receipt. Read times as hours, minutes and seconds at the emulated GBA clock, rounded once to the nearest second.')
a('')
a('| Menu | Scene | Time | Secondary | Shadow | TIR | Recipe | Pixels |')
a('|---:|---|---:|---:|---:|---:|---|---|')
for r in plates:
    n=r['scene']
    f='photographs/'+r['file']
    title=s[n]['name'].title()
    a(f"|{n+1:02d}|[{title}]({f}.png)|{r['time']}|{r['secondary_rays']:,}|{r['shadow_rays']:,}|{r['internal_reflections']:,}|{r['scene_checksum']}|[{r['framebuffer_checksum']}]({f}.json)|")
a('')
a(f"""The eleven plates together used **{clock(total('gba_seconds'))}** of emulated exposure time. They sent {total('primary_rays'):,} rays through the lens and spawned {total('secondary_rays'):,} secondary paths, including {total('depth_limits'):,} terminations at depth eight. Direct visibility accounted for {total('shadow_rays'):,} shadow rays. An additional {total('visibility_rays'):,} local occlusion rays were issued on jade or marble. TIR counts total internal reflection events on camera paths. The caustic light pass has its own counters.

A primary ray is one call from the camera. A secondary count includes a recursive invocation which returns terminal environment light at the depth limit, so it does not necessarily imply another surface test. A shadow count means the selected light was in the front hemisphere and a visibility test was sent towards it.

Across all {len(allrows)} archived exposures, the largest observed system stack watermark was **{maxbytes('stack_bytes'):,} bytes** of 5,632 with {5632-maxbytes('stack_bytes'):,} bytes remaining. The interrupt watermark reached {maxbytes('irq_bytes')} of 408 bytes. Sentinels cannot prove the absence of deeper unexercised paths. The capture worker checks both bottom guards.

Each refresh represents 280,896 cycles at 16,777,216 Hz. Exposure time includes the light pass, rendering and restoring the progress strip. It excludes menu navigation, deliberate pauses and hashing the final framebuffer. The estimates are precise to the display interval. The host ran several emulators concurrently. Host wall times in the receipts are useful for repeating this experiment on the same machine and are separate from the GBA measurements.""")
a('')
a('### What changes with more samples?')
a('')
a('Tidelight is the common reference. Differences compare all 115,200 five-bit channel values with the uniform 128-sample run. An average error of 1 would mean one code value on the 0–31 display scale. The clocks are measured separately for each run.')
a('')
a('| Setting | Primary | Time | Pixels differing | Mean absolute error | RMS error | Peak |')
a('|---|---:|---:|---:|---:|---:|---:|')
study=[r for r in allrows if r['scene']==0]
assert len(study)==5
for r in study:
    d=m['tidelight_rgb555_errors'][r['file']]
    a(f"|{('Proof','Study','Print','Plate','Auto')[r['preset']]}|{r['primary_rays']:,}|{r['time']}|{d['different_pixels']:,}|{d['mean_absolute']:.4f}|{d['rms']:.4f}|{d['peak']}|")
ref,auto=study[3:5]
a('')
a(f"""Auto refined {auto['refined_pixels']:,} of 38,400 pixels. That saved {1-auto['primary_rays']/ref['primary_rays']:.1%} of primary rays and {1-auto['gba_seconds']/ref['gba_seconds']:.1%} of emulated time in this composition. The costs differ because selected pixels tend to need more geometry tests. The mask cannot guarantee the same picture. For finished photographs the uniform setting keeps comparisons straightforward.

The host diagnostic reproduced all {len(allrows)} receipt checksums with matching primary, secondary, shadow, hit, total reflection, light launch, deposit and terminal-path counts. For the adaptive run it completed one pixel at a time, while the ARM program traversed the whole image once per pass. The test is a cross-check of integer behaviour and scheduling. Only mGBA supplied the raw image files.

## Reproducing the experiment

Open [the gallery](index.html) locally and use Compare proof to inspect each plate. The [manifest](manifest.json) links the exposure information by filename. Use the [research build guide](source/lab/README.md) and [capture procedure](source/lab/capture.md) in the supplied source tree. Additional numerical detail appears in [solids](source/lab/solids.md) and [Klein geometry](source/lab/klein.md). The evidence folder includes compiler information, link map, original Cinema baseline, numerical results, interruption tests and the independent rebuild log.

**Research cartridge SHA-256**
`{m['rom_sha256']}`

**First physical check, if commissioned later.** Verify that exact ROM, then start on menu 01 with Proof and press A. Use Select after it finishes. Compare the ID and pixel code to 6ADB1C43 and C8C025D9. Record the display interval estimate and a separate wall time. Test B then A on a second Proof. Confirm the picture survives toggling Select. Return with B. Record any discrepancy before attempting a longer exposure. No physical verification of this research build is claimed.""")
text=(H/'Research.md').read_text()
address=text.index('## A terrace')
text=text[:address]+'[Open the local gallery](index.html) · [Exposure register](#exposure-register) · [Reproduction](#reproducing-the-experiment)\n\n![Tidelight, a sunset study of glass and polished metal](photographs/tidelight-4x.png)\n\n'+text[address:]
text=text.replace('### What does transparent', '![The Fold](photographs/the-fold.png) ![Veil](photographs/veil.png)\n\n### What does transparent')
text=text.replace('### The light travelling', '![Prism](photographs/prism.png) ![Mercury](photographs/mercury.png)\n\n### The light travelling')
text=text.replace('## The cost of a longer look','![The focused deposit in Fire on Stone](photographs/fire-on-stone.png) ![Finite aperture in Darkroom](photographs/darkroom.png)\n\n## The cost of a longer look')
(base/'Report.md').write_text(text+'\n'+'\n'.join(lines)+'\n')
runpy.run_path(str(H/'report_html.py'))['write_report'](base)
