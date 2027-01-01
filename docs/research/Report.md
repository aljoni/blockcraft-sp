# Beyond the Voxel

**OpenSP optical laboratory · research cartridge R1**
Eleven photographs at 240 × 160. Original ARM7TDMI code under mGBA 0.10.5. Physical qualification is open.

[Browse the photographs](README.md) · [Exposure register](#exposure-register) · [Reproduction](#reproducing-the-experiment)

![Tidelight, a sunset study of glass and polished metal](plates/tidelight.png)

## A terrace, two objects and a light

In **Tidelight**, start with the narrow strip of sea between the polished sphere and the glass ring. Follow the gold reflection towards the viewer. It reappears in the stone, where the terrace cuts across the water. The tiles pick up the undersides of the objects. In the sphere you can see light coming through openings behind the camera.

There is no photograph of a sea in the cartridge. A ray which misses the nearby objects reaches an environment described by equations. A distant ridge is a series of waves of different widths. A streak on the water depends on how close the outgoing direction comes to the direction of the sun, disturbed by ripples. Those formulas are evaluated on the GBA for direct views and for rays reflected or bent through glass. The hills and water have no local geometry or parallax. Walk behind the camera and you would find no modelled building either. Its luminous panels are directional features of the same environment.

The sphere, the torus, the horizontal terrace and the rectangular overhead lamp have geometric intersections. A ray can meet the inner wall of the ring, turn back inside the glass, emerge through another part of the tube, bounce off a tile and reach the environment. The final exposure counts those paths. There is no separate host shading or compositing pass.

### How the pictures changed

The early one-sample trials put a bank of bright windows squarely across the centre of the gold sphere. In the reflection they formed a broad yellow rectangle which obscured the shape of the metal. Moving the strips towards the sides left a dark passage through the centre of the reflection. A narrower aperture kept more of the gold lines in the floor. Lowering the camera moved the sunlight away from the top edge of the sphere.

The first set also used the same seaside light for almost everything. **Mercury** and **Colonnade** now use a dark room with two narrow bands of colour. Look at the bands in the cylindrical walls and compare them with the bands in the spherical mirrors. **Darkroom** opens the aperture much wider. The bright circles behind the focused foreground sphere are the result of sampling the pupil. In **Fire on Stone**, moving the emitter across the set brought the concentrated pool of transmitted light out from behind the glass.

## Which part is OpenSP?

The research target descends from Cinema 0.4.0. It shares the ARM start-up, interrupt and keypad support, integer division, memory routines, cartridge packer, toolchain, emulator integration and a small project font. The build has a separate entry point, scene format, renderer and linker script. There is no hook into the shipped game loop. The original game, save format and cinematic checksums are untouched.

The spatial idea has carried across. In the game a grid cell normally names a block. In the bottle experiment the cell names a short list of pieces of surface that might cross it. The local tests, rather than the faces of the cell, decide whether a ray hits anything. For the other compositions there are at most four objects. Checking that short list directly keeps a second large index out of RAM. This cartridge does not yet place arbitrary curved objects in editable Cinema worlds.

## How much shape fits in a cell?

**The Sphere** uses the closest point on a ray to a centre. The remaining distance to the radius gives the half-length of the chord. Choosing the closest positive end also works for rays starting inside. **Mercury** stretches the vertical coordinate of a sphere. The intersection takes place in rescaled coordinates, with the travel distance and normal transformed back. **Colonnade** projects onto a horizontal circle and clips the result to the height of a column. Separate plane intersections close its caps. **Prism** clips a line against the half spaces of five flat faces.

For **Gyre** and **Tidelight** the ring is a smooth mathematical surface. Substituting a straight line into the torus equation gives a polynomial of degree four. A ray can enter the tube, emerge into the hole, then pass through the opposite wall. The solver bounds the search with a sphere, forms five polynomial controls over the surviving interval and bisects uncertain intervals in near-first order. Uniform signs exclude intervals. Very close pairs of roots can disappear at finite precision. See the accompanying solids notes for the derivation, endpoint handling, counterexamples and cycle probes.

**The Fold** and **Veil** share a different construction. The host sweeps a changing circular section along a bent path and joins the ends with reversed order. It supplies 10,272 flat triangles, corner normals and a 20 × 27 × 16 grid in ROM. The ARM code walks from one cell boundary to the next. It tests triangle candidates, retains the nearest hit and interpolates a local normal. This is a piecewise planar approximation to the parametric surface. The tests check connectivity, opposite orientation at the seam and crossings of the returning tube. On the 30,618-ray reference set the grid led to 877,356 triangle tests. Exhaustive search required 314,508,096. That ratio measures candidate work alone.

![The Fold](plates/the-fold.png) ![Veil](plates/veil.png)

### What does transparent mean on a Klein bottle?

Following one side of a Klein bottle around a suitable closed path brings you back on the other side. The immersion also crosses itself. Treating every other intersection as an exit from solid glass would assign conflicting media in some regions.

For the jade study the nearest sheet hides the rest. For the transparent study each local sheet has zero geometric thickness. Its normal faces the arriving ray. At a crossing we approximate the reflected fraction of two parallel interfaces with 2F/(1+F), where F is the local single-interface reflectance approximation. Transmission continues straight ahead with an artistic blue-green tint. The two intersecting patches retain separate identities. No volume is assigned to the space between them. Rays advance a small distance after each hit to avoid finding the same surface again. Nearly coincident sheets and the order of equal-distance hits remain sources of error. **Veil is an optical interpretation of an immersion.** A manufactured shell with thickness would require a different geometric model.

## Following light through the room

The camera points in a vertical plane. A horizontal offset, a vertical offset and the lens length in pixels define the direction through a pixel. The lens opening is a disc. Moving the origin within the disc also changes the direction so that the rays aim at one focus plane. The same operation covers a nearly sharp seascape and an out-of-focus row of lamps. The focal distance is axial, in scene units. Apertures have scene-unit radii, without a calibrated photographic f-number.

A 256-entry table supplies low-discrepancy positions based on radical inverses in bases 2, 3, 5, 7, 11 and 13. These provide subpixel positions, disc samples and points on a rectangular light. A hash of pixel index and seed rotates the starting index. Neighbouring pixels therefore see different portions of the same sequence. This is deterministic. Points are correlated, and a rare glint can still be missed.

The overhead light is sampled once per camera measurement. An obstruction test runs towards the selected point from a front-lit opaque hit. A visible area therefore produces a softer edge than a point light. The power fall-off is an art-directed distance approximation, and a glass blocker transmits a fixed colour in this direct-light estimate. The landscape sun is part of the background. It does not cast a second set of geometric shadows. An analytic darkening term near each object's base improves contact with the terrace. The broad floor texture, stone veins, seams and metal inlays are procedural.

On jade and marble a further ray samples a cosine-weighted hemisphere. Nearby geometry reduces the ambient contribution. The ground has a tinted response. This is a local approximation to ambient occlusion. A separate reflection ray carries actual reflected scene detail. The marble colour samples a rippled three-dimensional field six times along a short segment below the surface. It gives depth to the veins without modelling multiple scattering inside stone.

### Where the glass calculation matters

The torus, wedge and spherical glass use indices 1 and 1.5. From air, the component parallel to a surface shrinks to two thirds of its former length. From glass it grows by a factor of 1.5. If that component would be longer than a unit direction the light must turn back. This is total internal reflection.

An early calculation rounded the cosine before this decision. It disagreed with the floating-point reference 197 times in a deliberately difficult set of 31,001 exit probes. In the final code let D be the squared length of the stored ray direction, N the squared length of the local normal and P their dot product. The critical sign is the sign of **9P² − 5DN**. Evaluating the products as 64-bit integers preserves the sign even when the two vectors are slightly shorter or longer than intended. The magnitude uses a short reciprocal approximation near unity and an integer square root. The final decision matched the reference for all 62,002 rounded input pairs, half in each direction. The worst transmitted direction errors were 0.0315° entering and 0.0510° leaving, rounded upwards.

For partial reflection the implementation uses Schlick's fifth-power approximation with a normal-incidence fraction close to 0.04. On exit it uses the cosine in air. The largest absolute difference from the reference unpolarised Fresnel fraction on the probes was about 0.03873. Tint is a distance-dependent exponential approximation on exiting glass. Metals use coloured reflection weights and an artistic edge response. The wedge has no wavelength dispersion. The two coloured studio strips explain the colour separation.

The first two levels of glass transport can trace both branches. Levels two and three trace the additional reflection when its weight exceeds 600/4096. Deeper weak reflections use the environment on entry or the transmitted result on exit. Total internal reflection always follows the reflected direction until the path limit. At depth eight the remaining path samples an attenuated environment. Each ordinary geometric segment is limited to 12 scene units. Surface offsets are measured in thousandths of a unit. Grazing rays, narrow gaps and repeated interior reflections are sensitive to these choices. There is no general hierarchy of nested dielectrics.

![Prism](plates/prism.png) ![Mercury](plates/mercury.png)

### The light travelling the other way

In **Fire on Stone** the rectangular source is small and sits behind the sphere. The ROM sends 32,768 trial paths towards a square spanning its projected face. It intersects the sphere twice, refracts at both interfaces and bins light that reaches the floor into a 96 × 80 array. The run recorded 25,535 deposits. Some directions miss the sphere or the bounded floor region. The viewing rays read a bilinear interpolation of the counts. The spot position follows the optical geometry. Its brightness, spread and colour depend on finite bins, a display gain and a clamp. The deposits have equal weight. This is a restricted caustic experiment, without a general radiometric or energy-conserving solution. A useful next control would move the emitter through a measured arc and compare the deposit centroids with an independent optical model.

![The focused deposit in Fire on Stone](plates/fire-on-stone.png) ![Finite aperture in Darkroom](plates/darkroom.png)

## The cost of a longer look

The GBA stores a 16-bit running estimate of each colour channel at all 38,400 pixels. A 32-bit sum per channel would consume 460,800 bytes. The estimate holds linear values with 4,096 counts per unit, clipped to the range 0 to 65,535. Each update moves the estimate towards the new value by a fraction equal to one over the sample count. Reciprocals are tabulated to 20 fractional bits. Rounding at each step introduces a small order dependence. Across 128,000 synthetic updates the largest observed discrepancy from the exact clamped mean was 6.736 stored counts, rounded upwards.

The image builds in whole-frame passes. This costs more memory than finishing a small tile at a time, but a recognisable image appears after a single pass. The ROM applies a mild radial fall-off, compresses highlights through a rational tone curve, approximates display gamma and dithers by a fixed fractional step before reducing each channel to five bits. These choices affect the appearance. They are part of the cartridge's image calculation. Export expands the five-bit values with bit replication. The enlarged PNGs repeat each native pixel in a 4 × 4 square.

Auto keeps a single bit per pixel. In samples 2 through 24 it asks whether any tone-mapped channel of the incoming sample differs from the preceding running estimate by more than 800/256 of a display step. If so that pixel receives the remaining 104 samples. Quiet pixels retain 24. This heuristic can miss a late highlight. The uniform plate remains the reference for comparisons within this set. It is a finite measurement, with no claim to the exact limit of an infinite exposure.

## Working memory and reliability

| Allocation | Bytes | Use |
|---|---:|---|
| External work RAM | 256,740 of 262,144 | 5,404 unallocated |
| Running estimates | 230,400 | Three 16-bit channels per pixel |
| Caustic field | 15,360 | 7,680 counters |
| Refinement mask | 4,800 | One bit per pixel |
| Progress strip | 5,760 | Last twelve rows behind the controls |
| Other static data and alignment | 420 | Scene, telemetry, camera, input and timing |
| Internal work RAM code and data | 15,480 | Copied at boot, 26 KiB linker ceiling |
| System and interrupt stack regions | 5,632 and 408 | Watermarked from startup |
| Video RAM | 76,800 of 98,304 | Native Mode 3 framebuffer |
| ROM before final padding | 529,692 | 514,212 resident bytes plus 15,480 copied to fast RAM |
| Cartridge file | 1,048,576 | Includes padding. No scene images. |

There is no runtime heap. The triangle grid and associated data account for 482,306 bytes before alignment. A separate torus probe measured 3,174 cycles for the mean exterior hit including harness overhead, compared with 733 for a sphere. The exposure measurements include shading, branching, input service and the progress display. They cannot be obtained by multiplying these two microbenchmarks by the number of pixels.

The instrumented host runs found two ways to overflow a squared distance on long floor and shadow paths. One fix widens the products. The other halves long vectors before taking a length. A third fault appeared well into the cylinder trial. A distant cap could wrap to an apparently tiny distance. The final code checks both coordinates against the radius before squaring. The fixed 128-pass runs covered all eleven scenes under address, bounds and undefined-behaviour instrumentation.

Every completed pass is visible, but switching off a physical SP would lose the whole exposure. The running estimates alone would require more than seven 32 KiB saves. Exact recovery would also need scene identity, the pass cursor, mask and controls. The research cartridge writes no persistent data. Its pause function retains RAM under power. The desktop worker can store a complete local core snapshot and verify its integrity before resuming. The host test rejected a damaged snapshot, a mismatched session and a deliberately changed output pixel. An uninterrupted Proof, a full-display run and a paused and resumed cold-process run produced identical Tidelight bytes. The resumed run took one extra emulated display interval. A separate Print run stopped after 460,465 of 921,600 primary rays, reloaded in a fresh process and matched both the complete framebuffer and all 65,595 active refreshes of the uninterrupted run. The panel regression also exercised cancellation, wrapping through the menu, overlay restoration and consecutive exposures without restarting the cartridge.

## Reading the evidence

The scene identifier is the first 32 bits of a digest of the sorted scene definition and a digest of the main rendering and generator sources. It identifies a recipe. It does not cover the compiler, the selected sampling budget or every byte of runtime state. The ROM SHA-256, preset, seed, counters and raw frame together give stronger evidence. The GBA image check starts at 2166136261 and combines each 16-bit pixel with XOR and multiplication by 16777619, keeping the low 32 bits. The receipt also records a SHA-256 of the 76,800 raw bytes.

A separate ARM test ROM returned the same distances and normal components as the integer host solver in 200,000 cases. Against a different double-precision reference there were five disagreements, all among 40,000 near-tangent cases. The other 160,000 agreed on hit or miss. The Klein test matched exhaustive rounded distances on all 30,618 rays. These are test sets, not mathematical guarantees. The host arithmetic checks run the same transport code and can reproduce a shared modelling error. They export checksums and counters only. Every displayed scene pixel in this collection comes from the completed Mode 3 framebuffer of the emulated research ROM.

The baseline rebuild matched the archived Cinema ROM and its checksum list. The existing movement, terrain, guarded rendering and synthetic save tests passed. This does not qualify the new optical cartridge on physical hardware. The previously documented Cinema photograph belongs to another executable.

## Further reading and credits

- Turner Whitted, [An Improved Illumination Model for Shaded Display](https://doi.org/10.1145/358876.358882), 1980. The starting point for following reflected and transmitted rays recursively.
- Robert L. Cook, Thomas Porter and Loren Carpenter, [Distributed Ray Tracing](https://graphics.pixar.com/library/DistributedRayTracing/paper.pdf), 1984. Sampling over the lens and light source.
- Matt Pharr, Wenzel Jakob and Greg Humphreys, [Specular Reflection and Transmission](https://www.pbr-book.org/4ed/Reflection_Models/Specular_Reflection_and_Transmission), for the optical reference equations.

Alex Nicholson directed the project and its artistic and scientific objectives. Codex implemented and tested this research cartridge, composed the scenes and prepared this account. AI assistance was substantial in the underlying OpenSP engineering as well. No generated illustrations, photographic textures, external shading or desktop-rendered scene pixels enter the plates. Original project code retains the Apache 2.0 licence.

## Exposure register

Each row is a separate completed 128-sample exposure. Select a title for the native PNG. Find each checksum in the [exposure manifest](manifest.json) for the full receipt. Read times as hours, minutes and seconds at the emulated GBA clock, rounded once to the nearest second.

| Menu | Scene | Time | Secondary | Shadow | TIR | Recipe | Pixels |
|---:|---|---:|---:|---:|---:|---|---|
|01|[Tidelight](plates/tidelight.png)|01:37:43|8,964,929|3,052,520|362,983|6ADB1C43|CD790395|
|02|[The Fold](plates/the-fold.png)|01:37:49|2,868,221|2,470,741|0|F1485C8A|D24D5CB0|
|03|[Veil](plates/veil.png)|03:05:31|9,142,115|2,458,795|0|B0E533CD|1FE2BDD2|
|04|[Mercury](plates/mercury.png)|01:32:48|5,739,898|4,217,967|0|685DF13E|F0862D94|
|05|[Prism](plates/prism.png)|02:17:51|10,358,252|3,116,925|1,216,600|1141B652|DD2A4521|
|06|[Gyre](plates/gyre.png)|01:08:03|3,772,238|3,099,812|0|C40732A5|D96603E5|
|07|[Marble](plates/marble.png)|00:59:39|4,299,026|3,098,758|0|B333C47B|5CD3207A|
|08|[Darkroom](plates/darkroom.png)|01:23:52|5,778,098|4,273,853|0|EA4494CB|FB748C9A|
|09|[Fire On Stone](plates/fire-on-stone.png)|01:12:45|10,941,281|4,515,389|3,739|A6B5418A|B181FA07|
|10|[The Sphere](plates/sphere.png)|00:52:02|4,322,133|3,253,400|0|9E30E9CF|E59EDA47|
|11|[Colonnade](plates/colonnade.png)|02:07:45|4,967,410|3,573,578|2,711|2CDBD66D|E6A5AC47|

The eleven plates together used **17:55:47** of emulated exposure time. They sent 54,067,200 rays through the lens and spawned 71,153,601 secondary paths, including 317,924 terminations at depth eight. Direct visibility accounted for 37,131,738 shadow rays. An additional 3,254,894 local occlusion rays were issued on jade or marble. TIR counts total internal reflection events on camera paths. The caustic light pass has its own counters.

A primary ray is one call from the camera. A secondary count includes a recursive invocation which returns terminal environment light at the depth limit, so it does not necessarily imply another surface test. A shadow count means the selected light was in the front hemisphere and a visibility test was sent towards it.

Across all 27 archived exposures, the largest observed system stack watermark was **2,576 bytes** of 5,632 with 3,056 bytes remaining. The interrupt watermark reached 32 of 408 bytes. Sentinels cannot prove the absence of deeper unexercised paths. The capture worker checks both bottom guards.

Each refresh represents 280,896 cycles at 16,777,216 Hz. Exposure time includes the light pass, rendering and restoring the progress strip. It excludes menu navigation, deliberate pauses and hashing the final framebuffer. The estimates are precise to the display interval. The host ran several emulators concurrently. Host wall times in the receipts are useful for repeating this experiment on the same machine and are separate from the GBA measurements.

### What changes with more samples?

Tidelight is the common reference. Differences compare all 115,200 five-bit channel values with the uniform 128-sample run. An average error of 1 would mean one code value on the 0–31 display scale. The clocks are measured separately for each run.

| Setting | Primary | Time | Pixels differing | Mean absolute error | RMS error | Peak |
|---|---:|---:|---:|---:|---:|---:|
|Proof|38,400|00:00:46|28,351|1.2366|2.5767|25|
|Study|153,600|00:03:03|21,560|0.6200|1.4821|21|
|Print|921,600|00:18:18|12,591|0.2074|0.5905|12|
|Plate|4,915,200|01:37:43|0|0.0000|0.0000|0|
|Auto|2,688,560|01:02:49|3,140|0.0369|0.2268|9|

Auto refined 16,990 of 38,400 pixels. That saved 45.3% of primary rays and 35.7% of emulated time in this composition. The costs differ because selected pixels tend to need more geometry tests. The mask cannot guarantee the same picture. For finished photographs the uniform setting keeps comparisons straightforward.

The host diagnostic reproduced all 27 receipt checksums with matching primary, secondary, shadow, hit, total reflection, light launch, deposit and terminal-path counts. For the adaptive run it completed one pixel at a time, while the ARM program traversed the whole image once per pass. The test is a cross-check of integer behaviour and scheduling. Only mGBA supplied the raw image files.

## Reproducing the experiment

Download [Gallery.html](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Gallery.html), open it locally and use Compare proof to inspect each plate. The [manifest](manifest.json) links the exposure information by filename. Use the [research build guide](../../lab/README.md) and [capture procedure](../../lab/capture.md) in the supplied source tree. Additional numerical detail appears in [solids](../../lab/solids.md) and [Klein geometry](../../lab/klein.md). See the [published verification evidence](README.md#verification-evidence).

**Research cartridge SHA-256**
`fe6ca237032121c8f24c4cd27c9287b3a2e020331d4c06d3b53adda0b7fae6c7`

**Suggested first physical check.** Verify that exact ROM, then start on menu 01 with Proof and press A. Use Select after it finishes. Compare the ID and pixel code to 6ADB1C43 and C8C025D9. Record the display interval estimate and a separate wall time. Test B then A on a second Proof. Confirm the picture survives toggling Select. Return with B. Record any discrepancy before attempting a longer exposure. No physical verification of this research build is claimed.
