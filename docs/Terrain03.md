# Building a landscape in OpenSP 0.3

Alpine is a greyscale survey of two high snowy shoulders around a lake. Archipelago is a small mathematical program that forms chains of islands. Either becomes the starting terrain of a normal editable world. Each occupies one ROM pack slot. They use the same public compiler and tile generator.

## Make a map

Copy either example directory, give your pack a new dotted identifier and edit the two JSON files. Build a ROM in the project directory after the main build has produced OpenSP.gba.

    python3 -IB tools/terrain.py compile mods/alpine -o build/MyLand.ospk --force
    python3 -IB tools/modpack.py repack OpenSP.gba build/MyLand.ospk -o build/MyLand.gba --force

Repacking replaces the bank. List the other packs you want on the same command line. For a first visit use volatile exploration. Each world uses exactly one base terrain. Keep the exact pack with its save, even if you later release a replacement under the same name. The identity includes the OSPK checksum, so a description change also affects compatibility.

Use this manifest shape in manifest.json.

    {"id":"demo.lagoon","author":"Alex","name":"Lagoon",
     "version":"0.3.0","type":"terrain","api":3}

A minimal terrain.json might read

    {"description":"Crescent beach","source":"lagoon.png","seaLevel":7,
     "surface":"grass","rock":"stone","trees":65,"boundary":"ocean"}

Both JSON files accept up to 4096 bytes. Include a description of 1–31 characters in the standard pack alphabet. The source must be a regular file beside terrain.json. Use a simple filename, with a lowercase extension.

* **PNG** accepts non-interlaced greyscale, eight bits, 1–1024 pixels each side. The loader checks chunk CRCs and limits decompression. Export greyscale directly, with any alpha removed. Pixel values represent elevation codes. Colour profiles and gamma have no effect.
* **RAW** uses one unsigned byte per sample, no header or row padding. Set width and height in terrain.json, each 1–1024.
* **TERRAIN** uses the small integer expression language below. No author-supplied Python, Lua or native code runs during import. The optional survey.py in Alpine is a separate, first-party regeneration tool. It is unnecessary for compilation. Its original survey seed 58741 is independent of the pack's vegetation seed.

PNG and RAW imports are bilinearly resampled to 256 × 256 with endpoint alignment and nearest-integer rounding. Positive X runs right and positive Z runs down the source. With the default origin the central coverage is world X and Z 896 through 1151 inclusive. World coordinates remain 0–2047. Y runs from 0 through 23 with Y=0 immutable. Spawn is at X=Z=1024, feet one above the higher of the ground and any filled water surface. Choose a high, clear location and consider sightlines looking roughly along positive Z toward increasing X.

| Key | Default | Meaning |
| --- | --- | --- |
| originX, originZ | 128, 128 | Sample under spawn, 0–255 |
| boundary | ocean | Beyond the map, ocean sets height 1, clamp repeats the edge, wrap repeats the map every 256 blocks |
| scale, offset | 20, 1 | Vertical span 1–64, additive offset −64 to +64 |
| smoothing | 0 | 0–4 passes before quantisation. Centre weight 4 and each cardinal weight 1, repeated edge samples, round after division by 8 |
| terrace | 1 | Integer step 1–8, measured from the offset |
| water, seaLevel | true, 5 | Fill each column from ground +1 through seaLevel inclusive, 0–20 |
| surface, rock, soil | grass, stone, loam | Solid block names from the scripting vocabulary. Rock fills to the surface, soil covers one layer below ordinary land |
| beach | 2 | 0 disables. Otherwise cover in sand below seaLevel + beach, with beach 1 or 2 |
| snow, cliff | 19, 15 | Snow line then exposed rock line, both 0–22, with 22 disabling. Beach takes precedence |
| trees | 55 | 0–100 percent candidate probability per 8 × 8 tile, rounded up to a multiple of 1/256 |
| caves | true | Cut bounded, winding galleries beneath sufficiently high terrain |
| seed | 4217 | Unsigned 32-bit expression seed. XOR with the world seed at runtime for trees and galleries |

