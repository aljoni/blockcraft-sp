# Preserved alpha • Estuary qualification

> Historical engineering record. Some measurements refer to original commit IDs and local artefacts excluded from the [source export](../../docs/History.md).

Historical report for the alpha engine. See [the loader measurements](../Results.md) for the experimental build. The alpha video remains in the separately preserved release.

Candidate SHA-256 `8efd2b49a7b8dfa2f27f976cd887d385fd93f9836632721165f07405fc46d189`. **Emulator and native qualification only.** No physical console timing or EverDrive persistence claim is made.

## Method

The GBA runs its own code under headless mGBA 0.10.5 with its high-level BIOS implementation. The Apple Silicon harness supplies buttons and synthetic SRAM. It reads the LCD framebuffer, audio stream and an instrumentation array in emulated EWRAM. The simulated hardware's 16,777,216 clocks/s and 280,896 clocks/refresh yield 59.7275 refreshes/s. The host is free to run at another speed. Cycle figures below are target clocks, including any interrupt work during an interval. Host elapsed time is irrelevant.

**Image throughput** compares every complete 240 × 160 output with its immediate predecessor, including HUD, counting changes and excluding repeats. The separate quick-draw counter counts new completed motion renders even when all pixels happen to match. Sampling windows can straddle a staged refinement or the first or last LCD scan. An entirely sky-facing rotation in particular can generate identical images. The script measures from button submission to the first changed LCD frame in the window. These figures do not measure physical switch or LCD latency, and a change in a periodic effect can also trigger the comparison.

## Movement

[Raw motion log](metrics.txt) from tests/suite.c. The title appeared after 270 emulated refreshes, about 4.52 seconds. The first cache build with its 16 progress updates took 61,841,654 cycles, 3.69 s. Milestone 02 measured 55,141,172 cycles for its simpler unedited cache setup without those updates. The test cabin with 1,148 supplied overrides took 70,568,849 cycles including progress.

| Motion | Refreshes | Quick draws | Different displays | Changed/s | First change, scans | Mean draw cycles | Longest draw cycles |
|---|---:|---:|---:|---:|---:|---:|---:|
| Turn at lookout | 256 | 52 | 52 | 12.13 | 7 | 1,147,425 | 1,280,899 |
| Tilt up | 58 | 13 | 13 | 13.39 | 7 | 900,356 | 1,204,462 |
| Rotate looking high | 256 | 59 | 50 | 11.67 | 5 | 925,019 | 1,158,438 |
| Tilt down | 94 | 20 | 20 | 12.71 | 5 | 1,044,624 | 1,278,983 |
| Rotate facing ground | 256 | 71 | 71 | 16.57 | 6 | 736,907 | 1,133,340 |
| Walk downhill | 200 | 34 | 34 | **10.15** | 7 | 1,236,588 | 1,393,328 |
| Swim | 200 | 60 | 60 | 17.92 | 6 | 607,350 | 1,051,735 |
| Turn near riverbed | 256 | 79 | 79 | 18.43 | 4 | 624,974 | 1,278,130 |

Polling was once per LCD refresh throughout. First changes took about 67–117 ms across those windows. The longest gap observed between quick draws was seven scans. In the walking window the largest observed player update was 99,810 cycles and the largest streaming batch was 247,772. Sixteen chunks arrived in 200 scans. Simulation timing covers foreground updates between sampling the loop and calling the streamer. The music and effects service consumed about 0.37–0.39% in the instrumented windows. This is a subset of IRQ work, not the whole interrupt cost.

The stationary lookout converged in 49 scans, **0.82 s** from the moving preview, including the quiet period and medium pass. Its last full pass accumulated 8,440,077 cycles of setup and drawing. Starting the next animated redraw does not make that last frame disappear. The final program bounds motion at 26 forward blocks and finer views at 38, or about 49 at a far corner before discretisation. These are configured practical limits with a tested 50-column cache safety envelope. Optical rays obey the [separate lens limits](../../docs/Optics.md). The world has 100,663,296 voxel addresses. Only 393,216 are resident. Neither map size nor sky art is a visibility measurement.

These are individual reproducible workloads rather than universal bounds. Sharp cache reversals, many scattered edits, enclosed constructions, a screen filled with water reflections or a large lamp population can all affect cost. No 30 FPS claim is supported.

## Choosing the walker

[Milestone 02 observations](Bench.txt) from seed 4217, yaw 48, pitch −14, 36-block forward cap. Each row in the raw log begins with the emulated scan number and name, then the instrumentation words starting at index 0. Words 4 through 8 retain the five most recent draw durations. These times exclude display wait, gameplay, sound and HUD.

