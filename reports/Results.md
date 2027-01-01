# World & Optics · 0.3.0 engineering record

![The summit](../gallery/world/summit.png) ![The islands](../gallery/world/atoll.png) ![The lamp](../gallery/world/portico.png)

**Private experimental candidate.** The strongest end-to-end result is the arch. An ordinary Lua-subset pack reacts to a plank, places 13 more blocks over successive callbacks and stops. The camera then sees the same lintel in [colour](../gallery/world/portico.png) and [measured depth](../gallery/world/portico-range.png). The edit can survive a cartridge save. No special builder or scripted image was added to the engine.

[Interactive darkroom](../gallery/world.html) · [Guide](../README.md) · [API](../docs/WorldAPI.md) · [Hardware tests](../docs/Hardware03.md)

## Provenance

The isolated branch world-optics descends from tag scripting-0.2.0 at `b9170e82b23855eb98dd92c7c08e5011821acf9a`. The source was recovered locally with its earlier history and releases left intact. The [original report](v02/Results.md), [hashes](v02/SHA256SUMS) and [reproduction log](v02/reproduce.log) describe the starting point. The baseline ROM is `abeb6b10abd470d24f8f8e43d0340b406266b9681a7c1303818f14970a4a425a`. Before engine work the isolated rebuild matched it, the empty ROM and all three packs. Its native tests passed. A subsequent [repeat in mGBA](v02/Repeat.txt) matched every line of its archived motion benchmark. The same three original packs still compile byte for byte.

The 0.3 candidate SHA-256 is `8481c7480215021dff640f38e3be4d5800eebb788d922a963b41cb4601b8f21f`. [Build hashes](../SHA256SUMS) cover all ten packs. Original code remains Apache 2.0. Measurements below are from the headless mGBA 0.10.5 core using synthetic saves or from native tests as indicated. No physical timing, power consumption, cartridge save retention or AGS-001 screen quality has been verified.

## Memory and cartridge

| Quantity in bytes | 0.2 | 0.3 | Change |
|---|---:|---:|---:|
| ROM including padding | 524,288 | 1,048,576 | +524,288 |
| ROM text and constants | 209,408 | 229,464 | +20,056 |
| Engine including initialised fast copy | 227,932 | 247,708 | +19,776 |
| IWRAM linked | 18,524 | 18,244 | −280 |
| Static EWRAM | 242,172 | 243,488 | +1,316 |
| EWRAM unallocated | 19,972 | 18,656 | −1,316 |
| Measured system stack high water / 5,632 | 1,248 | 1,280 | +32 |
| Measured IRQ high water / 408 | 100 | 100 | 0 |
| Runtime heap | 0 | 0 | 0 |

[Link totals](Cartridge.txt) · [Section detail](Memory03.txt) · [Original](v02/Cartridge.txt). The fast region is capped at 26 KiB before stacks, leaving 8,380 bytes within that allocation. Observed untouched stack bytes were 4,352 system and 308 IRQ. Canary high water depends on control flow and interrupt timing. It cannot prove a maximum. The linker checks bank collision. The 384 KiB engine reservation leaves 145,460 bytes before its 48-byte seal. Ten 64 KiB slots contain 146,020 actual pack bytes. The 1 MiB image leaves 31 MiB of nominal 32 MiB ROM space outside this layout. No dynamic cartridge access is assumed.

The 128 × 128 × 24 rolling four-bit cache occupies 196,608 bytes. Tops add 16,384, the generator tile 768 and GameSave 16,364. Scripts including queues occupy 1,616 and the registry 168. The photographic workspace is 5,760 bytes shared between accumulation and filtering. Even a full four-bit depth plane would exceed free EWRAM by 544 bytes. Survey rays emit their result immediately. Optional finishes recompute local depths. This spends time without subtracting a voxel from gameplay. See [optics and memory alternatives](../docs/Optics03.md).

## Gameplay

Each scan here means a full 280,896-cycle LCD refresh period. The harness counts completed moving draws separately from changed LCD captures and reports GBA seconds using 16,777,216 cycles/s. It never divides by the host's fast-forward time. A repeated sky view can be redrawn without changing any pixels.

