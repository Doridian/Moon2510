# Lost Souls

The main target since 22 December 2026. `MOON_GAME=lostsouls` before `make`
or a tool chooses it (tools/game.py); without it they work on the first
game, Escape from the Blue Planet, the baseline. `src/` is Lost Souls' now;
the first game's last version is the tag `e2150-baseline`.

```
MOON_GAME=lostsouls make import     # orig-lostsouls/ from Steam app 259300, checked against lostsouls.sha1
MOON_GAME=lostsouls make analyze    # ghidra-lostsouls/, then build/lostsouls/map/
```

Its names, regions and classes are in `config/lostsouls/`.

## The two executables

| | Escape from the Blue Planet | Lost Souls |
|---|---|---|
| executable | `Earth2150.exe` 2.8.7.1 | `LostSouls.exe` 2.1.0.1 |
| linked | 26 July 2000 | 29 June 2004 |
| game region | 8,407 functions, 3,061,741 bytes | 8,781 functions, 3,159,351 bytes |
| C++ compiler (Rich header) | 12.00.8447 (179 objects) | 12.00.9044 (183 objects) |
| zlib 1.1.3's compiler | the same, 10 C objects | the same, 10 C objects |
| C runtime's objects | 12.00.8168 | 12.00.8047 |

They're one source tree, years apart. A first pairing by the shape of the
instructions (their mnemonics and kinds of operands) pairs 49% of the first
game's functions, 71% by size, and 98% of neighbouring pairs are in the
same order in both. Of the first game's functions of 32 bytes or more, 30%
are in Lost Souls byte for byte, addresses aside: a field added to a class
changes every function that reads beyond it.

The Moon Project's executable has the same version, sections of the same
size, and the same day's date.

## The files

`orig-lostsouls/` has 17 archives in `WDFiles/` and files on their own in
`Interface/` and `Language/`. The format tools take both. Each check runs on
either game; Lost Souls' output goes to `build/lostsouls/` and
`dump/lostsouls/`. Every file below is read whole and written back byte for
byte:

| check | Escape from the Blue Planet | Lost Souls |
| --- | --- | --- |
| `wd-check` | 21 archives | 17 |
| `tex-check` | 581 textures, 5,655 images | 619, 6,090 |
| `wpk-check` | 566 sound packs | 289 |
| `msh-check` | 1,179 meshes | 1,155 |
| `lnd-check` | 124 levels, 7 tile sets | 149, 8 |
| `mis-check` | 124 missions, 59,307 object lines | 149, 365,060 |
| `par-check` | 2 files | 4 |
| `lan-check` | 1 file, 3,309 pairs | 5, 3,861 |
| `eco-check` | 279 scripts | 190 |
| `eco-c-test` | 279 scripts, 84.9% of their blocks run | 190, 79.0% |

These count every copy. Where several files hold a name, `wd.loaded` gives
the one the game uses: 119 of the 190 scripts, 83 of the 149 levels.

### Which copy wins

The rule is the first game's (docs/FORMATS.md, "Which copy wins"): one index
of names over every file and every archive's members, in which the strictly
newer stamp wins, an equal one keeps the first, and a losing copy with
another id stays reachable by it. There's no list of archives and no order
among them: an update's number and an `Ex` in a name decide nothing. The
code: the index 0x70e3d0, the search 0x70f960 and 0x70fbb0, the reader of a
file or an archive 0x70ff60 (its comparisons at 0x7125fb and 0x710d86), the
lookup 0x70f120.

An archive's stamp is in its directory, and a loose file's is its last-write
time, usually the day it was installed, so in practice loose files win. In the Steam install 217 names are held more than once, and the
copies that win are in `update002.wd` (160), `Update21.wd` (33) and
`Interface/` (24). 55 of the losing copies stay reachable by their ids and
193 are dropped. The `Ex` archives hold names of their own.

The registry key is `Software\Reality Pump\LostSouls\BaseGame`, with the
first game's values.

### What changed in the formats

The archives, textures, sound packs, meshes, levels, tile sets and missions
didn't change: Lost Souls' readers take the same fields. The others:

