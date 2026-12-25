#!/usr/bin/env python3
"""Scripts of ours for the replay harness (docs/HOOK.md, "Scripts of ours"): a
script the game has, with the calls a text file lists instead of its states, or
before them.

  scriptmake.py check TEXT        the file read, and what's in it counted
  scriptmake.py write TEXT DIR    the script made from the player's own and
                                  written under DIR, where the game finds it
                                  instead of its archives' (docs/FORMATS.md,
                                  "Which copy wins")
  scriptmake.py test TEXT...      the scripts made, and each state run as i386
                                  code, by the port's machine for it and as
                                  the port's C: the three must do the same

The text goes in the repository, the script made of it doesn't: it keeps the
original's slots, which the menus ask for the game's options, and with `beside`
all of the original's code.

A line of the text:

  over PATH                       first: the script to replace, by its path in
                                  the archives; or
  beside PATH                     the script to add to: the calls are made as the
                                  game calls its states, whichever it's in, and
                                  the state goes on as it was
  NATIVE(ARGS)                    a native called. NATIVE is #INDEX, its
                                  registration index, with a name before it for
                                  who reads it: SetAlly#553
  OBJECT.NATIVE(ARGS)             with the hidden first argument (natives
                                  registered with flag 0): a variable, or
                                  mission or unit, the script's own object
  VARIABLE = ...                  its answer kept, in a variable
  VARIABLE = NUMBER
  show PLAYER                     what the answers so far came to, as that
                                  player's money, which the trace holds
  stir                            the same for a unit's script, which has no
                                  player: up to 12 numbers drawn from the
                                  world's generator, which the trace holds too
  wait TICKS                      the rest comes that many ticks later (with
                                  `beside`, that many calls of a state later)
  repeat FROM TO                  the lines up to `end` for each number between
                                  the two, which $ is in them

A variable's first letter says what it holds: @ a player, & an object, which is
held and let go of as the game's scripts do; else a number. An argument is a
number, a variable, "bytes" or L"UTF-16". What a variable is given counts in what
`show` shows: a number as it is, an object or a player by whether there is one.
"""
from __future__ import annotations

import argparse
import functools
import os
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eco  # noqa: E402
import wd  # noqa: E402

# Lost Souls' natives by index: the type helpers (docs/SCRIPTS.md) and what `show` calls
HOLD, RELEASE, SERIALIZE_INT, SERIALIZE_COUNTED, SERIALIZE_PLAYER = 1344, 1345, 8, 1343, 559
SET_MONEY, RANDOM = 557, 5
# How many arguments a native takes where that isn't what it's registered with
TAKES = {356: 3}    # the game's own mistake (docs/SCRIPTS.md)
MAX_SHOWN = 0xFFFFF
STIRRED = 13        # the sum's rest by it is how many numbers `stir` draws
JMP, JE, JNE, JL, JLE = b"\xe9", b"\x0f\x84", b"\x0f\x85", b"\x0f\x8c", b"\x0f\x8e"
CALLING = re.compile(r"(?:([@&]?\w+)\.)?(?:\w*)#(\d+)\((.*)\)$")
SETTING = re.compile(r"([@&]?[A-Za-z_]\w*)\s*=\s*(.*)$")
ARGUMENT = re.compile(r'\s*(L?"[^"]*"|-?0x[0-9a-fA-F]+|-?\d+|[@&]?[A-Za-z_]\w*)\s*(?:,|$)')


class TextError(Exception):
    pass


@functools.cache
def registered() -> dict[int, tuple[int, int, str, str | None]]:
    return eco.load_natives()


def takes(native: int) -> int | None:
    """How many arguments a native takes, the object it's called on among
    them; None without make script-bindings. A script that gives another number
    loses its place on the stack."""
    if native in TAKES or native not in registered():
        return TAKES.get(native)
    _, alone, types, _ = registered()[native]
    return len(types.split(",")) - bool(types) + (not alone)


