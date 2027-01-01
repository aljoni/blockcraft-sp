# OpenSP 0.4.0 · Cinema

**A World Awakens** starts above an unbuilt crossing. Sink beneath the river and watch the piers go in. By morning you can take control, cross the bridge and dig it up.

Private Game Boy Advance experiment under [Apache 2.0](LICENSE). Tested with mGBA 0.10.5. Physical SP and EverDrive qualification is open. The 2 MiB [Cinema cartridge](OpenSP-Cinema.gba) contains a playable game, a complete 210-second reel and two Lua-subset builders. It contains no film frames. Use the full package for the following local media links.

**[Watch the six acts](media/awakens.mp4)** · [First Sun at 60 fps](media/sunrise.mp4) · [Full animatic](media/animatic.mp4) · [Production desk](media/index.html)

| Screening | What you see | Native lossless master |
|---|---|---|
| A World Awakens | 30 seconds at 12 fps, seven times timeline speed. Film, Ultra focus pull and a gameplay handoff. The screening adds eight seconds of titles. | [360 images](media/awakens.mkv) |
| First Sun | Ten seconds at 60 fps. Every source frame from 09120 through 09719, Film quality. | [600 images](media/sunrise.mkv) |
| Animatic | Complete 3 min 30 s at 6 fps. Mode 4 Preview, switching to Gameplay for the last six seconds. | [1,260 images](media/animatic.mkv) |

All three are silent. The masters preserve the exact expanded RGB pixels at 240 × 160. The MP4 files are integer-scaled 4× viewing copies with lossy H.264 compression. Frame numbers for reproduction refer to the 60 fps source timeline. The [edit list](cinema/edit.json) gives the sampling and endpoints. For example, frame 270 of First Sun is reel frame 09390. The complete full-rate photographic production has **not** been commissioned or run.

## Reproduce the sunrise

![Selector](gallery/selector.png) ![Film receipt](gallery/receipt.png) ![The editable set](gallery/playback.png)

1. Launch **OpenSP-Cinema.gba**. At the title press **Select**. **Start** advances one shot. Press it eight times to reach 09120. To reach 09390, press Select once, Down three times, Select once and Up three times. Left and Right step single frames.
2. From Preview press **R** twice for Film or four times for Experiment+. Press **A**. **B** cancels. **Select** hides or restores progress during development. The elapsed time and ETA use the console clock.
3. **Select** on the finished image reveals the receipt. State **678B3E83**, Film **9F7BB44B**, Experiment+ **A3DEC399**. Sixteen Film prints and one Experiment+ print have built-in reference values. Other frames still have per-tick verification and an image code that you can compare in the desk.
4. Press **B** to return to the selector. On any finished image use **L + Start** for a short recorded take with automatic replay checks. **Start** alone releases the player into the reconstructed world with saving locked. Try this at 12599.

**Allow time for reproduction.** At 09390 Film measured 15.75 seconds and Experiment+ took 54 minutes 42 seconds of emulated GBA exposure. Reconstruction takes additional time. See [Alex’s hardware checklist](docs/Hardware04.md) before hardware testing.

## Play normally

At the title choose **Start** for a disposable world or **A** for ordinary play with saving when available. On the terrace open Start → Mods to browse the ten ordinary packs. See the [field guide](docs/FieldGuide.md), [world mod tutorial](docs/WorldAPI.md) and [darkroom notes](docs/Optics03.md).

| World control | Action |
|---|---|
| Up / Down, Left / Right | Walk and turn |
| R + D-pad | Look up/down or strafe |
| L | Jump or swim up |
| A / B / R + B | Place, dig, scoop water |
| Select | Materials, A equips |
| Start | Pause, save, controls, camera, time, sound, diagnostics, return to lookout and Mods |

A successful **Save World** commits current terrain and ordinary player data including completed mod edits. Mod choices, script state and unfinished timers last for this session. No autosave. Keep a copy of the ROM and exact packs with a terrain save. If the game cannot match the pack, it offers a protected stock demo. Do not initialise or overwrite unrecognised data.

## Make a reel

