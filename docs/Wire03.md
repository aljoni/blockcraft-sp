# OpenSP 0.3 cartridge and bytecode reference

All fields are little-endian. These are data-only formats. The engine owns all memory addresses. The [compiler](../tools/bytecode.py) produces canonical bytes. The ROM independently checks the [outer fields](../src/mods.c), [program](../src/vm.c) and [terrain metadata](../src/world.c).

## Cartridge bank ABI 3

The 1,048,576-byte ROM reserves bytes 0…393215 for the engine, including a 16-byte `OpenSP/ROMBANK/3` marker at 393168 followed by SHA-256 of bytes 0…393183. Starting at 393216 there are ten 65,536-byte slots. Unused bytes are FF. The desktop tool verifies the engine seal before replacing the entire bank, checks dependencies, duplicate IDs and save-type markers, and writes a new image. A seal can detect damage but cannot establish publisher identity. Use a trusted ROM. Earlier ROMs keep their original bank layout. Repackage **packs**, never copy the old bank directly.

Each slot begins with the [existing 128-byte OSPK 1 envelope](Bytecode.md). Zero-fill string tails. The maximum payload is 65,408 bytes. The reflected CRC-32 covers the first 124 header bytes and all declared payload bytes. Both API and content type must be 1 for a [palette](PackFormat.md), 2 for a behaviour, 3 for [terrain](Terrain03.md) or 4 for a lens. Frame count and width are zero outside palettes. The GBA skips erased slots, rejects invalid ones independently and resolves scripts after other content, so a palette dependency can occur later in the bank. Non-scripts win ID collisions with scripts. Among peers the first accepted ID wins. The packager rejects any duplication outright. It limits behaviour packs to eight.

### OSVM 2

The old [OSVM 1 header, arrays and instructions 0…29](Bytecode.md) still work. The outer script pair remains 2/2. Use manifest `api: 2` to select the following **inner** format, a maximum 848-byte payload. The first fixed part grows from 32 to 64 bytes. Offsets refer to the payload.

| Bytes | Encoding |
|---|---|
| 0…3 | OSVM |
| 4, 5 | Both 2, bytecode version and script API |
| 6…11 | Counts for functions 1…8, constants 0…32, state 0…16, locals 0…16, peak stack 0…16 and effects 0…4 |
| 12…13 | Total instruction count, u16, at most 240 |
| 14, 15 | Palette dependency count 0…2, maximum body length 1…64 words |
| 16…25 | Function IDs in order load, place, remove, day, tick, second, sunrise, sunset, enter water, leave water. FF for absent. At least one handler |
| 26, 27 | Bit 0 read, bit 1 write. Other bits and byte 27 zero |
| 28…29 | Maximum static weight of any body, u16, at most 224 |
| 30…31 | Zero |
| 32…63 | Description using the same 1…31 character label alphabet and zero padding as name |

At 64 follow 32-byte dependencies, 4-byte effect descriptors, i32 constants, i32 initial states, 4-byte function entries, instruction pairs and up to two final alignment zeros. An entry gives a u16 word offset from code start, a u8 word count and a zero byte. Entries are contiguous in order. Opcode and argument use one byte each. Jumps target local word indices strictly ahead, including the final return. A one-pass stack analysis checks every instruction, reachability, matching heights at joins and an empty stack at the single final return. Console checks include a cost recomputation. There are no pointers, dynamic calls or backwards jumps in pack data.

| Op | Name | Inputs in push order | Output |
|---|---|---|---|
| 30 | COORD | None, argument 0/1/2 selects X/Y/Z | Event coordinate |
| 31 | SEED | — | World seed |
| 32 | WET | — | Eye underwater |
| 33 | RANDOM | Positive upper bound | Unsigned high word of RNG × bound |
| 34 | GET | x y z | Block ID |
| 35 | HEIGHT | x z | Highest occupied Y |
| 36 | SURFACE | x z | Block at that height |
| 37, 38 | SOLID, WATER | x y z | Boolean |
| 39 | SET | x y z material | — |
| 40 | REMOVE | x y z | — |

