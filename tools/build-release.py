"""Offline release exporter. Run at the clean experimental repository root."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess as sp
import tempfile
import zipfile


def run(*args, **kwargs):
    return sp.run(args, check=True, **kwargs)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


if not __debug__:
    raise SystemExit("Release checks require Python assertions")
assert Path("src/mods.c").is_file()
assert not sp.check_output(["git", "status", "--porcelain"])
run("python3", "-IB", "tools/validate.py")
run("python3", "-IB", "tools/rom.py", "OpenSP.gba")
run("shasum", "-a", "256", "-c", "SHA256SUMS")
out = Path("release")
out.mkdir(exist_ok=True)
stem = "OpenSP-ModLoader-0.1.0"
prefix = stem+"/"
source = out / (stem+"-source.zip")
full = out / (stem+".zip")
rom = out / (stem+".gba")
pack = out / "Miami-Nights.ospk"
rebuild = out / "Rebuild.txt"
bundle = out / (stem+".bundle")
run("git", "archive", "--format=zip", "--prefix="+prefix, "-o", source, "HEAD",
    ".gitignore", "LICENSE", "NOTICE", "README.md", "SHA256SUMS", "Makefile",
    "src", "tests", "tools", "docs", "gallery", "reports", "mods")
ld = os.environ.get("LDARM", str(Path(".local/zig-macos-aarch64-0.13.0/zig").resolve())+" ld.lld")
with tempfile.TemporaryDirectory(dir="build") as tmp:
    with zipfile.ZipFile(source) as z:
        assert z.testzip() is None
        assert not any(f.endswith((".gba",".ospk",".sav",".o")) for f in z.namelist())
        z.extractall(tmp)
    root = Path(tmp)/stem
    with rebuild.open("w") as log:
        print("Source archive SHA-256", digest(source), file=log, flush=True)
        run("git", "rev-parse", "HEAD", stdout=log)
        run("make", "-sj1", "LDARM="+ld, cwd=root, stdout=log)
        run("shasum", "-a", "256", "-c", "SHA256SUMS", cwd=root, stdout=log)
        run("python3", "-IB", "tools/validate.py", cwd=root, stdout=log)
        run("make", "-sj1", "mod-test", cwd=root, stdout=log, stderr=log)
        for path in ("OpenSP.gba", "build/empty.gba", "build/Miami-Nights.ospk"):
            assert (root/path).read_bytes() == Path(path).read_bytes()
        print("PASS clean build from source archive. Both ROMs and the standalone pack match byte for byte.",file=log)
shutil.copyfile("OpenSP.gba",rom)
shutil.copyfile("build/Miami-Nights.ospk",pack)
shutil.copyfile(source,full)
with zipfile.ZipFile(full,"a") as z:
    for path,name in [(rom,"OpenSP.gba"),(pack,pack.name)]:
        entry = zipfile.ZipInfo(prefix+name, z.getinfo(prefix+"Makefile").date_time)
        entry.external_attr = 0o100644 << 16
        z.writestr(entry,path.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(full) as z:
    assert z.testzip() is None and z.read(prefix+"OpenSP.gba")==rom.read_bytes()
    assert z.read(prefix+pack.name)==pack.read_bytes()
run("git","bundle","create",bundle,"--all")
run("git","bundle","verify",bundle)
files = [rom,pack,source,full,bundle,rebuild]
(out/"SHA256SUMS").write_text("".join(digest(f)+"  "+f.name+"\n" for f in files))
run("shasum","-a","256","-c","SHA256SUMS",cwd=out)