Heights use integer arithmetic. Starting with the smoothed input byte p, the ground is

    scaled = (p * scale + 127) // 255
    ground = clamp(offset + (scaled // terrace) * terrace, 1, 21)

Turning off water leaves the sea-level material and vegetation rules active. The ocean boundary then yields dry lowland. The world edge keeps the engine's existing impassable boundary. Wrap can create a visible cliff at the join if opposite image edges disagree. Tree centres must be well above water, below both highland lines and no higher than 16. The central nine-by-nine square excludes tree centres. Vegetation and caves use world coordinates even when height repeats. Caves intentionally retain a roof. Dig to find them.

## A small terrain language

A .terrain file may have up to 2048 ASCII bytes. It evaluates once per sample on the desktop. Here is a complete example.

    -- Raise a rocky island at the origin.
    local cone = 194 - radius(x,z) * 5
    local grit = noise(x,z,9) // 3
    return max(0,cone + grit)

Coordinates x and z each range from −128 to 127. They are always centred on image sample 128, independent of the spawn offset. Use unique lower-case names beginning with a letter, followed by letters, digits or underscore. Avoid Python keywords because the expression front end uses Python's AST parser. Use one local declaration per line and one final return. A double minus starts a comment. The expression allowlist accepts integer literals 0–65535, unary minus, parentheses, +, −, *, floor division //, abs(a), min(a,b), max(a,b), radius(x,z) and noise(x,z,period). Radius is the floored Euclidean distance. Noise bilinearly interpolates seeded lattice values from −128 to 127 with integer period 1–256. It uses explicit 32-bit mixing in tools/terrain.py. Signed 32-bit expression results are checked at each step. The final sample saturates to 0–255.

This grammar is separate from script bytecode. It accepts no imports, attribute access, indirect calls, loops or dynamic execution. The compiler walks a bounded syntax tree and evaluates a straight-line plan using only the listed operations. Limits are 29 named locals, 128 plan entries including constants, and expression depth below 16. The console never parses the expressions.

## OSHM version 1 format

OSPK envelope version 1, API 3, kind 3, frame count and width zero. Payload exactly 41,024 bytes. The 128-byte outer header and CRC follow the pack format. All numbers below are unsigned bytes except the little-endian seed.

| Payload offset | Field |
| --- | --- |
| 0–3 | ASCII OSHM |
| 4–6 | Version 1, boundary (clamp 0, wrap 1, ocean 2), sea level |
| 7–11 | Surface ID, rock ID, fill flag, tree probability, cave flag |
| 12–15 | Seed |
| 16–21 | Cliff, snow, beach, soil ID, origin X, origin Z |
| 22–23 | Zero |
| 24–55 | Description, NUL terminated and zero padded |
| 56–63 | Zero |
| 64–41023 | 256 rows of 160 bytes. Eight heights per five little-endian bytes, first height in low five bits |

Material IDs are 1–15 excluding water (5). All five-bit sample codes have defined semantics. The compiler emits 1–21 and the reader saturates every other code to the nearest endpoint. The largest legal lookup reads exactly the last byte. Pack verification checks the outer CRC and metadata. Runtime height decode makes at most two byte reads per sample with no full-field allocation.

Only a four-byte ROM pointer is added to the world generator's static state on ARM. A null pointer retains the original generator. Every 8 × 8 tile expands into the existing 768-byte workspace. The engine generates actual packed four-bit columns, adds crowns crossing tile boundaries, rebuilds the ordinary highest-occupied cache, then overlays saved edits. The highest occupied block may be water, leaves or a player-built bridge. Script height queries see that live surface. A height image alone cannot encode an arbitrary overhang. Generated galleries, trees and subsequent edits provide the volumetric geometry. None of these steps interprets an image as a rendered view.

## Measurements and checks

Run after generating build/art.inc and preparing the project toolchain. These commands use the project's headless mGBA library on Apple Silicon. Outputs are under build/landlab.

    sh tests/terrain/run.sh
    sh tests/terrain/views.sh
    TMPDIR="$PWD/build/landlab" python3 -IB tests/terrain/verify.py

The first test builds four small benchmark ROMs. Each scans all 65,536 samples from ROM with a rolling checksum checked by the host. These are mGBA cycle counts per sample including loop, ROM access and digest, with code in ROM at -O2. They exclude tile generation. Files here count sample bytes only.

| Encoding | Alpine bytes | Archipelago bytes | ARM cycles A / B | Thumb cycles A / B |
| --- | ---: | ---: | ---: | ---: |
| Unsigned byte | 65,536 | 65,536 | 58.00 / 58.00 | 39.99 / 39.99 |
| Fixed five bits | 40,960 | 40,960 | 111.00 / 111.00 | 76.50 / 76.50 |
| Four-bit delta, escape to absolute | 32,831 | 32,791 | 107.06 / 107.02 | 84.06 / 84.02 |
| One-byte runs, 1–8 heights per run | 23,218 | 26,565 | 47.98 / 50.81 | 36.70 / 39.37 |

A and B denote Alpine and Archipelago. Runs win a linear sweep on both landscapes. Chunk streaming instead asks for scattered rows, immediate access to neighbouring tree centres, and occasional reconstruction of an individual edited block. Both variable encodings need restart metadata or potentially long seeks. A deliberately alternating row can exhaust an entire slot before headers. Fixed five-bit addressing stays within 41,152 bytes including both headers for every possible image. This choice optimises bounded access. An indexed, independently encoded tile scheme could make better use of runs in a future version.

A second instrumentation ROM calls the same cache and Mode 4 renderer with seed 4217, yaw 48, pitch −21, phase 24 and a 38-block range. Its captures are raw 240 × 160 RGB in build/landlab. VBlank remains active, audio is a stub, and scripts, menus, loading artwork, page flip and saved deltas are excluded from the timed sections. The native frame is a stationary full-resolution gameplay draw. The values measure each scene once and do not predict moving-game FPS.

| Terrain | Initial 128 × 128 cache cycles | Native frame cycles | Spawn Y |
| --- | ---: | ---: | ---: |
| Stock | 55,478,182 | 8,397,417 | 12 |
| Alpine | 30,922,552 | 7,707,400 | 13 |
| Archipelago | 32,752,458 | 8,082,196 | 11 |

The native C test uses AddressSanitizer and UndefinedBehaviorSanitizer. It checked all 65,536 heights and every voxel in that footprint per pack, cache tops, sampled base regeneration, map boundaries, maximum-height saturation, spawn clearance and an edit surviving strip eviction. Alpine produced 1,365 trunk, 29,917 underground air and 38,573 water voxels. Archipelago produced 736, 9,923 and 154,241. Both passed. The importer tests passed all five PNG filters, RAW resampling, terraces, invalid expressions, malformed and truncated packs and independent compile comparisons. These checks use synthetic inputs and emulation. Physical hardware testing remains open.
