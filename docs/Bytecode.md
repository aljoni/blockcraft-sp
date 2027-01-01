# OpenSP Scripting 0.2.0 · OSVM 1

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

An independent compiler can emit a complete script pack with the tables below. OpenSP reads the instructions directly from cartridge ROM. The pack contains no host paths, addresses, native code, Lua runtime data or save fields. The only mutable words available to a program belong to its own session state and current callback.

All offsets are **decimal byte offsets** relative to the structure named in the heading. Multi-byte fields are little-endian. Counts and indices are unsigned, indices start at zero, and reserved bytes must be zero. A word in the VM is a signed 32-bit two's-complement integer.

## OSPK envelope at file offset 0

| Offset | Type | Value for a script |
|---:|---|---|
| 0 | 4 bytes | ASCII `OSPK` |
| 4 | u16 | Container format 1 |
| 6 | u16 | Header size 128 |
| 8 | u16 | Required content API 2 |
| 10 | u16 | Content type 2 |
| 12 | u32 | Exact payload byte count including its alignment padding |
| 16 | 4 bytes | Zero. These two u16 fields belong to palettes |
| 20 | 3 × u8 | Pack version, major, minor, patch |
| 23 | u8 | Zero |
| 24 | 32 bytes | Unique dotted pack ID |
| 56 | 32 bytes | Name |
| 88 | 32 bytes | Author |
| 120 | 4 bytes | Zero |
| 124 | u32 | CRC-32/ISO-HDLC of bytes 0–123 followed by the complete payload |
| 128 | variable | OSVM payload below |

Compute the stored integer as `zlib.crc32(pack[:124] + pack[128:])` on the standalone file. The checksum detects accidental damage. It does not authenticate authors. A script file occupies **168–944 bytes**. There is no file trailer or checksum over unused ROM slot space.

Each text field holds 1–31 ASCII characters followed by zero bytes through its end. Names and authors allow letters, digits, internal spaces and `+ - . / ' ! #`. The compiler maps a script ID such as `glitchr:pulse` to `glitchr.pulse` on disk. A script has exactly two segments, each matching `[a-z](?:[a-z0-9-]*[a-z0-9])?`. Dotted IDs share one uniqueness domain with existing palette packs.

The script manifest's `"api": 1` names the **scripting API** below. The outer content API/type pair is **2/2**. [Palette packs](PackFormat.md) retain **1/1**, including their original bytes and CRC. Pack version is informational.

## OSVM header at file offset 128

| Payload offset | Type | Meaning |
|---:|---|---|
| 0 | 4 bytes | ASCII `OSVM` |
| 4 | u8 | Instruction set version 1 |
| 5 | u8 | Scripting API 1 |
| 6 | u8 | F, functions, 1–8 |
| 7 | u8 | C, constants, 0–32 |
| 8 | u8 | S, state words, 0–16 |
| 9 | u8 | L, local words per callback, 0–16 |
| 10 | u8 | Exact maximum operand depth across all functions, 0–16 words |
| 11 | u8 | E, effect records, 0–4 |
| 12 | u16 | N, total instructions, 1–240 |
| 14 | u8 | D, required palette packs, 0–2 |
| 15 | u8 | Exact maximum function length including RET, 1–64 |
| 16 | 4 × u8 | Function indices for world_loaded, block_placed, block_removed, day_changed, in that order |
| 20 | 12 bytes | Zero |

An event entry is in `[0, F)` or 255 for absent. At least one entry must subscribe. Each event has at most one entry per script. All four source event names use the `blockcraft:` namespace.

### Packed arrays starting at payload offset 32

Concatenate these arrays in order with no gaps. Every row except the code and its final padding starts on a four-byte boundary.

| Count | Bytes per entry | Contents |
|---:|---:|---|
| D | 32 | Required palette ID, dotted and zero-padded like an OSPK ID. At least two segments, distinct, never the script itself |
| E | 4 | u8 material 1–15, u8 first shade 0–11, u16 RGB555 with bit 15 clear |
| C | 4 | i32 constant |
| S | 4 | i32 initial state value |
| F | 4 | u16 first instruction index in the whole code array, u8 instruction count 1–64, u8 zero |
| N | 2 | Opcode byte, operand byte |
| N modulo 2 | 2 | Zero padding |

