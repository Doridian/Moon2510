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

Phase 1 (docs/ROADMAP.md) built the tools and a first pass of the map.
The map keeps growing, and these can proceed in parallel without a
compiler. Open an issue saying which one you're taking (and which address
range or class), so two people don't do the same work:

- **Name classes.** `config/classes.tsv` has 401 classes with their
  bases, constructors, destructors and sizes, all `Class_<vtable>` so far.
  Follow docs/CLASSES.md, "Naming a class". Edit only the `name` and
  `evidence` columns (the rest is generated) and run `make classes-check`.
  A `?` after a base means the evidence conflicts: check it with
  `tools/classes.py --explain`.
- **Name the remaining script natives.** Every native is decompiled in
  `src/natives_*.cpp` and played (docs/HOOK.md), but 354 of them still
  carry their `FUN_` name: they report no name, or a borrowed one, which
  isn't evidence (docs/SCRIPTS.md, "Errors and names"). Establish what
  they are from their own code, as the first 45 were (docs/SCRIPTS.md, "The units' slots"). `.eco` files call natives by index and carry no names.
  `make script-usage` lists the 365 natives the scripts call, most-used
  first if you sort it.
- **The renderer interface.** docs/SUBSYSTEMS.md has the blocks: the three
  renderer backends and the calls into them from outside. Run
  `make subsystems` before naming anything near the platform layer. The
  `.wd` archives and the stream classes under them are worked out
  (docs/FORMATS.md). What's left there is the archive reader's rule for
  which archive wins a path.
- **The DirectPlay seam.** Its 11 functions and their callers: what the
  game sends and when, so it can be cut cleanly (docs/ROADMAP.md,
  "Multiplayer").
- **Objects.** A boundary goes in `config/objects.tsv` only with evidence
  for both ends. The initializer table (docs/SUBSYSTEMS.md, "The
  initializer table") gives the order, not the cuts.

Phase 2 is under way: the `.wd` archives and the `.eco` format are done
(docs/FORMATS.md), the original runs under Wine on a hidden display
(docs/RUNNING.md), the hook DLL puts our functions into it (docs/HOOK.md),
over 1100 of them so far, all the script natives included, and the replay
harness plays a skirmish that fights, builds, produces and researches,
a campaign's base, its tutorial and one of its missions with ours and
without, object by object (`make replay-check`), and the scripts are
translated to C for the port and checked against their original code
(`make eco-c-test`). What the parameters' words mean is what's left
of it.


## Making a change

1. `git pull && make analyze` to bring the project up to date.
2. Name things in `config/symbols.tsv`, or in the Ghidra GUI followed by
   `make export-names`. Write the evidence for every name
   (docs/ANALYSIS.md, "Naming things"; docs/NAMING.md for names of ours).
3. `make symbols-check selftest` (and `make regions-check` if you touched
   regions, `make typecheck` if you touched `tools/`).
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
