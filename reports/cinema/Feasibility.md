# Can the SP make a film?

> Historical engineering record. Some measurements refer to original commit IDs and local artefacts excluded from the [source export](../../docs/History.md).

## Measured on the Mac

The pilot established composition and cost before starting a finite 600-frame shot. Timing uses monotonic wall seconds for the host and LCD counts for emulated time. Two independent mGBA 0.10.5 processes shared an ascending queue. They ran at utility QoS with no visible emulator, no external BIOS and no mixed audio output to the host. Tests used synthetic SRAM. The worker suppresses intermediate LCD presentation while leaving display timing and the ROM active.

The same 16 Film exposures took 9.779 s with one worker and 5.325 s with two, including process startup, output checks and publication. This is 1.636 vs 3.005 photos per second, a 1.84× speedup. Raw images and world records matched byte for byte. This short comparison does not justify an extrapolation to all cores.

| Queue | Frames | Active wall | Output/s | Total GBA exposure | Mean GBA seconds | Distinct buffers |
|---|---:|---:|---:|---:|---:|---:|
| animatic | 1227 | 54.78 s | 22.3994 | 9.2 min | 0.449 | 1226 |
| handoff | 57 | 1.72 s | 33.1692 | 4.42 s | 0.078 | 51 |
| draft | 17 | 6.52 s | 2.6066 | 2.7 min | 9.438 | 16 |
| stills | 17 | 10.46 s | 1.6258 | 4.6 min | 16.152 | 17 |
| ultra | 17 | 38.95 s | 0.4364 | 18.9 min | 66.800 | 17 |
| plus | 1 | 117.71 s | 0.0085 | 54.7 min | 3281.855 | 1 |
| depth | 17 | 5.31 s | 3.2035 | 2.7 min | 9.605 | 16 |
| normals | 17 | 5.26 s | 3.2340 | 2.6 min | 9.142 | 16 |
| sunrise | 600 | 167.23 s | 3.5880 | 2.63 h | 15.775 | 600 |
| story | 350 | 215.40 s | 1.6249 | 1.63 h | 16.813 | 350 |
| pull | 34 | 71.36 s | 0.4765 | 34.2 min | 60.431 | 34 |

Active wall excludes time paused. The preview batch dropped to one worker after a load spike. It includes throttle and restart checks. Gameplay is a short mixed-cadence batch. Static poses, coarse lighting and projection rounding can give identical pixels even at different ticks. The entire sunrise shot consists of distinct native frames. The story row includes the unblurred reference for the whole photographic edit. The short replaces 34 of those frames with the Ultra focus pull, then switches to the moving renderer. Read [the edit list](../../cinema/edit.json) for exact sampling.

## Matched exposures by scene

Cells are measured GBA seconds from the checked ROM, excluding reconstruction. The sparse views share the same tape ticks and camera keys. The separate 128-sample production test covers frame 09390 only.

| Frame | Shot | Edits | Draft | Film | Ultra |
|---:|---|---:|---:|---:|---:|
| 00000 | RIVER OF STARS | 0 | 11.45 | 14.63 | 59.39 |
| 01210 | RIVER OF STARS | 0 | 12.04 | 19.14 | 76.55 |
| 02099 | FOOTINGS | 34 | 9.56 | 16.63 | 67.21 |
| 02770 | BELOW THE SURFACE | 63 | 8.25 | 12.41 | 50.43 |
| 04120 | LIGHTING THE WAY | 109 | 8.97 | 11.50 | 46.88 |
| 05930 | LANTERN ROW | 198 | 8.19 | 18.70 | 76.05 |
| 07490 | HOMEWARD | 324 | 7.20 | 15.94 | 63.87 |
| 08200 | THE LAMPLIGHTER | 354 | 7.20 | 15.67 | 67.49 |
| 08850 | THE LAMPLIGHTER | 354 | 7.94 | 12.44 | 55.13 |
| 09140 | FIRST SUN | 354 | 9.96 | 15.44 | 66.87 |
| 09390 | FIRST SUN | 354 | 10.00 | 15.75 | 67.96 |
| 09630 | FIRST SUN | 354 | 9.95 | 15.87 | 68.38 |
| 09910 | FIRST SUN | 354 | 9.93 | 15.99 | 68.95 |
| 10890 | ABOVE THE VALLEY | 354 | 11.75 | 22.20 | 89.74 |
| 11500 | ABOVE THE VALLEY | 354 | 12.56 | 22.38 | 90.53 |
| 12330 | YOUR WORLD | 354 | 7.75 | 14.95 | 60.11 |

## Projected Mac production time

Every value below is an extrapolation. Each row uses the measured mean wall cost of its named queue, including its actual worker count and throttling. Film uses the 16-exposure benchmark in both configurations. The preview and gameplay estimates are particularly sensitive to small-batch overhead. The plus estimate repeats just one difficult view. These are planning scenarios, not guarantees. Encoding, offline periods, fault recovery and competing workloads can increase totals.

| Preset | 12 fps × 10 s | 24 fps × 30 s | 30 fps × 60 s | 60 fps × 210 s |
|---|---:|---:|---:|---:|
| Preview mixed | 5.36 s | 32.14 s | 1.3 min | 9.4 min |
| Gameplay ×2 | 3.62 s | 21.71 s | 54.27 s | 6.3 min |
| Draft ×1 | 46.04 s | 4.6 min | 11.5 min | 1.34 h |
| Film ×1 | 1.2 min | 7.3 min | 18.3 min | 2.14 h |
| Film ×2 | 39.93 s | 4.0 min | 10.0 min | 1.16 h |
| Ultra ×1 | 4.6 min | 27.5 min | 1.15 h | 8.02 h |
| Experiment+ ×1 | 3.92 h | 23.54 h | 2.45 d | 17.17 d |
| Depth ×1 | 37.46 s | 3.7 min | 9.4 min | 1.09 h |
| Normals ×1 | 37.11 s | 3.7 min | 9.3 min | 1.08 h |

| Preset • 210 s | 12 fps | 24 fps | 30 fps | 60 fps |
|---|---:|---:|---:|---:|
| Preview mixed | 1.9 min | 3.8 min | 4.7 min | 9.4 min |
| Gameplay ×2 | 1.3 min | 2.5 min | 3.2 min | 6.3 min |
| Draft ×1 | 16.1 min | 32.2 min | 40.3 min | 1.34 h |
| Film ×1 | 25.7 min | 51.3 min | 1.07 h | 2.14 h |
| Film ×2 | 14.0 min | 28.0 min | 34.9 min | 1.16 h |
| Ultra ×1 | 1.60 h | 3.21 h | 4.01 h | 8.02 h |
| Experiment+ ×1 | 3.43 d | 6.87 d | 8.58 d | 17.17 d |
| Depth ×1 | 13.1 min | 26.2 min | 32.8 min | 1.09 h |
| Normals ×1 | 13.0 min | 26.0 min | 32.5 min | 1.08 h |

The 0.3 benchmark scales to 609.5 console days, the isolated 0.4 bridge to 341.6 days, and the harder 0.4 production sunrise to 478.6 days at 60 fps for 210 s. The raw frame store alone would be 967,680,000 bytes. Allow space for the duplicate PNGs, manifests, masters and archive as well.

**Recommendation.** Lock the cut and cue sheet in Preview. Use Film at 60 fps for motion, reserve Ultra for actual focus pulls and test each at its working speed before committing. Experiment+ is best reserved for verifiable hero frames. Re-measure on a sustained sequence after each change to the script mix. No full-length photographic job was queued.
