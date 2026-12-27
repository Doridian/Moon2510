#!/usr/bin/env python3
"""What the port's link does for a Mac (tools/macho.py, port_link.py's Mac): the assembler's text and the
linker's words anywhere, and on a Mac a program of small objects, their names weakened, wrapped and absent."""
from __future__ import annotations

import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mac  # noqa: E402
import macho  # noqa: E402
import port_link  # noqa: E402

SAID = """Undefined symbols for architecture arm64:
  "_first", referenced from:
      _main in a.o
  "__ZN1A1bEv", referenced from:
      _main in a.o
ld: symbol(s) not found for architecture arm64
"""
# One file calls `asked`, which goes to the other's __wrap_asked, and that calls the first's own
USES = """extern "C" int asked(int); extern "C" __attribute__((weak)) void nobody_has_it();
extern "C" int asked_here(); extern "C" int twice() { return 1; }
int main() { return asked(1) == 111 && !nobody_has_it && twice() == 2 && asked_here() ? 0 : 1; }"""
HAS = """extern "C" int asked(int n) { return n + 10; }"""
WRAPS = """extern "C" int __real_asked(int); extern "C" int __wrap_asked(int n) { return __real_asked(n) + 100; }
extern "C" int twice() { return 2; } extern "C" int asked_here() { return 1; }"""


def text() -> None:
    written = port_link.Mac.written(".globl name\nname: .quad other + 8\n b other\n")
    assert ".globl _name" in written and "_name: .quad _other + 8" in written and "b _other" in written, written
    assert port_link.Mac.undefined(SAID) == {"first", "_ZN1A1bEv"}, port_link.Mac.undefined(SAID)


def objects() -> None:
    with tempfile.TemporaryDirectory() as made:
        out = Path(made)
        for name, source in (("uses", USES), ("has", HAS), ("wraps", WRAPS)):
            (out / f"{name}.cpp").write_text(source)
            subprocess.run([mac.CXX, "-c", out / f"{name}.cpp", "-o", out / f"{name}.o"], check=True)
        assert macho.may_be_absent((out / "uses.o").read_bytes()) == {"nobody_has_it"}
        for name, weak in (("uses", "twice"), ("wraps", "")):
            macho.change(out / f"{name}.o", out / f"{name}.o", weak, ["asked"])
        subprocess.run([mac.CXX, "-Wl,-U,_nobody_has_it", *(out / f"{n}.o" for n in ("uses", "has", "wraps")), "-o", out / "program"], check=True)
        assert subprocess.run([out / "program"], check=False).returncode == 0


text()
if mac.HERE:
    objects()
print("macho: ok" if mac.HERE else "macho: the text ok; the objects only on a Mac")
