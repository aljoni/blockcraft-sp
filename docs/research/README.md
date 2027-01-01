# Beyond the Voxel · Eleven photographs

**OpenSP Research R1** · 1 January 2027 · [Back to Cinema and Research](../../README.md)

[Download the interactive gallery](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Gallery.html) · [Research ROM](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond.gba) · [Complete experiment](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond-the-Voxel-R1.zip) · [Illustrated report](Report.md) · [Reproduction guide](../../lab/README.md)

Every photograph here came from the 240 × 160 framebuffer of the GBA ROM in mGBA. Each of the eleven plates took **128 primary samples per pixel**. The exposures below use the emulated GBA clock. **Physical hardware qualification is pending for Research.** The [verified SP photograph](../Hardware04.md) belongs to Cinema.

Open **Gallery.html** in a browser after downloading. Drag **Compare proof** to see a single sample beside the long exposure. Choose **Native** or magnify by an integer factor. Each image below opens its original lossless PNG.


## 01 · Tidelight

[<img src="plates/tidelight.png" width="720" alt="A bronze-coloured sphere and a clear turquoise ring on inlaid stone at sunset.">](plates/tidelight.png)

**Glass & metal** · 01:37:43 · Framebuffer `CD790395`

Look for the strip of reflected sunlight between the two objects. The sphere shows the pavilion behind the camera. The ring takes a second route to the sea through two curved boundaries of glass.

## 02 · The Fold

[<img src="plates/the-fold.png" width="720" alt="Jade-green Klein bottle beside a sunlit stretch of water.">](plates/the-fold.png)

**Opaque immersion** · 01:37:49 · Framebuffer `D24D5CB0`

Follow the narrow neck down through the shoulder. The grid cells here contain references to triangles. A ray can pass through an occupied cell without touching the surface.

## 03 · Veil

[<img src="plates/veil.png" width="720" alt="The same looping Klein surface in translucent blue-green, with the low sun to the right.">](plates/veil.png)

**Translucent immersion** · 03:05:31 · Framebuffer `1FE2BDD2`

Two local sheets cross in the shoulder. To avoid inventing an inside for a one-sided surface, each crossing reflects a little light and transmits a tinted view straight through. This study has no solid glass wall.

## 04 · Mercury

[<img src="plates/mercury.png" width="720" alt="Three highly polished objects reflecting one another against blue and amber lights.">](plates/mercury.png)

**The mirror** · 01:32:48 · Framebuffer `F0862D94`

The small rose sphere interrupts two reflections. Look for it again in the taller gold ellipsoid. Each turn of the light path sends a fresh ray through the set.

## 05 · Prism

[<img src="plates/prism.png" width="720" alt="A triangular prism breaking up two shafts of light beside a small polished ball.">](plates/prism.png)

**Internal reflection** · 02:17:51 · Framebuffer `DD2A4521`

Five planes enclose this wedge of glass. At a sufficiently steep angle inside the wedge, the entire ray turns back. The coloured strips are part of the studio. The glass uses one refractive index for all colours.

## 06 · Gyre

[<img src="plates/gyre.png" width="720" alt="A leaning golden ring and a silver sphere at the water’s edge.">](plates/gyre.png)

**The torus** · 01:08:03 · Framebuffer `D96603E5`

There are two ways to see the sunset here. One passes cleanly through the hole. The other meets the inside curve of the tube. A single line can meet the ring as many as four times.

## 07 · Marble

[<img src="plates/marble.png" width="720" alt="A blue-green orb with pale, winding veins and a smaller brass sphere.">](plates/marble.png)

**Veined stone** · 00:59:39 · Framebuffer `5CD3207A`

The veins extend below the surface. Six short steps sample a rippled three-dimensional pattern in the stone. A separate ray tests how much of the surroundings a patch of the surface can see.

## 08 · Darkroom

[<img src="plates/darkroom.png" width="720" alt="The nearest silver ball in focus, with rose, green and gold objects dissolving into circles of light.">](plates/darkroom.png)

**The darkroom** · 01:23:52 · Framebuffer `FB748C9A`

The point of view moves around a circular aperture. Rays aimed at the same point on the focus plane disagree about the background. The circles take shape as those measurements accumulate.

## 09 · Fire on Stone

[<img src="plates/fire-on-stone.png" width="720" alt="A glass sphere suspended over brown stone with a concentrated pool of gold inside its shadow.">](plates/fire-on-stone.png)

**The caustic** · 01:12:45 · Framebuffer `B181FA07`

The brightest mark on the floor comes from the lamp. The ROM launches 32,768 light paths, bends them through the sphere and counts their landing positions. The brightness scale is artistic.

## 10 · The Sphere

[<img src="plates/sphere.png" width="720" alt="A single polished rose-metal sphere reflects the windows across a lavender sea.">](plates/sphere.png)

**The sphere** · 00:52:02 · Framebuffer `E59EDA47`

One centre and one radius describe the whole object. The visible detail comes from what the sphere reflects, including the stone beneath it and the glowing panels behind the lens.

## 11 · Colonnade

[<img src="plates/colonnade.png" width="720" alt="Two reflective columns flank a rose-coloured sphere in a dark studio.">](plates/colonnade.png)

**Cylinders** · 02:07:45 · Framebuffer `E6A5AC47`

The long highlights run down curved sides. Flat caps stop rays from seeing through either end. Compare the shapes of the same studio lights in the sphere and in the two columns.

## Verification evidence

All 27 archived exposures include a raw RGB555 buffer, native PNG, 4× review image and receipt in the [full download](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond-the-Voxel-R1.zip). The eleven full plates are the only exposures counted in the collection totals. No scene has been externally shaded or enhanced.

- [Exposure register](Report.md#exposure-register) and [full manifest](manifest.json)
- [ARM and double-precision intersection results](evidence/solids-results.json) and [Klein mesh tests](evidence/klein-test.txt)
- [Refraction and internal reflection tests](evidence/release-refraction.json), including the critical angle
- [Host arithmetic comparison](evidence/paths.txt) and [matched receipts](evidence/matches.txt)
- [Cold starts and recovery](evidence/release-capture.txt), [mid-exposure restart](evidence/print-resume.txt) and [control checks](evidence/panel.txt)
- [Original rebuild record](evidence/rebuild.txt), [source history](../History.md#beyond-the-voxel-r1) and [build instructions](../../lab/README.md)
- [Surface assumptions](../../lab/klein.md), [intersection limits](../../lab/solids.md) and [AI disclosure](../AI_DISCLOSURE.md)

The recorded build and panel logs describe the original qualification runs. All paths in the logs are local to those tests. Use the release guide for a fresh checkout.
