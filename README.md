# OpenSP 0.3.0 · World & Optics

Private experimental build for Game Boy Advance. The ROM generates and edits a three-dimensional world, runs bounded event programs and develops still photographs on ARM7TDMI. No SD access, external compute, BIOS image or runtime Lua installation. **Tested in mGBA 0.10.5. Physical qualification is pending.**

![The ridge](gallery/world/summit.png) ![An arch built by Lua](gallery/world/portico.png) ![Experimental plus](gallery/plates/plus.png)

**[Open the 35-study gallery](gallery/world.html)** · [Measurements and verification](reports/Results.md) · [Hardware checklist](docs/Hardware03.md) · [Licences](docs/Dependencies.md)

## First five minutes

Use the 0.3.0 ROM in the package. On the title screen press **Start** for a disposable copy, or **A** to explore or continue with saving when available. Use seed 4217 for the demonstrations. From the game, **Start → Up → A** opens Mods. Left and Right browse. B backs out. All scripts start off.

1. **Find a new valley.** Left from Original Colours goes to Afterglow. Keep going past Original Terrain to Archipelago and Alpine. On an imported map press A and read the warning. Start confirms a new world, B cancels. Switching throws away unsaved edits. If a different terrain is already saved the replacement stays volatile. From a genuinely empty writable save the first terrain you save becomes its identity.
2. **Build an arch.** On the original terrace, open Mods and choose Architect. Press A, then Start to permit world edits. B twice returns to play. Equip Planks, hold R + Down until looking well down, then tap A to place a plank on nearby open ground. Look up with R + Up and back away. Leave four blocks clear to the east and above. Wait about 3¼ seconds for the lamp. Enable Living Lights too, then change Time in the pause menu.
3. **Take a photograph.** Start → Camera. Select opens the darkroom. L/R there cycle the output plate, Start changes the finish and the D-pad adjusts the six settings. A returns to composition. A again exposes. B cancels. Start with Photo. Only select Experimental+ if you can leave the game developing for a long time. The tested bridge took about 70 minutes of emulated GBA time. The world stays frozen. Select hides progress. There is no on-cartridge photo storage.

![Mods](gallery/world/rack.png) ![Posts](gallery/world/posts.png) ![Night](gallery/world/night.png)

| World control | Action |
|---|---|
| Up / Down, Left / Right | Walk and turn |
| R + D-pad | Look up/down or strafe |
| L | Jump or swim up |
| A / B / R + B | Place, dig, scoop water |
| Select | Materials, A equips |
| Start | Pause, save, controls, camera, time, sound, diagnostics, return to lookout and Mods |

A successful **Save World** commits current terrain and ordinary player data including completed mod edits. Mod choices, script state and unfinished timers last for this session. No autosave. Keep a copy of the ROM and exact packs with a terrain save. If the game cannot match the pack, it offers a protected stock demo. Do not initialise or overwrite unrecognised data.

## Where to start making things

* [World API and first Lua mod](docs/WorldAPI.md) covers permissions, timing, materials and the example packs.
* [Make a landscape](docs/Terrain03.md) covers PNG, RAW and restricted formula input.
* [Lens and development guide](docs/Optics03.md) covers all ten outputs and the costs of the new effects.
* [Bank, bytecode and save specification](docs/Wire03.md) includes deterministic replay.
* [Earlier engineering notes](docs/Architecture.md) cover terrain streaming, the renderer and audio. For changed limits use the 0.3 documents above.

Use the included packager to assemble a different ROM **without rebuilding C**. The list replaces the bank. Work from the extracted full package or a built source tree.

```sh
python3 -IB tools/modpack.py inspect OpenSP.gba
python3 -IB tools/modpack.py repack OpenSP.gba build/Alpine.ospk build/Architect.ospk build/Living-Lights.ospk -o AlpineLab.gba
```

## Reproduce the cartridge

Use a fresh extraction of the source ZIP. The full distribution includes prebuilt files. Reproduction used Apple Silicon, Apple Clang 21.0.0 with ARM support, Python 3.9.6, GNU Make and LLD 18.1.6 via Zig 0.13.0. Provide the local linker as in the Makefile or use the optional checksum-pinned linker bootstrap. With an existing standalone linker pass `LDARM=ld.lld` or its absolute path to Make. Other versions may produce different bytes.

```sh
# Optional if the pinned project-local linker is absent
sh tools/linker.sh
make -j1
shasum -a 256 -c SHA256SUMS
python3 -IB tools/validate.py
make -j1 test optics mod-test script-test world-test
```

The SHA list checks the populated and empty engine images and all 10 compiled packs. Validation also checks included captures, logs and links. The release directory has a second checksum list for the external files. The two optional bootstrap scripts obtain public tooling and keep it under .local. This development run used local tools.

### Repeat the emulator experiments

Use the supplied macOS harness with a local reduced mGBA library, FFmpeg with libx264/AAC, and ffprobe. The optional gallery check uses Node with built-ins only. Tests operate on memory-backed synthetic saves. Run in a disposable copy. Some tests replace the evidence files there.

```sh
sh tools/mgba.sh
make -j1 check example mod-check script-check
sh tools/test-lens.sh 0 2
make -j1 world-play world-photos weight-check replay
sh tests/terrain/run.sh
sh tests/terrain/views.sh
node tests/gallery.cjs
sh tools/optical-play.sh OpenSP.gba proof reports/Proof.txt
# In the full package, allow a long headless run
make -j1 baseline-check SCRIPT_ROM=comparison/OpenSP-Scripting-0.2.0.gba
sh tools/optical-play.sh OpenSP.gba full reports/Rerun.txt comparison/OpenSP-Scripting-0.2.0.gba
```

The full run checks both older exposures and compares the native shader to the emulated ARM image. The historical alpha and 0.1 ROMs are optional separate inputs for `ALPHA_ROM` and `make legacy-check LOADER_ROM=...`. Source-only exports omit milestone binaries. Movie targets temporarily require several hundred MB. [World.events](reports/World.events) is the recorded input tape. The archive contains the unmodified emulator PNGs. The full ZIP adds `media/OpenSP-World-Optics.mp4`, a real-time 62.45-second tour with the game audio.

## Private handoff

The standalone Git bundle includes the earlier tags and the isolated development branch. A local clone of the bundle recovers history. The private exporter `python3 -IB tools/build-release.py` expects a clean checkout, local linker, `.local/baseline.gba`, built images and recorded movie. It tests a fresh source extraction before producing release files.

Original code and assets retain the [Apache 2.0 licence](LICENSE). See [NOTICE](NOTICE). Nothing has been published.
