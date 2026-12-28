# Contributing

Anyone with the game can help, by hand or with an AI agent (Claude Code
reads CLAUDE.md, which has the rules; point any other agent at it too).

## What you need

- Your own copy of *Earth 2150: Lost Souls* (Steam app 259300), version
  2.1.0.1. `make import` checks every file; another version won't match.
- Linux (Windows through WSL should work but is untested), `make`,
  Python 3.12+, Ghidra 11.4+ with a JDK 21+ (docs/ANALYSIS.md,
  "Requirements"), `git`.
- For building the port: what README.md lists. Ghidra and the JDK are only needed for
  analysing the original.

```
git clone https://github.com/Doridian/Moon2510 && cd Moon2510
make setup      # the commit hook, the venv; prints the Ghidra and JDK found
make import     # your Steam install into orig-lostsouls/, sha1-checked (or GAME=/path)
make analyze    # the Ghidra project and build/lostsouls/map/ (~3 minutes the first time)
```

## The one rule that can't bend

**Nothing of the game goes in the repository**: no files from the install,
nothing extracted or converted from them, no disassembly or decompiler
output pasted in wholesale, no text from the game, no Microsoft, Intel or
3dfx binaries. Our own names, types, notes, tools and C++ are what goes
in. The pre-commit hook (`make setup`) and CI run `tools/guard.py`, which
refuses the game's files and kinds of file. Don't bypass it.

The exceptions are made already: the interface's redrawn pictures, `art/pictures/`, and the buildings made anew, `art/models/`
(art/README.md). Ask before adding to them.

## What to work on now

Most of the game is decompiled and the port plays (README.md, docs/PORT.md).
Open an issue saying what you take, so two people don't do the same work:

- **Play it, and report what's wrong**: what you did, what you saw, and
  `moon2510.log` from `~/.local/share/moon2510-player` (look through it first:
  it names your directories). The campaigns and the map editor have been played
  least. Say so if the original does the same.
- **Name what still shows an address.** About 2,800 functions are called
  `FUN_` and their address, and 160 classes `Class_`. docs/NAMING.md says how to
  name them; one that isn't understood keeps its address.
- **Test games for code that no game reaches** (docs/REPLAY.md): about 700
  functions have only been compared one by one.
- **Try it on other machines**: graphics cards by other makers with Vulkan,
  other distributions, several monitors.
- **Films, and a Windows build** (docs/PORT.md): nobody has begun either.
- **Improving what's there** (docs/IMPROVING.md): structure and speed, ranked, with what each
  gains and risks.

## Making a change

1. `git pull && make analyze` to bring the project up to date.
2. Name things in `config/symbols.tsv`, or in the Ghidra GUI followed by
   `make export-names`. Write the evidence for every name
   (docs/ANALYSIS.md, "Naming things"; docs/NAMING.md for names of ours).
3. `make symbols-check selftest` (and `make regions-check` if you touched
   regions, `make typecheck` if you touched `tools/`, `make lint` for any code:
   docs/LINTING.md).
4. Commit on a branch, open a pull request against `main`. Keep one topic
   (one class, one subsystem) per pull request, so they merge without
   conflicts. `symbols.tsv` is one line per address, sorted, so parallel
   pull requests rarely touch the same lines.

## For AI agents

CLAUDE.md is written for you. In short: read docs/ANALYSIS.md, take one
narrow topic, put evidence beside every name, never commit anything of
the game, run the checks, and say in the pull request what you
couldn't establish. The project in `ghidra-lostsouls/` is opened with
`tools/genv.py`'s `Program()` (pyghidra). Put drafts in `scratch/`,
which git ignores.
