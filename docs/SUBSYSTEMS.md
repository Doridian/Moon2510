# Subsystems and objects

Where the game's code meets the outside world, and what that says about
how the code is laid out. Everything here comes from `make subsystems`
(`tools/subsystems.py`, output in `build/map/subsystems.{tsv,txt}`) and
`make objects` (`tools/objects.py`), both run against the Ghidra project
from `make analyze`. The addresses are the game's; the evidence is API
names, SDK GUID names and identifiers, never the game's text.

## How functions get tagged

`tools/subsystems.py` tags a function with a family when it:

1. calls an import (through its thunk, if there is one) that the family
   owns: DDRAW, DINPUT, DSOUND, MSACM32, VERSION, ADVAPI32 `Reg*`, and a
   split of KERNEL32/USER32/GDI32 by API (file, timer, cdrom, window,
   keyboard, cursor, ...);
2. calls through a slot that a run-time loader fills with `GetProcAddress`.
   There are two kinds of loader. One kind walks a table of (name, slot)
   pairs. The other makes a single `GetProcAddress` call and stores the
   result in a slot. 482 slots are found this way: OpenGL, Glide, ijl10,
   ws2_32, shell32, oleaut32, the multi-monitor user32 calls, and
   `SetThreadExecutionState`;
3. refers to a COM GUID that the SDK headers name: DirectDraw/Direct3D,
   DirectSound, DirectInput, DirectPlay (with its lobby and service
   providers) and DirectShow's multimedia streams. 1229 GUIDs are read from
   VC6's and Wine's headers at run time, and all-zero GUIDs are skipped;
4. calls into the zlib region (`config/regions.tsv`).

`make subsystems` prints each family's count, first and last address, and
its runs. A run is a stretch of tagged functions with at most 8 untagged
ones in between. `--family NAME` lists one family's functions with their
evidence.

## The subsystems (game region, 0x401000–0x701030)

| family | funcs | where | entry points (config/symbols.tsv) |
|---|---|---|---|
| window, startup | 16 | 0x409920, 0x40a720–0x40b4e0 | `WinMain`, `RegisterWindowClass`, `CreateMainWindow`, `WindowProc`, `g_hMainWindow` |
| registry | 27 | spread out; 0x409920 and 0x40b660–0x40b7b0 at startup | the per-renderer settings live next to each backend |
| DirectDraw / Direct3D | 8 | 0x5b67e0–0x5c21a0 | `EnumerateDirectDrawDrivers`; IDirectDraw2/4, IDirect3D3, textures, gamma control |
| DirectShow video | 5 | 0x5c22e0, 0x5c25a0, 0x66f990, 0x677800, 0x678890 | IAMMultiMediaStream / IDirectDrawMediaStream |
| OpenGL | 42 | loader 0x5c2750; users 0x5f03c0–0x5f8c60 (41) | `LoadOpenGL`, `UnloadOpenGL`, `g_OpenGLProcs`, `g_hOpenGL` |
| Glide | 63 | loader 0x5c27d0; users 0x5da010–0x5ec3f0 (62) | `LoadGlide`, `UnloadGlide`, `g_GlideProcs`, `g_hGlide` |
| ijl10 JPEG | 2 | 0x5c2860; user 0x61ae50 (`ijlRead`) | `LoadIjl`, `UnloadIjl`, `g_IjlProcs`, `g_hIjl` |
| multi-monitor | 2 | 0x5ffae0–0x5ffd60 | `LoadMultiMonitorApi` |
| DirectPlay | 11 | 0x640f60–0x644a00 (3), 0x67d410–0x680bb0 (6), 0x696460–0x6964f0 (2) | see below |
| winsock | 6 | 0x67bfc0, 0x67d650–0x6816e0 | `LoadWinsockProcs`, `g_WinsockProcs`, `g_hWinsock` |
| DirectInput | 1 | 0x66e4e0, and the keyboard calls at 0x66e4e0–0x66f700 | `InitDirectInput` |
| MSACM (MP2 decoding) | 3 | 0x66f990–0x670bd0 | 0x6709d0 is the only `acmStreamConvert` caller |
| DirectSound | 2 | 0x671c50, 0x674a20 | both call `DirectSoundCreate` (dsound ordinal 1) |
| shell32 / oleaut32 | 2 + 3 | 0x67bf30 / 0x67bea0 | `LoadShell32Procs`, `LoadOleAut32Procs` |
| file | 16 | most at 0x6f3900–0x6f8570 | the stream layer (below) |
| zlib callers | 5 | 0x6f3e20–0x6f4a60 | the compressed stream (below) |
| cdrom, version, power | 1 each | 0x700ca0, 0x700d10, 0x700ef0 | `CallSetThreadExecutionState` |

