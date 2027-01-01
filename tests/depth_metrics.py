"""Numerical differences between unmodified LCD captures, in 5-bit code units."""
from pathlib import Path
import re
import sys

report = Path(sys.argv[1]).read_text()
names = set(re.findall(r"^capture plates/([^ ]+)", report, re.M))


def frame(name):
    assert name in names
    raw = Path(f'build/plates/{name}.rgb').read_bytes()
    assert len(raw) == 240 * 160 * 3
    return bytes(v >> 3 for v in raw)


def delta(a, b, clean=False):
    p, q = frame(a), frame(b)
    diffs = []
    for y in range(160):
        if clean and 143 <= y <= 156:  # Ignore the progress sprite.
            continue
        for j in range(y * 720, (y + 1) * 720, 3):
            diffs.append(sum(abs(p[k] - q[k]) for k in (j, j+1, j+2)))
    e = sum(diffs) / (3 * len(diffs))
    print(f'{a} -> {b}, changed {len(diffs)-diffs.count(0)} of {len(diffs)} pixels, mean absolute channel difference {e:.5f}')
    return e


for left, right in [('colour', 'smooth'), ('colour', 'glow'), ('colour', 'fine'),
                    ('fine', 'focus'), ('range', 'forward'), ('range', 'inverse')]:
    assert delta(left, right) > 0

print("Refinement compared to completed plate, excluding progress rows 143..156")
for preset, rows in [('fine', 48), ('plus', 76)]:
    if preset not in names:
        continue
    first = preset + '-first'
    mid = preset + '-half'
    before = delta(first, preset, True)
    after = delta(mid, preset, True)
    assert after < before
    # Fully accumulated upper strips must remain immutable through completion.
    assert frame(mid)[:rows*720] == frame(preset)[:rows*720]
    print(f'PASS first {rows} rows of {mid} already final')
