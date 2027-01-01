# Alex's original hardware qualification

## First Sun · 1 January 2027

- [x] Completed one uninterrupted Experimental+ exposure of frame 09390 on a Game Boy Advance SP with an EverDrive GBA Mini and external power. The [cropped photograph of the console display](hardware/sp-09390.jpg) records the receipt from OpenSP Cinema 0.4.0.

| Frame 09390 | mGBA reference | Physical SP |
|---|---:|---:|
| World state | `678B3E83` | `678B3E83` |
| Framebuffer RGB | `A3DEC399` | `A3DEC399` |
| Exposure | 54 min 42 s | 55 min 39 s |

The console reported **STATE OK** and **MATCH**. Its elapsed counter read 3,339 seconds, 57 seconds longer than the emulator reference. These are checksums for one frame and preset. Save persistence, cancellation and other hardware checks remain open.

## Reproduction and further tests

> **Warning — Reproduction requires patience, particularly on original hardware.**
>
> The cinematic is intended for presentation at 60 frames per second. The separate animatic and time-compressed study use lower rates. At frame 09390, Experiment+ took about 55 minutes of emulated GBA exposure time. The original bridge test now takes about 39 minutes. Neither measurement is a worst-case limit. Individual photographs could require more than an hour on an original GBA. Long development is expected. Please ensure your Game Boy Advance SP is connected to its charger.

- [ ] Verify the release SHA-256. Use **OpenSP-Cinema-0.4.0.gba**, 2,097,152 bytes, with a distinct filename on the EverDrive GBA Mini. Back up existing data separately. The game code remains 2OSP, the signature SRAM_V113 and the expected save type 32 KiB SRAM. Avoid making changes to the cartridge OS. Leave all saves protected if unsure of the mapping.
- [ ] Note firmware, model, screen, power and candidate hash. At the title press **Select**. A residual, foreign or incompatible save should not obstruct Cinema. Entering this mode locks saves. Backing out reloads the ordinary title state.
- [ ] Start at frame 00000. Use **Start** to advance shots. Press it eight times to reach First Sun, 09120. **Left / Right** move one frame. **Select** moves the underline one decimal position. **Up / Down** add/subtract that place value, carrying across digits. Frame indices wrap. To reach 09390 from 09120, press Select once, Down three times, Select once and Up three times.
- [ ] **R** twice selects Film. Press **A**. Verify construction and exposure progress, then a clean daylight image. On completion **Select** reveals frame, state, image, comparison and elapsed seconds. Expect **09390 / 678B3E83 / 9F7BB44B / MATCH**. Cross-check against the desk. A blank proof slot says NO PRINT and still shows the computed RGB code. Record any unexpected mismatch before leaving.
- [ ] Press **B**, then R twice more for Experiment+. Start the exposure and verify B cancellation during development. Repeat uninterrupted on external power. Expect the same state ID, image **A3DEC399** and MATCH. Record elapsed time and take a photograph of the receipt. The compare field is the native buffer hash, independent of screen colour and front lighting.
- [ ] Inspect 02770 underwater. Compare shot 6 during construction with the final valley. Navigate backwards and confirm a previous receipt. Test depth and normals in that same frame.
- [ ] At a completed image hold **L** and tap **Start**. Walk, place, turn or jump. End the live take with Select after a few seconds. Confirm replay verification. Return with B. Open frame 12599, then **Start** on the result without L. Walk onto the bridge and verify that you can dig and place blocks. Confirm DEMO ONLY and that Save World cannot write.
- [ ] Power-cycle independently. Check ordinary title Start volatile play, controls, Mods, camera, world travel and stability. An ordinary save test is optional with isolated disposable data only. Never initialise an unrecognised save. Keep release, terrain and save backups together.
- [ ] If the program reports divergence, record the group and tick, prior frame, preset and steps. A real SP confirmation requires an actual unit. Emulator proof alone cannot close this list.