The code begins at payload byte `32 + 32*D + 4*(E+C+S+F)`. Add `2*N + 2*(N%2)` for the exact payload size. Function zero starts at index zero. Each following function begins where the previous one ends. They cover all N instructions exactly. Function starts count instructions from the beginning of **all code**. Branch destinations count instructions from the beginning of **the current function**. Neither uses byte offsets.

## Instructions

Each row consumes the specified inputs from the top of the operand stack. For a binary operator, pop **b** first, then **a**, and push the result of `a op b`. A dash in the operand column requires a zero byte. Operand indices must fall strictly below the corresponding declared count.

| Decimal | Opcode | Operand | Stack and action |
|---:|---|---|---|
| 0 | RET | — | Return with an empty stack |
| 1 | CONST | constant index | Push constant |
| 2 | STATE | state index | Push this script's current state word |
| 3 | SAVE | state index | Pop into this script's state word. No cartridge write |
| 4 | LOCAL | local index | Push callback-local word |
| 5 | STORE | local index | Pop into callback-local word |
| 6 | BLOCK | — | Push the queued event's material ID, zero for other callbacks |
| 7 | TIME | — | Push current world day phase, 0–65535 |
| 8 | PLAYER | 0–3 | Push integer block x, y, z or selected material, respectively |
| 9 | NOT | — | Pop x and push 1 if x is zero, else 0 |
| 10 | NEG | — | Pop x and push −x |
| 11 | ADD | — | a + b |
| 12 | SUB | — | a − b |
| 13 | MUL | — | a × b |
| 14 | DIV | — | Mathematical floor of a / b |
| 15 | MOD | — | a − b × floor(a / b) |
| 16 | EQ | — | a = b |
| 17 | NE | — | a ≠ b |
| 18 | LT | — | a < b |
| 19 | LE | — | a ≤ b |
| 20 | GT | — | a > b |
| 21 | GE | — | a ≥ b |
| 22 | JMP | destination | Set the function-local program counter |
| 23 | JZ | destination | Pop x and jump if x is zero |
| 24 | EFFECT | effect index | Pop the enabled flag for this effect |
| 25 | AFTER | function index | Pop delay in ticks and arm a one-shot timer |
| 26 | EVERY | function index | Pop period in ticks and arm a repeating timer |
| 27 | TICKS | — | Push this script's active gameplay tick counter |
| 28 | AND | — | Both a and b are nonzero |
| 29 | OR | — | Either a or b is nonzero |

Arithmetic wraps modulo 2³² after each operation. Comparisons are signed and produce 0 or 1. Logical operations consume evaluated operands and normalize the result to 0 or 1. At the instruction level zero is false and any other word is true. The authoring language applies additional type checks. For example, −7 divided by 3 gives −3 with remainder 2. Dividing 7 by −3 gives −3 with remainder −2. Dividing −2³¹ by −1 wraps to −2³¹ with remainder zero. A zero divisor for either operation or a timer delay outside **1–65,535** faults the offending script and disables it. Its state, effects, queued work and timers are cleared. Other packs continue.

### Verification

Start every function at instruction 0 with an empty operand stack and freshly zeroed locals. Every instruction must be reachable within that function. The single RET must occupy its last instruction and see an empty stack. For either branch require `current_pc < destination < function_length`. JMP has only its target as successor. JZ has the target and fall-through. RET has none. Every other instruction falls through.

Propagate stack depth along all successors. Reject underflow even for unary operators, depths above 16, or different depths arriving at a merge. Check the computed maximum depth and longest function against header bytes 10 and 15. The latter is a conservative cost including both arms of a conditional. No call stack, backwards branch, indirect address or general engine call exists. Repetition across ticks goes through the scheduler.

The [desktop verifier](../tools/bytecode.py) reconstructs the canonical pack and compares every byte. The console [registry](../src/mods.c) and [VM](../src/vm.c) independently check the envelope and program. A valid CRC alone never authorizes execution.

The compiler reports logical requirements. [The runtime](../src/vm.h) reserves capacity for four instances. With 32-bit pointers each instance is 144 bytes, including five ROM pointers, sixteen state words, two counters, eight timer pairs, eight queued callbacks and four control bytes. The active mask and rotation cursor bring the calculated total to **584 bytes** for `Scripts`. Execution also uses temporary arrays of 16 local and 16 operand words, shared in time by all callbacks. Those 128 bytes exclude compiler-generated stack frames, registers and alignment.

