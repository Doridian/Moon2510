# Analysis: the Ghidra project, the map, names

Everyone with the game builds the same Ghidra project from the same inputs:
the executable (`orig-lostsouls/`, checked by sha1) and `config/`. Only `config/`
is shared through git. The project (`ghidra-lostsouls/`) and the map (`build/lostsouls/map/`)
are ignored, and rebuilt by `make analyze`.

## Requirements

- Ghidra 11.4 or later (12.2 is what this was written with), found through
  `GHIDRA_INSTALL_DIR` or `ghidraRun`/`analyzeHeadless` on PATH.
- A JDK 21 or later, through `JAVA_HOME`, `java` on PATH, or the one
  Ghidra's package wraps (Nix).
- Python 3.12 or later; `make setup` makes the venv `.env/` from
  `pyproject.toml` and `uv.lock` (with `uv` if it's there, else pip 25.1+)
  and prints the Ghidra and JDK it found. After changing a dependency,
  `uv lock`.
- The tools are type-annotated: `make typecheck` runs ty over `tools/`
  (CI does too). Annotate what you add.

## make analyze

`tools/analyze.py`:

1. Imports `orig-lostsouls/LostSouls.exe` into `ghidra-lostsouls/lostsouls` and runs Ghidra's
   analysis headless, the first time or with `FRESH=1` (about 3 minutes).
2. Makes a function at every pointer into `.text` that has none: tables
   in data, and addresses that instructions store or pass (the asm
   region's 132 entry points, the game's callbacks). About 1100 of them.
3. Drops Function ID's library names inside the game region. They're
   false positives: MFC and WIA names on the game's functions.
4. Applies `config/symbols.tsv`: functions created where it says, our
   names set.
5. Labels each vtable in `config/classes.tsv` `<class>::vftable`
   ([CLASSES.md](CLASSES.md)).
6. Writes the map (`tools/map.py`, also `make map` alone):
   `build/lostsouls/map/functions.tsv` (address, size, region, name, where the
   name comes from, class, callers, callees), `vtables.tsv` (candidates:
   address, slots, the functions that store it, the slots' targets) and
   `summary.txt`.

Steps 2 to 6 run again on the existing project with a plain `make
analyze` (a few seconds), so pull, `make analyze`, and the project has
everyone's names. Close the Ghidra GUI first: a project can't be opened
twice.

## config/

| file | what | checked by |
| --- | --- | --- |
| `regions.tsv` | `.text` cut into game, zlib, asm, imports, crt, each range with its evidence | `make symbols-check` (it's well-formed, covers `.text`), `make regions-check` (libraries never call the game) |
| `symbols.tsv` | our names: address, kind (`func`, `data`, `vtable`), name, evidence; one line each, sorted | `make symbols-check`, in CI |
| `classes.tsv` | the classes from the vtables: base, slots, size, constructors, destructors; generated except the name and evidence columns ([CLASSES.md](CLASSES.md)) | `make classes-check` (needs the game) |

More files will join it as phase 1 goes on: types (`config/types/`),
classes and their vtables, object boundaries.

## Naming things

The rule (CLAUDE.md, "Names say what the code does, and whose they are"):
there are two kinds of names, kept apart.

**The developers' own names** go into `symbols.tsv` and `classes.tsv`, only
with the evidence for them, in the line's last column. Good evidence:

- a string the function uses that names it: a debug message, an assert,
  an error report (`Error in script -> ...` gives the script functions'
  names), a registry or command name. Quote the identifier, not the
  game's text;
- the API it wraps or the library it belongs to (a Win32 or DirectX call
  it's built around, zlib's own function names);
- the call graph: `WinMain` is what the CRT's entry point calls;
- for classes, a constructor that stores the vtable, and a name from the
  above.

Ghidra's default names (`FUN_`, `DAT_`, `LAB_`) aren't listed. Class
members are written `Class::member`. A name that needs a guess doesn't go
in there.

**Our own, descriptive names** are for everything else, so that the C++ can
be read and worked on. They're listed as ours, apart from the developers',
each with what in the code it rests on: what the function does, what a field
holds and who sets and reads it. They say what has been read, not what's
supposed. What isn't understood yet keeps its address name: a wrong name is
worse than none. The address stays findable from the name. Renaming changes
no compiled byte, so every object is compared before and after. They're in
`config/names*.tsv`; docs/NAMING.md has the table, its tool
(`tools/names.py`) and the style.

Two ways to add names of the developers':

- **Edit `config/symbols.tsv`** and run `make analyze`.
- **Name things in the Ghidra GUI** (open `ghidra-lostsouls/lostsouls.gpr`), close it,
  and run `make export-names`. Every new user-defined name is added with
  the evidence `TODO`, and renames are carried over. `make symbols-check`
  fails until each `TODO` is replaced with the evidence.

`tools/symbols.py --sort` puts the file back in order after a merge.

## The comparer

`tools/fcompare.py` (`make compare OBJ=... V=1`) compares the functions
of an i386 COFF object (what `cl /c` writes) with the original's:

- each function in the object whose name is in `symbols.tsv` or is a
  `FUN_xxxxxxxx` name, or one given as `fcompare.py OBJ SYMBOL ADDRESS`;
- both disassembled (capstone), every operand that's an address replaced
  by what it names: our relocation's symbol, or the original target's
  name from `symbols.tsv` and the map. Unnamed data is `DAT_xxxxxxxx`, so
  our C can declare `extern int g_is_one_level_file;` and still compare equal.
  The executable's import slots are named `_imp__F`, as VC6's
  `__imp__F@N` is;
- `match` (same bytes, jumps and names), `reloc` (same bytes, but not the
  same: a name of ours stands for another address than the original's, or
  a float, string or table of ours has other bytes than the one there), or
  the similarity, with `-v` for the diff. `-v` also lists what a match
  can't check: the original's unnamed addresses that ours gives a name.

It works with any compiler that writes COFF. It has been tested with
clang's `--target=i686-pc-windows-msvc` on small functions, where a member
getter and a global read match. The arbiter is VC6
(docs/ROADMAP.md, phase 1, "the compiler").
