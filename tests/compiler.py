"""Regression tests for the isolated Lua front end and its OSVM output."""
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import ospc
from bytecode import describe, parse


def load(body):
    return 'opensp.events.on("blockcraft:world_loaded", function()\n' + body + '\nend)'


class CompilerTests(unittest.TestCase):
    def setUp(self):
        (ROOT / "build").mkdir(exist_ok=True)
        temp = tempfile.TemporaryDirectory(dir=ROOT / "build")
        self.addCleanup(temp.cleanup)
        self.mod = Path(temp.name)
        self.manifest = self.mod / "manifest.json"
        self.init = self.mod / "init.lua"
        self.meta = dict(id="test:pack", name="Test", author="Tester", api=1,
                         version="1.0.0", type="script")
        self.manifest.write_text(json.dumps(self.meta))

    def compile(self, text):
        self.init.write_bytes(text.encode("utf-8"))
        return ospc.compile_mod(self.mod)

    def reject(self, source, why=r"init\.lua:[0-9]+:"):
        with self.assertRaisesRegex(ValueError, why):
            self.compile(source)

    def test_examples(self):
        for folder, color, timer, ticks in (("pulse", 0x7c1f, "EVERY", 120),
                                            ("signal", 0x33ff, "AFTER", 45)):
            src = ROOT / "mods" / folder
            pack = ospc.compile_mod(src)
            self.assertEqual(ospc.compile_mod(src), pack)
            meta, functions, words, effects = parse(pack)
            self.assertEqual(meta["id"], "glitchr." + folder)
            self.assertEqual(effects, [(11, 3, color)])
            self.assertIn(ticks, words)
            self.assertIn((timer, 1), functions[0])
            self.assertIn("EFFECT", describe(pack, disasm=True))
            self.assertTrue(any(op == "JZ" for fn in functions for op, _ in fn))

    def test_determinism_and_elimination(self):
        src = "local x = 1\n" + load("x = x + 1")
        a = self.compile(src)
        self.manifest.write_text(json.dumps(self.meta, sort_keys=True, indent=2))
        b = self.compile("-- heading\r\nfunction unused() x = x - 5 end\n" + src)
        self.assertEqual(a, b)
        c = self.compile(src.replace("x + 1", "x + 2"))
        self.assertNotEqual(a, c)

    def test_fold(self):
        src = """
        local cfg = { a = 0x7fffffff + 1, b = -7 // 2, c = 7 % -2, }
        local x = cfg.a // -1
        local y = cfg.b
        local z = cfg.c
        local q = not false and 1 + 2 * 3 == 7 or false
        local mat = opensp.blocks.id('blockcraft:lantern')
        """ + load("local tmp = (5 + 2) * 4")
        _, functions, words, _ = parse(self.compile(src))
        self.assertEqual(words, (28, -2147483648, -4, -1, 1, 11))
        self.assertEqual(functions[0], [("CONST", 0), ("STORE", 0), ("RET", 0)])

    def test_scopes_and_expansion(self):
        src = """
        local x = 1
        function inc()
            local a = x + 3
            x = a
        end
        function start()
            local c = opensp.player.x()
            for i = 3, 1, -1 do
                if c == i then inc()
                elseif c > i then x = i
                else x = 0 end
            end
        end
        opensp.events.on("blockcraft:world_loaded", start)
        """
        pack = self.compile(src)
        _, functions, words, _ = parse(pack)
        self.assertEqual(len(functions), 1)
        self.assertEqual(pack[128+9], 2)
        self.assertEqual(functions[0].count(("STORE", 1)), 3)
        self.assertEqual(words, (3, 0, 2, 1, 1))

    def test_api(self):
        src = """
        local x = 1
        function report()
            x = opensp.player.x() * opensp.player.y() - opensp.player.z()
            x = opensp.player.selected() + opensp.world.time() + opensp.scheduler.ticks()
        end
        opensp.events.on("blockcraft:block_removed", function(e)
            if e.block ~= "blockcraft:air" then opensp.scheduler.after(x, "report") end
        end)
        opensp.events.on("blockcraft:day_changed", report)
        """
        pack = self.compile(src)
        _, functions, _, _ = parse(pack)
        self.assertEqual(pack[144:148], bytes([255, 255, 0, 1]))
        self.assertIn(("AFTER", 1), functions[0])
        self.assertIn(("BLOCK", 0), functions[0])
        self.assertTrue(all((op, 0) in functions[1] for op in ("TIME", "TICKS")))
        self.assertTrue(all(("PLAYER", i) in functions[1] for i in range(4)))

    def test_manifest(self):
        for meta in (dict(id="no-dot"), dict(id="bad:hyphen-"), dict(id="a:b:c"),
                     dict(id="a:" + "x"*30), dict(type="palette"), dict(api=True),
                     dict(name=42), dict(author=""), dict(unknown="x"),
                     dict(version="1.0.256"), dict(requires=["a.b", "a.b"]),
                     dict(requires=["not:a.palette"]), dict(requires=["test.pack"]),
                     dict(requires=["a.b", "a.c", "a.d"])):
            with self.subTest(meta=meta):
                self.manifest.write_text(json.dumps({**self.meta, **meta}))
                self.reject(load(""), r"manifest\.json")
        self.manifest.write_text('{"id":"test:a","id":"test:b"}')
        self.reject(load(""), "duplicate JSON")
        self.manifest.write_text(json.dumps({**self.meta, "requires": ["miami.night"]}))
        self.assertEqual(parse(self.compile(load("")))[0]["requires"], ["miami.night"])

    def test_reject_unsupported(self):
        for body in (
            "while true do end", "repeat until true", "return 42", "goto more",
            "local table = {}", "local f = function() end", "local z = 1.5",
            "local z = 1 / 2", "local z = nil", "local z = 0x100000000",
            "local z = 1e6", "local z = 1local y = 2", "local z = 0x",
            'require("module")', 'os.execute("command")', 'io.open("data")',
            'load("return 1")', "setmetatable(1, 2)", "coroutine.yield()",
            "function f() end", "unknown = 2", "local x = unknown",
            "local x = true; x = 1", "local x = not 1", "local x = true + 2",
            "if 1 then end", "if true == 1 then end", "local x = -7 % 0",
            "local x = opensp.world.time() // (1 - 1)", "local x = opensp.storage.read()",
            "local x = opensp.player.position()", "local x = opensp.player.x(1)",
            'local x = "blockcraft:gold"', "local x = opensp.blocks.id(1)",
            "for i=1,1 do i=2 end", "for i=1,opensp.player.x() do end",
            "for i=1,10,0 do end", "for i=1,17 do end", "for i=1,0 do end",
            "if true then local a = 1 end a = 2", "local x=1; local x=2",
            'opensp.graphics.set_effect("test:missing", true)',
            'opensp.scheduler.every(10, "missing")', "opensp.scheduler.every(10, 20)",
            'opensp.scheduler.after(0, "a")', 'opensp.scheduler.every(65536, "a")',
            "--[[ comment ]]", "local opensp = 1",
        ):
            with self.subTest(body=body):
                self.reject(load(body), r"init\.lua:2:")

    def test_declarations(self):
        for src in (
            'opensp.events.on("bad:world_loaded", function() end)',
            'opensp.events.on("blockcraft:world_loaded", missing)',
            'opensp.events.on("blockcraft:day_changed", function(e) local z=e end)',
            'opensp.graphics.define_effect("wrong:name", "blockcraft:grass", 0, 0)',
            'opensp.graphics.define_effect("test:name", "blockcraft:air", 0, 0)',
            'opensp.graphics.define_effect("test:name", "blockcraft:grass", 32768, 0)',
            'opensp.graphics.define_effect("test:name", "blockcraft:grass", 0, 12)',
            "local x = opensp.player.y()", "local x = 1 local y = x",
            "local t = { a=1, a=2 }", "local x = 1 local x = 2",
            "function f() f() end", "function f() g() end function g() f() end",
            "function f() os.execute('unsafe') end", load(""),
        ):
            with self.subTest(src=src):
                self.reject(src + "\n" + load(""))
        self.reject("local x = true", "at least one event")
        self.reject("function f(e) end " + load('opensp.scheduler.after(5,"f")'), "no arguments")
        self.reject("function f() x = 1 end " + load("local x = 2 f()"), "unknown")
        self.reject("local c={x=1} " + load("c.x = 2"), "read-only")
        self.reject("function f() f() end " + load("f()"), "recursive")

    def test_bounds(self):
        many = "".join(f"local x{i}={i}\n" for i in range(17))
        self.reject(many + load(""), "state exceeds")
        self.reject(load(many), "16 live locals")
        self.reject("local x=1 " + load("for i=1,16 do x=x+1 end"), "64 instructions")
        self.reject("local x=1 " + load("x=" + "x+("*15 + "x+x" + ")"*15), "stack")
        self.reject("local x=1 " + load("x=" + "x+"*40 + "x"), "32 levels")
        self.reject(load("local x = " + "f("*50 + "1" + ")"*50), "nesting")
        self.reject(load("if true then "*20 + "end "*20), "nesting")
        self.reject(load("".join(f"for x{i}=1,16 do " for i in range(6)) + "end "*6),
                    "expansion")
        self.reject(";"*8200, "8192 tokens")
        self.reject("-"*33000, "32768 bytes")
        self.reject("local " + "x"*97 + "=2", "96 characters")
        self.init.write_bytes(b"--\n\xff")
        with self.assertRaisesRegex(ValueError, r"init\.lua:2: expected UTF-8"):
            ospc.compile_mod(self.mod)

    def test_no_symlink_sources(self):
        self.init.symlink_to(self.manifest)
        with self.assertRaisesRegex(ValueError, "no symlinks"):
            ospc.compile_mod(self.mod)

    def test_mutated_source(self):
        # A changed comment or a valid expression can survive mutation.
        # Every result must be a source diagnostic or a verifiable pack.
        example = ROOT / "mods" / "pulse"
        meta = json.loads((example / "manifest.json").read_text())
        text = (example / "init.lua").read_text()
        symbols = ['.', '--', '(', 'end', 'local', '1', '_', '{', '}', '', '%',
                   '\0', 'true', 'function', '"', '*', '/', 'not', '()']
        rng = random.Random(0)
        for _ in range(1500):
            offset = rng.randrange(len(text))
            end = offset + rng.randrange(12)
            variant = text[:offset] + rng.choice(symbols) + text[end:]
            try:
                pack = ospc.Compiler(meta).compile(ospc.Parser(variant).parse())
            except ValueError as exc:
                self.assertRegex(str(exc), r"init\.lua:[0-9]+:")
            else:
                parse(pack)

    def test_cli(self):
        cli = [sys.executable, "-IB", str(ROOT / "tools" / "ospc.py")]
        dst = self.mod / "result.ospk"
        self.compile(load("local a = true"))
        args = cli + ["compile", self.mod, "-o", dst]
        a = subprocess.run(args, capture_output=True, check=True)
        self.assertIn(b"heap 0", a.stdout)
        b = subprocess.run(args, capture_output=True)
        self.assertNotEqual(b.returncode, 0)
        self.assertIn(b"--force", b.stderr)
        c = subprocess.run(cli + ["disasm", dst], capture_output=True, check=True)
        self.assertIn(b"RET", c.stdout)
        self.init.write_text(load("os.execute()"))
        d = subprocess.run(args + ["--force"], capture_output=True)
        self.assertNotEqual(d.returncode, 0)
        self.assertIn(b"init.lua:2:", d.stderr)
        self.assertNotIn(b"Traceback", d.stderr)
        parse(dst.read_bytes())


if __name__ == "__main__":
    unittest.main()
