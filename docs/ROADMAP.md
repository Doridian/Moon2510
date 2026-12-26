# Roadmap

The goal is **Moon2510**: a modern native port of Earth 2150: Escape from
the Blue Planet, built from a decompilation of its executable. It runs on
**Linux and Windows, x86-64 first** (other targets later), plays the whole
game from the player's own install, and has modern multiplayer in place of
DirectPlay.

The decompilation is how we get there. This is a PC game: a 3.5 MB
MSVC 6 C++ executable that runs under Wine and on Windows today. So the
method is the one PC decompilations use (LEGO Island's isledecomp and
isle-portable, re3/reVC, OpenRCT2):

- **The arbiter is per function.** Each function we write is compiled by
  the original compiler (VC6) and compared with the original's code
  (reccmp's accuracy, or our own comparer). Matching code is the target.
  An equivalent function that doesn't match is allowed, marked, and
  counted, so we can move on.
- **The game stays playable at every step.** Our functions are built into
  a DLL that the original executable loads, and they replace the
  original's functions at their entry points (hooks). Every function
  replaced gets played, under Wine on Linux and on Windows.
- **Then the port.** Once the game's own code is all ours, the same C++
  is built a second way: 64-bit, with a modern compiler, on a platform
  layer (SDL3) in place of DirectX, Glide, the registry and Win32.

Versions: since 22 December 2026 the main target is **Lost Souls**
(Steam's 2.1.0.1, `MOON_GAME=lostsouls`, docs/LOSTSOULS.md), the last and
most updated of the trilogy. Escape from the Blue Planet (2.8.7.1,
docs/LAYOUT.md), which phases 1 and 2 below were done on, is its baseline:
its last version is the tag `e2150-baseline`, buildable and testable there,
and no new functions are written for it.
The Moon Project comes after (phase 8).

## Phase 0: scaffolding (done)

- [x] Repo, AGPL-3.0, docs, CI.
- [x] `tools/import.sh` (`make import`): the Steam install (app 253880,
      found through Steam's library list) or any directory, copied into
      `orig/` and checked against `e2150.sha1` (113 files).
- [x] `tools/guard.py`: nothing of the game can be committed. Its sha1s,
      its file types, `orig/` and the other derived directories, and
      anything over 512 KB are refused by the pre-commit hook
      (`make setup`) and by CI (`make selftest`).
- [x] docs/LAYOUT.md: the install and the executable as far as the
      headers and strings show them.

## Phase 1: the toolchain and the map of the executable (done)

- [x] **The compiler** (docs/DECOMPILING.md): VC6 12.00.8168 from the
      player's own Visual C++ 6 disc (`tools/get_vc6.sh`, into `$VC6_DIR`
      outside the repository), run under Wine (`tools/vc6.sh`). The flags
      come from zlib, which the game built with its own settings: `/O2
      /Ob2 /Oy- /Gz`. `make zlib-check` fetches zlib 1.1.3 and matches all
      39 of its functions byte for byte, and they're named in
      `config/symbols.tsv`. The Rich header says 12.00.8447, a service
      pack's build: for zlib the two give the same code.
- Not needed: **12.00.8447**, the exact build (a Visual Studio 6 service
  pack, no longer distributed). Exact matches aren't the goal: 8168 matches
  most code, and where 8447 laid a function out differently, an
  equivalent function is enough (marked as such). A copy would only turn
  more of those into exact matches.
- [x] **The game's own flags** (docs/DECOMPILING.md): `/O2 /Oy-` with the
      default `__cdecl`, no `/GX` (no C++ exceptions; 32 SEH frames). Two
      small game functions written in C++ match byte for byte with them.
      All 39 of zlib's functions are named: 25 byte for byte, 14 equivalents.
- [x] **The analysis project** (docs/ANALYSIS.md): `make analyze` imports
      the executable into Ghidra headless (`ghidra/`, ignored), makes
      functions at every pointer into `.text`, drops Function ID's false
      positives in the game's code, applies `config/symbols.tsv`, and
      writes the map to `build/map/`. `tools/genv.py` finds Ghidra and
      its JDK, and opens the project from Python (pyghidra).
- [x] **The libraries set aside** (docs/LAYOUT.md, ".text"):
      `config/regions.tsv` cuts `.text` into game (8411 functions), zlib
      1.1.3 (39, built with the game's compiler, so matchable), the
      hand-written MMX asm (134), import thunks (12) and the CRT (311, 38
      named by Function ID). `make regions-check` proves that no library
      calls the game.
- [x] **Names, shared**: `config/symbols.tsv`, one line per address with
      its evidence, checked in CI (`make symbols-check`); `make
      export-names` brings names given in the Ghidra GUI back into it.
- [x] **The comparer**: `tools/fcompare.py` (`make compare`), our COFF
      objects against the original, addresses compared by what they name.
      Tested with clang's i686 MSVC target. reccmp (isledecomp) can
      replace it if it gets too limited.
- [x] **Ready for contributors**: docs/CONTRIBUTING.md (setup, the open
      tasks, pull requests), CI on every pull request.
- [x] **The map's first pass**, all of it reproducible from the project:
      - the script interface (docs/SCRIPTS.md, `make script-bindings`):
        one routine registers 1240 natives through `ScriptNative`'s
        constructor, anonymously (likely bound by order); 16 error
        reporters; 167 natives named by the name they report;
      - classes (docs/CLASSES.md, `config/classes.tsv`, `make classes`,
        `make classes-check`): 401 vtables of 412 candidates, bases,
        constructors, destructors, 97 sizes; one family of 178 subclasses
        under `ArrayRoot`. Names wait for evidence;
      - subsystems (docs/SUBSYSTEMS.md, `make subsystems`): functions
        tagged by import, by 482 `GetProcAddress` slots and by COM GUID;
        the renderers' blocks (DirectDraw/Direct3D, Glide, OpenGL), the
        DirectPlay seam (11 functions in three places), 29 entry points
        named (`WinMain`, `WindowProc`, the loaders, ...);
      - objects (`config/objects.tsv`, `make objects-check`): the CRT's
        515 static initializers give the link order across the whole game;
        boundaries go in as decompiled files prove them (phase 3).
- The map goes on as long as the project does (docs/CONTRIBUTING.md):
  the other ~930 script natives (`make script-usage` says which the
  scripts call),
  class names, the renderer interface, objects, and
  types in `config/types/`.

## Phase 2: the engine's spine

What everything else stands on, in an order that lets us see and test it:

- [x] **The archives (`.wd`)**: the loader decompiled, and `tools/wd.py`
      to list and extract them to `dump/` (ignored), plus a writer that
      rebuilds them byte for byte. Mods and tests need it.
      - [x] The format, from the reader (0x6f8570) and the opener
            (0x6f59d0): docs/FORMATS.md.
      - [x] `tools/wd.py`: list, extract, build. `make wd-check` rebuilds
            all 21 archives byte for byte with the game's zlib 1.1.3.
      - [x] The override rule between archives settled: the newer copy
            wins (docs/FORMATS.md, "Which copy wins"; `wd.py resolve`,
            `wd.py overrides`).
      - [x] The stream classes decompiled, with the opener (0x6f59d0)
            and the close that adds a written file to the index (0x6f5bf0):
            docs/HOOK.md, "The streams".
      - [x] The index (0x6f6940), its search, its lookup (0x6f7530)
            and the archive reader (0x6f8570, which builds it):
            docs/HOOK.md, "The index".
- [ ] **The formats**: textures (`.tex`), meshes (`.msh`), terrains and
      levels, parameters (the units' and research's tables), language
      tables, sounds, each from the code that reads it. Viewers and
      converters under `tools/`. These are what the port's renderer and
      the resource packs need.
      - [x] Textures: `tools/tex.py`, `make tex-check` (docs/FORMATS.md).
      - [x] Parameters' layout: `tools/par.py`, `make par-check`. The
            records describe their own fields; what each field means is
            still to come, from the code that reads them.
      - [x] Language: `tools/lan.py`, `make lan-check`.
      - [x] Sound packs: `tools/wpk.py`, `make wpk-check`.
      - [x] Meshes' layout: `tools/msh.py`, `make msh-check`.
      - [x] What the meshes' fields hold, from their readers, the
            renderer and the reader of their text source: the vertices,
            faces, animation keys, node hierarchy, lights, slots and
            footprint; `tools/msh.py obj` (docs/FORMATS.md). Most slot
            codes' meanings are still open.
      - [x] Levels' and terrains' layout: `tools/lnd.py` (`.lnd` and the
            terrains' tile sets, `make lnd-check`) and `tools/mis.py`
            (`.mis`, `make mis-check`). The readers are found through
            the magics the archives' entries hold (docs/FORMATS.md).
      - [x] What the `.lnd`'s grids and the `.mis`'s fields and object
            lines mean, from the code that uses them; `Tunnels.atd`
            (docs/FORMATS.md). `tools/lnd.py preview` draws a level from
            its tiles. Left: bit 7 of the terrain grid, bit 13 of the
            water grid, the tile set's first byte, a few object-line
            numbers, and what the tunnels' points shape.
      - [ ] The parameters' meanings. Started: the schema the game checks
            them against once loaded (docs/FORMATS.md, "What the values
            are"): value 0 is the kind of object, the class whose slot 0
            returns it, with its struct's size and the words that name
            other entries; the data groups' structs by the game's names;
            the mesh and the hit points; the items are the research,
            with their race, cost and time (`src/research.cpp`).
            `make par-check` checks both files against it, and the
            game's own check is decompiled (`src/params.cpp`). The
            map objects' reads of their values, and the fields they go
            to, are listed by `make par-reads`. Left: what most words
            mean, through those fields.
- [x] **The scripts**: the `.eco` loader, the code that runs scripts, the
      native functions they call. A disassembler for `.eco` (`tools/eco.py`).
      - [x] The format and the linker: scripts are i386 machine code that
            calls natives by registration index (docs/FORMATS.md).
            `tools/eco.py` parses, disassembles and counts them, and
            `make eco-check` round-trips all 279.
      - [x] The registration flag: flag 0 natives take one hidden first
            argument (docs/SCRIPTS.md).
      - [x] What calls into a script, with what arguments; the handler
            slots per kind of script (docs/SCRIPTS.md, "Entering a
            script"; `make eco-check` checks it against every script).
            The running copies, the tick, the slots' and events' callers
            and the owners' calls are in `src/script.cpp`.
      - [x] For the port: the scripts translated to C, from the player's
            own files (`tools/eco_c.py`, `make eco-c`), and every
            translation run beside the original's code and compared
            (`make eco-c-test`; docs/SCRIPTS.md, "Translated to C"). The
            runtime they call, the natives by index, is the port's.
- [x] **The original, running**: under Wine on a hidden display, driven
      by keys and the mouse, with screenshots (`tools/run.py`,
      docs/RUNNING.md). The registry values come from the code that reads
      them.
- [x] **The hook DLL**: a loader that starts `Earth2150.exe` with our
      DLL, which patches each replaced function's entry with a jump to
      ours. A function is enabled by a line in a table, so a regression
      can be bisected function by function. `make hook`,
      `config/hooks.tsv`, `tools/run.py start --hook` (docs/HOOK.md); the
      first two functions match and play.
- [x] **A replay harness**: the game run headless(ish) under Wine with
      scripted input and a fixed seed, its simulation state hashed every
      tick. The same run with and without our functions has to give the
      same hashes. This is the regression test for the rest of the
      project. A probe on the world tick writes a trace of the
      tick counters, the random generators' states, the players' money
      and each object in the level's grid (position, heading, hit points
      and the Get natives' other values, its commands), and
      `make replay-check` plays a skirmish that fights, builds, produces
      and researches, with orders by tick (targets too) to units and
      players, a campaign's base, its tutorial and a mission chosen in
      the base, with our functions and without, and compares them,
      naming the first object and field that differ (docs/HOOK.md,
      "Probes"); every level's objects and the players' research, its
      queue, production and diplomacy are in the hash.

## Phase 3: decompilation

All of the game's own code as C++, in `src/`, one source file at a time,
leaves first. Each file is compiled by VC6, compared, and its functions
switched on in the hook DLL and played.

Rules for the C++ from the start, so it ports (CLAUDE.md, "Rules"):

- **No addresses** in the C++. The original's globals are `extern`s
  bound by the hook DLL's symbol table, not casts of numbers.
- **Everything typed.** Classes with their real fields, vtables as
  virtual functions, no `*(int *)(this + 0x1C)`. Each type defined once.
- **Sizes and layout are explicit where the disk depends on them.** Save
  games, `.wd` records and script data are read as fixed-layout records
  (`int32_t`, packed, little-endian) through explicit readers, never by
  `fread` into a struct that holds pointers. That's what makes the
  64-bit port possible.
- **Names from evidence**: debug strings, script function names, the
  classes' own strings. Everything else is `FUN_`/`DAT_` by address.
- **Port-only code is `#ifdef PORT`**, and the VC6 build keeps matching.
- **The multiplayer code is not decompiled** beyond what's needed to cut
  it off cleanly (see below).

## Phase 4: the platform layer

The port's own code, in `port/`, written against what the decompiled
engine asks of its renderers and devices (docs/RENDERER.md,
docs/PLATFORM.md). Nothing of DirectX goes in it. docs/PORT.md has the state,
the plan and the decisions.

- [ ] **Build**: CMake, clang or GCC on Linux, MSVC or clang-cl (and
      MinGW cross builds) for Windows, x86-64. (Early on there was a
      32-bit build too, to separate 64-bit bugs from port bugs.)
- [ ] **Window, input, timing**: SDL3. Keyboard, mouse, the original's
      bindings; the registry replaced by a config file in the user's
      config directory.
- [ ] **Renderer**: one modern backend in place of the four: Vulkan, behind a
      small interface of our own that WebGPU could fill too, for a browser,
      should anybody want that (docs/PORT.md, "Vulkan"). *Begun*: it draws
      what the original's OpenGL renderer does, which stays, as the reference
      and for whoever has no Vulkan. Any resolution, widescreen (an
      RTS camera mostly just shows more), and the UI scaled.
      Checked against the original's own frames, their GL calls and
      pictures (`tools/frames.py`, docs/HOOK.md, "Frames").
- [ ] **Sound and music**: SDL3 audio with our own mixer for what
      DirectSound did. The MP2 music through minimp3 (Layer II included)
      in place of ACM.
- [ ] **Video**: the MPEG-1 cutscenes through pl_mpeg (MIT, one header).
- [ ] **JPEG and zlib**: stb_image and the system's zlib (or miniz), in
      place of `ijl10.dll` and the static zlib.
- [ ] **Files**: case-insensitive lookup over the player's install
      (Linux), the install found the way `tools/import.sh` finds it, or
      picked in a dialog. Saves and settings in the user's directories.

## Phase 5: the native port

- [ ] The decompiled code built 64-bit on the platform layer: Linux and
      Windows x86-64, the whole campaign playable on all three sides.
- [ ] The replay harness from phase 2, run on the port too: the same
      input gives the same simulation hashes as the original. This keeps
      the port honest and is the foundation multiplayer needs.
- [ ] Packages: an AppImage, a Windows zip, built by CI for each release
      (linuxdeploy for the AppImage, MinGW or zig cross toolchains for
      Windows). They contain only our code and the
      libraries' (NOTICES.md); the player points them at their own
      install.

## Multiplayer

The original's multiplayer runs on DirectPlay (through COM) and
Winsock. We **don't port it**: its sessions, lobbies and transports are
left out of the decompilation, and the code that calls them is cut at a
small interface of our own. What we keep is the game's side: what it
sends each tick (commands, most likely, if it runs in lockstep, as RTSes
of its time did), when, and how it checks that the players agree.

- [ ] Phase 3: find the seam. The game's network messages, the
      command stream, and the sync check, decompiled and documented
      (docs/NETPLAY.md: done from Lost Souls, whose original turns out to
      have no sync check). DirectPlay's side stubbed.
- [ ] Phase 6: **a modern connector** behind that seam. Deterministic
      lockstep over a hub that every program talks to by WebTransport, in the
      host's program or by itself, joined by an invite (docs/NETPLAY.md, "The hub");
      desyncs detected by the same state hashes the replay harness uses. Steam networking
      or others can be added as more transports. The original's
      multiplayer isn't wire-compatible with this, and isn't meant to be.

## Phase 6: modern multiplayer

As above: the connector, a lobby or invite flow, skirmish and the
multiplayer maps, desync reports, and replays saved from the command
stream.

## Phase 7: enhancements

Once it plays: higher resolutions and widescreen done properly (UI
layout, camera limits), higher frame rates by interpolating between
simulation ticks, better texture filtering, resource packs, modern
controls (camera, edge scrolling, rebinding), and the map editor if the
code for it is there.

## Phase 8: the rest of the trilogy

The Moon Project is a separate Steam app on Lost Souls' engine, built the
same day. Once Lost Souls is done, it gets imported and hashed the same
way, and its executable compared with Lost Souls' to find what differs.
Other targets (macOS, arm64) can come in here too.
