"""Optional studio tool for Miami Nights. Requires Python 3.9+ only.

Edit the light studies below and run this file to regenerate palette.json.
The mod compiler reads the JSON only. No part of this program runs on a GBA.
"""
import json
from pathlib import Path


def colours(row):
    return [tuple(bytes.fromhex(c)) for c in row.split()]


def blend(a, b, k, n):
    """k/n of the way from a to b. All arithmetic is integer."""
    return tuple((u * (n - k) + v * k + n // 2) // n for u, v in zip(a, b))


def ramp(paints, count):
    result = []
    for i in range(count - 1):
        j, r = divmod(i * (len(paints) - 1), count - 1)
        result.append(blend(paints[j], paints[j + 1], r, count - 1))
    return result + [paints[-1]]


def pack(c):
    return sum(((v * 31 + 127) // 255) << (5 * i) for i, v in enumerate(c))


# The first sixteen entries in each study describe these materials in key light.
# Air / Grass / Loam / Stone / Sand / Water / Cedar / Leaves
# Planks / Brick / Snow / Lantern / Bloom / Clay / Pine / Basalt
# Last ten entries are deep shadow, reflected light, horizon, low sky, mid sky,
# zenith, ridge, cloud, halo and sun (or moon).
MIDNIGHT = """
442a86 6160ae 784690 676cab 9f83cb 236ba2 6d448e 4152a1
9963ac 91408b b9b9ec 29edee ff51ac 853988 33418b 494176
100932 352065 9650a7 543489 282064 170e3d 2e1d66 6766b9 6cd8ee e5ffff
"""
AURORA = """
5434a7 c78ecc b95b9b a37ace ffc4c4 338bba 9b5d9b 7085bc
eb87aa de527f ffdce1 29edee f995ad c04c87 535da5 785298
20124b 64288c ffaba9 fb61af aa4cb7 5741ac 723a9f ffd7dc ffd5a9 fffde3
"""
MORNING = """
6576ca 95e2b5 cd8599 b9b3ef ffdfbb 25c3d3 b47e93 61c8b1
ffc292 fe7e87 fff1fb 29edee ff4a9a e07396 3b90ac 8083b4
291952 674496 fff1c9 ffbbce b29fe0 6baad8 786cb3 ffe8f8 ffd9cd fffde9
"""
NOON = """
6180c5 85dfad ce8c9f a7bcea ffe9b2 1abdd7 af8097 44c9ae
ffc082 f47693 f8fff6 29edee ff4298 e56d95 338ca7 707ab6
261955 564596 fff2cc ffc6e5 b0bff0 57b4ec 6c6cb5 fff2fa ffe5ba fffff3
"""
GOLD = """
6437b5 e2aeaa d5708e d388bc ffd195 1cb1d0 bf5e82 958fb0
ffa671 f44f7b ffe6d3 29edee ff56aa f26381 6166b3 8757a5
251046 772c9e ffc481 ff7f94 ff51ac 7327be 80449a ffb3cf ffc573 fffade
"""
SUNSET = """
7327be e483a9 cb4f88 b572c8 ffb1a6 2c90c2 b34881 9774bd
f48984 e9417e ffcede 29edee ff51ac dd4278 5b52ad 74449e
150d39 662397 ffa677 ff51ac bf32bc 5421a1 65268e ff96da ffc34e fffade
"""
NEON = """
5a26ac 9a63c8 98388e 8b57c6 f177be 247fb7 8b3a8b 6757be
d751a2 ca218c d7a9fb 29edee ff51ac a33393 4c44a4 573286
150d39 501575 ff51ac b837bc 7327be 321778 491482 d75ae8 fc76c6 fffade
"""

# The 128th phase wraps back to 0. Compress twilight, stretch the blue hour.
STUDIES = [(0, AURORA), (12, MORNING), (32, NOON), (44, MORNING),
           (56, GOLD), (64, SUNSET), (70, NEON), (83, MIDNIGHT),
           (109, MIDNIGHT), (120, NEON), (128, AURORA)]


def swatches(t):
    for (start, a), (end, b) in zip(STUDIES, STUDIES[1:]):
        if start <= t < end:
            return [blend(c, d, t - start, end - start)
                    for c, d in zip(colours(a), colours(b))]
    raise ValueError(t)


def palette(t):
    study = swatches(t)
    shade, fill, horizon, low, mid, sky, ridge, cloud, halo, sun = study[16:]
    fog = blend(horizon, mid, 1, 3)
    row = []
    for m, lit in enumerate(study[:16]):
        if m == 11:
            # A dark metal cage around the bright turquoise core.
            row += colours("100d37 143464 166487 139dbb 02cddd 29edee 70fff4 b3ffff "
                           "19cbdf 68fcff 58dbef 89fffa")
            continue

        reflected = blend(fill, lit, 1, 4)
        if m == 5:
            # A cool current, with bright pinpricks in the seventh shade.
            reflected = blend(colours("241462")[0], lit, 2, 5)
            glint = blend(lit, colours("5effff")[0], 3, 4)
        else:
            glint = blend(lit, sun, 1, 3)
        shades = ramp([shade, reflected, lit], 7) + [glint]
        row += shades
        # Fog values are paired. The renderer uses the first on upright faces
        # and the second on upper faces for each of two distance bands.
        for amount in (26, 52):
            row += [blend(shades[j], fog, amount, 100) for j in (3, 5)]

    row += ramp([horizon, low, mid, sky], 24)
    row += ramp([blend(fog, ridge, 1, 6), ridge], 8)
    row += ramp([blend(sky, cloud, 2, 5), cloud], 7)
    row += ramp([blend(low, halo, 1, 6), halo, sun], 9)
    assert len(row) == 240
    return [pack(c) for c in row]


if __name__ == "__main__":
    rows = ",\n".join("    " + json.dumps(palette(t)) for t in range(128))
    data = '{\n  "frames": [\n' + rows + '\n  ]\n}\n'
    Path(__file__).with_name("palette.json").write_bytes(data.encode("ascii"))