| Scene | Refreshes | 0.2 → 0.3 draws | 0.3 changed frames | Changed Hz |
|---|---:|---:|---:|---:|
| Turn | 256 | 52 → 52 | 52 | 12.13 |
| Tilt up | 58 | 13 → 13 | 13 | 13.39 |
| Open sky | 256 | 59 → 59 | 50 | 11.67 |
| Tilt down | 94 | 20 → 20 | 20 | 12.71 |
| Ground | 256 | 71 → 71 | 71 | 16.57 |
| Walk | 200 | 34 → 34 | 34 | 10.15 |
| Swim | 200 | 60 → 60 | 60 | 17.92 |
| Riverbed | 256 | 78 → 78 | 78 | 18.20 |

[Before](v02/metrics.txt) · [Candidate](metrics.txt). All scripts off, all packs installed. One poll per refresh. First visible change in four to seven refreshes. Turn mean draw cost moved from 1,148,204 to 1,148,190 cycles. Walk peak simulation batch moved from 100,318 to 97,294. A batch can cover multiple ticks. Original and new stationary settle times were 49 scans. No loss of completed draws in this route. This sample does not bound other seeds or angles.

Discovery including integrity checks rose from 724,312 cycles with three packs to 2,136,126 with ten. The three-pack 0.3 build measured 741,274. The packaged title arrived after 282 refreshes versus 273. [World run](World.txt) includes startup progress and audio, measuring 63,074,645 cycles for the original cache, 37,654,441 for Alpine and 40,463,408 for Archipelago. The 19-scan Alpine turn in the movie is too short to extrapolate sustained performance.

### Scripts and overload

* [Pulse and Signal](ScriptPairs.txt) took 1.1874% combined VM and palette work across 2,512 scans, up from [0.6897%](v02/ScriptPairs.txt). With the two enabled, one turn drew 51 versus 52 views and walking remained at 34. The disabled path skips the interpreter. Its VM meter reads zero, which excludes the branch itself.
* [Six live scripts](World.txt) including an arch build cost 5,323,842 VM cycles and 115,540 palette cycles over 823 scans, or 2.3529%. Peak script tick 25,775 cycles. No callback drops or refused arch edits. A subsequent full turn in the measured window produced 50 draws. This includes a different view from the baseline. Script meters exclude any extra views caused by edits.
* [Four deliberately expensive division programs](ScriptBanks.txt) executed one 64-word callback per tick under weighted admission. Over 326 ticks the test reserved 20,864 words and saw 1,235 drops. Mean 35,513 cycles compared with [62,377](v02/ScriptBanks.txt) under the prior unweighted rule. Draws improved from 36 to 41 in the 240-scan trial. This is a throughput trade. More callbacks were shed.
* The [cost lab](Weights.txt) uses assembled ROM variants differing only in their event code. Mean cycles per tick were 6,044 for a tick return, 19,218 for 15 load/add/store groups, 19,263 for multiply, 23,197 for divide and 27,712 for 12 three-coordinate queries. DIV weight six is conservative for the zero-valued dividend in this test. Weights are scheduling priorities, not cycle conversions.
* The striking result was Tides. Two commits took 175,236 cycles combined, with one taking 173,819. A first edit can use the live base. Restoring an edited cell regenerates its tile to refund the delta. The first idea of a single commit **every** tick left little protection against a near-full sorted edit table. The final limit is one every eight ticks. In the cost lab a deliberately overproducing writer with 4,070 existing synthetic edits reached 425,866 cycles for a commit and 52,415 average script cycles per tick. Visible frequency fell to 9.33 Hz. The 5% goal applies to typical use. Overload can still cause missed frames and denied edits.

### Terrain

[Codec experiment](FieldCycles.txt) and [format guide](../docs/Terrain03.md). A byte grid alone fills a slot before headers. Five-bit samples take 40,960 bytes and fit all possible columns with constant-time random access. The Alpine run stream only took 23,218 bytes, but finding an arbitrary position would require additional indexing or replay and its worst case exceeds a slot. Thumb beat ARM for this isolated sequential decoding loop, 76.50 versus 111.00 cycles per packed height including digest work. The full engine retains its ARM build. The tested terrain generator is fast enough to avoid adding a separate hot decoder. The finite survey covers 256 × 256 of the 2,048 × 2,048 world. Its boundary rule matters. Height fields initialize the surface, with editable volume, trees and caves generated on cartridge.

## Photography

