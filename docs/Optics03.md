# OpenSP 0.3 • A depth camera without a depth buffer

![The bridge at phase 64](../gallery/plates/colour.png) ![First surface range](../gallery/plates/range.png)
![Distance bands](../gallery/plates/false.png) ![Face normals](../gallery/plates/normal.png)

The lantern bridge is a useful optical target. The two lamps, the far bank and the hills all fit in one exposure. At the centre of this composition the tracer finds a surface about 32.16 blocks away. The dark sky on the right-hand plates is a miss. The bright lamps on the colour plate are real world blocks.

These are native 240 × 160 mGBA captures. The cartridge computes them with [the voxel tracer](../src/tracer.c) and [the camera controller](../src/camera.c). Game time and the scripting scheduler stay paused from composition through the final exposure. No save writes, external images, SD access or off-console rendering are involved.

## Use the darkroom

1. From the pause menu open **Camera**. Walk and turn with the D-pad. Hold **L** to raise or lower the camera and **R** to shift the horizon or sidestep. Move out of a wall if the free camera enters solid rock.
2. Press **Select**. Up and Down move among six settings. Left and Right change them. Use the **L/R** shoulders here to cycle through plates, and **Start** to cycle through finishes. Geometry plates read **PINHOLE** and ignore the finish, aperture, exposure and sample count. The chosen finish returns on Colour or Greyscale.
3. **A**, **B** or **Select** returns to the viewfinder. **A** there shoots. Press **B** during development to cancel or **Select** to hide the progress strip. The completed image is clean. **Select** recalls its elapsed seconds and sample count. Return with **A**, **B** or **Start**. **B** from the finder resumes play and discards the photograph.
4. For a matching pair, leave the finder where it is after one exposure. Change only the plate in settings and shoot again. Phase changes in the darkroom affect illumination without advancing the world clock. Try phase 64 for sunset and 96 for night. For selective focus use Fine or higher.

When enabled, a lens preset pack supplies the initial quality, focal length, focus, aperture, exposure, phase, plate and finish on camera entry. The controls can override those defaults for the current visit. The comparisons below use built-in camera defaults.

The [original lens guide](Optics.md) explains the base camera and ray paths. This supplement describes the 0.3 changes. Diagnostic plates display a coarse version of their own result during composition. Colour and greyscale use the fast preview shader there.

![Shoulder plate selection](../gallery/plates/settings.png) ![Long exposure](../gallery/plates/plus-settings.png)

## What each pixel means

All eight survey plates cast the same normalized pinhole ray through each pixel centre. They trace the actual edited 4-bit volume, including bridges, leaves, player edits and water. The first crossing comes from a three-axis DDA with the existing Y, X, Z tie order. Directions and distance have twelve fractional bits. The viewpoint has eight. The focal length is measured in pixels. The camera uses a vertical shift of the horizon, so its forward axis is horizontal even when looking upward. The distance limit is 56 blocks, further restricted by the 81 × 81 cache window around the eye. A black pixel on these plates can denote sky or a ray leaving those bounds.

| Plate | Meaning |
| --- | --- |
| Colour | The selected quality, exposure and optional finish in RGB555 |
| Greyscale | Approximate luma from 54 red + 183 green + 19 blue, divided by 256 before development |
| Linear range | Distance along the normalized ray. Near is white, 56 blocks is grey code 1. Thirty equal intervals separate them |
| Inverse | Near-weighted response, code 1 plus the integer part of 120 / (4 + range in blocks). The offset avoids a singularity |
| False colour | Linear interpolation between nine colour stops spaced seven blocks apart, cream through red and violet to blue, cyan and pale mint |
| Normals | Face normal X, Y and Z in red, green and blue. Signed axis values −1, 0 and +1 map to codes 0, 16 and 31. Water uses the flat interface normal |
| Material | Sixteen fixed swatches indexed by the real voxel ID. For example, blue is water, yellow is a lantern and green is grass |
| Occlusion | Eight deterministic cosine-weighted test rays out to four blocks. Each contributes normalized clear distance, multiplied by a bilinear corner-contact estimate. Bright means accessible. Water is transparent to these rays |
| Light | Direct sun or moon visibility plus ambient and contact terms, then local lamps. Divided by two for display, before pigment, sky mist or exposure. This represents an illumination estimate, including a foliage transmission term |
| Forward Z | Ray range times the direction projected onto camera forward, then the linear mapping. A front-facing wall stays constant across the frame |

