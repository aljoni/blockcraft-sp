# Independence, trademarks and source provenance

**Independent homebrew project.** OpenSP is an independently developed, open-source experimental engine targeting the Game Boy Advance. It is not affiliated with, endorsed by or sponsored by Nintendo. Nintendo and Game Boy Advance are trademarks of Nintendo. See [Nintendo’s trademark attribution](https://www.nintendo.com/eu/media/downloads/games_8/emanuals/game_boy_advance_8/Manual_GameBoyAdvance_MegaManBattleNetwork6CybeastFalzar_EN_DE_FR_ES_IT.pdf#page=2). Other product and project names belong to their respective owners. Names describe the hardware, tools and compatibility being investigated.

The project grew out of appreciation for the engineering of the original handheld. Its purpose is to study the trade-offs between memory, processor time and image quality on constrained hardware. It makes those experiments accessible through a playable sandbox, a desktop mod compiler and repeatable measurements of software rendering, computational photography and deterministic simulation.

## Scope of the 0.4.0 review

We inspected the release source and build rules, dependency setup, linker map and reconstructed cartridge. The historical review covered reachable Git trees and blobs across the five original development repositories, the existing public history, its tracked alpha archive and the proposed source histories. We examined names, file types, attribution and licence markers, binary signatures, references to SDKs and firmware, and the origin of the retained non-text assets. The ROM inventory included eleven distinct OpenSP images across the history, archive and local milestone releases. Only the verified 0.4.0 ROM and its checksum are new release attachments.

No proprietary Nintendo SDK headers, objects or libraries, separate Nintendo BIOS image or recognisable commercial game assets were identified in that review. The cartridge **does contain the Nintendo logo data described below**. File inspection and repeatable builds cannot establish the rights history of every byte. We have not compared against an exhaustive corpus of third-party works or independently audited every external tool. This document records engineering evidence. It provides no legal clearance, certification or guarantee of compliance.

## Original work and attribution

- [LICENSE](../LICENSE) and [NOTICE](../NOTICE) carry the Apache 2.0 terms for OpenSP and BlockCraft SP and Alex Nicholson’s copyright and credits. The bootstrap, linker script, runtime, packaging and test tooling have origins in Botanomica Pocket D1, revision `2636df593d56b4feff23dcc4f23eb11931092653`. The [history map](History.md) distinguishes the early prototypes with their historical notices from the licensed import. [AI-assisted development](AI_DISCLOSURE.md) describes the human and software contributions.
- [Art generation](../tools/art.py) constructs face patterns, palettes and numeric tables. The retained Alpine height map and Miami Nights palette were regenerated from the [survey](../mods/alpine/survey.py) and [palette design](../mods/miami-nights/design.py) in a disposable copy. The two files matched byte for byte. The [mod sources](../mods) and [shot definitions](../cinema) are included. The 252,000-byte tick tape contains five four-byte digests for each of 12,600 simulation ticks. Cold replay regenerated those digests.
- [Game audio](Audio.md) uses register sequences in the game code. The historical trailer credit and its CC0 attribution remain in NOTICE. That third-party track is separate from the game. The Cinema release contains no film or soundtrack download. The [curated documentation images](Screenshots.md) show actual cartridge output.
- The public alpha remains in its original history, including its original archive. The current distribution excludes the private production archive, personal saves, emulator snapshots, development tool binaries and external firmware.

## Toolchain provenance

[Dependencies](Dependencies.md) records versions, licences and upstream sources. The [Makefile](../Makefile) invokes Apple Clang for freestanding ARM7TDMI C and assembly. LLD from the pinned Zig distribution uses [the project linker script](../src/cart.ld). The release map listed 16 project object files plus linker internals. The link command supplies the objects directly. Python tools prepare assets, content packs, the header and the reel. The [linker](../tools/linker.sh) and [test-core](../tools/mgba.sh) setup scripts check distribution hashes. The optional mGBA library is linked only into desktop tests. The [harness](../tests/core.h) disables external BIOS loading. On hardware, startup and interrupt dispatch use the console’s built-in services.

The original compiler and pinned tools reproduced the [reference manifest](../SHA256SUMS), including twelve packs, the reel and the complete 2,097,152-byte cartridge. This connects the inspected build to the distributed ROM. Review instructions are in [Verification](Verification.md).

## Cartridge header data

The [startup assembly](../src/boot.s) reserves space after the entry instruction. The project’s [Python packer](../tools/rom.py) writes **156 bytes at offsets 0x004 through 0x09F**. This is the standard compressed Nintendo logo field used by the original console during cartridge startup. It is present in the packer source and the distributed ROM. It is separate from game art, title graphics, a BIOS dump and the executable game code. The project does not claim ownership of the logo or grant rights to Nintendo marks or data under its software licence.

The packer identifies [GBATEK’s cartridge header description](https://doc.kodewerx.org/documents/gbatek.html#gbacartridgeheader) and the public [devkitPro gbafix reference](https://github.com/devkitPro/gba-tools/blob/054d507f90d32784274b6cf7e03f1c43d02d7a57/src/gbafix.c). The 156-byte sequence matched that reference exactly. The comparison identifies the field and its contents, without establishing a chain of title. The gbafix program is neither invoked by this build nor bundled with the game. Its own notice remains with the upstream utility.

| Inspection point | Verified value |
|---|---|
| 156-byte field SHA-256 | `08a0153cfd6b0ea54b938f7d209933fa849da0d56f5a34c481060c9ff2fad818` |
| Header title and game code | `OPENSP` and `2OSP` |
| Save detection marker | One aligned `SRAM_V113` |
| Cinema ROM SHA-256 | `2ea2a4ba66f99878ad076087b3559e65f1b505b7c4aacb0beed676fbb5d31827` |

Anyone with an attribution question can contact [the maintainer](https://github.com/aljoni) with the path, revision and specific concern. Please avoid attaching commercial ROMs, firmware dumps, personal information or confidential materials.

## Research R1

The optical laboratory shares the boot code, arithmetic helpers, project font, toolchain and header packer. It has its own [link layout](../lab/cart.ld), [target](../lab/Research.mk) and [scene definitions](../lab/scenes.json). Its header title is `BEYOND`, game code `4OBV`. The logo field matches the digest above. No SRAM, EEPROM or Flash save marker was detected. The cartridge has no persistent save function.

The published plates preserve the captured 240 × 160 PNGs. The enlargement files repeat each pixel four times in each direction. The surface descriptions, parametric mesh and environment functions are original project work. The independent references in the research report informed the mathematics. The [disclosure](AI_DISCLOSURE.md) describes AI participation. The gallery runs locally without loading external libraries. The release includes the research ROM and optical data separately from the source history.