Only COORD above has a nonzero operand option. Opcodes 34…38 require read, 39…40 require write. The session RNG starts at `0x6d2b79f5 XOR seed`, then folds each little-endian instruction word in function order with `s = s*33 + word`. Each draw advances `s = 1664525*s + 1013904223` modulo 2³². Identical code and seed give identical streams, even across two instances. This is a gameplay generator.

### Admission and fairness

Costs are policy weights, measured against [emulator microbenchmarks](../reports/Weights.txt). Charge 1 for ordinary operations, 6 for division, remainder and random, 8 for voxel queries and 80 for mutation requests. The scheduler reserves the entire body including untaken branches, up to 64 words and 224 units. Global ceilings per simulation tick are 128 words and 256 units. Every instance holds an eight-entry event FIFO and eight timer pairs. Blocks carry a packed 27-bit coordinate, X then Z in 11 bits each, Y in five. The committed material occupies bits 27…30 of an edit.

Each tick rotates the first script slot by one, including inactive slots. At most one head per slot runs. Otherwise defer without reordering. A valid head in an active queue therefore gets a full-budget opportunity within eight ticks. Already queued events precede current time crossings and water changes. Instance second events precede due timers, which enqueue in increasing function order. Tick fills idle capacity. A full FIFO drops new arrivals. API 2 isolates the instance at 512 cumulative drops, clears effects and cancels pending edits. API 1 retains its old bounded drop policy. Arithmetic and timer faults isolate either version. New edits append in dispatch order and share the eight-tick commit gate. A denied edit is counted separately. See [API](WorldAPI.md) for the semantics.

### Lens preset API 4

Use [Afterglow](../mods/afterglow/manifest.json) and its [settings](../mods/afterglow/lens.json) as templates. Run `python3 -IB tools/modpack.py compile mods/afterglow -o NewLens.ospk`. A 12-byte payload contains ASCII OSL1 and eight bytes. In order these are quality 0…5, focal length 100…240 pixels, focus 2…30 blocks, aperture 0…4, exposure shifted by +3 (JSON −3…3), light phase 0…127, plate 0…9 and finish 0…3. Ordinals follow the arrays in [camera.c](../src/camera.c). The selected preset only changes the starting camera settings. Toggling its page again restores defaults. Up to one lens, one palette and one terrain are active together, with independently enabled scripts.

## Terrain-bound saves

The [original dual-slot transaction](Saves.md) remains intact for the built-in terrain including the 4,080-entry limit. A custom terrain uses generator byte 2 in both slot headers at offset 18. Its counted payload appends a 36-byte identity after the 44-byte game prefix and its sorted four-byte edits. The identity consists of the terrain pack's exact padded ID and four CRC bytes. The slot CRC includes it. It occupies room for nine edits, giving 4,071. Generation parity, semantic bounds, stable scans, inactive-slot writing, readback and final commit still apply. Versions and identities cannot be mixed across two valid slots. Missing terrain or a changed pack locks writes and opens a stock demo. Reinstall the exact pack before retrying with the original save. Same-name replacement is insufficient. A switch away from an already saved world stays volatile until reboot.

The terrain ID is the only persisted mod identity. Scripted changes enter normal deltas. Activation, timers, partial tasks, script state, palette and lens choices are session-only. Saving mid-build stores the blocks already committed. A future opt-in state format needs IDs, content fingerprints, versioned schemas and migration tools. An additional 32 bytes per script alone would displace 64 edits for eight scripts, before identity and timer data. The present design avoids that compatibility cost.

## Deterministic playback

The [external mGBA recorder](../tests/world_play.c) writes [World.events](../reports/World.events). Each row is a decimal held-button mask and number of LCD refreshes, cold start with synthetic FF SRAM. Bits 0…9 are A, B, Select, Start, Right, Left, Up, Down, R, L. A fresh emulator consumes the tape against the identical ROM without RAM writes or save states. The standalone [replay test](../tests/replay.c) checks 13 script commits, 14 edits, a successful synthetic save and zero script faults. The [Cinema replay test](../tests/source_replay.py) separately checks the full tick tape, final Preview buffer and canonical state. This is a development replay facility. The handheld stores no recordings. Use the same ROM and emulator configuration because a rendering-time change can shift an input boundary.
