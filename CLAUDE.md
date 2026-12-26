# Earth 2150 decompilation

A decompilation of Earth 2150: Escape from the Blue Planet (Windows, 2000,
MSVC 6 C++, i386), aimed at a native port, **Moon2510**, for Linux and
Windows, x86-64 first. The port's own names (executable, window,
packages, docs/PORT.md once it exists) say Moon2510, introduced as a port
of Earth 2150. The game, its files and the decompilation keep Earth 2150's
name (`e2150` in file names).

This repository is self-contained: everything it needs is in it, fetched
by its tools, or supplied by the player (the game, VC6). It's a PC game,
so the method is per-function matching with VC6 and a hook DLL that keeps
the game playable at every step (docs/ROADMAP.md). Third-party code that
comes in gets an entry in NOTICES.md.

**The main target is Lost Souls** (since 22 December 2026): the same
source tree four years on, from its own import, project, map and config
(the tools' default, tools/game.py, docs/LOSTSOULS.md). Escape from the
Blue Planet, which everything below was done on, is the baseline: `src/`
is Lost Souls' now, the first game's last version is the tag
`e2150-baseline`, buildable and testable there, and no new functions are
written for it.

docs/ROADMAP.md has the phases. Phase 0 is done: the install imports and
checks, and the repository is guarded. Phase 1 is done: the Ghidra
project is rebuilt from the executable and `config/` (`make analyze`),
`.text` is cut into its regions (game, zlib, asm, imports, crt; checked
against the call graph), the map is in `build/map/`, names travel through
`config/symbols.tsv` with their evidence, and `tools/fcompare.py` compares
compiled functions with the original's. The compiler is VC6 12.00.8168
under Wine, proven on zlib (`/O2 /Ob2 /Oy- /Gz`; `make zlib-check`, all 39
functions byte for byte; docs/DECOMPILING.md). The exact build
(12.00.8447) isn't needed: nothing shows it compiling anything differently.
Lost Souls' compiler (12.00.9044) does: equivalent code is fine there
(docs/LOSTSOULS.md, "The compiler").
The game's own code is `/O2 /Oy-`, `__cdecl`, no `/GX`. The map's first
pass is in: the script natives (docs/SCRIPTS.md), 401 classes
(`config/classes.tsv`, docs/CLASSES.md), the subsystems and the DirectPlay
seam (docs/SUBSYSTEMS.md). Phase 2 is under way: the game's functions
decompiled into `src/` and played through the hook DLL (`make progress` says
how far). Names in `src/` carry the first game's addresses (`FUN_`, `DAT_`,
`Class_`), and Lost Souls' own where only it has the thing (`LS_`, `LSDAT_`,
`LSClass_`); `config/lostsouls/pairs*.tsv` say which is which. The map keeps growing, which is work for many hands
(docs/CONTRIBUTING.md).

Other people, and their agents, work on this too: docs/CONTRIBUTING.md is
what they read first, and pull requests are how their work comes in.

## Nothing of the game

The repository is public. Only our own work goes in it.

- The player's files live in `orig-lostsouls/` (`make import`, from Steam app
  259300 or any directory), checked against `lostsouls.sha1`. Never copy them,
  or anything extracted or converted from them, anywhere else in the tree.
- Derived output goes in ignored directories: `dump/` (extracted
  archives), `ghidra/` (the analysis database), `build/`, `scratch/`.
