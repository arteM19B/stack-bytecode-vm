import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, "scripts")
from asm import assemble

VM = os.environ.get("VM", "./vm")
MODES = ("mark-sweep", "copying", "ref-counting")


def invoke(code, *flags):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d, "test.bc")
        path.write_bytes(code)
        return subprocess.run([VM, *flags, path], capture_output=True, text=True, timeout=10)


class TestVM(unittest.TestCase):
    def check(self, source, output="", error="", modes=MODES, size=1024):
        code = assemble(source.replace(";", "\n"))
        for mode in modes:
            with self.subTest(mode=mode, source=source[:60]):
                r = invoke(code, "--gc=" + mode, f"--heap-size={size}")
                self.assertEqual(r.returncode, int(bool(error)), r.stderr)
                self.assertEqual(r.stdout, output)
                if error:
                    self.assertIn(error, r.stderr)
                else:
                    self.assertEqual(r.stderr, "")

    def test_math(self):
        for op, result in zip("ADD SUB MUL DIV MOD EQ LT GT".split(),
                              ["-4", "-10", "-21", "-2", "-1", "false", "true", "false"]):
            self.check(f"CONST -7;CONST 3;{op};PRINT;HALT", result + "\n")
        self.check("CONST -2147483648;PRINT;CONST 2147483647;PRINT;HALT",
                   "-2147483648\n2147483647\n")

    def test_control(self):
        self.check(Path("examples/countdown.asm").read_text(), "3\n2\n1\n")
        self.check("TRUE;NOT;DUP;STORE 63;POP;LOAD 63;FALSE;EQ;PRINT;LOAD 2;PRINT;HALT",
                   "true\nnil\n")

    def test_graph(self):
        self.check(Path("examples/demo.asm").read_text(), "42\n")
        self.check("NEW;DUP;STORE 1;NEW;DUP;CONST 5;SET 1;SET 0;" +
                   "NEW;POP;" * 60 + "LOAD 1;GET 0;GC;LOAD 1;GET 0;EQ;PRINT;"
                   "LOAD 1;GET 0;NIL;STORE 1;GET 1;PRINT;HALT", "true\n5\n", size=384)
        self.check("NEW;DUP;DUP;SET 0;DUP;NIL;SET 0;POP;NEW;PRINT;HALT",
                   "<object>\n", size=128)

    def test_cycles(self):
        source = Path("examples/cycle.asm").read_text()
        self.check(source, "<object>\n", modes=MODES[:2], size=128)
        self.check(source, error="out of heap", modes=MODES[2:], size=64)

    def test_errors(self):
        for code, error in [
            ("POP", "underflow"), ("TRUE;" * 1025, "overflow"),
            ("CONST 0;JZ end;end:;HALT", "boolean"), ("TRUE;NIL;ADD", "integers"),
            ("NIL;GET 0", "object"), ("NEW;" * 32, "out of heap"),
            ("CONST 5;CONST 0;DIV", "zero"), ("CONST 0;CONST 0;MOD", "zero"),
            ("CONST 2147483647;CONST 1;ADD", "integer overflow"),
            ("CONST -2147483648;CONST -1;DIV", "integer overflow"),
            ("CONST 999999;DUP;MUL", "integer overflow"), ("NIL", "missing HALT")
        ]:
            self.check(code, error=error)

    def test_metrics(self):
        code = assemble("NEW\nPOP\n" * 300 + "GC\nHALT")
        for mode in MODES:
            with tempfile.TemporaryDirectory() as d:
                out, hist = Path(d, "m.csv"), Path(d, "p.csv")
                r = invoke(code, "--gc=" + mode, "--heap-size=960",
                           f"--csv={out}", f"--pauses={hist}")
                self.assertEqual(r.returncode, 0, r.stderr)
                m = next(csv.DictReader(out.read_text().splitlines()))
                samples = [int(x["ns"]) for x in csv.DictReader(hist.read_text().splitlines())
                           for _ in range(int(x["count"]))]
                self.assertEqual(int(m["instructions"]), 602)
                self.assertEqual(int(m["freed"]), 300)
                self.assertEqual(int(m["reserved_bytes"]), 960)
                self.assertEqual(int(m["pause_count"]), len(samples))
                self.assertEqual(int(m["p95_ns"]), samples[(len(samples)*95-1)//100])
                self.assertEqual(int(m["max_ns"]), samples[-1])
                self.assertEqual(int(m["stw_ns"]) + int(m["cascade_ns"]), sum(samples))
                if mode == "ref-counting":
                    self.assertEqual(int(m["cascades"]), 300)
                    self.assertEqual(int(m["collections"]), 0)
                else:
                    self.assertEqual(int(m["collections"]), 30 if mode == "copying" else 15)

    def test_loader(self):
        data = assemble("CONST 1\nHALT")
        for code in (b"", data[:-1], data + b"x", b"BAD!" + data[4:],
                     data[:-3] + b"\xff\0\0", data[:-5] + b"\1" + data[-4:],
                     assemble("LOAD 0")[:-2] + b"\x40\0",
                     assemble("x:\nJMP x")[:-2] + b"\1\0"):
            self.assertEqual(invoke(code).returncode, 2)
        for flag in ("--heap-size=-1", "--heap-size=0", "--gc=unknown"):
            self.assertEqual(invoke(data, flag).returncode, 2)

    def test_assembler(self):
        for code in ("", "NO", "GET 2", "STORE 64", "HALT 0", "JZ missing",
                     "CONST 2147483648", "a:\na:\nHALT", "JMP x\nx:"):
            self.assertRaises(ValueError, assemble, code)


if __name__ == "__main__":
    unittest.main(verbosity=2)
