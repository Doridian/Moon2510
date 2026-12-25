# Subsystems and objects

Where the game's code meets the outside world, and what that says about how
the code is laid out. Everything here comes from `make subsystems`
(`tools/subsystems.py`, output in `build/lostsouls/map/subsystems.{tsv,txt}`)
and `make objects` (`tools/objects.py`), both run against the Ghidra project
from `make analyze`. The addresses are the game's; the evidence is API names,
SDK GUID names and identifiers, never the game's text.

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
4. calls into the zlib region (`config/lostsouls/regions.tsv`).

`make subsystems` prints each family's count, first and last address, and
its runs. A run is a stretch of tagged functions with at most 8 untagged
ones in between. `--family NAME` lists one family's functions with their
evidence.

## The subsystems (game region, 0x401000–0x719110)

| family | funcs | where | entry points (config/lostsouls/symbols.tsv) |
|---|---|---|---|
| window, startup | 17 | 0x409a90, 0x40a860–0x40b7a0 | `WinMain`, `RegisterWindowClass`, `CreateMainWindow`, `WindowProc`, `g_hMainWindow` |
| registry | 30 | spread out; 0x409a90 and 0x40b8a0–0x40b9f0 at startup | the per-renderer settings live next to each backend |
| DirectDraw / Direct3D | 8 | 0x5c1fa0–0x5cd780 | `EnumerateDirectDrawDrivers`; IDirectDraw2/4, IDirect3D3, textures, gamma control |
| DirectShow video | 5 | 0x5cd8c0, 0x5cda50, 0x684fb0, 0x68c0d0, 0x68c4d0 | IAMMultiMediaStream / IDirectDrawMediaStream |
| OpenGL | 42 | loader 0x5cdce0; users 0x5fb4b0–0x603d40 (41) | `LoadOpenGL`, `UnloadOpenGL`, `g_OpenGLProcs`, `g_hOpenGL` |
| Glide | 61 | loader 0x5cdd60; users 0x5e5990–0x5f71d0 (60) | `LoadGlide`, `UnloadGlide`, `g_GlideProcs`, `g_hGlide` |
| ijl10 JPEG | 2 | 0x5cddf0; user 0x625810 (`ijlRead`) | `LoadIjl`, `UnloadIjl`, `g_IjlProcs`, `g_hIjl` |
| multi-monitor | 2 | 0x60aa20–0x60ac80 | `LoadMultiMonitorApi` |
| DirectPlay | 11 | 0x650be0, 0x654530–0x655040 (2), 0x690ef0–0x694940 (6), 0x6ad2c0–0x6ad350 (2) | see below |
| winsock | 6 | 0x68fa50, 0x691130–0x695410 | `LoadWinsockProcs`, `g_WinsockProcs`, `g_hWinsock` |
| DirectInput | 1 | 0x683b00, and the keyboard calls at 0x683b00–0x684d70 | `InitDirectInput` |
| IMM32 (input methods) | 8 | 0x66c040–0x66d670 | |
| MSACM (MP2 decoding) | 3 | 0x684fb0–0x685db0 | 0x685b90 is the only `acmStreamConvert` caller |
| DirectSound | 2 | 0x686da0, 0x686e30 | both call `DirectSoundCreate` (dsound ordinal 1) |
| shell32 / oleaut32 | 2 + 3 | 0x68f9c0 / 0x68f930 | `LoadShell32Procs`, `LoadOleAut32Procs` |
| file | 16 | most at 0x70b260–0x70ff60 | the stream layer (below) |
| zlib callers | 5 | 0x70b710–0x70c4f0 | the compressed stream (below) |
| version, power | 1 each | 0x718e40, 0x719020 | `CallSetThreadExecutionState` |

There is no CD check: nothing calls `GetDriveTypeA` or
`GetVolumeInformationA`. Text is drawn with `TextOutW` and measured with
`GetCharWidthW`.

The layout follows the link order. The platform code sits in a few blocks: the
window and startup code at 0x409a90–0x40b9f0, the renderers at
0x5c1a50–0x60b490, input, sound and video at 0x683b00–0x68c4d0, networking at
0x68f930–0x6ae740, and files and streams at 0x7068d0–0x719020. Game logic
fills the rest.

### Renderers

There are three hardware backends, each in its own block, plus a loader
block between them:

- DirectDraw/Direct3D (DX6 interfaces) at 0x5c1fa0–0x5cd780. These use the
  `IDirectDraw4`/`IDirect3D3` path, with an `IDirectDraw2` path at 0x5cd780.
