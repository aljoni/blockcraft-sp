# OpenSP

*What happens to a photograph when you can walk into it?*

OpenSP began with an editable world on a Game Boy Advance. It grew into a series of experiments with light. You can play the game, ask the handheld to develop a photograph, or follow the same glass surface from its first cartridge exposure to a moving camera on Apple Silicon.

> [!NOTE]
> **AI-assisted development.** Alex Nicholson conceived and directs OpenSP.
> OpenAI Codex and ChatGPT have provided substantial assistance across
> research, engine architecture, implementation, ARM assembly optimisation,
> numerical testing, verification, documentation and cinematic production.
> [Read the full AI disclosure.](docs/AI_DISCLOSURE.md)

**[Download the latest playable GBA ROM](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba)** · **[Download the Research ROM](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond.gba)** · [Getting Started](#getting-started) · [Create your first mod](#create-your-first-mod) · [Try photography](#photography-and-cinema)

### From the cartridge to the optical laboratory

| Volume II · From Geometry to Light | Volume III · From Light to Motion |
|:---:|:---:|
| [<img src="research/volume-ii/plates/full.png" width="480" alt="Still water. A blue glass neck passes through its own shoulder beside a sphere reflecting the gold light of the studio.">](research/volume-ii/plates/full.png) | [<img src="research/volume-iii/orbit.gif" width="480" alt="Five views of the glass pair. As the camera moves, the loop opens and the light in the sphere slides sideways.">](research/volume-iii/README.md) |
| **Complete · Apple M2 Max** | **Work in progress · Apple M2 Max** |
| *Still water* · 3,840 × 2,160 · 24 spectral bands | *The Orbit* · five 480 × 270 camera positions |
| [See the sixteen studies](research/volume-ii/README.md) · [Full gallery and source](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/OpenSP-Research-Volume-II.zip) | [Inspect the original frames](research/volume-iii/README.md) · [Download the preview gallery](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/OpenSP-Research-Volume-III-Preview.zip) |

Watch the bright arc inside the sphere. The glass and lamps stay still. Only the viewpoint changes. The GIF steps through **five calculated poses** and back. Its colours are palette-limited. The [individual PNGs](research/volume-iii/README.md) show the original colours without motion. The proposed 120-frame film is still in production.

Both studies above use a native Mac renderer. The two cartridges below run their own calculations on the Game Boy Advance processor.

### Where it began · Game Boy Advance

| OpenSP Cinema · 0.4.0 | OpenSP Research · Volume I · R1 |
|:---:|:---:|
| [<img src="docs/assets/bridge-photo.png" width="480" alt="First Sun, a lantern-lit timber bridge at sunrise in an editable voxel world">](https://www.youtube.com/watch?v=0IcO8HjYVoE) | [<img src="docs/research/plates/veil.png" width="480" alt="Veil, a translucent Klein bottle against the evening sun, with its neck passing through its shoulder">](docs/research/README.md) |
| **A World Awakens** · First Sun | **Beyond the Voxel** · Veil |
| Watch a bridge grow across a river. After the exposure, press Start and walk across it. | Trace light through a folded surface. Follow the returning neck through the shoulder of a 10,272-triangle Klein bottle. |
| **[Watch the film](https://www.youtube.com/watch?v=0IcO8HjYVoE)** · [Reproduce frame 09390](#reproduce-it-yourself) | **[Explore eleven photographs](docs/research/README.md)** · [Download interactive gallery](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Gallery.html) |
| [Frame 09390 matched on an original SP](#first-sun-on-original-hardware) · 55 min 39 s | [mGBA measurements](docs/research/Report.md#exposure-register) · Physical qualification pending |

| The Fold | Darkroom | Mercury |
|:---:|:---:|:---:|
| [![Opaque jade Klein surface beside sunlit water](docs/research/plates/the-fold.png)](docs/research/plates/the-fold.png) | [![A focused silver sphere against distant circles of light](docs/research/plates/darkroom.png)](docs/research/plates/darkroom.png) | [![Three mirrors in warm and cool light, each reflecting its neighbours](docs/research/plates/mercury.png)](docs/research/plates/mercury.png) |
| One surface, two local sides | Finite-aperture photography | Recursive reflections |

**Every photographic pixel in the Volume I collection was calculated by the GBA ROM running in mGBA.** Eleven finished plates at **128 samples per pixel** took **17 hours, 55 minutes and 47 seconds** of cumulative emulated GBA exposure. The 1 MiB cartridge uses zero runtime heap allocation.

| Primary rays | Secondary paths | Shadow rays |
|---:|---:|---:|
| 54,067,200 | 71,153,601 | 37,131,738 |

[Research ROM and complete experiment](https://github.com/aljoni/blockcraft-sp/releases/tag/beyond-the-voxel-r1) · [Illustrated report](docs/research/Report.md) · [Reproduce a plate](#reproduce-a-research-photograph) · [Build the laboratory](lab/README.md)

## A World Awakens

**[Watch the published film](https://www.youtube.com/watch?v=0IcO8HjYVoE)** · [Cinema 0.4.0 prerelease](https://github.com/aljoni/blockcraft-sp/releases/tag/cinema-0.4.0) · [2 MiB ROM](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba) · [SHA-256](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba.sha256) · [Original alpha](https://github.com/aljoni/blockcraft-sp/releases/tag/v0.1.0-alpha)

Two Lua programs build a crossing and a settlement as the sun comes up. The film presents 12,600 timeline positions at 60 frames per second. The ROM developed the photographs offline under emulation. The moving sequence mostly uses one sample per pixel, rising to four during the focus pull. The last six seconds of the sequence return to the gameplay renderer. The 128-sample still below was a separate experiment.

| Real-time gameplay | Experimental+ photography | Original GBA SP |
|:---:|:---:|:---:|
| ![Sunrise over the lantern bridge through the moving gameplay renderer](docs/assets/bridge-play.png) | ![Same sunrise with light reflecting off the river and shadows across the illuminated bridge](docs/assets/bridge-photo.png) | [<img src="docs/hardware/sp-09390.jpg" width="212" alt="Physical GBA SP showing frame 09390 and the matching checksums">](docs/hardware/sp-09390.jpg) |
| Interactive voxel rendering | 128 samples per pixel | [Both checksums matched](#first-sun-on-original-hardware) |
| 10–18 changed images/s in tests | 54 min 42 s in mGBA | 55 min 39 s on hardware |

## Reproduce it yourself

**Try the 16-second version first.** All three images show frame **09390** at simulation tick **9391**. The left image freezes the gameplay renderer at the cinematic camera position. The centre shows the 128-sample exposure rendered by the ROM in mGBA. The right shows the same exposure and verification receipt on a physical Game Boy Advance SP.

1. **[Download OpenSP Cinema 0.4.0](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba)** and open the file in [mGBA](https://mgba.io/). On an SP with a compatible flash cartridge, back up saves, copy the ROM under its own name and boot it from the cartridge menu. Use external power for long exposures. [See the hardware test and remaining checks.](docs/Hardware04.md)
2. **Press Select at the title** for Cinema. Start from **00000 · Preview** on a fresh boot. Tap and release each button separately. **Start ×8** jumps to First Sun at **09120**. Now tap **Select → Down ×3 → Select → Up ×3**. Check for **09390**.
3. Pick **one** row below from Preview, then press **A**. **B** cancels. To shorten the wait, activate mGBA’s **Fast forward** control after pressing A. Release or toggle it off when the picture appears. This runs the same instructions faster on your computer. Leave CPU and game settings unchanged.
4. **Press Select** on the finished image. Compare **STATE OK** and **RGB** with the two codes below. **MATCH** means the cartridge also has a matching reference. **NO PRINT** means you can check RGB manually, as on Gameplay 09390 and Film 02520.
5. **Press Start** on the result. You’re now the player in the reconstructed world. Walk up to the bridge and dig out a plank with **B**. This session has saves locked. Reboot for another recipe.

| Frame 09390 · from Preview | Exposure at 1× | World state | Framebuffer RGB |
|---|---:|---|---|
| R ×2 → A · Film | 15.76 s | `678B3E83` | `9F7BB44B` |
| L → A · Gameplay | 0.08 s | `678B3E83` | `58EAE9D4` |
| R ×4 → A · EXPERIMENT+ | 54 min 42 s | `678B3E83` | `A3DEC399` |

Times use emulated GBA clocks at original speed, excluding world reconstruction. The cartridge shows whole seconds. The SP result below comes from the receipt on the console.

## First Sun on original hardware

On 1 January 2027, a Game Boy Advance SP running OpenSP Cinema 0.4.0 from an EverDrive GBA Mini completed frame **09390** at **128 samples per pixel**. The ROM reported **3,339 seconds (55 min 39 s)**. Both checksums matched the mGBA reference above.

![Game Boy Advance SP showing the lantern bridge at sunrise and the receipt for frame 09390, state 678B3E83, RGB A3DEC399, MATCH, 3339 seconds](docs/hardware/sp-09390.jpg)

[View the cropped display photograph](docs/hardware/sp-09390.jpg) · [Test conditions and remaining checks](docs/Hardware04.md)

| Before dawn · 00000 | Under the bridge · 02520 |
|:---:|:---:|
| ![Starlit valley and empty river before construction](docs/assets/dawn.png) | ![Submerged timber piers reaching to the riverbed](docs/assets/underwater.png) |
| **Lua builds the settlement · 05930** | **The valley at sunrise · 10890** |
| ![A lantern lights a timber cottage as the Hamlet script builds](docs/assets/hamlet.png) | ![Aerial view of the illuminated crossing, cottages and banks](docs/assets/valley.png) |

For these four pictures, **press Select at the title** on a fresh boot, enter the row below, then **R ×2 → A** for Film. Start skips shots. Select moves the digit cursor.

| Frame | Buttons from 00000 | 1× | State / RGB |
|---|---|---:|---|
| 00000 | Already selected | 14.63 s | `6711E9FB` / `9D524800` |
| 02520 | Start ×2 → Select ×2 → Up ×3 | 13.60 s | `19FBC9BB` / `51FB2FFB` |
| 05930 | Start ×5 → Select → Down → Select → Down → Select → Up | 18.70 s | `54C5600C` / `4A93ADBC` |
| 10890 | Start ×9 → Select → Up → Select → Down ×2 → Select → Up | 22.20 s | `F2616834` / `CF180EC4` |

[Native 240 × 160 captures, raw hashes and automated reproduction](docs/Screenshots.md) · [How the receipts work](docs/Replay04.md)

## Reproduce a Research photograph

[Download Beyond.gba](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond.gba) and open it in [mGBA](https://mgba.io/). **A** at the opening menu develops a quick proof of *Tidelight*. Press **Select** when the image is complete to see the scene and pixel checks. **B** returns to the menu.

For a finished plate, start from a fresh boot. Tap **Right** to choose the scene, **Up three times** to select **Plate**, then **A**. These are measured emulated times at the standard GBA clock.

| Photograph | Right taps | Exposure | Scene ID | Framebuffer |
|---|---:|---:|---|---|
| Tidelight | 0 | 1 h 37 min 43 s | `6ADB1C43` | `CD790395` |
| The Fold | 1 | 1 h 37 min 49 s | `F1485C8A` | `D24D5CB0` |
| Veil | 2 | 3 h 05 min 31 s | `B0E533CD` | `1FE2BDD2` |
| Mercury | 3 | 1 h 32 min 48 s | `685DF13E` | `F0862D94` |
| Darkroom | 7 | 1 h 23 min 52 s | `EA4494CB` | `FB748C9A` |

Use fast-forward in mGBA to shorten the wait. During an exposure, **B** pauses, **A** resumes and another **B** discards it. The ROM keeps progress in powered RAM. The [desktop capture worker](lab/capture.md) supports verified checkpoints. **Research R1 has not yet been qualified on a physical GBA.**

*Veil* models a translucent sheet of zero thickness. The torus, wedge and glass sphere bend rays through solid volumes. [See the optical assumptions](docs/research/Report.md) or [inspect the exposure records](docs/research/manifest.json). To use the interactive gallery, download [Gallery.html](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Gallery.html) and open it in a browser. It runs offline.

## What OpenSP is

OpenSP powers the playable **BlockCraft SP** sandbox and the independent Research cartridge. In the game, the world is made of editable blocks, including caves, trees and water. Walk across a bridge, take a plank out, then look at the gap from underwater. The camera traces the geometry you just changed.

This is a homebrew engineering experiment and an invitation to learn. We use the original hardware’s tight memory and timing budgets to explore software rendering, computational photography and deterministic simulation. Reproducible tests and a beginner mod workflow let you explore the engineering of the handheld for yourself.

## Getting Started

![First-person view of the original lookout with planks equipped](docs/assets/lookout.png)

1. For the sandbox, download [OpenSP Cinema 0.4.0](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba). For optical studies, [start here](#reproduce-a-research-photograph). No build tools are required to play. To check it, place the checksum beside the ROM and run `shasum -a 256 -c OpenSP-Cinema-0.4.0.gba.sha256`.
2. In [mGBA](https://mgba.io/) open the ROM and press **Start** at the title for a disposable world. Seed **4217** opens on the terrace overlooking the river. Use **A** at the title for ordinary play with saving when available.
3. On a GBA SP, use a separate filename and back up earlier saves first. The intended cartridge is the EverDrive GBA Mini with 32 KiB SRAM. Start in volatile mode. Read the [hardware checklist](docs/Hardware04.md) before testing persistence. Leave unfamiliar saves protected.
4. For a quick tour, take a few steps towards the bridge, open **Start → Camera** and develop a Photo. To start with a script instead, open **Start → Mods**, select Architect, read the edit warning and follow the [building guide](docs/WorldAPI.md).

## Controls

| In the world | Action |
|---|---|
| D-pad Up / Down · Left / Right | Walk · Turn |
| R + D-pad | Look up or down, or sidestep |
| L | Jump or swim up |
| A · B · R + B | Place · Dig · Scoop water |
| Select | Choose materials, then A to equip |
| Start | Pause, save, camera, time of day, sound, controls and Mods |

Use **Save World** manually. Completed edits persist with the terrain identity. Enabled scripts, timers and unfinished tasks are session-only. Keep the correct ROM and terrain packs with your save. [Save behaviour](docs/Wire03.md)

## Engine capabilities

- A streaming 4-bit voxel volume supports caves, overhangs, bridges and persistent edits. [Import a terrain](docs/Terrain03.md) from a height map or build one mathematically.
- The moving renderer trades resolution for response. When the camera settles, it draws a more detailed view. The stills camera can spend minutes on light and materials.
- A bank of ten content packs supports terrain, palettes, lens presets and bounded scripts. The Cinema cartridge adds a replaceable reel with two independent builders.

## Photography and Cinema

In the world, choose **Start → Camera**. Frame the scene with the D-pad and shoulder buttons. **Select** opens the darkroom. Try Photo before selecting Experimental+. Press **A** to leave settings, then **A** to develop. **B** cancels. The simulation holds still during exposure. [Lens controls and depth views](docs/Optics03.md)

For the [reproducible bridge](#reproduce-it-yourself), open **Select** at the title. **Left / Right** step a frame. On the developed picture **Start** hands you the world and **L + Start** records a short take for verified replay. The [directing guide](docs/Cinema04.md) and [replay format](docs/Replay04.md) explain how the cartridge recreates an instant. The [film is on YouTube](https://www.youtube.com/watch?v=0IcO8HjYVoE). The bulk Cinema frame archive remains private.

<!-- tutorial:frost:start -->
## Create your first mod

**Frost** is a two-event Lua mod. Place a plank and watch the grass turn ice blue. Dig the plank back up and the grass returns to normal. You need the [development source ZIP](https://github.com/aljoni/blockcraft-sp/archive/refs/heads/main.zip), a copy of **OpenSP-Cinema-0.4.0.gba**, Python 3.9+ and mGBA. The mod compiler runs on your computer. The cartridge runs the compiled behaviour. No Lua installation or ARM compiler is required.

Put the ROM in the repository root. Create a folder named `mods/frost` and save these two plain-text files inside it.

**manifest.json**

```json
{
  "id": "lab:frost", "name": "Frost", "author": "You",
  "type": "script", "api": 2, "version": "1.0.0",
  "description": "Planks freeze the grass"
}
```

**init.lua**

```lua
game.graphics.define_effect("lab:ice", "blockcraft:grass", 0x7fe0, 0)

game.on("block_placed", function(e)
    if e.block == game.blocks.planks then
        game.graphics.set_effect("lab:ice", true)
    end
end)

game.on("block_removed", function(e)
    if e.block == game.blocks.planks then
        game.graphics.set_effect("lab:ice", false)
    end
end)
```

Run this block from the repository root in a macOS or Linux shell. The commands verify the input, replace the ten gameplay packs with Frost in a **new copy**, then reattach the original Cinema reel. Use a fresh output folder. Each step protects existing files.

```sh
python3 -IB tools/split-cinema.py OpenSP-Cinema-0.4.0.gba -o build/frost
python3 -IB tools/ospc.py compile mods/frost -o build/frost/Frost.ospk
python3 -IB tools/modpack.py repack build/frost/base.gba build/frost/Frost.ospk -o build/frost/game.gba
python3 -IB tools/modpack.py inspect build/frost/game.gba
python3 -IB tools/cinema.py attach build/frost/reel.oscn --rom build/frost/game.gba -o build/frost/Frost.gba
```

1. Open **build/frost/Frost.gba** in mGBA with a fresh save. Leave seed **4217** selected and press **Start** for volatile play.
2. Once the valley appears, press **Start → Up → A** to open Mods. Press **Right** for Frost, **A** to switch it on, then **B** twice to return.
3. Keep the default **Planks** selected. Stand still, hold **R + Down** for a second to look at the ground, then release both buttons. Tap **A**. Look for **PLACED** and cyan grass. Without moving, tap **B** to remove the plank and restore the colours.

The most recent plank event wins, even if other planks remain. The effect changes a shared gameplay palette. Terrain and photographic materials stay intact. To try a different tint, change `0x7fe0` to `0x7c1f` for magenta and use a fresh output folder throughout the commands.

Frost needs no world read or write permission. Other scripts declare capabilities in their manifests. The ROM verifies the pack and runs bounded, deterministic callbacks in a fixed order. Each API 2 callback can reserve at most 64 instructions and 224 weighted units. There is no runtime Lua interpreter or filesystem access.

[Lua subset](docs/Lua.md) · [World API and permissions](docs/WorldAPI.md) · [VM limits](docs/Wire03.md) · [Pulse](mods/pulse/init.lua) · [Architect](mods/architect/init.lua) · [Bridge builder](mods/span/init.lua) · [All examples](mods)
<!-- tutorial:frost:end -->

## Engineering measurements and limitations

| 0.4.0 test | Result |
|---|---|
| Walking, turning, swimming | 10.15, 12.13, 17.92 changed images/s |
| Experimental+ bridge reference | 39 min 02 s, previously 69 min 40 s |
| Experimental+ sunrise, frame 09390 | 4,915,200 primary samples in 54 min 42 s |
| Static external RAM · linked internal RAM | 245,940 B · 23,208 B |
| Sampled system / IRQ stack headroom | 4,160 B / 308 B |
| Directed replay | 12,600 ticks, 354 edits, five checked groups per tick |

Display refresh, simulation updates, completed drawings and video presentation are separate clocks. mGBA fast-forward reduces waiting on the host. It does not increase physical console speed. The Gameplay view samples an 80 × 54 moving image on the native screen. Four-sample focus pulls can look grainy. Submerged views can be dark, and fine camera moves show quantisation. A long exposure can exceed an hour. Use external power. The performance table uses emulator measurements. See the [SP receipt](#first-sun-on-original-hardware) for the physical run.

[Verification methods](docs/Verification.md) · [ARM tracing experiments](docs/Tracer04.md) · [Edit indexing](reports/EditIndex04.md) · [Release measurements](docs/Measurements.md)

## Building from source

For **Volume II**, [download the complete experiment](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/OpenSP-Research-Volume-II.zip) and open `START_HERE.md`. The Mac renderer has its own build and tests. [Volume III](research/volume-iii/README.md) is an early camera study.

For **Research R1**, use the same checkout and linker below, then run `make -j1 -f lab/Research.mk lab`. The result is `build/Beyond.gba`. [Research build and tests](lab/README.md)

For the reference build use an Apple silicon Mac with command-line developer tools, Python, Make and the pinned linker. The setup scripts put dependencies in `.local/` inside the checkout. They require no global installation. See [tool versions and licences](docs/Dependencies.md).

```sh
git clone https://github.com/aljoni/blockcraft-sp.git OpenSP
cd OpenSP
sh tools/linker.sh
make -j1 cinema
python3 -IB tools/validate.py
```

The playable output is **OpenSP-Cinema.gba**. The 1 MiB **OpenSP.gba** is the repackable engine without the reel. Exact cartridge checks require the [reference toolchain](docs/Verification.md). For the bounded regression suite on the development branch, prepare the optional mGBA core with `sh tools/mgba.sh`, then run `sh tools/verify-source.sh`. Tests use synthetic saves and require no film archive.

## Documentation and contributing

[Architecture](docs/Architecture.md) · [Mod format](docs/Wire03.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [Changes](CHANGELOG.md) · [History and provenance](docs/History.md) · [AI disclosure](docs/AI_DISCLOSURE.md)

OpenSP and BlockCraft SP are licensed under [Apache 2.0](LICENSE). See [NOTICE](NOTICE) for Alex Nicholson’s copyright, inherited tooling and attribution.

## Independence and trademarks

**Independent homebrew project.** OpenSP is an independently developed, open-source experimental engine targeting the Game Boy Advance. It is not affiliated with, endorsed by or sponsored by Nintendo. Nintendo and Game Boy Advance are trademarks of Nintendo.

We built OpenSP out of appreciation for the original handheld and its engineering. The ROM includes the standard 156-byte Nintendo logo field used during cartridge startup. [Source, toolchain and cartridge header provenance](docs/Provenance.md) describes the review, credits and limits of our findings.
