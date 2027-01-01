"""Differential test of trusted compiler outputs through the native OpenSP VM.

This oracle deliberately does not import compiler, verifier or engine code.
The events and world inputs mirror tests/vmtrace.c. No cartridge files or saves.
"""
from collections import deque
import operator
from pathlib import Path
import struct
import subprocess
import sys

OPS = ("RET CONST STATE SAVE LOCAL STORE BLOCK TIME PLAYER NOT NEG ADD SUB MUL "
       "DIV MOD EQ NE LT LE GT GE JMP JZ EFFECT AFTER EVERY TICKS AND OR").split()
BINARY = {
    "ADD": operator.add, "SUB": operator.sub, "MUL": operator.mul,
    "DIV": operator.floordiv, "MOD": operator.mod, "EQ": operator.eq,
    "NE": operator.ne, "LT": operator.lt, "LE": operator.le,
    "GT": operator.gt, "GE": operator.ge,
    "AND": lambda a, b: bool(a) and bool(b),
    "OR": lambda a, b: bool(a) or bool(b),
}
EVENTS = {1: (0, 0), 10: (1, 11), 26: (1, 11), 70: (1, 8),
          120: (2, 11), 240: (3, 0)}
PLAYER = (1024, 12, 1025, 11)
TICKS = 600


def signed(x):
    """Mathematical integer reduced to a signed 32-bit word."""
    return (x + 2**31) % 2**32 - 2**31


class Reference:
    def __init__(self, file):
        p = file.read_bytes()[128:]
        assert p[:6] == b"OSVM\x01\x01"
        nf, nc, ns, self.locals, self.depth, ne, nw, nd = struct.unpack_from("<6BHB", p, 6)
        self.handlers = p[16:20]
        start = 32 + 32*nd + 4*ne
        words = struct.unpack_from(f"<{nc+ns}i", p, start)
        self.constants, self.state = words[:nc], list(words[nc:])
        start += 4*(nc+ns)
        code = p[start+4*nf:start+4*nf+2*nw]
        self.functions = []
        for first, count, _ in struct.iter_unpack("<HBB", p[start:start+4*nf]):
            body = code[2*first:2*(first+count)]
            self.functions.append([(OPS[op], arg) for op, arg in struct.iter_unpack("BB", body)])
        self.timers = {}
        self.queue = deque()
        self.effects = 0
        self.seen = set()

    def invoke(self, tick, function, block):
        instructions = self.functions[function]
        local = [0]*self.locals
        stack = []
        pc = 0
        for _ in range(64):
            op, arg = instructions[pc]
            pc += 1
            self.seen.add(op)
            if op == "RET":
                assert not stack
                return
            if op in BINARY:
                b, a = stack.pop(), stack.pop()
                stack.append(signed(BINARY[op](a, b)))
            elif op == "CONST":
                stack.append(self.constants[arg])
            elif op == "LOCAL":
                stack.append(local[arg])
            elif op == "STATE":
                stack.append(self.state[arg])
            elif op == "STORE":
                local[arg] = stack.pop()
            elif op == "SAVE":
                self.state[arg] = stack.pop()
            elif op == "BLOCK":
                stack.append(block)
            elif op == "TIME":
                stack.append((4*tick) % 65536)
            elif op == "TICKS":
                stack.append(tick)
            elif op == "PLAYER":
                stack.append(PLAYER[arg])
            elif op == "NOT":
                stack.append(int(not stack.pop()))
            elif op == "NEG":
                stack.append(signed(-stack.pop()))
            elif op in ("JMP", "JZ"):
                if op == "JMP" or not stack.pop():
                    pc = arg
            elif op == "EFFECT":
                mask = 1 << arg
                self.effects = (self.effects & ~mask) | (mask if stack.pop() else 0)
            elif op in ("AFTER", "EVERY"):
                delay = stack.pop()
                assert 1 <= delay <= 65535
                self.timers[arg] = (tick + delay, delay if op == "EVERY" else 0)
            else:
                raise AssertionError(op)
            assert len(stack) <= self.depth
        raise AssertionError("callback did not return in 64 operations")

    def step(self, tick):
        if tick in EVENTS:
            event, block = EVENTS[tick]
            target = self.handlers[event]
            if target != 255:
                self.queue.append((target, block))
        for function in sorted(self.timers):
            due, period = self.timers[function]
            if due == tick:
                self.queue.append((function, 0))
                if period:
                    self.timers[function] = (tick + period, period)
                else:
                    del self.timers[function]
        assert len(self.queue) <= 8
        if self.queue:
            self.invoke(tick, *self.queue.popleft())
        return [tick, self.effects, *self.state]


def expected(name, t, model):
    """Independent source-level expectations catch shared lowering mistakes."""
    if name == "Pulse":
        value = ((t-1)//120) % 2
        return [t, value, value]
    if name == "Signal":
        # The second lantern extends the first 45-tick flash. Planks do not.
        return [t, int(10 <= t < 71)]
    # Timers start together at 10 behind the placement. Their tie is broken
    # by the function indices allocated by the compiler.
    calc = next(i for i, f in enumerate(model.functions) if any(op == "DIV" for op, _ in f))
    record = next(i for i, f in enumerate(model.functions) if any(op == "TICKS" for op, _ in f))
    record_tick, calc_tick = (11, 12) if record < calc else (12, 11)
    n = (t-1)//9 if t >= calc_tick else 0
    # Tick 10 is the only 9-tick deadline coinciding with an input.
    high = signed(2**31-1+n)
    value = signed(-17 * 5**n)
    positive = min(n, 7) + max(0, n-41)
    return [t, 0, n, high, signed(-high) if n else 0, value,
            value//4 if n else 0, value%4 if n else 0, n//-3, n%-3,
            2*positive-n, record_tick if t >= record_tick else 0,
            11*(t >= 10) + 11*(t >= 26) + 100*(t >= 70),
            11*(t >= 120), 960*(t >= 240), 13335*(t >= record_tick)]


def check(name, pack):
    model = Reference(pack)
    output = subprocess.check_output(["build/vmtrace", pack, str(TICKS)],
                                     text=True, timeout=10).splitlines()
    assert len(output) == TICKS
    for t, line in enumerate(output, 1):
        native = list(map(int, line.split()))
        oracle = model.step(t)
        solution = expected(name, t, model)
        assert oracle == solution, (name, t, "bytecode", oracle, "formula", solution)
        assert native == oracle, (name, t, "native", native, "bytecode", oracle)
    print(f"PASS {name} {TICKS} ticks, effect mask and {len(model.state)} state words per tick")
    return model.seen


def main():
    if not __debug__:
        sys.exit("Run the differential tests with assertions enabled.")
    root = Path("build/reference")
    root.mkdir(parents=True, exist_ok=True)
    arithmetic = root / "Arithmetic.ospk"
    subprocess.run([sys.executable, "-IB", "tools/ospc.py", "compile", "tests/reference",
                    "-o", arithmetic, "--force"], check=True, stdout=subprocess.DEVNULL)
    seen = set()
    for name, pack in (("Pulse", Path("build/Pulse.ospk")), ("Signal", Path("build/Signal.ospk")),
                       ("Arithmetic", arithmetic)):
        seen.update(check(name, pack))
    print(f"Compared {3*TICKS} snapshots against a separate interpreter and source formulas.")
    print(f"Executed {len(seen)}/{len(OPS)} opcodes, missing {sorted(set(OPS)-seen)}")


if __name__ == "__main__":
    main()
