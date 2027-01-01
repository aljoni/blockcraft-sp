"""Verify local evidence, documentation and ROMs before exporting. Python 3.9+."""
from html.parser import HTMLParser
from pathlib import Path
import hashlib
import re
import struct
import sys
import zlib

sys.path.insert(0, str(Path("tools").resolve()))
import modpack

if not __debug__:
    sys.exit("validation requires assertions")


def link(path, ref):
    if not ref.startswith(("https://", "http://")):
        assert (path.parent/ref.split("#")[0]).is_file(), (path, ref)


class Links(HTMLParser):
    def handle_starttag(self, tag, attrs):
        for key, value in attrs:
            if key in ("href", "src"):
                link(html, value)


for md in [Path("README.md"), *Path("reports").rglob("*.md"),
           *Path("docs").glob("*.md"), *Path("mods").rglob("*.md")]:
    prose = re.sub(r"\x60[^\x60\n]*\x60", "", md.read_text())
    for ref in re.findall(r"\]\(([^)]+)\)", prose):
        link(md, ref)
for html in Path("gallery").glob("*.html"):
    Links().feed(html.read_text())


def pixels(p):
    b = p.read_bytes()
    assert b[:8] == b"\x89PNG\r\n\x1a\n"
    assert struct.unpack(">II", b[16:24]) == (240, 160)
    n = struct.unpack(">I", b[33:37])[0]
    assert b[37:41] == b"IDAT"
    raw = zlib.decompress(b[41:41+n])
    assert len(raw) == 160*721 and max(raw[::721]) == 0
    return b"".join(raw[i+1:i+721] for i in range(0,len(raw),721))


frames = {p.stem: pixels(p) for p in Path("gallery").glob("*.png")}
scenes = re.findall(r'data-scene="([a-z]+)"', Path("gallery/index.html").read_text())
assert len(scenes) == 7
for key in scenes:
    a, b = (frames[s+"-"+key] for s in ("original", "miami"))
    changed = sum(a[i:i+3] != b[i:i+3] for i in range(0,len(a),3))
    assert changed == (0 if key == "photo" else 37538), (key, changed)
print(len(frames), "native images, seven paired scenes and local links checked")
rom = Path("OpenSP.gba").read_bytes()
empty = Path("build/empty.gba").read_bytes()
pack = Path("build/Miami-Nights.ospk").read_bytes()
assert pack == modpack.compile_pack("mods/miami-nights")
scripts = [Path("build/"+name+".ospk").read_bytes() for name in ("Pulse","Signal","Living-Lights","Architect","Terraform","Tides")]
import terrain
lands=[Path("build/"+k+".ospk").read_bytes() for k in ("Alpine","Archipelago")]
assert lands==[terrain.compile_pack("mods/"+k) for k in ("alpine","archipelago")]
lens=Path("build/Afterglow.ospk").read_bytes()
assert lens==modpack.compile_pack("mods/afterglow")
assert modpack.repackage(rom, []) == empty and modpack.repackage(empty, [pack]+scripts+lands+[lens]) == rom
import ospc
assert [ospc.compile_mod("mods/"+name) for name in ("pulse","signal","living-lights","architect","terraform","tides")] == scripts
shots = {p.stem: pixels(p) for p in Path("gallery/script").glob("*.png")}
assert len(shots)==9 and shots["pulse-on"] != shots["pulse-off"]
for a,b in (("bridge","pink"), ("base","lit")):
    magenta = bytes((255,0,255))
    pink = sum(shots[b][i:i+3]==magenta for i in range(0,len(shots[b]),3))
    assert pink > 100 and shots[a]!=shots[b], (b,pink)
    print(b,pink,"pink pixels in emulated LCD output")
assert shots["flare"].count(bytes((255,255,99))) > 500
for name in ("ScriptHost", "ScriptBanks", "ScriptPairs", "ScriptDemo", "ScriptSave"):
    log = Path("reports/"+name+".txt").read_text()
    assert "PASS" in log and "failed" not in log.lower()
assert "30/30" in Path("reports/ScriptHost.txt").read_text()
assert "identical Mode 3" in Path("reports/ScriptPairs.txt").read_text()
assert "four scripts under overload" in Path("reports/ScriptBanks.txt").read_text()
assert len(modpack.compile_pack("mods/starter")) == 608
report = Path("SHA256SUMS").read_text()
for data in (empty, rom, pack, *scripts, *lands, lens):
    assert hashlib.sha256(data).hexdigest() in report
assert hashlib.sha256(rom).hexdigest() in Path("reports/Cartridge.txt").read_text()
for log in ["ModHost", "ModBanks", "ModPairs", "ModSave", "Native", "save"]:
    assert "PASS" in Path("reports/"+log+".txt").read_text(), log
for q, total in [(0,38400), (2,153600)]:
    assert f"preset {q} / {total} samples" in Path(f"reports/lens-{q}.txt").read_text()


def measurements(test):
    pattern = r"^(.+?) LCD=(\d+) polls=(\d+) new_draws=(\d+) changed=(\d+) changed_Hz=(\S+) firstChanged=(\d+) maxGap=(\d+)"
    rows = re.findall(pattern,Path("reports/"+test+".txt").read_text(),re.M)
    assert len(rows) == 8 and all(row[1] == row[2] for row in rows)
    return rows


assert measurements("Control") == measurements("Miami")
print("Content rebuild, empty bank, paired movement counts, presentation delays and reports agree")


for folder in ("plates","world"):
    pictures=list((Path("gallery")/folder).glob("*.png"))
    for image in pictures:
        pixels(image)
    print(len(pictures),folder,"native frames checked")
for key in ("colour","fine"):
    assert pixels(Path("gallery/plates/"+key+".png"))==pixels(Path("gallery/plates/base-"+key+".png"))
for path, checks in (
        ("WorldHost",("578 malformed", "2880 draws","PASS 640 weighted ticks","16377 cut","eviction")),
        ("World",("PASS replay", "Architect writes 13", "PASS ten slots","PASS saved Alpine")),
        ("PreviousSave", ("PASS",)), ("FieldCycles", ("cycles/height","PASS")),
        ("Plates",("done 4915200 / 4915200","PASS 18 full","PASS byte-identical")),
        ("FinalPlates", ("done 4915200 / 4915200",hashlib.sha256(rom).hexdigest(),"PASS all"))):
    text=Path("reports/"+path+".txt").read_text()
    assert all(k in text for k in checks), path
poses=re.findall(r"^Tripod (.*?) scans",Path("reports/Tripods.txt").read_text(),re.M)
assert len(poses)==6 and poses[::2]==poses[1::2]
print("PASS three locked world pairs, 128 spp, cold replay, old saves and all ten standalone packs")
