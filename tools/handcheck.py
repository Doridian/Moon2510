#!/usr/bin/env python3
"""Functions that make-believe callees can't take far (tools/equivcheck.py),
run whole by ours and by the original's code instead, with the game's own
functions under them, and compared (Lost Souls').

    handcheck.py [NAME...] [--runs N]   coded: texts with the characters that mean something in them
                                        written otherwise, and back (src/coded.cpp)
                                        said: what a player says, with the name (src/turnthread.cpp)
                                        files: the files and the registry value there must be (src/installcheck.cpp)
                                        crash: the report's lines, and a place's source file and
                                        function by the symbols (src/crash.cpp)
                                        texts: numbers in a line, an id from its text, a text with
                                        others in it, two in one, one cut into many
                                        script: a script's image read, linked and kept (src/scriptload.cpp)
                                        tiles: a level's ground worked out from its corners, all of
                                        it and parts, and corners painted (src/groundtiles.cpp)
                                        slopes: the editor's ground made no steeper than it may be
                                        (src/editorslopes.cpp)
                                        panel: the editor's pages and their controls, by a panel
                                        wide or high (src/editorpages.cpp, src/editorbuttons.cpp)
                                        sse: a node's vertices put on the screen and lit, the
                                        original's with SSE (src/opengl.cpp)
                                        cell: whether the mouse is in a cell of the ground on the
                                        screen (src/opengl.cpp)
                                        video: what's said in a film read from its text, and put
                                        on it in as many lines as it needs (src/videopage.cpp)
                                        beams: the trees between two places, and the growing mesh:
                                        every triangle (src/treebeams.cpp)
                                        sprites: the trees' pictures and the ones on the ground:
                                        the same (src/treesprites.cpp, src/treedraw.cpp)
                                        layout: a window's text with its marks made into an image's
                                        lines, characters and pictures (src/textlayout.cpp, src/text.cpp)
"""
from __future__ import annotations

import argparse
import math
import os
import random
import re
import struct
import sys
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import indexcheck  # noqa: E402
from indexcheck import M32, Stuck  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

BYTES, WIDE = "FUN_006af720", "FUN_006b0230"
SAID = "FUN_006af430"
FILES = "Type_00718a60::FUN_00718a60"
SYMBOLS, LINE = "FUN_0070b030", "FUN_0070b260"
NUMBERS, ID, FILLED, JOINED, CUT = "FUN_0070a780", "FUN_00714320", "FUN_00716520", "FUN_00716f50", \
    "Class_00751158::FUN_00718370"
READ, BY_PATH, BY_ID = "Class_0075a99c::FUN_006e6a20", "FUN_006e55f0", "FUN_006e5b20"
GROUND, PAINT = "FUN_006c2ee0", "FUN_006c3e30"
SLOPES = "Class_0075a838::FUN_006dab40"
PAGES, BUTTONS = "Class_0075a838::FUN_006cdd80", "Class_0075a838::FUN_006cfce0"
BEAMS = ("Class_007582f0::FUN_005d1120", "Class_007582f0::FUN_005d2f00", "Class_007582f0::FUN_005d16f0",
         "Class_007582f0::FUN_005d2330", "Class_007582f0::FUN_005d3730")
SPRITES = {"Class_007582f0::FUN_005cdf50": "treesprites", "Class_007582f0::FUN_005ce730": "treesprites",
           "Class_007582f0::FUN_005cedf0": "treesprites", "Class_007582f0::FUN_005cf220": "treesprites",
           "Class_007582f0::FUN_005d0890": "treesprites", "Class_007582f0::FUN_005cf600": "treedraw",
           "Class_007582f0::FUN_005cfe70": "treedraw"}
KINDS = {"coded": {BYTES: "coded", WIDE: "coded"}, "said": {SAID: "turnthread"},
         "files": {FILES: "installcheck"}, "crash": {SYMBOLS: "crash", LINE: "crash"},
         "texts": {NUMBERS: "console", ID: "index", FILLED: "widestrings", JOINED: "widestrings", CUT: "collection"},
         "script": {READ: "scriptload", BY_PATH: "scriptload", BY_ID: "scriptload"},
         "tiles": dict.fromkeys((GROUND, PAINT, "FUN_006c5d30", "FUN_006c8db0", "FUN_006d20e0", "FUN_006d2e00"),
                                "groundtiles") | {"FUN_006c2db0": "editorland"},
         "panel": {PAGES: "editorpages", BUTTONS: "editorbuttons", "Class_0075a838::FUN_006d26c0": "editorbuttons"},
         "slopes": {SLOPES: "editorslopes"},
         "sse": dict.fromkeys(("FUN_0062c690", "FUN_00627ca0"), "opengl"),
         "cell": {"FUN_005c9c30": "opengl"},
         "video": dict.fromkeys(("FUN_0068e370", "FUN_0068e8c0", "FUN_0068f220"), "videopage"),
         "beams": dict.fromkeys(BEAMS, "treebeams"), "sprites": SPRITES,
         "layout": {"Class_0075a2f8::FUN_006745b0": "textlayout", "Class_0075a2f8::FUN_00675800": "textlayout",
                    "Class_0075a3c8::FUN_0067c7d0": "textlayout", "Class_0075a3c8::FUN_0067d110": "textlayout",
                    "Class_0075a3c8::FUN_0067d3a0": "textlayout", "FUN_006788a0": "text", "FUN_00678e70": "text",
                    "Type_0066f400::FUN_00670980": "text"}}
# Lost Souls' addresses
EMPTY_WIDE = 0x77ADE0
STATE, OWN, MACHINES, PLAYERS = 0xA61A38, 0xA61A3C, 0xA61A14, 0x788BE0
NAME_BYTES, NAME_WIDE = 0x7AAF84, 0x7AAF90
EXIT, SIZE_OF, FIND, WRITE = 0x736285, 0x70F390, 0x70F120, 0x70B260
TIME, LOCALTIME, ASCTIME = 0x7386BE, 0x73855E, 0x73879A
LAST_ID = 0x776344                      # the id that the last file has
REPORT, CONTROL, DATA_DIRECTORY = 0x77596C, 0xA89EDC, 0x77ADB8
LAST_FILE, LONG_NAMES, SYMBOL_COUNT, SYMBOL_TABLE = 0xA89F18, 0xA89EF8, 0xA89EFC, 0xA89F00
ASKED, BY_KEY = 0x776324, 0x705A70                       # a text by its key, from the language table
STREAM_OPENED, STREAM_ENDED, STREAM_READ = 0x70D220, 0x70D3A0, 0x70C020
IMAGE_MADE = 0x6E5960
SCRIPTS, NATIVES = 0xA89CE8, 0xA89D08
CANDIDATES, TELL, OBJECTS, OBJECTS_THEN = 0x565130, 0x56CE70, 0x54B8D0, 0x54BB90
SETTLED, WATER_FOUND, GROUND_WORKED_OUT, PAINTED = 0x6C6440, 0x6C7FD0, 0x6C2EE0, 0x622E30
# the panel's controls: constructed; then made, with what's popped and the arguments that are its page and its number
CONSTRUCTED = (0x638730, 0x639630, 0x63D960, 0x63FD30, 0x643F60, 0x647740, 0x649DE0)
CONTROL_MADE = {0x638900: (24, 3, 4), 0x639730: (24, 3, 4), 0x639810: (24, 3, 4), 0x63D9B0: (20, 2, 3), 0x63FF70: (20, 2, 3),
                0x6440A0: (20, 2, 3), 0x647850: (20, 2, 3)}
COMBO_MADE, PAGE_MADE, PAGE_PUT, LINE_ADDED, TEXT_SET = 0x647850, 0x649E40, 0x648FD0, 0x640380, 0x638490
SELECTION_PANEL, TABS = 0xA5E438, 0x210D
LEVEL, SHOWN, TO_PAINT, RANDOM, SMOOTHED = 0x788C30, 0x9F1AA4, 0x772D20, 0x775EB4, 0xA89A48
DIVIDED = "at 006c32ff"                 # where the original has no tile for a cell
KIND_GRID, HEIGHTS, SHOWN_TILES, CELLS, WATER = 0x899280, 0x9BDA98, 0x93DA98, 0x8FDA80, 0x839280
HEIGHTS_KEPT = 0x97DA98
TO_MAP, TO_CAMERA, VERTICES, LIT_CELLS = 0x9FDEA0, 0x9FD9D0, 0x9FE134, 0x9FE148
LIT_WIDTH, LIT_TOP, LIT_LEFT = 0x9FE144, 0x9FE150, 0x9FE158
SCREEN, MOUSE, CENTRE, NEARNESS, DEPTH_OFFSET = 0x9FE188, 0x9FD9C4, 0x9FDEEC, 0x9FDF54, 0x9FD744
SUNLIGHT, CLOCK, TEXTURE_SIZE = 0x9FE1B4, 0x9FE1A4, 0x9FE26C
FILE_MADE, FILE_OPENED, FILE_ENDED, LINE_READ = 0x70CF90, 0x70D460, 0x70D3A0, 0x70BC40
CHILD, CLOSED, MOVED, LABEL, LABEL_MADE, WORDS_SET, MEASURED = 0x635F10, 0x6379B0, 0x67AE30, 0x638730, 0x638770, \
    0x637740, 0x6785D0
