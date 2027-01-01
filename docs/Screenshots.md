# Reproducing the pictures

[Return to the button recipes](../README.md#reproduce-it-yourself) · [ROM download](https://github.com/aljoni/blockcraft-sp/releases/download/cinema-0.4.0/OpenSP-Cinema-0.4.0.gba) · [Hardware checklist](Hardware04.md)

The two bridge views use one camera and one simulation state. The scene contains 354 edits. The frame number is zero-based and the simulation has completed tick 9391. The left view uses the ordinary motion renderer at the directed pose. The right view traces 4,915,200 primary samples while the world is stopped. Handing control back to the player places you at the simulated player position, which can differ from the shot camera.

| Gameplay | Experimental+ |
|:---:|:---:|
| ![The bridge in the moving renderer](assets/bridge-play.png) | ![The same geometry after a 128-sample exposure](assets/bridge-photo.png) |

| Original capture | Cinema frame | Preset | World | RGB |
|---|---:|---|---|---|
| [Empty river](assets/dawn.png) | 00000 | Film | `6711E9FB` | `9D524800` |
| [Pilings](assets/underwater.png) | 02520 | Film | `19FBC9BB` | `51FB2FFB` |
| [Construction](assets/hamlet.png) | 05930 | Film | `54C5600C` | `4A93ADBC` |
| [Lanterns](assets/bridge-play.png) | 09390 | Gameplay | `678B3E83` | `58EAE9D4` |
| Quick comparison | 09390 | Film | `678B3E83` | `9F7BB44B` |
| [First Sun](assets/bridge-photo.png) | 09390 | EXPERIMENT+ | `678B3E83` | `A3DEC399` |
| [Aerial reveal](assets/valley.png) | 10890 | Film | `F2616834` | `CF180EC4` |

The six Cinema PNGs are existing, lossless mGBA captures checked against the release cartridge, capture records and raw bytes. The separate [lookout](assets/lookout.png) comes from the earlier free-play gallery. It illustrates the HUD and has no Cinema receipt. All seven are 240 × 160. No upscaling, enhancement, scene rendering or colour grading was performed on the desktop. Browser scaling may soften the images. Open the original PNG to inspect individual pixels.

## Verification layers

- **Cartridge**. Select on the finished picture shows a [32-bit world code and a pixel code](Replay04.md). A matching stored pixel code yields MATCH. A missing stored comparison yields NO PRINT. The code still appears. DIFF indicates a discrepancy. Record the ROM hash, frame, preset, world and RGB codes.
- **Raw bytes**. [Receipt pairs](assets/receipts.json) give the SHA-256 of the canonical state first and the uncompressed framebuffer second, keyed by PNG stem. The native image has 38,400 little-endian RGB555 words, red in bits 0–4. [The exporter](../tools/rgb555.py) expands each five-bit channel with `(v << 3) | (v >> 2)`. PNG compression and file headers are outside the raw checksum.
- **Documentation**. Check the committed files with `(cd docs/assets && shasum -a 256 -c SHA256SUMS)`. These are hashes of the actual PNG files.

## Optional controller tests

In a development checkout on an Apple silicon Mac, [prepare mGBA](Verification.md), put the unmodified download in the root and run the following commands separately. The second adds the long exposure and repeats the short checks. Neither job runs automatically on GitHub.

```sh
python3 -IB tests/showcase04.py OpenSP-Cinema-0.4.0.gba
python3 -IB tests/showcase04.py OpenSP-Cinema-0.4.0.gba --include-plus
```

The test starts a fresh emulated machine per recipe, sends the documented keys, extracts the native buffer, checks both receipt codes and compares the six available pictures against their original state, pixel hashes and decoded PNG scanlines. At 09390 it also compares the complete serialized state across renderers. The test opens the receipt, enters the world, verifies the save lock and checks that the synthetic 32 KiB SRAM remains unchanged. Temporary files stay in the build folder. There is no movie encoding.

The optional [Frost tutorial test](../tests/tutorial04.py) reads the reviewed README blocks directly and checks repackaging. Use `python3 -IB tests/tutorial04.py OpenSP-Cinema-0.4.0.gba --mgba` to play the mod with button inputs as well. The test checks the active page for visible grass pixels, all twelve grass colours, both edits and the unchanged synthetic save.
