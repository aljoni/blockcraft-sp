#!/usr/bin/env python3
"""OpenSP Compiler 0.2.0. Translate a small Lua dialect to verified OSPK scripts."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import modpack
import bytecode

MATERIALS = ("air grass loam stone sand water cedar leaves planks brick snow "
             "lantern bloom clay pine basalt").split()
EVENTS = ["world_loaded", "block_placed", "block_removed", "day_changed",
          "tick", "second", "sunrise", "sunset", "player_enter_water", "player_leave_water"]
WORLD = {"game.world."+k:(op,n) for k,op,n in [
    ("getBlock","GET",3), ("getHeight","HEIGHT",2), ("getSurface","SURFACE",2),
    ("isSolid","SOLID",3), ("isWater","WATER",3), ("getSeed","SEED",0)]}
WORLD.update({"game.math.random":("RANDOM",1),"game.player.isUnderwater":("WET",0)})
READ = {
    "opensp.world.time": ("TIME", 0),
    "opensp.scheduler.ticks": ("TICKS", 0),
    **{"opensp.player." + field: ("PLAYER", i)
       for i, field in enumerate(("x", "y", "z", "selected"))},
}
RESOURCE = re.compile(modpack.SEGMENT + ":" + modpack.SEGMENT)
KEYWORDS = set(("and break do else elseif end false for function goto if in local "
                "nil not or repeat return then true until while opensp").split())
BINARY = {
    "or": (1, "OR"), "and": (2, "AND"),
    "==": (3, "EQ"), "~=": (3, "NE"), "<": (3, "LT"), "<=": (3, "LE"),
    ">": (3, "GT"), ">=": (3, "GE"), "+": (4, "ADD"), "-": (4, "SUB"),
    "*": (5, "MUL"), "//": (5, "DIV"), "%": (5, "MOD"),
}
TOKEN = re.compile(
    r'''[ \t\n]+|--[^\n]*|[A-Za-z_][A-Za-z_0-9]*|0[xX][0-9a-fA-F]+|[0-9]+'''
    r'''|"[^"\\\n]*"|'[^'\\\n]*'|//|==|~=|<=|>=|[.{}(),;+*%<>=-]'''
)
IDENT = re.compile(r"[a-zA-Z_][a-zA-Z0-9_]*")


def require(ok, line, why):
    if not ok:
        raise ValueError(f"init.lua:{line}: {why}")


def i32(n):
    return (n + (1 << 31)) % (1 << 32) - (1 << 31)


def tokenize(source):
    pos = 0
    line = 1
    while pos < len(source):
        m = TOKEN.match(source, pos)
        require(m, line, "unsupported character, escape, or malformed string")
        s = m[0]
        if s.startswith("--"):
            require(not re.match(r"--\[=*\[", s), line, "use single-line comments")
        elif not s.isspace():
            require(len(s) <= 96, line, "token exceeds 96 characters")
            if s[0].isdigit() and m.end() < len(source):
                following = source[m.end()]
                require(not following.isalnum() and following not in "_.", line,
                        "malformed integer or unsupported floating-point literal")
            yield line, s
        pos = m.end()
        line += s.count("\n")
    yield line, "<eof>"


@dataclass(frozen=True)
class Node:
    line: int
    kind: str
    args: tuple


class Parser:
    """Parse only the advertised grammar. Source text never reaches a Lua VM."""
    modern = False

    def __init__(self, source):
        self.tokens = iter(tokenize(source.replace("\r\n", "\n").replace("\r", "\n")))
        self.count = 0
        self.advance()

    def advance(self):
        self.line, self.token = next(self.tokens)
        self.count += 1
        require(self.count <= 8193, self.line, "source exceeds 8192 tokens")

    def accept(self, token):
        if self.token != token:
            return False
        self.advance()
        return True

    def expect(self, token):
        require(self.accept(token), self.line, f"expected {token!r}, found {self.token!r}")

    def name(self, api=False):
        token = self.token
        require(IDENT.fullmatch(token) and
                (token not in KEYWORDS or (api and token == "opensp")),
                self.line, f"expected identifier, unsupported or reserved {token!r}")
        self.advance()
        return token

    def path(self):
        result = [self.name(api=True)]
        while self.accept("."):
            result.append(self.name())
        path = ".".join(result)
        if self.modern:
            if path in ("game.on","game.world.getTime","game.player.selectedBlock"):
                return {"game.on":"opensp.events.on","game.world.getTime":"opensp.world.time",
                        "game.player.selectedBlock":"opensp.player.selected"}[path]
            if result[0]=="game" and len(result)==3 and (result[1] in ("graphics","scheduler")
                    or (result[1]=="player" and result[2] in ("x","y","z"))):
                return "opensp."+result[1]+"."+result[2]
        return path

    def string(self):
        token = self.token
        require(token[0] in "'\"", self.line, "expected a quoted identifier")
        self.advance()
        return token[1:-1]

    def arguments(self, depth=0):
        self.expect("(")
        args = []
        if self.token != ")":
            args.append(self.expr(depth=depth))
            while self.accept(","):
                args.append(self.expr(depth=depth))
        self.expect(")")
        return args

    def expr(self, precedence=1, depth=0):
        line, token = self.line, self.token
        require(depth < 32, line, "expression nesting exceeds 32")
        if token in ("not", "-"):
            self.advance()
            left = Node(line, "unary", (token, self.expr(6, depth + 1)))
        elif self.accept("("):
            left = self.expr(depth=depth + 1)
            self.expect(")")
        elif token[0].isdigit():
            self.advance()
            base = 16 if token.lower().startswith("0x") else 10
            number = int(token, base)
            require(number < 2**32, line, "32-bit literal out of range")
            left = Node(line, "int", (i32(number),))
        elif token in ("false", "true"):
            self.advance()
            left = Node(line, "bool", (int(token == "true"),))
        elif token[0] in "'\"":
            left = Node(line, "string", (self.string(),))
        else:
            name = self.path()
            if self.token == "(":
                left = Node(line, "query", (name, self.arguments(depth + 1)))
            else:
                left = Node(line, "name", (name,))
        while self.token in BINARY and BINARY[self.token][0] >= precedence:
            line, op = self.line, self.token
            self.advance()
            right = self.expr(BINARY[op][0] + 1, depth + 1)
            left = Node(line, "binary", (op, left, right))
        return left

    def declaration(self):
        line = self.line
        self.expect("local")
        name = self.name()
        self.expect("=")
        if not self.accept("{"):
            return Node(line, "state", (name, self.expr()))
        fields = {}
        while self.token != "}":
            key = self.name()
            require(key not in fields, self.line, f"duplicate config key {key}")
            self.expect("=")
            fields[key] = self.expr()
            if not self.accept(","):
                break
        self.expect("}")
        return Node(line, "config", (name, fields))

    def function(self, line, name):
        self.expect("(")
        param = self.name() if self.token != ")" else None
        self.expect(")")
        body = self.block(0)
        self.expect("end")
        return Node(line, "function", (name, param, body))

    def block(self, depth):
        require(depth <= 16, self.line, "block nesting exceeds 16")
        body = []
        while self.token not in ("else", "elseif", "end", "<eof>"):
            line = self.line
            if self.accept(";"):
                continue
            if self.accept("if"):
                branches = []
                while True:
                    condition = self.expr()
                    self.expect("then")
                    branches.append((condition, self.block(depth + 1)))
                    if not self.accept("elseif"):
                        break
                fallback = self.block(depth + 1) if self.accept("else") else []
                self.expect("end")
                stmt = Node(line, "if", (branches, fallback))
            elif self.accept("for"):
                name = self.name()
                self.expect("=")
                low = self.expr()
                self.expect(",")
                high = self.expr()
                step = self.expr() if self.accept(",") else Node(line, "int", (1,))
                self.expect("do")
                loop = self.block(depth + 1)
                self.expect("end")
                stmt = Node(line, "for", (name, low, high, step, loop))
            elif self.accept("local"):
                name = self.name()
                self.expect("=")
                stmt = Node(line, "local", (name, self.expr()))
            else:
                name = self.path()
                if self.accept("="):
                    stmt = Node(line, "assign", (name, self.expr()))
                else:
                    stmt = Node(line, "call", (name, self.arguments()))
            body.append(stmt)
        return body

    def parse(self):
        nodes = []
        while self.token != "<eof>":
            line = self.line
            if self.accept(";"):
                continue
            if self.token == "local":
                nodes.append(self.declaration())
            elif self.accept("function"):
                nodes.append(self.function(line, self.name()))
            else:
                name = self.path()
                if name == "opensp.events.on":
                    self.expect("(")
                    event = self.string()
                    self.expect(",")
                    if self.accept("function"):
                        target = f"@{line}_{len(nodes)}"
                        nodes.append(self.function(line, target))
                    else:
                        target = self.name()
                    self.expect(")")
                    nodes.append(Node(line, "event", (event, target)))
                else:
                    require(name == "opensp.graphics.define_effect", line,
                            f"unsupported declaration {name}")
                    nodes.append(Node(line, "effect", tuple(self.arguments())))
        return nodes


@dataclass(frozen=True)
class Value:
    kind: str                         # int or bool
    number: int = None                # None for a runtime expression
    code: tuple = ()


def material(text, line):
    for i, name in enumerate(MATERIALS):
        if text == "blockcraft:" + name:
            return i
    raise ValueError(f"init.lua:{line}: unknown block {text!r}")


def literal(node):
    require(node.kind == "string", node.line, "expected a quoted identifier")
    return node.args[0]


def typed(value, expected, line):
    require(value.kind == expected, line, f"expected {expected}, got {value.kind}")
    return value


def fold(op, a, b):
    return i32({
        "+": lambda: a + b, "-": lambda: a - b, "*": lambda: a * b,
        "//": lambda: a // b, "%": lambda: a % b,
        "==": lambda: a == b, "~=": lambda: a != b, ">=": lambda: a >= b,
        "<=": lambda: a <= b, ">": lambda: a > b, "<": lambda: a < b,
        "and": lambda: a and b, "or": lambda: a or b,
    }[op]())


class Compiler:
    """Emit a forward-only control-flow graph per handler or timer."""
    def __init__(self, manifest):
        self.manifest = manifest
        self.state, self.constants, self.effects, self.entries = [], [], [], []
        self.functions, self.globals, self.effect_ids = {}, {}, {}
        self.modern = manifest["api"]==2
        self.handlers = [255] * (10 if self.modern else 4)
        self.max_locals = 0
        self.work = 0
        self.line = 1

    def visit(self, line):
        self.line = line
        self.work += 1
        require(self.work <= 16384, line, "compile-time expansion exceeds 16384 visits")

    def operands(self, value, line):
        if value.number is None:
            return value.code
        if value.number not in self.constants:
            require(len(self.constants) < 32, line, "constant pool exceeds 32 entries")
            self.constants.append(value.number)
        return (("CONST", self.constants.index(value.number)),)

    def value(self, node, env, depth=0):
        kind, args, line = node.kind, node.args, node.line
        self.visit(line)
        require(depth < 32, line, "expression tree exceeds 32 levels")
        if kind in ("int", "bool"):
            return Value(kind, args[0])
        if kind == "string":
            return Value("int", material(args[0], line))
        if kind == "name":
            if self.modern and args[0].startswith("game.blocks."):
                return Value("int",material("blockcraft:"+args[0][12:],line))
            require(args[0] in env, line, f"unknown variable or field {args[0]!r}")
            require(env[args[0]].kind != "event", line, "read the event.block field")
            return env[args[0]]
        if kind == "query":
            name, params = args
            if self.modern and name in WORLD:
                opcode, n = WORLD[name]
                require(len(params)==n,line,f"{name} expects {n} integers")
                code = ()
                for param in params:
                    code += self.operands(typed(self.value(param,env,depth+1),"int",line),line)
                return Value("bool" if opcode in ("WET","SOLID","WATER") else "int",None,code+((opcode,0),))
            if name == "opensp.blocks.id":
                require(len(params) == 1, line, "blocks.id expects one block identifier")
                return Value("int", material(literal(params[0]), line))
            require(name in READ and not params, line, f"unsupported query or arguments {name}")
            return Value("int", None, (READ[name],))
        op = args[0]
        a = self.value(args[1], env, depth + 1)
        if kind == "unary":
            typed(a, "bool" if op == "not" else "int", line)
            if a.number is not None:
                return Value(a.kind, int(not a.number) if op == "not" else i32(-a.number))
            return Value(a.kind, None, a.code + (("NOT" if op == "not" else "NEG", 0),))
        b = self.value(args[2], env, depth + 1)
        if op in ("and", "or"):
            typed(a, "bool", line)
        elif op not in ("==", "~="):
            typed(a, "int", line)
        typed(b, a.kind, line)
        result = "bool" if BINARY[op][0] <= 3 else "int"
        require(op not in ("//", "%") or b.number != 0, line, "division by zero")
        if a.number is not None and b.number is not None:
            return Value(result, fold(op, a.number, b.number))
        return Value(result, None, self.operands(a, line) + self.operands(b, line)
                     + ((BINARY[op][1], 0),))

    def fixed(self, node, env):
        v = self.value(node, env)
        require(v.number is not None, node.line, "expected a compile-time constant")
        return v

    def entry(self, name, line, timer=False):
        require(name in self.functions, line, f"unknown callback {name!r}")
        param = self.functions[name].args[1]
        require(not timer or not param, line, "timer callback must take no arguments")
        if name not in self.entries:
            require(len(self.entries) < 8, line, "more than eight entry points")
            self.entries.append(name)
        return self.entries.index(name)

    def declare(self, nodes):
        names = set()
        for node in nodes:
            kind, args, line = node.kind, node.args, node.line
            if kind in ("config", "state", "function"):
                name = args[0]
                require(name not in names, line, f"duplicate declaration {name!r}")
                names.add(name)
            if kind == "config":
                for key, val in args[1].items():
                    self.globals[name + "." + key] = self.fixed(val, self.globals)
            elif kind == "state":
                value = self.fixed(args[1], self.globals)
                require(len(self.state) < 16, line, "runtime state exceeds 16 words")
                self.globals[name] = Value(value.kind, None, (("STATE", len(self.state)),))
                self.state.append(value.number)
            elif kind == "function":
                self.functions[name] = node
            elif kind == "effect":
                require(len(args) == 4, line, "define_effect expects id, block, RGB555, first shade")
                key = literal(args[0])
                prefix = self.manifest["id"].split(":")[0] + ":"
                require(len(key) <= 31 and RESOURCE.fullmatch(key) and key.startswith(prefix), line,
                        f"invalid effect identifier, use namespace {prefix}")
                require(key not in self.effect_ids, line, f"duplicate effect {key}")
                block = material(literal(args[1]), line)
                colour, shade = [typed(self.fixed(p, self.globals), "int", line).number
                                 for p in args[2:]]
                require(block and 0 <= colour < 32768 and 0 <= shade < 12, line,
                        "use a non-air block, RGB555 0..32767 and shade 0..11")
                require(len(self.effects) < 4, line, "more than four effects")
                self.effect_ids[key] = len(self.effects)
                self.effects.append((block, shade, colour))
        for node in nodes:
            if node.kind == "event":
                event, target = node.args
                if self.modern and ":" not in event:
                    event = "blockcraft:"+event
                valid = ["blockcraft:" + e for e in EVENTS[:len(self.handlers)]]
                require(event in valid, node.line, f"unknown event {event!r}")
                index = valid.index(event)
                require(self.handlers[index] == 255, node.line, f"duplicate subscription {event}")
                self.handlers[index] = self.entry(target, node.line)
        require(self.entries, 1, "register at least one event callback")
        self.names = names

    def emit(self, op, arg=0):
        require(len(self.code) < 64, self.line, "handler exceeds 64 instructions including RET")
        self.code.append((op, arg))
        return len(self.code) - 1

    def push(self, value, line):
        for op, arg in self.operands(value, line):
            self.emit(op, arg)

    def patch(self, branch):
        self.code[branch] = self.code[branch][0], len(self.code)

    def call(self, name, args, env, line, chain, slots):
        if name in self.functions:
            require(not args, line, "named helper calls have no arguments")
            require(name not in chain, line, f"recursive call to {name}")
            require(len(chain) < 8, line, "inlining depth exceeds 8")
            _, param, body = self.functions[name].args
            require(not param, line, "event callbacks cannot be called as helpers")
            self.block(body, self.globals, chain + [name], slots)
        elif self.modern and name in ("game.world.setBlock","game.world.removeBlock"):
            n = 4 if name.endswith(".setBlock") else 3
            require(len(args)==n,line,f"{name} expects {n} integers")
            for node in args:
                self.push(typed(self.value(node,env),"int",line),line)
            self.emit("SET" if n==4 else "REMOVE")
        elif name == "opensp.graphics.set_effect":
            require(len(args) == 2, line, "set_effect expects id and boolean")
            key = literal(args[0])
            require(key in self.effect_ids, line, f"unknown effect {key}")
            self.push(typed(self.value(args[1], env), "bool", line), line)
            self.emit("EFFECT", self.effect_ids[key])
        elif name in ("opensp.scheduler.every", "opensp.scheduler.after"):
            require(len(args) == 2, line, "timer expects ticks and a quoted function name")
            delay = typed(self.value(args[0], env), "int", line)
            require(delay.number is None or 1 <= delay.number <= 65535, line,
                    "timer delay must be 1..65535 ticks")
            target = self.entry(literal(args[1]), line, timer=True)
            self.push(delay, line)
            self.emit(name.split(".")[-1].upper(), target)
        else:
            require(False, line, f"unsupported function {name!r}")

    def block(self, body, parent, chain, slots):
        env = parent.copy()
        for stmt in body:
            line, args = stmt.line, stmt.args
            self.visit(line)
            if stmt.kind == "if":
                branches, fallback = args
                exits = []
                for i, (condition, branch) in enumerate(branches):
                    self.push(typed(self.value(condition, env), "bool", condition.line), line)
                    skip = self.emit("JZ")
                    self.block(branch, env, chain, slots)
                    if i + 1 < len(branches) or fallback:
                        exits.append(self.emit("JMP"))
                    self.patch(skip)
                self.block(fallback, env, chain, slots)
                for index in exits:
                    self.patch(index)
            elif stmt.kind == "for":
                var, low, high, step, loop = args
                require(var not in env and var not in self.names, line, "loop variable shadows a name")
                a, b, s = (typed(self.fixed(v, env), "int", line).number for v in (low, high, step))
                require(s, line, "zero loop step")
                values = range(a, b + (1 if s > 0 else -1), s)
                require(1 <= len(values) <= 16, line, "for requires 1..16 iterations")
                for x in values:
                    self.visit(line)
                    self.block(loop, {**env, var: Value("int", x)}, chain, slots)
            elif stmt.kind == "call":
                self.call(*args, env, line, chain, slots)
            else:
                key, expr = args
                v = self.value(expr, env)
                if stmt.kind == "local":
                    require(key not in env and key not in self.names, line, f"shadowed name {key}")
                    require(slots < 16, line, "more than 16 live locals")
                    env[key] = Value(v.kind, None, (("LOCAL", slots),))
                    slots += 1
                    self.max_locals = max(self.max_locals, slots)
                dest = env.get(key)
                require(dest and dest.code and dest.code[0][0] in ("LOCAL", "STATE"), line,
                        f"unknown or read-only variable {key!r}")
                typed(v, dest.kind, line)
                self.push(v, line)
                op, index = dest.code[0]
                self.emit("SAVE" if op == "STATE" else "STORE", index)

    def function(self, name):
        f = self.functions[name]
        _, param, body = f.args
        env = self.globals.copy()
        if param:
            require(param not in self.names, f.line, f"event parameter shadows {param}")
            if self.modern:
                for i,axis in enumerate("xyz"):
                    env[param+"."+axis]=Value("int",None,(("COORD",i),))
            env[param + ".block"] = Value("int", None, (("BLOCK", 0),))
            env[param] = Value("event")  # reserve the parameter name
        self.code = []
        self.line = f.line
        self.block(body, env, [name], 0)
        self.emit("RET")
        return self.code

    def compile(self, nodes):
        self.declare(nodes)
        # Appending a newly resolved timer target extends the same worklist.
        functions = [self.function(name) for name in self.entries]
        require(sum(map(len, functions)) <= 240, self.line, "program exceeds 240 instructions")
        # Type-check dead helpers too. Discard their instructions and resource counts.
        constants, nlocals = self.constants, self.max_locals
        unused = [name for name in self.functions if name not in self.entries]
        for name in unused:
            self.constants, self.entries = [], []
            self.function(name)
        try:
            return bytecode.assemble(self.manifest, constants, self.state, nlocals,
                                     self.effects, self.handlers, functions)
        except ValueError as exc:
            raise ValueError(f"init.lua:{self.line}: {exc}") from None


def compile_mod(folder):
    folder = Path(folder)
    path, src = folder / "manifest.json", folder / "init.lua"
    for file in (path, src):
        if file.is_symlink() or not file.is_file():
            raise ValueError(f"{file}: expected a regular file, no symlinks")
    manifest = modpack.source(path, 4096)
    try:
        bytecode.manifest(manifest)
    except ValueError as exc:
        raise ValueError(f"{path}: {exc}") from None
    data = modpack.read(src, 32768)
    try:
        parser = Parser(data.decode("utf-8"))
        parser.modern = manifest["api"]==2
    except UnicodeDecodeError as exc:
        line = data[:exc.start].count(b"\n") + 1
        raise ValueError(f"{src}:{line}: expected UTF-8") from None
    compiler = Compiler(manifest)
    try:
        return compiler.compile(parser.parse())
    except RecursionError:
        raise ValueError(f"init.lua:{parser.line}: source nested too deeply") from None


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest="action", required=True)
    c = commands.add_parser("compile", help="compile manifest.json and init.lua")
    c.add_argument("folder")
    c.add_argument("-o", "--output", required=True)
    c.add_argument("--force", action="store_true", help="replace an existing output")
    commands.add_parser("disasm", help="verify and disassemble a script").add_argument("file")
    args = cli.parse_args()
    try:
        if args.action == "compile":
            data = compile_mod(args.folder)
            report = bytecode.describe(data)
            modpack.write(args.output, data, [], args.force, ".ospk")
            print(report)
        else:
            print(bytecode.describe(modpack.read(args.file, modpack.SLOT), disasm=True))
    except (OSError, ValueError) as exc:
        cli.error(str(exc))


if __name__ == "__main__":
    main()