The colour plates can integrate off-centre and finite-aperture samples, including the view through a water surface. A depth plate always reports the geometric interface on the centre ray. A submerged ray passes through contiguous water until its first solid or water-to-air transition. A zero-range boundary hit uses the smallest positive depth code to keep misses distinct. As with the old camera, ignore measurements made inside a solid voxel.

![Occlusion](../gallery/plates/ao.png) ![Illumination](../gallery/plates/light.png)

## Spending time instead of RAM

A complete depth image consumes 19,200 / 38,400 / 76,800 / 153,600 bytes at 4 / 8 / 16 / 32 bits. A survey exposure streams one hit directly into the Mode 3 colour plane in VRAM. The optional post-pass recasts each centre ray once, keeping a ring of five rows. Each cache entry holds the original RGB555 sample and a 16-bit range rounded up to 1/256 block, reserving zero for misses. Rows enter the cache two lines before filtering, so updated pixels never feed back into the neighbourhood.

For the measured bridge shot, 26,283 rays hit a surface. Quantising their Q12 ranges uniformly over 56 blocks and reserving one code for misses gives the following additional errors. These are calculations over the measured depths. The 16-bit experiment uses the full 0..56 interval, whereas the ring buffer uses a convenient binary shift.

| Precision | Mean absolute error, blocks | Largest error, blocks |
| --- | ---: | ---: |
| 4 bits | 0.996519 | 2.000000 |
| 8 bits | 0.055066 | 0.110232 |
| 16 bits | 0.000213 | 0.000427 |

The ring uses 4,800 bytes of the existing 5,760-byte strip accumulator after the last strip has resolved. Even with 128 samples the largest sum is 3,968 per channel. There is no heap. The 76,800-byte VRAM film, OBJ progress display and Mode 4 gameplay buffers keep the existing mutually exclusive lifetime. The extra lens metadata occupies 44 bytes in EWRAM. These object measurements use the integrated optics capture build at revision `7b765ec`, before the optional preset hook. The release linker report covers the final combination.

| Object sections for camera and tracer | 0.2 | 0.3 | Change |
| --- | ---: | ---: | ---: |
| Static work RAM | 6,296 B | 6,340 B | +44 B |
| IWRAM code | 8,896 B | 8,576 B | −320 B |
| Other code and read-only data | 5,904 B | 13,577 B | +7,673 B |

This sums the two ARM object files' sections before link-time string folding, padding or interworking stubs. IWRAM code also needs a ROM copy. The combined object contribution to ROM increases by 7,353 B. Outlining the diagnostic routine kept the hot section down from 9,812 B in an intermediate compiler build. The cost of the extra cartridge calls is paid during photography.

## Light through a moving pupil

![Fine with zero aperture](../gallery/plates/fine.png) ![Fine with aperture four](../gallery/plates/focus.png)

Both shots above use the same pose, clock, focal length of 144 pixels, focus of nine blocks, and four samples. Opening the aperture to four samples a pupil with a radius of about 0.1875 blocks. Each ray starts on the disk and aims at the selected focal plane. The nearest lamps remain relatively sharp. Distant hills blur. Four samples leave visible grain. The effect comes from tracing different geometric paths. A screen-space blur would lose details behind silhouettes and through gaps.

**Experimental+** extends the 64-sample setting to 128 samples at all 38,400 pixels, or 4,915,200 primary rays. Two interleaved 8 × 8 sensor lattices use complementary subpixel offsets and alternate mirror signs. A bit-reversed sequence stratifies pupil area with a per-pixel angular rotation. A disk in the tangent plane of the light direction replaces the cheaper box jitter for penumbrae. For diffuse surfaces the tracer follows up to two indirect encounters. A contact value below 238/256 requests a second estimate of the indirect path at that shading point. This is an adaptive secondary-ray heuristic. It leaves the primary count deterministic, with no image-wide variance map or queue. Rays still use finite cutoffs, tuned colour-transfer weights, a compact ambient model and display-space averaging. This is a biased approximation to indirect illumination. The apparent sun and the soft-shadow emitter have separate artistic radii.

