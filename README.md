# Moon2510

A port of TopWare/Reality Pump's *Earth 2150: Escape from the Blue Planet*
(Windows, 2000), built from a decompilation of its executable. The goal is
a modern native game for Linux and Windows (x86-64 first), with modern
multiplayer in place of the original's DirectPlay.

**You need your own copy of the game** (Steam: Earth 2150 Trilogy, app
253880). None of the game's code or data is in this repository, and none
ever will be: the port reads the player's own install.

Status: **phase 0**. The repository is set up, the player's files import
and check, and nothing of the game can be committed. Nothing is decompiled
yet. docs/ROADMAP.md has the plan.

## Setup

```
make setup     # once: the pre-commit hook that keeps the game out of git
make import    # copy the Steam install into orig/ and check every file's sha1
make import GAME=/path/to/Earth2150   # or from any directory with Earth2150.exe
make check     # orig/ still matches e2150.sha1
make selftest  # what CI runs: nothing of the game tracked, the tools parse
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
| `docs/LAYOUT.md` | the install and the executable: what is known |
| `docs/ROADMAP.md` | the phases, from the decompilation to the port |

## Credits

The structure and rules follow the author's other decompilations,
FutureTankSR (Steel Reign), DozerEncore (Blast Corps) and Fuse64
(Bomberman 64). The method for a PC game follows LEGO Island's
isledecomp/isle-portable, re3 and OpenRCT2.

Earth 2150 is a trademark of its owners. This project isn't affiliated
with or endorsed by them.