CLOCK_READ, PICTURE_TAKEN = 0x70AA60, 0x5F8430
RANDOM, RANDOM_SEEDED = 0x736E1A, 0x736E0D      # the C runtime's: a thread's own, which there is none of here
# what the backend's pointers (at the second) are given: places nothing else runs
BACKEND = {0x6A54F0 + 16 * i: (at, pops) for i, (at, pops) in enumerate((
    (0x9FE2BC, 4), (0x9FE31C, 60), (0x9FE2B0, 0), (0x9FE2AC, 0), (0x9FE2C4, 4), (0x9FE328, 12), (0x9FE2D4, 12),
    (0x9FE170, 52), (0x9FE174, 52)))}
WHERE_TO = 0x6A5600                     # an effect's slot 352
SCANNED = 0x737787                      # swscanf: the emulator's start hasn't set up its floats
IMAGE_EMPTY, AT_EXIT, TEXTURE_FOUND, SOUND_FOUND = 0x670C40, 0x735F25, 0x5F8090, 0x68AC00
WINDOW_SLOTS = 0x60002000               # a made-up window's slots, a place for each
SOUND_HELD = WINDOW_SLOTS + 0x300
MOMENT, PIXELS, TEXTURE_EDGES = 0x77AD2C, 0x9FE18C, 0x9FE29C
LOOKS, FONTS, SUBTITLES = 0xA60130, 0xA60144, 0xA61080
EVERYWHERE, GROUND_LIGHT, UNLIT = 0x9FE1D8, 0xA41598, 0x7701D0       # the light, and the textures' that aren't lit
VIEW, VIEWS, LEVELS_SEEN = 0x9FDADC, 0x9FDF38, 0x9FD9B4


class Ended(Exception):
    """The program ends itself."""


