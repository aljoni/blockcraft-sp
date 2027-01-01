# Beyond the Voxel

**OpenSP optical laboratory · private research cartridge 01**
Eleven photographs at 240 × 160. Original ARM7TDMI code under mGBA 0.10.5. Physical qualification is open.

## A terrace, two objects and a light

In **Tidelight**, start with the narrow strip of sea between the polished sphere and the glass ring. Follow the gold reflection towards the viewer. It reappears in the stone, where the terrace cuts across the water. The tiles pick up the undersides of the objects. In the sphere you can see light coming through openings behind the camera.

There is no photograph of a sea in the cartridge. A ray which misses the nearby objects reaches an environment described by equations. A distant ridge is a series of waves of different widths. A streak on the water depends on how close the outgoing direction comes to the direction of the sun, disturbed by ripples. Those formulas are evaluated on the GBA for direct views and for rays reflected or bent through glass. The hills and water have no local geometry or parallax. Walk behind the camera and you would find no modelled building either. Its luminous panels are directional features of the same environment.

The sphere, the torus, the horizontal terrace and the rectangular overhead lamp have geometric intersections. A ray can meet the inner wall of the ring, turn back inside the glass, emerge through another part of the tube, bounce off a tile and reach the environment. The final exposure counts those paths. There is no separate host shading or compositing pass.

### How the pictures changed

The early one-sample trials put a bank of bright windows squarely across the centre of the gold sphere. In the reflection they formed a broad yellow rectangle which obscured the shape of the metal. Moving the strips towards the sides left a dark passage through the centre of the reflection. A narrower aperture kept more of the gold lines in the floor. Lowering the camera moved the sunlight away from the top edge of the sphere.

The first set also used the same seaside light for almost everything. **Mercury** and **Colonnade** now use a dark room with two narrow bands of colour. Look at the bands in the cylindrical walls and compare them with the bands in the spherical mirrors. **Darkroom** opens the aperture much wider. The bright circles behind the focused foreground sphere are the result of sampling the pupil. In **Fire on Stone**, moving the emitter across the set brought the concentrated pool of transmitted light out from behind the glass.

## Which part is OpenSP?

The research branch descends from the private Cinema 0.4.0 tag. It shares the ARM start-up, interrupt and keypad support, integer division, memory routines, cartridge packer, toolchain, emulator integration and a small project font. The build has a separate entry point, scene format, renderer and linker script. There is no hook into the shipped game loop. The original game, save format and cinematic checksums are untouched.

The spatial idea has carried across. In the game a grid cell normally names a block. In the bottle experiment the cell names a short list of pieces of surface that might cross it. The local tests, rather than the faces of the cell, decide whether a ray hits anything. For the other compositions there are at most four objects. Checking that short list directly keeps a second large index out of RAM. This cartridge does not yet place arbitrary curved objects in editable Cinema worlds.

## How much shape fits in a cell?

**The Sphere** uses the closest point on a ray to a centre. The remaining distance to the radius gives the half-length of the chord. Choosing the closest positive end also works for rays starting inside. **Mercury** stretches the vertical coordinate of a sphere. The intersection takes place in rescaled coordinates, with the travel distance and normal transformed back. **Colonnade** projects onto a horizontal circle and clips the result to the height of a column. Separate plane intersections close its caps. **Prism** clips a line against the half spaces of five flat faces.

For **Gyre** and **Tidelight** the ring is a smooth mathematical surface. Substituting a straight line into the torus equation gives a polynomial of degree four. A ray can enter the tube, emerge into the hole, then pass through the opposite wall. The solver bounds the search with a sphere, forms five polynomial controls over the surviving interval and bisects uncertain intervals in near-first order. Uniform signs exclude intervals. Very close pairs of roots can disappear at finite precision. See the accompanying solids notes for the derivation, endpoint handling, counterexamples and cycle probes.

**The Fold** and **Veil** share a different construction. The host sweeps a changing circular section along a bent path and joins the ends with reversed order. It supplies 10,272 flat triangles, corner normals and a 20 × 27 × 16 grid in ROM. The ARM code walks from one cell boundary to the next. It tests triangle candidates, retains the nearest hit and interpolates a local normal. This is a piecewise planar approximation to the parametric surface. The tests check connectivity, opposite orientation at the seam and crossings of the returning tube. On the 30,618-ray reference set the grid led to 877,356 triangle tests. Exhaustive search required 314,508,096. That ratio measures candidate work alone.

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

### The light travelling the other way

In **Fire on Stone** the rectangular source is small and sits behind the sphere. The ROM sends 32,768 trial paths towards a square spanning its projected face. It intersects the sphere twice, refracts at both interfaces and bins light that reaches the floor into a 96 × 80 array. The run recorded 25,535 deposits. Some directions miss the sphere or the bounded floor region. The viewing rays read a bilinear interpolation of the counts. The spot position follows the optical geometry. Its brightness, spread and colour depend on finite bins, a display gain and a clamp. The deposits have equal weight. This is a restricted caustic experiment, without a general radiometric or energy-conserving solution. A useful next control would move the emitter through a measured arc and compare the deposit centroids with an independent optical model.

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

Alex Nicholson directed the project and its artistic and scientific objectives. Codex implemented and tested this research cartridge, composed the scenes and prepared this account. AI assistance was substantial in the underlying OpenSP engineering as well. No generated illustrations, photographic textures, external shading or desktop-rendered scene pixels enter the plates. Original project code retains the Apache 2.0 licence. The release is private.