The original [optics experiment](Plates.txt) used the independently recoverable nine-pack build at commit `7b765ec`. The [ten-pack repeat](FinalPlates.txt) matched all 31 raw captures and the scan timings. The native shader check compared 18 finished frames including the full long exposure. The baseline and 0.3 Photo and Fine bridge captures were byte-identical. Photo cost 1,297 versus 1,085 scans (+19.5%) and Fine 5,226 versus 4,395 (+18.9%). Preview on the ordinary [lens route](lens-0.txt) took 947 versus [809](v02/lens-0.txt) scans. The general tracer performs additional interface work. These regressions matter for composing and exposing, while the rolling gameplay renderer follows its existing path.

Experimental+ completed 4,915,200 primary samples, 249,645 scans, **4,179.73 GBA seconds**. First complete colour pass in 1,950 scans. Refinement concentrates on narrow strips. At halfway the first 76 rows already matched the finished bridge. No accelerated exposure video is used. The [film](WorldFilm.txt) presents 62.45 seconds of gameplay at cartridge cadence with game audio. It retains one frame per two scans, enlarged by nearest neighbour and encoded H.264/AAC. The gallery uses the 240 × 160 PNGs directly. Its [35 navigation and coordinate tests](Gallery.txt) ran against a DOM shim. No physical display or browser-specific colour checks are implied.

The [locked tripods](Tripods.txt) include above-lake, island and post-construction pairs. The harness verifies position, angles, phase, live clock and edit count for each pair. The centre of the arch exposure measured 33,100 Q12, about 8.08 blocks. The [analytical plane test](Native.txt) measured 0.000976 mean and 0.004375 maximum absolute range error in blocks before display mapping. The 32-level grey ramp has far larger display quantisation. The artistic false-colour ramp improves separation. Water transmission, finite bounce sampling and glow are approximations. There is no claim of photographic ground truth, volumetric atmospheric transport, adaptive convergence criterion or infinite accumulation.

## Verification matrix

| Evidence | Result |
|---|---|
| [Native game](Native.txt) | PASS movement, collision, edits, four corners, 1,272 guarded renders, save faults, ray optics |
| [New host suite](WorldHost.txt) | PASS 578 checksum-repaired malformed packs, 5,024 prefix cuts, 2,880 independently predicted random draws, triggers and timers, eight-way fairness, isolation and example interactions |
| [Map integrity](WorldHost.txt) | PASS 65,536 heights and 1,572,864 voxels per map, RAW/PNG/formula import, borders, cache eviction |
| [Save transactions](WorldHost.txt) | PASS 137 first-save interruptions and 16,377 update cut points at custom capacity. Mixed identities, wrong CRC, lengths and version mismatches rejected |
| [Previous scripting ROM](PreviousSave.txt) and [previous loader](ScriptSave.txt) | PASS synthetic edit and save through each original, load with active scripts, verify no early write, explicit save then reopen in original |
| [Cart protection](save.txt) and [custom terrain](World.txt) | PASS foreign boot, backup recovery, missing-pack protection, restored Alpine edits, switching saved terrain locks writes |
| [Original script suite](ScriptHost.txt) and [palette comparison](ModPairs.txt) | PASS separate OSVM 1 reference on 1,800 snapshots, 230,400 matching scene indices, identical independent Mode 3 photos |
| [Real ROM controller tape](World.events) and [cold replay](World.txt) | PASS 4,314 scans including terrain swaps, six scripts, time steps and save. Final image, all 80 meters and 32 KiB synthetic SRAM identical. [Repeat](Replay.txt) with `make replay` |
| [Cancellation](cancel.txt), [optics](Plates.txt), [mod controls](World.txt) | PASS paused simulation, filter and exposure cancellation, stack checks, ten packs, preset restoration |
| [Handheld qualification](../docs/Hardware03.md) | Pending Alex's SP and EverDrive test |

The first construction take aimed too far along the slope and captured an honest OUT OF REACH. Pointing the camera fully down fixed the setup. A separate early Alpine view had a tree blocking the lake. Changing the terrain pack's plant seed opened the sightline without a renderer exception. One test also assumed that an enabled glow pass cost zero work units. Its expectation now counts 38,400 extra filter positions separately from primary samples.

## Next milestone

Prioritise a resumable **tile refresh and edit journal**. The measured restore spike dominates worst-case world scripting. Cache or reconstruct the base material for touched columns and profile an indexed edit structure before increasing the write rate. Add observed results back to scripts through bounded completion events, without routing writes into placement callbacks. Keep script state session-only until a migration design can protect historical saves. For the camera, profile the air-only path and compare adaptive sampling against the fixed 128-sample reference. Physical qualification should precede any relaxation of margins.
