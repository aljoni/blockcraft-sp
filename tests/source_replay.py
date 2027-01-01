"""Compare separate mGBA launches and an interrupted seek with no media archive."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path.cwd()
sys.path.insert(0, str(root / "tools"))
from farm import Reel, require

rom = root / "OpenSP-Cinema.gba"
worker = root / "build/capture"
reel = Reel(rom)
tape = (root / "cinema/ticks.bin").read_bytes()
last = 12599
require((reel.n, reel.nt, len(tape)) == (12600, 12600, 252000), "wrong 0.4 reel")


def preview(frames):
    env = {k: v for k, v in os.environ.items() if k not in
           ("TRACE", "CANCEL", "TAKE", "SNAPS", "FULL_LCD")}
    env["TRACE"] = "1"
    with tempfile.TemporaryDirectory(dir=root / "build") as tmp:
        folder = Path(tmp)
        # Mode 0 selects the gameplay renderer's Preview. No Film exposures.
        run = subprocess.run([str(worker), str(rom), "0"], cwd=folder, env=env,
                             input="".join(f"{n}\n" for n in frames), text=True,
                             stdout=subprocess.PIPE, timeout=60, check=True)
        rows = [json.loads(line) for line in run.stdout.splitlines()]
        require([r["frame"] for r in rows] == frames, "wrong frame sequence")
        trace = (folder / "ticks.bin").read_bytes()
        if trace != tape:
            off = next((i for i, (x, y) in enumerate(zip(trace, tape)) if x != y),
                       min(len(trace), len(tape)))
            raise RuntimeError(f"Replay differs at tick {1+off//20}, group {1+(off//4)%5}")
        for record in rows:
            n = record["frame"]
            state = (folder / f"{n:05}.state").read_bytes()
            rgb = (folder / f"{n:05}.rgb555").read_bytes()
            expected = reel.check(n, state, rgb)
            for field in ("frame", "tick", "edits", "image_id", "state_id"):
                require(record[field] == expected[field], f"frame {n} invalid {field}")
            require(record["refused"] == 0, f"frame {n} mutation refused")
        require((record["tick"], record["edits"], record["state_id"], record["image_id"]) ==
                (12600, 354, 1984992181, 146216485), "unexpected final 0.4 receipt")
        return state, rgb


if __name__ == "__main__":
    direct = preview([last])
    paused = preview([2099, 5930, last])
    require(direct == paused, "final canonical state or raw Preview differs")
    print("PASS both 12,600-tick cold starts, five groups per tick, "
          "354 edits, identical state and Preview bytes")
    for label, data in zip(("state", "rgb555"), direct):
        print(label, hashlib.sha256(data).hexdigest())
