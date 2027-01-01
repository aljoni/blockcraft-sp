# Alex’s SP verification sheet

This is an unqualified physical candidate. No real save, EverDrive, microSD or console was attached to any of the automated tests. Use only disposable test data. Results from earlier homebrew releases do not qualify this one.

## Before power-on

- [ ] Note SP model, cartridge and firmware versions, charge level, test date and ROM hash from the release checksum list.
- [ ] Use the full filename **OpenSP-World-Optics-0.3.0.gba**, isolated from prior tests. Back up prior saves and the card first. A distinct name alone does not guarantee separation. Both releases carry game code 2OSP. If file mapping is unclear, remain in demo mode.
- [ ] Verify the local copy with SHA-256. The image is exactly 1,048,576 bytes. Leave the cartridge OS alone. Check that the loader recognises 32 KiB SRAM (SRAM_V113). No direct SD, RTC or flash commands are required.
- [ ] Start with **Start** on the title. Confirm DEMO ONLY and that Save World offers no writes. Unknown or foreign saves must stay protected. Stop persistence testing on any mismatch.

## Volatile checks

- [ ] Seed 4217, walk down the bank, turn, jump, swim, scoop, dig, place blocks and change material. Check music and effects separately. To Lookout should keep edits.
- [ ] Start → Up → A. Check all 12 pages including two built-ins. Toggle Miami Nights, Pulse, Signal and Living Lights. Inspect the bridge lights while walking, in water and near nightfall.
- [ ] On Architect press A then B. It must stay off. Press A then Start. Place one plank on clear ground and step back. Check the posts, lintel and lamp. Place another plank while busy and verify the first task retains its anchor.
- [ ] Try Terraform with grass and clay. With Tides place sand next to empty air. Check ebb and flood over several cycles. Walk far enough to stream tiles, return and inspect edits. Turn off scripts. No further timed edits should appear.
- [ ] Cancel the terrain change once. Then try both maps. Confirm the initial view matches the gallery and travel beyond the survey. Check cave ceilings and bridge edits. Try placing a solid through the player.
- [ ] Toggle Afterglow and inspect Camera settings. Turn it off. Shoot a Photo, change only the plate, then compare linear, false colour and normals. Check readability on the front-lit screen.
- [ ] Try both aperture extremes in Fine. Cancel during initial development, strip refinement and filter processing. Check clean return to play, frozen time, music and script timers. Only attempt Experimental+ with stable power and time to spare. No photo export to the cartridge.

## Optional persistence test with an isolated disposable save

- [ ] Confirm backup and a distinct blank test mapping before using **A** at the title. Do not attempt to erase a protected image. Choose Alpine **before** saving. Place an arch. Wait for completion. Save World and wait for the verified readback. Change a cell, save a second time and return to play.
- [ ] Keep power stable during saves. Follow the cartridge firmware’s normal save backup procedure and allow any pending backup to complete before removing the card or making a file copy. SRAM readback alone cannot verify the card copy. Never deliberately cut power during a write.
- [ ] Relaunch. Verify terrain, player, selection, time, sound settings and edits. Scripts should be off. Switch terrain and confirm the old save stays protected in the new session. Missing-pack and interrupted-write experiments belong in synthetic tests.
- [ ] Record any failure with the exact boot state, sequence, timing and a photo. Preserve the ROM, pack hashes and test backup. Retain previous release files unchanged.