- No disassembly, decompiler output pasted wholesale, extracted assets,
  text from the game or its readme, or Microsoft/Intel/3dfx binaries
  (VC6, the CRT's objects, `ijl10.dll`, Glide) in the repository. VC6
  lives in `$VC6_DIR`, outside the tree.
  Our written C++, our names and types, and our docs are what go in.
- `tools/guard.py` (the pre-commit hook from `make setup`, and CI) refuses
  the game's files by sha1, its kinds of file, the derived directories and
  anything over 512 KB. It's a backstop, not permission: think before
  `git add`, and never use `--no-verify` or `git add -f` on ignored paths.

## Build

```
make setup          # once: the pre-commit hook, the venv (.env/), finds Ghidra and its JDK
make typecheck      # ty over tools/ (CI); every function annotated
make import         # orig-lostsouls/ from the Steam install, sha1-checked
make check          # orig/ still matches
make analyze        # ghidra/e2150 from orig/ + config/, then build/map/ (FRESH=1: re-import, ~3 min)
make map            # build/map/ again from the project
make regions-check  # no library region calls the game
make symbols-check  # config/ well-formed, sorted, every name with evidence (CI)
make names-check    # our own names, config/lostsouls/names.tsv, well-formed (CI; docs/NAMING.md)
make export-names   # names given in the Ghidra GUI into config/symbols.tsv (evidence TODO)
make compare OBJ=x.obj V=1   # our compiled functions against the original's
tools/get_vc6.sh DISC.iso    # once: VC6 from your Visual C++ 6 disc into $VC6_DIR (outside the repo)
tools/vc6.sh /c /O2 /Oy- /Gz x.cpp   # cl under Wine; `vc6.sh link ...` for the others
make zlib-check     # the toolchain's test: zlib 1.1.3 built with VC6 matches the game's
make wd-check       # every .wd archive rebuilt by tools/wd.py, byte for byte (docs/FORMATS.md)
make wd-extract     # the archives' members into dump/wd/ (ignored), with a manifest each
make eco-check      # every .eco script parsed, its relocations checked, written back byte for byte
make script-usage   # natives' call sites across all scripts, build/map/script_usage.tsv
make eco-c          # the scripts translated to C for the port, build/eco/, each compiled (tools/eco_c.py)
make eco-c-test     # each translation run beside the script's original code and compared (cc -m32)
make tex-check      # every .tex parsed and written back byte for byte (tools/tex.py png: PNGs to dump/)
make par-check      # both .par parsed and written back byte for byte (tools/par.py dump: JSON to dump/)
make lan-check      # the .lan parsed and written back byte for byte (tools/lan.py dump: JSON to dump/)
make wpk-check      # every .wpk sound pack parsed and written back byte for byte
make msh-check      # every .msh mesh parsed and written back byte for byte (tools/msh.py info)
make lnd-check      # every .lnd and terrain tile set parsed and written back byte for byte (tools/lnd.py png)
make mis-check      # every .mis mission parsed and written back byte for byte, its .lnd found (tools/mis.py dump)
make par-reads      # where the map objects' code reads their parameter values: build/map/par_reads.tsv
make script-bindings  # the script natives' registrations, build/map/script_bindings.tsv
make classes        # config/classes.tsv regenerated from the project (keeps names); classes-check verifies it
make subsystems     # functions tagged by API family, build/map/subsystems.tsv
make imports        # every import and the functions that use it, build/map/imports.tsv (docs/PLATFORM.md)
make objects        # object-boundary candidates in build/; objects-check checks config/objects.tsv
make selftest       # the checks CI runs
make lint           # clang-tidy, g++, ruff, staticcheck, shellcheck; only new findings fail (docs/LINTING.md)
tools/run.py start  # the original under Wine on a hidden display (docs/RUNNING.md); shot, key, move, click, stop
make port-facts-check  # what the port's link knows of the layout (config/lostsouls/port-*.tsv) against the executable; port-facts writes it
make hook           # src/ and the hook DLL with VC6: build/hook/ (docs/HOOK.md); hooks-check: config/hooks.tsv
tools/vtable.py CLASS ROOT  # C++ declarations of a class chain's vtable slots, from the executable
tools/run.py start --hook   # the game with our functions in it (--hooks-off NAMES to bisect)
make pairs          # which function and global of Lost Souls is which of the first game's: config/lostsouls/pairs*.tsv (docs/LOSTSOULS.md); pairs-symbols, shifts
make appimage       # the port as one file for others, its compiler in a container: build/appimage/ (docs/PORT.md)
make release-check  # before a tag: the AppImage built where the game isn't, then compared with the game (docs/PORT.md)
make progress       # how much of the game's code is decompiled, by functions and bytes
make equivcheck     # our equiv functions run beside the original's in an emulator, compared (FN=NAME, OBJ=part; docs/HOOK.md)
make tellcheck      # signedness, slots and strings that our instructions and the original's don't share, without a run
tools/recording.py start  # play the original yourself, recorded into scratch/recordings/; `check` plays it again with ours and without (docs/HOOK.md)
make hub            # the network game's hub (port/net/hub, Go): the library beside the native program, moon2510-hub
make hub-check      # its tests, and two programs in a session by port/net/link.h (docs/NETPLAY.md, "The hub")
make net-check      # whole network games among native programs here, and the menu's pages for them (docs/NETPLAY.md)
make turns-check    # a network game's turns in the port, several machines natively, each mend shown (docs/NETPLAY.md)
make setup-check    # the port's checks of what other machines send before a game, with changed messages
make orders-check   # every order of played games goes through the check of what other machines send: none refused (RECORDINGS=dirs too)
make same-check     # players with other maps, data or versions are told so and don't play; no file is sent (docs/NETPLAY.md)
make replay-check   # seven games with our functions and without, two of them saved and loaded, traced tick for tick (~4 min)
make frames-check   # the skirmish drawn twice by the original's OpenGL renderer, chosen frames' GL calls and pictures compared
```

Scripts that read the project use `tools/genv.py`: `with genv.Program() as
prog:` (or `Program(write=True)`), and import `ghidra.*` only inside the
`with`, because the JVM starts there. JPype prints harmless tracebacks
(`Java slot is null`) while starting with some JDKs, so filter your own
output with a prefix. Close the Ghidra GUI before running anything: the
project can't be open twice.

Run long or heavy commands (Wine, Ghidra headless, builds) under
`nice -n 10`, headless.

Drafts worth keeping go in `scratch/<topic>/` of the main checkout, by
absolute path even from a worktree. It's ignored by git and survives
reboots. `/tmp` is a tmpfs here, and worktrees are deleted once merged.

## Heavy work, and the skills

- **Use other machines where there are any.** If the session has a compute
  platform (an MCP server that lends machines, such as foxcompute), or its
  owner named servers, heavy work that needs nothing of the game goes there
  first: builds of the port, the checks that skill `prove-change` lists for
  it, linters, fuzzing, cross builds. Claim what's needed, no more, give it back
  when done, and copy results out before. The own machine isn't worth a claim:
  run there directly.
- **Nothing of the game leaves for them**, nor VC6, traces or recordings,
  unless the owner of the files has said so for that machine. Sending what git
  tracks (`git ls-files -co --exclude-standard`) sends none of it.
- The port builds without the game: `nix develop` (flake.nix) has what the
  build and its checks need, then `python3 -I tools/port.py link`. A tool
  that's missing there goes into flake.nix.
- `.claude/skills/`: `prove-change` (which checks a change needs),
  `play-hidden` (the game on a hidden display: `tools/hidden_play.py`),
  `match-function` (the way to a matching function). What's learnt twice
  belongs in one of them, not in one session's notes.

## Rules

- **Per function, the original is the arbiter.** A decompiled function
  matches the original's code when compiled by VC6, or is marked as an
  equivalent non-match with its reason. Either way it gets played through
  the hook DLL and the replay harness before it counts (phase 2 on).
- **An `equiv` row has run beside the original.** Before it's committed,
  `make equivcheck FN=...` says `agrees`, `make tellcheck` lists nothing
  unexplained, and the blocks no run reached have been read against the
  original: `agrees, part` says nothing about them. A verdict that isn't
  clean goes in the row's note.
- **Fewer differences isn't more correct.** Trying variants, by hand or by
  a search, scores instructions, not meaning: it has put a loop's counter
  where a value belonged. Unless it matches, a variant is kept only if it
  does what the original does, even where another one is closer.
- **A form only the compiler needs is marked** `/* fake: why */`: code that
  nobody would have written, there only to match. Look for the natural form
  first (each value its own variable, a declaration's place, an `x = a + x`),
  and try again later: many turn out not to be needed.
- **Names say what the code does, and whose they are.** The developers' own
  names only from evidence: the game's debug and script strings, the
  libraries' known code, the Win32/DirectX APIs; they come first, with the
  evidence beside them in `config/`. Everything else gets a descriptive name
  of ours, marked as ours there with what in the code it rests on. It says
  what's been read, not what's supposed: what isn't understood yet keeps its
  address name. A name found wrong is changed.
- **Everything typed, every field a field.** Classes with real fields
  and virtual functions, no byte offsets or `void *` placeholders. Each
  type defined once.
- **Port-safe from the start.** No addresses in the C++. On-disk and
  in-save layouts are read through explicit fixed-width readers, never by
  copying bytes into structs that hold pointers (64-bit). Port-only code
  is `#ifdef PORT`.
- **The port is deterministic.** Same input, same simulation: no host
  time, no address, no uninitialised memory in the game's logic. Where the
  original reads something nobody set, find out what is there and give the
  port the same. Replays and multiplayer both rest on it.
- **Causes, not symptoms.** A bug in our C++ is fixed there, not worked
  around in `port/`. A check's tolerance isn't loosened, nor a difference
  put down to the tool, before the cause is known.
- **Multiplayer: the game's side only.** DirectPlay and Winsock aren't
  decompiled or ported. They're cut at an interface of ours, for a modern
  connector (docs/ROADMAP.md, "Multiplayer").
- **Reports say what wasn't checked.** Checks that weren't run, blocks that
  weren't reached and tests that were skipped are named, in pull requests
  too. After a merge that changes shared types, build and check the
  functions that don't match as well.
- **Generated configs keep their generated columns.** `config/classes.tsv`
  is written by `tools/classes.py`; only its `name` and `evidence` columns
  are edited by hand. A `?` after a base means the evidence conflicts.
- **In a git worktree**, Ghidra refuses project paths under `.claude/`:
  copy the project outside it and point `E2150_GHIDRA_DIR` at the copy.
- **Configs are shared, projects aren't.** `config/` is the source of
  truth for names, regions and (later) types. `ghidra/` and `build/` are
  rebuilt from it. A name that only exists in someone's Ghidra project
  doesn't exist: `make export-names` it, write its evidence, commit it.
- **Quote identifiers, not the game's text.** Evidence can cite the name
  a string gives a function, or a string's address, but never paste the
  game's messages, dialogue or data into the repository.
- **The owner works directly on `main`** (GitHub, `Doridian/Moon2510`)
  while the project is young. Agents work in worktree
  branches, merged once their checks pass. Everyone else sends pull
  requests (docs/CONTRIBUTING.md), one topic each.

## Pointers

- docs/CONTRIBUTING.md: setup for newcomers, the open tasks, pull requests.
- docs/ANALYSIS.md: the Ghidra project, `config/`, naming and evidence,
  the comparer.
- docs/NAMING.md: our own names, their table and their tool (`tools/names.py`:
  whose name an address is, renaming, the proof that no object changed).
- docs/SCRIPTS.md, docs/CLASSES.md, docs/SUBSYSTEMS.md: the map's script
  interface, classes, subsystems and objects.
- docs/RENDERER.md: the renderer's interface slot by slot, with the vertex
  and texture formats: where the port's renderer goes in.
- docs/PLATFORM.md: what the game asks of Windows besides drawing (window,
  input, clock, threads, sound, files, settings, text) and where the port
  cuts it.
- docs/FORMATS.md: the game's file formats, from the code that reads them
  (the streams, the `.wd` archives, the `.eco` scripts, the `.tex`
  textures, the `.par` parameters, the `.lan` language table, the `.wpk`
  sound packs, the `.msh` meshes), and their tools.
- docs/RUNNING.md: the original under Wine and Xvfb with `tools/run.py`,
  the registry values the game needs and the code that reads them.
- docs/HOOK.md: the hook DLL and its loader, `src/`, `config/hooks.tsv`,
  and how our code binds to the original's names and imports.
- docs/DECOMPILING.md: VC6 (which disc, `get_vc6.sh`, `vc6.sh`), the
  flags and how zlib proves them, how the comparer reads VC6's objects.
- docs/LAYOUT.md: the install, the archives, the executable (sections,
  compiler, imports, renderers, scripts, `.text`'s regions).
- docs/LOSTSOULS.md: Lost Souls' executable against the first game's, and
  what the tools do for it so far.
- docs/LINTING.md, docs/IMPROVING.md: the linters and their baseline; what in
  the code is worth improving, ranked.
- docs/ROADMAP.md: phases 0-8, multiplayer.
