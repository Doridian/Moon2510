# Contributing

Anyone with the game can help, by hand or with an AI agent (Claude Code
reads CLAUDE.md, which has the rules; point any other agent at it too).

## What you need

- Your own copy: Steam's *Earth 2150 Trilogy* (app 253880), version
  2.8.7.1. `make import` checks every file against `e2150.sha1`; another
  version won't match, and isn't supported yet.
- Linux (Windows through WSL should work but is untested), `make`,
  Python 3.12+, Ghidra 11.4+ with a JDK 21+ (docs/ANALYSIS.md,
  "Requirements"), `git`.
- For compiling and comparing: Wine and your own Visual C++ 6 disc
  (`tools/get_vc6.sh`, docs/DECOMPILING.md). `make zlib-check` tells you
  it works. Not needed for naming and mapping.

```
git clone https://github.com/Doridian/Moon2510 && cd Moon2510
make setup      # the commit hook, the venv; prints the Ghidra and JDK found
make import     # your Steam install into orig/, sha1-checked (or GAME=/path)
make analyze    # the Ghidra project and build/map/ (~3 minutes the first time)
```

## The one rule that can't bend

**Nothing of the game goes in the repository**: no files from the install,
nothing extracted or converted from them, no disassembly or decompiler
output pasted in wholesale, no text from the game, no Microsoft, Intel or
3dfx binaries. Our own names, types, notes, tools and C++ are what goes
in. The pre-commit hook (`make setup`) and CI run `tools/guard.py`, which
refuses the game's files and kinds of file. Don't bypass it.

## What to work on now

Phase 1 (docs/ROADMAP.md) is the map. These can proceed in parallel
without a compiler. Open an issue saying which one you're taking (and
which address range or class), so two people don't do the same work:

- **Classes from vtables.** `build/map/vtables.tsv` has 429 candidates and
  the functions that store each one (constructors and destructors). Group
  them into classes, find base classes (a constructor that calls another
  constructor before storing its own vtable), name the ones the evidence
  names.
- **The script interface.** The script VM reports errors by function name.
  Find the table that binds the scripts' function names to native
  functions, and name both sides. This names hundreds of game functions
  at once.
- **Subsystems by their imports.** The renderers (DirectDraw/Direct3D,
  OpenGL, Glide, software), DirectSound and the ACM, DirectInput, the
  registry, file I/O and the `.wd` archives, DirectPlay: each is a cluster
  of functions around its API. Name the clusters and their entry points.
- **Object boundaries.** Where one source file's functions end and the
  next one's begin (link order: shared statics, strings in `.rdata` in
  the same order as the code that uses them).
- **zlib's last 14 functions**: 25 are named by matching. The other 14
  are compiled by a newer VC6 than ours, so they don't match byte for byte.
  Name them from zlib 1.1.3's source (their size, strings, call graph and
  near-match). This is an easy first task.

Phase 2 (formats, the `.wd` archives, the script VM) can start whenever
the code that reads them is mapped.

## Making a change

1. `git pull && make analyze` to bring the project up to date.
2. Name things in `config/symbols.tsv`, or in the Ghidra GUI followed by
   `make export-names`. Write the evidence for every name
   (docs/ANALYSIS.md, "Naming things").
3. `make symbols-check selftest` (and `make regions-check` if you touched
   regions).
4. Commit on a branch, open a pull request against `main`. Keep one topic
   (one class, one subsystem) per pull request, so they merge without
   conflicts. `symbols.tsv` is one line per address, sorted, so parallel
   pull requests rarely touch the same lines.

## For AI agents

CLAUDE.md is written for you. In short: read docs/ANALYSIS.md, take one
narrow topic, put evidence beside every name, never commit anything of
the game, run the checks, and say in the pull request what you
couldn't establish. The project in `ghidra/` is opened with
`tools/genv.py`'s `Program()` (pyghidra). Put drafts in `scratch/`,
which git ignores.
