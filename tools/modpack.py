#!/usr/bin/env python3
"""OpenSP World & Optics 0.3.0. Offline compiler, inspector and ROM packager."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import zlib
sys.path.insert(0, str(Path(__file__).resolve().parent))
if __name__ == '__main__':
    sys.modules['modpack'] = sys.modules[__name__]

BANK, SLOT, LIMIT = 393216, 65536, 10
SIZE = BANK + LIMIT * SLOT
HEADER = struct.Struct("<4sHHHHIHHBBB1x32s32s32s4xI")
ABI = b"OpenSP/ROMBANK/3"
SEGMENT = r"[a-z](?:[a-z0-9-]*[a-z0-9])?"
IDENT = re.compile(SEGMENT + r"(?:\." + SEGMENT + r")+")
LABEL = re.compile(r"[a-zA-Z0-9 +./'!#-]+")
VERSION = re.compile(r"(?:0|[1-9][0-9]{0,2})(?:\.(?:0|[1-9][0-9]{0,2})){2}")
FIELDS = {"id", "name", "author", "version", "api", "type"}


def require(test, message):
    if not test:
        raise ValueError(message)


def read(file, cap):
    with Path(file).open("rb") as src:
        data = src.read(cap + 1)
    require(len(data) <= cap, f"{file} exceeds {cap} bytes")
    return data


def unique(pairs):
    obj = {}
    for k, v in pairs:
        require(k not in obj, f"duplicate JSON key {k!r}")
        obj[k] = v
    return obj


def source(file, cap):
    try:
        obj = json.loads(read(file, cap).decode("utf-8"), object_pairs_hook=unique)
    except (ValueError, RecursionError) as e:
        raise ValueError(f"{file}: {e}") from None
    require(type(obj) is dict, f"{file} must contain an object")
    return obj


def check(m):
    require(m.keys() == FIELDS, f"manifest keys must be {', '.join(sorted(FIELDS))}")
    for key in ("id", "name", "author"):
        s = m[key]
        require(type(s) is str and 1 <= len(s) <= 31 and s.strip() == s and
                (IDENT if key == "id" else LABEL).fullmatch(s),
                f"invalid {key}, check the ASCII alphabet, spacing and 31-character limit")
    require(type(m["api"]) is int and m["api"] == 1, "expected integer api 1")
    require(m["type"] == "palette", "only palette packs are supported")
    v = m["version"]
    require(type(v) is str and VERSION.fullmatch(v), "use a numeric version like 0.1.0")
    parts = tuple(map(int, v.split(".")))
    require(max(parts) <= 255, "version components may not exceed 255")
    return parts


def checksum(data):
    return zlib.crc32(data[128:], zlib.crc32(data[:124]))


LENS = (("quality",0,5), ("focal",100,240), ("focus",2,30), ("aperture",0,4),
        ("exposure",-3,3), ("phase",0,127), ("plate",0,9), ("finish",0,3))


def lens(m, settings):
    require(type(m.get("api")) is int and m["api"]==4 and m.get("type")=="lens",
            "expected lens API 4")
    version = check(dict(m,api=1,type="palette"))
    require(settings.keys()=={k for k,a,b in LENS}, "expected all eight lens fields")
    for k,a,b in LENS:
        require(type(settings[k]) is int and a<=settings[k]<=b, f"{k} outside {a}..{b}")
    raw = bytes(settings[k]-min(0,a) for k,a,b in LENS)
    labels = [m[k].encode("ascii") for k in ("id","name","author")]
    pack = bytearray(HEADER.pack(b"OSPK",1,128,4,4,12,0,0,*version,*labels,0)+b"OSL1"+raw)
    struct.pack_into("<I",pack,124,checksum(pack))
    return bytes(pack)


def compile_pack(directory):
    folder = Path(directory)
    m = source(folder / "manifest.json", 4096)
    if m.get("type")=="lens":
        return lens(m,source(folder/"lens.json",4096))
    version = check(m)
    pal = source(folder / "palette.json", 524288)
    require(pal.keys() == {"frames"}, "palette.json needs exactly the frames key")
    rows = pal["frames"]
    require(type(rows) is list and len(rows) in (1, 128), "provide 1 or 128 frames")
    payload = bytearray()
    for i, row in enumerate(rows):
        require(type(row) is list and len(row) == 240, f"frame {i} needs 240 colours")
        for j, c in enumerate(row):
            if type(c) is not int or not 0 <= c <= 32767:
                raise ValueError(f"frame {i}, index {16+j}: expected an RGB555 integer 0..32767")
        payload.extend(struct.pack("<240H", *row))
    strings = [m[k].encode("ascii") for k in ("id", "name", "author")]
    head = HEADER.pack(b"OSPK", 1, 128, 1, 1, len(payload), len(rows), 240,
                       *version, *strings, 0)
    data = bytearray(head) + payload
    struct.pack_into("<I", data, 124, checksum(data))
    return bytes(data)


def decode(data):
    require(len(data) >= 128, "short pack header")
    magic, fmt, size, api, kind, length, frames, width, *rest = HEADER.unpack_from(data)
    if kind == 4:
        require(len(data)==140,"lens length")
        m = dict(zip(("id","name","author"),(s.rstrip(b"\0").decode("ascii") for s in rest[3:6])))
        m.update(api=api,type="lens",version=".".join(map(str,rest[:3])))
        settings = {k:v+min(0,a) for (k,a,b),v in zip(LENS,data[132:])}
        require(lens(m,settings)==data,"invalid preset")
        return m
    if kind == 3:
        import terrain
        return terrain.verify(data)
    if kind == 2:
        import bytecode
        return bytecode.verify(data)
    require((magic, fmt, size, api, kind) == (b"OSPK", 1, 128, 1, 1), "incompatible pack header")
    require(not data[23] and data[120:124] == bytes(4), "reserved field is nonzero")
    require(frames in (1, 128) and width == 240 and length == frames * 480 and
            len(data) == 128 + length, "invalid payload size or frame count")
    require(checksum(data) == rest[-1], "pack CRC mismatch")
    require(max(data[129::2]) < 128, "colour exceeds RGB555")
    m = dict(api=api, type="palette", version=".".join(map(str, rest[:3])))
    for key, buf in zip(("id", "name", "author"), rest[3:6]):
        m[key] = buf.rstrip(b"\0").decode("ascii")
    check(m)
    return m


def engine(rom):
    require(len(rom) == SIZE and rom[BANK-48:BANK-32] == ABI,
            "expected a 1 MiB OpenSP World & Optics ROM, bank ABI 3")
    require(hashlib.sha256(rom[:BANK-32]).digest() == rom[BANK-32:BANK],
            "engine checksum mismatch")
    return rom[:BANK]


def repackage(rom, packs):
    require(len(packs) <= LIMIT, "at most ten packs")
    data = bytearray(engine(rom))
    used = set()
    metadata = [decode(p) for p in packs]
    require(sum(m["type"]=="script" for m in metadata) <= 8, "at most eight scripts")
    palettes = {m["id"] for m in metadata if m["type"] == "palette"}
    for p, m in zip(packs, metadata):
        key = m["id"]
        for dep in m.get("requires", []):
            require(dep in palettes, f"{key} missing palette dependency {dep}")
        require(key not in used, f"duplicate pack id {key}")
        used.add(key)
        data.extend(p.ljust(SLOT, b"\xff"))
    data.extend(b"\xff" * (SIZE - len(data)))
    # Some cartridge tools infer the save type by scanning the whole ROM.
    require(data.count(b"SRAM_V") == 1 and data.count(b"SRAM_F_V") == 0 and
            not any(s in data for s in (b"FLASH_V", b"FLASH512_V", b"FLASH1M_V", b"EEPROM_V")),
            "accidental cartridge save signature in bank, adjust the palette")
    return bytes(data)


def write(path, data, inputs, force, extension):
    dst = Path(path)
    require(dst.suffix.lower() == extension, f"output should end in {extension}")
    require(not dst.is_symlink() and all(
        dst.resolve() != Path(p).resolve() and not (dst.exists() and dst.samefile(p))
        for p in inputs),
            "use a separate output path")
    require(force or not dst.exists(), f"{dst} exists, choose a new name or specify --force")
    temp = None
    try:
        with tempfile.NamedTemporaryFile(dir=dst.parent, delete=False) as f:
            temp = Path(f.name)
            f.write(data)
        if force:
            os.replace(temp, dst)
        else:
            os.link(temp, dst)
    finally:
        if temp is not None and temp.exists():
            temp.unlink()


def describe(p):
    m = decode(p)
    if m["type"] in ("lens","terrain"):
        print(f"{m['id']}  {m['name']} by {m['author']}  v{m['version']}  {m['type']}  {len(p)} bytes")
        return
    if m["type"] == "script":
        import bytecode
        print(bytecode.describe(p))
        return
    print(f"{m['id']}  {m['name']} by {m['author']}  v{m['version']}  API 1 palette  "
          f"{p[16]} frame(s), {len(p)-128} payload + 128 header = {len(p)} bytes")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest="action", required=True)
    c = sub.add_parser("compile", help="compile manifest.json and palette.json or lens.json")
    c.add_argument("folder")
    r = sub.add_parser("repack", help="replace the whole bank in a new ROM, in argument order")
    r.add_argument("rom")
    r.add_argument("packs", nargs="*", metavar="PACK")
    for cmd in (c, r):
        cmd.add_argument("-o", "--output", required=True)
        cmd.add_argument("--force", action="store_true", help="replace an existing output")
    sub.add_parser("inspect", help="check a pack or loader ROM").add_argument("file")
    args = cli.parse_args()
    if args.action == "compile":
        data = compile_pack(args.folder)
        describe(data)
        write(args.output, data, [], args.force, ".ospk")
    elif args.action == "repack":
        require(len(args.packs) <= LIMIT, "at most ten packs")
        packs = [read(f, SLOT) for f in args.packs]
        data = repackage(read(args.rom, SIZE), packs)
        for p in packs:
            describe(p)
        write(args.output, data, [args.rom] + args.packs, args.force, ".gba")
        print(f"{len(packs)}/{LIMIT} slots, {sum(map(len,packs))} bytes used in bank, "
              f"{len(data)} ROM bytes")
    else:
        data = read(args.file, SIZE)
        if len(data) <= SLOT:
            describe(data)
            return
        engine(data)
        packs = []
        for i in range(LIMIT):
            start = BANK + i*SLOT
            slot = data[start:start+SLOT]
            print(f"Slot {i+1}", end="  ")
            if slot[:4] == b"\xff"*4:
                print("empty")
            else:
                p = slot[:128+int.from_bytes(slot[12:16],"little")]
                describe(p)
                packs.append(p)
        require(repackage(data, packs) == data, "unexpected bank padding, gaps or order")
        return
    print(hashlib.sha256(data).hexdigest(), args.output)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError) as e:
        sys.exit(f"modpack: {e}")
