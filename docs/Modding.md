# Make a first palette

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

You need Python 3.9 or newer, the included [compiler](../tools/modpack.py), two JSON files and a trusted **Scripting 0.2.0** ROM. No GBA toolchain, internet or Python packages are needed to change content. Work on your computer in a new copy of this project. All example commands run from its root. Keep your alpha and any real saves elsewhere.

![Original](../gallery/original-dusk.png) ![Miami Nights](../gallery/miami-dusk.png)

## Take Miami for a spin

Press **Start** on the title for a volatile test. Once you see the world, press **Start → Up → A** to enter Mods. Right selects Miami Nights. Press **R** for a sunset preview, then alternate Left and Right to compare the same view. **A** applies the highlighted palette and returns to camp. **B** resumes play. To change the real time of day, use the separate Time row in camp. Five steps right from the fresh starting time takes you near sunset.

| In Mods | What happens |
|---|---|
| Left / Right or Up / Down | Browse Original and all accepted packs. The fraction counts Original as the first option |
| L / R | Cycle the preview through live light, sunset, night, dawn and noon. A new sky takes about half a second at the starting view |
| A | Apply the highlighted palette for this session. On a [script page](Lua.md) toggle the script immediately. Applying Original turns the override off |
| B or Start | Discard the palette preview and return to the pause menu. Script toggles stick until changed or reset |

The strip below the view samples the actual palette. **IN USE** marks the committed choice. **PREVIEW** is temporary. **SKIPPED** counts invalid or duplicate records. The world clock stays paused. Restarting always restores Original. The materials tray uses the chosen palette at phase 24. The camera uses its own true-colour optics.

![Mods](../gallery/mods-camp.png) ![Preview](../gallery/mods-sky.png)

## Turn the lanterns pink

1. Copy the small static [starter folder](../mods/starter/manifest.json). It contains a noon palette grouped into lines of twelve values. The starter ships as authoring material. Only Miami Nights is installed in the demonstration ROM.
2. Change the ID, name and author in your copy of manifest.json. The dotted ID belongs to the pack, even when you rename it or publish a new version.
3. In palette.json find the line starting with `4442, 7610`. These are the lantern colours. Replace the six occurrences of `24575` **on that line** with `31775`, bright magenta. Leave the dark frame intact. Keep all commas and brackets.

```sh
cp -R mods/starter mods/lanterns
```

For example, your manifest could be

```json
{
  "id": "garden.pink-lights",
  "name": "Pink Lanterns",
  "author": "Alex",
  "version": "0.1.0",
  "api": 1,
  "type": "palette"
}
```

After editing the copy, compile both themes and put them into a fresh ROM.

```sh
python3 -IB tools/modpack.py compile mods/lanterns -o Lanterns.ospk
python3 -IB tools/modpack.py compile mods/miami-nights -o Miami.ospk
python3 -IB tools/modpack.py repack OpenSP.gba Lanterns.ospk Miami.ospk -o My-Valley.gba
python3 -IB tools/modpack.py inspect My-Valley.gba
```

Boot My-Valley.gba. Look for three choices including Original. Choose Pink Lanterns. The lamp tops nearest the player and the distant lights should turn pink. A static palette fixes the colours throughout the day. The moon, sun and directional shading still move.

![Two-pack menu](../gallery/tutorial-menu.png) ![Modified lanterns](../gallery/tutorial-play.png)

**Repacking sets the entire list.** Supply every pack you want to keep. The order on the command line becomes the menu order. To remove all packs, supply none.

```sh
python3 -IB tools/modpack.py repack My-Valley.gba -o Empty.gba
python3 -IB tools/modpack.py repack Empty.gba Miami.ospk -o Back-to-Miami.gba
python3 -IB tools/modpack.py inspect Miami.ospk
```

The tool refuses existing outputs unless you pass `--force` for a separate output. This packager requires the ABI 2 engine and cannot add scripting to an old ROM. It checks a loader-specific marker and engine digest. Only use ROMs you trust. Never target a cartridge or a save file with these commands. On a flash cart only the completed .gba is used.

## Paint by index

Each frame is an array of **240 decimal integers**. JSON position zero maps to hardware index 16. Pack five-bit channels as `red + 32*green + 1024*blue`. Red is 31, green 992, blue 31744 and white 32767. To convert an eight-bit channel use `(value * 31 + 127) // 255`. Bit 15 is reserved.

| JSON positions | Hardware indices | Purpose |
|---|---|---|
| — | 0–15 | Always engine controlled. Includes interface colours and the bird silhouette |
| 0–191 | 16–207 | 16 material groups, each 12 colours |
| 192–215 | 208–231 | Horizon to zenith |
| 216–223 | 232–239 | Distant ridges |
| 224–230 | 240–246 | Clouds |
| 231–239 | 247–255 | Sun and moon, halo, stars and water glints |

The groups in order are air, grass, loam, stone, sand, water, cedar, leaves, planks, brick, snow, lantern, bloom, clay, pine and basalt. Start a group at JSON position `12 * material`. Within each group 0–7 are near shades from dark to bright. Slots 8/9 and 10/11 are vertical and horizontal faces in the two haze bands. Preserve some contrast in the haze. The sky index used for glints can add reflections to water.

For a cycle, provide 128 complete frames, one per phase. Dawn is 0, noon 32, sunset 64 and midnight 96. Keep the transition from 127 to 0 smooth. See [Miami's design notes](../mods/miami-nights/Design.md) and [optional integer ramp generator](../mods/miami-nights/design.py). The compiler only reads JSON and never executes mod files. Do not run unfamiliar generators.

## If a pack is missing

- Run `inspect` on the pack, then on the repacked ROM. Check you booted the new filename.
- Use exactly six manifest keys and just `frames` in palette.json. Use UTF-8, no repeated keys, 4,096 bytes maximum for the manifest and 524,288 for palette.json. Booleans, decimal fractions and numeric strings are invalid colours.
- Use 1–31 characters for each label and ID. Keep punctuation simple. IDs need at least two lowercase segments. See [wire rules](PackFormat.md) for the full alphabet.
- Each ROM has four slots. Duplicate IDs are refused during packaging. If a damaged image reaches the console, the first valid copy wins. Build a fresh image from the trusted original if an integrity check fails.
