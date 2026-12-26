# What's worth improving

A ranked list from December 2026 (issue #179): the structure of the code first, then
what costs time while playing, by measurement. Numbers are of that month. How a function
is cut or moved without changing what VC6 makes of it is in docs/STYLE.md; "match: kept"
below means that it can be, and is shown by comparing the objects before and after
(`make hook-objects`), not that it's certain at the first try.

## The structure

1. **Each shared name declared once.** 416 of the game's variables are declared by hand in
   two or more `.cpp` files and in no header (`g_panels_shown` in 26), and 145 functions in
   455 places. They belong in the header of their subject.
   *Gain*: high, a wrong or outdated declaration can't hide; the types are seen where
   they're used. *Effort*: medium, one subject at a time. *Risk*: low. *Match*: kept.
2. **The longest functions cut into named pieces.** Without the lists of registrations, 7 have
   over 200 lines: `Window::lay_out_text` (614), `NameIndex::add_file` (330), `draw_tunnels`,
   `prepare_seen_cells`, `OrderMarks::place_over_tile`, `opengl_draw_terrain`, `plan_bridge`.
   Over 100 have 153 in `src/` and 3 in `port/`. Begin with the first two: they read text and
   file names that mods and players write.
   *Gain*: high for whoever changes them. *Effort*: large for the first, medium for the others.
   *Risk*: low with the replays. *Match*: mostly kept; where it isn't, leave the function.
3. **Paths and texts of a checked length.** 24 buffers of 260 characters, some 75 calls of
   `strcpy`, `strcat` and `sprintf`; two could be written past their end by a text's mark and
   are mended. One small builder that stops at its end, for the port.
   *Gain*: high once mods bring their own files. *Effort*: small. *Risk*: low.
   *Match*: kept, it's `#ifdef PORT`.
4. **The linters' list worked down** (`config/lint-baseline.tsv`, 738). First what can be a fault
   on another system: 40 of `printf`'s formats, the variables that may be used unset (some 80),
   then the 45 array bounds.
   *Gain*: medium, most are harmless. *Effort*: small pieces. *Risk*: low. *Match*: in `src/`
   only what `#ifdef PORT` can hold.
5. **The port's part of the network game in one place.** `src/turnqueue.cpp` has 115 lines of the
   port's own in 35 places, `src/setupnetwork.cpp` 70 in 24. Checks and mends as functions in
   `port/net/`, one call at each place.
   *Gain*: medium, two programs in one file are hard to read. *Effort*: medium: `make turns-check`
   takes the mends out by their marks, which have to stay. *Risk*: medium. *Match*: kept.
6. **What's there twice, once.** The natives that show a text with one to six values (runs of 17 to
   20 lines, all through `src/natives_*.cpp`), the mine layer's way over an area (70 lines,
   twice), both halves of `plan_bridge`, `SessionGame` and `MemoryStream` in `src/sessionstream.h`
   and again in `src/setupnetwork.cpp`, 22 copies of MFC's map with its `RemoveAll`.
   *Gain*: medium. *Effort*: small each. *Risk*: low. *Match*: to be tried for each: a function
   that calls another inline one can get other registers (`angle_to` in `src/angles.h` did).
7. **Tests of pieces.** `port/tests/` has the turns, the setup and attacks; the ways over the map,
   the layout of texts, the regions and the index of files are only tested by whole games.
   *Gain*: medium: makes 2 and the list below safer. *Effort*: medium. *Risk*: none. *Match*: kept.
8. **Fewer headers for everybody.** A file of `src/` reads 14,200 of the 33,400 lines of headers on
   average; `unit.h` reaches 296 of 332 files. Forward declarations in `game.h` (for
   `interface.h`), `player.h` (`level.h`) and `dialog.h` (`pages.h`) take off some 5, 5 and 3 %.
   *Gain*: low, build and linter time. *Effort*: small. *Risk*: none. *Match*: kept.
9. **The checkers' common parts.** `tools/` has some ten runs of 8 to 13 lines twice:
   how `callcheck`, `constcheck`, `floatcheck` and `tellcheck` start, how `lan`, `mis`, `par` and
   `lnd` check their files.
   *Gain*: low. *Effort*: small. *Risk*: low.
