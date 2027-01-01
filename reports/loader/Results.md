# OpenSP Mod Loader 0.1.0 · qualification

> Historical engineering record. Some measurements refer to original commit IDs and local artefacts excluded from the [source export](../../docs/History.md).

**Private experimental candidate.** Native host checks and headless mGBA 0.10.5 with its high-level BIOS passed. The loader has not been tested on a physical GBA SP or EverDrive. The owner-reported run of an earlier alpha does not qualify this ROM.

| Item | SHA-256 |
|---|---|
| Loader with Miami Nights | `f39ea69a0ae2964528273f5881b6493b06d7f0d48f3baa4de551023477d60e53` |
| Empty loader | `7e1bb566d8a1595ab7ecb796e46c5469e4d5c3a96f8c769f9b48ba43ba75df46` |
| Miami Nights OSPK | `09ea0ff0ccb3419362d23516363b6fada428b1222ddea9ecc31695d01d2e55dc` |

## Baseline

The reference was the clean licensed BlockCraft SP snapshot at **4cf6d99b7c2832e2468a475030be2559a33e3555**. The engine, tests and tools in its local release ZIP matched the Git export. I copied the alpha artefacts into a separate ignored local preservation directory, verified [all four hashes](../alpha/Release.sha256), rebuilt in isolation and matched the 262,144-byte alpha ROM byte for byte. The private experiment has an independent Git repository, a source baseline tag and no remote. The original source, release and earlier projects were left in place.

Before engine edits the alpha passed the [native tests](../alpha/Native.txt), [movement route](../alpha/metrics.txt), [saves](../alpha/save.txt), [cancel and mute](../alpha/cancel.txt), three historical milestone checks, [Preview exposure](../alpha/lens-0.txt) and [test cabin](../alpha/Shelter.txt). The [archival report](../alpha/Results.md) also covers the older long exposure sweep. Separate baseline measurements use the same host, compiler, linker and emulator library as this experiment.

## Space on the GBA

| Region | Licensed alpha | Loader | Change | Remaining on loader |
|---|---:|---:|---:|---:|
| Padded ROM | 262,144 | 524,288 | +262,144 | Three unused slots with Miami |
| ROM section .text including tables | 198,360 | 201,800 | +3,440 | See engine total |
| Engine image including IWRAM initialisers | 216,584 | 220,312 | +3,728 | 41,784 before 48-byte bank seal |
| EWRAM | 241,532 | 241,552 | +20 | 20,592 |
| Linked IWRAM, 26,624 limit | 18,224 | 18,512 | +288 | 8,112 within limit |
| System stack high-water observation | 844 | 1,208 | +364 | 4,424 of 5,632 |
| IRQ stack high-water observation | 100 | 100 | 0 | 308 of 408 |

[Alpha map summary](../alpha/Cartridge.txt) and [loader map summary](Cartridge.txt) come from the linked ELF. The loader has 280 bytes of fast checksum code plus associated alignment/linked code costs. Four pack pointers and three byte fields fit a 20-byte EWRAM registry with padding. Neither the 61,440-byte palette payload nor the 128-byte header is copied into work RAM. Static packs use 608 bytes. Slots remain 65,536 bytes either way. The player pays for fixed free space in ROM so repacking never relocates the game. Mode 4 keeps the two existing pages. There is no additional VRAM allocation or heap.

Stack numbers are sentinel observations across exercised paths including startup and the cabin, lower bounds on worst-case usage. The 1 KiB lookup table is temporary stack storage during validation. It is already represented in the observed stack value. The menu keeps a local registry copy for preview.

## Boot and menu

[Bank tests](ModBanks.txt) use target timer readings around discovery. The title counts include the ordinary 4217 terrain build and all startup work. Conversions use a 16,777,216 Hz CPU and 280,896 cycles per LCD refresh.

| Boot fixture | Accepted / skipped | Discovery cycles | Computed ms | Refreshes to title |
|---|---:|---:|---:|---:|
| Alpha | — | — | — | 270 |
| Empty | 0 / 0 | 1,032 | 0.062 | 270 |
| Miami Nights | 1 / 0 | 623,897 | 37.19 | 273 |
| Black static + Miami | 2 / 0 | 665,545 | 39.67 | 273 |
| Four complete cycles | 4 / 0 | 2,494,028 | 148.66 | 279 |
| Four damaged records | 0 / 4 | 1,246,704 | 74.31 | 275 |
| Duplicate and future amongst valid | 2 / 2 | 1,290,816 | 76.94 | 275 |

The first nibble-at-a-time CRC and separate high-bit scan cost 9,515,969 cycles with Miami. Combining four-byte loads, the RGB high-bit test and a temporary byte table brought the ROM-code trial to 2,353,011 cycles. The speed build in internal RAM took 590,997 cycles and 416 extra linked bytes. Size optimisation alone cost 1,071,052 cycles for 272 extra bytes. Unrolling just the four byte updates alongside size optimisation gave the chosen 623,897-cycle result. These intermediate experiments used the same pack. [Trial records](Discovery.txt) identify the builds.

