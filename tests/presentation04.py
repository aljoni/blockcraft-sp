"""Run the same Film tape twice with and without mGBA presentation work.

Run after make cinema build/capture. No save files or emulated writes.
The production receiver reads the same ROM framebuffer in both cases.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
CAPTURE = ROOT / "build" / "capture"
ROM = ROOT / "OpenSP-Cinema.gba"
IDS = [0, 2770, 9390]
TAPE = "".join(f"{n}\n" for n in IDS)
digest = lambda data: hashlib.sha256(data).hexdigest()


def receive(work, display):
    work.mkdir()
    env = {k: v for k, v in os.environ.items()
           if k not in ("SNAPS", "CANCEL", "TRACE", "FULL_LCD")}
    if display:
        env["FULL_LCD"] = "1"
    start = time.monotonic()
    result = subprocess.run([str(CAPTURE), str(ROM), "2"], cwd=work, env=env,
                            input=TAPE, text=True, stdout=subprocess.PIPE,
                            check=True, timeout=120)
    elapsed = time.monotonic() - start
    rows = [json.loads(s) for s in result.stdout.splitlines()]
    if [r['frame'] for r in rows] != IDS:
        raise ValueError("Frame sequence mismatch")
    for r in rows:
        stem = work / f"{r['frame']:05d}"
        raw = stem.with_suffix('.rgb555').read_bytes()
        state = stem.with_suffix('.state').read_bytes()
        if len(raw) != 240 * 160 * 2 or not state:
            raise ValueError(f"Missing or malformed output for {stem}")
        r['rgb555_sha256'] = digest(raw)
        r['state_sha256'] = digest(state)
    return {"wall_including_boot_s": round(elapsed, 6),
            "worker_receipts_s": round(sum(r['render_seconds'] for r in rows), 6),
            "frames": rows}


def main():
    if b'FULL_LCD' not in CAPTURE.read_bytes():
        raise RuntimeError("Rebuild build/capture with the presentation switch")
    report = {"rom_sha256": digest(ROM.read_bytes()),
              "capture_sha256": digest(CAPTURE.read_bytes()),
              "mode": "Film", "workers": 1}
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
        tmp = Path(tmp)
        report["full_lcd"] = full = receive(tmp / 'full', True)
        report["skip999_no_av"] = skip = receive(tmp / 'skip', False)
        for a, b in zip(full["frames"], skip["frames"]):
            n = a["frame"]
            for kind in ['rgb555', 'state']:
                f = f'{n:05d}.{kind}'
                if (tmp / 'full' / f).read_bytes() != (tmp / 'skip' / f).read_bytes():
                    raise ValueError(f"Output differs at {f}")
            for key in sorted(set(a) | set(b)):
                if key != 'render_seconds' and a.get(key) != b.get(key):
                    raise ValueError(f"Frame {n} {key}: {a.get(key)} vs {b.get(key)}")
    if digest(ROM.read_bytes()) != report["rom_sha256"]:
        raise ValueError("ROM changed during comparison")
    report["wall_speed_ratio"] = round(full["wall_including_boot_s"] /
                                        skip["wall_including_boot_s"], 4)
    report["byte_comparison"] = "PASS, all RGB555 and state bytes match"
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
