# Why put a compiler between Lua and the valley?

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

The whole Pulse program, including its name and author, is 216 bytes. Its executable part is only 28 bytes. When you press A to turn it on, the engine needs a few pointers and one initial state word. It knows neither the name of the lamp nor what a pulse is.

## Design decision

| Approach | Assessment |
|---|---|
| Ordinary embedded Lua | Rich tools and semantics. Parsing, dynamic values, calls, allocation and [garbage collection](https://www.lua.org/manual/5.4/manual.html#2.5) make memory and time bounds harder to state. The baseline has just 20,592 external work bytes left. We did not build Lua for the target and claim no measured footprint for it. |
| Stock precompiled chunks | Removes most parsing. The [5.4 loader](https://www.lua.org/source/5.4/lundump.c.html) checks representations including number and instruction sizes. The [manual's load entry](https://www.lua.org/manual/5.4/manual.html#pdf-load) warns that binary code consistency is unchecked. A Lua VM and a separate trust strategy would still be needed. |
| Restricted Lua with a custom VM | Selected. A small, specified set of inputs, operations and effects makes independent verification practical. New kinds of interaction require a versioned engine capability. |
| Ahead-of-time lowering | Also selected. Inline calls, fold constants, unroll bounded loops, omit unused functions and turn names into numeric indices on the computer. The output remains portable bytecode. No pack supplies ARM instructions. |
| Run Lua at build time to generate event programs | Could support richer templates. It would add a second execution environment and a desktop sandbox problem. This version treats every author file as data. |

These are design evaluations except for the [measured stack and register comparison](../reports/Dispatch.md). The smaller stack programs also ran slightly faster in both representative handlers. Register reuse could help different workloads. The benchmark prototypes use trusted streams only and are separate from the production interpreter.

## What the desktop does

[ospc.py](../tools/ospc.py) implements an explicit grammar with recursive descent for statements and precedence climbing for expressions. A general Lua parser would still require an allowlist and a separate semantic pass. The trade here was a small dependency-free grammar, tested with positive and negative cases and 1,500 seeded mutations. It is a dialect. The compiler has no Lua or Python source execution facility. It opens the two expected regular input files, with size limits, and writes a separate file requested by the operator. Use a trusted tools directory and a private stable input copy. The checks do not sandbox a hostile desktop process changing files concurrently.

The manifest registers the mod. The file-scope declarations allocate state and constant configuration. Function bodies see numeric material and effect IDs, local slots and state indices. The worklist starts with event handlers and expands through timer targets. Dead functions are checked but never emitted. [bytecode.py](../tools/bytecode.py) calculates the operand high-water mark and reservations. The [authoring guide](Lua.md) gives exact semantics including signed wrapping, floor division and eager Boolean operations.

[modpack.py](../tools/modpack.py) merges independent OSPK files without linking the game. Palette dependencies are checked against the whole proposed bank, regardless of order. Changing the source for a timing experiment changed just the bank half of the ROM. The ABI 2 seal distinguishes scripting engines from old palette-only engines. Retain the matching version of the tools for each ROM generation.

## What the cartridge does

1. [modsScan](../src/mods.c) examines up to four slots once. Every field, length, CRC and version must agree. Slots contain no load addresses. Dependencies are compared against accepted palette IDs. No event ever compares strings.
2. [vmValid](../src/vm.c) proves that the whole code area is a partition of valid functions. Every branch goes forward within its function. A depth map propagates from the first instruction. Every incoming edge must agree on depth, even for the join after an if. The only exit is an empty-stack return. This also bounds the number of executed instructions by the function's length.
3. A script starts disabled. Enable binds its verified immutable ROM tables, copies initial state and queues a load event. Only the active foreground simulation delivers work. [main.c](../src/main.c) advances scripts after player motion at the same fixed tick rate. An edit is reported only on success, after the current batch of movement, for the next tick. Natural midnight emits a day event. Manually adjusting the clock in camp advances no simulated ticks.
4. A tick admits one job per active script within a 128-slot global budget. An eight-entry FIFO and countdowns per script defer work without touching another script's storage. A full FIFO drops the newest event and reports it. Drops are deliberately visible. There is no guarantee of lossless delivery at saturation. The API is deterministic for identical **simulation events and tick order**. A busy renderer can affect which tick receives a physical button edge. The test route compares both saturated and ordinary behaviour.
5. Effects compose on the active palette after a Mode 4 upload. A stationary toggle refreshes the same displayed phase during blanking while keeping the refined geometry. Here a single script affects every block of one material. Changes become visible when the foreground next presents or restores the palette. The inventory can show the effect, while the Mods browser shows the base palette. Neither Mode 3 photographs nor HUD inks are script targets.
6. Disabling clears state, timers, effects and queued callbacks. A fault also sets a visible flag. Returning to the lookout restarts enabled scripts. Restarting the ROM restores stock settings. No changes to four-bit voxel cells, terrain dimensions, texture data, optical sampling, save version or the PSG score were needed.

For an exact implementation contract read [the binary specification](Bytecode.md). This design assumes a trusted game image and immutable, reliable mapped ROM after discovery. CRC catches accidental corruption. It cannot authenticate the publisher or protect a tampered engine.

## Next experiment

Measure a **weighted operation budget** against ARM timer traces. DIV and MOD deserve a different price from loading a word. Add per-pack counters for peak handler time, queue occupancy and drops, then compare identical recorded simulation events with a desktop replay. Preserve an explicit version for this scheduling change.

Reserve opensp.storage for a separately versioned, quota-limited state scheme and opensp.audio for a small validated sound command list. A future world query should bound coordinates and work, operate on the resident window and define results for unloaded cells. Event-driven automation could use an active-cell list with staggered work, with no global scan. Custom textures could be immutable typed records. The existing 16 material codes are occupied, so extra block identities would first need a storage and migration design. Extra dimensions or networked sessions would require stable world IDs, replay rules and synchronization beyond this ABI. A new storage backend would have to provide immutable, verified views with explicit lifetimes. Direct SD, native pack code, multiplayer, a general Lua environment and mechanical networks remain outside this milestone.
