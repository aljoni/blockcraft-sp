# Determinism and the frame receipt

## Six clocks

* The LCD runs at 16,777,216 / 280,896 Hz. VBlank reads held keys into a 256-entry history. A display refresh can show the same partial image many times.
* Normal play consumes that history through stepPlayer, with the legacy action edge delivery per foreground poll. A live take instead samples held buttons and derives edges once per simulation tick. Simulation and rendering rates differ.
* A director's tape fixes exactly 60 logical ticks per authored second. Frame zero observes the state **after** the first tick. With rate N/D, frame i observes tick floor(60 i D/N) + 1. Repeated ticks at higher output rates are legal. Each tick activates any requested modules, advances player physics, dispatches scripts, consumes a mutation when due and then handles discrete world edits. The director sets the day word before stepPlayer adds its ordinary increment. A complete tape encodes the held keys even on idle ticks.
* The moving camera and player are distinct. The 16-byte pose fixes the viewpoint independently. During production all cameras sample a resident 128-square valley centred at (1032,1040). No moving stream window or tile eviction can change the order of script work. Wider worlds still stream in normal play.
* Development freezes simulation. Only the IRQ, view work, progress and cancellation continue. One pass may span thousands of LCD refreshes. A receipt's emulated_cycles is 280,896 times the measured exposure refresh count, excluding seek, replay, panel and checksum. It is accurate to a display interval. The scans field includes navigation and reconstructions on that worker. render_seconds is the monotonic host interval from seeking through readback, excluding process startup, PNG encoding and durable publication.
* The edit decision list selects source frames and a rational presentation cadence. The 60 FPS shot is one image per successive timeline frame. The 6 FPS animatic takes each tenth frame. The 12 FPS short samples every 35th frame for an explicit sevenfold time compression. Its two presentation cards are outside the native master.

## Live take

On a finished image hold **L** and press **Start**. Move, jump, build or dig. **Select** ends the take after the first twelve ticks. Otherwise it finishes at 720 ticks (roughly 12 seconds). The ROM regenerates the seed, cold-replays to the starting frame, then replays the new input tape eight ticks per draw. It checks every tick, including those with no presentation. A missed history window stops the run. **B** after verification goes back to the selector. This take exists only in RAM. A normal **Start** releases the world into free play, disconnects the directors and keeps the edits. Free play is volatile. Neither path writes a cinematic save.

The director calls the same player, interaction, query, VM, commit and edit functions as gameplay. This does not claim that an arbitrary real-time session with the stock pause menu, streamed terrain and batched action edges follows the same path as a directed take. The Gameplay plate invokes the same Mode 4 moving rasterizer on the selected pose and the checked world. Its SHA comparisons concern simulation state. Its pixels should differ from a photograph.

## OSC4 wire layout

All words are little-endian. The first MiB is the usual 0.3 bank layout and includes the updated engine. The second MiB is an independent .oscn file. Locations below are relative to the reel.

| Offset | Content |
|---|---|
| 0 | OSC4, then nine u32 values for main length, digest, frame and tick counts, seed, rate numerator and denominator, shot count, checked flag |
| 40 | 24-byte uppercase terminated title |
| 64 | Up to 40 shot entries of u32 first-frame number plus 20-byte terminated title |
| 1024 | 16 bytes per pose. Signed Q8 offsets from X 1030 and Z 1040, absolute eye Y, stored X Y Z then signed horizon shift. Unsigned u16 yaw and tick, then bytes focus, iris, focal length and exposure biased by 3 |
| after poses | 4-byte cue per tick. Low ten bits are held GBA keys excluding system controls, then activation bits 10 and 11. Second halfword is the day value |
| after cues | Five u32 digests per tick. Each group is compared on cartridge. Scout builds omit verification and populate a rolling 128-tick observation window in idle photographic memory |
| 0xD0000 | Optional u32 proof count and checksum of pairs. Each pair contains a u16 frame, u16 quality and u32 expected image ID |
| 0xE0000 and 0xF0000 | Two ordinary 64 KiB OSPK slots. The existing independent validator enforces dependencies, unique IDs, CRC, capability flags, instruction costs and control flow |

Main length is 1024 + 16 frames + 24 ticks, up to 0xD0000. Counts are independently limited to 32,000. The digest covers the words from byte 12 through this length. Headers, ranges and captions are bounded before use. These are consistency checks, not signatures.

The short receipt starts at 2166136261. For each logical unsigned word XOR that word, multiply by 16777619 and retain the low 32 bits. For image IDs each input is one zero-extended native RGB555 pixel in row order. State IDs fold five group hashes. The groups are player/input/seed/day/stage, ordered edit words followed by count, scheduler and pending writes, then one group per builder. C pointers, ring head positions, counters for CPU cost, visual HUD, muted audio, stale buffer bytes and reconstructible acceleration data are excluded. Module CRC covers ID, version and content. Instance groups include all state words, timers and periods, ordered live callbacks with keys, random state, effects and faults. Failure shows the first tick and group. Group 6 is travel bounds, 7 a solid camera, 8 changed state during exposure, 9 reel validation, 10 take divergence, 11 live history overrun.

Each .state file contains a u32 logical word count, those serialized words (groups 1, 3, 4 and 5), a u32 edit count and sorted edit words. The .json stores SHA-256 of these bytes, the actual reel, ROM, framebuffer and encoded PNG. tools/farm.py recomputes the group hashes independently from these fields. A .state file is an inspection record, not a native emulator savestate. The authoritative restore method is cold replay from seed. Within a worker, forward seeks continue from the last verified tick. A backwards seek rebuilds. The native [checkpoint experiment](../tests/checkpoint04.c) additionally checks a 397,312-byte mGBA snapshot in freshly created cores. Such snapshots are temporary, tied to an exact emulator and unsuitable for a physical SP. Farm recovery deliberately replays a torn frame from its start.

The raw frame is 38,400 little-endian halfwords in row order with red in bits 0–4, green 5–9 and blue 10–14. For Mode 4 the worker resolves the active indexed page and palette using the GBA affine sample coordinates. The ROM folds those same visible pixels. For Mode 3 read the direct buffer without HUD sprites. Channel q expands to (q << 3) | (q >> 2). No colour grading, spatial reconstruction, frame synthesis or display correction is applied.

## Diagnosing disagreement

When the panel stops, record its tick and group. With two captured .state files at that tick, run the following command. It reports the first differing named field in serialization order, with the raw unsigned values. It understands timer deadlines and periods separately. A real cartridge exposes the short codes and group report only. Replaying from calibrated group digests alone cannot recover the original differing word. Use a matching ROM, controller trace and the original full state to narrow the cause.

```sh
python3 -IB tools/diffstate.py media/stills/09390.state media/plus/09390.state
python3 -IB tests/diffstate04.py
```