@dataclass
class Maker:
    """The code and the strings as they grow, after the original's."""
    script: eco.Script
    code: bytearray = field(default_factory=bytearray)
    strings: bytearray = field(default_factory=bytearray)
    places: dict[str, int] = field(default_factory=dict)    # a variable's offset from the state's
    calls: int = 0
    parts: int = 1                      # between the waits
    keeps: bool = False                 # the original's states

    def __post_init__(self) -> None:
        self.code += self.script.code
        self.strings += self.script.strings
        self.size = self.script.header
        self.sum = self.word()

    def word(self) -> int:
        self.size += 4
        return self.size - 4

    def place(self, name: str, make: bool = False) -> int:
        if name not in self.places:
            if not make:
                raise TextError(f"{name} was given nothing yet")
            self.places[name] = self.word()
        return self.places[name]

    def string(self, text: bytes) -> int:
        """Where the text is in the strings, a zero word before it as in the game's."""
        while len(self.strings) % 4:
            self.strings += b"\0"
        self.strings += bytes(4)
        at = len(self.strings)
        self.strings += text
        return at

    def call(self, native: int) -> None:
        self.code += b"\xe8"
        self.script.native_relocs.append((len(self.code), native))
        self.code += bytes(4)

    # The port's machine for the scripts' code (port/runtime/eco_machine.h)
    # takes the compiler's instructions and no others, so ours are those: a
    # value goes to the stack and to a variable by a register.
    def load(self, value: int) -> None:
        self.code += b"\xb8" + struct.pack("<I", value & 0xFFFFFFFF)           # mov eax, value

    def keep(self, at: int) -> None:
        self.code += b"\x89\x86" + struct.pack("<I", at)                      # mov [esi + at], eax

    def take(self, at: int) -> None:
        self.code += b"\x8b\x86" + struct.pack("<I", at)                      # mov eax, [esi + at]

    def push_place(self, at: int) -> None:
        self.take(at)
        self.code += b"\x50"

    def jump(self, how: bytes, to: int | None = None) -> int:
        """A jump, by its instruction's bytes; to a place further on if there's none yet: `land`."""
        self.code += how + struct.pack("<i", 0 if to is None else to - len(self.code) - len(how) - 4)
        return len(self.code)

    def land(self, jumped: int) -> None:
        """What JUMPED jumps to is here."""
        struct.pack_into("<i", self.code, jumped - 4, len(self.code) - jumped)

    def push(self, argument: str) -> None:
        if argument.endswith('"'):
            wide = argument.startswith("L")
            chars = argument[2 if wide else 1:-1]
            at = self.string((chars + "\0").encode("utf-16-le" if wide else "latin-1"))
            self.script.string_relocs.append(len(self.code) + 1)
            self.load(at)
            self.code += b"\x50"
        elif argument in ("mission", "unit"):
            self.code += b"\x53"                    # push ebx: the owner
        elif re.match(r"-?\d", argument):
            self.load(int(argument, 0))
            self.code += b"\x50"
        else:
            self.push_place(self.place(argument))

    def native(self, text: str) -> None:
        m = CALLING.match(text)
        if not m:
            raise TextError(f"neither a call nor a number: {text}")
        arguments: list[str] = []
        at = 0
        while at < len(m[3]):
            a = ARGUMENT.match(m[3], at)
            if not a:
                raise TextError(f"an argument: {m[3][at:]}")
            arguments.append(a[1])
            at = a.end()
        given, taken = len(arguments) + bool(m[1]), takes(int(m[2]))
        if taken is not None and given != taken:
            raise TextError(f"native {m[2]} takes {taken} arguments, the object's among them, and is given {given}")
        for argument in reversed(arguments):
            self.push(argument)
        if m[1]:
            self.push(m[1])
        self.call(int(m[2]))
        self.calls += 1

    def count(self) -> None:
        """eax into the sum: sum = sum * 31 + eax."""
        self.code += b"\x50"                                        # push eax
        self.load(31)
        self.code += b"\xf7\xae" + struct.pack("<I", self.sum)      # imul dword [esi + sum]
        self.code += b"\x59\x03\xc1"                                # pop ecx; add eax, ecx
        self.keep(self.sum)

    def give(self, name: str, text: str) -> None:
        if re.fullmatch(r"-?(0x[0-9a-fA-F]+|\d+)", text):
            self.load(int(text, 0))
        else:
            self.native(text)
        at = self.place(name, True)
        if name[0] == "&":                          # the new one held, the old one let go of
            self.code += b"\x50\x50"
            self.call(HOLD)
            self.push_place(at)
            self.call(RELEASE)
            self.code += b"\x58"
        self.keep(at)
        if name[0] in "@&":                         # whether there is one: -1 or 0
            self.code += b"\x3d" + bytes(4)                         # cmp eax, 0
            none = self.jump(JE)
            self.load(-1)
            self.land(none)
        self.count()

    def show(self, player: str) -> None:
        self.take(self.sum)
        self.code += b"\x25" + struct.pack("<I", MAX_SHOWN) + b"\x50"    # and eax; push eax
        self.push(player)
        self.call(SET_MONEY)

    def stir(self) -> None:
        self.take(self.sum)
        self.code += b"\x25\xff\xff\xff\x7f\x99"                    # and eax, 0x7fffffff; cdq
        self.code += b"\xb9" + struct.pack("<I", STIRRED)           # mov ecx, STIRRED
        self.code += b"\xf7\xf9\x52"                                # idiv ecx; push edx, the rest
        again = len(self.code)
        self.code += b"\x58\x83\xe8\x01\x3d" + bytes(4)               # pop eax; sub eax, 1; cmp eax, 0
        enough = self.jump(JL)
        self.code += b"\x50"
        self.push("2")
        self.call(RANDOM)
        self.jump(JMP, again)
        self.land(enough)

    def begin(self) -> int:
        at = len(self.code)
        self.code += b"\x55\x89\xe5\x56\x53\x51\x8b\x75\x08\x8b\x5e\xf4\x57\x8b\x7e\x04"
        return at

    def end(self) -> None:
        self.code += b"\x5f\x59\x5b\x5e\x5d\xc2\x04\x00"

    def ours(self, function: int) -> None:
        """A function of the script's own called, with the variables."""
        self.code += b"\x56\xe8" + struct.pack("<i", function - len(self.code) - 6)

    def done(self) -> eco.Script:
        """The script, once its states are in: the slots that let go of the
        variables and save them do so with ours too."""
        s = self.script
        letting_go = self.begin()
        if self.keeps and s.handlers[0].code:
            self.ours(s.handlers[0].code)
        for name, at in self.places.items():
            if name[0] == "&":
                self.push_place(at)
                self.call(RELEASE)
        self.end()
        saving = self.begin()
        kinds = {at: name[0] for name, at in self.places.items()}
        if self.keeps:
            self.ours(s.handlers[1].code)
        for at in range(s.header if self.keeps else 0, self.size, 4):
            self.code += b"\x8d\x86" + struct.pack("<I", at) + b"\x50"      # lea eax, [esi + at]; push eax
            self.call({"@": SERIALIZE_PLAYER, "&": SERIALIZE_COUNTED}.get(kinds.get(at, ""), SERIALIZE_INT))
        self.end()
        s.handlers[0].code, s.handlers[1].code = letting_go, saving
        s.header, s.code, s.strings = self.size, bytes(self.code), bytes(self.strings)
        eco.validate(s, "ours")
        return s