| Prototype | Sampling | Cycles |
|---|---|---:|
| Full column walk | 120 × 80 | 3,013,979 |
| Per-pixel DDA | 120 × 80 | 26,415,278 |
| Highest layer control | 120 × 80 | 2,169,618 |
| Full column walk | 240 × 160 | 8,009,812 |
| Full column walk | 80 × 54 | 1,826,525 |

The shared walk was about 8.76 times faster in the matched-size comparison. Shader details differ, so this is a comparison of implementations. The highest-layer version lost the underside of the bridge. It is retained as a deliberately incomplete control. The scalar path was useful for selection and became practical for the separate photographic instrument. Read [what we tried and what we deferred](../../docs/Architecture.md).

## Stills

All five presets were run to completion with normal controller input. Preview, Photo and Ultra used the morning overlook. Fine and Experiment used the same raised sunset position at phase 64. They are two composition groups, so cross-group timing ratios include differences in scene complexity. Times start with exposure setup and include development and status updates.

| Preset / raw record | Samples/pixel | First coverage | Completion |
|---|---:|---:|---:|
| [Preview](lens-0.txt) | 1 | 13.545 s | 13.545 s |
| [Photo](lens-1.txt) | 1 | 20.008 s | 20.008 s |
| [Fine](lens-2.txt) | 4 | 18.283 s | **73.819 s** |
| [Ultra](lens-3.txt) | 16 | 21.799 s | 349.303 s |
| [Experiment](lens-4.txt) | 64 | 21.263 s | **1,357.884 s** |

The last photograph used 2,457,600 primary samples and took 22 min 38 s of emulated GBA time. The full image is visible well before the last rows finish. Equivalent results for a different angle cannot be assumed. The status bar counts primary samples. Total secondary ray counts have not been measured.

The near tree edges, lamp highlights and waterline settle, and the stochastic illumination grain diminishes. Comparing the initial and final sunset crops changed 19,420 of 27,840 pixels in Experiment. See [crop and change statistics](Refinement.txt). It measures the magnitude of change, not photometric accuracy. The interactive gallery slider uses the original first-sample capture, including its status strip. In the three [cancellation trials](cancel.txt), B returned control to the composition state in one refresh, including during setup. This measures detection. Redrawing the finder takes more time.

## Space

| Region | Linked or reserved bytes | Margin |
|---|---:|---:|
| ROM text including generated tables | 198,360 | Plus 18,224 bytes copied to IWRAM, then padding to 262,144 |
| EWRAM | 241,532 / 262,144 | 20,612 |
| IWRAM linked portion | 18,224 / 26,624 | 8,400 within enforced limit |
| System stack, observed | 844 / 5,632 | 4,788 |
| IRQ stack, observed | 100 / 408 | 308 |
| Mode 4 base pages | 2 × 38,400, second at offset 40,960 | Sprite tile storage starts at 81,920 |
| Mode 3 sensor | 76,800 in the same VRAM | Replaces the base pages while exposed |

The linker reserves 6 KiB of internal memory beyond its linked limit for the stacks and BIOS area. Sentinel scanning through the core's bus reads the deepest changed word on the tested paths. Stack measurements are a lower bound on worst-case use. No dynamic allocation is needed in the game. The terrain accounts for 213,784 external bytes, GameSave 16,364, overlay staging 4,160, exposure strip 5,760 and lens state 464. Remaining EWRAM use includes the key history, timers, UI, audio and alignment. The [header and section measurements](Cartridge.txt) are from the candidate. Local builds also emit build/opensp.map and compiler stack-use files.

## Verification boundaries

* [Native suite](Native.txt) includes undefined-behaviour and bounds instrumentation. It checks 1,272 guarded renders, motion and contact cases, reverse streaming, 152,770,176 cached cell comparisons, edit refund and eviction, maximum save size, all 16,377 write prefixes of a full update, 1,120 single-bit faults, 256 cold reloads and 371,658 optical pixel calls. The test lamp, blocker, reflected wall and hidden bounce fixtures check that those paths matter to actual output.
* [ROM save session](save.txt) creates, verifies, reloads and damages synthetic cartridge data. The older generation loads. A separate non-uniform image forces demo and remains byte-identical after play and an attempted save. A zero-filled explicit demo remains untouched. [Mute and cancellation](cancel.txt) includes a saved silent cold boot.
* [Shelter](Shelter.txt) uses tests/shelter.c to encode 1,148 test overrides into ordinary memory-backed SRAM. The production ROM generates the terrain, loads the edits and photographs the building. This is a scripted construction fixture. The continuous gameplay video instead begins with erased synthetic SRAM and uses button presses to explore, place, dig, save, cross the river and take a picture. The [tour log](Tour.txt) and [media probe](Video.txt) cover a single mGBA run. Sampling every other refresh gives about 29.86 video frames per second. The video uses integer enlargement and AAC audio from the emulator, high-pass filtered for DC and level-adjusted. No replacement music, composited scenes or accelerated exposure.