The first sample covers the display before refinement begins. Four-row strips then resolve at 4, 16, 64 and 128 samples as applicable. The SPP readout is the sample being developed **within the current strip**. The bar counts primary samples and optionally another 38,400 centre-depth queries for finishing. Secondary rays and neighbourhood work vary by scene, so progress is not a prediction of time remaining. Rendering polls for cancellation every 16 primary samples, with additional checks during filtering. One primary sample can involve many visibility rays. Cancellation latency depends on the scene.

**Smooth** mixes in a 3 × 3 neighbourhood with a centre weight of 12, also including the centre among eligible neighbours. Squared RGB555 differences of 72 or larger are rejected. **Glow** adds a radius-weighted highlight term over 5 × 5 using brightness above R + 2G + B = 89 in five-bit units. Both accept only nearby depths within about 0.4 blocks plus 1/16 of the centre range. Sky samples mix only with sky. These are artistic filters, particularly useful after a grainy exposure. The gate uses pinhole geometry, so defocused boundaries can still produce artifacts. The default stays clean.

![Beneath the bridge](../gallery/plates/underwater.png) ![The view up through water](../gallery/plates/surface.png)

The inherited above-water reflection remains a real secondary ray, including a small procedural perturbation on horizontal faces. Bottom transmission uses a flat-interface refractive-index ratio of 3/4. Submerged paths apply separate rational transmission curves approaching the selected phase's blue-green ambient colour. Red attenuates fastest. At an exit toward air the tangent component scales by 341/256. An invalid transmitted direction produces total internal reflection. Otherwise a reflected ray and a transmitted ray mix with a view-dependent weight. Secondary paths have distance caps, skip further interface recursion and use simple shading. Water and air extinction are artistic fits. No absolute radiometry, multiple scattering or caustic transport is claimed.

## Reproduce the checks

Run `make optics` to exercise the native tests. After the documented mGBA setup and ROM build, run from the project root.

```sh
sh tools/optical-play.sh OpenSP.gba proof
# Full run, optionally also check an archived 0.2 image
TEST_REST_US=900 sh tools/optical-play.sh OpenSP.gba full reports/Plates.txt .local/baseline.gba
```

The fourth argument may be omitted. The proof run cancels after completing the first 128-sample strip. The full run waits through the final strip. Both generate unscaled PNGs from genuine emulator pixels, a controller trace in [Plates.txt](../reports/Plates.txt), and a comparison of the native C shader with the ARM result. The latter reads the captures and computes channel differences. It never writes images. This checks architecture parity and display resolution. The independent geometric test in [depth.h](../tests/depth.h) uses a double-precision plane 5.5 blocks ahead. Its 38,400 pixel-centre rays yielded 0.000976 mean and 0.004375 maximum absolute error in blocks before display quantisation. More oblique surfaces or DDA boundary ties can differ more.

The submerged fixture changes an overhead ceiling from clay to snow. A steep primary ray transmitted the change, from RGB555 0x14c4 to 0x3566. A grazing ray came back as 0x41e5 for both materials, consistent with the total-internal-reflection branch. A separate test alters geometry off the primary ray to detect contributions from air-side reflection, transmitted lakebed light, indirect colour and shadow occlusion.

The controller harness uses synthetic blank SRAM, stock seed 4217, the same edit-free world and a stationary camera for every bridge plate. It checks lens coordinates, frozen player time, the script tick, cancellation, stack canaries and unchanged SRAM. The sun moves only for the separate day/night pair. For underwater captures it returns to play and walks into the river. The harness reads probes 61, 62 and 63 for the selected plate, sampled strip progress (zero in the filter) and centre range at pixel (120, 80) in Q12. It writes only controller inputs.