- **`.lan`**: version 2 has its texts in UTF-16, each length counting
  characters (0x705b30, 0x716a40); the keys are as before. The reader
  refuses no version: any other is read as version 1 and its texts converted
  by `MultiByteToWideChar` (0x717dd0). `Language21eng.lan` is version 1, the
  other four 2. 0x705e60 loads every `Language\*.lan` of the index into one
  table, sorted by name without case, and a later file's text replaces an
  earlier's.
- **`.eco`** is `.ecoMP`, version 2. Only the version differs (0x6e6a20 reads
  it, 0x6e6810 writes it). A script calls natives by their index, and the
  indices moved, so neither game's scripts fit the other.
- **`.par`**: the same layout. The schema (registered at 0x4bbc70-0x4bd9e0)
  differs in one kind, 0x202, of 48 words instead of 44. The reader
  (0x4bae60) stops at the last record, and two of the four files have a zero
  byte after it. In `Update21.wd`'s, two entries each name an entry twice
  that no file has. The game's check finds that, but its caller 0x4baa50
  doesn't look at the answer, and the entries' ids stay -1. `par-check` counts
  them and passes.
- `Terrains\Terrains.dat` isn't a tile set but a list of names in text, which
  the executable never names. `lnd-check` leaves it out.

## The scripts

### The natives

Lost Souls registers 1,346 natives (0x6e8190), 1,188 distinct functions; the
first game 1,240 and 1,099. They were paired by the names their errors
report, their types, their code and their order:

- **The same**: 1,239 of the first game's registrations. Every name reported
  there is reported here.
- **Gone**: one, a second registration of `SetConsoleText`, which is still
  registered once.
- **New**: 107 registrations of 90 functions. Those that report a name:

| about | new names |
| --- | --- |
| recorded commands | `BeginRecord`, `EndRecord`, `BeginQuickRecord`, `EndQuickRecord`, `ExecuteRecord`, `RepeatRecordExecution` |
| transporters | `CommandTransporterGetUnit`, `CommandTransporterPutUnit`, `CommandTransporterPutUnitToPoint`, `CommandTransporterDropUnit`, `CommandTransporterDropUnitToPoint`, `CommandTransporterSetAutoGetUnit`, `CommandTransporterSetAutoPutUnit` |
| commands allowed | `EnableCommand`, `IsCommandEnabled`, `IsCommandDisabled` |
| recycling | `GetBuildingTypeRecyclePercent`, `SetBuildingTypeRecyclePercent`, `GetDefaultUnitsRecyclePercent`, `SetDefaultUnitsRecyclePercent`, `GetObjectRecyclePercent`, `SetObjectRecyclePercent` |
| buildings | `BuildingTurnOnOff`, `BuildingSuperAttack`, `BuildingAutodestruction`, `SoldBuilding` |
| weather buildings | `BuildingCreateRain`, `BuildingCreateSnow`, `BuildingCreateRainStorm`, `BuildingCreateMeteorRain`, `BuildingCreateWind`, `BuildingRemoveCloud` |
| the rest | `AddUnitToSpecialTab`, `GetSideColor`, `SetSideColor`, `GetTerrainType`, `EnableUnitSounds`, `EnableBuildingSounds`, and second forms of `GetScriptUnit` (#549) and `ShowArea` (#1096) |

`SelectUnit` reports its name only here; the first game has the function
(0x5b55a0). The scripts call 48 of the 107, and none that the first
game's scripts call is gone. #309 to #328 belong to a new kind of object.
#356 (0x4c6980) takes 12 bytes of arguments off the stack where its
registration pushes 8; no script calls it.

### Slots and events

- **Campaign**: 20 events instead of 19. Event 2 is new: event 1's arguments
  again, once the ended mission is gone (0x5734f7). The old events 2 to 18
  are 3 to 19.
- **Unit**: 139 slots instead of 125, for the command types up to 0x8a
  (0x5364a0, the table 0x4579e0 fills). Types 5 to 17 are the same and 18 to
  21 new; the old 18 to 42 are 22 to 46; 47 to 54 are new, the transporter's
  commands among them; the old 43 and up are 12 higher.
- Missions and game types, and the AI players, have the same ones.

## The classes

`MOON_GAME=lostsouls make classes` writes `config/lostsouls/classes.tsv` as
docs/CLASSES.md describes; nothing in the tool is by address. `make
class-pairs` sets the two lists side by side in
`config/lostsouls/class-pairs.tsv`: each pair's sizes, slots added, removed,
moved and overridden, its base and its evidence, and a note where something
is known of a class only one game has.

| | Escape from the Blue Planet | Lost Souls |
| --- | --- | --- |
| vtables, of candidates | 401 of 412 | 413 of 424 |
| roots, with a base | 108, 293 | 104, 309 |
| deepest | 6 | 6 |
| bases flagged `?` | 14 | 11 |
| operator new, delete | 0x6f32e0, 0x71e2bc | 0x70aca0, 0x735d24 |
| `_purecall` | 0x71f1df | 0x736bdf |
| paired (every one of the 48 kinds of map object among them) | 394 | 394 |
| only here | 7 | 19 |

**No class changed its base.** 279 pairs have paired bases and 98 none in
either game. In the other 17 one game's code doesn't show the base, or shows
one further off, and the slots agree with the other game's. So Lost Souls
settles 15 of the first game's, among them: Class_0073c5d0 is on 0073b1bc,
MeshButton on 0073b264, Class_0073c3d4 on 0073b8b0, and 00733ce4,
00733da8, 007348b4 and 00734e68 on 0073c5d0.

### The sizes

105 pairs have a size in both games, and 39 didn't change. The file's sizes are of the last vtable
stored in what `new` returned; `classes.tsv` takes the first constructor
called, which can be a base's (ScrollBar is 0x64 bytes, not 0x78), or
of an object that only holds the class.

| what changed | bytes | the classes on it |
| --- | --- | --- |
| MapObject, a map object: 0x44 to 0x3c | -8 | 13 more by the same: the map object's fields move, their own don't |
| CActive, CActive, and the vehicles and buildings on it | 0 | they took the 8 bytes back: 0xf4 in both |
| Window, the root of the windows and controls: 0x38 to 0x5c in Class_0073bb84, the smallest on it | +36 | 17 by that alone |
| Dialog, a window with children: 0x68 to 0x90 | +40 | 18 by that alone |
| GameInterface: 0x81c to 0x870 | +84 | MapEditor by the same |
| Player, a player: 0x22c to 0x2f0 | +196 | |
| PlayerPart, a player's part in one level: 0x288 to 0x2cc | +68 | |

The others are Building, 0073a940 (+4), 0073aa64, 0073d0b4 (+8),
0072d8d4 (-4), 0073b3c8 (+32), 0073b100, 0073b97c, 0073c490 (+44), 00733ce4 (+48),
0073b8b0, 0073c3d4 (+56) and 007341ec (+120, three times 40).

### The slots

292 pairs have vtables of the same length. The other 102 all come from six
changes; every other slot is the first game's, moved up by those before it:

| class | slots | new ones, by Lost Souls' numbers |
| --- | --- | --- |
| MapObject, 0074c3a0: the map objects | 290 to 321 | 37, 41, 70, 80, 101, 102, 124, 126, 138, 155-157, 244, 245, 304-320 |
| PlacedObject, 00753810 | 327 to 358 | 338; its 293 is slot 41 now, the map object's |
| CActive, 0072b6fc, 00746770 | 363 to 398 | 382, 383, 387, 396 |
| Vehicle, 0074e1e0 | 371 to 406 | 404; its 368, which did nothing, is gone |
| Window, 0075a2f8: the windows and controls | 33 to 44 | 16-19, 21, 26, 27, 30-33 |
| Dialog, 007587d8: the windows with children | 38 to 50 | those and 49 |

A class's own slots keep their order after its base's. Where the functions
beside a new slot have no pairs, its number may be one or two off: 368 and
404 rest on the sizes of the functions there.

### The new classes

- **Two kinds of map object.** Class_00754f10 (kind 0x40c00101, 0x1c0 bytes,
  on 0074e1e0) fills the 17 new slots 304 to 320, which the natives #325 to
  #309 call, one each: it's the new kind of object the natives above belong
  to. Class_007549f8 (kind 0x2002, 0x6c bytes, on 0074abc8) has one more
  word than its base, which it saves.
- **UTF-16 strings.** The first game's array of strings (ByteTextArray, on
  0072b690) has a counterpart for the narrow ones (0075ac34, on 00746700)
  and another for UTF-16 ones (0075ac44, on 0074fc38), with 0074facc and
  0074faa4 for a second such array and 00751158 for the lists cut from a
  text. 0075aa38 is one more of the narrow ones.
