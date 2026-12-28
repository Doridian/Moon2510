# Earth 2150 decompilation

A decompilation of Earth 2150: Lost Souls (Windows, 2004, MSVC 6 C++, i386;
Steam's 2.1.0.1), aimed at a native port, **Moon2510**, for Linux and
Windows, x86-64 first. The port's own names (executable, window,
packages, docs/PORT.md) say Moon2510, introduced as a port
of Earth 2150. The game, its files and the decompilation keep Earth 2150's
name (`e2150` in file names).

This repository is self-contained: everything it needs is in it, fetched
by its tools, or supplied by the player (the game). The game's functions were
decompiled one by one, each compared with the original's code and played inside
it. That's done, and what it was done with has left the tree (December 2026,
tag `vc6-last`): `src/` is the port's source now, and the original's recorded
games say whether it still plays the same (docs/REPLAY.md). Third-party code that
comes in gets an entry in NOTICES.md.

There is one game here, Lost Souls. The work began on another of the
trilogy, Escape from the Blue Planet; the tag `e2150-baseline` has that
state, and nothing in the tree goes by its addresses any more.

docs/ROADMAP.md has the phases: the port plays, and gets better from here. What
the original does can still be read: the Ghidra project is rebuilt from the
executable and `config/` (`make analyze`), the map is in
`build/lostsouls/map/`, names travel through `config/symbols.tsv` with their
evidence, and `tools/exe.py` shows a function's instructions with those names
(docs/ANALYSIS.md, "Reading a function"). The map has the script natives
(docs/SCRIPTS.md), 413 classes (`config/classes.tsv`, docs/CLASSES.md), the
subsystems and the DirectPlay seam (docs/SUBSYSTEMS.md). What has no name yet is
called by its address (`FUN_`, `DAT_`, `Class_`). Names and the map keep growing,
which is work for many hands (docs/CONTRIBUTING.md).

Other people, and their agents, work on this too: docs/CONTRIBUTING.md is
what they read first, and pull requests are how their work comes in.

## Nothing of the game

The repository is public. Only our own work goes in it, and the redrawn
pictures.

- The player's files live in `orig-lostsouls/` (`make import`, from Steam app
  259300 or any directory), checked against `lostsouls.sha1`. Never copy them,
  or anything extracted or converted from them, anywhere else in the tree.
- Derived output goes in ignored directories: `dump/` (extracted
  archives), `ghidra-lostsouls/` (the analysis database), `build/`, `scratch/`.
