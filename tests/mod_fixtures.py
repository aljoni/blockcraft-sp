"""Prepare disposable ROMs with unmodified engine halves, including invalid banks."""
import json
from pathlib import Path
import struct
import sys
import zlib

sys.path.insert(0, str(Path("tools").resolve()))
import modpack as tool

out = Path("build")
base = (out / "empty.gba").read_bytes()
demo = (out / "Miami-Nights.ospk").read_bytes()
day = json.loads(Path("mods/miami-nights/palette.json").read_text())["frames"]
source = out / "fixture"
source.mkdir(exist_ok=True)


def make(n, frames):
    m = dict(id=f"test.studio-{n}", name=f"Studio #{n}", author="Guest + Crew",
             version="255.255.255", type="palette", api=1)
    (source / "manifest.json").write_text(json.dumps(m))
    (source / "palette.json").write_text(json.dumps(dict(frames=frames)))
    return tool.compile_pack(source)


def edit(p, offset, value):
    b = bytearray(p)
    b[offset] = value
    struct.pack_into("<I", b, 124, zlib.crc32(b[:124]+b[128:]))
    return bytes(b)


def fault(name, slots):
    data = base[:tool.BANK] + b"".join(p.ljust(tool.SLOT, b"\xff") for p in slots)
    data = data.ljust(len(base),b"\xff")
    assert len(data) == len(base)
    (out / (name+".gba")).write_bytes(data)


static = make(1, [[0]*240])  # deliberately black everything except protected UI
(out / "two.gba").write_bytes(tool.repackage(base, [static, demo]))
full = [demo] + [make(i, day[i:]+day[:i]) for i in range(1, 4)]
(out / "full.gba").write_bytes(tool.repackage(base, full))
fault("damaged", [edit(demo, 0, 0), edit(demo, 8, 2), demo[:-30], edit(demo, 129, 255)])
fault("mixed", [demo, demo, edit(demo, 4, 2), static])
