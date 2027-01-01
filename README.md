# BlockCraft SP

**Build beside the river, frame a sunset and let the Game Boy Advance trace the light.**

[Watch the film](film/BlockCraft-SP.mp4) · [Try the ROM](OpenSP.gba) · [Learn the controls](docs/FieldGuide.md) · [How the camera works](docs/Optics.md)

![Estuary at sunset](gallery/afterglow.png) ![Cabin rendered from a demonstration save](gallery/shelter-print.png)

BlockCraft SP is the working title for this presentation of **OpenSP • Estuary**. This snapshot includes the playable ROM and four earlier milestones. The developer has reported a successful SP trial including the stills camera. Timing figures below come from mGBA. Formal hardware qualification and save retention tests remain open.

This experimental alpha was developed with Codex. For a first look without saving, press Start on the title screen. The [film credits](film/README.md) document the CC0 soundtrack.

## Licence

Copyright 2026 Alex Nicholson

BlockCraft SP and the OpenSP engine, including the source code, ROMs, original game assets and documentation, are licensed under the [Apache License, Version 2.0](LICENSE). See [NOTICE](NOTICE) for credits and provenance.

The trailer music, [The Way It Is by Zane Little Music](https://opengameart.org/content/the-way-it-is), remains under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

## Explore Estuary

Start on seed **4217**. Press A to enter, or Start on the title for volatile exploration. Turn with Left and Right. Hold R and press Down to look at the ground. A places a block, B digs, L jumps, Select opens materials. Start pauses. **Save manually** via Start → Save World. Choose Start → Camera for the darkroom. Select adjusts the optics, A shoots and B cancels. Completed exposures remain on screen until dismissed. Other photographs and edits are never read from removable storage directly.

The bridge is part of the world. The cabin above is a separate demonstration using a test-only synthetic save for a 1,148-override build. The normal game opens with the land free for your own construction.

- [Illustrated field guide](docs/FieldGuide.md) and [save recovery](docs/Saves.md)
- [Native gallery and exposure comparison](gallery/index.html) and [one continuous run with sound](media/Estuary.mp4)
- [Renderer and engineering experiments](docs/Architecture.md), [terrain](docs/Terrain.md), [optics](docs/Optics.md) and [music](docs/Audio.md)
- [Results and limits](reports/Results.md) with raw mGBA observations, native checks and memory figures

## Rebuild

The entire runtime is in src. It compiles as ARM code for ARM7TDMI, freestanding, without libc or compiler-supplied floating-point routines. Build tooling needs Make, Clang with the ARM backend, Python 3, and LLD. No preinstalled GBA SDK is required. For a byte-exact comparison the recorded compiler is Apple Clang 21.0.0 (clang-2100.5.3.3), LLD 18.1.6 via Zig 0.13.0 on Apple Silicon. The Python program emits only numerical tables. The build is serial.

From the extracted source root on Apple Silicon with the command-line tools already installed, the following obtains the hash-pinned linker locally if missing. Skip the first command if .local already contains the linker.

```sh
sh tools/linker.sh
make -j1
python3 -IB tools/rom.py OpenSP.gba
shasum -a 256 OpenSP.gba
make -j1 test optics
```

If an appropriate LLD is already available, use `make -j1 LDARM=ld.lld`. Other compiler versions may produce a different ROM or fail a timing or size budget. No setup script modifies shell profiles. Generated objects, intermediates, temporary files and recordings go in build. External tools are excluded from the source export. See [NOTICE](NOTICE) for provenance.

For the optional headless tests on macOS, the pinned helper builds a local minimal mGBA 0.10.5 static library. It can take some time on a new machine. Run from a fresh extraction. In the source-only archive, check runs the candidate tests and skips the separate historical binaries. Use the full package to repeat the milestone comparisons.

```sh
sh tools/mgba.sh
make check
make example
make exposures
make movie
python3 -IB tools/refinement.py
python3 -IB tools/gallery.py
```

The movie additionally requires ffmpeg. The exposure sweep runs the actual ROM through all five camera presets including a long 64-sample exposure. No BIOS ROM or user save is required. All emulated saves are supplied as memory buffers. No editor, title patch, fast-forwarded game clock or scripting extension is required inside mGBA.

## The journey

| Program | How to try it |
|---|---|
| [01 • First light](milestones/01-Cube.gba) | A single voxel. Left and Right orbit it, A changes its material |
| [02 • Traversal bench](milestones/02-Traversal.gba) | D-pad turns and tilts. A cycles shared-column, scalar 3D DDA, top-only control, native and rapid views. The scalar option is deliberately slow |
| [03 • Sandbox](milestones/03-Sandbox.gba) | The standalone playable world before the camera. The camera row is labelled planned |
| [04 • Darkroom](milestones/04-Darkroom.gba) | First complete five-preset optics build, before alignment, preview, controls and mute corrections |
| [OpenSP](OpenSP.gba) | Current hardware candidate with the corrections and water scoop |

These programs share a cartridge identity. Use isolated emulator save contexts for historical comparisons. The package contains no existing save data. The separate Git bundle preserves the intermediate commits and source versions. Milestones 01–03 in the full package are from tag sandbox, 04 is from darkroom. Use the packaged binaries to reproduce the benchmark. Rebuilding the first two Make targets against current sources creates updated variants.

The offline package exporter runs from a clean Git checkout. It exports both zip files, rebuilds from the unpacked source in a new temporary project directory, checks byte equality, verifies the Git bundle and writes SHA-256 manifests. Run `python3 -IB tools/build-release.py` only when intentionally replacing local release outputs. The source-only archive omits the candidate, historical binaries and movie. The full package includes them.
