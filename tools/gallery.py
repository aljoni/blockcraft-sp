from pathlib import Path
from html import escape
root=Path('gallery')
groups=[
 ('The crossing','From the first lookout to the far bank. These frames were collected during the continuous gameplay recording.',
  'welcome outlook west dig timber dug materials beacon camp pause guide archive deck bridge east crossing hill return evening compose progress afterglow'),
 ('The test cabin','A synthetic SRAM construction plan supplies 1,148 voxel overrides, including air. The unmodified game generates the valley, loads the blocks and develops the picture. The starter world has a bridge and no cabin.',
  'shelter shelter-focus shelter-print'),
 ('Instrument tests','Scripted button tests, including corrupt and unfamiliar synthetic save data.',
  'standing waterside swim settings build verified recovery restored protected volatile'),
 ('Prototype shelf','The first cube, the second ROM’s five methods and the independently preserved sandbox.',
  'cube rotated valley scalar terrain fine rapid sandbox')]
for i,name in enumerate(['Preview','Photo','Fine','Ultra','Experiment']):
    group=' '.join(f'{stage}{i}' for stage in ['compose','develop']+(['sample','half'] if i>1 else [])+['finished','stats'])
    groups.insert(i+1,(name,('Sunset' if i in (2,4) else 'Morning')+' • '+str([1,1,4,16,64][i])+' primary samples per pixel. The clean frame is the finished exposure.',group))
intro="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>OpenSP • Estuary</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0b1925;color:#f6eed9;font:16px/1.55 system-ui,sans-serif}
main{width:min(1160px,93%);margin:auto;padding:3em 0 6em}h1{font:normal clamp(44px,8vw,86px)/1 Georgia;margin:.25em 0}h2{font:normal 34px Georgia;margin:1.5em 0 .25em}
small,label,figcaption,button{font:13px/1.5 monospace;letter-spacing:.05em;color:#84e1c3}
p{max-width:700px;color:#b9cfd4}section{display:grid;gap:18px;grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr))}
figure{margin:0}img{width:100%;image-rendering:pixelated;display:block}section img{cursor:zoom-in;width:240px;max-width:100%}
figcaption{padding:.6em 0;color:#c5dadd}#stage{position:relative;width:min(720px,100%);margin-top:2em}
#done{position:absolute;inset:0;clip-path:inset(0 0 0 50%)}input{display:block;accent-color:#eed098;width:min(720px,100%);margin:1em 0}
dialog{background:#0b1925;width:min(95vw,1010px);border:1px solid #365469}dialog::backdrop{background:#061018df}button{background:transparent;border:1px solid #638e94;padding:6px 15px;cursor:pointer}button:hover{color:white}
</style><main><small>OPENSP &nbsp; / &nbsp; FIELD NOTES &nbsp; 01</small><h1>Estuary</h1><p>Two views of the same valley. Slide from a one-sample sunset to an experimental exposure with a diffuse bounce. The images come straight from mGBA at 240 × 160. This is the engine archive. The original tour and longer exposures predate the loader. See the <a style="color:#84e1c3" href="index.html">loader comparisons</a> for current measurements.</p>
<div id="stage"><img src="sample4.png" alt="First sample"><img id="done" src="finished4.png" alt="Finished sunset"></div>
<input id="compare" aria-label="Amount of first sample shown" type="range" value="50" oninput="document.getElementById('done').style.clipPath='inset(0 0 0 '+this.value+'%)'">
<label for="compare">FIRST SAMPLE &nbsp; / &nbsp; 64 SAMPLES</label>
<dialog id="zoom"><img id="detail" alt="Selected capture"><p><button onclick="this.closest('dialog').close()">Close</button></p></dialog>"""
out=[intro]
seen=set()
for title,description,items in groups:
    out.append('<h2>'+title+'</h2><p>'+description+'</p><section>')
    for key in items.split():
        assert (root/(key+'.png')).is_file(),key
        seen.add(key)
        caption=key.replace('-',' ').upper()
        out.append(f'<figure><a href="{key}.png" onclick="document.getElementById(\'detail\').src=this.href;document.getElementById(\'zoom\').showModal();return false"><img src="{key}.png" alt="{caption}"></a><figcaption>{caption}</figcaption></figure>')
    out.append('</section>')
out.append('</main></html>')
assert seen=={f.stem for f in root.glob('*.png') if not f.stem.startswith(('mods-', 'original-', 'miami-', 'tutorial-'))}
(root/'estuary.html').write_text('\n'.join(out))
print(len(seen),'native mGBA frames')