The layout follows the link order. The platform code sits in a few blocks:
the window and startup code at 0x409000–0x40c000, the renderers at
0x5b6000–0x5ff000, input, sound and video at 0x66e000–0x679000,
networking at 0x67b000–0x697000, and files and streams at
0x6ee000–0x701000. Game logic fills the rest.

### Renderers

There are three hardware backends, each in its own block, plus a loader
block between them:

- DirectDraw/Direct3D (DX6 interfaces) at 0x5b67e0–0x5c21a0. These use the
  `IDirectDraw4`/`IDirect3D3` path, with an `IDirectDraw2` path at 0x5c21a0.
- The loaders at 0x5c2730–0x5c28b0: OpenGL, Glide and ijl10. Each is
  load and unload over a (name, slot) table.
- Glide at 0x5da010–0x5ec3f0 and OpenGL at 0x5f03c0–0x5f8c60.

Every backend makes its own registry calls, so each has its own settings.
The renderer's interface isn't a class but a table of global function
pointers, 0x9dcfac to 0x9dd190, which the start of the chosen backend fills
with its own functions. docs/RENDERER.md has it slot by slot. For the port
this is the seam: one modern backend replaces all three.

### The DirectPlay seam

Multiplayer reaches DirectPlay in three places, and all of them are
replaced, not ported:

- 0x640f60 (`CLSID_DirectPlay`, `IID_IDirectPlay4A`), 0x6440e0 and 0x644a00:
  the session and the player.
- 0x67d410–0x680bb0: service providers (`DPSPGUID_*`) and the lobby
  (`IID_IDirectPlayLobby*`). The same block contains winsock: 0x67bfc0
  loads ws2_32, 0x67f760 calls `WSAStartup`, 0x680ea0 calls
  `WSAAsyncGetHostBy*`, 0x681360 calls `connect`, and 0x6816e0 calls
  `recv`/`send`.
- 0x696460, 0x6964f0: lobby properties (`DPLPROPERTY_*`).

The port's connector belongs at the boundary between these functions and
their callers in the game logic. That boundary is their callers outside
0x640000–0x697000.

In Lost Souls (its addresses) the seam runs through the setup of a game,
0x650270-0x65da80, whose object (`Type_00644e90`, src/gamesetup.h) every
kind of game uses. What the game's side asks, and src/network.h declares:

| what | Lost Souls | first game |
|---|---|---|
| a message to all the others, 0 if the session is lost | 0x6ad890 | 0x696a20 |
| a file awaited from a player, by the transfer's number | 0x6ae370 | 0x6974e0 |
| a transfer given up | 0x6aeb70 | 0x697ce0 |
| a transfer to a player stopped | 0x6ae170 | 0x6972a0 |
| the next message, from anyone; 0 if the session is lost | 0x6ad8e0 | 0x696a70 |
| the next message from one player, by its index | 0x6ad820 | 0x6969b0 |
| a player put out, by its index | 0x6ade40 | 0x696f40 |
| a file sent to a player, by its index: the transfer's number | 0x6adf00 | 0x697020 |
| what the session says of itself, read and set | 0x6adb40, 0x6ad940 | 0x696c90, 0x696ad0 |
| the same of a session that was found, from its text | 0x6addc0 | 0x696ea0 |
| the matchmaker told a line; its place there given up | 0x699010, 0x6acae0 | 0x685330, 0x695d60 |

- The pages that make, find and join a session (0x650be0, 0x654530,
  0x655040) call `CoCreateInstance` and DirectPlay's methods themselves and
  aren't ported. They fill the arrays of sessions (0xa3e988 in the first
  game's addresses, as all data here) and players (0xa3e9e8).
