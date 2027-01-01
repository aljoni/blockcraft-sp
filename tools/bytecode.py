"""OSVM 1+2 assembler and static verifier. Never imports or executes mod source."""
import struct
import re
import modpack as mp
from modpack import require

OPS = ("RET CONST STATE SAVE LOCAL STORE BLOCK TIME PLAYER NOT NEG ADD SUB MUL "
       "DIV MOD EQ NE LT LE GT GE JMP JZ EFFECT AFTER EVERY TICKS AND OR "
       "COORD SEED WET RANDOM GET HEIGHT SURFACE SOLID WATER SET REMOVE").split()
NS = re.compile(mp.SEGMENT + ":" + mp.SEGMENT)


READ = set("GET HEIGHT SURFACE SOLID WATER".split())
WRITE = {"SET", "REMOVE"}


def weight(body):
    return sum(80 if op in WRITE else 8 if op in READ else
               6 if op in ("DIV", "MOD", "RANDOM") else 1 for op, arg in body)


def manifest(m):
    d = dict(m)
    if type(d.get("api")) is int and d["api"] == 2:
        d["api"] = 1
        caps = d.pop("capabilities", [])
        require(type(caps) is list and all(x in ("read","write") for x in caps)
                and len(set(caps)) == len(caps), "capabilities must be read and/or write")
        desc = d.pop("description", "Behaviour")
        require(type(desc) is str and len(desc)<=31 and desc==desc.strip() and mp.LABEL.fullmatch(desc),
                "description must be a short ASCII label")
    deps = d.pop("requires", [])
    require(type(deps) is list and len(deps) <= 2 and all(
        type(k) is str and len(k) <= 31 and mp.IDENT.fullmatch(k) for k in deps)
        and len(set(deps)) == len(deps), "expected up to two distinct dotted palette dependencies")
    key = d.get("id")
    require(type(key) is str and NS.fullmatch(key), "expected namespace:resource id")
    d["id"] = key.replace(":", ".")
    require(d.get("type") == "script" and d["id"] not in deps, "bad type or self dependency")
    d["type"] = "palette"
    return mp.check(d), deps


def analyze(functions, nc, ns, nl, ne):
    nf = len(functions)
    limits = dict(CONST=nc, STATE=ns, SAVE=ns, LOCAL=nl, STORE=nl, PLAYER=4, COORD=3,
                  AFTER=nf, EVERY=nf, EFFECT=ne)
    peak = longest = 0
    for body in functions:
        n = len(body)
        require(1 <= n <= 64, "function must occupy 1..64 instructions")
        longest = max(n, longest)
        depth = {0: 0}
        for pc, (op, arg) in enumerate(body):
            require(op in OPS and pc in depth, "unknown or unreachable instruction")
            h = depth[pc]
            require((op == "RET") == (pc == n-1), "expected a single final return")
            if op in ("JZ", "JMP"):
                require(pc < arg < n, "jump must be forward and local")
            elif op in limits:
                require(0 <= arg < limits[op], f"invalid {op} index")
            else:
                require(arg == 0, f"unexpected {op} operand")
            if op in ("CONST", "STATE", "LOCAL", "TIME", "BLOCK", "PLAYER", "TICKS", "COORD", "WET", "SEED"):
                h += 1
            elif op in ("SAVE", "STORE", "JZ", "EFFECT", "AFTER", "EVERY"):
                h -= 1
            elif op in ("SET", "REMOVE"):
                h -= 4 if op == "SET" else 3
            elif op in ("GET","SOLID","WATER"):
                require(h >= 3, "stack underflow")
                h -= 2
            elif op in ("NOT", "NEG", "RANDOM"):
                require(h >= 1, "stack underflow")
            elif op == "RET":
                require(h == 0, "return needs empty stack")
            elif op != "JMP":
                require(h >= 2, "stack underflow")
                h -= 1
            require(0 <= h <= 16, "stack underflow or overflow")
            peak = max(peak, h)
            successors = ([arg] if op in ("JMP", "JZ") else []) + ([] if op in ("JMP", "RET") else [pc+1])
            for dst in successors:
                require(depth.setdefault(dst, h) == h, "unequal stack depths at merge")
    return peak, longest


