# A valley in 209 KiB

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

On seed 4217, the camera opens above a river. Walk down from **(1024,12,1024)** to the deck at X=1030, Z=1030–1050. There is a two-block gap between the water and the central span. Follow the far bank to the west for the hillside gallery near X=1018. The snowy ridge above it is part of the editable world.

## What exists

* 2,048 × 2,048 × 24 addresses, or 100,663,296 voxel positions, including air. The floor at Y=0 is permanent. The coastal boundary stops player travel. Outside that boundary the renderer sees a short continuation of the sea.
* Each 8 × 8 × 24 chunk has 1,536 four-bit cells. Any of 16 material values can occupy each cell, including air, water, lamps and foliage. A chunk takes 768 bytes.
* Only 16 × 16 of the 65,536 chunks reside in the cache at once. At that density a full uncompressed world would take 48 MiB. The active region takes 192 KiB.
* A byte per column records the index of the highest occupied cell. This lets a renderer skip empty sky while keeping caves, the undersides of trees, and construction above open space. Removing the uppermost block scans down at most twelve packed bytes to restore the index.
* Everything in the terrain is reproducible from a seed, position and generator version, with edits overlaid. The distant painted horizon belongs to the sky renderer and is scenery. The visible range is considerably shorter than the map.

### Memory budget from source

| Storage | Bytes |
| --- | ---: |
| 128 × 128 × 12 packed bytes | 196,608 |
| 128 × 128 top indices | 16,384 |
| Temporary 8 × 8 chunk | 768 |
| Seed, two coordinates, strip position and two axis directions | 24 |
| **Total static world state** | **213,784** |

Those are object sizes, excluding any linker alignment, stack, gameplay, save, audio and graphics allocations. No heap, IWRAM data allocation, card reads or map asset files are required by the generator. Its largest temporary is the reusable chunk. Code runs from Game Pak ROM. The complete program's linker map and emulator stack marks are the appropriate measures of total fit.

## Generating one chunk

1. Hash absolute lattice coordinates and the seed with 32-bit unsigned arithmetic. Three aligned scales at 32, 16 and 8 blocks describe the highlands. The coarser fields are sampled at the four chunk corners. Bilinear interpolation gives the 64 elevations with Q8 precision. Coherent 64-block fields also bias clay deposits and tree density.
2. Vary channel position and width using one-dimensional noise. Incise banks, expose sand, then fill low areas to Y=5 with water. Rivers recur on a 128-block spacing along Z. The repeated structure is visible on long walks. These are shaped channels with static voxel water. There is no watershed, erosion or fluid solver.
3. Layer stone, occasional cobble inclusions, clay, soil and surface cover. Lower slopes carry grass, high faces expose stone and the upper peaks have snow. Cut meandering galleries through individual layers. The two families of tunnels have different floor-height functions. Some reach the surface and others require digging. No connectivity guarantee is made.
4. Reconstruct nearby tree centres from neighbouring grid cells. Evaluate the root location with the same interpolation used by its owning chunk. Clip the crown into the current tile. This small repeated calculation allows an isolated chunk to recover even a canopy crossing its boundary. Evergreen and broadleaf forms use different profiles. Low banks have patches of scrub.
5. The opening composition has deliberate landmarks. The river straightens under a footbridge. Its deck, log supports and four lamps are created in world space. The terrace, two ridges, nearby gallery and several tree positions also have local artistic constraints. Seeds vary their surroundings. The opening is partly designed, and all of these structures can be edited.
6. Copy the packed columns into the ring, calculate the highest occupied layer, then ask the game to apply its stored modifications to this chunk. During an edit, `worldBase` can regenerate a single unmodified tile in the shared scratch area. Restoring a material to that baseline refunds the delta.

The compiler target uses two's-complement integers and arithmetic right shifts. Hash wrap is unsigned. Changes to these rules or the generator require explicit save compatibility review, since a delta can acquire a different meaning on a different baseline.

## Streaming

`worldInit` builds all 256 tiles synchronously with progress callbacks every 16. During ordinary walking, `worldStream` starts advancing one 8-block strip when the player moves more than five blocks from the ring centre. The incoming strip aliases the departing edge of the old window. Its tiles are normally generated one at a time. A completed strip moves the logical centre by eight. The longer axis wins for diagonal travel.

A sudden reversal can bring the player closer to the partly overwritten side. Extra work is then done before returning to keep **at least 50 integer cells** on every side, including diagonal corners. This is a safety envelope for the renderer. It does not promise 50 blocks of Euclidean viewing distance in the game. A sharp change can therefore make an individual call slower. For explicit relocation to another region, use `worldInit`.

Call `worldStream` after movement, before the next view. `worldGet` and `worldPut` access resident cells only and use modulo-128 addresses without checking cache tags. They are intentionally local. Use `worldBase` for an unmodified sample elsewhere. Overlay callbacks can safely set cells of the newly loaded tile. Editing another region through a stale modulo address would alter the wrong tile.

## Tests

`tests/world.c` is a host-only fixture. It exercises eight seeds, top indices after edits, spawn clearance, the underpass, underground air, map corners, material bounds and restoring saved modifications across eviction. It pins the complete spawn-window FNV-1a digest for seed 4217 to `ff41b24f`. This is a regression fingerprint.

A separate check assembles a 256 × 256 reference region from four independently centred loads. At each step of a 624-position trajectory, including axis changes, diagonals and abrupt reversals, the test compares every packed column in a 101 × 101 square against this reference. The resulting 152,770,176 voxel comparisons represent repeated checks over the same terrain. This is a streaming equivalence test. The reference deliberately shares the same generator. Its additional 768 KiB buffer exists only in the desktop fixture.

A standalone run from the repository root uses the existing local toolchain.

```sh
mkdir -p build
clang -std=c11 -Isrc -Wall -Wextra -Werror -O1 -fsanitize=undefined,bounds -fno-sanitize-recover=all tests/world.c src/world.c -o build/world-check
build/world-check
```