- The connection says who the machine's own player is (0xa3ea14), when the
  host was last heard of (0xa3e9e0) and that something changed (0xa3e9dc).
  The host's page holds a semaphore (0xa3e9b4) while it looks.
- A transfer's news comes back through 0x650b90, which hands it to the
  host's page (0x659000) or a guest's (0x659260).
- The setup's messages (written by 0x65b9e0) begin with the sender's number
  and a kind: 1 a place and a race, 2 a file's id and the transfer's bits,
  4, 0x10 and 0x20 a number (0x20 is sent every 3 seconds by a guest),
  8 nothing, 0x40 the ids of the files the player has. The host sends the
  whole state (0x6529e0) every 5 seconds and when something changed. A guest
  takes the host as lost after 45 seconds of silence.
- The state is the game (0x64afb0, bits 2 it starts, 4 it's cancelled, 8 it's
  about to start), the players' numbers and names up to a 0, then what's said
  to each, a player's number and a kind up to a 0: 1 a file comes (the
  transfer, its bits, its name), 2 a file is asked for (its id), 3 a transfer
  isn't wanted, 4 as 1 with the id before the name, 5 its files are asked for.
  When the game starts, the start's three numbers follow the names instead.
- A session's own text begins with its state: `1` open, `2` starting, `3`
  over; the matchmaker's kinds of session have letters of their own (0x656730,
  0x6579d0). 0x651760 is called for each session found.

docs/NETPLAY.md has the messages in full, and the turns of a game.

### Files and the `.wd` archives

The file and stream layer runs from 0x6eed30 to 0x6f8570:

- 0x6eeed0 and 0x6eef90 are called from all over the game.
- 0x6f52f0, 0x6f53a0 and 0x6f5910 open files.
- 0x6f6230 and 0x6f8570 enumerate with `FindFirstFileA`.
- 0x6f3900 writes the error log (`CreateFileA`/`WriteFile`).

The zlib callers sit inside this layer:

- 0x6f3e20 calls `inflateInit_`/`deflateInit_` and refers to zlib's
  version string.
- 0x6f4030 calls `inflate`.
- 0x6f4190, 0x6f4200, 0x6f4370 and 0x6f4590 read through 0x6f4030, and
  game code calls them.

The game's assets are reached by relative path through this layer.
0x6f8570 reads a `.wd` archive into the game's index of files, and
0x6f59d0 opens a path through that index, from an archive or from the
disk. The archives are found by searching, which is why no function
refers to a `.wd` name. At start-up, 0x6f6940 reads the registry
(`FileSystem\DataPath`, whose syntax is in docs/RUNNING.md) and the
executable's path (`GetModuleFileNameA`) and passes directory and pattern
pairs to 0x6f7e70. A plain name goes straight to 0x6f8570. A pattern with
`*`, `?` or `>` (the code treats `>` like the other two) goes through
0x6f8120, which searches with `FindFirstFileA`/`FindNextFileA`, skips `.`
and `..`, and hands each match back. The `.wd` names in the executable's
string-table resources belong to the install check at 0x700870, which
looks names up through the index (0x6f7530, as the opener does) and
compares the 16-byte ids it gets back with a table at 0x7574d8.
docs/FORMATS.md has the stream classes and the archive format. Nothing in
the layer is named, because the evidence doesn't yet support a name.

### The map editor

One class, `Class_0073cd9c` (`src/editor.h`), a game object like the others
(docs/HOOK.md, "The map editor"). Its parts, by first-game address, each with
what says so:

