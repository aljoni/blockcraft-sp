# Make a lantern blink

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

OpenSP Scripting 0.2.0 reads a small Lua dialect on your computer. A Game Boy Advance runs the resulting instructions. You can change what the lanterns do using just Python 3.9 or newer, a text editor, the supplied tools and a trusted **0.2.0 OpenSP.gba**. No Lua installation, ARM compiler or internet connection is needed for authoring.

## A two-second tour

In a fresh project copy, run these commands from its root. Put the experimental ROM in a different file from your original. Keep all tests away from real saves.

```sh
python3 -IB tools/ospc.py compile mods/pulse -o Pulse.ospk
python3 -IB tools/ospc.py disasm Pulse.ospk
python3 -IB tools/ospc.py compile mods/signal -o Signal.ospk
python3 -IB tools/modpack.py compile mods/miami-nights -o Miami.ospk
python3 -IB tools/modpack.py repack OpenSP.gba Miami.ospk Pulse.ospk Signal.ospk -o Night-Shift.gba
python3 -IB tools/modpack.py inspect Night-Shift.gba
```

1. Boot **Night-Shift.gba**, press **Start** on the title for disposable play and look towards the bridge.
2. Press **Start → Up → A** to open Mods. Browse with Left and Right. Use **A** on Miami Nights to apply the palette and return to camp. Press **A** to reopen Mods, browse to **Pulse** and use **A** to toggle it **ON**. Press **B** twice to resume play. The lanterns alternate between pink and the active palette every 120 simulation ticks. Each change takes about two seconds.
3. Enable **Signal** too. Press **Select**, choose Lantern, equip with **A**, hold **R + Down** to look at the ground and press **A** to place one. On success, all the lights flash warm yellow for 45 ticks. Place a plank as a control. Neither script writes terrain.
4. Disable Pulse to cancel its timer and clear the pink override. The remaining script still responds. The camera freezes both scripts and has its own photographic colours.

For a first edit, copy [Pulse](../mods/pulse/init.lua) into a new folder with its [manifest](../mods/pulse/manifest.json). Change the ID to `lab:beacon`, the displayed name to `Beacon` and the author to your name. Rename **all** occurrences of `glitchr:lantern` to `lab:light`. Try changing `seconds = 2` to `seconds = 1` and the colour to `0x03ff` for a yellow beacon. Compile and repack the copy.

```sh
python3 -IB tools/ospc.py compile mods/beacon -o Beacon.ospk
python3 -IB tools/modpack.py repack OpenSP.gba Beacon.ospk -o Beacon.gba
```

Repacking replaces the entire four-slot bank. Include every pack you want in the new ROM. An empty list removes them all. The game engine stays byte-identical. Keep the scripting engine for these examples. The earlier 0.1.0 engine supports only palette packs. Never run scripts or generators found in an unfamiliar mod folder. Use the supplied compiler and the `-IB` flags. Use fresh output filenames, or `--force` to replace a previous build output deliberately.

## From a source file to a lamp

The manifest is the single registration record. For [Signal](../mods/signal/init.lua), it contains these six fields.

```json
{
  "id": "glitchr:signal",
  "name": "Signal",
  "version": "0.1.0",
  "author": "GlitchR",
  "type": "script",
  "api": 1
}
```

Script and effect IDs use exactly two parts separated by a colon. Each starts with a lowercase ASCII letter and continues with lowercase letters, digits or internal hyphens. The whole ID fits in 31 characters. On disk `glitchr:signal` becomes `glitchr.signal` and shares the pack ID space with palettes. Pick a distinct ID for each pack. Effect IDs stay local to the script and must use its namespace. The compiler replaces them with small indices.

The optional seventh key `"requires": ["opensp.miami.nights"]` would require that palette to be present, in any slot. It need not be selected. List at most two different dotted palette IDs. The examples work independently. Dependencies on scripts and imports between mods are unavailable. The [wire specification](Bytecode.md) gives text and version limits.

The entire reaction fits in a few lines.

