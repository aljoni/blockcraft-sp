# Miami Nights

Try the bridge at dusk. The last strip of sunlight on the river is gold, the sky turns hot pink and the lanterns stay cold cyan. At noon the same lamps sit against apricot planks and mint grass.

The private *Palette Crimes* Miami preset mapped brightness onto five colours. Its violet `#150D39`, purple `#7327BE`, pink `#FF51AC`, cyan `#29EDEE` and warm white `#FFFADE` inspired the dusk and night studies here. A single brightness ramp made it hard to tell materials apart. This design assigns the colours to different roles, so water stays blue beside a pink bank and the lamp retains a dark frame.

## Change the light

The pack needs only `manifest.json` and `palette.json`. An optional authoring tool lives beside them. From this directory, run `python3 -IB design.py` to replace `palette.json` from the studies. The script uses the Python standard library and integer arithmetic. It has no dependency on game source, the private preset, or a conversion library. The pack compiler never needs to run the script.

For a first variation, change the second colour of the NOON study to make sunlit grass a different hue. The generator interpolates between studies at 128 times of day and writes one row of 240 colours for each. Dawn falls at phase 0, noon at 32, sunset at 64 and midnight at 96. Phase 128 wraps to dawn. The night holds still for a while. Several phases deliberately share a row.

Each material gets eight close shades and two pairs for increasing haze. The first sixteen materials occupy the first 192 values in a row. Sky, ridges, clouds and the solar or lunar disc fill the remaining 48. Index 16 in the game is position zero in this file. RGB channels in the studies are in ordinary red, green, blue hex order. The generator rounds each to five bits and packs red into the least significant bits.
