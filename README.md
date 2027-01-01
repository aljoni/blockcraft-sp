# BlockCraft SP · OpenSP Scripting 0.2.0

**Two tiny Lua programs light the bridge.** Pulse changes the lanterns every 120 simulation ticks. Signal responds when you place one, briefly covering the pulse with a warm flash. Both run on a bounded VM inside the game. Miami Nights is the original, unmodified 0.1.0 palette pack.

![Bridge under Miami Nights](gallery/script/bridge.png) ![Pulse on](gallery/script/pink.png)

[Write a script](docs/Lua.md) · [Create a palette](docs/Modding.md) · [Native captures](gallery/scripts.html) · [Engineering results](reports/Results.md) · [Hardware checklist](docs/Hardware.md)

Private experimental cartridge. Tested in mGBA 0.10.5 and on the desktop. Physical testing on Alex's SP and EverDrive remains pending. The full package includes the playable **OpenSP.gba**, three individually reusable packs in **build/**, the empty scripting engine, source and **media/OpenSP-Scripting.mp4**. The separate OpenSP-Scripting-0.2.0.gba is the same game. The source-only export requires a build.

## First light in a minute

1. Choose **Start** at the title for volatile play. Use the default seed 4217. Face the bridge.
2. **Start → Up → A** opens Mods. Press **Right → A** to apply Miami Nights. This returns to camp with Mods selected.
3. Press **A** to reopen, **Right → A** to enable Pulse, then **Right → A** to enable Signal. Both should read ON. **B twice** returns to the world. Look for pink and cyan lights.
4. Press **Select → Right → Right → A** to equip a lantern from the starting inventory. Aim at nearby ground with **R + Down**. Press **A** to place. Watch every lamp flash yellow, then return to Pulse.
5. Browse to either script and press **A** again to switch it off. Original restores the stock palette. Each script has its own switch. Camera, inventory and camp suspend the scheduler. To Lookout restarts enabled scripts. Power cycling clears all mod choices.

![The script page](gallery/script/pulse-on.png) ![Signal at placement](gallery/script/flare.png)

The D-pad moves and turns. L jumps, A places and B digs. [Field guide](docs/FieldGuide.md) covers swimming, building and photography. The saved game layout is unchanged. Only Save World writes SRAM. Keep the experimental game and existing worlds separate. [Storage and backups](docs/Saves.md)

## Repack without rebuilding the engine

In a fresh full package run the following commands from the project root. The supplied compiler reads manifest.json and init.lua as data. The second command lets you see the instructions before packaging.

~~~sh
python3 -IB tools/ospc.py compile mods/pulse -o MyPulse.ospk
python3 -IB tools/ospc.py disasm MyPulse.ospk
python3 -IB tools/modpack.py repack OpenSP.gba build/Miami-Nights.ospk MyPulse.ospk build/Signal.ospk -o Custom.gba
python3 -IB tools/modpack.py inspect Custom.gba
~~~

Repacking replaces the entire list of up to four packs. Omit a pack to remove it. Supply a trusted ABI 2 ROM. Earlier palette files work unchanged. Earlier engines lack the VM. The [language card and examples](docs/Lua.md) describe the deliberately restricted Lua dialect and its differences from Lua 5.4.

## Rebuild from the source archive

Use a fresh extraction on Apple Silicon with command-line tools, Make, Python and Clang's ARM backend. The measured configuration used Apple Clang 21.0.0 and LLD 18.1.6 via Zig 0.13.0. The optional first line downloads the checksum-pinned linker to .local only. Skip it if already installed locally. With another suitable linker pass `LDARM=ld.lld` to Make. Other versions may change the ROM bytes.

```sh
sh tools/linker.sh
make -j1
python3 -IB tools/rom.py OpenSP.gba
python3 -IB tools/modpack.py inspect OpenSP.gba
shasum -a 256 -c SHA256SUMS
make -j1 test optics mod-test script-test
```

The engine is freestanding ARM7TDMI code. No proprietary SDK, external assets or dumped BIOS are required. The Makefile builds an empty loader in build/empty.gba, compiles Miami Nights, Pulse and Signal into separate packs and writes OpenSP.gba. The [design generator](mods/miami-nights/design.py) is optional. To avoid stale object files, use a new extraction after changing compilers or compiler flags.

For optional macOS headless tests, the first line below downloads and builds a pinned local mGBA 0.10.5 core if you need it. The remaining commands run offline, with button sequences and synthetic memory-only save images. Run them on a working copy as they regenerate reports and captures.

```sh
sh tools/mgba.sh
make -j1 check
make -j1 example
sh tools/test-lens.sh 0 2
make -j1 mod-check
make -j1 script-check
```

To test both directions against the licensed alpha, set `ALPHA_ROM` to the absolute path of a **local copy of the alpha ROM** for the mod-check invocation. Its digest must match reports/alpha/Release.sha256. Without an alpha copy the cross-build test uses the empty loader and labels the result accordingly. Check also runs the historical comparisons when the separate milestone binaries are present. The source-only export excludes ROMs. Headless runs use utility priority on macOS, periodic sleeps and serial compilation.

The script integration test also uses FFmpeg with libx264, AAC and ffprobe to record the demonstration. For the direct previous-loader save round trip, use make legacy-check with LOADER_ROM set to the verified 0.1.0 ROM path. The test hashes the ROM first and creates synthetic SRAM in memory. For the instruction layout experiment run sh tests/dispatch/run.sh. [Dependencies and licences](docs/Dependencies.md)

## Engineering notes

- [Renderer and menu](docs/Architecture.md), [world generation](docs/Terrain.md), [optics](docs/Optics.md) and [soundtrack](docs/Audio.md)
- [Measured costs and regression evidence](reports/Results.md), [original alpha report](reports/alpha/Results.md) and [engine gallery](gallery/estuary.html)
- [Bounded C parser](src/mods.c), [palette preview](src/modmenu.c), [video uploads](src/hw.c), [desktop tool](tools/modpack.py)
- [Scripting architecture and next steps](docs/Scripting.md), [palette format](docs/PackFormat.md), [behaviour format](docs/Bytecode.md) and [dispatch experiments](reports/Dispatch.md).

The private release exporter `python3 -IB tools/build-release.py` requires the local Git checkout, a clean tree, an existing build with its test evidence and a local ARM linker. It verifies a fresh source rebuild and writes only to project-local build and release directories.

## Licence

Copyright 2026–2027 Alex Nicholson. Original project code, the extension, examples and documentation are licensed under the [Apache License, Version 2.0](LICENSE). [NOTICE](NOTICE) records provenance. The earlier trailer and its music master are outside this experiment. Nothing is published by the build or packaging tools.