```lua
opensp.graphics.define_effect("glitchr:flare", "blockcraft:lantern", 0x33ff, 3)

function restore()
    opensp.graphics.set_effect("glitchr:flare", false)
end

function on_place(event)
    if event.block == "blockcraft:lantern" then
        opensp.graphics.set_effect("glitchr:flare", true)
        opensp.scheduler.after(45, "restore")
    end
end

opensp.events.on("blockcraft:block_placed", on_place)
```

The quoted block ID compiles to 11. On placement the VM reads the material carried by the event, compares the two numbers and jumps over the body for other blocks. The bright override covers shades 3 through 11 on every lantern. Shades 0–2 keep the original frame visible. A new placement restarts the same countdown. When the timer expires, the palette underneath shows through again. With the packing order above, Signal wins over Pulse for the duration of the flash.

## Scripting API 1

| Source form | Meaning |
|---|---|
| `opensp.events.on("blockcraft:world_loaded", start)` | Attach a named handler. An inline `function() ... end` also works. Subscriptions appear at file scope. |
| `opensp.graphics.define_effect(id, block, colour, first)` | Declare an effect at file scope. Supply two quoted IDs and two constant integers. Select a non-air block, RGB555 colour 0–32767 and first shade 0–11 inclusive. |
| `opensp.graphics.set_effect(id, enabled)` | Enable or release the declared override with a Boolean. Later definitions win inside a pack. Later slots win across scripts. |
| `opensp.scheduler.after(ticks, "name")` | Arm a one-shot callback to a named zero-argument function. |
| `opensp.scheduler.every(ticks, "name")` | Repeat at a fixed period. Both timer operations replace any timer for that target. Each delay must be 1–65,535 active ticks. |
| `opensp.scheduler.ticks()` | Read the active tick count since this script started. Counts from 1 on the first tick and wraps as a signed 32-bit value. |
| `opensp.world.time()` | Current day phase. Dawn 0, noon 16384, sunset 32768, midnight 49152. The phase advances by 4 per normal tick and wraps at 65536. |
| `opensp.player.x()`, `opensp.player.y()`, `opensp.player.z()` | Integer block coordinates at dispatch. Y is vertical. |
| `opensp.player.selected()` | Current material ID as an integer. |
| `opensp.blocks.id("blockcraft:stone")` | Compile a quoted material name to its integer ID. A quoted material in a numeric expression has the same effect. |

Use the `blockcraft:` prefix with these names, in numeric order from 0 to 15.

```text
air grass loam stone sand water cedar leaves
planks brick snow lantern bloom clay pine basalt
```

Pack RGB555 using `red + 32 * green + 1024 * blue`, with channels from 0 through 31. Colour overrides apply to shared gameplay palette entries. They cannot address individual instances, interface colours or the photographic renderer.

| Event | When it arrives | Parameter field `event.block` |
|---|---|---|
| `blockcraft:world_loaded` | First gameplay tick after enabling or world reset | 0 |
| `blockcraft:block_placed` | Successful placement | Material placed |
| `blockcraft:block_removed` | Successful removal | Material removed |
| `blockcraft:day_changed` | Natural midnight crossing | 0 |

Subscribe at least once and at most once per event. A handler can omit the parameter or accept one identifier, such as `function place(e)` and then read `e.block`. Only the block field travels with the event. World and player queries read their dispatch-time values.

