# OpenSP content packs • format 1

Mod Loader 0.1.0 implements API 1, content type 1 (palette). A pack is a self-contained little-endian byte string. The compiler, the ROM packager and the console each check the parts they consume. The console knows nothing about the JSON authoring language. A different desktop front end can target these bytes directly.

## OSPK record

| Offset, decimal | Bytes | Meaning |
|---:|---:|---|
| 0 | 4 | ASCII `OSPK`, hex 4F 53 50 4B |
| 4 | 2 | Container version, 1 |
| 6 | 2 | Header size, 128 |
| 8 | 2 | Required API, 1 |
| 10 | 2 | Content type, 1 |
| 12 | 4 | Payload bytes only, exactly 480 or 61,440 |
| 16 | 2 | Frame count, 1 or 128 |
| 18 | 2 | Colours per frame, 240 |
| 20 | 3 | Pack version in order major, minor, patch. One unsigned byte each |
| 23 | 1 | Zero |
| 24 | 32 | Unique ID |
| 56 | 32 | Display name |
| 88 | 32 | Author |
| 120 | 4 | Zero |
| 124 | 4 | CRC-32/ISO-HDLC of header bytes [0,124) immediately followed by the payload |
| 128 | 480 × frames | RGB555 rows, in increasing phase and palette index order |

All integer fields are unsigned. CRC uses reflected polynomial `0xedb88320`, initial register and final XOR `0xffffffff`. The stored CRC bytes are skipped. Python's `zlib.crc32(pack[:124] + pack[128:])` gives the stored integer for an unpadded file. The check value for ASCII `123456789` is `cbf43926`. Checksums detect damage. They provide no proof of who made a pack.

Strings contain 1–31 ASCII bytes followed by zeroes through the end of the field. The ID is at least two dot-separated segments. Each segment begins with a lowercase letter, permits lowercase letters, digits and internal hyphens, and ends with a letter or digit. IDs within one bank must be unique. Names and authors allow A–Z, a–z, digits, internal spaces, and `+ - . / ' ! #`. No surrounding spaces. Each name and author is displayed in capitals. The version string in JSON uses decimal numbers with no leading zeroes except 0 itself. Version components do not control compatibility. The container version, API and type do.

## Palette ABI

For frame f and hardware background index i, the halfword begins at `128 + 480*f + 2*(i-16)`. Use f = 0 for static content and f = phase & 127 for a cycle. Channels are red in bits 0–4, green in 5–9 and blue in 10–14. Bit 15 must be zero. Valid packs occupy **608** or **61,568** bytes, with no file trailer. The engine owns BG indices 0–15 and the sprite palette. The material and sky positions are part of API 1, described in the [authoring guide](Modding.md).

A compact independent test vector lives in [the compiler tests](../tests/mod_tool.py). Its first 24 bytes are `4f53504b 0100 8000 0100 0100 e0010000 0100 f000 ff020000`. The test assembles the rest independently of the compiler. [Native fixtures](../tests/mod_registry.c) implement a bit-at-a-time checksum to test the console parser.

## ROM bank ABI 1

The 524,288-byte image has a 256 KiB engine partition followed by a 256 KiB bank. Its fixed extent makes discovery independent of untrusted directory offsets, cartridge capacity probes or a filesystem.

| File offset | Use |
|---|---|
| 0x00000–0x3FFCF | GBA header, engine, data and padding. The linker guards this limit |
| 0x3FFD0–0x3FFDF | 16 ASCII bytes `OpenSP/ROMBANK/1` |
| 0x3FFE0–0x3FFFF | Binary SHA-256 of file bytes [0,0x3FFE0), for the desktop repacker |
| 0x40000, 0x50000, 0x60000, 0x70000 | Four slots, each 65,536 bytes. First slot maps to 0x08040000 on the GBA |

A packaged bank lists records in argument order, one per slot, followed by FF padding. Unused slots are entirely FF. The console treats an all-FF first word as absent, ignores unused padding and examines the other slots even after a rejection. A slot carries no address or instruction. A short or damaged record cannot consume the next slot. If a damaged ID appears twice, only the first fully valid occurrence claims it. Malformed records increment the on-screen skipped count. No valid records leaves Original available. The desktop inspector additionally requires tight slot order and canonical padding. It rejects duplicates when assembling a bank. Repacking replaces the entire bank and preserves the engine partition byte for byte. The engine seal guards desktop operations against accidental mismatch. The GBA checks the records independently.

Only use a complete, checksum-verified ROM. The hardware reader has a fixed mapped window and cannot measure a physically shortened file. Host truncation tests pass exact lengths to the parser. Emulator truncation tests replace missing payload bytes with erased FF. The packager also screens for accidental save-type signatures in palette data. A CRC cannot turn an arbitrary ROM into a safe base. Use a trusted build.

## Cost and extension points

[modsScan](../src/mods.c) accepts a read-only, word-aligned span with a byte count. A successful record is a borrowed pointer valid throughout the session. The registry fits four references, count, rejection count and selected index. Scanning visits at most four headers and 245,760 payload bytes. Validation checks size, version, character bounds, RGB high bits and CRC before registration. No allocation, decompression, per-pixel remapping, script or mod-supplied callback exists. Four slots deliberately trade unused flash space for a bounded map, easy replacement and fault isolation.

Future options, all outside 0.1.0:

- A desktop Lua authoring tool can emit OSPK without any console interpreter. Executable bytecode would require a separately reviewed type, verifier, restricted operations and strict instruction and memory budgets. Current parsers reject it.
- Block definitions and texture tables need new type IDs, material/atlas budgets and explicit save compatibility. Four-bit cells already use all sixteen codes including air.
- Event behaviours could use a deterministic queue, stable ordering and a bounded number of staggered updates per tick. Replay would record seed, engine and generation versions, pack IDs and hashes, then timestamped interventions.
- A future cartridge reader could supply bounded immutable views to the validator. Non-mapped storage would need stable handles and a small cached row with a defined lifetime and failure fallback. This build has no SD or special cartridge commands.