## Results on the lantern bridge

The [final ten-pack qualification](../reports/FinalPlates.txt) repeated the long exposure and matched all 31 frames and scan timings. The [matched capture log](../reports/Plates.txt) identifies the optical build with SHA-256 beginning `042b8498` and the 0.2 comparison ROM beginning `abeb6b10`. Both lenses were at (262770, 4032, 262116) / 256 blocks with yaw 48, horizon shift −21, phase 64, and world clock 12640. The centre ray measured 131717 / 4096 blocks. **Photo and Fine matched the 0.2 RGB24 captures byte for byte**. The new tracer paid a measurable cost in elapsed exposure time. Underwater handling adds work in the crossing loop and some less frequent paths now execute from ROM. The comparison measures their combined cost. There is no photographic traversal in normal walking.

| Exposure or plate | LCD scans | Emulated seconds |
| --- | ---: | ---: |
| 0.2 Photo | 1,085 | 18.17 |
| Photo | 1,297 | 21.72 |
| Greyscale | 1,297 | 21.72 |
| Range / inverse / false colour | 962 / 974 / 997 | 16.11 / 16.31 / 16.69 |
| Normals / material / forward Z | 973 / 971 / 974 | 16.29 / 16.26 / 16.31 |
| Occlusion / light | 2,308 / 1,219 | 38.64 / 20.41 |
| Photo with Smooth / Glow | 3,852 / 3,680 | 64.49 / 61.61 |
| 0.2 Fine | 4,395 | 73.58 |
| Fine | 5,226 | 87.50 |
| Fine with aperture four | 5,437 | 91.03 |
| Experimental+ first complete pass | 1,950 | 32.65 |
| Experimental+ complete | 249,645 | 4,179.73 |

Photo took 19.5% longer than in 0.2 and Fine took 18.9% longer. Smooth and Glow cost an additional traversal plus a neighbourhood kernel. The scene changed 4,506 pixels under Smooth and 1,803 under Glow. In this shot each changed the full-image mean channel value by about 0.056 absolute five-bit steps. Both remain optional. Opening the aperture changed 19,686 pixels, much more conspicuously. Under the water, Photo took 1,060 scans toward the piers or 1,830 looking up at the sky through the surface. None of these timings include entering the viewfinder. One scan here is 280,896 emulated CPU cycles at 16,777,216 Hz. Host fast-forward time and physical hardware measurements are separate quantities.

![First pass](../gallery/plates/plus-first.png) ![Half of the primary rays](../gallery/plates/plus-half.png) ![Resolved 128 sample plate](../gallery/plates/plus.png)

The long exposure completed in **69 minutes 39.7 seconds of emulated time**. The first 76 rows in the halfway frame already matched the final result. Mean absolute channel differences from the finished plate fell from 0.598 to 0.323 five-bit steps between first pass and half progress, excluding the progress sprite's rows. That describes convergence to this renderer's final RGB555 output. It is not a measure of physical accuracy. The host shader and mGBA agreed on all 115,200 displayed channel codes for each of 18 clean captures, including the 128-sample final image.

The combined filter cancellation returned to the finder in four scans, and an early Experimental+ cancellation took one. The deepest stack canaries touched in these runs indicated 1,280 of 5,632 system stack bytes and 100 of 408 IRQ bytes. These are observed high-water marks. Other scenes, lamps, input timing and interrupt nesting can change them.

### On the physical SP

- Start in volatile mode, enter Camera, switch plates, and confirm the near lamps come forward in the linear and false-colour views.
- Compare both aperture settings, then try the filter options. During either filter press **B** to cancel. Check that player position and sunlight in the live world are unchanged.
- Under the bridge, turn the camera up toward the brightest part of the water. Above the critical angle you should see a reflected bottom outside a window of transmitted sky.
- With adequate power, start Experimental+, hide the display strip with **Select**, restore it and cancel once. For a full run, allow at least the measured hour plus margin. Photographs remain volatile. Screen legibility, controls, endurance and physical timing still need Alex's check.
