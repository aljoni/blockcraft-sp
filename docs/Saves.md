# OpenSP local world saves

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

## On the SP

The cartridge image identifies itself as `OPENSP`, code `2OSP`. The intended setting is **32 KiB SRAM** (`SRAM_V113`, 256 kilobits). Confirm the loader's save type and use a unique ROM filename. Keep your existing games and backups separate. The game only accesses the conventional GBA save bus with byte operations. Its code does not mount a filesystem, issue flash commands, transfer assets over SD, set a clock or depend on an emulator save state. The loader has its own backup behaviour. Use the hardware checklist before trusting an important world to it.

- Use **A** at the title to start or continue when the storage check permits. **Start** requests a volatile session. Foreign, inconsistent or unstable data force volatile play.
- In a persistent session, open the in-game menu with **Start** and choose **Save**. Remain powered until the game confirms the write. A successful in-game read-back verifies cartridge-visible bytes only. Follow the loader's normal backup procedure before copying or changing files.
- Keep dated copies of the complete save after the loader has finished its backup and the hardware is powered down. Preserve the matching ROM. Try a restore on a separate test copy. If something looks odd, keep the original untouched and use demo mode. No automatic repair, erasure or formatting is attempted on unrecognized storage.
- A failed save disables further writes for this session. A failure during final read-back can mean the new generation did reach the card. Back up before troubleshooting. At reboot the newest valid committed generation wins. On a recovery boot, check the world before choosing Save to replace a damaged sibling.
- In demo mode, changes last only until reset or shutdown. A hardware loader may itself manage files when launching titles. The game's no-write promise covers its SRAM stores.

## Space and layout

The 32 KiB range starting at `0x0E000000` holds two 16,384-byte slots. OpenSP preserves **one** world with alternating revisions. Only the differences from generated terrain are needed. There are up to 4,080 distinct changed coordinates across the world. The material selection is the inventory state for unlimited creative construction. Camera position, orientation, day phase and sound preferences persist. Motion velocities, partially displayed frames and generated chunk caches are transient.

All integers are little-endian. Each slot starts with this envelope.

| Byte offset | Size | Field |
|---|---:|---|
| 0 | 7 | ASCII `OPSPMAP` |
| 7 | 1 | Schema, 1 |
| 8 | 4 | Unsigned generation. Slot A is odd, B even |
| 12 | 4 | CRC-32/ISO-HDLC over header bytes 0–11, 16–18 and the used payload, in order |
| 16 | 2 | Payload length, 44 through 16,364, multiple of four |
| 18 | 1 | Generator revision, 1 |
| 19 | 1 | State. 0x39 reserved, 0x18 pending, 0xA6 committed |
| 20 | variable | Eleven 32-bit fields, followed by one 32-bit word per edit |

In order the fields are seed, X, Y, Z, yaw, pitch, day phase, selected material, music, effects and edit count. XYZ are signed Q8. The permitted horizontal interval is [0, 2048), height [0, 28] including jump clearance, yaw 0–1023, signed pitch −128 through 128, day 0–65535 and selected material 1–15. Music and effects use 0 or 1. Each edit packs X in bits 0–10, Z in 11–21, Y in 22–26 and material in 27–30. Bit 31 must be zero. Air represents removal. The floor at Y=0 is immutable. Edit keys, the low 27 bits, must be strictly increasing. The CRC covers the active data, leaving unused bytes outside the record. Shorter rewrites do not scrub stale trailing bytes.

This is the first OpenSP schema. Any incompatible field, material mapping or terrain change needs a new schema or generator revision and an explicit converter. A future reader should decode v1 with the original generator and translate edits before committing a migrated revision. OpenSP v1 does not guess how to read another format.

## Failure model

The only blank pattern accepted is a completely uniform 32 KiB of zeros or of 0xFF. A split fill, partial signature, alien header, changed revision or inconsistent sequence locks the entire image. This prioritizes preserving unfamiliar bytes even if one half seems readable. A separate 32-bit FNV-1a fingerprint per slot covers the entire medium, including unused bytes. The loader compares scans around classification and the writer compares against the previous fingerprints before touching the bus. These checks screen for changed or unstable media. There are no authentication guarantees.

An initial write claims both v1 headers on blank media and reserves B. A power cut before the very first commit can leave no usable copy. Partial initialization locks rather than assuming that the next launch may erase anything. Preserve that image, then use an independent empty test save if necessary. There is only one valid copy until the second successful save.

For later writes the previous valid generation is retained while the alternate slot is marked pending. Header, CRC and used payload are written and read back. The sibling fingerprint must still match before the final one-byte commit. The complete record is read back and validated again. A recognized torn or CRC-damaged sibling allows recovery from the valid generation. Two valid generations must be adjacent, including across unsigned wraparound. The stored revision and magic must match in **both** slots for writes to be enabled. A damaged identifier is indistinguishable from foreign data in this policy. Two bad copies, a dead battery, aliasing, simultaneous media failure or failure of the loader to back up SRAM cannot be repaired by commit order.

## Reproduction

From the repository root with a C11 Clang build and a local `build` directory, run

```sh
clang -std=c11 -O2 -Wall -Wextra -Werror -Isrc -fsanitize=undefined,bounds -fno-sanitize-recover=all tests/save.c -o build/check-save
build/check-save
```

The host test includes the writer and reader directly against a synthetic byte array. It replays every possible prefix of actual emitted byte stores, including writes whose values already matched. Each prefix is independently classified by the production reader. It also injects dropped stores, repeated boot cycles and checksum-preserving malformed records.

| Native fixture | Result |
|---|---|
| Virgin one-edit transaction | 101 prefixes, including the empty and committed endpoints |
| Full 4,080-edit transaction | 16,377 prefixes, previous record retained until commit |
| One-bit errors covering every used bit in a pair of short records | 1,120 cases detected |
| Semantic errors with recomputed CRC | Bad fields and duplicate keys rejected |
| Generation wrap and repeated reload | 256 subsequent reloads matched |
| Demo, foreign, unsupported revision, changed medium, mixed and unstable fills | Writes blocked |

The ARM -O2 object uses 120 bytes of fast code for two sequential scans. The GameSave object is 16,364 bytes with another 17 bytes of static state before alignment. No second EWRAM snapshot is needed. These checks exercise the software transaction model. Physical power removal and real EverDrive backup remain hardware tests.
