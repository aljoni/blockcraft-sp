# OpenSP Cinema · A World Awakens

The most convincing test of this film is to stop it. Pick **09390**, develop the sunrise and press **Start**. Walk down to the bridge and take a plank out. The planks, piers, lamps and cottages came from 354 edits committed by the engine. They are still there when the camera hands control back to the player.

![Cold boot test](../gallery/receipt.png) ![Released into the world](../gallery/playback.png)

**Scope.** This is an emulator-qualified private experiment for ARM7TDMI. All scene images came from the cartridge program running under mGBA 0.10.5, through controller inputs and readback. There was no physical testing, use of personal saves, SD access, external rendering or music production. The original projects and releases remain separate. [Hardware procedure and patience warning](../docs/Hardware04.md).

## What the experiment delivered

The [210-second timeline](../cinema/awakens.json) has 12 shots, 6 acts and 12,600 addressable frames at 60 fps. The [cue sheet](../media/timing.json) and [edit decisions](../cinema/edit.json) are separate. The first short is a sevenfold time compression at 12 fps with two extra title cards. Its 350 photographic images include a 34-frame four-sample lens study. Ten moving-renderer views complete the handoff. The [full animatic](../media/animatic.mp4) is at real timeline speed and 6 fps. [First Sun](../media/sunrise.mp4) is a consecutive 60 fps photographic run, 9120 through 9719. Its 600 RGB555 outputs are all distinct. One-sample Film retained fine texture, the lamps and the water at acceptable cost. The costly reference uses 128 samples per pixel.

| Moment | Source frame | What to inspect |
|---|---:|---|
| Before Dawn | [00000](../media/stills/00000.png) | River without the original built-in crossing |
| Foundations | [02770](../media/stills/02770.png) | Underwater pilings, 63 committed edits |
| First Light | [04120](../media/stills/04120.png) | Growing deck, 109 edits |
| A Settlement | [05930](../media/stills/05930.png) | Lantern row, 198 edits |
| Sunrise | [09390](../media/plus/09390.png) | The 128-sample reference, 354 edits |
| Reveal | [10890](../media/stills/10890.png) | The valley from above |
| Handoff | [12330](../media/handoff/12330.png) | Compare the [same state through the lens](../media/stills/12330.png) |

