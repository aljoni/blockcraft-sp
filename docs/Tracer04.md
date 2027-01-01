# Cinema • A shorter walk to the same light

![The verified 128-sample lantern bridge](../gallery/plates/plus.png)

The lantern bridge uses 4,915,200 primary samples. Even a tiny saving inside the loop that crosses each individual voxel can be worth minutes here.

## Isolating the change

I replaced only `src/tracer.c` in a local build of tag `world-optics-0.3.0`. This keeps the old world, controls, audio load, temporal phase, exposure logic, progress sprites and ten content packs constant. The mGBA optical harness drove this comparison ROM through ordinary button presses. The measured unit is one GBA LCD refresh, 280,896 processor cycles at 16,777,216 Hz. These are emulated times for this fixture. Production scheduling, simulation replay, sequence loading, shot composition and host rendering throughput have separate costs.

| Lantern bridge exposure | 0.2 refreshes | 0.3 refreshes | Cinema tracer | GBA seconds | Time saved vs 0.3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Photo, 1 spp | 1,085 | 1,297 | 782 | 13.093 | 39.7% |
| Fine, 4 spp | 4,395 | 5,226 | 3,172 | 53.108 | 39.3% |
| Experimental+ first pass | — | 1,950 | 1,096 | 18.35 | 43.8% |
| Experimental+ complete | — | 249,645 | 139,909 | 2,342.455 | 44.0% |

Photo and Fine each cost roughly 28% less time than 0.2 on this view. The 128-sample reference falls from 69m 39.73s to **39m 02.46s**. The finished PNG matches the 0.3 archive byte for byte. All 20 completed frames compared exactly, covering colour, greyscale, all eight survey modes, aperture, day, night, two finishes, two supersampled outputs and three submerged comparisons. Intermediate progress images vary with rendering speed.

A useful failure occurred during the first underwater comparison. The old controller tape tilted the view for up to 240 refreshes. The faster preview produced a pitch of 35 where the old view had reached 27. Returning from the camera at a different time also shifted the simulation clock. The shorter follow-up controller route targets the original Q8 position, pitch 27, phase 27 and clock 14,324. Both runs appear in the [measurement log](../reports/cinema/Lens04Bridge.txt). This is a practical reason to select a cinematic view by exact state rather than the wall-clock duration of a button press.

[Earlier measurements](../reports/FinalPlates.txt) · [Bridge comparison harness](../tests/lens04_bridge.sh)

## How it works

* **Stay in registers for each crossing.** The hot ARM loop packs local X and Z into one byte apiece and keeps signed Y above them. Only the changed horizontal coordinate needs a range check. Adding the masked cache origin cannot carry between the two valid bytes because each sum is at most 127 + 80. An initial point just outside the window must enter it at the first crossing or miss. The read still addresses the complete four-bit voxel volume.
* **Tag plane times.** The low two bits of a shifted crossing time encode Y, X, then Z in that order. The addition per step is a multiple of four. Equal-time crossings preserve the original tie order. A limit tagged with 3 keeps the final crossing inclusive. Signed comparison also handles the short negative limit used very close to a lamp.
* **Test materials by bit.** Three 16-bit masks distinguish an ordinary ray, an opaque-only shadow ray and a ray leaving water. The latter turns a hit on air into the water boundary. The same C code as before reconstructs the contact point, clamped coordinates and face normal.
* **Keep integer results exact.** ARM conditional instructions implement the restoring square root. For small positive ratios the existing reciprocal table supplies a candidate integer quotient. The product fits a 32-bit word because the quotient is strictly below 256. The Q24 error is below one unit for these numerators. Testing the residue corrects any round-down by one. Water's zero-distance case bypasses that product. Highlight compression uses the same mathematical division after a rearrangement.
* **Avoid duplicate illumination work.** Water reuses its own incident solar term for the transmitted bed. Lamp rays reuse the distance already calculated for range rejection. A primary miss can skip perturbing the sun entirely. Water, second-bounce and soft-light paths run from IWRAM. The 500-byte lens record also moves there. The comparison program's total linked IWRAM grows from 18,244 to 23,208 bytes including changed linker veneers, while static EWRAM drops from 243,488 to 242,988 bytes. The tracer's own IWRAM sections grow by 4,996 bytes. Maximum observed system and IRQ stack use in this fixture remained 1,280 / 100 bytes. The assembly routine's 40-byte push is included in the runtime observation. Static stack reports alone miss that push.