- The loaders at 0x5cdcc0–0x5cde40: OpenGL, Glide and ijl10. Each is
  load and unload over a (name, slot) table.
- Glide at 0x5e5990–0x5f71d0 and OpenGL at 0x5fb4b0–0x603d40.

Every backend makes its own registry calls, so each has its own settings.
The renderer's interface isn't a class but a table of global function
pointers, 0x9fe170 to 0x9fe33c, which the start of the chosen backend fills
with its own functions. docs/RENDERER.md has it slot by slot. For the port
this is the seam: one modern backend replaces all three.

### The DirectPlay seam

Multiplayer reaches DirectPlay in three places, and all of them are
replaced, not ported:

- 0x650be0 (`CLSID_DirectPlay`, `IID_IDirectPlay4A`), 0x654530 and 0x655040:
  the session and the player.
- 0x690ef0–0x694940: service providers (`DPSPGUID_*`) and the lobby
  (`IID_IDirectPlayLobby*`). The same block contains winsock: 0x68fa50
  loads ws2_32, 0x693420 calls `WSAStartup`, 0x694c30 calls
  `WSAAsyncGetHostBy*`, 0x6950c0 calls `connect`, and 0x695410 calls
  `recv`/`send`.
- 0x6ad2c0, 0x6ad350: lobby properties (`DPLPROPERTY_*`).

The port's connector belongs at the boundary between these functions and
their callers in the game logic. That boundary runs through the setup of a game,
0x650270-0x65da80, whose object (`GameSetup`, src/gamesetup.h) every
kind of game uses. What the game's side asks, and src/network.h declares:

| what | where |
|---|---|
| a message to all the others, 0 if the session is lost | 0x6ad890 |
| a file awaited from a player, by the transfer's number | 0x6ae370 |
| a transfer given up | 0x6aeb70 |
| a transfer to a player stopped | 0x6ae170 |
| the next message, from anyone; 0 if the session is lost | 0x6ad8e0 |
| the next message from one player, by its index | 0x6ad820 |
| a player put out, by its index | 0x6ade40 |
| a file sent to a player, by its index: the transfer's number | 0x6adf00 |
| what the session says of itself, read and set | 0x6adb40, 0x6ad940 |
| the same of a session that was found, from its text | 0x6addc0 |
| the matchmaker told a line; its place there given up | 0x699010, 0x6acae0 |

- The pages that make, find and join a session (0x650be0, 0x654530,
  0x655040) call `CoCreateInstance` and DirectPlay's methods themselves and
  aren't ported. They fill the arrays of sessions (0xa619a4) and players
  (0xa61a10).
- The connection says who the machine's own player is (0xa61a3c), when the
  host was last heard of (0xa61a08) and that something changed (0xa61a04).
  The host's page holds a semaphore (0xa619d4) while it looks.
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

The file and stream layer runs from 0x7068d0 to 0x70ff60:

- 0x706a70 and 0x706b20 are called from all over the game.
- 0x70cd90, 0x70ce40 and 0x70d3a0 open files.
- 0x70dc80 and 0x70ff60 enumerate with `FindFirstFileA`.
- 0x70b260 writes the error log (`CreateFileA`/`WriteFile`).

The zlib callers sit inside this layer:

- 0x70b710 calls `inflateInit_`/`deflateInit_` and refers to zlib's
  version string.
- 0x70b900 calls `inflate`.
- 0x70ba60, 0x70bad0, 0x70bde0 and 0x70c020 read through 0x70b900, and
  game code calls them.

The game's assets are reached by relative path through this layer.
0x70ff60 reads a `.wd` archive into the game's index of files, and
0x70d460 opens a path through that index, from an archive or from the
disk. The archives are found by searching, which is why no function
refers to a `.wd` name. At start-up, 0x70e3d0 reads the registry
(`FileSystem\DataPath`, whose syntax is in docs/RUNNING.md) and the
executable's path (`GetModuleFileNameA`) and passes directory and pattern
pairs to 0x70f960. A plain name goes straight to 0x70ff60. A pattern with
`*`, `?` or `>` (the code treats `>` like the other two) goes through
0x70fbb0, which searches with `FindFirstFileA`/`FindNextFileA`, skips `.`
and `..`, and hands each match back. The `.wd` names in the executable's
string-table resources belong to the install check at 0x718a60, which
looks names up through the index (0x70f120, as the opener does) and
compares the 16-byte ids it gets back with a table at 0x776344.
docs/FORMATS.md has the stream classes and the archive format. Nothing in
the layer is named, because the evidence doesn't yet support a name.

