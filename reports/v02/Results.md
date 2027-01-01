# OpenSP Scripting 0.2.0 · engineering results

**Private hardware candidate.** The original bridge lights respond to two independently compiled Lua-subset programs in headless mGBA 0.10.5. A third variant changes both the period and colour by editing Lua and repacking the same engine. No one has qualified this version on a physical SP or EverDrive. [Try it](../../README.md) · [Watch the lamps](../../gallery/scripts.html) · [Hardware checklist](../../docs/Hardware.md)

![The unmodified Miami palette](../../gallery/script/base.png) ![Pulse after a timer expiry](../../gallery/script/lit.png)

## Starting point

The [preserved release](../loader/Release.sha256) is tag mod-loader-0.1.0, commit fac3bfe294096e211277c66cadcbaef4d0e4eae8. The independent scripting repository retains this tag and licensed-alpha-source. The new working branch is scripting-0.2.0. The earlier project directories were left in place. Before changing the engine, a clean local export rebuilt the game, empty engine and Miami pack byte for byte. The ROM SHA-256 was f39ea69a0ae2964528273f5881b6493b06d7f0d48f3baa4de551023477d60e53. The original palette pack hash appears below.

The [baseline run](../loader/Run.log) covered native tests, the old mod suite, headless game tests, paired palette scenes, the test shelter and exposures 0 and 2. The [previous report](../loader/Results.md), [loader measurements](../loader/metrics.txt) and [legacy save test](../loader/ModSave.txt) provide the context. All automated saves were synthetic, memory-backed images. The cartridge, microSD and existing saves were never used.

## Resource ledger

Measured from the two Clang/LLD ARM builds in bytes. Engine image sums cartridge text and read-only data with the load image of the hot section. ROM length includes padding. Working RAM numbers are linked sections. The two stack rows are high-water marks observed by scanning sentinel words after tests, so they are lower bounds on the all-path worst case.

| Region | Loader 0.1.0 | Scripting 0.2.0 | Increase | Remaining in 0.2.0 |
|---|---:|---:|---:|---:|
| Complete ROM | 524,288 | 524,288 | 0 | 33,030,144 addressable bytes beyond image |
| Text including tables | 201,800 | 209,408 | 7,608 | Included below |
| Engine image | 220,312 | 227,932 | 7,620 | 34,164 before seal |
| EWRAM | 241,552 | 242,172 | 620 | 19,972 |
| Linked IWRAM | 18,512 | 18,524 | 12 | 8,100 to linker cap |
| System stack | 1,208 | 1,248 | 40 | 4,384 of 5,632 |
| IRQ stack | 100 | 100 | 0 | 308 of 408 |

The baseline had 41,784 engine bytes, 20,592 EWRAM bytes, 8,112 linked IWRAM bytes and 4,424 system stack bytes available. Both builds reserve the same stack areas beyond the 26 KiB hot-section limit. The 32 MiB ROM window is a hardware bound. This ABI still accepts just four fixed slots. Its 61,996 bytes of actual pack data occupy three slots, leaving one free. [Baseline link](../loader/Cartridge.txt) · [Candidate link](Cartridge.txt) · [Static stack and map extracts](ScriptMemory.txt)

The 620 additional permanent bytes cover 584 bytes of scripts, 16 more registry bytes, four 32-bit control values and a four-byte edit material. The VM is ROM code. The CRC routine accounts for the small IWRAM delta. No runtime heap or additional VRAM. The compiler reports logical resource needs inside fixed buffers. Temporary operand and local arrays share the current function's stack frame. The VM tick has a 216-byte static compiler frame. Stack measurements include audio interrupts and the discovery scratch table.

| Actual pack | File | Code | Constants | State | Operand high water | Longest reservation |
|---|---:|---:|---:|---:|---:|---:|
| Pulse | 216 B | 28 B | 12 B | 4 B | 4 B | 11 |
| Signal | 212 B | 24 B | 16 B | 0 B | 8 B | 9 |

[Disassemblies](Instructions.txt) include the timer and event bindings. [Instruction layout experiment](../Dispatch.md) gives the stack versus register trials. [Architecture](../../docs/Scripting.md) distinguishes measured choices from design evaluations.

## Boot and gameplay