- **The text's drawing** was rewritten: 5 of the new classes are its
  containers, and the looks lost their two maps of strings (0073c860,
  0073c870).
- The rest are containers too: an array of records in Class_0074c8c0
  (0074c954, on 0074c9b4), two arrays in Class_00759be8, a map of strings
  (0075a7a8) and the language table's map (0075aa28).

Of the first game's, 0073b310 and 0073bcb0 are one class here, 00758a60,
which what made the control 0073bc08 makes too, and three arrays have no
certain counterpart (00732674, 00739eac, 0073c6f4).

`make par-reads` finds 90 reads of a value in 936 functions of the map
objects (75 in 870 in the first game).

## The subsystems

`MOON_GAME=lostsouls make subsystems` (docs/SUBSYSTEMS.md) finds the same
482 run-time entry points. What differs:

- **IMM32** is new (`ime`): 8 functions, 0x66c040 to 0x66d670.
- **The CD check is gone**: no `GetDriveTypeA` or `GetVolumeInformationA`.
- Text is drawn with `TextOutW` and measured with `GetCharWidthW`;
  `DrawTextA`, `Rectangle` and `GetCharWidthA` are gone.
- DirectPlay is at 0x650be0, 0x654530 to 0x655040, 0x690ef0 to 0x694940 and
  0x6ad2c0 to 0x6ad350, winsock at 0x68fa50 and 0x691130 to 0x695410, the
  renderers' loaders at 0x5cdce0 (OpenGL), 0x5cdd60 (Glide) and 0x5cddf0
  (ijl10).

## The compiler

The Rich header has 183 C++ objects of product 49 and 10 C objects of
product 48, build 9044, and one MASM object of product 42, build 8803. The
public lists of these numbers call 48 and 49 "Utc12_2", C and C++, a second
branch of VC6's compiler, and 42 MASM 6.15. That fits Visual C++ 6 with
Service Pack 5 and the Processor Pack, which brought MASM 6.15. Not
verified: we have neither that compiler nor a document of Microsoft's that
names its build. What the code itself shows:

- **The settings are the first game's.** Frame pointers: 5,945 of 8,781
  functions have an `ebp` frame, and 4 of the others use `esp` (5,727 of
  8,407 and 5). `__cdecl`: 13,569 calls are followed by `add esp`. No
  `/GX`: no RTTI names, and the marks of C++ exceptions' frames are as many as
  in the first game (7), all in the C runtime and its data. Functions are aligned to 16 bytes. Inlining
  is `/Ob1` for the game, `/Ob2` for zlib.
- **No SSE or 3DNow! of the compiler's.** The game region's SSE is in the
  same five functions as in the first game's, with as many of each
  instruction (855): written by hand. There is no MMX or 3DNow! outside the
  asm region.
- **zlib is the same 1.1.3**, its 39 functions in the same order, built with
  the same flags. `MOON_GAME=lostsouls make zlib-check`: 21 match byte for
  byte, 16% of zlib's bytes. In the first game all 39 do. The source is the
  same, so this is the compiler alone.

### How near ours comes

8168's code beside 9044's, over our 4,714 matches in the first game (a
first pairing found 4,100 of them in Lost Souls). 2,052 pairs have the same
offsets, constants and as many calls, as far as counting them tells, so
their source evidently didn't change; 1,738 of them, 85%, are byte for byte
the same with addresses masked, and 59% of their bytes. It goes by size:

