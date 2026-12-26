#!/usr/bin/env python3
"""The player's input by frame, for the replay harness (docs/REPLAY.md, "Input").

  inputs.py check TSV      the file read, its lines counted
  inputs.py write TSV BIN  written as port/harness/play/input.cpp reads it

A line: the frame (from the first world tick; a tick is a frame, and a paused
game goes on counting), what to do, and to where, separated by tabs. Places are
pixels of the 1024x768 screen that tools/port_replay.py sets up.

  move    X,Y             the cursor put there
  click   X,Y [BUTTON]    and a button (left, right, middle) pressed a frame
                          later and let go of the frame after
  double  X,Y             two clicks in five frames
  drag    X,Y X,Y [BUTTON]  pressed at the first, moved, let go of at the second,
                          in six frames
  key     NAME[+NAME...]  the keys pressed in turn, and let go of the next
                          frame, the last first
  type    TEXT            the keys of a text, two frames each, shift with those
                          that need it
  console TEXT            the same between two of return: the console opened, and
                          the line given
  down    NAME            a key or a button pressed, and
  up      NAME            let go of
  wheel   NOTCHES         the mouse's wheel turned: up above 0, down below
  camera  X,Y,Z,A,B       the camera put, as by E2150_CAMERA
  statistics              the statistics opened over the level, as the end of a
                          campaign's mission does: no key does
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path
from typing import NamedTuple

MAGIC = b"E2IN"
VERSION = 1
RECORD = struct.Struct("<II5i")     # port/harness/play/input.h: InputRecord
NOTHING, MOVE, BUTTON, KEY, CAMERA, STATISTICS, WHEEL = range(7)
BUTTONS = {"left": 0, "right": 1, "middle": 2}
# DirectInput's codes
KEYS = {"escape": 0x01, "minus": 0x0C, "equals": 0x0D, "backspace": 0x0E, "tab": 0x0F,
        "return": 0x1C, "ctrl": 0x1D, "shift": 0x2A, "alt": 0x38, "space": 0x39, "home": 0xC7,
        "up": 0xC8, "pageup": 0xC9, "left-arrow": 0xCB, "right-arrow": 0xCD, "end": 0xCF,
        "down": 0xD0, "pagedown": 0xD1, "insert": 0xD2, "delete": 0xD3,
        "comma": 0x33, "period": 0x34, "slash": 0x35,
        "semicolon": 0x27, "apostrophe": 0x28, "leftbracket": 0x1A, "rightbracket": 0x1B,
        "backslash": 0x2B, "capslock": 0x3A, "numlock": 0x45, "enter": 0x9C, "times": 0x37,
        "minus-pad": 0x4A, "plus-pad": 0x4E, "point-pad": 0x53}
KEYS |= {c: 0x02 + i for i, c in enumerate("1234567890")}
KEYS |= {c: 0x10 + i for i, c in enumerate("qwertyuiop")}
KEYS |= {c: 0x1E + i for i, c in enumerate("asdfghjkl")}
KEYS |= {c: 0x2C + i for i, c in enumerate("zxcvbnm")}
KEYS |= {f"pad{n}": code for n, code in zip("7894561230", (0x47, 0x48, 0x49, 0x4B, 0x4C, 0x4D,
                                                          0x4F, 0x50, 0x51, 0x52))}
KEYS |= {"right-ctrl": 0x9D, "right-alt": 0xB8, "print-screen": 0xB7}
KEYS |= {f"f{i + 1}": 0x3B + i for i in range(10)} | {"f11": 0x57, "f12": 0x58}
# A text's characters that aren't a key's name, on the keyboard Wine has
CHARACTERS = {" ": "space", ".": "period", ",": "comma", "-": "minus", "=": "equals", "/": "slash",
              "_": "shift+minus", "!": "shift+1", "@": "shift+2", "#": "shift+3", "*": "shift+8",
              "(": "shift+9", ")": "shift+0", "+": "shift+equals", ":": "shift+semicolon"}


class InputError(Exception):
    pass


class Event(NamedTuple):
    frame: int
    kind: int
    values: tuple[int, ...] = ()

    def pack(self) -> bytes:
        return RECORD.pack(self.frame, self.kind, *self.values, *[0] * (5 - len(self.values)))


def place(text: str) -> tuple[int, int]:
    x, y = text.split(",")
    return int(x), int(y)


def expand(frame: int, what: str, args: list[str]) -> list[Event]:
    """A line's events."""
    if what == "move":
        return [Event(frame, MOVE, place(args[0]))]
    if what in ("click", "double"):
        button = BUTTONS[args[1]] if len(args) > 1 else 0
        out = [Event(frame, MOVE, place(args[0]))]
        for at in (1, 3) if what == "double" else (1,):
            out += [Event(frame + at, BUTTON, (button, 1)), Event(frame + at + 1, BUTTON, (button, 0))]
        return out
    if what == "drag":
        (x0, y0), (x1, y1) = place(args[0]), place(args[1])
        button = BUTTONS[args[2]] if len(args) > 2 else 0
        return [Event(frame, MOVE, (x0, y0)), Event(frame + 1, BUTTON, (button, 1)),
                *(Event(frame + 1 + i, MOVE, (x0 + (x1 - x0) * i // 4, y0 + (y1 - y0) * i // 4))
                  for i in range(1, 5)),
                Event(frame + 6, BUTTON, (button, 0))]
    if what == "key":
        keys = [KEYS[k] for k in args[0].split("+")]
        return ([Event(frame, KEY, (k, 1)) for k in keys]
                + [Event(frame + 1, KEY, (k, 0)) for k in reversed(keys)])
    if what in ("type", "console"):
        names = [CHARACTERS.get(c) or ("shift+" if c.isupper() else "") + c.lower() for c in args[0]]
        if what == "console":
            names = ["return", *names, "return"]
        return [e for i, name in enumerate(names) for e in expand(frame + 2 * i, "key", [name])]
    if what in ("down", "up"):
        kind, table = (BUTTON, BUTTONS) if args[0] in BUTTONS else (KEY, KEYS)
        return [Event(frame, kind, (table[args[0]], int(what == "down")))]
    if what == "camera":
        values = tuple(int(v) for v in args[0].split(","))
        if len(values) == 5:
            return [Event(frame, CAMERA, values)]
    if what == "wheel":
        return [Event(frame, WHEEL, (int(args[0]) * 120,))]
    if what == "statistics":
        return [Event(frame, STATISTICS)]
    raise ValueError(what)


def read_tsv(path: Path) -> list[Event]:
    out: list[Event] = []
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        try:
            events = expand(int(c[0]), c[1], [a for a in c[2:] if a])
        except (IndexError, KeyError, ValueError):
            raise InputError(f"{path.name}:{n}: want a frame, what to do and where"
                             " (tools/inputs.py)") from None
        if out and events[0].frame < out[-1].frame:
            raise InputError(f"{path.name}:{n}: before the line above is done"
                             f" (frame {out[-1].frame})")
        out += events
    return out


def header() -> bytes:
    return MAGIC + struct.pack("<I", VERSION)


def write(events: list[Event], path: Path) -> None:
    path.write_bytes(header() + b"".join(e.pack() for e in events))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("check", "write"):
        s = sub.add_parser(name)
        s.add_argument("tsv", type=Path)
        if name == "write":
            s.add_argument("bin", type=Path)
    args = ap.parse_args()
    try:
        events = read_tsv(args.tsv)
    except InputError as e:
        print(f"inputs: {e}", file=sys.stderr)
        return 1
    if args.cmd == "write":
        write(events, args.bin)
    print(f"inputs: {args.tsv}: {len(events)} events, to frame {events[-1].frame if events else 0}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