Timer counts below come from the emulated console timer pair at 16,777,216 cycles per emulated second. The display cadence is 280,896 cycles per refresh, approximately 59.73 Hz. Host execution speed, intentional sleeps and video encoding are excluded. The boot timer brackets the bank scan including validation. The scan runs once per boot.

| Bank | 0.1.0 cycles | 0.2.0 cycles | 0.2.0 calculated ms |
|---|---:|---:|---:|
| Empty | 1,032 | 2,555 | 0.152 |
| Miami only | 623,897 | 626,089 | 37.32 |
| Four full palettes | 2,494,028 | 2,498,044 | 148.90 |
| Miami + Pulse + Signal | n/a | 724,312 | 43.17 |

The latter increased discovery by 98,223 cycles over Miami alone on this engine. Both loaded the default world and reached the title in 273 display scans. [Previous banks](../loader/ModBanks.txt) · [Current banks](ModBanks.txt) · [Demo trace](ScriptDemo.txt)

The following columns count completed moving-world draws. They exclude LCD repeats, stationary refinement and palette-only changes. The baseline and new cold routes use matched input beginning after opening. The second pair enters the Mods menu and then follows its own fixed route in both runs. Compare within a pair. Minor scan alignment changes can move a draw across a measurement boundary.

| Segment | Scans | Cold 0.1 | Cold 0.2 off | Paired 0.2 off | Paired 0.2 both |
|---|---:|---:|---:|---:|---:|
| Turn | 256 | 52 | 52 | 52 | 52 |
| Tilt up | 58 | 13 | 13 | 13 | 13 |
| Sky turn | 256 | 59 | 59 | 59 | 59 |
| Tilt down | 94 | 20 | 20 | 20 | 20 |
| Ground turn | 256 | 71 | 71 | 70 | 71 |
| Walk | 200 | 34 | 34 | 34 | 34 |
| Swim | 200 | 60 | 60 | 60 | 59 |
| Riverbed | 256 | 79 | 78 | 78 | 77 |

Walking works out to 10.15 draws/s, turning 12.13. Paired swim went from 17.92 to 17.62. The paired riverbed display changed 78 times with scripts active, but only 77 new motion draws completed, or 17.96 draws/s. Equal colours can hide a new draw and palette changes can alter pixels with no new geometry. The logs retain both counters. Disabled scripts skip execution. Their checks have a small cost, including a 340-cycle increase in peak turn simulation batch time on the cold route. The older after-menu route produced identical draw counts with its Miami-only configuration on both engines.

[Cold 0.2 run](metrics.txt) · [Previous menu route](../loader/Control.txt) · [New menu route](Control.txt) · [Miami](Miami.txt) · [Matched script route](ScriptPairs.txt)

### What the scripts cost

Over 2,512 play refreshes with both scripts enabled the game measured 4,552,446 cycles in the tick probes and 314,391 in palette work. Together this is **0.6897%** of the 705,610,752-cycle window. The route includes 100 stationary scans after each of nine segments. Pulse runs periodically and Signal is listening. The demo separately exercises a successful placement and recorded a peak of 6,788 tick cycles. The timer spans include some probe work and any overlapping interrupts, exclude waiting for blank, calls outside the brackets, event enqueue on edits and final meter stores. This is a sampled cost of the instrumented regions, not a guarantee on frame time or total CPU overhead.

The [first integration](ScriptFirst.txt) took 0.8450% on the same movement window. Caching the combined effect mask and avoiding full diagnostic refreshes on idle ticks reduced this. In both runs one fixed LCD sample read an eight-unit day difference, two simulation ticks, while the renderer was busy. Initial strict comparison failed there. The revised test logs transient deltas, bounds them to six scans at intermediate checkpoints and still requires exact position, orientation, selected block, edit count and resolution. It requires exact time again after settling and on reset. These checks and the paired photographs passed. This is timing variation relevant to input recording. Determinism is defined at the simulation-event boundary.

**Overload is real.** Four deliberately expensive scripts each request a 64-instruction job on every tick. Each callback includes 15 large signed divisions. The 128-slot cap admitted two jobs per tick. Across 326 measured ticks the runtime reserved 41,728 slots, averaging 62,377 cycles per tick, approximately 22.2% of a refresh. The observed peak was 64,219 cycles. Turning produced 36 draws in 240 scans, 8.96 draws/s. The accumulated overflow count was 814 by the end of the test, including warm-up. The game kept running. This synthetic workload exceeds the 3% typical target. An instruction budget bounds work but does not equalize the costs of different opcodes. [ARM arithmetic, isolation and stress log](ScriptBanks.txt)