### The map editor

One class, `MapEditor` (`src/editor.h`), a game object like the others
(docs/HOOK.md, "The map editor"). Its parts, each with what says so:

- **made**: 0x6b8d80, 0x6b90d0, and slot 33 (0x6b93f0), which makes its nine
  windows (+0x14d4).
- **the mode**: the bits of 0xa89a44. 0x6be0a0 and 0x6be380 change it,
  0x6d8060 shows the tab a mode belongs to.
- **input**: slots 13 (keys, 0x6bc9e0), 15 (0x6c9620, the mouse over a tile),
  24 (0x6c9110, its windows' messages) and 28 (0x6bd310, the left button).
- **panel**: 0x6cdd80, 0x6d26c0, 0x6d46b0, 0x6d7590, 0x6d8540, 0x6da210:
  `translateEditorBrushSize`, `…BrushForce`, `…Buildings`, `…Trees`,
  `…StartingPoints`, `…MarkPoint`.
- **ground**: heights under the brush 0x6bfa60 and noise 0x6cd0d0, kinds
  painted 0x6c1140 (the `teren%d` pictures), water and lava filled 0x6c7860,
  tunnels 0x6d0530.
- **objects**: put on a tile 0x6c47b0, picked up or taken away 0x6bd980, a
  building with those it carries 0x6d6de0, what's held made again 0x6c6bb0.
- **players**: 0x6d5a50, their window's procedure (`translateRaceUCS`, `…ED`,
  `…LC`), and 0x6d6b80, one taken away with all it has.
- **dialogs**: the menu's commands 0x6d7dc0 open the resources 0x80
  (0x6ca0e0), 0x7f (0x6ca600), 0x81 (0x6cba50) and 0x3c9d (0x6cc100, the name
  to save under).
- **console**: `Editor.` commands at 0x6b8740 to 0x6b8a10; 0x6bef50 takes the
  ground from a .bmp, 0x6d0ca0 reads `%d,%f,%f`.
- **saved**: 0x6d65b0 (`translateEditorStartingPointRequired`) and 0x6db950
  (`translateEditorWrongObjects`) check the level, then 0x6d7dc0 calls
  `SaveLnd` and `SaveMisAndLnd`. No script is set in the functions read so
  far.

## Objects

`config/objects.tsv` lists the game's object (source file) boundaries in
`.text`, and only those that evidence proves. `make objects-check` checks
the file, and it is part of `make selftest`. **It has no entries yet: 0 of
the game region's 8781 functions are covered.** The mechanical methods
were measured, and none of them proves a boundary on its own:

- **Data order.** MSVC links each object's `.text`, `.rdata` and `.data`
  in the same object order, so data used only by nearby code should rise
  with the code. Here "nearby" means all of its users are within 0x4000
  bytes, which covers 6938 of 8919 data items. The data does rise, but
  only loosely: the rank correlation of a function's address with its
  local data's address is 0.73 in `.rdata` (709 functions) and 0.49 in
  `.data` (2501 functions). `make objects` writes the points where every
  local item on the left lies below every one on the right (6 functions
  on each side) to `build/lostsouls/map/objects-candidates.tsv`. That gives
  860 candidates. An object's own data can be in order too, so a candidate is
  consistent with a boundary but doesn't prove one.
- **String literals.** They are pooled (`/GF`): of the 1,573 that the game's
  code uses none has a second copy, and 102 are used from functions more than
  0x4000 bytes apart, up to 2.9 MB. A literal doesn't tie its users to one
  object.
- **Duplicate bodies.** The linker made one of the functions that were the
  same (`/OPT:ICF`): 38 are left, in 16 groups. So a compiler-generated
  function that every class has lies in one object's place and serves all
  the others, and says nothing of where those are.

The evidence that would prove a boundary:

- a function compiled from a known source that matches at both ends;
- the CRT's or zlib's objects, which are already their own regions;
- a class's vtable together with its methods, the methods' RTTI or
  `__FILE__`-style asserts (none have been seen so far);
- per-object static constructors and destructors listed in the CRT's
  initializer table (`__xc_a`..`__xc_z`, below).

### The initializer table: link order

The CRT's startup (`00738f14`, through `00736258`) runs `_initterm`
(`0073635e`) over `__xc_a`..`__xc_z` (`0075e000`..`0075e7e8`): 499 C++ dynamic
initializers, up to `007157e0` in the game's region. They follow the code's
order almost exactly (one step backwards in 499; the longest increasing run is
489), as `.CRT$XCU` is laid out in object order. So each initializer is a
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
