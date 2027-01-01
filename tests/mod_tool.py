"""Offline regression checks. Run python3 -IB tests/mod_tool.py after make."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

sys.path.insert(0, str(Path("tools").resolve()))
import modpack as tool

BASE = tool.BANK
SLOT = 0x10000
MANIFEST = dict(id="iris.still-7", name="Sky #7", author="O'Neil + Co.",
                version="255.2.0", api=1, type="palette")
ROW = [31, 992, 31744, 32767] + list(range(236))


def seal(blob):
    crc = zlib.crc32(blob[:124] + blob[128:])
    return blob[:124] + struct.pack("<I", crc) + blob[128:]


def cli(*args, ok=True):
    proc = subprocess.run([sys.executable, "-IB", "tools/modpack.py", *args],
                          capture_output=True, text=True)
    if ok:
        if proc.returncode:
            raise AssertionError(proc.stderr)
    elif not proc.returncode or "modpack:" not in proc.stderr or "Traceback" in proc.stderr:
        raise AssertionError((proc.returncode, proc.stdout, proc.stderr))
    return proc.stdout


class ModTools(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.empty = Path("build/empty.gba").read_bytes()
        cls.demo = Path("build/palette.gba").read_bytes()

    def test_lens(self):
        p = tool.compile_pack("mods/afterglow")
        self.assertEqual(len(p),140)
        self.assertEqual(tool.decode(p)["type"],"lens")
        for i in range(128,140):
            with self.assertRaises(ValueError):
                tool.decode(seal(p[:i]+bytes([255])+p[i+1:]))
        for i in range(len(p)):
            with self.assertRaises(ValueError):
                tool.decode(p[:i])

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(dir="build")
        self.addCleanup(tmp.cleanup)
        self.dir = Path(tmp.name)
        self.manifest = self.dir / "manifest.json"
        self.palette = self.dir / "palette.json"
        self.manifest.write_text(json.dumps(MANIFEST))
        self.palette.write_text(json.dumps({"frames": [ROW]}))

    def compile(self, **changes):
        self.manifest.write_text(json.dumps(dict(MANIFEST, **changes)))
        return tool.compile_pack(self.dir)

    def test_portable_format_and_determinism(self):
        pack = self.compile()
        fields = b"".join(MANIFEST[k].encode().ljust(32, b"\0") for k in ("id", "name", "author"))
        prefix = bytes.fromhex("4f53504b 0100 8000 0100 0100 e0010000 0100 f000 ff020000")
        expected = seal(prefix + fields + bytes(8) + struct.pack("<240H", *ROW))
        self.assertEqual(pack, expected)
        self.assertEqual(tool.decode(pack), MANIFEST)
        self.manifest.write_text(json.dumps(MANIFEST, sort_keys=True, indent=2))
        self.assertEqual(tool.compile_pack(self.dir), pack)

    def test_source_errors(self):
        for k, bad in {
            "id": ["", "iris", "a..b", "a.b-", "a.2", "A.b", "a.b/c", "a." + "b"*30],
            "author": [" leading", "trailing ", "Zoë", "\n", None],
            "name": ["", "a"*32, "x\0z"], "api": [True, 1.0, 0, 2],
            "type": ["script", 1], "version": ["256.0.0", "0.1", "1.00.0", "1.0.0-rc1"],
            "unknown": [None],
        }.items():
            for v in bad:
                with self.subTest(k=k, v=v), self.assertRaises(ValueError):
                    self.compile(**{k: v})
        for raw in (b"{", b"\xff", b"[]", b"{}", b" "*4097,
                    b'{"api":1,' + json.dumps(MANIFEST).encode()[1:]):
            self.manifest.write_bytes(raw)
            with self.assertRaises(ValueError):
                tool.compile_pack(self.dir)
        for frames in ([], [ROW]*2, [ROW[:-1]], [ROW+[0]],
                       *([[v]+ROW[1:]] for v in (-1, 32768, True, 1.5, "31"))):
            self.palette.write_text(json.dumps({"frames": frames}))
            with self.assertRaises(ValueError):
                self.compile()

    def test_integrity_and_schema(self):
        p = self.compile()
        for bad in (p[:127], p[:-1], p+b"x", p[:56]+b"X"+p[57:], p[:-1]+b"x"):
            with self.assertRaises(ValueError):
                tool.decode(bad)
        for offset in (0, 4, 6, 8, 10, 12, 16, 18, 23, 24, 55, 87, 119, 120, 129):
            buf = bytearray(p)
            buf[offset] ^= 128
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                tool.decode(seal(bytes(buf)))

    def test_repacking_is_bounded(self):
        packs = [self.compile(id=f"iris.sky{i}") for i in range(tool.LIMIT)]
        full = tool.repackage(self.empty, packs)
        self.assertEqual(full[:BASE], self.demo[:BASE])
        self.assertEqual(full[BASE:], b"".join(p.ljust(SLOT, b"\xff") for p in packs))
        self.assertEqual(tool.repackage(full, packs[1:2]), tool.repackage(self.demo, packs[1:2]))
        for lst in (packs+[self.compile()], [packs[0]]*2, [packs[0][:-1]]):
            with self.assertRaises(ValueError):
                tool.repackage(self.empty, lst)
        for rom in (self.empty[:BASE], bytes(BASE*2), b"x"+self.demo[1:]):
            with self.assertRaises(ValueError):
                tool.repackage(rom, [])
        # A legal sequence of RGB555 words can mimic a save marker.
        fake = seal(packs[0][:128] + b"EEPROM_V" + packs[0][136:])
        with self.assertRaisesRegex(ValueError, "save signature"):
            tool.repackage(self.empty, [fake])

    def test_cli_round_trip_and_guardrails(self):
        pack = self.dir / "Miami.ospk"
        blank = self.dir / "Bare.gba"
        demo = self.dir / "Demo.gba"
        self.assertIn("61568", cli("compile", "mods/miami-nights", "-o", pack))
        self.assertIn("Miami Nights", cli("inspect", pack))
        cli("repack", "build/palette.gba", "-o", blank)
        self.assertEqual(blank.read_bytes(), self.empty)
        cli("repack", blank, pack, "-o", demo)
        self.assertEqual(demo.read_bytes(), self.demo)
        self.assertIn("Miami Nights", cli("inspect", demo))
        cli("repack", demo, "-o", demo, "--force", ok=False)
        cli("repack", blank, "-o", demo, ok=False)
        cli("repack", blank, pack, pack, "-o", demo, "--force", ok=False)
        alias = self.dir / "Link.gba"
        alias.symlink_to(demo.name)
        cli("repack", blank, "-o", alias, "--force", ok=False)
        hardlink = self.dir / "Hardlink.gba"
        os.link(demo, hardlink)
        cli("repack", demo, "-o", hardlink, "--force", ok=False)
        self.assertEqual(demo.read_bytes(), self.demo)
        demo.write_bytes(self.demo[:-1]+b"x")
        cli("inspect", demo, ok=False)
        cli("repack", blank, "-o", demo, "--force")
        self.assertEqual(demo.read_bytes(), self.empty)


if __name__ == "__main__":
    unittest.main(verbosity=2)
