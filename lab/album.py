"""Validate the finished receipts and write an offline contact sheet. No pixel generation."""
import sys,json,struct,hashlib,runpy
from pathlib import Path
HERE=Path(__file__).resolve().parent
verify=runpy.run_path(str(HERE/'expose.py'))['verify']
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

TEXT=[
('Glass & metal','A bronze-coloured sphere and a clear turquoise ring on inlaid stone at sunset.',
 'Look for the strip of reflected sunlight between the two objects. The sphere shows the pavilion behind the camera. The ring takes a second route to the sea through two curved boundaries of glass.'),
('Opaque immersion','Jade-green Klein bottle beside a sunlit stretch of water.',
 'Follow the narrow neck down through the shoulder. The grid cells here contain references to triangles. A ray can pass through an occupied cell without touching the surface.'),
('Translucent immersion','The same looping Klein surface in translucent blue-green, with the low sun to the right.',
 'Two local sheets cross in the shoulder. To avoid inventing an inside for a one-sided surface, each crossing reflects a little light and transmits a tinted view straight through. This study has no solid glass wall.'),
('The mirror','Three highly polished objects reflecting one another against blue and amber lights.',
 'The small rose sphere interrupts two reflections. Look for it again in the taller gold ellipsoid. Each turn of the light path sends a fresh ray through the set.'),
('Internal reflection','A triangular prism breaking up two shafts of light beside a small polished ball.',
 'Five planes enclose this wedge of glass. At a sufficiently steep angle inside the wedge, the entire ray turns back. The coloured strips are part of the studio. The glass uses one refractive index for all colours.'),
('The torus','A leaning golden ring and a silver sphere at the water’s edge.',
 'There are two ways to see the sunset here. One passes cleanly through the hole. The other meets the inside curve of the tube. A single line can meet the ring as many as four times.'),
('Veined stone','A blue-green orb with pale, winding veins and a smaller brass sphere.',
 'The veins extend below the surface. Six short steps sample a rippled three-dimensional pattern in the stone. A separate ray tests how much of the surroundings a patch of the surface can see.'),
('The darkroom','The nearest silver ball in focus, with rose, green and gold objects dissolving into circles of light.',
 'The point of view moves around a circular aperture. Rays aimed at the same point on the focus plane disagree about the background. The circles take shape as those measurements accumulate.'),
('The caustic','A glass sphere suspended over brown stone with a concentrated pool of gold inside its shadow.',
 'The brightest mark on the floor comes from the lamp. The ROM launches 32,768 light paths, bends them through the sphere and counts their landing positions. The brightness scale is artistic.'),
('The sphere','A single polished rose-metal sphere reflects the windows across a lavender sea.',
 'One centre and one radius describe the whole object. The visible detail comes from what the sphere reflects, including the stone beneath it and the glowing panels behind the lens.'),
('Cylinders','Two reflective columns flank a rose-coloured sphere in a dark studio.',
 'The long highlights run down curved sides. Flat caps stop rays from seeing through either end. Compare the shapes of the same studio lights in the sphere and in the two columns.')]
def duration(sec):
    n=round(sec)
    return f'{n//3600:02d}:{n//60%60:02d}:{n%60:02d}'
def comparison(path,reference):
    # Only scalar discrepancy statistics. No derived image is saved.
    def read(p):return struct.unpack('<38400H',p.read_bytes())
    a,b=read(path),read(reference)
    diffs=[abs(((x>>k)&31)-((y>>k)&31)) for x,y in zip(a,b) for k in (0,5,10)]
    return dict(channels=len(diffs),different_pixels=sum(x!=y for x,y in zip(a,b)),
                mean_absolute=sum(diffs)/len(diffs),rms=(sum(t*t for t in diffs)/len(diffs))**.5,
                peak=max(diffs))
def main(target):
    root=Path(target);out=root/'photographs'
    scenes=json.loads((HERE/'scenes.json').read_text())
    rom=digest(root/'Beyond.gba')
    assert len(scenes)==len(TEXT)
    data=[dict(title=s['name'].title(),study=t[0],alt=t[1],story=t[2],takes=[]) for s,t in zip(scenes,TEXT)]
    for p in sorted(out.glob('*.json')):
        r=verify(p.with_suffix(''))
        assert r['rom_sha256']==rom and r['verified']
        r.update(time=duration(r['gba_seconds']),file=p.stem)
        data[r['scene']]['takes'].append(r)
    rows=[];metrics={}
    for i,a in enumerate(data):
        a['takes'].sort(key=lambda r:r['preset'])
        takes=a['takes']
        assert {0,3} <= set(r['preset'] for r in takes),a['title']
        assert len(set(r['preset'] for r in takes))==len(takes)
        assert len(set(r['scene_checksum'] for r in takes))==1
        final=next(r for r in takes if r['preset']==3)
        ref=out/(final['file']+'.rgb555')
        for r in takes:
            if i==0:metrics[r['file']]=comparison(out/(r['file']+'.rgb555'),ref)
            rows.append(r)
    manifest=dict(rom_sha256=rom,emulator='mGBA 0.10.5',hardware_verified=False,
                  scene_file_sha256=digest(HERE/'scenes.json'),exposures=rows,tidelight_rgb555_errors=metrics)
    (root/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    html=(HERE/'album.html').read_text().replace('__DATA__',json.dumps(data).replace('<','\\u003c'))
    (root/'index.html').write_text(html)
    print(len(rows),'verified exposures. ROM',rom)
if __name__=='__main__':main(sys.argv[1])