Read [directing and timing](docs/Cinema04.md), [Lua scripting](docs/Lua.md), [the world API](docs/WorldAPI.md) and [the replay format](docs/Replay04.md). The [shot sheet](cinema/awakens.json) is separate from the [bridge](mods/span/init.lua) and [settlement](mods/hamlet/init.lua) programs. The first MiB, OpenSP.gba, is the repackable base. The second MiB is a replaceable OSC4 reel. Use **make cinema** for the complete game.

## Rebuild on Apple Silicon

Extract the source ZIP into a fresh directory. Run commands from its root. Use the pinned [tool versions and licences](docs/Dependencies.md). The acquisition scripts download checksum-pinned external tools under .local only if absent. With a prepositioned compatible linker, skip the download and set LDARM to the local ld.lld command. No SDK, downloaded artwork, ROM, BIOS, Lua installation or emulator is needed to build the cartridge.

```sh
sh tools/linker.sh
make -j1 cinema
python3 -IB tools/validate.py
make -j1 test optics mod-test script-test world-test
```

The validator checks [the complete binary list](SHA256SUMS). The independent rebuild uses a fresh source ZIP and only the external linker from the parent checkout. To repeat emulator tests install the optional isolated core or provide the exact headers and static library. Run the integrated suite in a disposable extraction of the full package, which includes the comparison cartridge and reference exposures.

```sh
sh tools/mgba.sh
make -j1 cinema build/capture build/slate
python3 -IB tests/reel04.py
sh tests/regress04.sh comparison/OpenSP-World-Optics-0.3.0.gba
python3 -IB tools/validate.py --media
node tests/dashboard04.cjs media/index.html
```

The media audit needs FFmpeg and ffprobe. For a local Git checkout use the supplied bundle with git clone and check out tag **cinema-0.4.0**. Historical 0.3 reports, tools and gallery files retain their original measurements. The 0.4 results below supersede those measurements for this release.

## Run a small production job

```sh
python3 -IB tools/farm.py render --out build/repeat --preset film --frames 9390:9394 --workers 1 --limit 2
python3 -IB tools/farm.py status --out build/repeat
python3 -IB tools/farm.py resume --out build/repeat --workers 1
python3 -IB tools/farm.py verify --out build/repeat
```

Ranges are zero-based with an exclusive end. Use pause from another shell to finish outstanding exposures before stopping. A queue locks its output directory and pins its ROM, preset and frame list. Resume verifies committed records, skips intact results and reconstructs missing or damaged frames. Each worker receives the same pinned cartridge. The scheduler publishes raw, state and PNG files atomically, then publishes the JSON receipt last. Three failed attempts stop dispatch. A paused in-flight frame can finish even if a limit was just reached.

One worker is the conservative default. Auto permits a second worker only when a matching local benchmark exceeded 1.2× and the one-minute load is below 85% of logical CPU count. Set --workers 1 for a busy Mac. Use --reserve-mib (default 4096), --rest (seconds between exposures) and --limit (new frames before pause). Limits on new frames are soft with concurrent workers. Check disk space and host load during a job. The scheduler has no global authority over other workloads.

In a fresh **source** build the following commands recreate the finite review queues and silent cuts. Budget several minutes of active computation. Do not run these over the release records. The benchmark writes new local measurements. Timing, PID, video containers and other provenance details vary between runs. Compare logical state and native image bytes.

```sh
python3 -IB tests/throughput04.py
python3 -IB tools/produce.py handoff animatic stills draft depth normals ultra plus sunrise story pull --workers 1
python3 -IB tools/cut.py animatic sunrise awakens
python3 -IB tools/dashboard.py media -o media/index.html
python3 -IB tools/validate.py --media
```

[Desk controls](docs/Dashboard04.md) · [Technical report](reports/Cinema04.md) · [Production projections](reports/cinema/Feasibility.md) · [ARM tracer](docs/Tracer04.md) · [Edit index](reports/EditIndex04.md) · [Integrated test record](reports/cinema/Qualification.txt) · [Production audit](reports/cinema/Validation.txt) · [Production manifest](media/manifest.json)