Span and Hamlet are separately compiled OSPK scripts, scheduled at 22 and 84 seconds. The terrain generator omits its stock bridge only in this stage. No exposed shot depends on a preconstructed final model or a desktop image. The desktop evaluates camera splines, chooses keys, coordinates mGBA, expands channels, extracts and checks frames and encodes the results. An author can replace the entire second MiB using the [director's guide](../docs/Cinema04.md). The world is a small set. The settlement consists of two cottages, paths and planted greenery. Tracking follows keyframed targets. There is one sequence per cartridge and two builder slots. A user selects the sequence by mounting a different reel.

## Baseline and controlled changes

0.3.0 tag **world-optics-0.3.0**, commit **2bd9e6df5fdd8214de7e79f7b4991b7da72be37f**. The independent [baseline rebuild](v03/rebuild.log) matched the [original checksums](v03/check.txt) including ten packs and the empty bank. SHA-256 of the 0.3 comparison ROM is **8481c7480215021dff640f38e3be4d5800eebb788d922a963b41cb4601b8f21f**. The comparison copy is under comparison/ in the complete ZIP. The [current ROM hash and all twelve packs](../SHA256SUMS) are checked again during source extraction. All ten previous pack binaries still match.

The [0.3 metrics](v03/metrics.txt) and [0.4 integration run](cinema/Qualification.txt) use the same synthetic fixture. The timing unit is one LCD period, 280,896 emulated GBA cycles. Gameplay numbers count visibly changed images, excluding repeated presentations.

| Measurement | 0.3 | 0.4 |
|---|---:|---:|
| First title, refreshes | 282 | 282 |
| Stock world initialization, cycles including progress | 63,074,645 | 63,074,629 |
| Turn, 256 refreshes | 52 images | 52 images |
| Walk, 200 refreshes | 34 images | 34 images |
| Swim, 200 refreshes | 60 images | 60 images |
| Riverbed, 256 refreshes | 78 images | 78 images |
| Peak walking simulation, cycles | 97,294 | 97,316 |
| Stationary finish, cycles | 8,439,234 | 8,438,631 |
| Terrace Photo, refreshes | 1,416 | 831 |
| Terrace Fine, refreshes | 5,711 | 3,376 |

Across all eight tested motions the changed counts matched, including the slower walking test at 10.15 changes/s. The disabled Cinema path meets the 5% objective in these tests. Mean walking draw time decreased 12 cycles in 1.235 million. Peak simulation increased 22 cycles. These tiny differences have little practical value. The old synthetic save round-tripped through both versions. Camera cancellation, 4,314 legacy replay refreshes, compiler fixtures, terrain binding, script overload and native bounds checks passed.

Two isolated comparisons distinguish engine work from scene selection.

* [World restoration](EditIndex04.md) now skips unused layers, remembers pristine values and shifts long sorted suffixes with ARM register bursts. The 4,070-edit repeated restoration peak fell from 425,866 to 76,996 cycles. Mutation rate stays fixed. Batching further would change the simulation order. A cold cache and scattered edits remain expensive. One host fixture had been modifying an immutable terrain pack through an alias. The resulting stale cached answer exposed a missing rebind in the test. Rebinding after each simulated pack replacement now exercises invalidation explicitly.
* [Tracer tests and temporal study](../docs/Tracer04.md) moved more code into IWRAM and specialised the voxel crossing loop, integer root, ratios and light reuse. The same bridge Photo fell from 1,297 to 782 refreshes, beating even the earlier 1,085. Experimental+ fell from 249,645 to 139,909, about **69m40s to 39m02s**. Twenty matched final outputs agreed byte for byte. The ARM traversal lost to the optimised C kernel on the short sky ray test. The portable variant remains selectable at build time. No Thumb comparison is inferred.

## Memory

The [link map](cinema/Link.map) and [linker limits](../src/cart.ld) cover the complete cartridge. Initialized IWRAM occupies ROM storage too.

| Allocation in bytes | 0.3 | 0.4 | Change |
|---|---:|---:|---:|
| ROM image | 1,048,576 | 2,097,152 | +1,048,576 |
| Code and constants outside copied fast section | 229,464 | 237,156 | +7,692 |
| Linked IWRAM | 18,244 | 23,208 | +4,964 |
| Static EWRAM | 243,488 | 245,940 | +2,452 |
| Runtime heap | 0 | 0 | 0 |

This leaves 16,204 EWRAM bytes, 3,416 bytes under the 26 KiB fast-section limit and 132,804 bytes before the engine seal. The EWRAM increment is below the 4 KiB target. The 5,760-byte strip accumulator shares one union with a 4,800-byte filter ring and 5,440 bytes of replay scratch. The 720 held-key values take 1,440 additional bytes. A full RGB555 image stays in VRAM. There is no second full photographic buffer in EWRAM. The measured high-water marks for gameplay were 1,280 / 5,632 system bytes and 100 / 408 IRQ bytes. Production peaked at 1,432 system bytes. A separate rewind test reached 1,472, leaving 4,160 system and 308 IRQ bytes in the observed worst cases. These are exercised paths, not a proof of maximum stack depth.

## Reproduction and failure tests

The scout originally caught solid camera positions. After adjusting the path, the [final scout](cinema/Scout.txt) checked all 12,600 camera centres with zero solid contacts or refused mutations and reproduced the 252,000-byte calibration file. The release compares five logical groups on every replayed tick. It rechecks state after every exposure. A cold start to the last tick matched all 63,000 group digests. A second experiment interrupted the builder with photographs, rewound into the river and repeated the sunrise from cold boot. Two live recordings each replayed 158 controller samples. The [test log](cinema/Qualification.txt) covers deliberately changed checksums in each group, input range faults, geometry and cancellation. [Named differences](cinema/Fields.txt) are available when full states survive.

The [independent 09390 test](cinema/ColdHero.txt) launched a fresh process on the sealed ROM. It matched all 1,760 state bytes and 76,800 framebuffer bytes from production. It executed 4,915,200 primary samples and measured 55,060,391,232 emulated exposure cycles, equivalent to 3,281.855 seconds. The independent worker measured 117.523 s including seek and readback. The first unsealed [pilot](cinema/Pilot.jsonl) and [128-sample test](cinema/PlusPilot.json) were calibration runs only. Their outputs are excluded from production.

The [frame audit](cinema/Validation.txt) checked 2,354 captures covering 1,973 different timeline indices, including comparisons. Their exposure totals represent about 6 h 25 min 31 s of GBA computation. On matching indices the serialized simulation and camera agree across available renderers. The ROM's Gameplay pass uses the ordinary moving renderer at that pose. Its lower internal resolution is visible. A real free-play handoff is separately available. This does not establish identical trajectories through arbitrary pause menus or the entire streaming world. The shot camera stays inside a fixed resident window. The [wire and clock notes](../docs/Replay04.md) define the tested boundary.

The [checkpoint test](cinema/Checkpoint.txt) restored a temporary 397,312-byte mGBA snapshot in a new core after 18,400 of 38,400 samples, and separately at a tick boundary. A clean replay agreed in both cases. Production uses portable frame-level retries. A power loss during an exposure costs that exposure. The [restart drill](cinema/FarmTest.txt) also recovered torn RGB data, a missing PNG and corrupt state without changing an intact record. The [offline desk](../media/index.html) supports matched comparisons at 265 positions. [Automated UI tests](cinema/Dashboard.txt) exercised the client with a DOM shim. They do not qualify layout on every browser.

## Decision for the next cut

The [presentation A/B](cinema/Presentation04.json) compared the same three Film frames with normal LCD work and suppressed presentation in the direct mGBA core. Host time fell from 1.957 to 1.695 seconds and both buffers and states matched. No graphical emulator was launched. Two workers delivered 1.84× one-worker throughput on 16 dispersed Film frames. The consecutive sunrise took 167.23 wall seconds for 2.63 hours of emulated exposure. [All scene timings, short-job estimates and full projections](cinema/Feasibility.md) distinguish those measurements from extrapolations.

Use Film for movement. Budget approximately **1.16 hours** at two-worker benchmark throughput for 12,600 Film frames. Use Ultra selectively for focus changes and retain Experiment+ for hero prints. At the single measured sunrise cost, Experiment+ throughout would be about 17.17 Mac days on one worker. No such job is pending.

The foreground rack focus is visibly grainy at four samples. The underwater shot is deliberately dark and merits an SP legibility check. Slow movements reveal the 1024-step yaw, quantised horizon and changes of light-table cell. A short-range lens test should compare 8 and 16 stable samples next, with near-plane clearance and smoother daylight transitions. The current version keeps absolute-time frames independently reproducible. It uses stable patterns and fixed primary counts. Motion blur, variable primary sampling, a separate Research preset, host denoising and synthetic in-between frames are absent. A future renderer should first beat the [measured adjacent-frame baseline](../docs/Tracer04.md) on the lamp and water shots.
