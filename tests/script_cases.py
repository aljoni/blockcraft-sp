"""Generate valid and deliberately invalid test banks. Never load real saves."""
from pathlib import Path
import json
import sys
import struct
sys.path.insert(0, str(Path("tools").resolve()))
import bytecode as bc
import modpack as mp
from ospc import compile_mod

out = Path("build")
pulse = (out / "Pulse.ospk").read_bytes()
source = out / "variant"
source.mkdir(exist_ok=True)
manifest = json.loads(Path("mods/pulse/manifest.json").read_text())
(source / "manifest.json").write_text(json.dumps(manifest))
(source / "init.lua").write_text(Path("mods/pulse/init.lua").read_text().replace(
    "ticks = 60", "ticks = 15").replace("0x7c1f", "0x03e0"))
green = compile_mod(source)
assert green != pulse and mp.decode(green) == mp.decode(pulse)
empty = (out / "empty.gba").read_bytes()


def example(name, code, constants, state, events, deps=()):
    m = dict(manifest, id="test:"+name, requires=list(deps))
    pack = bc.assemble(m, constants, state, 0, [], events, code)
    (out / (name+".ospk")).write_bytes(pack)
    return pack


load = [0, 255, 255, 255]
ret = ("RET",0)
push = ("CONST",0)
fault = example("fault", [[push, ("STATE",0), ("DIV",0), ("SAVE",0), ret]], [1],[0],load)
(out / "fault.gba").write_bytes(mp.repackage(empty, [pulse,fault]))
missing = example("missing", [[ret]], [], [], load, ["missing.palette"])
invalid = bytearray(example("jump", [[("JMP",1),ret]], [], [], load))
invalid[-3] = 0
struct.pack_into("<I", invalid, 124, mp.checksum(invalid))
bank = b"".join(b.ljust(mp.SLOT,b"\xff") for b in [missing,invalid,green,pulse])
(out / "wrong.gba").write_bytes(empty[:mp.BANK] + bank + empty[mp.BANK+len(bank):])
assert (out/"wrong.gba").read_bytes()[:mp.BANK] == Path("OpenSP.gba").read_bytes()[:mp.BANK]

# Four simultaneous 64-slot callbacks. Two run, the others must wait in FIFO order.
body = [("BLOCK",0), ("SAVE",0)] + [("JMP",i+1) for i in range(2,63)] + [ret]
example("busy", [body], [], [0], [255,0,0,0])
example("zero", [[push, ("AFTER",0), ret]], [0], [], load)
example("late", [[push, ("EVERY",0), ret]], [65536], [], load)
example("extremes", [[push,("CONST",1),("DIV",0),("SAVE",0), push,("CONST",1),
                       ("MOD",0),("SAVE",1),ret]], [-2147483648,-1],[0,1],load)
# Two active expiries per tick with only one dispatch. Exercise backpressure.
example("storm", [[push,("EVERY",1),push,("EVERY",2),ret],
                  [("TICKS",0),("SAVE",0),ret], [ret]], [1],[0],load)

# At capacity: every tick each of four scripts requests a 64-word callback.
# Repeatedly divide a large positive number by 3 then add another large number.
expensive = [push] + [("CONST",1), ("DIV",0), push, ("ADD",0)]*15
expensive += [("SAVE",0),("JMP",63),ret]
assert len(expensive)==64
stress = [example("load"+str(i), [[("CONST",2), ("EVERY",1),ret],expensive],
                  [1000000000,3,1], [0], load) for i in range(4)]
(out/"load.gba").write_bytes(mp.repackage(empty, stress))

# A source-level arithmetic oracle observes state word 0 on the emulated ARM.
(source / "init.lua").write_text("""local check = 0
function calc()
    local t = opensp.scheduler.ticks()
    local n = t * 100000003 - 2000000000
    check = n // -7 + n % 13
end
opensp.events.on("blockcraft:world_loaded", function()
    opensp.scheduler.every(1, "calc")
end)
""")
(out / "integer.gba").write_bytes(mp.repackage(empty, [compile_mod(source)]))