- No disassembly, decompiler output pasted wholesale, extracted assets,
  text from the game or its readme, or Microsoft/Intel/3dfx binaries
  (compilers, the CRT's objects, `ijl10.dll`, Glide) in the repository.
  Our written C++, our names and types, and our docs are what go in.
- The one exception, decided on 26 December 2026: the interface's pictures redrawn in a higher resolution, `art/pictures/`
  (art/README.md). The game's own pictures stay out, there too.
- And, decided on 28 December 2026: the buildings' models made anew, `art/models/`, with the parts of the original's
  shape that are still in them. The game's own `.msh` and `.tex` files stay out.
- `tools/guard.py` (the pre-commit hook from `make setup`, and CI) refuses
  the game's files by sha1, its kinds of file, the derived directories and
  anything over 512 KB but the pictures there. It's a backstop, not permission: think before
  `git add`, and never use `--no-verify` or `git add -f` on ignored paths.

## Build

```
make setup          # once: the pre-commit hook, the venv (.env/), finds Ghidra and its JDK
make typecheck      # ty over tools/ (CI); every function annotated
make import         # orig-lostsouls/ from the Steam install, sha1-checked
make check          # orig-lostsouls/ still matches
make analyze        # ghidra-lostsouls/ from orig-lostsouls/ + config/, then build/lostsouls/map/ (FRESH=1: re-import, ~3 min)
make map            # build/lostsouls/map/ again from the project
make regions-check  # no library region calls the game
make symbols-check  # config/ well-formed, sorted, every name with evidence (CI)
make names-check    # our own names, config/names.tsv, well-formed (CI; docs/NAMING.md)
make export-names   # names given in the Ghidra GUI into config/symbols.tsv (evidence TODO)
make wd-check       # every .wd archive rebuilt by tools/wd.py, byte for byte (docs/FORMATS.md)
make wd-extract     # the archives' members into dump/lostsouls/wd/ (ignored), with a manifest each
make eco-check      # every .eco script parsed, its relocations checked, written back byte for byte
make script-usage   # natives' call sites across all scripts, build/lostsouls/map/script_usage.tsv
make eco-c          # the scripts translated to C for the port, build/lostsouls/eco/, each compiled (tools/eco_c.py)
make eco-c-test     # each translation run beside the script's original code and compared (cc -m32)
make tex-check      # every .tex parsed and written back byte for byte (tools/tex.py png: PNGs to dump/)
make pictures-check # art/pictures/, or a pack in DIR=: names, sizes, edges, players' colours, against the game's where it's here (art/README.md)
make models-check   # art/models/: meshes and pictures whole and used, and what the simulation reads as in the game's where it's here (art/README.md)
make par-check      # every .par parsed and written back byte for byte (tools/par.py dump: JSON to dump/)
make lan-check      # the .lan parsed and written back byte for byte (tools/lan.py dump: JSON to dump/)
make wpk-check      # every .wpk sound pack parsed and written back byte for byte
make msh-check      # every .msh mesh parsed and written back byte for byte (tools/msh.py info)
make lnd-check      # every .lnd and terrain tile set parsed and written back byte for byte (tools/lnd.py png)
make mis-check      # every .mis mission parsed and written back byte for byte, its .lnd found (tools/mis.py dump)
make par-reads      # where the map objects' code reads their parameter values: build/lostsouls/map/par_reads.tsv
make script-bindings  # the script natives' registrations, build/lostsouls/map/script_bindings.tsv
make classes        # config/classes.tsv regenerated from the project (keeps names); classes-check verifies it
make subsystems     # functions tagged by API family, build/lostsouls/map/subsystems.tsv
make imports        # every import and the functions that use it, build/lostsouls/map/imports.tsv (docs/PLATFORM.md)
make objects        # object-boundary candidates in build/; objects-check checks config/objects.tsv
make selftest       # the checks CI runs
make lint           # clang-tidy, g++, ruff, staticcheck, shellcheck; only new findings fail (docs/LINTING.md)
make port-facts-check  # what the port's link knows of the layout (config/port-*.tsv) against the executable; port-facts writes it
tools/exe.py FUNCTION  # a function of the original's: its instructions, with names (docs/ANALYSIS.md)
tools/vtable.py CLASS ROOT  # C++ declarations of a class chain's vtable slots, from the executable
make appimage       # the port as one file for others, its compiler in a container: build/appimage/ (docs/PORT.md)
make windows-zip    # the port for Windows as a zip for others, with Nix: build/windows/ (docs/PORT.md)
make windows-check  # that zip and the port's tests without the game, in Wine, as GitHub runs them on Windows (docs/PORT.md)
make release-check  # before a tag: the AppImage and the zip built where the game isn't, then compared with the game (docs/PORT.md)
tools/recording.py show DIR  # what the player did in a recorded game, by tick; tools/port_replay.py --recording DIR plays it (docs/REPLAY.md)
make port-replay    # the recorded games by the port, against the original's traces, tick for tick (GAME=skirmish; docs/REPLAY.md)
make render-check   # the drawing by Vulkan tried without the game, on the card or in software (ON=software, as CI does; docs/PORT.md)
make hub            # the network game's hub (port/net/hub, Go): the library beside the native program, moon2510-hub
make hub-check      # its tests, and two programs in a session by port/net/link.h (docs/NETPLAY.md, "The hub")
make net-check      # whole network games among native programs here, and the menu's pages for them (docs/NETPLAY.md)
make net-check-windows  # the same with the build for Windows, in Wine, alone and with Linux' (MOON_WINE=DIR; docs/NETPLAY.md)
tools/save_check.py trial  # a game saved, loaded and played again beside itself; damaged: what damaged saves do (docs/NETPLAY.md, "Saved and gone on with")
make turns-check    # a network game's turns in the port, several machines natively, each mend shown (docs/NETPLAY.md)
make setup-check    # the port's checks of what other machines send before a game, with changed messages
make files-check    # the readers of the game's, mods' and the player's own files, given changed ones (docs/PORT.md, "Damaged files")
make orders-check   # every order of played games goes through the check of what other machines send: none refused (RECORDINGS=dirs too)
make underground-check  # nobody is shown through the ground whom the player doesn't see, alone and in a network game (docs/PORT.md)
make same-check     # players with other maps, data or versions are told so and don't play; no file is sent (docs/NETPLAY.md)
```

Scripts that read the project use `tools/genv.py`: `with genv.Program() as
prog:` (or `Program(write=True)`), and import `ghidra.*` only inside the
`with`, because the JVM starts there. JPype prints harmless tracebacks
(`Java slot is null`) while starting with some JDKs, so filter your own
output with a prefix. Close the Ghidra GUI before running anything: the
project can't be open twice.

Run long or heavy commands (Ghidra headless, builds) under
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
- **Nothing of the game leaves for them**, nor traces or recordings,
  unless the owner of the files has said so for that machine. Sending what git
  tracks (`git ls-files -co --exclude-standard`) sends none of it.
- The port builds without the game: `nix develop` (flake.nix) has what the
  build and its checks need, then `python3 -I tools/port.py link`. A tool
  that's missing there goes into flake.nix.
- `.claude/skills/`: `prove-change` (which checks a change needs),
  `play-hidden` (the game on a hidden display: `tools/hidden_play.py`). What's learnt twice
  belongs in one of them, not in one session's notes.

## Rules

- **The original is the arbiter.** What the port simulates is what the original
  does. Its recorded games show it (`make port-replay`), tick for tick; where
  they don't reach, its code is read (`tools/exe.py`, Ghidra). A change of the
  simulation is a decision, said so in the pull request, never a by-product.
- **The original's traces can't be made again.** They're kept outside the
  repository; nothing writes over them.
- **A change of form is shown to be one.** The port's objects are the same before
  and after, or the recorded games are played (docs/STYLE.md, "The check").
- **Forms only the old compiler needed** (`/* fake: why */`) may go when their
  function is touched.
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
  copying bytes into structs that hold pointers (64-bit).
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
  too.
- **Generated configs keep their generated columns.** `config/classes.tsv`
  is written by `tools/classes.py`; only its `name` and `evidence` columns
  are edited by hand. A `?` after a base means the evidence conflicts.
- **In a git worktree**, Ghidra refuses project paths under `.claude/`:
  copy the project outside it and point `E2150_GHIDRA_DIR` at the copy.
- **Configs are shared, projects aren't.** `config/` is the source of
  truth for names, regions and (later) types. `ghidra-lostsouls/` and `build/` are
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
  reading a function of the original's.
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
- docs/REPLAY.md: the recorded games, their orders and input, the trace, and
  the original's traces, which can't be made again.
- docs/GAME.md: what the game's functions do, by area, from the decompiling.
- docs/STYLE.md: how the code is written, and the proof for a change of form.
- docs/RUNNING.md: the registry values the original needs and the code that
  reads them, and what goes wrong with it today.
- docs/LAYOUT.md: the install, the archives, the executable (sections,
  compiler, imports, renderers, scripts, `.text`'s regions).
- docs/LINTING.md, docs/IMPROVING.md: the linters and their baseline; what in
  the code is worth improving, ranked.
- docs/ROADMAP.md: phases 0-8, multiplayer.