## Cartridge checks

The [microbenchmark ROM](../tests/lens04.c) compares the same computation three ways. The historical tracer is the 0.3 source. The portable Cinema variant leaves the DDA and integer root in C. The production variant uses ARM for those two kernels. All are compiled for ARM7TDMI. Each row reports cycles to trace **4,320 individual sensor samples** spread across the image, excluding setup and display. The sample index cycles through 0–127 to exercise many offsets. These rows are microbenchmarks, so multiplying by a preset's sample count gives only an estimate. The table above instead measures actual completed exposures.

| Lab scene and tracer quality | 0.3 | Portable Cinema | ARM Cinema |
| --- | ---: | ---: | ---: |
| Terrace Photo | 33,591,620 | 29,885,358 | 19,566,675 |
| Terrace Experimental+ | 55,575,764 | 43,966,759 | 31,266,055 |
| Down towards river Photo | 27,551,789 | 26,011,885 | 18,907,586 |
| Submerged Experimental+ | 40,901,326 | 28,353,544 | 27,159,146 |
| High sky Fine | 7,628,203 | 6,713,055 | 7,298,902 |

The assembly loop amortises its register setup on longer rays. In the overhead sky case it costs more than the optimised C traversal, although the complete change still beats 0.3. A cheaper miss path is worth investigating before a sky-heavy production. Cartridge code preserves the C kernel behind `OPENSP_C_DDA` for comparison. Working cartridge allocation and repeatable fixed-point semantics favoured ARM over Thumb in this register-heavy loop. No claim of an independently measured Thumb speedup is made.

All twelve sensor sweeps agreed by rolling digest. Another 65,536 rays tested cache seams, axis ties and zero components, all three water policies, origins beyond the window, limits and the ceiling. The hit count (37,806) and every cumulative digest of distances, materials, normals and positions agreed. These checks sample the space of possibilities. The full bridge PNG checks above compare the actual bytes.

[0.3 results](../reports/cinema/Lens04Baseline.txt) · [Cinema C results](../reports/cinema/Lens04C.txt) · [Cinema ARM results](../reports/cinema/Lens04ARM.txt)

## Temporal A/B

The same ROM took four-sample measurements at 4,320 fixed sensor locations. One alternative held per-pixel sample numbers at 0–3. The other used 4–7 for the next view. Both use the same four sub-pixel locations, while the second changes dithering, the sun perturbation and, when open, the pupil samples. The world and clock stayed fixed. The camera either stayed still or slid one Q8 unit (1/256 block) along X. The test counted changed sensor pixels and summed absolute channel differences in five-bit code units inside the cartridge.

| Aperture | Movement | Stable pixels changed | Shifted pixels changed | Stable sum | Shifted sum |
| --- | --- | ---: | ---: | ---: | ---: |
| 0 | none | 0 | 2,158 | 0 | 3,379 |
| 0 | 1/256 | 212 | 2,206 | 387 | 3,546 |
| 3 | none | 0 | 2,775 | 0 | 6,469 |
| 3 | 1/256 | 228 | 2,775 | 415 | 6,520 |

**Use stable sensor samples.** The fixed grid and golden-angle pupil retain detail between nearby views. The cost is a sensor-fixed noise pattern and occasional shimmer when edges cross sample boundaries. This small experiment isolates seed noise. It cannot guarantee temporal quality through every camera move. Adaptive extra bounce work at high-contact corners is retained in Experimental+. Variable primary sample counts and temporal blur could introduce visible discontinuities or mix distinct world states. They are outside this reference-compatible path.

## Repeat locally

With the same toolchain as the main build and the local static mGBA core, run the following from the project root. The first test needs only the source tree. The next two use the tagged history in the bundle. The final command performs the long reference exposure in an isolated build directory.

```sh
make -f tests/lens04.mk TEST_REST_US=0 lens04
make -f tests/lens04.mk TEST_REST_US=0 lens04-historical
sh tests/lens04_bridge.sh full
```

The historical comparisons use the archived 0.3 gallery and the same PNG writer. If compression library versions differ, also compare decoded pixel samples before diagnosing a shader change. No production frame is sourced from these engineering fixtures.