At the lookout, the first Mods view took 36 scans including three harness settling scans. A sky change took 33 scans, about 0.55 s. Both perform one native render. Browsing packs then reuses the existing view on both pages. The camera and world clock resume unchanged. Label text and selection bars stay on engine colours even under a completely black pack.

## Gameplay

The harness compares each complete LCD image with its predecessor including HUD and counts differences. The polling rate is one sample per emulated refresh, about 59.73 Hz. Render times cover setup and rendering. They exclude the palette upload and presentation wait. The image-rate column includes those costs. All tests here are scripted routes with synthetic SRAM, not hardware timings or a statistically exhaustive benchmark.

| Scene | Alpha Hz | Loader straight to play Hz | After Mods, Original Hz | After Mods, Miami Hz | Miami first changed scan |
|---|---:|---:|---:|---:|---:|
| Turn | 12.13 | 12.13 | 12.13 | 12.13 | 7 |
| Tilt up | 13.39 | 13.39 | 13.39 | 13.39 | 6 |
| Open sky | 11.67 | 11.67 | 11.67 | 11.67 | 5 |
| Tilt down | 12.71 | 12.71 | 12.71 | 12.71 | 5 |
| Ground | 16.57 | 16.57 | 16.57 | 16.57 | 6 |
| Walk | 10.15 | 10.15 | 10.15 | 10.15 | 7 |
| Swim | 17.92 | 17.92 | 17.92 | 17.92 | 6 |
| Riverbed | 18.43 | 18.43 | 18.20 | 18.20 | 4 |

Compare [alpha](../alpha/metrics.txt), [loader default](metrics.txt), [matched menu control](Control.txt) and [Miami](Miami.txt). The direct runs both changed 79 frames over the last 256 refreshes. Both menu routes changed 78, so the one-frame difference also occurs without the override. Menu routes enter play at a different time. The exact cause of the one-frame shift was not isolated. Within the matched pair all eight counts, first-change delays and maximum gaps agreed. Mean walk rendering measured 1,236,727 cycles for Original and 1,236,726 with Miami. The other seven printed means agreed. This bounds what this experiment could resolve. It cannot establish zero CPU overhead.

On the straight route, stationary refinement remained 49 scans. The last pass used 8,440,077 cycles before and 8,439,396 after. All movement windows registered the expected poll count. No geometry or simulation code was changed.

## Integrity checks

- [Native regression log](Native.txt) covers 1,272 guarded renders, 152,770,176 voxel comparisons, collision and edits, 371,658 optics calls, 1,120 save bit faults, 256 cold reloads and all 16,377 prefixes of a full save transaction.
- [Mod host tests](ModHost.txt) exercise standalone compilation, independent binary fixtures, determinism, malformed inputs including repaired CRCs, duplicates and file protection. Address, bounds and undefined-behaviour sanitizers exercised 607 exact short prefixes of a one-row pack, 608 single-bit changes, long-row boundary cuts, registry capacity and 256 select/restore cycles.
- [Emulated bank tests](ModBanks.txt) include malformed magic, unsupported API and format, an erased tail, invalid bit 15 with repaired CRC, duplicate IDs, zero to four valid packs, repeated application and restoration, preview cancellation and protected controls. The tests compare background palette RAM against actual ROM words and all sixteen used OBJ colours against stock. A desktop compiler can refuse a record that the runtime must still safely handle.
- [Paired runs](ModPairs.txt) compared 38,400 indexed pixels at six matched moments, totalling 230,400 identical indices. Position, view, edits, equipped item, time and scale also agreed. On each pair 37,538 output pixels changed colour. Both independent 641-scan Preview shots were pixel-identical. The comparison gallery uses the measured mGBA framebuffers.
- [Save interchange](ModSave.txt) starts with an alpha save containing one placed block, checks that switching does not mutate it, reboots into Original, removes the block under Miami, saves and loads the edit in the alpha. [Ordinary saves](save.txt) also cover fallback and protected media. No physical save was opened.
- [Preview](lens-0.txt), [Fine at sunset](lens-2.txt), the [1,148-edit test cabin](Shelter.txt) and [cancel and mute checks](cancel.txt) passed. The new Fine shot completed in 4,409 refreshes, 73.819 emulated seconds. The earlier Ultra and Experiment full exposures remain historical evidence only.
- The [tutorial captures](Tutorial.txt) use the two-pack output of the beginner exercise. Removing both packs and reinserting only Miami rebuilt the exact one-pack ROM without recompiling any C.

Physical operation, flash-cart save mapping and visibility on the front-lit SP are pending [Alex's checklist](../../docs/Hardware.md). CRCs detect accidental damage. They do not authenticate a ROM. The closed API supports colours only. No direct card I/O, scripts, imported executable code, persistent mod state or altered save version is involved.
