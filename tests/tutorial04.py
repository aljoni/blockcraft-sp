"""Exercise the published Frost tutorial in a disposable, source-only workspace.

Run from the 0.4.0 tree with a trusted development README and local ROM.
Pass --mgba for the optional Apple silicon controller test.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path.cwd()
sys.path.insert(0, str(ROOT / "tools"))
import modpack
import rom

# Review the commands before accepting edits. Never execute an arbitrary Markdown
# shell snippet just because it has the expected start and end markers.
SHELL_SHA = "3f6f6923b3c69702120629e537f7c511747a29da7b834d4768d7bfb613548cba"
RELEASE_SHA = "2ea2a4ba66f99878ad076087b3559e65f1b505b7c4aacb0beed676fbb5d31827"


def extract(path):
    text = path.read_text(encoding="utf-8")
    start, end = ("<!-- tutorial:frost:" + s + " -->" for s in ("start", "end"))
    if text.count(start) != 1 or text.count(end) != 1 or text.index(start) >= text.index(end):
        raise ValueError("Expected one complete Frost tutorial in the README")
    section = text.split(start)[1].split(end)[0]
    blocks = re.findall(r"^```(\w+)\n(.*?)^```$", section, re.M | re.S)
    if [lang for lang, _ in blocks] != ["json", "lua", "sh"]:
        raise ValueError("Expected Frost JSON, Lua and shell blocks in order")
    manifest, script, commands = [body for _, body in blocks]
    if hashlib.sha256(commands.encode()).hexdigest() != SHELL_SHA:
        raise ValueError("Unreviewed shell block, inspect the README before updating SHELL_SHA")
    return manifest, script, commands


def play(folder, game):
    # Only this optional test uses a host compiler. The mod never requires C.
    exe = folder / "tutorial04"
    harness = Path(__file__).resolve().with_suffix(".c")
    subprocess.run(["clang", "-O2", "-DOPENSP_TEST_REST_US=150", "-Isrc", "-Itests",
                    "-I.local/mgba-0.10.5/include", "-DMINIMAL_CORE=1", "-DDISABLE_THREADING",
                    "-DM_CORE_GBA", "-DBUILD_STATIC", str(harness), ".local/libmgba.a",
                    "-framework", "CoreFoundation", "-o", str(exe)], check=True, timeout=60)
    subprocess.run([str(exe), str(game)], cwd=folder, check=True, timeout=45)


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("rom", type=Path, help="Verified 2 MiB 0.4.0 Cinema ROM")
    args.add_argument("--readme", type=Path, default=ROOT / "README.md")
    args.add_argument("--mgba", action="store_true")
    opt = args.parse_args()
    if not __debug__:
        raise RuntimeError("Tests require Python assertions")
    original = opt.rom.read_bytes()
    if hashlib.sha256(original).hexdigest() != RELEASE_SHA:
        raise ValueError("Supply an unmodified Cinema 0.4.0 ROM")
    manifest, script, commands = extract(opt.readme)
    work = ROOT / "build"
    work.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as tmp:
        folder = Path(tmp)
        for path in ("tools", "mods/frost"):
            (folder / path).mkdir(parents=True)
        for tool in ("bytecode", "cinema", "modpack", "ospc", "split-cinema"):
            filename = "tools/" + tool + ".py"
            shutil.copyfile(ROOT / filename, folder / filename)
        source = folder / "OpenSP-Cinema-0.4.0.gba"
        source.write_bytes(original)
        (folder / "mods/frost/manifest.json").write_text(manifest, encoding="utf-8")
        (folder / "mods/frost/init.lua").write_text(script, encoding="utf-8")
        subprocess.run(["/bin/sh", "-eu"], input=commands, text=True, cwd=folder,
                       check=True, timeout=30)
        out = folder / "build/frost"
        pack = (out / "Frost.ospk").read_bytes()
        meta = modpack.decode(pack)
        assert meta["id"] == "lab.frost" and meta["name"] == "Frost"
        assert meta["api"] == 2 and meta["type"] == "script" and not meta["capabilities"]
        assert meta["description"] == json.loads(manifest)["description"]
        game = out / "Frost.gba"
        candidate = game.read_bytes()
        rom.verify(candidate)
        base, reel = original[:modpack.SIZE], original[modpack.SIZE:]
        assert source.read_bytes() == original and opt.rom.read_bytes() == original
        assert (out / "base.gba").read_bytes() == base
        assert (out / "reel.oscn").read_bytes() == reel
        assert candidate[:modpack.BANK] == base[:modpack.BANK]
        assert candidate[modpack.SIZE:] == reel
        assert candidate == modpack.repackage(base, [pack]) + reel
        print("PASS README script, one Frost pack, identical engine, reel and source ROM", flush=True)
        if opt.mgba:
            play(folder, game)


if __name__ == "__main__":
    main()