def assemble(m, constants, state, nlocals, effects, handlers, functions):
    ver, deps = manifest(m)
    nf, nc, ns, ne = map(len, (functions, constants, state, effects))
    nw = sum(map(len, functions))
    require(1 <= nf <= 8 and nc <= 32 and ns <= 16 and 0 <= nlocals <= 16 and
            ne <= 4 and nw <= 240, "script exceeds OSVM capacity")
    v = m["api"]
    require(len(handlers) == (4 if v==1 else 10) and all(0 <= k < nf or k == 255 for k in handlers)
            and any(k != 255 for k in handlers), "invalid or missing event handler")
    peak, ops = analyze(functions, nc, ns, nlocals, ne)
    caps = m.get("capabilities", [])
    for body in functions:
        for op, _ in body:
            require(v == 2 or OPS.index(op)<30, "requires script API 2")
            require(op not in READ or "read" in caps, "requires read capability")
            require(op not in WRITE or "write" in caps, "requires write capability")
    cost = max(map(weight,functions))
    require(cost<=224, f"weighted budget {cost} exceeds 224")
    p = bytearray(struct.pack("<4s8BHBB", b"OSVM", v, v, nf, nc, ns, nlocals, peak,
                              ne, nw, len(deps), ops)) + bytes(handlers)
    if v==1:
        p.extend(bytes(12))
    else:
        p.extend(struct.pack("<BxH2x32s", int("read" in caps)+2*("write" in caps), cost,
                             m.get("description","Behaviour").encode("ascii")))
    for dep in deps:
        p.extend(dep.encode("ascii").ljust(32, b"\0"))
    for mat, shade, color in effects:
        require(1 <= mat <= 15 and 0 <= shade < 12 and 0 <= color < 32768, "invalid effect")
        p.extend(struct.pack("<BBH", mat, shade, color))
    for v in (*constants, *state):
        require(-(1<<31) <= v < 1<<31, "expected signed i32")
        p.extend(struct.pack("<i", v))
    code = bytearray()
    for body in functions:
        p.extend(struct.pack("<HBB", len(code)//2, len(body), 0))
        for op, arg in body:
            code.extend((OPS.index(op), arg))
    p.extend(code)
    p.extend(bytes(-len(p) % 4))
    labels = [m["id"].replace(":", "."), m["name"], m["author"]]
    out = bytearray(mp.HEADER.pack(b"OSPK", 1, 128, 2, 2, len(p), 0, 0,
                                   *ver, *(s.encode("ascii") for s in labels), 0)) + p
    struct.pack_into("<I", out, 124, mp.checksum(out))
    return bytes(out)


def parse(data):
    require(160 <= len(data) <= 976, "invalid script size")
    a = mp.HEADER.unpack_from(data)
    p = data[128:]
    require(a[:8] == (b"OSPK", 1, 128, 2, 2, len(p), 0, 0) and
            p[:6] in (b"OSVM\1\1", b"OSVM\2\2") and a[-1] == mp.checksum(data), "script version, length or CRC")
    key, name, author = (s.rstrip(b"\0").decode("ascii") for s in a[11:14])
    nf, nc, ns, nl, peak, ne, nw, nd, ops = struct.unpack_from("<6BHBB", p, 6)
    base = 32*p[4] + 32*nd
    begin = base + 4*(ne+nc+ns+nf)
    require(begin + 2*nw + 2*(nw%2) == len(p), "bad script layout")
    deps = [p[i:i+32].rstrip(b"\0").decode("ascii") for i in range(32*p[4], base, 32)]
    m = dict(id=key.replace(".", ":"), name=name, author=author, version=".".join(map(str, a[8:11])),
             api=p[4], type="script", requires=deps)
    if p[4]==2:
        m.update(capabilities=[k for i,k in enumerate(("read","write")) if p[26]&(1<<i)],
                 description=p[32:64].rstrip(b"\0").decode("ascii"))
    effects = list(struct.iter_unpack("<BBH", p[base:base+4*ne]))
    words = struct.unpack_from(f"<{nc+ns}i", p, base+4*ne)
    functions = []
    for first, count, _ in struct.iter_unpack("<HBB", p[begin-4*nf:begin]):
        require(first+count <= nw, "invalid function extent")
        body = []
        for i in range(begin+2*first, begin+2*(first+count), 2):
            require(p[i] < len(OPS), "unknown opcode")
            body.append((OPS[p[i]], p[i+1]))
        functions.append(body)
    # Reassembly checks structural bounds, control flow and canonical metadata.
    require(assemble(m, words[:nc], words[nc:], nl, effects, p[16:20 if p[4]==1 else 26], functions) == data,
            "noncanonical script, bad resource declarations or reserved bytes")
    m["id"] = key
    return m, functions, words, effects


def verify(data):
    return parse(data)[0]


def describe(pack, disasm=False):
    m, functions, words, effects = parse(pack)
    p = pack[128:]
    nf, nc, ns, nl, peak, ne, nw, nd, ops = struct.unpack_from("<6BHBB", p, 6)
    lines = [f"OpenSP Compiler 0.3.0   ARM7TDMI / GBA   OSVM {p[4]}   API {p[5]}",
             f"{m['id'].replace('.', ':')}   {m['name']} by {m['author']}   v{m['version']}   script",
             f"ROM {len(pack)} bytes including {nw*2} code, {nc*4} constants, {ne*4} effects",
             f"Static requirements (bytes): state {ns*4}, locals {nl*4}, operand stack {peak*4}, heap 0",
             f"{nf} functions, {sum(h!=255 for h in p[16:20 if p[4]==1 else 26])} handlers, max reserved ops {ops}/64 per callback"]
    lines.append(f"Maximum weighted cost {max(map(weight,functions))}/224   permissions {m.get('capabilities',[])}")
    if m["requires"]:
        lines.append("Requires " + ", ".join(m["requires"]))
    for k, count, limit in zip("functions constants state locals stack effects code callback".split(),
                               (nf, nc, ns, nl, peak, ne, nw, ops), (8,32,16,16,16,4,240,64)):
        if count*5 >= limit*4:
            lines.append(f"warning: {k} at {count}/{limit}")
    if disasm:
        lines += [f"constants {words[:nc]}  state {words[nc:]}  effects {effects}",
                  f"events in wire order {list(p[16:20 if p[4]==1 else 26])}"]
        for i, body in enumerate(functions):
            lines.append(f"fn {i}")
            lines.extend(f"  {j:02}  {op:7} {arg:3}" + (f"  ; {words[arg]}" if op=="CONST" else "")
                         for j,(op,arg) in enumerate(body))
    return "\n".join(lines)