class Machine(indexcheck.Machine):
    prefix = ""

    def __init__(self, orig: equivcheck.Original, ours: bool, kind: str, seed: int) -> None:
        import unicorn
        import unicorn.x86_const
        setattr(self, "table", KINDS[kind])
        super().__init__(orig, ours, {})
        self.uc.reg_write(unicorn.x86_const.UC_X86_REG_FPCW, 0x27F)      # 53 bits, as the game computes
        self.unset = 0x5A
        self.seed = seed
        self.trace: list[object] = []
        self.set(EMPTY_WIDE, self.given(100000, 0, 0, 0))
        drawn = {PICTURE_TAKEN: 8, **{a: p for a, (_, p) in BACKEND.items()}}
        hooks = {"files": {EXIT: 0, SIZE_OF: 4, FIND: 8}, "crash": {TIME: 0, LOCALTIME: 0, ASCTIME: 0},
                 "texts": {BY_KEY: 8},
                 "script": {FIND: 8, STREAM_OPENED: 8, STREAM_ENDED: 0, STREAM_READ: 8},
                 "tiles": {CANDIDATES: 16, TELL: 16, OBJECTS: 8, OBJECTS_THEN: 8},
                 "slopes": {TELL: 16, SETTLED: 4, WATER_FOUND: 16, GROUND_WORKED_OUT: 24, PAINTED: 8},
                 "panel": {**dict.fromkeys(CONSTRUCTED, 0), **{at: made[0] for at, made in CONTROL_MADE.items()}, BY_KEY: 8,
                           PAGE_MADE: 12, PAGE_PUT: 16, LINE_ADDED: 12, TEXT_SET: 4, MEASURED: 20, AT_EXIT: 0,
                           **{WINDOW_SLOTS + 4 * n: 0 for n in range(0x40)}},
                 "video": {FILE_MADE: 0, FILE_OPENED: 8, FILE_ENDED: 0, LINE_READ: 12, CHILD: 4, CLOSED: 0,
                           MOVED: 8, LABEL: 0, LABEL_MADE: 24, WORDS_SET: 8, MEASURED: 20, SCANNED: 0},
                 "layout": {AT_EXIT: 0, SOUND_HELD: 0, TEXTURE_FOUND: 4, SOUND_FOUND: 4, SCANNED: 0,
                            **{WINDOW_SLOTS + 4 * n: 4 if n == 0xA4 else 0 for n in range(0, 0xC0, 4)}},
                 "sprites": drawn,
                 "beams": {CLOCK_READ: 0, RANDOM: 0, RANDOM_SEEDED: 0, WHERE_TO: 4, **drawn}}.get(kind, {})
        self.kind = kind
        self.looks: list[int] = []              # what the panel's controls look like
        self.numbered: dict[int, int] = {}      # the panel's controls, by their places, in the order they were made
        self.on_pages: dict[tuple[int, int], int] = {}  # and by page and number
        self.refused = 0                # which page can't be put in the panel, from 1
        self.words = ""
        self.image, self.at = b"", 0
        self.children: dict[int, int] = {}      # a window's controls by their numbers
        self.slots: dict[int, int] = {}         # what a window's slots give, by their offsets
        self.place = (0, 0, 0, 0)
        self.stuck = ""
        self.textures: dict[str, int] = {}
        self.sounds: dict[str, int] = {}
        self.each = 7                   # a letter's width
        self.chance = 1                 # what rand() goes on from
        self.end = (0, 0, 0)            # where an effect goes
        self.there = 1.0                # how many of the ground's corners have tiles
        self.pops = hooks
        for at in hooks:
            self.uc.hook_add(unicorn.UC_HOOK_CODE, self._answer, begin=at, end=at)

    def set(self, at: int, *values: int) -> None:
        self.uc.mem_write(at, struct.pack(f"<{len(values)}I", *(v & M32 for v in values)))

    def given(self, *values: int) -> int:
        return self.give(struct.pack(f"<{len(values)}I", *values))

    def held(self, text: str, wide: bool = False) -> int:
        """A string of the game's: the address of what holds it."""
        data = text.encode("utf-16-le" if wide else "latin-1") + b"\0\0"
        return self.given(self.give(struct.pack("<III", 50, 0, len(text)) + data))

    def made(self, at: int, width: int) -> bytes:
        block = self.dword(at)
        return bytes(self.uc.mem_read(block, 4)) + bytes(
            self.uc.mem_read(block + 8, 4 + (self.dword(block + 8) + 1) * width))

    def of(self, *what: object) -> random.Random:
        """What's chance is the same for both."""
        return random.Random(f"{self.seed} {what}")

    def _answer(self, uc: Uc, at: int, size: int, _: object) -> None:
        a, b = self._args(2)
        try:
            if self.kind == "panel":
                self._panel(uc, at)
            elif at == EXIT:
                raise Ended
            elif at == SIZE_OF:
                name = self.text(a)
                self.trace.append(("size", name))
                found = self.of("size", name).random() < 0.9
                esp = uc.reg_read(self.x.UC_X86_REG_ESP)
                self._return(self.dword(esp + 4) if found else 0, 4)
                uc.reg_write(self.x.UC_X86_REG_EDX, 0)
            elif at == FIND:
                name = self.text(a)
                self.trace.append(("find", name))
                r = self.of("find", name)
                if r.random() < 0.7:
                    key = bytes(uc.mem_read(LAST_ID, 16)) if r.random() < 0.6 else bytes(16)
                    if r.random() < 0.9:
                        self.set(b + 0x14, self.give(struct.pack("<II", 0, 5) + key))
                    self._return(b, 8)
                else:
                    self._return(0, 8)
            elif at in (FILE_MADE, LABEL):
                self._return(uc.reg_read(self.x.UC_X86_REG_ECX), 0)
            elif at == FILE_OPENED:
                self.at = 0
                self.set(uc.reg_read(self.x.UC_X86_REG_ECX) + 4, 1, 0)
                self.trace.append(("open", self.text(a), b))
                self._return(1, 8)
            elif at == FILE_ENDED:
                self.trace.append("closed")
                self._return(0, 0)
            elif at == LINE_READ:
                this = uc.reg_read(self.x.UC_X86_REG_ECX)
                lines = self.words.split("\n")
                if self.at < len(lines):
                    uc.mem_write(a, lines[self.at].encode("utf-16-le") + b"\0\0")
                self.at += 1
                self.set(this + 8, int(self.at >= len(lines)) if self.at <= len(lines) else 1)
                if self.at >= len(lines):
                    self.set(this + 8, 1)
                self._return(this, 12)
            elif at == RANDOM_SEEDED:
                self.chance = a
                self._return(0, 0)
            elif at == RANDOM:
                self.chance = (self.chance * 214013 + 2531011) & M32
                self._return(self.chance >> 16 & 0x7FFF, 0)
            elif at == CLOCK_READ:
                self._return(self.seed * 7919, 0)
                uc.reg_write(self.x.UC_X86_REG_EDX, 0)
            elif at == PICTURE_TAKEN:
                self.trace.append(("picture", uc.reg_read(self.x.UC_X86_REG_ECX), a, b))
                self._return(0, 8)
            elif at == WHERE_TO:
                uc.mem_write(a, struct.pack("<3H", *self.end))
                self._return(0, 4)
            elif at in BACKEND:
                where, pops = BACKEND[at]
                given: list[object] = [hex(where)]
                if pops == 60:
                    raw = self._args(15)
                    for k in range(3):
                        point, color, *rest = raw[5 * k:5 * k + 5]
                        given += [*struct.unpack("<3f", uc.mem_read(point, 12)), *struct.unpack("<4f", uc.mem_read(color, 16)),
                                  *struct.unpack("<3f", struct.pack("<3I", *rest))]
                elif where == 0x9FE328:
                    c = self._args(3)
                    given += [c[0], *struct.unpack("<4f", uc.mem_read(c[1], 16)), *struct.unpack("<f", struct.pack("<I", c[2])),
                              *struct.unpack("<12f", uc.mem_read(TO_MAP, 48))]
                else:
                    given += self._args(pops // 4)
                    if where == 0x9FE174:       # its colour
                        given[12] = struct.unpack("<4f", uc.mem_read(self._args(12)[11], 16))
                self.trace.append(given)
                self._return(0, pops)
            elif at == SCANNED and self.slots:
                self._return(self.scanned(a, b), 0)
            elif at in (TEXTURE_FOUND, SOUND_FOUND):
                name = self.text(a)
                self.trace.append((hex(at), name))
                self._return((self.textures if at == TEXTURE_FOUND else self.sounds).get(name, 0), 4)
            elif at == SOUND_HELD:
                this = uc.reg_read(self.x.UC_X86_REG_ECX)
                self.set(this + 4, self.dword(this + 4) + 1)
                self._return(self.dword(this + 4), 0)
            elif WINDOW_SLOTS <= at < WINDOW_SLOTS + 0x300:
                slot = (at - WINDOW_SLOTS) // 4
                if slot == 0xA4:
                    self.set(a, *self.place)
                    self._return(a, 4)
                else:
                    self._return(self.slots[slot], 0)
            elif at == SCANNED:
                raw = bytes(uc.mem_read(a, 80)).decode("utf-16-le", "replace").split("\0")[0]
                number = re.match(r"\s*(\d*\.?\d+)", raw)
                if number:
                    uc.mem_write(self._args(3)[2], struct.pack("<f", float(number[1])))
                self._return(1 if number else 0 if raw.strip() else M32, 0)
            elif at == CHILD:
                self._return(self.children.get(a, 0), 4)
            elif at == CLOSED:
                self.trace.append(("closed", self.named_child(uc.reg_read(self.x.UC_X86_REG_ECX))))
                self._return(0, 0)
            elif at == MOVED:
                self.trace.append(("moved", self.named_child(uc.reg_read(self.x.UC_X86_REG_ECX)), a, b))
                self._return(0, 8)
            elif at == LABEL_MADE:
                got = self._args(6)
                self.trace.append(("label", got[1], struct.unpack("<4i", uc.mem_read(got[2], 16)), got[4], got[5]))
                self._return(1, 24)
            elif at == WORDS_SET:
                held = self.dword(b)
                self.trace.append(("words", a, bytes(uc.mem_read(held + 12, 2 * self.dword(held + 8)))))
                self._return(0, 8)
            elif at == MEASURED:
                size = 0
                while uc.mem_read(a + 2 * size, 2) != b"\0\0":
                    size += 1
                self._return(size * self.each, 20)
                uc.reg_write(self.x.UC_X86_REG_EDX, 14)
            elif at == CANDIDATES:
                corners, second, out, way = self._args(4)
                kinds = tuple(self.uc.mem_read(corners + 4 * i, 1)[0] for i in range(4))
                chance = self.of("tiles", kinds, second)
                count = chance.randint(1, 7) if len(set(kinds)) == 1 or chance.random() < self.there else 0
                tiles = sorted(chance.sample(range(0x200), count))
                self.uc.mem_write(out, struct.pack(f"<{count}H", *(t | way << 9 for t in tiles)))
                self._return(count, 16)
            elif at == TELL:
                self.trace.append(("tell", *self._args(4)))
                self._return(0, 16)
            elif at == SETTLED:             # it may make the tiles more
                tiles = struct.unpack("<4i", uc.mem_read(a, 16))
                self.trace.append(("settled", uc.reg_read(self.x.UC_X86_REG_ECX), tiles, self.ground()))
                more = self.of("settled", len(self.trace))
                self.set(a, *(v + (more.randint(0, 3) * (1 if n > 1 else -1)) for n, v in enumerate(tiles)))
                self._return(0, 4)
            elif at in (WATER_FOUND, GROUND_WORKED_OUT):
                self.trace.append((hex(at), self._args(self.pops[at] // 4)))
                self._return(0, self.pops[at])
            elif at == PAINTED:
                self.trace.append(("painted", uc.reg_read(self.x.UC_X86_REG_ECX), struct.unpack("<4i", uc.mem_read(a, 16)), b))
                self._return(0, 8)
            elif at in (OBJECTS, OBJECTS_THEN):
                self.trace.append((hex(at), struct.unpack("<4i", uc.mem_read(a, 16)), b))
                self._return(self.of("objects").randint(0, 1), 8)
            elif at == BY_KEY:
                self._return(self.words_put(a), 8)
            elif at == STREAM_OPENED:
                name = bytes(uc.mem_read(a, 16))
                self.trace.append(("opened", name, b))
                this = uc.reg_read(self.x.UC_X86_REG_ECX)
                self.set(this + 4, 1, 0 if self.of("opened", name).random() < 0.9 else 8)
                self.at = 0
                self._return(this, 8)
            elif at == STREAM_ENDED:
                self.trace.append("closed")
                self._return(0, 0)
            elif at == STREAM_READ:
                self.uc.mem_write(a, self.image[self.at:self.at + b].ljust(b, b"\0"))
                self.at += b
                self._return(uc.reg_read(self.x.UC_X86_REG_ECX), 8)
            elif at == ASCTIME:
                when = struct.unpack("<9i", uc.mem_read(a, 36))
                self.trace.append(("time", when[:7], when[8]))
                self._return(self.give(b"Sat Jan 01 00:00:00 2000\n"), 0)
            else:
                self.trace.append(hex(at))
                self._return(self.given(*range(9)) if at == LOCALTIME else 7, 0)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    # --- Windows ---

    def win_OffsetRect(self, at: int, x: int, y: int) -> int:
        left, top, right, bottom = struct.unpack("<4I", self.uc.mem_read(at, 16))
        self.set(at, left + x, top + y, right + x, bottom + y)
        return 1

    def win_lstrlenW(self, at: int) -> int:
        n = 0
        while self.uc.mem_read(at + 2 * n, 2) != b"\0\0":
            n += 1
        return n

    def win_InterlockedIncrement(self, at: int) -> int:
        self.set(at, self.dword(at) + 1)
        return self.dword(at)

    def win_InterlockedDecrement(self, at: int) -> int:
        self.set(at, self.dword(at) - 1)
        return self.dword(at)

    def win_WideCharToMultiByte(self, page: int, flags: int, wide: int, n: int, out: int, room: int, default: int,
                                used: int) -> int:
        text = bytes(self.uc.mem_read(wide, 2 * self.win_lstrlenW(wide)))[::2]
        if room:
            self.uc.mem_write(out, text[:room - 1] + b"\0")
        return len(text) + 1

    def win_MultiByteToWideChar(self, page: int, flags: int, text: int, n: int, out: int, room: int) -> int:
        wide = self.text(text)
        if room:
            self.uc.mem_write(out, wide[:room - 1].encode("utf-16-le") + b"\0\0")
        return len(wide) + 1

    def win_LoadStringA(self, module: int, number: int, out: int, room: int) -> int:
        text = "" if self.of("text", number).random() < 0.05 else f"text{number:x}"
        self.trace.append(("text", module, number, room))
        self.uc.mem_write(out, text.encode() + b"\0")
        return len(text)

    def win_MessageBoxA(self, window: int, text: int, title: int, kind: int) -> int:
        self.trace.append(("message", window, self.text(text), self.text(title), kind))
        return 1

    def win_RegOpenKeyExA(self, root: int, name: int, options: int, access: int, out: int) -> int:
        self.trace.append(("open", root, self.text(name), options, access))
        self.set(out, 77)
        return 2 if self.of("open").random() < 0.2 else 0

    def win_RegQueryValueExA(self, key: int, name: int, r: int, kind: int, data: int, size: int) -> int:
        self.trace.append(("query", key, self.text(name), r, self.dword(size)))
        some = self.of("query")
        self.set(kind, some.choice((1, 1, 1, 3)))
        self.uc.mem_write(data, some.choice((b"\0", b"x\0", b"value\0")))
        return 2 if some.random() < 0.2 else 0

    def win_RegCloseKey(self, key: int) -> int:
        self.trace.append(("close", key))
        return 0

    def win_GetComputerNameA(self, out: int, size: int) -> int:
        self.trace.append(("computer", self.dword(size)))
        self.uc.mem_write(out, b"HERE\0")
        return 1

    def win_GetModuleHandleA(self, name: int) -> int:
        return 0x400000

    def win_GetModuleFileNameA(self, module: int, name: int, size: int) -> int:
        self.uc.mem_write(name, b"C:\\Game\\it.exe\0")
        return 14

    def win_CreateFileA(self, path: int, access: int, share: int, security: int, how: int, flags: int,
                        template: int) -> int:
        self.trace.append(("file", self.text(path), access, share, security, how, flags, template))
        return M32 if self.of("file", access).random() < 0.3 else 0x500 + (access & 1)

    def win_SetFilePointer(self, h: int, by: int, high: int, origin: int) -> int:
        self.trace.append(("seek", h, by, high, origin))
        return 0

    def win_WriteFile(self, file: int, data: int, size: int, written: int, overlapped: int) -> int:
        self.trace.append(("write", file, bytes(self.uc.mem_read(data, size)), overlapped))
        return 1

    def win_FlushFileBuffers(self, file: int) -> int:
        return 1

    def win_GetFileTime(self, file: int, made: int, read: int, written: int) -> int:
        self.set(written, self.seed, 0x1C00000)
        return 1

    def win_CloseHandle(self, h: int) -> int:
        self.trace.append(("closed", h))
        return 1

    def win_FileTimeToLocalFileTime(self, time: int, out: int) -> int:
        self.set(out, self.dword(time), self.dword(time + 4))
        return 1

    def win_FileTimeToSystemTime(self, time: int, out: int) -> int:
        r = self.of("time", self.dword(time))
        self.uc.mem_write(out, struct.pack("<8H", r.randrange(1980, 2030), r.randrange(1, 13), r.randrange(7),
                                           r.randrange(1, 29), r.randrange(24), r.randrange(60), r.randrange(60), 9))
        return 1

    def win_SendMessageA(self, window: int, message: int, a: int, b: int) -> int:
        self.trace.append(("control", window, message, a, self.text(b)))
        return 0

    # --- the runs: each gives what's to be the same ---

    def run(self, name: str, this: int, *args: int) -> int | str:
        try:
            return self.call(name, this, *args)
        except Ended:
            return "ended"
        except Stuck:
            if isinstance(self.error, Ended):
                return "ended"
            raise

    def coded(self, r: random.Random) -> object:
        name = r.choice((BYTES, WIDE))
        text = "".join(r.choice('<<%%""019afAFgz :') for _ in range(r.randrange(24)))
        out = self.given(0)
        self.call(name, 0, out, self.give(text.encode("utf-16-le" if name == WIDE else "latin-1") + b"\0"),
                  r.randrange(8))
        return name, self.made(out, 2 if name == WIDE else 1), len(self.live)

    def said(self, r: random.Random) -> object:
        def line() -> str:
            return "".join(r.choice("<<%ab c") for _ in range(r.randrange(20)))
        self.set(NAME_BYTES, self.dword(self.held(line())))
        self.set(NAME_WIDE, self.dword(self.held(line(), True)))
        n = r.randrange(5)
        own = r.randrange(5)
        machines = [v for i in range(n) for v in (0x1000 + i, 0, 0, 0, 0, 0, r.randrange(16), 0, 0, 0)]
        self.set(MACHINES, self.given(*machines), n)
        self.set(OWN, 0x1000 + own)
        for i in range(16):
            player = self.static_player(r.randrange(16)) if r.random() < 0.5 else 0
            self.set(PLAYERS + 4 * i, player)
        self.set(PLAYERS + 4 * 0xFF, self.static_player(3))
        self.set(STATE, r.choice((0x20D, 0x10020D, 0x100000)))
        out = self.given(0)
        self.call(SAID, 0, out, self.give(line().encode("utf-16-le") + b"\0"), r.choice((0, 1, 2)))
        return self.made(out, 2), len(self.live)

    def static_player(self, colour: int) -> int:
        return self.given(*([0] * 14), colour, 0)

    def files_there(self, r: random.Random) -> object:
        self.set(0x77AC84, 0)
        return self.run(FILES, 0x1234, r.choice((1, 1, 1, 0, 0, 2)))

    def crash(self, r: random.Random) -> object:
        self.set(REPORT, r.choice((M32, 0x500)))
        self.set(CONTROL, r.choice((0, 0x99)))
        self.set(DATA_DIRECTORY, self.dword(self.held("C:\\Game\\")))
        if r.random() < 0.3:
            self.call_line(r)
            return None
        names = b"\0\0\0\0" + b"_a_long_name_of_one\0" + b".text$long\0"
        symbols, count = b"", 0
        for _ in range(r.randrange(12)):
            name = r.choice((b".text\0\0\0", b".TEXT$x\0", b".data\0\0\0", b"_short\0\0", b"exactly8",
                             struct.pack("<II", 0, 4), struct.pack("<II", 0, 24)))
            kind = r.choice((103, 2, 3, 3, 5))
            more = r.choice((0, 1, 2)) if kind != 103 else 1
            symbols += name + struct.pack("<IhHBB", r.randrange(100), 1, r.choice((0, 0x20, 0x20, 0x30)), kind, more)
            if kind == 103:
                symbols += r.choice((b"one.cpp", b"Two.cpp")).ljust(18, b"\0")
            else:
                symbols += b"".join(struct.pack("<I14x", r.randrange(60)) for _ in range(more))
            count += 1 + more
        self.set(LONG_NAMES, self.give(names))
        self.set(SYMBOL_COUNT, count)
        self.set(SYMBOL_TABLE, self.give(symbols + bytes(40)))
        self.uc.mem_write(LAST_FILE, r.choice((b"\0", b"ONE.CPP\0", b"other.cpp\0")))
        self.call(SYMBOLS, 0, r.randrange(120))
        return self.text(LAST_FILE)

    def words_put(self, out: int) -> int:
        self.set(out, self.dword(self.held(self.words, True)))
        return 1

    def unwound(self, name: str, *args: int) -> None:
        """A call that leaves its arguments (__cdecl)."""
        try:
            self.call(name, 0, *args)
        except Stuck as e:
            if "the stack isn't as it was" not in str(e):
                raise

    def texts(self, r: random.Random) -> object:
        name = r.choice((NUMBERS, ID, FILLED, FILLED, JOINED, CUT))

        def wide(letters: str, most: int) -> str:
            return "".join(r.choice(letters) for _ in range(r.randrange(most)))

        def given(text: str) -> int:
            return self.give(text.encode("utf-16-le") + b"\0")
        if name == NUMBERS:
            numbers = self.given(*([7] * 6))
            text = self.give(wide("0123,,,, \tx-", 16).encode())
            return self.call(name, 0, text, r.randrange(6), numbers) - text, bytes(self.uc.mem_read(numbers, 24))
        if name == ID:
            line = "-".join("".join(r.choice("0123456789abcdefABCDEF") for _ in range(n)) for n in (8, 4, 4, 4, 12))
            if r.random() < 0.4:
                line = line[:r.randrange(36)] + r.choice(("", "g", "-", " "))
            out = self.given(0, 0, 0, 0)
            self.call(name, 0, out, self.give(line.encode()))
            return bytes(self.uc.mem_read(out, 16)), len(self.live)
        out = self.given(0)
        if name == FILLED:
            self.set(ASKED, BY_KEY)
            self.words = wide("<<%%%0123>>ab", 40) + r.choice(("", "<%0>", "<%1>a", "<%2>"))
            self.unwound(name, out, self.give(b"key"), *(given(wide("xyz<", 9)) for _ in range(r.randrange(4))), 0)
            return self.made(out, 2), len(self.live)
        if name == JOINED:
            self.call(name, 0, out, given(wide("abc", 30)), self.held(wide("xyz", 30), True))
            return self.made(out, 2), len(self.live)
        array = self.given(0x751158, 0, 0, 0, 0)
        got = []
        for _ in range(3):
            got.append(self.call(name, array, r.randrange(1 + self.dword(array + 8)), given(wide("ab;;", 20)), ord(";")))
        n, held = self.dword(array + 8), self.dword(array + 4)
        return got, n, self.dword(array + 12), [self.made(held + 4 * i, 2) for i in range(n)], len(self.live)

    def script(self, r: random.Random) -> object:
        """An image made up: a data block, the strings' relocations, the
        natives' calls, the states, the handlers, the events, the code."""
        def block(values: list[int], width: int = 1) -> bytes:
            return struct.pack(f"<I{len(values)}I", len(values) // width, *values)
        code = r.randrange(40, 90)
        data = r.randrange(50)
        self.image = struct.pack("<III", r.choice((0x4F4345,) * 9 + (1,)), r.choice((2,) * 9 + (1,)), r.randrange(99)) \
            + struct.pack("<I", data) + r.randbytes(data) \
            + block([4 * i for i in range(r.randrange(4))]) \
            + block([v for i in range(r.randrange(4)) for v in (16 + 4 * i, r.randrange(4))], 2) \
            + block([r.randrange(code) for _ in range(r.randrange(4))]) \
            + block([v for _ in range(r.randrange(5)) for v in (r.choice((0, r.randrange(1, code))), 4, 0, 0, 0)], 5) \
            + block([r.choice((0, r.randrange(1, code))) for _ in range(r.randrange(5))]) \
            + struct.pack("<I", code) + r.randbytes(code)
        self.set(NATIVES + 4, self.given(0x401000, 0x402000, 0x403000, 0x404000), 4, 4)
        name = r.choice((READ, BY_PATH, BY_ID, BY_ID))
        if name == READ:
            this = self.alloc(0xC4)
            self.uc.mem_write(this, bytes(0xC4))
            self.entry["made"] = IMAGE_MADE
            self.call("made", this)
            got = [self.call(name, this, 0)]
            return got, self.seen(this, 0xC4), len(self.live)
        self.set(SCRIPTS, 0x75A974, 0, 17, 0, 0, 0, 10)
        got = []
        for _ in range(4):
            which = r.randrange(2)
            got.append(self.call(name, 0, self.give(b"file%d" % which) if name == BY_PATH
                                 else self.give(bytes([which]) * 16)))
        return got, [self.seen(at, 0x19C) for at in sorted({v for v in got if v})], len(self.live)

    def tiles(self, r: random.Random) -> object:
        """A small level's ground, all of it, then parts with something changed."""
        self.there = r.choice((0.2, 0.6, 0.95))
        left, top = r.randint(4, 200), r.randint(4, 200)
        wide, high = r.randint(6, 26), r.randint(6, 26)
        level = self.give(bytes(0x1C4))
        self.set(level + 8, left, top, left + wide, top + high)
        self.set(level + 0x34, r.randint(0, 3), r.choice((0, 3, 12, 40)), r.randint(0, 5))
        self.uc.mem_write(level + 0x5C, bytes([r.randint(0, 2)]))
        self.set(LEVEL, level)
        self.set(SHOWN, r.choice((0, level)))
        self.set(SMOOTHED, r.randint(0, 1))
        self.set(RANDOM, r.getrandbits(32))
        self.set(TO_PAINT, *(int(r.random() < 0.85) for _ in range(8)))
        rise = r.choice((8, 40, 90, 200, 600))
        kinds = r.choice(((1,), (0, 1), (1, 2, 3), range(8)))
        around, flat, sea = r.randint(0x300, 0x900), r.random(), r.randint(-300, 500)
        for y in range(top - 4, top + high + 4):
            for x in range(left - 4, left + wide + 4):
                at = y * 256 + x
                self.uc.mem_write(KIND_GRID + at, bytes([r.choice(kinds) | r.choice((0, 0, 8, 0x80))]))
                up = 0 if r.random() < flat else r.randint(0, rise)
                self.uc.mem_write(HEIGHTS + at * 2, struct.pack("<H", around + up))
                self.uc.mem_write(WATER + at * 2, struct.pack("<H", max(0, around + sea) | r.getrandbits(3) << 13))
                self.set(SHOWN_TILES + at * 4, r.getrandbits(16))
                self.set(CELLS + at * 4, r.choice((0, 0, 0, 5, 11, 12)) | r.getrandbits(4) << 4
                         | (0x4000 if r.random() < 0.05 else 0))
        out: list[object] = []

        def kept() -> None:
            out.extend(hash(bytes(self.uc.mem_read(at + (top - 4) * 256 * size, (high + 8) * 256 * size)))
                       for at, size in ((KIND_GRID, 1), (HEIGHTS, 2), (WATER, 2), (SHOWN_TILES, 4), (CELLS, 4)))
            out.extend((self.dword(RANDOM), len(self.trace)))

        for _ in range(8):
            out.append(self.run(PAINT, 0, r.choice((M32, 0, 1, 2, 3, 4)), r.choice((0, 0, 1)),
                                r.randint(left, left + wide - 1), r.randint(top, top + high - 1)))
            kept()
        for step in range(4):
            area = left, top, left + wide, top + high
            if step:
                x, y = r.randint(left, left + wide - 1), r.randint(top, top + high - 1)
                area = x, y, r.randint(x, left + wide), r.randint(y, top + high)
            layer = int(step == 3)
            try:
                got = self.run(GROUND, 0, level, *area, layer)
            except Stuck as e:
                out.append(str(e))
                return out
            out.append(bool(got) if layer else got)     # it ors what it hasn't set
            kept()
        return out

    def control(self) -> int:
        """Something in the panel, its class unknown but for its slots."""
        at = self.give(bytes(0x400))
        self.set(at, WINDOW_SLOTS + 0x400, 1000)
        self.numbered[at] = len(self.numbered)
        return at

    def shown_argument(self, v: int) -> object:
        if v in self.numbered:
            return f"#{self.numbered[v]}"
        if v in self.looks:
            return f"look {self.looks.index(v):#x}"
        if 0x10000000 <= v < 0x10200000:            # a rectangle
            return struct.unpack("<4i", self.uc.mem_read(v, 16))
        if v < 0x400000 or v >= 0x60000000 or 0x90000000 & v == 0x90000000:
            return v
        raw = bytes(self.uc.mem_read(v, 60)).decode("utf-16-le", "replace").split("\0")[0]
        return ("text", raw)

    def _panel(self, uc: Uc, at: int) -> None:
        a, b = self._args(2)
        this = uc.reg_read(self.x.UC_X86_REG_ECX)
        if at in CONSTRUCTED:
            self.trace.append(("constructed", hex(at)))
            uc.mem_write(this, struct.pack("<II", WINDOW_SLOTS + 0x400, 1000))
            self.numbered[this] = len(self.numbered)
            self._return(this, 0)
        elif at in CONTROL_MADE or at in (PAGE_MADE, PAGE_PUT, LINE_ADDED):
            pops = self.pops[at]
            given = self._args(pops // 4)
            self.trace.append((hex(at), self.shown_argument(this), [self.shown_argument(v) for v in given]))
            if at in CONTROL_MADE:
                _, page, number = CONTROL_MADE[at]
                self.on_pages[given[page], given[number]] = this
                if at == COMBO_MADE:
                    self.set(this + 0x6C, self.control())
            if at == LINE_ADDED:
                self.set(this + 0x80, self.dword(this + 0x80) + 1)
            self._return(int(len([t for t in self.trace if isinstance(t, tuple) and t[0] == hex(PAGE_PUT)]) != self.refused) if at == PAGE_PUT
                         else 1, pops)
        elif at == TEXT_SET:
            held = self.dword(a)
            self.trace.append(("words", self.shown_argument(this), bytes(uc.mem_read(held + 12, 2 * self.dword(held + 8)))))
            self._return(0, 4)
        elif at == BY_KEY:
            key = self.text(b)
            self.words = "" if self.of("key", key).random() < 0.05 else key[9:9 + self.of("long", key).randint(1, 20)]
            self.trace.append(("key", key))
            self._return(self.words_put(a) if self.of("known", key).random() < 0.9 else 0, 8)
        elif at == MEASURED:
            raw = bytes(uc.mem_read(a, 200)).decode("utf-16-le", "replace").split("\0")[0]
            self.trace.append(("measured", raw, self._args(5)[3:]))
            self._return(len(raw) * self.each, 20)
            uc.reg_write(self.x.UC_X86_REG_EDX, 14)
        elif at == AT_EXIT:
            self._return(0, 0)
        else:
            slot = (at - WINDOW_SLOTS) // 4
            if slot == 0x2F:                        # a control by its number
                found = self.on_pages.get((this, a), 0)
                if not found:
                    found = self.on_pages[this, a] = self.control()
                self._return(found, 4)
            elif slot == 0x2A:                      # the place inside it
                self.set(a, *self.place)
                self._return(a, 4)
            else:
                self.trace.append((f"slot {slot:x}", self.shown_argument(this), a if slot != 0x2A else 0))
                self._return(0, 4)

    def panel(self, r: random.Random) -> object:
        """The panel's pages made, and what's on them."""
        self.each = r.choice((4, 7, 9))
        left, top = r.randint(0, 200), r.randint(0, 700)
        long, short = r.randint(300, 1200), r.randint(60, 299)
        self.place = (left, top, left + long, top + short) if r.random() < 0.6 else (left, top, left + short, top + long)
        self.refused = r.choice((0, 0, 0, r.randint(1, 7)))
        self.uc.mem_write(WINDOW_SLOTS + 0x400, struct.pack("<64I", *(WINDOW_SLOTS + 4 * n for n in range(64))))
        self.set(SELECTION_PANEL, self.control())
        self.set(FONTS, self.given(*[self.given(*[0] * 8) for _ in range(4)]))

        def look() -> int:
            state = self.given(0, 1000, 0, self.given(r.randrange(3), 0xFFFFFFFF, *[0] * 4), 1, 0, *[0] * 50)
            return self.given(0, 1000, r.randint(6, 40), r.randint(2, 12), 0, self.given(self.given(0, 0, 0, state)), 1, 1,
                              *[0] * 10)
        self.looks = [look() for _ in range(100)]
        self.set(LOOKS - 4, 0, self.given(*self.looks), 100)
        level = self.give(bytes(0x1C4))
        self.uc.mem_write(level + 0x5C, bytes([r.randint(0, 2)]))       # what its water is called
        self.set(LEVEL, level)
        editor = self.give(bytes(0x1600))
        try:
            got = self.run(PAGES, editor, editor + 0x14D4)
        except Stuck as e:              # a font too wide for the panel: by both, or it's a difference
            if "UC_ERR_EXCEPTION" not in str(e):
                raise
            self.stuck = "divided by 0"
            return self.stuck
        return [got, [self.shown_argument(v) for v in struct.unpack("<9I", self.uc.mem_read(editor + 0x14D4, 36))],
                hash(bytes(self.uc.mem_read(editor, 0x14D4))), len(self.live)]

    def ground(self) -> list[int]:
        """The heights, and those the level's copy has."""
        return [hash(bytes(self.uc.mem_read(at, 0x20000))) for at in (HEIGHTS, HEIGHTS_KEPT)]

    def slopes(self, r: random.Random) -> object:
        """A level's ground, and its slopes limited: round what a brush changed,
        from the level's middle, and everywhere."""
        left, top = r.choice((0, 4, r.randint(4, 200))), r.choice((0, 4, r.randint(4, 200)))
        right, bottom = min(255, left + r.randint(6, 40)), min(255, top + r.randint(6, 40))
        level = self.give(bytes(0x1C4))
        self.set(level + 8, left, top, right, bottom)
        self.set(LEVEL, level)
        self.set(SHOWN, r.choice((0, level)))
        rise, flat, around = r.choice((0, 90, 600, 3000)), r.random(), r.randint(0x300, 0x1000)
        for y in range(max(0, top - 2), min(256, bottom + 3)):
            for x in range(max(0, left - 2), min(256, right + 3)):
                at = y * 256 + x
                self.uc.mem_write(KIND_GRID + at, bytes([r.randint(0, 7) | r.choice((0, 0x80))]))
                up = around + (0 if r.random() < flat else r.randint(0, rise))
                self.uc.mem_write(HEIGHTS + at * 2, struct.pack("<H", up))
                self.uc.mem_write(HEIGHTS_KEPT + at * 2, struct.pack("<H", up & 0xFFF))
        out: list[object] = []
        for _ in range(3):
            how = r.randint(0, 3)
            area = left, top, right, bottom
            if how > 1 and right - left > 1 and bottom - top > 1:
                x, y = r.randint(left, right - 2), r.randint(top, bottom - 2)
                area = x, y, r.randint(x + 1, right), r.randint(y + 1, bottom)
                if how == 3:            # a brush over the level's edge
                    x, y, off = r.randint(left, right - 1), r.randint(top, bottom - 1), r.randint(0, 4)
                    area = max(left, x - off), max(top, y - off), min(right, x + off + 1), min(bottom, y + off + 1)
            if area[2] > area[0] and area[3] > area[1]:
                out.append((area, self.run(SLOPES, 0x1234, *area, int(how in (1, 2)), r.choice((0x200, 0x200, 0x80, 0x700)))))
                out.extend(self.ground())
                for _ in range(6):      # the brush again
                    at = r.randint(top, bottom - 1) * 256 + r.randint(left, right - 1)
                    self.uc.mem_write(HEIGHTS + at * 2, struct.pack("<H", r.randint(0x300, 0x1A3F)))
        return out, len(self.live)

    def beams(self, r: random.Random) -> object:
        """A tree drawn for an effect between two places before the camera."""
        which = r.choice(BEAMS)
        out: list[object] = [which]
        got = self.run(which, *self.tree_there(r))
        if "8370" not in which:
            out.append(got)
        out += [*struct.unpack("<16f", self.uc.mem_read(TO_MAP, 64)), self.dword(0x9FD5A8), self.dword(0x9FE240)]
        return [out, [list(t) if isinstance(t, tuple) else t for t in self.trace]]

    def sprites(self, r: random.Random) -> object:
        """A tree's picture before the camera or on the ground, for an effect or a puff."""
        which = r.choice(list(SPRITES))
        tree, effect = self.tree_there(r)
        at = [r.uniform(-1, 0), r.uniform(-1, 0), r.uniform(0, 1), r.uniform(0, 1)]
        sizes = [v * r.uniform(0.1, 6) for v in at] + [v * r.uniform(0.1, 6) for v in at]
        self.uc.mem_write(tree + 0x394, struct.pack("<9f", *sizes, r.uniform(-1, 1)))
        self.set(tree + 0x370, 14 if which.endswith("48d0") or r.random() < 0.1 else 4)
        if SPRITES[which] == "treedraw":        # a puff: its ticks are words
            whole = r.randint(1, 60)
            self.uc.mem_write(effect + 0xC, struct.pack("<HH", r.randint(0, whole), whole))
        for at_ in (EVERYWHERE, GROUND_LIGHT):
            self.uc.mem_write(at_, struct.pack("<4f", *(r.uniform(0, 1.2) for _ in range(4))))
        got = self.run(which, tree, effect)
        out = [which, *struct.unpack("<16f", self.uc.mem_read(TO_MAP, 64)), self.dword(UNLIT)]
        if "52e0" not in which:
            out.append(got)
        return [out, [list(t) if isinstance(t, tuple) else t for t in self.trace]]

    def tree_there(self, r: random.Random) -> tuple[int, int]:
        """A tree, the effect it's drawn for, and the camera, the ground's light and the backend."""
        def floats(at: int, *values: float) -> None:
            self.uc.mem_write(at, struct.pack(f"<{len(values)}f", *values))

        tree, table = self.give(bytes(0x430)), self.give(bytes(4 * 360))
        effect = self.give(bytes(0x70))
        self.set(table + 0x580, WHERE_TO)
        self.set(effect, table)
        x, y = r.randint(0x1000, 0x8000), r.randint(0x1000, 0x8000)
        far = r.choice((40, 600, 3000))
        self.end = (x + r.randint(-far, far), y + r.randint(-far, far), r.randint(0, 0x1FFF))
        self.uc.mem_write(effect + 0x24, struct.pack("<3H3B", x, y, r.randint(0, 0xFFFF), *(r.randint(0, 255) for _ in range(3))))
        whole = r.randint(1, 60)
        self.set(effect + 0x68, r.randint(0, whole), whole)
        self.set(tree + 0x378, r.randint(0, 3), r.randint(1, 16), r.randint(1, 4), r.randint(1, 4), r.choice((0, 0, 3)))
        floats(tree + 0x38C, r.uniform(0.1, 1), r.uniform(0.1, 1))
        floats(tree + 0x3B4, 0.2, r.uniform(0.05, 0.8))
        self.set(tree + 0x3C0, r.randint(0, 1))
        floats(tree + 0x3D0, *(r.random() for _ in range(3)))
        self.set(tree + 0x3E0, r.randint(0, 1))
        floats(tree + 0x3E4, *(r.random() for _ in range(4)))
        self.set(tree + 0x40C, 0x12340000)
        self.set(tree + 0x414, 0x4321)
        floats(TO_MAP, *(r.uniform(-1, 1) for _ in range(12)), x / 256, y / 256, 1, 1)
        a, slope = r.uniform(0, 6.28), r.uniform(0.3, 1.4)
        ca, sa, cb, sb = math.cos(a), math.sin(a), math.cos(slope), math.sin(slope)
        m = [ca, sa * cb, sa * sb, 0, -sa, ca * cb, ca * sb, 0, 0, -sb, cb, 0]
        floats(TO_CAMERA, *m, *((40 if k == 2 else 0) - x / 256 * m[k] - y / 256 * m[4 + k] for k in range(3)), 1)
        floats(NEARNESS, 800)
        floats(CENTRE, 512, 384)
        floats(TEXTURE_SIZE, 1)
        floats(0x9FE268, r.choice((1, 255)))
        self.set(0x788BC4, r.getrandbits(20))
        self.set(0x9FDA50, r.randint(0, 255))
        for k in range(256):
            floats(0xA8C938 + 4 * k, math.cos(k * math.pi / 128))
            floats(0xA8CD38 + 4 * k, math.sin(k * math.pi / 128))
        left, top = x // 256 - r.randint(-1, 6), y // 256 - r.randint(-1, 6)
        self.set(0x770880, left, left + 9, top, top + 9)
        self.set(0xA415BC, 10)
        self.set(0xA415AC, self.give(b"".join(struct.pack("<4fI2f", *(r.uniform(0, 0.4) for _ in range(3)), 0, 0, r.uniform(0, 255), 1)
                                              for _ in range(100))))
        for grid, wide in ((0xA41558, 4), (0xA41570, 3)):       # the light on the ground, and in the water
            self.set(grid, self.give(struct.pack(f"<{100 * wide}f", *(r.random() for _ in range(100 * wide)))))
        self.uc.mem_write(WATER + 2 * (y // 256 * 256 + x // 256), struct.pack("<H", r.randint(0, 1)))
        for at, (pointer, _) in BACKEND.items():
            self.set(pointer, at)
        return tree, effect

    def named_child(self, at: int) -> int:
        return next((k for k, v in self.children.items() if v == at), -1)

    def video(self, r: random.Random) -> object:
        """A file with several films' texts, read for one, and each of them shown."""
        words = "we the base attack enemies in formidable commander of ore".split()
        names = [r.choice(("One", "Two", "Three", "FOUR")) for _ in range(r.randint(1, 4))]
        lines = []
        for name in names:
            lines += [r.choice(("", "// more", "  ")), f"cutscene {name}", r.choice(("{", " {", "\t{ ", "x"))]
            for _ in range(r.randint(0, 5)):
                said = " ".join(r.choice(words) for _ in range(r.randint(1, 30)))
                lines.append(r.choice((f' text {r.random():.4f} "{said}"',) * 6 + (f"PosY {r.random():.3f}", "PosY", "text",
                                       "", "//x", f'text {r.random():.3f} {said}', f'text 0.5 "{said}')))
            lines.append(r.choice(("}", "}", "}", "")))
        self.words = "\n".join(lines)
        out: list[object] = [self.run("FUN_0068e370", 0, self.held(r.choice(names + ["Five"])))]
        count = self.dword(SUBTITLES + 8)
        texts = []
        for i in range(count):
            held, at, down = struct.unpack("<Iff", self.uc.mem_read(self.dword(SUBTITLES + 4) + 12 * i, 12))
            texts.append((bytes(self.uc.mem_read(held + 12, 2 * self.dword(held + 8))), at, down))
        out.append(texts)
        state = self.given(0, 1000, 0, self.given(0), 1)
        entry = self.given(0, 0, 0, state)
        look = self.given(0, 0, 0, 0, 0, self.given(entry), 1, 0)
        self.set(LOOKS, self.given(*[look] * 60))
        self.set(FONTS, self.given(0x1234))
        table = self.given(*[CLOSED if i == 44 else CHILD if i == 47 else 0 for i in range(60)])
        window = self.given(table, *[0] * 40)
        left, top = r.randint(0, 300), r.randint(0, 200)
        for number in (0x488, *(n for n in range(0x2429, 0x2433) if r.random() < 0.4)):
            self.children[number] = self.given(table, *[0] * 7, left, top, left + r.choice((256, 384)),
                                               top + r.choice((192, 288)), *[0] * 30)
        self.each = r.choice((3, 5, 7))
        for index in (M32, *range(min(count, 5))):
            try:
                self.run("FUN_0068f220", 0, window, index)
            except Stuck:               # a text without a letter: both divide by its 0 lines
                out.append("divided")
                self.error = None
        return out

    def scanned(self, at: int, pattern: int) -> int:
        """swscanf, of a mark's text: numbers, characters and names."""
        def wide(at: int) -> str:
            out = b""
            while (c := bytes(self.uc.mem_read(at + len(out), 2))) != b"\0\0" and len(out) < 2000:
                out += c
            return out.decode("utf-16-le", "replace")
        text, how, got, out = wide(at), wide(pattern), 0, iter(self._args(12)[2:])
        for part in re.findall(r"%\d*[a-z]|.", how):
            if part[0] != "%":
                if not text.startswith(part):
                    return got
                text = text[1:]
                continue
            if part != "%c":
                text = text.lstrip()
            if not text:
                return got or M32
            if part == "%c":
                self.uc.mem_write(next(out), text[0].encode("utf-16-le"))
                text = text[1:]
            elif part[-1] == "s":
                word = text.split()[0][:int(part[1:-1])]
                self.uc.mem_write(next(out), word.encode("utf-16-le") + b"\0\0")
                text = text[len(word):]
            else:
                number = re.match({"i": r"[+-]?(0[xX][0-9a-fA-F]+|\d+)", "d": r"[+-]?\d+", "x": r"[+-]?(0[xX])?[0-9a-fA-F]+"}[part[-1]],
                                  text)
                if not number:
                    return got
                base = 16 if part == "%x" else 0 if number[0].lower().find("0x") >= 0 else 10
                self.set(next(out), int(number[0], base))
                text = text[number.end():]
            got += 1
        return got

    def layout(self, r: random.Random) -> object:
        """A window's text, with every kind of mark, made into its image."""
        def bits(*values: float) -> tuple[int, ...]:
            return struct.unpack(f"<{len(values)}I", struct.pack(f"<{len(values)}f", *values))

        def texture(size: int) -> int:
            return self.given(0, 1000, 0, 0, 0, 0, 0, 0, self.given(0, 0, 0, size, size, *[0] * 20), 1, *[0] * 16)

        self.set(TEXTURE_EDGES, *bits(0.5 / 32, 0, -0.5 / 32))
        self.set(MOMENT, r.randint(0, 5000))
        self.set(PIXELS, *bits(r.choice((640.0, 800.0, 1024.0))))
        self.textures = {f"pic{n}": texture(n) for n in (16, 32, 64)}
        self.sounds = {f"beep{n}": self.given(self.given(*[SOUND_HELD] * 6), 1000, *[0] * 20) for n in range(2)}
        fonts = []
        for _ in range(3):
            font = bytearray(0x52090)
            wide, drawn = r.choice((4, 6, 9)), r.random() < 0.5
            for c in range(0x200):
                struct.pack_into("<BBBH", font, 0x5C + 5 * c, c * 7 & 0x7F, c * 3 & 0x7F, wide + (c * 5 % 4 if drawn else 0),
                                 0xFFFF if c == 32 else 0)
            font[0x50060:0x52060] = b"\xFF" * 0x2000
            height = r.choice((9, 12, 15))
            struct.pack_into("<ibbxx4xiBBxx", font, 0x52060, height, r.choice((0, 1, -1)), r.choice((0, 1, -1, 2)), 100,
                             height - 3, 3)
            struct.pack_into("<5I", font, 0x52074, 0, self.given(texture(128)), 1, 1, 1)
            fonts.append(self.give(bytes(font)))
        self.set(FONTS, self.given(*fonts))

        def look(count: int) -> int:
            """States, 16 to a bucket, each with a font, a colour (kind 0) and maybe a sound."""
            first = 0
            for n in reversed(range(count)):
                values = self.given(0, 0, 1, r.getrandbits(24) | 0xFF000000, 0xFFFF0000, 0) if r.random() < 0.8 else \
                    self.given(0, 0, 0xFFFF0000, 0)
                font = self.given(r.randrange(3), 0xFFFFFFFF)
                self.uc.mem_write(font + 8, bytes(self.uc.mem_read(values + 8, 16)))
                state = self.given(0, 1000, 0, font, 1, 0, *[0] * 50)
                first = self.given(first, 0, n, state)
            return self.given(0, 0, 0, 0, 0, self.given(first), 1, count, *[0] * 10)
        looks = [look(r.randint(2, 4)) for _ in range(3)]
        many = r.choice((100, 100, 50))
        self.set(LOOKS - 4, 0, self.given(*[looks[i % 2] if i != 99 else looks[2] for i in range(100)]), many)
        words = "we the base attack enemies in formidable commander of ore & a b&c <<> \t".split(" ")

        def number(*usual: int) -> int:
            return r.choice(usual) if r.random() < 0.85 else r.choice((-1, 0, 1, 255, 256, 65535, 65536))

        # some texts have mostly tabs, pictures, paragraphs, or what sounds and waits
        some = r.choice((range(26), range(26), (18, 19, 20, 21, 21, 21, 22, 22, 23), (0, 3, 6, 8, 11, 16, 23, 23, 23),
                         (16, 16, 17, 23, 24, 24, 25), (6, 7, 7, 8, 8, 23)))

        def mark() -> str:
            n = r.choice(some)
            return (
                f"<r{number(10, 200)}>", f"<g{number(10, 200)}>", f"<b{number(10, 200)}>", f"<0x{r.getrandbits(32):08x}>", "<*>",
                "<<>", f"<a{number(65, 98)}>", f"<a{r.choice('cwx')}{number(3, 90)}>",
                f"<a{r.choice('cw')}{number(3, 90)},{r.choice(('', chr(39)))}{r.choice(('beep0', 'beep1', 'none'))}{r.choice((chr(39), chr(39), ''))}>",
                f"<f{number(0, 1, 2, 3)}>", "<f->", "<f>", f"<l{number(20, 7)}>", f"<l{number(20, 7)},{number(3, 9)}>",
                f"<l{number(20, 7)},{number(3, 5)},{number(4, 8)}>", "<l>", "<br>", "<sh>", "<t>", "<t+>", "<t->",
                f"<t{number(1, 2, 3)}>", f"<t{number(1, 2, 3)}{r.choice(('=', '=', 'x'))}{number(30, 90, 150)}{r.choice(('', 'l', 'r', 'c', '%', '%l', '%r', '%c', 'q'))}>",
                r.choice((f"<ico{r.choice(('', '20', '40'))}{r.choice('bjt')}{number(0, 9)}{r.choice('blx')},'{r.choice(('pic16', 'pic32', 'pic64', 'gone'))}'>",
                          f"<ico24{r.choice('bjt')}{number(0, 9)}{r.choice('blx')},{r.randrange(8)},{r.randrange(8)},{r.randint(9, 60)},{r.randint(9, 60)},'pic64'>")),
                f"<p{r.choice('lrac')},f={number(0, 15)},r={number(0, 20)},i={number(0, 50)}>", r.choice(("<p/>", "<p>", "<u>", "<c>", "<zz>", "<q", "<px>")))[n]
        parts, often = [], r.choice((0.0, 0.1, 0.4))
        if 21 in some and r.random() < 0.7:
            parts = [f"<t{n + 1}={r.randint(1, 60) + 60 * n}{r.choice(('', 'l', 'r', 'c', 'r', 'c'))}>" for n in range(r.randint(1, 4))]
        for _ in range(r.randint(0, 25)):
            parts.append(mark() if r.random() < often else r.choice(words) + r.choice((" ", " ", "", "\n", "\r\n", "\f")))
        if r.random() < (0.9 if 16 in some else 0.1):
            at = r.randrange(len(parts) + 1)
            parts.insert(at, f"<p{r.choice('lrac')},f={r.randint(0, 20)},r={r.randint(0, 20)},i={r.randint(0, 60)}>")
            if r.random() < 0.8:
                parts.insert(r.randrange(at + 1, len(parts) + 1), "<p/>")
        text = "".join(parts)
        flags = r.choice((0, 0x40, 0x40, 0x40, 0x140, 0x60, 0x100)) | r.choice((0, 1, 2)) | r.choice((0, 4, 8)) | r.choice((0, 0, 0x10)) \
            | r.choice((0, 0, 0, r.randint(1, 60))) << 12 | r.choice((0, 0, 0, r.randint(1, 60))) << 22
        left, top = r.randint(0, 50), r.randint(0, 50)
        self.place = (left, top, left + r.choice((60, 150, 400)), top + r.choice((20, 60, 200)))
        self.slots = dict.fromkeys(range(0, 0xC0, 4), 1) | {
            0x28: r.randrange(2), 0x2C: self.give(text.encode("utf-16-le") + b"\0"), 0x30: flags, 0x4C: int(r.random() < 0.4)}
        window = self.given(self.given(*[WINDOW_SLOTS + 4 * n for n in range(0, 0xC0, 4)]), 1000, *[0] * 5, looks[0], *[0] * 40)
        self.entry["an empty image"] = IMAGE_EMPTY
        out: list[object] = [text]

        def numbers(array: int) -> list[int]:
            return [self.dword(self.dword(array + 4) + 4 * i) for i in range(self.dword(array + 8))]
        for image in (self.given(*[0] * 40), self.given(*[0] * 40)):
            self.run("an empty image", image)
            try:
                out.append(self.run("Class_0075a2f8::FUN_006745b0", window, image, 0))
            except Stuck as e:          # by both, or it's a difference
                self.stuck, self.error = str(e), None
                return [*out, "stuck"]
            held = self.dword(image + 0x24)
            out += [bytes(self.uc.mem_read(held + 12, 2 * self.dword(held + 8))), self.dword(image + 0x20), numbers(image + 0x2C),
                    [bytes(self.uc.mem_read(at, 0x34)) + bytes(self.uc.mem_read(at + 0x38, 0x24)) for at in numbers(image + 0x70)],
                    [numbers(self.dword(image + 0x60) + 0x14 * i) for i in range(self.dword(image + 0x64))], numbers(image + 0x84),
                    bytes(self.uc.mem_read(window, 0x80)), [self.dword(at + 4) for at in self.sounds.values()]]
        return out

    def cell(self, r: random.Random) -> object:
        """A point among four corners, sometimes on them, seen from either side."""
        def bits(*values: float) -> tuple[int, ...]:
            return struct.unpack(f"<{len(values)}I", struct.pack(f"<{len(values)}f", *values))

        self.set(0xA51A44, r.random() < 0.95)
        place = self.given(*bits(r.choice((-1.0, 0.0, 0.5, 2.0))))
        out: list[object] = []
        for _ in range(40):
            step = r.choice((1.0, 0.37))
            x, y = r.randint(0, 40) * step, r.randint(0, 40) * step
            corners = [(x + r.randint(-3, 3) * step, y + r.randint(-3, 3) * step, r.random()) for _ in range(4)]
            if r.random() < 0.6:
                corners = [(x + dx * r.uniform(0, 3), y + dy * r.uniform(0, 3), r.random())
                           for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1))]
                if r.random() < 0.5:
                    corners[1], corners[2] = corners[2], corners[1]
                corners = [corners[0], corners[1], corners[2], corners[3]]
            out.append(self.run("FUN_005c9c30", 0, *bits(x, y), place, *bits(*(v for c in corners for v in c)),
                                r.randint(0, 1)))
            out.append(self.dword(place))
        return out

    def sse(self, r: random.Random) -> object:
        """A node somewhere before the camera, among cells with their own light."""
        def floats(at: int, *values: float) -> None:
            self.uc.mem_write(at, struct.pack(f"<{len(values)}f", *values))

        def turned(at: int, *place: float) -> None:
            a, b = r.uniform(-3.2, 3.2), r.uniform(-1.3, 1.3)
            ca, sa, cb, sb = math.cos(a), math.sin(a), math.cos(b), math.sin(b)
            floats(at, ca, sa * cb, sa * sb, 0, -sa, ca * cb, ca * sb, 0, 0, -sb, cb, 0, *place, 1)

        x, y = r.uniform(20, 200), r.uniform(20, 200)
        turned(TO_MAP, x, y, r.uniform(0, 8))
        turned(TO_CAMERA, 0, 0, 0)
        m = struct.unpack("<16f", self.uc.mem_read(TO_CAMERA, 64))
        away = r.choice((3, 12, 40, 200))
        floats(TO_CAMERA + 48, *(r.uniform(-1, 1) - x * m[k] - y * m[4 + k] + (away if k == 2 else 0) for k in range(3)))
        count = r.choice((1, 3, 8, 15, 16, 17, 23, 40))
        fours = (count + 3) // 4
        node, texture = self.give(bytes(0x60)), self.give(bytes(0x80))
        data = b""
        for _ in range(fours):
            data += struct.pack("<40f", *(r.uniform(-3, 3) for _ in range(12)), *(r.uniform(-1, 1) for _ in range(12)),
                                *(r.uniform(0, 1) for _ in range(12)), 0, 0, 0, 0)[:0x90]
            data += struct.pack("<8H", *[0xFFFF] * 8)
        vertices = bytearray(data)
        for i in range(1, count):
            for word in (0x90, 0x98):
                if r.random() < 0.2:
                    same = r.randrange(i)
                    if vertices[same // 4 * 0xA0 + word + same % 4 * 2:][:2] != b"\xff\xff":
                        continue
                    struct.pack_into("<H", vertices, i // 4 * 0xA0 + word + i % 4 * 2, same)
                    for row in range(3):
                        of, to = ((v // 4 * 0xA0 + (0x30 if word == 0x90 else 0) + row * 16 + v % 4 * 4) for v in (same, i))
                        vertices[to:to + 4] = vertices[of:of + 4]
        self.set(node + 4, self.give(bytes(vertices)))
        self.set(node + 0x14, count)
        self.set(node + 0x2C, texture)
        self.set(texture + 0x44, r.choice((0, 0, 8, 0x20, 0x40, 0x48)))
        self.set(VERTICES, self.give(bytes(0x40 * fours * 4)))
        wide, high = r.randint(4, 30), r.randint(4, 30)
        cells = self.give(b"".join(
            struct.pack("<4fI2f", *(r.uniform(0, 0.6) for _ in range(3)), r.choice((r.uniform(20, 254), 255.0)),
                        r.randint(0, 3), 255, 1) for _ in range(wide * (high + 2) + 2)))
        self.set(LIT_CELLS, self.given(0, cells, wide * high))
        self.set(LIT_WIDTH, wide)
        self.set(LIT_TOP, int(y) - high // 2)
        self.set(LIT_LEFT, int(x) - wide // 2)
        floats(SCREEN, 768, 1024)
        floats(MOUSE, r.uniform(0, 768), r.uniform(0, 1024))
        floats(CENTRE, 512, 384)
        floats(NEARNESS, 800)
        floats(DEPTH_OFFSET, 0)
        floats(TEXTURE_SIZE, 1)
        floats(SUNLIGHT, *(r.uniform(0, 1) for _ in range(12)), *(0.4, -0.5, 0.76))
        self.uc.mem_write(SUNLIGHT + 0x40, struct.pack("<3f", 0.4, -0.5, 0.76))
        self.set(CLOCK, r.getrandbits(16))
        self.set(VIEW, 0)
        self.set(VIEWS, self.give(bytes(0x48)))
        self.set(LEVELS_SEEN, self.give(bytes(0x84) + struct.pack("<I", count < 16 and r.random() < 0.2) + bytes(0x50)))
        for row in range(256):
            self.uc.mem_write(WATER + row * 512, struct.pack("<H", r.randint(0, 0x900)) * 256)
        got = self.run("FUN_0062c690", 0, node)
        out: list[object] = [got]
        for i in range(count):
            v = struct.unpack("<16f", self.uc.mem_read(self.dword(VERTICES) + 0x40 * i, 64))
            out.append([*v[:6], v[8], v[9], self.dword(self.dword(VERTICES) + 0x40 * i + 0x28), *v[11:]])
        return out

    def seen(self, at: int, size: int) -> object:
        """An object, and what it has in memory of its own."""
        held = bytes(self.uc.mem_read(at, size))
        return held, [bytes(self.uc.mem_read(v, self.live[v])) for v in struct.unpack(f"<{size // 4}I", held)
                      if v in self.live]

    def call_line(self, r: random.Random) -> None:
        """The report's line, of its caller's arguments (__cdecl), no longer
        than there's room for: a longer one isn't ended, in the original."""
        args = [self.give(b"%d %s\r\n"), r.randrange(100), self.give(b"x" * r.choice((3, 100, 240)))]
        try:
            self.call(LINE, 0, *args)
        except Stuck as e:
            if "the stack isn't as it was" not in str(e):
                raise


ONE = {"coded": Machine.coded, "said": Machine.said, "files": Machine.files_there, "crash": Machine.crash,
       "texts": Machine.texts, "script": Machine.script, "tiles": Machine.tiles, "slopes": Machine.slopes, "panel": Machine.panel, "sse": Machine.sse, "cell": Machine.cell, "video": Machine.video, "beams": Machine.beams,
       "sprites": Machine.sprites,
       "layout": Machine.layout}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", nargs="*", choices=[*KINDS, []], help="which; all without")
    ap.add_argument("--runs", type=int, default=400)
    args = ap.parse_args()
    orig = equivcheck.Original()
    failed = 0
    for kind in args.name or KINDS:
        bad = skipped = 0
        seen: set[int] = set()
        for n in range(args.runs):
            sides = [Machine(orig, ours, kind, n) for ours in (False, True)]
            given = [(ONE[kind](m, random.Random(n)), m.trace) for m in sides]
            seen |= sides[0].blocks
            one = given[0][0]
            if kind == "tiles" and isinstance(one, list) and isinstance(one[-1], str) and DIVIDED in one[-1]:
                skipped += 1            # the original has divided by 0: so far, then
                before, ours_too = one[:-1], given[1][0]
                given = [(before, []), (ours_too[:len(before)] if isinstance(ours_too, list) else ours_too, [])]
            skipped += bool(sides[0].stuck)
            if kind == "tiles":         # what the map is told, in whichever order
                given = [(got, sorted(trace, key=str)) for got, trace in given]
            if given[0] != given[1]:
                bad += 1
                if bad <= 3:
                    print(f"handcheck: {kind} {n}: the original's {given[0]}\n  ours {given[1]}")
        failed += bad
        print(f"handcheck: {kind}: {args.runs} runs, {bad} differ"
              + (f", {skipped} the original doesn't end" if skipped else "") + "; the original's blocks: " + ", ".join(
            f"{name} {len(starts & seen)} of {len(starts)}" for name in KINDS[kind]
            for starts in [set(orig.flow(sides[0].entry[name]).leaders)]))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