10. **Global state by subject.** 665 variables in headers alone. Structs for each subject would make
    it visible who changes what, but the hook DLL ties each variable to its place in the original.
    *Gain*: high in the long run. *Effort*: large. *Risk*: medium. *Match*: **lost**. Only once
    the port no longer has to match.

**Better left alone:** the lists of registrations (`ScriptNatives_RegisterAll`, 2,346 lines, is a
table); constructors and vtables written out by hand, `#pragma inline_depth` and other forms for
VC6, as long as it compiles `src/`; the layout of the source, which a formatter would change on
nearly every line under every open branch; faults of the original's in the simulation, which
recorded games rest on; and the floating point's x87 mode, which makes them the same.

## What costs time

Measured with `perf` on a fast desktop processor of 2024: a late saved battle (many aircraft,
buildings burning) drawn on the graphics card at 1920x1200, a skirmish of 2,400 ticks and a
campaign mission of 2,800 played by the replay. The machine was busy with other work: shares are
good, times are rough.

| | a tick | longest seen |
|---|---|---|
| battle | about 0.4 ms | 20 ms |
| skirmish, first 2,400 ticks | about 0.1 ms | 2 ms |
| campaign, both levels, their loading included | about 0.6 ms | 28 ms |

At 50 ticks a second a tick may take 20 ms. **The simulation is fast on average; only
single ticks are long.** In the battle the game's thread and the drawing one together keep less
than half a core busy, and close to half of the drawing one's time is OpenGL's driver's.

### Only drawing: the result may differ by what can't be seen

1. **Corners projected and lit by the graphics card.** `opengl_project_near_lights` does each corner
   of each object on the processor, for each picture: 14 % of the drawing thread with OpenGL, 25 %
   with Vulkan. In Vulkan's shader it costs next to nothing. *Effort*: large. The processor's result
   also tells what is under the mouse, so that needs its own way. Not worth doing for OpenGL.
2. **Corners filled with zeros before they're written**, in `next_triangle` (`port/render/renderer.cpp`):
   7 % of the drawing thread with Vulkan. *Effort*: a few lines.
3. **Pictures between two ticks made from scratch.** Two thirds of the drawing are such pictures.
   What only a tick changes (the lights gathered, the seen cells' look: up to 18 %) could be
   kept as long as the view stands still. *Effort*: medium.
4. **Music decoded faster.** `Layer2Decoder` and the resampler take 5 % of the program, 25 ms a second.
   A fast transform would halve the decoder's part. *Effort*: small, worth little.

**Done:** a sound's samples are kept as long as somebody holds the sound. Those that found
no free channel were read from their file, turned away and let go of again, every tick: with many
units near, a third of the game's thread.

### The simulation: the result has to be the same to the tick

1. **The computer player's search for a building site** (`PartAi::find_place`): the longest tick in
   each of the battle's three runs, 20 ms. It goes outward tile by tile, and asks `Building::can_stand_at` at each, then whether the
   tiles are taken; if nothing is found, all over again. Asking for the taken tiles first,
   which is a look at a few bits, and not asking the second time what was refused the first,
   could take off half or more (an estimate). *Effort*: small. *Risk*: medium: first show that
   `can_stand_at` changes nothing, and that the direction it leaves behind isn't read.
2. **The regions of the map made again** (`Level::remake_regions`, with `link_sectors` most of it) for
   each change of the ground: up to 28 ms when several buildings go in one tick. Changes of
   the same tick could be put together, if nobody asks for a way between them.
   *Effort*: medium. *Risk*: high, ways depend on the regions' order.
3. **The walk over the map's cells**, most of them empty: over half of a quiet skirmish's tick, a
   quarter of the campaign's. A list of the ones with objects in them must keep their order.
   Less than 0.1 ms a tick: *leave it*.

Not measured: slow machines, Windows, a skirmish of many players late in the game, and large armies
on the ground, whose ways the battle here, fought in the air, says nothing about.