One active tick is about 1/59.73 second at normal speed. Menus and photography suspend that clock. Pulse installs its repeating timer on tick 1. Its first two changes normally run on ticks 121 and 241. A busy queue may delay callbacks. Each script can queue eight deliveries and run one per tick. Excess arrivals drop newest first. Already queued callbacks remain queued when you rearm a timer. Disable a script to clear all timers, queued work, state and effects. Returning to the lookout resets enabled scripts. No script state goes into your world save. See [dispatch order and budgets](Bytecode.md#scheduling-and-effects).

## Language card

Use regular UTF-8 files named `manifest.json` and `init.lua`. The compiler reads at most 4096 and 32768 bytes respectively, plus one byte to detect overflow. It rejects symlinked files. Comments start with `--` and finish at the end of the line. Use ASCII identifiers. Single and double quoted IDs have no escape sequences.

- **Declarations.** At file scope a scalar `local lit = false` reserves a persistent word for this enabled session. Its initializer must be constant. A flat table such as `local config = { interval = 60 * 2, bright = true }` is immutable. Read fields using dots. Use earlier constant fields in initializers. Mutable state cannot be a constant initializer. All top-level names are visible to function bodies, including forward references.
- **Locals.** Inside a function, `local x = ...` allocates one temporary slot in that lexical scope. Assignment preserves the original type. Use one name and one value at a time. No shadowing, globals or implicit declarations. Each call starts with fresh locals.
- **Arithmetic.** Decimal and hexadecimal literals accept 0 through 4294967295, interpreted as signed two's-complement bits. Use unary minus for negatives. Every operation wraps to signed 32 bits, including compile-time folding. Multiplication, floor division `//` and remainder `%` bind more tightly than addition and subtraction. For example, `-7 // 3` gives −3 and `-7 % 3` gives 2. Floating division `/` is unavailable.
- **Conditions.** Use `if ... then ... elseif ... then ... else ... end`. A condition must be Boolean. Compare like types using `==` and `~=`, and integers using `< <= > >=`. Unary `not` and unary minus bind most tightly. Comparisons follow arithmetic. Boolean `and` binds more tightly than `or`. Binary operators associate left. **Both sides of and/or run.** Use a nested if to guard a division. A constant zero divisor fails compilation. A runtime zero divisor or invalid delay faults and disables that script.
- **Helpers.** Define `function blink() ... end` at file scope and call `blink()` as a statement. The compiler inlines helpers to a maximum chain of eight functions. Unreferenced functions are checked and omitted. Runtime scheduling may target the same function again on a later tick. Direct and indirect recursion are rejected.
- **Loops.** `for i = 1, 3 do ... end` expands three copies. The optional third expression is a nonzero step. Bounds are inclusive, compile-time integers. Descending loops take a negative step. The loop index is read-only. Each loop must expand to 1–16 iterations. Expanded instructions still count against the handler limit.
- **Excluded.** There are no arbitrary closures, return values, functions as data, general strings, dynamic tables, modules, metatables, coroutines, allocation, dynamic code, standard Lua libraries, file I/O, networking or native calls. Registration belongs to the manifest. A callable `opensp.mod`, named `opensp.math` helpers, `opensp.audio`, `opensp.storage`, custom blocks and world writes are reserved for future designs.

## Reading a build report

The report counts actual file bytes and calculates the VM resources needed by this program. State, temporary words and stack depth describe usage of preallocated engine buffers. The reported operation bound includes both arms of a branch and the final return. It is a conservative scheduling reservation. CPU cycles vary by instruction. The compiler warns at 80% of each listed limit.

| Per script | Capacity |
|---|---:|
| Distinct handler and timer entry points | 8 |
| Effects | 4 |
| Constants | 32 |
| Persistent words / local words / operand words | 16 each |
| Instructions per entry point / total | 64 / 240 |
| Global scheduler instruction slots per tick across all scripts | 128 |

In Mods, the byte count by **SCRIPT / API 1** shows persistent state. **OPS MAX** is the reservation for the longest callback. **QUEUE DROP** reports missed deliveries, and **FAULT** means the engine stopped this script. Check every divisor and timer delay before re-enabling it.

`disasm` prints the event table, numeric constants and instructions. In Pulse, `EVERY 1` targets function 1 and pulls the delay from the operand stack. A `JZ` operand is the zero-based instruction index inside the current function. Check [OSVM 1](Bytecode.md) for every opcode.

A diagnostic like `init.lua:8: unknown effect lab:light` points to a source line. Check spelling and namespace first. If a handler is too long, look for a loop or helper repeated inside a loop. The parser caps tokens at 8192, individual tokens at 96 characters, nested blocks at 16 and expression depth at 32. Semantic expansion stops after 16384 visits across statements, expressions and loop iterations. This limits work even for loops that emit no instructions.

Run `python3 -IB tests/compiler.py` from the source root for isolated compiler checks. The [compiler](../tools/ospc.py) uses a dedicated recursive-descent statement parser and a precedence parser for expressions. This keeps the accepted grammar small and explicit. Neither desktop compilation nor packaging executes mod source.
