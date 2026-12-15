# Moon2510

A port of TopWare/Reality Pump's *Earth 2150: Escape from the Blue Planet*
(Windows, 2000), built from a decompilation of its executable. The goal is
a modern native game for Linux and Windows (x86-64 first), with modern
multiplayer in place of the original's DirectPlay.

**You need your own copy of the game** (Steam: Earth 2150 Trilogy, app
253880). None of the game's code or data is in this repository, and none
ever will be: the port reads the player's own install.

Status: **phase 1 done**, phase 2 next. The player's files import and
check, nothing of the game can be committed, a Ghidra project is rebuilt
from the executable and our shared names (`make analyze`), `.text` is
cut into the game's code and its libraries, and compiled functions can
be compared with the original's, compiled by VC6 under Wine with flags
that zlib proves (`make zlib-check`). The map has its first pass: the
script interface's natives, 386 classes, the subsystems and the
DirectPlay seam. Nothing of the game is decompiled yet.
docs/ROADMAP.md has the plan; **docs/CONTRIBUTING.md has what you can do
now**, with or without an AI agent.

## Setup

```
make setup     # once: the pre-commit hook that keeps the game out of git
make import    # copy the Steam install into orig/ and check every file's sha1
make import GAME=/path/to/Earth2150   # or from any directory with Earth2150.exe
make check     # orig/ still matches e2150.sha1
make analyze   # the Ghidra project (ghidra/) and the map (build/map/), needs Ghidra 11.4+
make selftest  # what CI runs: nothing of the game tracked, config/ well-formed
```

`orig/` is ignored by git, and `tools/guard.py` refuses any commit that
contains a file of the game (by sha1), any of its kinds of file, anything
under the derived directories, or anything over 512 KB.

## Layout

| path | what |
| --- | --- |
| `e2150.sha1` | every file of Steam's 2.8.7.1 install, what `make import` checks |
| `tools/import.sh` | finds the Steam install and copies it to `orig/`, checked |
| `tools/guard.py`, `tools/hooks/pre-commit` | nothing of the game committed |
| `orig/` | the player's install (ignored) |
| `config/regions.tsv` | `.text` cut into game, zlib, asm, imports, crt, with evidence |
| `config/symbols.tsv` | our names for the executable's functions and data, with evidence |
| `tools/analyze.py`, `tools/map.py` | the Ghidra project from the executable and `config/`; the map |
| `tools/symbols.py`, `tools/regions.py` | `config/` checked: well-formed, and against the call graph |
| `tools/export_names.py` | names given in the Ghidra GUI into `config/symbols.tsv` |
| `tools/fcompare.py` | compiled functions compared with the original's |
| `tools/get_vc6.sh`, `tools/vc6.sh` | VC6 from your own disc (outside the repo); `cl` under Wine |
| `tools/zlib_check.py` | the toolchain's test: zlib 1.1.3 built with VC6 against the game's |
| `docs/DECOMPILING.md` | the compiler and its flags |
| `config/classes.tsv`, `config/objects.tsv` | classes from vtables (generated, names by hand); object boundaries |
| `tools/classes.py`, `tools/script_bindings.py`, `tools/subsystems.py`, `tools/objects.py` | the map's passes |
| `docs/SCRIPTS.md`, `docs/CLASSES.md`, `docs/SUBSYSTEMS.md` | the script interface, the classes, the subsystems and objects |
| `tools/genv.py` | finds Ghidra and its JDK; opens the project from Python |
| `ghidra/`, `build/` | the project and the map (ignored, rebuilt) |
| `docs/CONTRIBUTING.md` | setup, what to work on, pull requests |
| `docs/ANALYSIS.md` | the project, `config/`, naming, the comparer |
| `docs/LAYOUT.md` | the install and the executable: what is known |
| `docs/ROADMAP.md` | the phases, from the decompilation to the port |

## Credits

The structure and rules follow the author's other decompilations,
FutureTankSR (Steel Reign), DozerEncore (Blast Corps) and Fuse64
(Bomberman 64). The method for a PC game follows LEGO Island's
isledecomp/isle-portable, re3 and OpenRCT2.

Earth 2150 is a trademark of its owners. This project isn't affiliated
with or endorsed by them.
