# Physical checklist • OpenSP Scripting 0.2.0

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

## Alex's first run

The alpha, Mod Loader 0.1.0 and this experiment share a header and save identity. The first loader handles palette packs only. Run the private experiment under a new filename such as **OpenSP-Scripting-0.2.0.gba** after backing up your existing files. Do not assume filename separation alone isolates saves. Start in volatile mode.

- [ ] Check the ROM SHA-256 on the desktop against the supplied manifest. Transfer just the completed .gba by your normal process. No content folder, .ospk file, plugins or firmware changes are needed.
- [ ] On the AGS-001, check SRAM 32 KiB if indicated. On the title press **Start**. Confirm DEMO ONLY in the world. The starting palette should look familiar.
- [ ] **Start → Up → A** opens Mods. Expect Original, Miami Nights, Pulse and Signal. Check name, author, version and sky swatches. Press Right, then R for sunset. Compare Left/Right. Check readability, stable edges and sound. Press B twice to verify no change.
- [ ] Enter again. Right, A, B applies Miami and resumes. Check the cyan lamps, ground shadows, reflections and visibility at noon and night. Walk, dig, place and remove a block, open the material tray and try swimming.
- [ ] Open Mods again. With Miami active press Right. Check Pulse, GlitchR, v0.1.0, 4 B, 11 OPS MAX, OFF. A enables it. B twice returns to play. At seed 4217 watch the bridge cycle cyan to pink and back approximately every two seconds. Verify input and audio while turning and walking.
- [ ] Enable Signal on the next page. Check 0 B and 9 OPS MAX. Select → Right twice → A from a fresh world equips a lantern. Look down using R + Down. Place one with A. Check the roughly ¾-second warm flash, then restore. Planks and failed placements must cause no flash. Remove, place, repeat. Both scripts affect every lantern.
- [ ] Pause during a pink interval and wait ten seconds. Resume and verify the remaining interval. Toggle each script independently. Disable Pulse during pink and check the base colour on return. To Lookout should restart any enabled scripts while retaining terrain. Confirm no QUEUE DROP, FAULT or unexpected SKIPPED warning with the standard three packs.
- [ ] Try Camera and cancel a shot. A completed Preview should use the normal photographic colours. Confirm the chosen palette returns to play. Apply Original and compare. Repeat several switches.
- [ ] Power cycle after a volatile test following normal cartridge instructions. The initial palette must be Original and both scripts must be OFF, even after reloading a save. Record console and OS revision, ROM hash, observed colours and any delay, missed input or sound issue.
- [ ] Optional, only with an isolated disposable save and verified backups, repeat the save checks below. Never use an important alpha world as a test fixture.

## Cartridge background

This release is a **hardware test candidate**. The ROM and screenshots were exercised in headless mGBA. The earlier alpha has a user-reported console run. Physical launch, save retention, audio and front-lit LCD appearance of this loader build remain unverified. Earlier results from other software provide useful background only.

## Hardware decisions

The GBA has an ARM7TDMI at 2²⁴ Hz, internal 32 KiB work RAM on a 32-bit bus, external 256 KiB work RAM on a 16-bit bus and 96 KiB of VRAM. The hot ARM code is copied to internal RAM at boot. The game uses the BIOS IRQ dispatcher, display, DMA3, timer pair, key input and original sound voices. There is no external BIOS file. The memory regions and bitmap layout are described in [Tonc hardware](https://gbadev.net/tonc/hardware.html), [video timing](https://gbadev.net/tonc/video.html) and [bitmaps](https://gbadev.net/tonc/bitmaps.html).

Krikzz specifies 32 MiB of ROM PSRAM, 128 KiB of save hardware, support for multiple save types, FAT32 and RTC on the [EverDrive GBA Mini](https://krikzz.com/our-products/cartridges/everdrive-gba-mini.html). The aggregate save hardware figure does not establish a single linear SRAM mapping for a particular game. The [vendor development sample](https://github.com/krikzz/gba-ed-pub) demonstrates cartridge operations including a sector read. Direct disk operations would bring filesystem ownership, error handling, OS compatibility and separate hardware verification requirements. A seed plus 4,080 changes fits two ordinary SRAM generations. The program issues no raw disk operations, RTC commands, bank switching or custom cartridge commands. It can also be tested with standard mGBA SRAM emulation.

The ROM uses title OPENSP, game code 2OSP, one aligned SRAM_V113 signature, 32 KiB byte-wide cartridge SRAM at 0x0E000000. The homebrew entry jumps past the optional GPIO region. The tools validate the boot field, reset instruction, header complement, identifying markers and size. The signature is a declaration for loader detection. It cannot establish the setting your particular OS revision will choose. Check the selected save mode before using persistent storage.

## Owner checklist

1. Verify the distributed hash and keep an untouched copy on the computer. Power down fully before handling the microSD. Back up the card's existing saves separately. Follow the instructions for the installed Krikzz firmware for its own backup lifecycle. Do not change global cartridge settings, update firmware, wipe save data or replace similarly named saves just to try the game.
2. Place **only the loader .gba** in a fresh location on a normally configured card. Use a unique filename. The milestones share the same header identity, so keep them off a card carrying a valuable world. If the loader reports the type, check SRAM, 32 KiB / 256 Kbit. If uncertain, use the volatile option.
3. Launch and watch the progress bar. Note the displayed storage status. Try **Start** at the title first. Confirm DEMO ONLY, a usable guide and sandbox controls. Foreign bytes must never block play. An unknown image is deliberately protected. Back it up and investigate the per-game configuration independently. The ROM has no destructive initialization button.
4. In the volatile session walk, turn, sidestep, jump and swim. Check movement-to-still refinement, the bridge underpass, digging, placing, scooping, selecting materials and the route back to the lookout. Try repeated menu returns. Listen for uninterrupted music, muted channels and excessive noise. Test the reticle and text on the front-lit screen.
5. Visit Camera. Use B early in an exposure, halfway through and after completion. Toggle progress and watch the frame converge. Verify that camera motion, phase and work time never move the player. Try Photo before the multi-minute modes. Begin long exposures with adequate power. Photos are volatile and vanish on exit.
6. On an expendable new world only, use A and confirm ordinary play. Make a recognisable edit. Save via Start. Wait for **SAVED / READ BACK VERIFIED**. A failed save leaves the session volatile. Avoid testing interruption on a real card. After normal shutdown, follow the loader's backup procedure and allow any pending writes to finish. Never remove the card while active.
7. Cold boot and Continue. Check the changed blocks, viewpoint, time, material and audio preferences. Repeat with another edit. Verify the full file backup on a separate copy after the loader has finished. Maintain dated, matching ROM and save copies before trusting it to a long project.

Record the console, loader version, ROM hash, reported save type, first title status, controls, visual issues, sound, elapsed photo times, both cold boots and any recovery banner. Record whether a test used a volatile or persistent session.
