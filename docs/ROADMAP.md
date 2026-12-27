# Roadmap

The goal is **Moon2510**: a modern native port of Earth 2150: Lost
Souls, built from a decompilation of its executable. It runs on
**Linux and Windows, x86-64 first** (other targets later), plays the whole
game from the player's own install, and has modern multiplayer in place of
DirectPlay.

The decompilation is how we get there. This is a PC game: a 3.5 MB
MSVC 6 C++ executable that runs under Wine and on Windows today. So the
method was the one PC decompilations use (LEGO Island's isledecomp and
isle-portable, re3/reVC, OpenRCT2): each function compiled by the original's compiler,
compared with its code, and played inside the original program. That part is done and has
left the repository (December 2026, tag `vc6-last`). What's left is the port:

- **The original's recorded games are the arbiter.** The port plays them tick for tick
  (docs/REPLAY.md). Nothing in the simulation changes without that being meant and said.
- **The same C++, 64 bits**, with a modern compiler, on a platform layer (SDL3) in place
  of DirectX, Glide, the registry and Win32.

The game is Steam's 2.1.0.1 (docs/LAYOUT.md), the last and most updated of the
trilogy. The Moon Project comes after (phase 8).

## Phase 0: scaffolding (done)

- [x] Repo, AGPL-3.0, docs, CI.
- [x] `tools/import.sh` (`make import`): the Steam install (app 259300,
      found through Steam's library list) or any directory, copied into
      `orig-lostsouls/` and checked against `lostsouls.sha1`.
- [x] `tools/guard.py`: nothing of the game can be committed. Its sha1s,
      its file types, `orig-lostsouls/` and the other derived directories, and
      anything over 512 KB are refused by the pre-commit hook
      (`make setup`) and by CI (`make selftest`).
- [x] docs/LAYOUT.md: the install and the executable as far as the
      headers and strings show them.

## Phase 1: the toolchain and the map of the executable (done)

- [x] **The compiler and its flags**: Visual C++ 6, `/O2 /Oy-` with the default
      `__cdecl`, no `/GX` (no C++ exceptions; 32 SEH frames). It was shown with
      zlib 1.1.3, whose 39 functions the game has too (docs/ANALYSIS.md, "Reading a function").
- [x] **The analysis project** (docs/ANALYSIS.md): `make analyze` imports
      the executable into Ghidra headless (`ghidra-lostsouls/`, ignored), makes
      functions at every pointer into `.text`, drops Function ID's false
      positives in the game's code, applies `config/symbols.tsv`, and
      writes the map to `build/lostsouls/map/`. `tools/genv.py` finds Ghidra and
      its JDK, and opens the project from Python (pyghidra).
- [x] **The libraries set aside** (docs/LAYOUT.md, ".text"):
      `config/regions.tsv` cuts `.text` into game (8411 functions), zlib
      1.1.3 (39), the
      hand-written MMX asm (134), import thunks (12) and the CRT (311, 38
      named by Function ID). `make regions-check` proves that no library
      calls the game.
- [x] **Names, shared**: `config/symbols.tsv`, one line per address with
      its evidence, checked in CI (`make symbols-check`); `make
      export-names` brings names given in the Ghidra GUI back into it.
- [x] **The comparer**: our objects against the original, addresses compared by what
      they name. It went with the old build; `config/functions.tsv` has what it found.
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
      - [x] The format, from the reader (0x70ff60) and the opener
            (0x70d460): docs/FORMATS.md.
      - [x] `tools/wd.py`: list, extract, build. `make wd-check` rebuilds
            all 21 archives byte for byte with the game's zlib 1.1.3.
      - [x] The override rule between archives settled: the newer copy
            wins (docs/FORMATS.md, "Which copy wins"; `wd.py resolve`,
            `wd.py overrides`).
      - [x] The stream classes decompiled, with the opener (0x70d460)
            and the close that adds a written file to the index (0x70d6e0):
            docs/GAME.md, "The streams".
      - [x] The index (0x70e3d0), its search, its lookup (0x70f120)
            and the archive reader (0x70ff60, which builds it):
            docs/GAME.md, "The index".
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
- [x] **The original, running** under Wine on a hidden display, a **hook DLL** that put
      our functions in the place of its own, and a **replay harness** that traced both
      and compared them. The DLL has left; the harness plays the port, against the
      traces the original left (docs/REPLAY.md).

## Phase 3: decompilation (done)

All of the game's own code as C++, in `src/`.

Rules for the C++ from the start, so it ports (CLAUDE.md, "Rules"):

- **No addresses** in the C++. The original's globals are `extern`s,
  not casts of numbers.
- **Everything typed.** Classes with their real fields, vtables as
  virtual functions, no `*(int *)(this + 0x1C)`. Each type defined once.
- **Sizes and layout are explicit where the disk depends on them.** Save
  games, `.wd` records and script data are read as fixed-layout records
  (`int32_t`, packed, little-endian) through explicit readers, never by
  `fread` into a struct that holds pointers. That's what makes the
  64-bit port possible.
- **Names from evidence**: debug strings, script function names, the
  classes' own strings. Everything else is `FUN_`/`DAT_` by address.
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
      should anybody want that (docs/PORT.md, "Vulkan"). It draws
      what the original's OpenGL renderer did. Any resolution, widescreen (an
      RTS camera mostly just shows more), and the UI scaled.
      Checked with the recorded games drawn, and pictures of their scenes
      compared from one build to the next (`tools/frames.py`, docs/REPLAY.md,
      "Pictures"), and by a test that needs no game (`make render-check`).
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
      (docs/NETPLAY.md: done; the original turns out to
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
Of other targets for Lost Souls, macOS on Apple's processors is there (docs/PORT.md, "On a Mac").