- **made**: 0x6a18d0, 0x6a1c30, and slot 33 (0x6a1f80), which makes its nine windows (+0x14d4).
- **the mode**: the bits of 0xa66a1c. 0x6a6e30 and 0x6a7110 change it, 0x6c1190 shows the tab a mode belongs to.
- **input**: slots 13 (keys, 0x6a56b0), 15 (0x6b27e0, the mouse over a tile), 24 (0x6b22c0, its windows' messages) and 28 (0x6a5fe0, the left button).
- **panel**: 0x6b6ca0, 0x6bb600, 0x6bd650, 0x6c0620, 0x6c16e0, 0x6c33d0: `translateEditorBrushSize`, `…BrushForce`, `…Buildings`, `…Trees`, `…StartingPoints`, `…MarkPoint`.
- **ground**: heights under the brush 0x6a8820 and noise 0x6b5ff0, kinds painted 0x6a9ee0 (the `teren%d` pictures), water and lava filled 0x6b08a0, tunnels 0x6b9480.
- **objects**: put on a tile 0x6ad5f0, picked up or taken away 0x6a6680, a building with those it carries 0x6bfee0, what's held made again 0x6afac0.
- **players**: 0x6beaa0, their window's procedure (`translateRaceUCS`, `…ED`, `…LC`), and 0x6bfc50, one taken away with all it has.
- **dialogs**: the menu's commands 0x6c0e80 open the resources 0x80 (0x6b32f0), 0x7f (0x6b37e0), 0x81 (0x6b4ab0) and 0x3c9d (0x6b5040, the name to save under).
- **console**: `Editor.` commands at 0x6a12d0 to 0x6a1530; 0x6a7d10 takes the ground from a .bmp, 0x6b9be0 reads `%d,%f,%f`.
- **saved**: 0x6bf630 (`translateEditorStartingPointRequired`) and 0x6c4cb0 (`translateEditorWrongObjects`) check the level, then 0x6c0e80 calls `SaveLnd` and `SaveMisAndLnd`. No script is set in the functions read so far.

## Objects

`config/objects.tsv` lists the game's object (source file) boundaries in
`.text`, and only those that evidence proves. `make objects-check` checks
the file, and it is part of `make selftest`. **It has no entries yet: 0 of
the game region's 8411 functions are covered.** The mechanical methods
were measured, and none of them proves a boundary on its own:

- **Data order.** MSVC links each object's `.text`, `.rdata` and `.data`
  in the same object order, so data used only by nearby code should rise
  with the code. Here "nearby" means all of its users are within 0x4000
  bytes, which covers 6862 of 8838 data items. The data does rise, but
  only loosely: the rank correlation of a function's address with its
  local data's address is 0.78 in `.rdata` (859 functions) and 0.52 in
  `.data` (2381 functions). `make objects` writes the points where every
  local item on the left lies below every one on the right (6 functions
  on each side) to `build/map/objects-candidates.tsv`. That gives 768
  candidates. An object's own data can be in order too, so a candidate is
  consistent with a boundary but doesn't prove one.
- **String literals.** They are pooled (`/GF`): no literal text has two
  copies, and 1% of literals are used from code up to 2.9 MB apart. A
  literal doesn't tie its users to one object.
- **Duplicate bodies.** 107 groups of identical functions call identical
  targets (1114 functions). These are compiler-generated per-class
  functions called from all over the code, not copies of one static, so
  they don't split objects either.

The evidence that would prove a boundary:

- a function compiled from a known source that matches at both ends;
- the CRT's or zlib's objects, which are already their own regions;
- a class's vtable together with its methods, the methods' RTTI or
  `__FILE__`-style asserts (none have been seen so far);
- per-object static constructors and destructors listed in the CRT's
  initializer table (`__xc_a`..`__xc_z`, below).

### The initializer table: link order

The CRT's startup (`0071e7f8`) runs `_initterm` (`0071e8fe`) over
`__xc_a`..`__xc_z` (`00740000`..`00740824`): 515 C++ dynamic
initializers, from `00401030` to `006fe320`. They follow the code's order
almost exactly (one step backwards in 515; the longest increasing run is
502), as `.CRT$XCU` is laid out in object order. So each initializer is a
point inside some object, and the points are in object order across the
whole game region.

That's a skeleton, not boundaries: an object can contribute several
initializers, and nothing yet says where one object's code ends. A
boundary goes in `config/objects.tsv` when a decompiled file shows its own
extent (phase 3): decompiling a file is what proves where it splits.

An entry goes in like this:

```
start	end	name	evidence
<start>	<end>	obj_<start>	<what proves both ends, e.g. its $E initializer's place in the __xc table>
```