## Verification record

- [Desktop and sanitizer suite](ScriptHost.txt) passed 12 compiler tests including 1,500 source mutations, deterministic compilation, unsupported syntax and API diagnostics. The independent C registry went through 1,112 exact-length scans, including truncations, CRC faults, repaired malformed records, duplicate IDs, dependencies, stack errors and opcode/branch sweeps. One early discrepancy allowed unused nonzero RET operands on the console. The verifier now rejects them and the repaired fixture remains in the suite.
- The [independent Python model](../../tests/reference_vm.py), source formulas and native C execution agreed on 1,800 tick snapshots covering all 30 operations. This comparison runs the C VM on the host. A separate ARM integration test compared 616 observed signed-wrap, floor-division and modulo results to a host formula. Native tests also checked 100,000 storm ticks, rejected delays, fault cleanup and 256 restarts.
- In mGBA, a repacked experiment edited only Lua to drive green lamps every 30 ticks. A duplicate, an unmet palette dependency and a CRC-correct backwards jump occupied the other slots and were skipped. A different bank verified that a zero divisor stopped just the failing script. The [standard film run](ScriptDemo.txt) applied Miami, enabled both scripts, observed the first transition on tick 121, placed a lantern, verified a yellow override and restoration, repeated six on/off cycles, reset at the lookout, saved and rebooted.
- The [original native suite](Native.txt), [legacy loader tools](ModHost.txt), [palette pairs](ModPairs.txt), [synthetic save faults](save.txt), [alpha round trip](ModSave.txt), [shelter](Shelter.txt) and [cancellation and mute](cancel.txt) passed. The earlier one-palette tests use build/palette.gba, the new engine repacked with just Miami to retain the original menu assumptions. A [direct 0.1.0 → 0.2.0 → 0.1.0 round trip](ScriptSave.txt) read an old edit, ran both scripts, verified every SRAM byte before explicit save and reloaded the updated terrain on the older engine.
- [Preview](lens-0.txt) again took 809 scans for 38,400 samples, 13.545 emulated seconds. [Fine test exposure](lens-2.txt) again took 4,409 scans for 153,600 samples, 73.819 seconds. See the [previous preview](../loader/lens-0.txt) and [previous sunset](../loader/lens-2.txt). The additional paired scene cancelled an exposure and then completed one in 782 scans per run. During photography the active script stayed on tick 184. The complete 240 × 160 output matched exactly between active and disabled trials. Only presets 0 and 2 were rerun to completion in this qualification.
- [Nine script captures](../../gallery/scripts.html) are native emulator frames. [Movie metadata](Film.txt) records 662 video frames in 22.17 seconds at half LCD cadence, nearest-neighbour 4× scaling with game audio. The full package contains media/OpenSP-Scripting.mp4. The separate photo in the gallery comes from the matched test.

## Release identity

SHA-256 digests of the independently rebuildable cartridge and packs follow. The exporter extracts the source archive in an empty project-local folder, compiles again, reruns host checks and compares the bytes. See Rebuild.txt and SHA256SUMS beside the release archives.

~~~text
abeb6b10abd470d24f8f8e43d0340b406266b9681a7c1303818f14970a4a425a  OpenSP.gba
09ea0ff0ccb3419362d23516363b6fada428b1222ddea9ecc31695d01d2e55dc  build/Miami-Nights.ospk
8e27436b9fb8461e1763f1a4a3403eeaa1cf00e0d4c605ee46b3dc7eccd65b7b  build/Pulse.ospk
2785f19a22c5844ad9795861dafbdbc8b4428a76d986e2e46123142e8616e4a3  build/Signal.ospk
cfb371634723ed726f9e3c30d9b0436c1d39be76324fe54ff8eadc957d0c4a03  build/empty.gba
~~~

**Limitations and next step.** Effects change whole material shade ranges. One placement cannot illuminate just its neighbours. Script state is session-only. The queue can lose work by design. No physical compatibility claim follows from emulation. First run [Alex's checklist](../../docs/Hardware.md). The recommended next engineering milestone is measured per-opcode scheduling cost and a replayable input/event trace before adding world writes or more complex behaviours.