| bytes | source the same | byte for byte |
|---|---|---|
| under 32 | 663 | 99% |
| 32 to 63 | 730 | 95% |
| 64 to 127 | 327 | 78% |
| 128 to 255 | 209 | 49% |
| 256 to 511 | 104 | 29% |
| 512 and more | 19 | 11% |

At these rates 8168 can give about 3,460 of the 4,714 byte for byte, 43% of
their bytes, once the source is Lost Souls'. The other 2,048 pairs: 1,104
have the same instructions with other offsets (a class that grew), and the
rest differ in more than that, by the source or by both.

What 9044 does otherwise, in the 314 that differ (a few of these are a
buffer of another size, so the source's doing after all):

- it doesn't test a value again that it has tested (86): the second null
  test before a `delete` is gone, for example, and so is a `test` after an
  instruction that set the flags (9);
- it drops loads whose result nobody uses, which 8168 keeps when they come
  from an inline function (23), and keeps more locals in registers (25);
- it orders instructions differently (56): a `push` or `lea` goes above the
  `mov` of `this` into `esi`;
- a call just before the return becomes `pop` and `jmp` (9), with the old
  `pop` and `ret` left behind it, unreached;
- it reads a byte or word where 8168 reads all 4 bytes (3), and picks other
  registers or another order of an address's (6).

So for Lost Souls an equivalent function whose only differences are these
is finished: write that as its reason. Where the difference is anything
else, it's in the source.

### 8168's flags

None comes nearer. On zlib, where only the compiler differs, every
documented code generation flag, and the back end's own through `/d2`
(`noblend`, `p6gj`, `loopopt`, `Loop0` to `Loop255`, `nolock`, `bzalign`,
`ehopt`, `noehopt`, `basic`, `ide`, `vol1`, `A1`, `off`, `stkfill`,
`fastcap`, `cap`), give 21 matches or fewer, and most don't change the
code. On `src/`, where plain `/O2 /Oy-` gives 1,751 of Lost Souls'
functions, the documented flags and `noblend`, `p6gj`, `loopopt`, `Loop32`,
`nolock`, `bzalign`, `ehopt` and `noehopt` give as many or fewer; `/G6` has 7
that it hasn't, `/Oa` one, but they lose 786 and 129.

The exact compiler would turn those estimated 3,460 into all 4,714, and
zlib's 21 into 39: it would let the bytes decide for the larger functions,
where now they rarely can. `tools/get_vc6.sh` takes a copy of `VC98` as it
does the disc's.

## The pairs

Which function, vtable and global of Lost Souls is which of the first
game's. `make pairs` (tools/pair.py, 4 minutes) reads both executables and
both maps and writes, into `config/lostsouls/`:

| file | what | lines |
|---|---|---|
| `pairs.tsv` | functions and vtables | 8,688 functions of the first game's 8,867, 405 vtables |
| `pairs-data.tsv` | globals, constants, strings | 7,421 |
| `pairs-elsewhere.tsv` | places where a function names something else than its names' pairs | 1,719 |
| `pairs-read.tsv` | what was read by hand, "no" too; goes before anything else | written by hand |

`make pairs-symbols` carries the first game's names over into
`config/lostsouls/symbols.tsv`, `make pairs-check` (part of `selftest`) checks
the files' form, and `make pairs TEST=1` measures the methods.

**How.** First the bodies that are the same and found once in each game, and
the functions that alone use a string. From those, again and again: what
aligned calls and addresses of paired functions name, the aligned slots of
paired vtables, and what lies between the same neighbours. Each candidate is
scored, and is taken only if it's well above every other: a tie stays without
a pair. Then every pair is weighed against its evidence again. Last come
functions so rewritten that their looks speak against them: if most of the
calls and slots of one have the other in Lost Souls and the other way round,
they're a pair by `place`. The column `how` says all that speaks for a pair,
`alike` how much of the instructions is the same.

**For a rename**, three things matter:

- *One function became two.* Lost Souls' texts are UTF-16, but files, keys
  and script strings are still bytes, so much of the string code is there
  twice. The pair is the version for bytes, where there is one, and what a
  caller uses now is in `pairs-elsewhere.tsv`: `caller, its pair, name,
  what it names now`. That goes before the other two files. The largest are
  the empty string 0x75a028 (0x77add0 of bytes, 0x77ade0 of UTF-16), the
  number to text 0x729dab (0x73b951, 0x736e3c) and the formatting 0x408c50
  (0x4675e0, 0x408f00). A line there with one place in a function that
  changed much can be two lines set side by side by mistake.
- *Two became one*: `folded`, where two of the first game's names share an
  address. 0x789d54 is another case, one that has two meanings: the member of a queue, and
  the races' records counted from 1, which is what `src/` means by it.
- *`place`* (57) says who it is, not that the code is alike. Read these
  before their C++ is trusted. Where Lost Souls split a function, the pair
  is the one that the callers call, though the body may be in another that it
  calls (0x476690, 0x46e880, 0x62c660).

**How sure.** The best test is 201 pairs that fifteen agents read while they
moved code to Lost Souls, run against `make pairs` with nothing read by hand:

| | right | wrong | without a pair |
|---|---|---|---|
| functions | 103 | 4 | 42 |
| data | 32 | 3 | 17 |

These are the hard cases, noted because an earlier version lacked them or had
them wrong, so the whole file is better than that. But the rule for `place`
was written after many of them were known, so for it this is no blind test. All
are in `pairs-read.tsv` now, "yes" or "no". Not every line there is a close
reading: some of the evidence is a likeness and paired neighbours, as it says.

Before those were in, 40 pairs were drawn by hand at random from the 2,248 that neither bytes,
strings, calls nor a reader vouch for (12 of the 91 by order alone, 8 of the
594 with the same globals, 8 of the 1,396 by a vtable, 12 of the 167 by
place): none wrong. That allows for some 7% wrong among them, at 95%. Four long
ones were read only in part, and the 12 by place by their callers and what
they name, not line by line.

Pairs that bytes or strings give, held out and found again by one method alone,
are the easy ones: the calls gave 1,118 the same and 1 other, the order 1,315
and 1, the vtables 69 and 0.

Errors sit in rows of small functions that differ in one number, where Lost
Souls has more of them or another order: the window messages, the script
natives' registering, the makers of the kinds. Look there first.

**Without a pair**: 179 of the first game's functions, 102 of which `src/`
names. They're mostly static initializers of constants that are gone, methods
that are inlined now and rewritten parts of the renderer. Of the `DAT_` names
in `src/`, 117 have none.

### The fields

`make shifts` (tools/shifts.py) follows the object through the paired
methods of each class and compares the displacements:
`config/lostsouls/shifts.tsv` has where each run of fields went, with how many
places say so and how many speak against it. 288 classes, 377 runs. `make shifts
AT=ADDRESS` shows one function's, side by side.

## The comparing tools

`MOON_GAME=lostsouls` works for `tools/fcompare.py`, `tools/progress.py`,
`tools/vtable.py` (once `config/lostsouls/classes.tsv` exists) and
`tools/equivcheck.py`. The names in `src/` carry the first game's addresses;
`game.here()` looks them up in `config/lostsouls/pairs.tsv` and
`pairs-data.tsv`, and a function without a pair isn't compared.

```
MOON_GAME=lostsouls make hook-objects    # src/ compiled, build/lostsouls/hook/obj/src/
MOON_GAME=lostsouls make compare OBJ=build/lostsouls/hook/obj/src/counted.obj V=1
MOON_GAME=lostsouls make equivcheck FN=FUN_00572340 V=1
MOON_GAME=lostsouls make progress        # what the first game's done functions pair with
```

## Running it

`MOON_GAME=lostsouls` works for `tools/run.py` and the harness, as in
docs/RUNNING.md and docs/HOOK.md. Its prefix is the first game's with
`-lostsouls` after it, its run directory `build/lostsouls/run/`; either can
run beside the first game.

```
MOON_GAME=lostsouls make hook                       # build/lostsouls/hook/, the hook DLL
MOON_GAME=lostsouls tools/run.py start --hook       # shot, key, move, click, stop as ever
MOON_GAME=lostsouls make replay-check               # eleven games, each played twice, tick for tick
MOON_GAME=lostsouls tools/replay.py check --window  # the same, drawn by the graphics card
```

- Its window's title is `Lost Souls 2.1`, its key `Software\Reality
  Pump\LostSouls\BaseGame`. The values under it are the first game's.
- Direct3D and OpenGL (`--renderer opengl`) both work, on Xvfb and in
  gamescope. The menus, a skirmish, the Lunar Corporation's first mission
  and the tutorial have been seen to run.
- **The clock.** The first game's overflow (docs/HOOK.md, "The clock") is
  here too, in the same functions (0x70aa60 and 0x70aa70 here). On our CPU
  a skirmish without the hook DLL was lost within half a minute, and the menu
  kept nine cores busy on Xvfb, where with the DLL it takes 0.4 of one.

### The hook DLL

The loader and the DLL work as in the first game, with a table of its own,
`config/lostsouls/hooks.tsv`, which `tools/hooktable.py` writes:

- `hooktable.py check` runs equivcheck on every function that doesn't match
  and has no verdict yet for its code as it is.
- `hooktable.py write` puts in what matches, what equivcheck agrees on, and
  the two fixes of the clock. It leaves out what equivcheck disagrees on or
  can't run, what it reached under 60% of the blocks of (unless
  `config/lostsouls/proven.tsv` says what else proves it), what uses a name without a pair, and what
  `config/lostsouls/hooks-out.tsv` lists with its reason.
- An equivalent's note says how its code differs, from `--notes` or as the
  table had it. With no such words it differs only in registers, what's kept
  on the stack and the order, which `write` measures: it says `other
  instructions` where that isn't so. It never cuts words off: with some over
  92 characters it writes nothing and lists them (`make hooktable-test`).

`config/hooks.tsv` is the first game's table, by its addresses: what was
played in it up to the tag `e2150-baseline`, from which its hook DLL is built.
Here the tools only look up addresses in it (`fcompare.py`, `shifts.py`,
`equivcheck.py`). It gets no new rows: about 640 functions that `src/` has
beside those were written or cut out for Lost Souls since, and compared and
played only there. A row goes when `src/` no longer has its function.

- **Names.** `FUN_`, `DAT_`, `Class_` and `Type_` carry the first game's
  addresses, which the pairs translate; `LS_`, `LSDAT_`, `LSClass_` and
  `LSType_` carry Lost Souls' own, for what only it has. `field_` names are
  Lost Souls' offsets. Texts are UTF-16 there: `WideText` is their
  string, and `ByteText` the one of bytes, which files, keys and scripts
  still use. A function bound to the other kind's twin is the likeliest way
  to break a game: two such pairs stopped three of the first five below.
- **Addresses.** `config/lostsouls/pairs-hand.tsv` has the 141 names the DLL
  uses, with the evidence for each. `pairs.tsv` and `pairs-data.tsv` have them
  all, the same.
- **The probes**, `config/lostsouls/probes.tsv`: the same 12 calls, found in
  the paired functions.
- **The structures** the trace reads moved. `hook/world.cpp` checks each
  field's place when it's compiled (`PLACED`). The object's base class lost two
  fields of 4 bytes, the unit's gained a byte and an `int`, the building's an
  `int` before +0x1a4, and the player gained two words at +0x3e and a
  container before +0xfc.
- **Kinds of buildings** from 0x1e on are one higher, so money is held in
  kinds 0xb and 0x20.
- **0x52b390** gives a fifth number.
- **Commands** are numbered otherwise: a move is 0x7 in both, but a building
  is 0x20 (0x1c in the first game), production 0x12e (0x105), and research
  0x152 (0x116).

The frames' captures work, with scenes of Lost Souls' own (docs/HOOK.md,
"Frames").

The input by frame (`ui`, below) and the recordings (docs/HOOK.md,
"Recordings") work here too.

### The script functions registered

`ScriptNatives_RegisterAll` (0x6e8190, 118,559 bytes, `src/scriptregister.cpp`)
is in the table by `make register-check`: ours makes the same 5,144 calls with
the same arguments (1,346 natives) and 20 writes, in the same order. All 1,188
functions it names are written, and all but one are in the table (0x479fc0 is a
bare `ret`). All eleven games play with it.

### The game `ui`

The skirmish by mouse and keyboard (`config/lostsouls/replay/ui.input.tsv`),
7,300 ticks: the design, research, alliance, save, load and options dialogs,
building, producing, groups, a platoon and the statistics. With 7,980
functions ours and with the original's it agrees in every tick, also after its
save is loaded; it calls 3,344 of them.

A listed function of ours calls the probe that its original has on a call
(tools/hook.py, `probed_calls`): the original's own call doesn't run any more.

`replay.py crossed` loads the save that the original wrote in a game with ours,
and the other way round, and each its own as a control: all agree for `save` and
`savelc`, but for one random generator that no save holds.

### The eleven games

`skirmish`, `lc`, `tutorial`, `save` and `savelc`, with orders in
`config/lostsouls/replay/`. The skirmish is on the menu's first map with its
own starting conditions, a builder a side: ours builds a power plant, researches
and drives off, and the computer builds its base. Each was played twice, for
2,400 ticks at four times the speed, on Xvfb and in gamescope: they agree in
every tick, also after a save is loaded, and a skirmish on Xvfb agrees with one
in gamescope. Two saves of one game differ only in addresses and one or two
other bytes, as in the first game.

With all 7,980 functions of the table ours and with the original's (all but
the clock's fixes), these and the six below agree in every tick, also after the
loads, and the saves differ as two runs of the original's do.

Six more are played by input, frame by frame (docs/HOOK.md, "Input"):

- `ui`: the skirmish through its interface (above).
- `ui2`: the console, a defeat, the menus after it, a campaign's start.
- `battle`: two armies of every race's units, weapons and buildings, set on
  each other, with mines, aircraft, money into the transporter, and a save in
  the fight loaded again. The console makes them out of `battle.ours.con` and
  `battle.theirs.con`, which the harness puts in the run directory before the
  game starts: the game only finds the files that were there by then.
  `NewOne x, y, angle CHASSIS # WEAPON@SMALL_ONE` makes a unit for the player
  whose turn it is (`SwitchToPlayer`), without ammunition until `IDKFA` fills
  up what's selected.

- `battle2`: what `battle` leaves out: the transporters that carry a vehicle, a
  builder's bridge, artefacts, artillery, earthquakes, capture, and a save
  loaded again.
- `battle3`: supply depots and the vehicles that bring ammunition, a mine and a
  harvester, minelayers' areas, lines and points, repairers' modes, a tunnel's
  entrance and a tunnel dug below it, a pair of teleports, and a save loaded
  while that goes on. The console's `camera` brings the view back to the
  surface; Tab goes below. An area is two clicks, not a drag. An entrance the
  console makes has nothing below it: a builder's has. A supplier works for a
  depot once it's selected and the depot clicked.
- `mission`: a mission of the Lunar Corporation's campaign played to its end.
  `mission.tsv` sends the player there, the console's cheats take the enemy's
  base away, the script sees its goals reached, and the button that ends it
  shows the statistics. The next is chosen on the globe, saved and loaded.

They last 7,300 (`ui`), 5,000 (`ui2`, `battle`), 3,900 (`battle2`), 4,400
(`battle3`) and 2,800 ticks (`mission`). The eleven games call 4,565 of the
7,980 between them; a recorded skirmish of 117,955 ticks (docs/HOOK.md,
"Recordings") calls 132 more. The others have only been run by equivcheck, or
match.

**A function's address.** 0x547f50 (`FUN_00547ba0`) and 0x548120 give the
function that says how high the ground is, and 0x548020 and 0x548200 compare
that with one's address, 0x564ad0. With some of them ours and some not, it's
never equal, and what floats lies 32 too high. `hooks-together.tsv` lists such
groups, which are in the table together or not at all: `hooks-check` refuses
half of one, and any other comparison with a listed function's address. A
bisecting by `--hooks-off` mustn't cut one in two either.