## Scheduling and effects

- **Clock.** Gameplay advances one simulation tick per display scan, approximately 59.73 Hz. A render may span several ticks. Slow rendering can defer visible changes. Menus and photography freeze script time. Enabling a script initializes its state from ROM and queues world_loaded if subscribed. The first dispatch opportunity is tick 1. The tick counter wraps modulo 2³² and TICKS reads its signed bit pattern. Disabling removes the instance's pending work and effects. Returning to the lookout restarts enabled scripts with fresh state. Saves contain no VM state.
- **Inputs.** Successful placement and removal carry the material placed or removed. TIME and PLAYER read the world at dispatch, even for a queued event. World time advances four units per gameplay tick, wrapping at 65,536. Dawn is 0, noon 16,384, sunset 32,768 and midnight 49,152. The natural midnight crossing triggers day_changed.
- **Timers.** Delays start when the instruction executes. Each target function has one timer. Scheduling it again replaces its countdown and leaves any already queued callbacks intact. An expiry enqueues a callback with block zero. Repeating deadlines advance from the previous deadline even when dispatch runs late. Pending events precede simultaneous timer expiries. Tied timers are enqueued in ascending target-function order.
- **Backpressure.** Each script holds eight callbacks in first-in, first-out order. Overflow drops the newest arrival and increments a counter up to 2³²−1. Dispatch rotates the starting slot each tick, running at most one callback per script per tick. The global allowance is 128 instruction slots per tick. Reserve the entire selected function length before running it. A callback that does not fit waits in its queue. CPU cycle cost varies by instruction.
- **Colour.** For material m, the twelve Mode 4 background indices start at `16 + 12*m`. An enabled effect applies its RGB555 colour from its first shade onward within that group. Red occupies bits 0–4, green 5–9 and blue 10–14. For overlaps, later effects in a pack and later script slots win. Disabling an override exposes the underlying active colour. This affects every matching surface, including distant ones. It cannot edit blocks, interface colours, the sprite palette or photographic materials.

For example, Pulse schedules EVERY 120 during its world_loaded callback. Without other queued work its first two changes occur at ticks **121** and **241**. The interval is approximately 2.009 seconds at the nominal GBA scan rate. The interval is independent of how many frames were rendered.

## ROM bank ABI 2

Use [modpack.py](../tools/modpack.py) with a trusted 524,288-byte scripting ROM. The engine partition ends with `OpenSP/ROMBANK/2` at 0x3FFD0 followed at 0x3FFE0 by the 32-byte SHA-256 digest of bytes [0, 0x3FFE0). The second 256 KiB holds four 65,536-byte slots starting at file offsets 0x40000, 0x50000, 0x60000 and 0x70000. Each pack starts at a slot boundary. Fill unused space and empty slots with FF bytes. Repacking replaces the entire bank and keeps the engine intact.

Desktop packaging rejects duplicate IDs and missing dependencies before writing. Palette dependencies require presence in the bank regardless of slot order or current selection. The console resolves valid palettes first, then scripts, each in ascending physical slot order. The first accepted ID wins. Invalid or incompatible records are skipped independently. The older ABI 1 engine can supply palette packs, but a scripting ROM requires the ABI 2 engine.

## Minimal independent test vector

Create a zeroed **168-byte** file. Write these hex bytes at the indicated decimal offsets and set the three ASCII strings without quotes. All other bytes remain zero.

| File offset | Bytes or ASCII |
|---:|---|
| 0 | `4f53504b 01008000 02000200 28000000 00000000 01000000` |
| 24 | `lab.empty` |
| 56 | `Empty` |
| 88 | `OpenSP` |
| 124 | `ddd95a6a` |
| 128 | `4f53564d 01010100 00000000 01000001 00ffffff` |
| 160 | `00000100 00000000` |

The CRC integer is **0x6A5AD9DD**. This script subscribes only to world_loaded. Its sole instruction is RET at file offset 164, followed by two alignment bytes. It reserves one operation, zero operand words, zero locals and zero state words. For a behavioural comparison see [the independent trace interpreter](../tests/reference_vm.py).
