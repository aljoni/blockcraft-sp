# BlockCraft SP · OpenSP Mod Loader 0.1.0

**Miami Nights** turns the bridge lights cyan and the evening sky magenta. The valley still has the same seed, blocks, shadows and collision. This private experimental build loads up to four data packs from the game cartridge. It starts with the original colours and remembers your selection until power-off.

![Original dusk](gallery/original-dusk.png) ![Miami Nights dusk](gallery/miami-dusk.png)

[Compare seven captures](gallery/index.html) · [Make a mod](docs/Modding.md) · [Binary format](docs/PackFormat.md) · [Results](reports/Results.md) · [SP checklist](docs/Hardware.md)

## Play

Use **OpenSP.gba** from the full package or build the source first. The separately named OpenSP-ModLoader-0.1.0.gba is the same image. Preserve the original alpha and saves. Check the [hardware notes](docs/Hardware.md) before using a flash cartridge. This loader has been tested on the host and in mGBA. Physical qualification is pending.

1. Press **Start** on the title to play without saving. At the lookout press **Start → Up → A** to open Mods.
2. Press **Right** to preview Miami Nights. **R** shows sunset. Try alternating Left and Right. **A** applies the selection. **B** resumes play from camp. In Mods, B discards the preview.
3. To actually change the hour, use **Time** in camp. To restore normal colours, choose Original in Mods. The photographic camera always uses its own lighting.
4. Move with the D-pad. Use R + Up/Down to aim, L to jump, A to place, B to dig and Select to change material. Read the [field guide](docs/FieldGuide.md) for the camera, swimming and construction.

The same manual save format and two-slot recovery apply. Start at the title chooses volatile mode. A enters or continues a persistent world when the media check permits. Only Save World writes a world. The loader never saves a preference, executes mod code or accesses the SD card. [Storage details](docs/Saves.md)

## Compile and replace a pack

From the project root with Python 3.9+ and a trusted Mod Loader ROM, run

```sh
python3 -IB tools/modpack.py compile mods/miami-nights -o Night.ospk
python3 -IB tools/modpack.py compile mods/starter -o Noon.ospk
python3 -IB tools/modpack.py repack OpenSP.gba Night.ospk Noon.ospk -o Two.gba
python3 -IB tools/modpack.py inspect Two.gba
python3 -IB tools/modpack.py repack Two.gba -o Empty.gba
```

This replaces the complete pack list without a compiler or linker for the engine. No mod-specific C is needed. A build from source compiles Miami Nights through the very same path. The [beginner walkthrough](docs/Modding.md) includes a small colour experiment.

## Rebuild from the source archive

Use a fresh extraction on Apple Silicon with command-line tools, Make, Python and Clang's ARM backend. The measured configuration used Apple Clang 21.0.0 and LLD 18.1.6 via Zig 0.13.0. The optional first line downloads the checksum-pinned linker to .local only. Skip it if already installed locally. With another suitable linker pass `LDARM=ld.lld` to Make. Other versions may change the ROM bytes.

```sh
sh tools/linker.sh
make -j1
python3 -IB tools/rom.py OpenSP.gba
python3 -IB tools/modpack.py inspect OpenSP.gba
shasum -a 256 -c SHA256SUMS
make -j1 test optics mod-test
```

The engine is freestanding ARM7TDMI code. No proprietary SDK, external assets or dumped BIOS are required. The Makefile builds an empty loader in build/empty.gba, creates build/Miami-Nights.ospk from the two JSON files and writes OpenSP.gba. The [design generator](mods/miami-nights/design.py) is optional. To avoid stale object files, use a new extraction after changing compilers or compiler flags.

For optional macOS headless tests, the first line below downloads and builds a pinned local mGBA 0.10.5 core if you need it. The remaining commands run offline, with button sequences and synthetic memory-only save images. Run them on a working copy as they regenerate reports and captures.

```sh
sh tools/mgba.sh
make -j1 check
make -j1 example
sh tools/test-lens.sh 0 2
make -j1 mod-check
```

To test both directions against the licensed alpha, set `ALPHA_ROM` to the absolute path of a **local copy of the alpha ROM** for the mod-check invocation. Its digest must match reports/alpha/Release.sha256. Without an alpha copy the cross-build test uses the empty loader and labels the result accordingly. Check also runs the historical comparisons when the separate milestone binaries are present. The source-only export excludes ROMs. Headless runs use utility priority on macOS, periodic sleeps and serial compilation.

## Engineering notes

- [Renderer and menu](docs/Architecture.md), [world generation](docs/Terrain.md), [optics](docs/Optics.md) and [soundtrack](docs/Audio.md)
- [Measured costs and regression evidence](reports/Results.md), [original alpha report](reports/alpha/Results.md) and [engine gallery](gallery/estuary.html)
- [Bounded C parser](src/mods.c), [palette preview](src/modmenu.c), [video uploads](src/hw.c), [desktop tool](tools/modpack.py)
- [Wire format and future directions](docs/PackFormat.md). Version 1 accepts palette data only. No script execution, custom blocks, direct storage backend or API for native plug-ins.

The private release exporter `python3 -IB tools/build-release.py` requires the local Git checkout, a clean tree, an existing build with its test evidence and a local ARM linker. It verifies a fresh source rebuild and writes only to project-local build and release directories.

## Licence

Copyright 2026 Alex Nicholson. Original project code, the extension, examples and documentation are licensed under the [Apache License, Version 2.0](LICENSE). [NOTICE](NOTICE) records provenance. The earlier trailer and its music master are outside this experiment. Nothing is published by the build or packaging tools.
