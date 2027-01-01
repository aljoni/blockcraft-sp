# Reading the 0.4.0 measurements

These are release measurements in mGBA 0.10.5. The [original Cinema qualification report](../reports/Cinema04.md) records the workloads. The [reproduction tests](Screenshots.md) let you check individual views. No timings have been measured on an SP for this version.

## What changes while you play

One emulated display interval is 280,896 GBA cycles at 16,777,216 Hz, about 59.73 refreshes per second. The gameplay test counts visibly changed drawings over a fixed number of refreshes. Repeated presentations do not increase the count. The scene and movement determine the cost.

| Input | New images | Refreshes | Images per second |
|---|---:|---:|---:|
| Walk | 34 | 200 | 10.15 |
| Turn | 52 | 256 | 12.13 |
| Swim | 60 | 200 | 17.92 |

The counts matched 0.3.0 in eight motion tests. Peak walking simulation used 97,316 cycles and stationary refinement took 8,438,631 cycles in the fixture. These results apply to the tested route. A fixed cinematic Gameplay image is useful for comparing visual detail but gives no measure of continuous throughput.

## What changes while you wait

The camera freezes simulation. Exposure time counts the refreshes used to compute the image. Seeking, world reconstruction, control panels, checksums and desktop overhead are separate.

| Scene | Preset | Emulated GBA exposure |
|---|---|---:|
| Original terrace | Photo | 831 refreshes, about 14 s |
| Original bridge test | Experimental+ | 139,909 refreshes, about 39 min 02 s |
| Cinema 09390 | Film | 15.76 s |
| Cinema 09390 | Experimental+ | 55,060,391,232 cycles, about 54 min 42 s |

The older 0.3.0 bridge comparison took about 69 min 40 s. That is a different composition from First Sun. The [tracer notes](Tracer04.md) describe the changes. The handheld can take much longer for difficult exposures. Keep it powered. Cancelling or losing power discards the current exposure.

## Memory

The cartridge occupies 2,097,152 bytes including the 1 MiB reel. Static EWRAM uses 245,940 of 262,144 bytes. Linked IWRAM uses 23,208 bytes. The cartridge runtime allocates no heap. Photographic strip, filter and replay scratch storage overlap. The finished image occupies 76,800 bytes of video memory. Recorded peak stack usage across the exercised paths was 1,472 of 5,632 system bytes and 100 of 408 IRQ bytes. The remaining 4,160 and 308 bytes are observed margins. Longer sessions and untested inputs still need [hardware qualification](Hardware04.md).