def lines(path: Path) -> list[tuple[int, str]]:
    """The text's lines with their numbers, the repeated ones each time."""
    out: list[tuple[int, str]] = []
    repeated: list[tuple[int, str]] | None = None
    numbers = range(0)
    for n, line in enumerate(path.read_text().splitlines(), 1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        words = line.split()
        if words[0] == "repeat" and len(words) == 3:
            repeated, numbers = [], range(int(words[1]), int(words[2]) + 1)
        elif line == "end" and repeated is not None:
            out += [(at, text.replace("$", str(i))) for i in numbers for at, text in repeated]
            repeated = None
        else:
            (out if repeated is None else repeated).append((n, line))
    if repeated is not None:
        raise TextError(f"{path.name}: a repeat without its end")
    return out


def first_line(path: Path) -> tuple[str, str]:
    """over or beside, and the script's path."""
    words = lines(path)[0][1].split(None, 1) if lines(path) else []
    if len(words) != 2 or words[0] not in ("over", "beside"):
        raise TextError(f"{path.name}: its first line is neither over PATH nor beside PATH")
    return words[0], words[1].strip()


def put_line(maker: Maker, line: str) -> None:
    words = line.split()
    if words[0] == "show" and len(words) == 2:
        maker.show(words[1])
    elif line == "stir":
        maker.stir()
    elif m := SETTING.match(line):
        maker.give(m[1], m[2])
    else:
        maker.native(line)


def parts(path: Path) -> list[tuple[list[tuple[int, str]], int]]:
    """The lines between the waits, each part with the ticks after it."""
    out: list[tuple[list[tuple[int, str]], int]] = []
    part: list[tuple[int, str]] = []
    for n, line in lines(path)[1:]:
        if m := re.fullmatch(r"wait\s+(\d+)", line):
            out.append((part, int(m[1])))
            part = []
        else:
            part.append((n, line))
    return [*out, (part, 20)]


def make(path: Path, original: bytes) -> tuple[eco.Script, Maker]:
    maker = Maker(eco.parse(original), keeps=first_line(path)[0] == "beside")
    s = maker.script
    all_parts = parts(path)
    maker.parts = len(all_parts)

    def put(part: list[tuple[int, str]]) -> None:
        for n, line in part:
            try:
                put_line(maker, line)
            except (TextError, ValueError) as e:
                raise TextError(f"{path.name}:{n}: {e}") from None

    if maker.keeps:
        # a function of ours before each of the states: the part that's next, when its wait is over
        following, waiting = maker.word(), maker.word()
        ours = maker.begin()
        maker.take(waiting)
        maker.code += b"\x3d" + bytes(4)                             # cmp eax, 0
        over = maker.jump(JLE)
        maker.code += b"\x83\xe8\x01"                                # sub eax, 1
        maker.keep(waiting)
        out = [maker.jump(JMP)]
        maker.land(over)
        for i, (part, ticks) in enumerate(all_parts):
            maker.take(following)
            maker.code += b"\x3d" + struct.pack("<I", i)             # cmp eax, i
            other = maker.jump(JNE)
            put(part)
            maker.load(i + 1)
            maker.keep(following)
            maker.load(ticks)
            maker.keep(waiting)
            out.append(maker.jump(JMP))
            maker.land(other)
        for at in out:
            maker.land(at)
        maker.end()
        states = []
        for state in s.entries:
            states.append(maker.begin())
            maker.ours(ours)
            maker.ours(state)
            maker.end()
    else:
        states = []
        for i, (part, ticks) in enumerate([*all_parts, ([], 20)]):
            states.append(maker.begin())
            put(part)
            maker.load(min(i + 1, len(all_parts)))
            maker.keep(0)               # the first word: the state that's next
            maker.load(ticks)           # the answer: the wait
            maker.end()
        # the original's events go, but the two that answer the menus
        s.table = [code if i in (8, 9) else 0 for i, code in enumerate(s.table)]
    s.entries = states
    return maker.done(), maker


def original(name: str) -> tuple[wd.Header, bytes, list[str]]:
    """The game's own script of that path, the one it would take (the last
    archive's), a header with its name in the menus, its kind and its id, by
    which the menus and the saved games know it, and every path that id is
    held at: the skirmish's game types are in two directories."""
    want = name.replace("/", "\\").lower().encode("latin-1")
    scripts = [(e, data) for _, e, data in wd.members(lambda path: path.lower().endswith(eco.ENDING.encode()))]
    found = [(e, data) for e, data in scripts if e.path.lower() == want]
    if not found:
        raise TextError(f"the game has no {name}")
    e, data = found[-1]
    paths = {other.path.lower() for other, _ in scripts if other.id == e.id and e.id} | {want}
    header = wd.Header(e.flags & (wd.NAME | wd.VALUE | wd.ID), e.name, e.value, e.id)
    return header, data, sorted(path.decode("latin-1").replace("\\", "/") for path in paths)


def write(path: Path, directory: Path) -> tuple[list[Path], Maker]:
    header, data, names = original(first_line(path)[1])
    script, maker = make(path, data)
    out = [directory / name for name in names]
    for file in out:
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(header.pack() + script.pack())
    return out, maker


def test(texts: list[Path]) -> None:
    """Every state of the texts' scripts run as i386 code, by the port's
    machine and as the port's translation, and compared (eco_c.py test)."""
    import eco_c
    ours = [("ours", f"{text.stem}\\{name.rpartition(chr(92))[2]}", make(text, original(name)[1])[0].pack())
            for text in texts for name in [first_line(text)[1]]]
    setattr(wd, "files", lambda ending: iter(ours))
    eco_c.cmd_test(argparse.Namespace(only=None, seeds=32, j=os.cpu_count() or 4))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("check", "write"):
        s = sub.add_parser(name)
        s.add_argument("text", type=Path)
        if name == "write":
            s.add_argument("directory", type=Path)
    sub.add_parser("test").add_argument("texts", type=Path, nargs="+", metavar="TEXT")
    args = ap.parse_args()
    try:
        if args.cmd == "test":
            test(args.texts)
            return 0
        if args.cmd == "write":
            out, maker = write(args.text, args.directory)
        else:
            out, (_, maker) = [args.text], make(args.text, original(first_line(args.text)[1])[1])
    except (TextError, eco.FormatError) as e:
        print(f"scriptmake: {e}", file=sys.stderr)
        return 1
    print(f"scriptmake: {', '.join(map(str, out))}: {maker.calls} calls in {maker.parts} parts")
    return 0


if __name__ == "__main__":
    sys.exit(main())
