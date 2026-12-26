# The hook DLL

Our decompiled functions run inside the original game: the hook DLL
points each one's original at ours, so the game keeps working while
it's replaced function by function (docs/ROADMAP.md, phases 2 and 3).

Slots' numbers count from 0, and a field's offset is given as `+0x24`.

```
make hook                       # build/lostsouls/hook/e2150hook.dll and e2150load.exe (VC6 under Wine)
make compare OBJ=build/lostsouls/hook/obj/src/winmain.obj   # our functions against the original's
tools/run.py start --hook       # the game through the loader (docs/RUNNING.md)
tools/run.py start --hook --hooks-off dispatch_waiting_messages   # one function left the original's
tools/run.py start --hook --trace build/lostsouls/run/a.trace  # the probes on (tools/trace.py reads it)
E2150_WATCH=757134 tools/run.py start --hook         # who writes a global: build/lostsouls/run/watch.log
```

## The pieces

- **`src/`**: our C++ for the game's own functions, compiled as the game
  was (`/O2 /Oy-`, `__cdecl` unless a function says otherwise; the
  original's `ret N` tells). It defines no global of the original:
  `src/globals.h` declares the ones our code uses, each once.
- **`config/hooks.tsv`**: the functions the DLL replaces, one line each,
  with their status. `match` means VC6 compiles ours to the original's
  bytes (`make compare`). `equiv` means it doesn't but behaves the same,
  with the reason in the note. `fix` means ours deliberately differs, to
  fix a bug in the original that the port has to fix too; the note says
  which. Every function `src/` defines is listed,
  and every listed one is in `src/` (`make hooks-check`).
- **`hook/hook.cpp`**: the DLL. At load it checks the executable's time
  stamp and writes a `jmp` to ours over the first five bytes of each
  listed function. `E2150_HOOKS_OFF` (names, comma-separated, or `*`)
  leaves those the original's, to bisect a regression one function at a
  time; `!NAME` keeps one ours even so (`*,!game_clock`). The DLL reads
  up to 1023 characters of it: a longer list turns nothing off, and
  `hook.log` says so. `@FILE` reads the list from a file, of any length;
  tools/run.py does that by itself for a long one. `E2150_HOOKS_ON` is how
  many must stay ours: with another number the DLL refuses to load, and so
  does a name that isn't in the table. `hook.log`, in the game's directory, lists what was
  done, and how many functions are ours. `E2150_SPEED=N` runs the game's
  time N times as fast ("Probes" below).
- **`hook/load.cpp`**: `e2150load.exe [ARGS]` starts `LostSouls.exe`
  beside it, suspended, loads the DLL into it from a thread of its own,
  then lets it run. It waits for the game and returns its exit code.
- **`config/probes.tsv`** and **`hook/trace.cpp`**: the replay harness's
  probes ("Probes" below); **`hook/orders.cpp`** gives orders by tick
  ("Orders"), and **`hook/world.h`** is the harness's view of the world's
  grid, only what the probes read or call. Its commands, counted objects,
  units, levels and grid are `src/`'s (`src/command.h`, `src/counted.h`,
  `src/unit.h`, `src/player.h`, `src/array.h`).
- **`hook/watch.cpp`**: watchpoints, for finding who writes a global
  ("Watchpoints" below).
- **`tools/hook.py`**: compiles `src/` and `hook/` with VC6
  (`tools/vc6.sh`), writes three objects of its own, and links.

## What is compiled again

`make hook` and `tools/port.py` compile a file only if something its object is
made from changed: the file, a header it can include, the flags, the compiler
(`tools/objcache.py`). Dates don't count, only contents. So a header has only its
users compiled again, and a changed name in the names' tables nothing by itself:
the address names are put into VC6's object again.

Objects are shared by all worktrees, in `~/.cache/moon2510/objects`
(`$XDG_CACHE_HOME`; `MOON_CACHE=DIRECTORY` for another place). `MOON_CACHE=off`
does without: to have everything compiled, set it and delete the objects'
directory in `build/`. The cache keeps to 10 GB (`MOON_CACHE_GB`), the longest
unused go first, and it can be deleted at any time. `MOON_JOBS` says how many
files are compiled at once.

## One queue

Games, links, the hook's build, the linters and the checks that run many jobs
(`-j`) wait for their turn in a queue that the machine has once, for every
worktree and whoever started them. Side by side without it, they only slow each
other down. The tools do it by themselves (`tools/heavy.py`): there's nothing to
remember, only a line when there is a wait, which says what runs meanwhile.

    heavy: game ui: waits for its turn, 2 before it; there run: port.py link (w-x, 12 s), ...

- `tools/heavy.py` shows what runs and what waits. `tools/heavy.py run --threads
  4 -- COMMAND` puts anything else in it.
- A turn is for some of the machine's threads, seven eighths of which are given
  out: 2 for a game, 4 for a build, 8 for the linters, `-j`'s for the others.
  `MOON_QUEUE=N` for another number (on a machine of which only a part is
  yours), `MOON_QUEUE=off` for no waiting. A desktop that keeps some for
  a game its owner plays makes it fewer, for as long as that lasts. CI has no queue.
- First come, first served, but for the linters, which take minutes: together
  they have at most half of the threads, and one that waits for another holds
  nobody else up. What a tool with a turn starts goes by that turn.
- A turn is a locked file in `~/.cache/moon2510/queue`: a program that dies
  gives it back.
- A limit on a tool's time (`timeout 600 ...`) counts the waiting too.

## Binding to the original

Our code calls the original's functions, reads its globals and calls
Windows the way the original does, by name. `tools/hook.py` binds each
name the `src/` and `hook/` objects leave undefined to an address, in
`build/lostsouls/hook/obj/orig.obj`, as COFF absolute symbols:

- `__imp__F@N` (a call into Windows) is the executable's own import slot
  for `F`. Our functions call through the game's import table, as the
  originals do, and the DLL needs no import library for them.
- A name in `config/symbols.tsv` is its address there.
- A C runtime or zlib function (`malloc`, `memcpy`, ...) is where
  Ghidra's Function ID found it, from `build/lostsouls/map/functions.tsv` (`make
  map`): `config/symbols.tsv` leaves those names out.
- A `FUN_`/`DAT_`-style name is the address it ends with, and
  `Class_<address>::vftable` is that class's vtable, at its address.
  The build and `make hooks-check` refuse a `::vftable` whose address
  isn't a table of code addresses that some code stores.

Anything else stops the build. There are no addresses in `src/`: they
live in `config/`.

A call to one of the original's functions is a relative relocation, and
VC6's linker resolves one to an absolute symbol as if the symbol were
relative to the image base: the call lands 0x20000000 too far. So a name
our code calls gets a thunk instead, in `build/lostsouls/hook/obj/thunks.obj`: six
bytes, `push` the original's address and `ret`, with no relocation and no
register touched. Names only read, written or pointed at (data, and
function pointers in tables) stay absolute symbols. A function our code
both calls and takes the address of gets the thunk's address as its
pointer, which only matters to code comparing function pointers.

The original's C runtime is the only one: the DLL links no CRT
(`/NODEFAULTLIB`), so `malloc`, the string functions and the compiler's
helpers (`__ftol`) are the game's, bound like any other function. The
heap is shared. `hook/` itself uses only Windows. The one name a runtime
would define that isn't a function is `_fltused`, the mark VC6 leaves on
code with floating point; `hook/hook.cpp` defines it, since the FPU is
already set up by the game's runtime.

Calls from our code to absolute addresses can't be relocated, so the DLL
has a fixed base (0x20000000) and no relocations. If something else held
that range, the load would fail and the loader would say so. A function's
jump needs five bytes, so a shorter function can be listed only when
padding (`nop`, `int3`) follows it. The
executable has no relocations either: it always loads at 0x400000.

Our functions call each other directly, not through the original's
entry. So `E2150_HOOKS_OFF` turns a function off for the game's callers
only, not for ours.

## The table's rows

`tools/hooktable.py` writes `config/hooks.tsv`:

- `hooktable.py check` runs equivcheck on every function that doesn't match
  and has no verdict yet for its code as it is.
- `hooktable.py write` puts in what matches, what equivcheck agrees on, and
  the two fixes of the clock. It leaves out what equivcheck disagrees on or
  can't run, what it reached under 60% of the blocks of (unless
  `config/proven.tsv` says what else proves it), and what
  `config/hooks-out.tsv` lists with its reason.
- An equivalent's note says how its code differs, from `--notes` or as the
  table had it. With no such words it differs only in registers, what's kept
  on the stack and the order, which `write` measures: it says `other
  instructions` where that isn't so. It never cuts words off: with some over
  92 characters it writes nothing and lists them (`make hooktable-test`).

A listed function of ours calls the probe that its original has on a call
(tools/hook.py, `probed_calls`): the original's own call doesn't run any more.

**Two kinds of text.** Texts are UTF-16 (`WideText`), and `ByteText` is the
string of bytes, which files, keys and scripts use. A function bound to the
other kind's twin is the likeliest way to break a game: two of them once
stopped three of the games below.

**The structures the trace reads.** `hook/world.cpp` checks each field's place
when it's compiled (`PLACED`).

**A function's address.** 0x547f50 and 0x548120 give the function that says
how high the ground is, and 0x548020 and 0x548200 compare that with one's
address, 0x564ad0. With some of them ours and some not, it's never equal, and
what floats lies 32 too high. `hooks-together.tsv` lists such groups, which are
in the table together or not at all: `hooks-check` refuses half of one, and any
other comparison with a listed function's address. A bisecting by `--hooks-off`
mustn't cut one in two either.

**The natives' registration.** `ScriptNatives_RegisterAll` (0x6e8190, 118,559
bytes, `src/scriptregister.cpp`) is in the table by `make register-check`: ours
makes the same 5,144 calls with the same arguments (1,346 natives) and 20
writes, in the same order. All 1,188 functions it names are written, and all but
one are in the table (0x479fc0 is a bare `ret`).

## So far

`dispatch_waiting_messages` (the message pump WinMain runs every frame) and
`show_main_window` (`ShowWindow` and `UpdateWindow` on `g_hMainWindow`; a
`__stdcall`, as its `ret 4` says) match byte for byte. Through the hook
DLL the game starts, reaches its menus and takes input. A temporary marker
in our pump confirmed that ours is the one that runs.

`allocate_cleared` (`src/memory.cpp`), the game's allocator over the C
runtime's `malloc`, which clears what it allocates and has 628 callers,
matches byte for byte and plays the same (`make replay-check`).

`hash_ignoring_case` (`src/strings.cpp`) is the hash of the game's table of
strings by key (`DAT_00a89d4c`, where 0x705b30 puts the language table's
texts and 0x7054b0 looks them up): each character lowercased by the C
runtime's `tolower` (0x737326, now named in `config/symbols.tsv`) and
added to 33 times the hash so far. It's `__stdcall` (`ret 4`), matches
byte for byte, and plays the same.

### The script natives

`src/scripterror.cpp`: the 16 `ReportScriptError_*` functions, through
which a native reports being called without its object. Each prints one
of the original's messages on the game's console (`print_console`), and
they're `__stdcall`. `ReportScriptError_X2` is given three more arguments
than its message prints and passes them on, which matching keeps. All 16
match byte for byte. The replay check doesn't run them: with a watchpoint
on the console's write position (`g_next_character_x`), the only write in 1200
ticks was the console's reset.

`src/natives_player.cpp`: 22 natives for players (`AddMoney`, `GetMoney`,
`GetRace`, `GetNumber`, the military units limit, the scripts' data,
`EnableResearch`, `EnableBuilding`, the starting points, `ChooseEnemy`,
`SetEnemy`, `SetNeutral`, `AIEnableFeatures`, ...) and the 9 methods behind them that are a line each. They're the first code typed on the
game's classes (`src/player.h`):

- `Player` is a player for the whole game (0x22c bytes). Its slot
  6 (0x46e640) sets its number, race and name and makes, for each of the
  four levels, a `PlayerPart`. `GetName` gives its name's characters
  (`name_characters`: +0x18's text, from +0xc) and `SetName` sets it
  (`set_name`) to the string table's copy of the script's text
  (0x7054b0, which adds a text it doesn't hold yet).
- `PlayerPart` is a player's part in one level (0x2cc bytes), the
  object the player natives get. `set_player` gives it its player (+8)
  and the player's number (+0x1c, `GetNumber`'s); `AddMoney`'s method
  (0x4c9920) sits among its constructor and vtable slots.
  `set_level` gives it its level (+0xc) and that level's index
  (+0x10).
- `Level` is a level (0x1c4 bytes; 0x46a400 makes one with
  `construct` and 0x46a820 puts it in `g_levels`). Its +8 and +0xc
  are its left and top edges, and from +0x6c the players' 16 starting
  points, 8 bytes each (`GetStartingPointX` and `Y`).
- `PartAi` is what the part's constructor makes at +0x12c (0x2cc
  bytes, `construct`). `ChooseEnemy` sets its +0xec to a player's
  number.
- `g_players` holds the 16 players by number.
- `SetEnemy` and `SetNeutral` make a command (`UnitCommand`,
  `src/command.h`: from the commands' pool, 0x462dc0, constructed by
  0x457550 with its type, 0x11d or 0x11e) holding the two players'
  numbers, have the player's part carry it out (`carry_out_player_command`, which
  dispatches on the type), and release it. The command derives from the
  game's counted base, `CountedObject` (`src/counted.h`: its bits at +4,
  its references at +8), whose release the game has inline everywhere:
  the last calls slot 5 while bit 0 is set, then the deleting destructor.
  A class deriving from it declares only the slots after the base's,
  since its own functions in the base's slots are called through the
  base's names.
- `AIEnableFeatures` sets or clears bits of +0x1c4 of the AI object
  (`PartAi`), all but bits 0, 2 and 3, while `g_ai_natives_work` is
  set.

`src/natives_mission.cpp`: 14 natives on what a level's script gets as its
own object, `Mission` (0xb4 bytes, `src/mission.h`; constructors
0x592fb0 and 0x5931d0): `GetPlayer` (the parts of its level's players, by
number, from +8), `GetWorldNum` (its level's index), `SetTimer` (eight
timers from +0x94), `EndMission`, the goals (`EnableGoal`,
`SetGoalState`, `GetGoalState`) and the points (`PointExist`,
`GetPointX`, `Y`, `Z`), the two `EnableEndMissionButton` (bit 0 of
+0x7c; `_872` also sets `EndMission`'s word), and one native with no name
that passes its arguments on (0x5935e0). Also the player's part by level
(`Player::part_in`, 61 callers).

`src/natives_count.cpp`: the overloads of `GetNumberOfBuildings` and
`GetNumberOfUnits` with three integers (`_456`, `_459`), which count
nothing: they report a missing player and return 0. Also the two that count
a player's buildings:
- `_458` returns how many buildings the part's list (+0x2c, through
  `buildings_slot`) holds.
- `_457` counts the buildings of one kind, and the buildings each one
  carries. It's an equivalent, not a match: VC6 8168 puts different values
  in registers (`config/hooks.tsv` has the details).

The list is `ObjectArray` (`src/array.h`). It's the game's array of
counted references, the shape of MFC's `CArray`: elements (+4), count
(+8), room (+0xc) and step (+0x10). The part makes it when it adds its
first building (0x4cc4d0). A walk over it lets go of the elements that are
no longer live as it meets them: `next_live`, and inside it `remove_at`
(MFC's `RemoveAt` with a count of one: each element released by
0x4048d0, out of line, then the rest moved down). The buildings are
`Building` (`src/building.h`, 0x2f4 bytes, deriving from the units'
`CActive`): their kind at +0xfc, the buildings they carry in an
array of their own at +0x158.

`GetNumberOfUnits_542` counts the player's units on the grid. It visits
the cells the player's level covers, skips the ones where the player's
byte in `g_object_counts_by_cell` (by cell, 16 players) is 0, and walks each
remaining cell's array (`g_cells`, 64 by 64). It counts the objects
whose kind (slot 0) has the bits 0xc00101 and whose slot 38
(`player_part`) gives the player's part; the original tests the kind
again after the owner. The cells' arrays are `CellArray`, the same
template as the buildings' with another element type, and their users
have the release inline. It's an equivalent: two loads and an address's
operands are in another order. `_460`, with a mask of the kinds asked for,
matches. The walks are `src/lists.h`'s.

`src/natives_command.cpp`: the 81 `Command*` natives, written by one
template in four forms. Each checks that the object it's given is a unit
(the counted base's slot 0 gives an object's kind, and a unit's has the
bits 0x101), makes a command of its type, puts its parameters in, gives it
to the unit through slot 377 and releases it. The forms:
- no parameters (`CommandStop`, the `CommandUserNoParam`s);
- a point, its x, y and z as the command's first three bytes
  (`CommandMove`, the `CommandUserPoint`s);
- a target, held at the command's +0x24 (`CommandAttack`, `CommandEnter`,
  the `CommandUserObject`s);
- six integers, of which only the last three are kept, as a point (the
  `CommandUserLine`s, `DoubleLine`s and `Area`s).

They're the first code on the units:
- `src/unit.h` declares the chain from the counted base to
  `CActive`, the class that adds slot 377, with
  `tools/vtable.py`. Only `CActive` and the classes deriving from
  it have that slot.
- The command's layout is from its constructor (0x457550) and destructor
  (0x457500): six parameter bytes from +0x10, a dword at +0x18, two words
  set to -1 at +0x1c and +0x20, and the target at +0x24, released by the
  destructor.
- Storing a counted reference (`hold`, `src/command.h`) is inline in the
  game, like releasing one: the new reference is held, then the old one
  released.

`src/natives_unit.cpp`: 215 of the unit scripts' natives, the ones that
only call a slot of the script's unit. A unit script's natives get the
unit as a hidden first argument (registration flag 0, docs/SCRIPTS.md):
- If the unit is 0, they do nothing, returning 0 where they return a value.
- Otherwise they call one slot with their arguments and return its value.

They have no names: none of them reports an error, so they never print
their script name. A binding's types list starts with the native's return
type (-8 is void), then its arguments'. That's the evidence for typing the
slots they call in `src/unit.h`: an argument or return of the script's
object type (-c) becomes `CountedObject *`, and three slots whose value
the natives cut to 16 bits return `WORD`.

Most of them were generated by one template, from each native's code and
binding, by a script kept outside the repository. Five needed a variant:
- four (`IsMoving_73`, 0x4b6ca0, 0x4b7160, 0x4b71f0) return 0 first, and VC6
  keeps that order;
- `MoveToObject` also tests its object argument.

Five more of the unit's natives read its own fields: bits of `field_4`,
and three 16-bit words the constructor (0x478200) clears, at +0x24. The
words are one object, `Position`, after its constructor, which clears
them:
- 0x537a00 copies a unit's into one.
- Three natives (`GetPositionX_4`, `GetPositionY_3`, `GetPositionZ_2`)
  get them from slot 361 for some units, otherwise from 0x537a00, and
  return one part each, as the first three (`GetPositionX_67`, `_Y_52`,
  `_Z_51`) do.

The position is in `MapObject` (0x3c bytes), the root of all that's on the map.

Nine small natives elsewhere read or set one field or global:
- `GetMoneySentToOrbit_521`: the player's +0x88.
- `GetMissionTime` and `ResourcesLeftInMoney`: the mission's level's +0x40,
  and its +0x60 scaled by two globals.
- Three of the player's: its +0x130, and its AI's +0x140 and +0x1c4.
- Three registered without the script's object (flag 1): one returns a
  global, two set one.

Four more named ones, each with what it settles:
- `SetAlly`: the diplomacy command as `SetEnemy`'s, with type 0x11f.
- `ChangePlayer`: slot 394 of `CActive` takes the new player's
  part (and 1).
- `IsInWorld`: compares the unit's level's index with its argument.
  `level_index`, the inline loop over the levels, moves to `src/player.h`.
- `Snow`: hands its seven integers to its level's 0x56a790.
- `IsPointLocated_531`: hands the level's +8 to `PtInRect`, so the
  level's edges (+8 to +0x14) are a `RECT`. It then tests a cell of a
  per-cell table of players' bits, `g_unseen_cells`, in one of two layers
  (0 or 1).
- `CreateArtefact`: takes a layer, 0 or 1, as well, and hands its
  arguments to 0x4169a0.
- `GetUnit_1093`: returns the object at a point in a layer, from 0x548c10.
  It gives back the reference it got before returning the pointer. That
  release tests the object again before the deleting destructor, as
  `delete` would. VC6 8168 keeps that second test when the release is an
  inline member called on the slot (`give_up`, `src/counted.h`), and the
  function matches.
- `ShowArea` and `KillArea`: check a point in the mission's level and a
  layer, and hand them to 0x4d1d10 and 0x4d1170 with the level. They match
  with the `POINT` initialized as one and the level in a local.
- `GetScriptUnit_548`: asks the player (0x475170).
- 0x58a8b0: acts only for the player's part that `g_interface` gives
  (0x47ef60), and hands its arguments and its level's index to 0x5745f0.
- `GetUnitPlayerNumber` and 0x537fc0: a unit's player's number (from the
  part, 0x537cf0) and whether it's in a unit with a list (+0x6c).
- `Distance`: between two points, as 0x538270 counts it: the larger
  difference and half the smaller, each through 0x538250, taken by
  reference. `DistanceTo` calls a unit's slot 99, the same measure from
  its position (0x537910; a unit with a list's, 0x4c5560, from its first
  unit's).
- 0x5903d0, 0x590450, 0x590410, 0x590490, 0x590510 and 0x5904d0: each
  hands one of the AI's six arrays and an index below 32 to the AI's
  0x57af60. The arrays are at +0x14c to +0x1b0, every 0x14 bytes
  (`UnitListArray`, another of the counted arrays).
- 0x590fc0: sets the AI's +0x2a4 to a value above 200. 0x574510 sets a
  global.
- `Defeat`: works once per player, through the AI's bit 0 at +0x1c4. For
  the part the game object gives, it clears its mission's +0x78 (the
  level's +0x20 is its mission, made by 0x5931d0) and shows a text from the
  language table (the function pointer `g_look_up_function`). For other players
  it shows a text with the player's name. Each branch has its own string;
  VC6 merges their releases, as in the original.
- `Victory`: as `Defeat`, for the part the game object gives only. It sets
  the mission's +0x78 and only tests the AI's bit.
- `IsGoalEnabled`: grows the goals as `RegisterGoal` does and reads the
  goal's word that `EnableGoal` sets.
- 0x58a900: as 0x58a8b0, with eight arguments, to 0x5747f0.
- 0x58aa10 makes an object from six names (0x58abd0) and has the player's
  AI put it on the map at a point (0x585a50, tried twice). It returns the
  object if that worked and the object's bit 2 at +4 is set. It's an
  equivalent: the original takes a reference on the new object and gives
  it back at once with two stores, which VC6 8168 folds into one test.
  0x58a9d0 calls it with -1 as the last argument.
- `SetAIScript` (0x590550, 700 call sites): gives the player's AI a
  script to run. It builds the path from the AI players' directory, the
  name and the extension, with the string's inline assignment and appending
  (`ByteText::append`). It loads the script (0x6e55f0), makes a
  running copy for the AI's part (0x6e4c20), keeps the copy at the AI's
  +0x2c8 and runs its first tick (0x6e4ab0). The script classes are in
  `src/script.h`.
- 0x5743c0: makes a game string of its text, inline as the game's
  constructor from text does (`ByteText::make`), and hands it to the
  game object (0x48b1d0).
- Two more registered without the script's object: one sets a global, one
  calls 0x573830 with its last two arguments fixed.

Five unnamed ones pass their arguments on: four registered without the
script's object (0x573830 with the last three or four fixed at -1, 0x46ad10
and 0x573ee0 behind range checks), and one of the unit's that calls slot 79
with its argument and slot 40's value.

- The goals are an array class of the game's, `GoalArray`, embedded
  at +0x50: its elements (+4), their count (+8), the room for them (+0xc)
  and the step it grows by (+0x10); `set_size` sizes it (133
  callers). An element is 12 bytes: a counted string, then the goal's
  state and whether it's enabled. Each goal native grows the array to the
  goal and clears the new elements' words inline.
- The points are in the level's table at +0x178. `numbered_point` finds one
  by number and unpacks its x and y (from the level's edges), its bit 16
  (`GetPointZ`) and its bits from 17. Without the point, `GetPointX` and
  `Y` give the level's middle, which needs the level's right and bottom
  edges (+0x10, +0x14).

A class in `src/` keeps its `Class_<vtable>` name and declares its
vtable's slots as virtual functions named by the functions in them (their
parameters by size only, until known), so the layout comes out right; its
methods are address-named members, which `tools/hook.py` binds and
`tools/fcompare.py` places by the address in the name. Only the fields
our code reads are fields, the bytes between `unknown_<offset>`.

A class deriving from another declares only the slots after its base's,
since its own functions in the base's slots are reached through the
base's names, and the same name again would override a slot instead of
adding one. For a deep chain, `tools/vtable.py CLASS ROOT` writes the
declarations from the executable: each class from ROOT down to CLASS with
the slots it adds, their arguments counted from each function's `ret N`
(an `int` each until known), and a function that fills several slots
named again with `_s<slot>`. The units' chain is 363 slots deep with 72
distinct functions in the 357 after the counted base's (`tools/vtable.py
00746770 0075ac08 --base 0074c3a0=0075ac08`: `classes.tsv` doubts that
base, but `MapObject`'s constructor 0x478200 starts by calling the
counted base's, 0x715b90). Types are refined by hand for the slots our
code calls.

All of them match byte for byte. The replay check's skirmish calls 13 of the
natives (`GetPlayer` 714 times, `EnableResearch` 10, `EnableBuilding` 8, `GetNumber` 7,
`GetMoney` 4, `GetStartingPointX` 4, `GetStartingPointY` 4, `AddMoney` 3,
`GetRace` 3, `SetMoney` 2, `SetMilitaryUnitsLimit` 2, `SetTimer` 2,
`EnableMilitaryUnitsLimit` 1, `AIEnableFeatures` 4; and `part_in` 93 times; counted with run watchpoints, "Watchpoints"
below, on the original's addresses, so a method ours calls directly isn't
counted) and agrees over its 1200 ticks with all of them the original's.

### The game's string

`ByteText` (`src/string.h`) is one pointer to a counted buffer: the
references at +0, the room at +4, the length at +8, then the characters
and a 0. Copies share a buffer until one is written: assigning text gets
a buffer of its own first if this one is shared or too small. The game
has the assignment inline wherever it assigns. 0x715ff0, 0x7170d0 and
0x7160c0 make the buffers, and 0x735d24 frees the last reference's. A
string made in a function starts as a reference to the empty one at
`g_shared_empty_text` (`init`) and is let go at the end (`release`). These are
explicit calls, not a constructor and destructor, because a goal (an
element of an unnamed struct) holds one.

### The goals

The 127 `RegisterGoal` overloads set a goal's text.
- `RegisterGoal_1072` takes a key and looks its text up (0x7054b0).
- The other 126 format theirs, and a script generated them from their
  bindings (`src/natives_goals.cpp`). Each takes a format string and one
  to six more arguments, every one of them a string or an integer: all
  2 + 4 + ... + 64 combinations are registered.
- 0x716520 joins the format, looked up in the language table, and the
  arguments, up to a 0, into a local string. The integers are written in
  decimal first (0x73b951, radix 10) into 12-byte buffers.
- The goals grow to hold the goal, and the new ones are cleared, inline
  (`grow_goals`, `src/mission.h`).

All 126 compile to the original's code except the order of two operands:
the loop clearing the new goals stores to `[index+base]`, ours to
`[base+index]`. Seven ways of writing it didn't change that, so they're
listed as equivalents. `RegisterGoal_1072`, written with the same
`grow_goals`, matches.

### The formatted texts

`SetConsoleText2` and `SetConsoleTextCol2` have the same 126 overloads
each, and the same script writes them (`src/natives_console.cpp`). Each
formats its text the same way, then hands it, with
`SetConsoleTextCol2`'s colour, to a method of the object at
`g_interface` with the mission's level:
- `GameInterface`, in `src/game.h`, is made as a game starts.
- Its base, `SavedObject`, has a vtable and one word.

All 252 match.

### The views

`src/view.h` holds the views and their cameras:
- `g_views` holds up to three views (`View`, made by
  0x66b8b0), and `g_view_index` is the current one's index. 0x4034a0 gives
  a view by its index, with -1 for the current one.
- Each view has four cameras (`Camera`) and the index of its
  current one. A camera is a counted handle (`Counted`, a root
  with its references at +4) on a record in the array at `g_camera_records`.
  The record (`CameraRecord`, 0xcc bytes) holds the camera's level.

The natives on them, in `src/natives_view.cpp` and
`src/natives_briefing.cpp`:
- `CallCamera` brings the current view to the mission's level (0x6642f0).
- `AddBriefing_1071` takes a key. It adds the key's text to the mission's
  briefings (`FileNameArray`, an array of game strings at +0x64). Unless
  the current view's camera already looks at the mission's level, it
  brings the view there.
- The other 126 `AddBriefing` overloads format their text as the console
  natives do and add it the same way. They get the view through 0x4034a0.
  A script wrote them from their bindings, as it did the console's.

All 128 match.

### MFC's SetSize, inline

Where the game resizes an array of plain elements it has MFC's
`CArray::SetSize` inline (VC6's afxtempl.h), with `ConstructElements`
zeroing the new elements: a memset and then an empty loop of placement
news. That loop matters: without it VC6 8168 doesn't know the memset's
length is a multiple of four and adds a byte tail. `array_set_size` in
src/array.h is that code for any array class that names its `Element`;
0x5909f0 (an `Add` on the AI's array of words) matches with it.
It's `__forceinline`: VC6 8168 calls it out of line from a function that
has it three times (0x6126d0). `DestructElements` is `destruct_elements`: nothing for plain elements, so
their arrays compile as before, and a release for each counted reference
the array drops. The original's counted elements are a class of their
own, whose destructor (0x404990) its SetSize calls when emptying the
array; ours are pointers, so 0x590710, an `Add` on the AI's array at
+0x20c, is an equivalent.

The four `SetPointTo` natives grow the AI's arrays of positions
(`Position`, now in src/position.h) the same way. They're
equivalents: the original calls the constructor (0x4126d0) in two of
SetSize's three places and inlines it in the third. Ours calls it in all
three: with the constructor inline, VC6 8168 inlines it everywhere,
including the position natives, which call it in the original.

### The table of flag 1 natives

A global array object (vtable 0x758034, made at 0x5729b0) holds entries of
0x3c bytes (`MissionTableEntry`): two strings, a text by key, a word of bits,
a mask, and ten words. 0x573830 sets an entry, growing the table to it
first (0x573560). 18 natives registered without the script's object set
and test the entry's bits 4 and 5 (by index, or for every entry whose
mask matches) and read its other words. They all match, except the four
that loop over the entries setting a bit: VC6 8168 allocates their
registers differently in every form we tried, so they're equivalents.

### A unit with a list

The natives registered after the type at -0x21c (285 to 310) get a
`UnitList`, a kind of unit (0x160 bytes, constructor 0x4c1c10) with
a list of other units (`UnitListEntry`, 0x18 bytes each: the unit, counted,
and two shorts the natives read and set). 19 of them read the list, a
unit in it, or bits of +0x154, or call one of the class's methods or
slots. All 19 match. Three return the first unit's position (its
`Position`). With an empty list they return the class's own +0x138,
+0x13c or +0x140, and they read it even when they have no object.

The rest of its natives (slots 70 to 78, 85, 122 to 136 and 144 of a unit
in the list, by index or for all of it) followed. Those that take an
index or -1 for all of them test both inline, and VC6 8168 repeats the
return where the original jumps into the loop, so they're equivalents.
Two (0x4c6d70, 0x4c6cd0) test the index against the list before -1, so
their branch for all of it is never taken; they're written as the game
has them. An element copies and assigns with its unit held and releases
it when done (`UnitListEntry`'s copy, assignment and destructor, inline):
`SwapListUnits` swaps two.

### Every native

With these, every script native is in src/ but one: 0x479fc0, an empty
`ret` registered as native 6, a byte long, which has no room for the
jump. The equivalents among them are listed with their reasons in
`config/hooks.tsv`. The two other empty natives (0x479f90, 0x479fd0,
`xor eax, eax` and a return) are also slots of the units' vtables, so
ours run there too.

### The clock (a fix)

The game reads its clock only through `game_clock` (`rdtsc; ret`, three
bytes and padding) and measures the clock's rate, in kHz, in
`measure_clock_rate`. The rate goes in `g_clock_rate`, and the CPU's TSC flag
(CPUID 1, EDX bit 4, read by 0x70a930) decides whether it's measured at
all. The tick thread (0x40ad30) runs the simulation at
`g_ticks_a_second` = 20 ticks a second, one tick every
`g_clock_rate * 1000 / 20` counts. That product is computed in 32 bits. With
a TSC at 4.295 GHz or more it wraps: at 4.29997 GHz (a Ryzen 9 9950X3D) it
comes to 5.0 MHz, the interval is 860 times too short, and the simulation
runs as fast as the machine can. In a skirmish the in-game day passed in
about 27 seconds, money came in at 27 times the rate set, and the player
was defeated before the map had finished appearing.

Ours (`src/clock.cpp`, status `fix`) is the performance counter, and its
rate is the one Windows gives (`QueryPerformanceFrequency`, a few MHz).
Through the hook DLL the same skirmish keeps real time: one payment a
minute, as set, and no defeat. The port needs the same clock. The
original's behaviour on a slower CPU, where nothing wraps, is the same
apart from the counter's resolution.

### Entering scripts

`src/script.cpp`: what runs a script (docs/SCRIPTS.md, "Entering a
script"), 40 functions, all matching. The script's image and its arrays
(MFC's `CArray` shape, with their out-of-line `ElementAt`s, 0x5382c0 and
0x7153a0), the linker's native calls (0x6e67d0), events and states
(0x6e5ab0, 0x6e5af0), the reference count (0x6e4d10, 0x6e54c0, which
removes the script from the map of loaded scripts with MFC's `RemoveKey`
inline), the running copy (0x6e4c20, 0x6e4c90, 0x6e4c10, 0x6e47d0) and its
counted reference (0x6e4ce0, 0x6e4d40), the tick (0x6e4ab0), and the
calls of slots and events with 0 to 6 arguments (0x6e47f0 to 0x6e49b0).
On the owners' side: the mission's tick (0x593550) and events
(0x5c0da0 to 0x5c0e30), the campaign's tick (0x5733c0) and event 2
(0x574240), and the unit's copy, tick and events (`ScriptedUnit`,
0x536360 to 0x536480).

The loaders (0x6e55f0, 0x6e5b20, 0x6e6160, 0x6e6a20) and the copies' load
and save (0x6e4b10, 0x6e4ba0) read and write streams and the archives'
index, which come with the streams' decompilation; the descriptors'
readers (0x6e5f60 to 0x6e6130) are still the original's.

`src/unit.cpp`: the action a unit with a script is asked for
(`ScriptedUnit`, docs/SCRIPTS.md, "The units' slots"), 12 functions,
all matching: the four setters (0x5368c0, 0x5368f0, 0x5369a0, 0x5369f0),
the one that has slot 400 take the action up while the unit is idle
(0x536860), the state's and the action's getters and setter, and the
class's slots 81, 82 and 84 (`Wait`'s, `IsWaiting`'s, and whether no
action is asked for). The replays call 0x5368c0, 0x5369a0 and the
getters; the rest match but no replay reaches them. The +0x110 object
is a `HeldCounted`, whose assignment (0x5381c0) is still the original's.

### The streams

`src/stream.h`, `src/stream.cpp`: the streams every file goes through
(docs/FORMATS.md, "Streams"), 40 functions, 25 matching and 15
equivalent. The root (vtable 0x75ab28, its deleting destructor 0x70ee20
and close 0x70b6a0), the buffered base with its zlib arm (0x75ab30:
open 0x70b710, close 0x70b830, fill 0x70b900, empty 0x70c190, seek
0x70c100, zlib started again 0x70c4f0, and the reads and writes 0x70ba60
to 0x70c410), the file (0x75ab44: CreateFileA, ReadFile with its
`"\r\n"` handling, WriteFile, FlushFileBuffers, 0x70c5f0 to 0x70cbd0,
and the directories it makes, 0x70cbf0, a `__stdcall`), memory (0x75ab58,
0x70ccb0 to 0x70ceb0) and the file found through the index (0x75ab6c:
the constructors 0x70cf90 and 0x70d1d0, the destructors, the opener
0x70d460 and the close 0x70d6e0 that adds what it wrote to the index).
zlib (`src/zlib.h`) stays the original's; the index is the next section's.

The game's constructors and destructors are inline everywhere, and an
object the game makes must hold the game's vtables. So the classes are
`__declspec(novtable)`: VC6 makes no vtable of ours, and the inline
`construct()` and `destruct()` store the original's
(`set_vftable(this, &Stream::vftable)`), which VC6 schedules as
it would its own. The out-of-line copies (0x70b6a0, 0x70c5f0, ...) call
them. The slots a subclass fills are plain members named by their
addresses: the game's vtables call them.

The equivalents differ in block order and register choice; each one's
reason is in `config/hooks.tsv`. The file's read keeps the original's
slip: after a block it looks at the byte past the last one read for a
`'\r'` whose `'\n'` is in the next block.

### The index

`src/index.h`, `src/index.cpp`, `src/collection.h`: the index of names
every file is opened through (docs/FORMATS.md, "The index"), 13
functions, 5 matching and 8 equivalent. The object at `g_index`
(`NameIndex`, 0x78 bytes) is its builder's (0x70e3d0): the names
(+0, `NameTable`), the ids (+0x1c, `IdTable`), the files
that hold them (+0x38, `NameFileArray`), two arrays nothing fills
(+0x4c, +0x64) and the data directory (+0x60). The maps and arrays are
MFC's `CMap` and `CArray`, inline wherever the game uses them (their
`Lookup`, `RemoveKey`, `GetNextAssoc`, `operator[]`, `RemoveAt` are the
classes' inline members); the out-of-line pieces are MFC's helpers,
`__stdcall` as `AFXAPI` makes them (`HashKey`, `CompareElements`,
`ConstructElements`, `DestructElements`, `CPlex::Create`, in
`src/collection.h`), and three members the game calls: `SetAt` with
its value by value, the ids' `NewAssoc` (0x7154b0) and the
files' `Add` (still the original's). A name's entry
(`IndexRecord`) holds its id by a counted reference
(`ArchiveId`, on `Counted` in `src/counted.h`).

Decompiled: the builder (0x70e3d0: the registry's data directory and
search list, the program's own entry), the search (0x70f960, 0x70fbb0,
and the pattern match 0x70fd60, a member that doesn't use `this`), the
reader (0x70ff60), the lookup (0x70f120), an entry's assignment
(0x70e330), the id's text and back (0x714280, 0x714320, `__stdcall`
with the result through a hidden pointer; `sprintf` and `sscanf`) and
the two constructors of a file found through the index by a resource
string or an id (0x70d050, 0x70d220). The reader keeps the original's
quirks: when a file's header names an archive the index already has
(flag 0x40), or the file is read again, the stamp it is compared by is
never set (the stack's, in the original as in ours), and the builder
releases its buffer twice when the search list is empty.
`_stricmp`, `toupper` and `sscanf` are the C runtime's, named in
`config/symbols.tsv` from their code.

### The research queue

`src/research.cpp`: a player's research queue (`Player` +0x12c,
the shape of MFC's `CArray`, its entries `ResearchQueueEntry`), and its
research of a tick: 14 functions, 12 matching and two equivalent. The player's commands 0x116 to 0x118
(`carry_out_player_command`) queue an item after what it needs (0x470090), take one
out with what each of the player's parts paid for it given back and the
queued items that need it after it (0x470370, 0x470710), and hold one or
let it go on (0x470530); `AddResearch` takes the item researched out
(0x46fa10). An entry waits, is held, or is being researched (+4); the
queue numbers the ones not held from 1 (+0x28). The entry being
researched (the player's +0x140) is begun by 0x470a00, which spreads
what's left to pay over the twentieths of its time; a change in the
number of labs (+0x148) changes the rate times are taken at (0x470800,
a table of four by the labs).

Each tick (0x470b20, from the player's tick 0x46f740) the entry being
researched pays every 20 ticks and its time goes down by one; once the
time is out and it's paid for, it's done, and the next one ready begins.
A payment (0x470f00) comes from the player's parts in shares by their
labs on each level (+0x14c), in rounds while some part pays its share in
full, from the last level down or the first up by turns (+0x16c). A part
short of money pays what it has, with a message, and the entry waits
for the next payment (+0x164). Two of the console's cheats (`NobelPrize` and
`MyBrainIsFaster`) have research done at once instead.

The game has the pieces inline in each of them: the search for an
item's entry, the first entry ready to begin, the renumbering, and MFC's
`Add` and `RemoveAt` (`ResearchQueue::add`, `remove_at`). `RemoveAt`
keeps its `DestructElements` loop, empty for these entries: without it
VC6 8168 computes the removed entry's address after the count instead
of before. 0x470090 is the equivalent: in its inline search for the
first entry ready, the original addresses an entry as offset plus data,
where VC6 8168 has data plus offset. 0x470b20 is the other: VC6 8168
loads the queue's data pointer ahead of a store to the player before it,
the original after. The search for an item the player
has (`SortedNumberArray::index_of`) is a binary search with the items'
comparison, `__stdcall` (0x43ae10, `ret 8`).

### Diplomacy

`src/diplomacy.cpp`: the players' commands 0x11d to 0x120
(`carry_out_player_command` carries them out) and what they change, 8 functions, five
matching and three equivalent. A player (`Player`) keeps the
others by their bits (+0x30): its allies (+0x3c), its friends (+0x42,
itself and its allies, copied into each of its parts at +0x20), the rest
(+0x44), its neutrals (+0x46) and its enemies (+0x48). 0x4715e0, 0x471640
and 0x4716a0 move players into the allies, the neutrals and the enemies.

`SetEnemy`'s command (0x471700) and `SetNeutral`'s (0x471800) take back
an offer of an alliance between the two, and if they were allies change
the other's side too. `SetAlly`'s (0x471900) is an offer: a player whose
+0x4c is 2 (the computer's, in the skirmish) answers at once, any other
has it waiting (+0x70 the players it has made offers to, +0x72 and the
array at +0x74 those who have made it one, 0x471b90) until 0x120
(0x471a20) accepts or refuses it. The interface is told of each change
(0x491610).

The three equivalents have the offer's tests inline, where VC6 8168 keeps
the other player's pointer in another register than the original.

### The player's own functions

`src/player.cpp`: 35 of the player's small functions (0x46dde0 to
0x475170), 31 matching and four equivalent: its name, the production
records' changes passed on to each of its parts (0x471160 to 0x471240),
the map's cells it sees (`g_unseen_cells`, by its bit), the military units
limit and how much of it is used (+0x68, +0x6c), and the scripts' units
(`GetScriptUnit_548` and `_468`, +0x1ec). A part's +0x24 says whether it
is the base's (1) or the mission's (0): the transport's own code
(0x55c7b0) names its two commands so. The transport (`Transport`,
`src/transport.h`) is the player's +0x170; 0x474b20 calls it to a level
with the command 0x112, whose first byte is the level.

A slot holding a counted object and cleared to the null object
(`g_null_object_player`, 0) reads the null before it lets the old one go.

### The buildings

`src/building.cpp`: 125 functions (0x417f70 to 0x43ae10) of the buildings
(`Building`, `src/building.h`: 0x2f0 bytes, its entry's values
through `values()`) and of the arrays they use, 111 matching and 14
equivalent:

- Its points: those of its mesh's slots (0x41d540, 0x430660, 0x431730),
  and the nearest of four (0x41d660). The game's distance is the longer
  side and half the shorter.
- Adding it to its player's part and removing it, by its kind (0x41bf90,
  0x41c090): kinds 0x14 to 0x17 are carried by another building (+0x154,
  which has them at +0x158), and 0x1a, 0x22, 0x23 aren't listed.
- Switching it on and off (0x41d9b0, 0x41d8d0, 0x41beb0), and finding a
  source that reaches it (0x41f260, 0x4205b0, 0x420760) among the part's.
- A mine's tile and the loads left within 3 tiles of it (0x4236f0,
  0x4237b0), and its money: what's to go (+0x218), what it holds (+0x21c)
  and what's sent to base (0x423e20).
- Its production's queue (0x42f480 to 0x42f540, 0x42f330) and units
  (0x4317f0, 0x4333b0).

A list's walk that drops the objects no longer live matches when the slot
is read again at every use, with the live one returned from the middle of
the loop (`next_live`, `src/lists.h`); a copy of the array's pointer gives
other registers. A slot's object let go of through a member (`give_up`,
`src/counted.h`) keeps the second test of the pointer that `delete this`
makes; a function given the pointer can lose it.

The equivalents differ in registers (the walks: 0x4205b0, 0x420760,
0x41fb80, 0x41f260; 0x41ee50), in the order of their blocks (0x41beb0, 0x423ab0, 0x42f330, 0x41d8d0), in the stack
slots of two positions (0x41d660, 0x41d7d0), in where a `pop` goes
(0x421930) and in an AND that changes nothing (0x42ba40, 0x42bac0).

### A player's part in a level

`src/part.cpp`: 96 functions of `PlayerPart` (0x4c8810 to 0x4d0800),
a player's part in one level, 67 matching and 29 equivalent:
- its money (0x4c9790 to 0x4c9980): paid in and out by reason, each sum
  counted in the record at +0x134, and what the buildings of the kinds
  0xb and 0x1f hold added in;
- the commands to a player it carries out (0x4ca030): the research queue
  (0x116 to 0x118), the production records (0x119, 0x11a), diplomacy
  (0x11d to 0x120), money for an ally (0x122) and the transports' (0x124
  to 0x126); those to several objects are 0x4ca2b0's;
- its messages (0x4cbcc0, 0x4cbdf0), said if it's long enough since the
  same one was, some through the player's part that's shown;
- its buildings, vehicles and units with lists added and removed
  (0x4cc040 to 0x4cdd90), each told to the interface, the AI and the
  player.

`src/player.cpp` has 22 more of the player's, 8 matching: its tick
(0x46f740), a part made for a level (0x46e640, 0x46e7f0), its
labs added and removed (0x46fb90, 0x46fee0), the vehicles sent to its
buildings (0x471ce0 to 0x472e80), and its orders, paid for and sent once a
second when their ticks are over (0x473850 to 0x474760).

`src/lists.h` has the lists' code both have inline, and the buildings:
arrays of counted references, made with their first element and given back
once empty, whose walk (`next_live`) lets go of the elements no longer live
on its way. With its loop written as a `while` and the release nested
inline, VC6 8168 keeps the original's second null test, so 0x471c90 matches
now.

The equivalents: in most, the walk's index times 4 is in another register
than the original's and the other registers follow. The rest are registers,
the order of independent loads and stores, or a block laid out elsewhere;
`config/hooks.tsv` says which. In 0x472600 a shrinking never reached
releases through 0x4048d0 instead of 0x404990(0). 0x46e7f0 passes the base
on without masking it to a byte, and 0x4c8b80 stores only its low byte.

Left out: the part's constructor (0x4c7c30), its loader and saver, its tick
(0x4c8f70), 0x4ca420 to 0x4caa10, and the player's
0x4749f0 and 0x474d50, which index a travel-time table by level pair.

### The commands, the console and the setup

464 functions between 0x401000 and 0x469800, 444 matching and 20
equivalent:
- `src/command.cpp`: the commands (`UnitCommand`), made, copied, read,
  written and let go of; what the game knows of each type of command, a
  sorted array 0x4579e0 fills (`UnitCommandArray`); and the keys given to
  them (0x45adc0 to 0x45b600).
- `src/pool.cpp`: the 13 pools the small objects' rooms come from, 512 at a
  time, one template (`src/pool.h`) with a vtable for each size.
- `src/kinds.cpp`: the classes a saved game holds, each registered by its
  kind with a function that makes an empty one, and the classes' slot 0,
  which gives the kind.
- `src/console_commands.cpp`: the game's own console commands and variables
  (0x401030 to 0x404a10), registered by static constructors, and what they
  do.
- `src/objects.cpp`: the small map objects (0x45de70 to 0x463c00): what is
  put on another object, turns or runs for a time.
- `src/setup.cpp`: the constructor and destructor of WinMain's object
  (0x464b60, 0x464be0), saving under the last game's name, and the static
  objects' destructors.

A slot that holds an object has one idiom (`src/counted.h`): `start` as a
constructor makes it, `let_go`, and `clear`, which sets it to the null object.
They go through `give_up`, whose test of `this` compiles to the original's
second null test.

The equivalents: in most, the original keeps the stream each read or write
returns in a stack slot that nothing reads, which ours stores at another
point (`src/serial.h`). The others differ in registers (0x460240, 0x461180), or in the
order of the same loads or stores (0x404500, 0x40a7d0, 0x40a800, 0x40a830,
0x550120, 0x460a20, 0x464b60).

The comparer now takes a value such as the kind 0x400101 for a constant when
ours has the same bytes there without a relocation and nothing of the
original's is at it; data always counts as an address.

### The units' base class

`src/unitbase.cpp` has 126 of the functions of `CActive`, which the
buildings and the vehicles derive from (0x40be20 to 0x415d00), and
`src/unitroot.cpp` 37 around its own base `PlacedObject`, whatever stands
on the map (0x546a00 to 0x54c090). `src/unitbase.h` has what they hold.
Its strings (0x75eeb4, 0x75eee0, 0x75ef2c) call the unit's class `CActive`,
and two of its functions `Hit` (0x40dd90) and `HitByLaserWall` (0x40de70).

What they do:
- **Weapons**: four at +0x70 and four more objects at +0x80, put in place,
  let go of and found by index or by object. A weapon can hold one itself
  (its slot 27), so 0x40d520 numbers them by twice the place, one more for
  the inner one. Taking one out by object with index -1 finds its place and
  then uses -1 anyway (0x40d330, 0x40d630, and 0x5488f0 for the parts).
- **State**: the shield, by an entry of the group its values' +0x64 names
  (0x40d950, bought at 0x411a90 for the difference in cost); the
  temperature, which starts at the level's share of the most it takes; the
  electronics; the rank, from how many enemies it destroyed (0x410930, by
  0x75ee00's steps), whose hundredths add to the hit points. The
  Regenerate* natives' functions fill each up, the ammunition with the best
  its player has.
- **Damage**: a shield takes what it can (0x40dd90), then the armour its
  hundredths (0x54a340), then the hit points; a laser wall heats it.
- **Commands**: 0x40e620 takes the next of the ones at +0xdc, over again
  while bit 3 of +0xd8 is set.
- **Players**: who sees it, by bits, this time and the last (0x410300); a
  new player's part (0x40ff60, `ChangePlayer`), which moves its cell's
  counts (0x8ab280) over; the messages to its player.
- **The map**: whether a tile is in its footprint, a mask of 16 cells with
  its own corner in the top four bits (0x548b10), and that footprint set on
  the tiles (0x5477d0).

143 match. The 20 equivalents, with their reasons in `config/hooks.tsv`,
are mostly register choices: which register the null object goes through as
a slot is cleared, or a cell's place and the player's number. In four
(0x40d260, 0x411a90, 0x40e620, 0x411c40) VC6 8168 orders blocks
or two loads otherwise.

A slot let go of and cleared goes through `src/counted.h`'s `clear` and
`give_up`, on the slot itself: that keeps the second null test, which a
function given the pointer loses.

### The core library

What everything else calls, 112 functions, 91 matching.

- `src/strings.cpp` (23): the string's functions out of line: its
  constructor and destructor, the buffer to write to (0x7170b0 sets the
  length afterwards), formatting, joining, finding a character, trimming,
  taking parts, and a string read from a stream. `src/string.h` has the
  same steps inline, as the game does.
- `src/counted.cpp` (24): the counted bases (`CountedObject`,
  `SavedObject`, `Counted`, `CountedRoot`), the list of the
  classes a stream can make by their kind (`g_object_kinds`; 0x715e00 writes
  an object with its kind first, 0x715e60 makes one of the kind read), and
  the small structures that save themselves: positions, `RECT`s.
- `src/collection.cpp` (15): what the inline code of the arrays and maps
  calls (strings made, let go of, copied and compared as elements, a map's
  blocks of entries, a GUID's hash), and `ByteTextArray`, an array of
  strings: a text split at a character, sorted, copied.
- `src/console.cpp` (39): the console. A command (`ConsoleEntry`, 0x24
  bytes) is a name, a help text, the kind of its argument (an int, an
  unsigned, a float, a text or none) with its limits, and either a variable
  or a function; eleven constructors make them. The console finds them by
  name, runs a line or a file of lines, and holds back lines given a time,
  sorted by it. The game's own are in `src/console_commands.cpp`. The first
  three constructors take `va_start` of a reference: it's the
  original's own mistake, kept, because it matches.
- In `src/index.cpp` and `src/stream.cpp` (11): a file's path by its name
  (0x70da90), a file deleted by its name, a stream opened by a formatted
  name, an archive's header written (0x70d810), and whether a stream has
  more to read or room to write.

The equivalents:

- A stream call returns the stream, and the original leaves it in a local
  nobody reads. `src/serial.h` keeps that store with a `volatile`
  (`read_value`, `write_value`), which VC6 8168 sometimes schedules at
  another point: 0x717570, seven of the structures' and 0x715bb0, 0x715be0.
- The strings joined (0x717a40, 0x717b00, 0x717bb0) and 0x70a4c0: an
  address's operands added in the other order. 0x70e290 and 0x7097e0 differ
  in a register and in one load's place.
- 0x709490, 0x709930 and 0x70a6b0 differ in registers and layout.
- 0x717ec0 and 0x718270 lack one dead instruction of the original's.

An id's reference (`Counted`) is let go of as `CountedObject`'s is,
by an inline member that keeps the second test of the pointer (`less`,
`src/counted.h`): 0x70da90 and 0x70dbb0 match with it.

`give_up`, on the slot itself: that keeps the second null test, which
`release_deleting` loses.

### The vehicles, their scripts and the lists

`src/scriptunit.cpp`: 89 functions of the units with a script
(`ScriptedUnit`, src/unit.h; 0x535d00 to 0x538340) and of the holders
they use, 82 matching. The unit is made, let go of, read and written; the
action it's asked for is taken up (slot 400) and given up (401); a command
of the types 5 to 0x7c calls the script's handler of that type with the
command's parameters, and is done at once if there is none; the script is
changed (its handler 4 called on the old one, 3 on the new) and told of
the unit's end. The base's slots 86 to 99 are here too: whose side an
object is on, and the level's edges inside its border.

`src/vehicle.cpp`: 97 functions of the vehicles (`Vehicle`,
src/vehicle.h, 0x198 bytes; 0x4a7e70 to 0x4b8fd0), 93 matching: the action
taken up (0x4a9590, 0x4a9650), the destination (+0x11c to +0x120:
0x4b2f30, 0x4b30d0), a vehicle put at a point, the tile it is in or steps
to (bit 0x2000 of +4), its state in the cells, sending it to a point or an
object, and what's asked of its weapons, which are its mounts and what is
on them (src/weapon.h). `g_tile_ways` has the eight ways out of a tile,
by angle. 0x4b3440 steps two locals nothing has set and drops them, as the
game does.

`src/unitlist.cpp`: 41 functions of the units with a list of others
(`UnitList`; 0x4c1960 to 0x4c7892), 40 matching: what's asked of all
of them (hit points, whether one moves), their places in the list and
those places turned by a quarter, and the list's own script, one of two by
id. 0x4c5d20 means to set a unit's place, but takes the unit's position
from itself, so the place is always 0.

The twelve equivalents: the stream calls' unused results stored earlier
(0x535ec0, 0x535fe0, 0x536040), an address formed by `lea` instead of
`add` (0x536240, 0x536ce0), registers and the order of loads (0x4a9e60,
0x4b2f30, 0x4b34e0), a branch in line instead of after the return
(0x4a9650), the 0 above folded (0x4c5d20), and two that are the same code
but share one size in the map (0x537280 jumps to 0x537290, inside it).

The trace's hash of the research queue (hook/trace.cpp) leaves out the
three bytes after an entry's state. 0x470090 builds the entry on its
stack, writes only the state's byte there and copies all 0x2c bytes into
the queue, so those three hold whatever the stack did.

### The computer player

101 functions of the computer player's two classes (`src/ai.h`,
`src/ai.cpp`), 87 matching and 14 equivalents.

- `ResearchAi`, a player's (+0x5c) for the whole game, 0x575080 to
  0x579700. It keeps seven arrays of what its player could research: an
  entry's id, how long it would take, and the values it's compared by. `list_entries_to_research`
  fills them again, and `research_the_best`, while the research queue is
  empty, chooses from each and queues the first entry the choice
  needs (0x576970). It also keeps 14 production records by role (+0x10):
  `record_for_role` chooses one again and gives its id. Its arrays' streams,
  destructors and `SetSize` are in too.
- `PartAi`, a player's part's in a level (+0x12c), 0x579700 to
  0x5882f0. Its layout is whole: what's been ordered (+0x8, +0x1c,
  +0x30), its builders and vehicles, its groups (+0x14c to +0x1b0), its
  features (+0x1c4), its enemy (+0xec). In so far: the constructors and
  streams; the buildings it orders (0x57c910, 0x57ccb0, 0x5878d0) and
  units (0x57d170, command 0x105); a building added (0x5874a0), numbered
  by its kind (0x587ab0) and removed (0x587d50); a unit removed
  (0x588130); its enemy chosen (0x5800c0: the `SetNeutral` and `SetEnemy`
  natives' own code, inline); the vehicles at +0x70 sent about at random
  (0x582330); vehicles put into groups (0x585ed0 to 0x586240).

What it showed about the code:

- The second test of an object before its deleting destructor, which
  `release_deleting` loses, comes out when the slot itself is read each
  time: `if (slot) slot->give_up();`, with `give_up` a member that tests
  `this` (`src/counted.h`).
- The lists' walk matches written on the slot throughout, with `++index`
  before a `while` on the size, not on a copy of the array's pointer.
- 0x57cd80 gives a building's parameter entry by its kind, 1 to 30, and
  the player's race, 1 to 3: a `switch` in a `switch`.

The equivalents:

- registers and stack slots only: 0x575c20, 0x577140, 0x577fb0, 0x578330,
  0x578580, 0x578ff0, 0x57a660 and 0x592df0;
- 0x575e90: the original keeps 0 in a register for its first tests, and
  two address sums have their operands swapped, as the one in 0x588130;
- 0x577570: the original keeps the size in a register in an inline
  `SetSize`, and works out a count nothing uses;
- 0x57c9a0 and 0x5878d0: a store and the release's first test the other
  way round;
- 0x57d170: its three searches are laid out in another order.

Not yet: its tick (0x57bfc0) and what it calls (0x57edc0, 0x57cae0,
0x57e620, 0x584210, 0x588420), the destructor (0x57b610), 0x578700 and
0x578a00, and the element arrays' streams (0x591430 to 0x591d50).

### The terrain, the lights, the meshes

The scene above the renderers (0x60b400 to 0x627c9f), 82 functions, 59
matching and 23 equivalent. None of them calls a backend: the functions
that do wait for `src/renderer.h`.

`src/terrain.cpp`, 26 functions:
- the lights: what's put on each cell in sight, for the surface and the
  tunnels (0x621c60 to 0x6223d0), and the arrays of what's drawn on cells;
- the cells in sight (0x614a90, 0x614fd0): from a first one the camera
  sees, each looked at from the one beside it, marked in 0xa41610;
- the ground's normals (0x622e30), the settings the console's `Graph.`
  variables name (0x6231a0 to 0x623390), and `Terrains\Tunnels.atd`'s
  reader, `LoadTunnelsAtd`.

`src/geometry.cpp`, 26: a mesh's nodes made, let go of and written, turned
from the middle of a cell to its corner (0x60ed30), its lights put on the
terrain (0x611d80, 0x610e40), its extent (0x611ea0) and its footprint
turned to the four facings (0x611fe0), and its shadow's dots (0x60ffc0,
0x6100a0). `src/meshtext.cpp`, 16, reads a mesh's other form, its text
source, a block for each of its vertices, faces, boxes and slots.
`src/screen.cpp`, 4, is the page of text that `Display.Show` draws, and
`src/scriptarray.cpp`, 10, the destructors of the script image's arrays.

The equivalents: 0x625e40 to 0x626320 come from another compiler than
VC6, which aligns the stack for its calls. In most of the others, VC6
picks other registers or stack slots, or loads x87 operands in another
order. Seven of them, those whose code differs most (0x60ed30, 0x6100a0,
0x610cb0, 0x60eee0, 0x611fe0, 0x614a90, 0x614fd0), were also run beside
the original's code, as VC6 compiled them, on 3000 to 200000 random
inputs each. All results are the same bit for bit.

What draws is in "The textures' images, the fog and the shadows".

### Research, production records and the parameter database

`src/production.cpp` has a player's research and production
(PlayerResearch) and the production record (ProductionRecord, 0x50 bytes; it
replaces the partial Type_0052e240). A record is something a player can
have built, by the parameter entries it's put together from; a design
(VehicleDesign) is what it's made from and turned back into. The player
keeps its records in three lists (`field_260`), chosen by the bits
0x52c740 works out from the entries, and the removed ones in a fourth.
Records are added (0x52d490, unless there's one like it), changed
(0x52d4c0), removed (0x52d990) and moved (0x52dc70). A researched item
goes into a sorted array, and the items it was the last need of become
available (0x52afc0). `src/production.h` and `src/setsize.h` (MFC's
SetSize for elements with constructors) are new.

`src/paramfile.cpp` reads, writes and copies the parameter database's
entries, groups and items and the map from an entry's name to its id.

105 functions: 68 match and 37 are equivalents. Their reasons:

- 16 are serializers. The original stores the stream each read or write
  returns in a slot nothing reads, and VC6 8168 drops the store; some then
  use other registers.
- 5 only have an address addition's operands the other way round
  (0x52d270, 0x52d340, 0x528d70, and with scheduling 0x52e5d0, 0x52e9a0).
- The large record functions (0x52bea0, 0x52d4c0, 0x52dc70, 0x5290b0) are
  the furthest off, 51 to 79%: the inlined InsertAt and RemoveAt copies use
  other registers and slots, and the branches are laid out in another
  order. They were compared with the original operation by operation.
- The rest are registers, stack slots, block order, scheduling or a dead
  store.

Few of them run by themselves in the replays' games, so the skirmish has
orders for them ("Orders" below): designs added, changed within a list and
from each list into another, moved, removed; items researched, a shield
among them; and the harness's own for what only a dialog or a saved game
does. A record made from a unit (0x4ba0b0) keeps whatever was in memory at
+0x1c in the original too: left alone, the two runs
differed there, so the harness clears it.

### The interface and its orders

143 functions of the interface that shows a player's part (`GameInterface`,
the global at 0x788bd8), 138 matching and 5 equivalents.

- `src/orders.cpp`: the commands it gives. Each is made with its type and
  handed to `give_command`, which gives it to what's selected or, with several
  machines, packs it into a message (`encode_command`) for the game's network
  side; the lists of the objects' numbers go with it, their high words once
  each (0x493280). `cancel_mouse_action` gives up what the mouse is doing.
- `src/interface.cpp`: what the part shown tells it (0x48ab80 to 0x48b3e0),
  passed on to the panels' pages and to the dialog open, by its kind; the
  console's text by level (0x4903b0 to 0x490850), the pause in its place
  (0x4913e0), the time and the money; the notices of diplomacy (0x491610),
  only in a skirmish; the part shown changed (0x47e610), which closes the
  dialogs that belong to the old one; the commands' keys (0x484780 to
  0x484a90); the mouse's tiles; and the settings at 0x78dd58 to 0x78dd60.
- `src/window.h` has the windows it uses, `src/interface.h` its lists.
  `GameInterface`'s layout is whole (0x81c bytes).

What it showed about the code:

- A function's own static strings share a guard byte, a bit each. Setting one
  reads its old buffer's count again after writing it, as its destructor does.
- A byte parameter that's only passed on is pushed as it came, a whole word.
- The keys' table (0x77fae8) is looked up through each command's place
  (0x77f1c0, by its number): the globals between are its entries. Both are in
  `src/keys.h`.

The equivalents:

- registers only: 0x490290, 0x4913e0, 0x48aab0;
- 0x491610: the shown part's player in a register, on the stack in the
  original;
- 0x493f70: registers, and two stores the other way round.

Not yet: its tick (0x47ef70) and 0x47e340, which look something up by
name (0x495ba0, 0x495e80) and use its 16-byte id; the dialogs opened (0x485cc0, 0x485e70, 0x4862e0); the clicks (0x483990,
0x483700, 0x482200); the selection itself (0x480b00, 0x481110, 0x48b7c0); the
production records' messages (0x493e60, 0x493ab0, 0x493b40), which need
`src/production.h`.

### Puffs, a proximity charge, a weapon's change, and the transports

`src/effects.cpp` has 42 functions of four classes on the map's object base,
`src/transport.cpp` 55 of the transports, units that fly.

`src/effects.h`:
- `PuffSource` leaves puffs behind it, or behind what it follows: each
  one of three meshes its entry names, for so many ticks, taken by the wind
  unless bit 4 of +0x74 keeps them where they are. It goes through three
  states with times in its entry, then waits for its last puff to be gone.
  A save has the puffs' links as addresses, which only say whether another
  puff follows.
- `WatchingScenery` looks every 11 ticks for an object on its tile, or one
  within 0xc0 of it if that has a footprint of one tile, tells its slot 358
  and is destroyed. Its base `Scenery` (0x4be600) isn't decompiled.
- `WeaponChange` stands in for a weapon while it's changed into another.
  Its tick (0x553c60) runs the change and hands the new weapon over.
- `MarkedUnit` is a unit shown at its tile as 0x50.

`src/transport.h`: the base `FlyingTransport` keeps bit 15 of `g_heights_taken`
on the tile it's over, and has the way up and down, to 0x1f00 at most.
- `MoneyTransport` goes between buildings with money or an object, by the
  kind in its entry (+0x84): 0x55a140 is its whole tick.
- `BuildingTransport` comes with a building to put up, up to two more with it.
  Destroyed, it has the building ordered again and sends the others off.
- `Transport` is the one between base and mission. It holds vehicles
  (+0x12c) and up to 5000 money (the commands 0x113 and 0x114, on and off),
  and leaves on 0x111 and 0x112. Its tick (0x55b450) is two state machines,
  one inside the other: the transport's own state (+0x110) and what it does
  on the ground (+0x120), a vehicle taken on or let out. 0x55c7b0 adds the
  commands it offers to the menu, `Type_00479700` in `src/command.h`: an
  entry's name and description are texts by key, made as temporaries.
  As a level goes, 0x55af90 tells each vehicle it holds in a `__try` that
  swallows any fault, then lets go of those in the level.

72 match. The 32 equivalents, with their reasons in `config/hooks.tsv`:
the readers and writers (a stream call's unused result stored earlier or
later, as in `src/serial.h`), three constructors (the vtable stored before
the fields instead of after), and register choices or a block's place.

Not in: 0x55d230 and 0x55d370 (the way down and up), 0x55d550 (the next
vehicle waiting) and 0x55d7a0 (another tile looked for), which the tick
calls.

### The panels' pages (src/window.h, src/pages.h, src/pages.cpp)

0x4d3ab0 to 0x4f7690 is what's drawn in the panels during a game: the page
of what's selected, the pages of items (buildings to place, buildings,
units with lists, vehicles, what a lab or a factory makes, what an object
can build), and the two panels that hold them. The dialogs come after it,
from 0x4f76a0. The window library they're all built on is at 0x631a00 to
0x67f600.

The hierarchy, from the constructors and the vtables:

```
Counted                  counted, its references at +4
  Window                the root: a rectangle at +0x20
    Dialog              a window with children; slot 45 gives its kind
      InnerDialog            a page of tabs; slot 6 its tabs
        SelectionPage          1, what's selected: picture, bars, commands, orders
        ItemPage          the base of the pages of items (66 slots)
          BuildPage        2, the buildings that can be placed
          BuildingsPage        3, the buildings
          PlatoonsPage        4, the units with lists
          VehiclesPage        5, the vehicles, by one of twelve sorts
          ProductionPage        8, what a lab or a factory makes
          BuilderPage        9, what an object can build
      SelectionPanel            6, the panel of the game's pages
      ProductionPanel            7, the panel of what's made (pages 8 or 9)
      the dialogs               10 to 24
    Control              the controls: label, button (and the one that
                                draws meshes), bar, list, combo box, tabs
    ControlTip              a tip
```

A page of items keeps its items as parallel arrays (names, texts, the two
bars' values, nine meshes each) and makes controls only for those shown.
What an item is comes from the virtual slots 52 to 77: 64 is it pressed,
65 pressed with the right button, 67 its meshes, 68 its colour, 70 and 71
whether the bars are shown.

Each page fills itself again in the same way: its arrays emptied, the
items added one by one with their texts (0x4e9930), those selected pressed,
and shown from where it was (0x4e6fc0). The texts are static strings of the
function's, made the first time it comes by.

src/pages.cpp has 184 functions, 172 of them matching. The twelve others
do the same operations. An entry's meshes (0x4e4340) and the panel's
choice of a building (0x4f3250) have two registers swapped. How an address
is added up differs in the fills of the buildings, the units, the vehicles
and what can be built (0x4ee800, 0x4ef7f0, 0x4f0a30, 0x4f6a30), and in a
vehicle removed (0x4f1a00). Two loads are in the other order in a vehicle
added (0x4f1800). The panel's update and the place it had (0x4f2bd0,
0x4f3800) keep other things in registers. The panel's opening (0x4f2f70)
has one branch twice, and what a lab makes (0x4f5740) writes its name's
length through its address.

A quirk kept: 0x4e3f50, for a record without a design, clears the first of
the nine meshes nine times.

What the code told of VC6 here:

- An array's `Add` is MFC's `SetAtGrow(m_nSize, x)`: the test it makes is
  optimized away, but decides which field a loop's pointer is based on.
- `DestructElements` for plain elements leaves nothing but its count,
  stored to a slot nobody reads.
- A string's text is added through one inline taking the characters and
  how many, with the length held by reference: that's what makes VC6 keep
  the length's address in a register. One character goes the same way.
- `page ? a + n : b + n` keeps both sums only when it's written where it's
  used: an inline function's argument is read before the test.
- A pointer set through a reference to it is tested again after an inline
  that gives 0; set directly, VC6 jumps past the test.

### The controls and the screen

`src/widgets.cpp` and `src/views.cpp` are 0x632680 to 0x64ab08 and part of
0x65f120 to 0x66b8b0. Neither is a renderer: the first is the game's own
toolkit of controls, the second what puts the views and the panels on the
screen. They draw nothing themselves. A window marks its images to be made
again (slot 4, 0x671240), and the code after 0x66b8b0 makes them from its
look.

- **Windows** (`src/window.h`): `Window` is the root of all of them.
  +0x1c is its look, +0x20 its place, and its slots are Windows' messages:
  the mouse (20 to 33), keys (34, 35), focus (37 to 40), every frame (38).
  `Dialog` is one with children, `Control` a control in one.
  A control tells the outermost window it's in (slot 48) with the message's
  number of Windows: 0x201 to 0x206 the mouse, 0x210 a press elsewhere,
  0x114 and 0x115 a bar moved, 5 and 0x11 a combo box's list.
- **Looks** (`Look`): states by number, each with a font, a
  sound, nine pieces (the middle, the edges, the corners) in its images, and
  the looks of its parts.
- **Controls** (`src/widgets.h`): sliders and scroll bars with their thumbs,
  progress bars, the base that scrolls, lists, texts to edit, combo boxes,
  tabs and their labels, tips, and windows in windows.
- **The screen** (`src/views.h`): `g_panels_shown` has its state in bits. The
  three views (`src/view.h`) have their place on it, and whether they're
  shown. The rest is the pause, the speed (5 to 50 ticks a second), the
  yes-or-no message, and the level's map (`MapScroller`), a scrolled
  control that passes its scrolling and clicks to 0x56e370, 0x56e670 and
  0x56e710.

193 functions, 173 matching and 20 equivalents, whose reasons are in
`config/hooks.tsv`. The equivalents were run beside the original's code
on random input, a few hundred runs each, and agree (0x649850 reached
only a tenth of its blocks); that found two of ours that didn't, since
fixed. 0x6448d0 is one only because the comparer takes its mask 0x840000
for an address. Most of the others are registers, or a held reference that
the compiler keeps elsewhere. A few of the original's oddities are kept:

- Removing the first tab while it's shown shows the one after the new first,
  which is past the end when only one is left.
- Selecting a line in a list reads its first line's look without asking
  whether it has a line.

Still to do here: the scroll bars' making (0x63e850, 0x63f040), what adds a
line to a list and places them (0x640380, 0x641030), a text's keys and
drawing (0x6455f0, 0x646940), the combo box's making (0x647850), and the
panels (0x65f360, 0x6601f0, 0x664ca0). 0x64afb0 to 0x65ce10 is the network
game's setup, which reads and writes the session: it goes with the
multiplayer seam, not here.

### The map's objects, its grid and its levels

`src/mapobject.cpp`, `src/weather.cpp`, `src/grid.cpp`, `src/level.cpp`,
`src/levels.cpp` and `src/mapview.cpp` have 141 functions, 126 matching:

- `src/mapobject.cpp`: what every object on the map has (MapObject,
  `src/unit.h`): made from its parameters' entry, with its mesh; its
  place, its tick, what it's a part of; what kind of vehicle it is, armed
  or not (0x477420); and the ids, player's parts and positions a saved
  object holds, read and written.
- `src/weather.cpp`: a level's weather (Weather, `src/level.h`):
  the effects the scripts make, which grow, stay and fade, and the bytes
  by grid cell that say how much it rains or snows there.
- `src/grid.cpp`: MFC's `CArray` and `CMap` as the grid's cells
  (CellArray) and the levels use them, out of line.
- `src/level.cpp`: a level (Level): its tick (0x5640a0), its
  points by number, the heights and tiles at a position, the light by the
  time of day, an object added to its cell (0x564420).
- `src/levels.cpp`: the levels, the players and the game put in their
  places (`g_levels`, `g_players`, `g_interface`) and destroyed,
  and the game's state changed (0x46b260).
- `src/mapview.cpp`: which level the map view shows, as which player, by
  whose sight.

Weather effects made on the stack are copied whole, the fields their kind
has no use for with whatever the stack had, in the original as in ours
(VC6's C4700 says so for ours).

The equivalents:

- The walks over the cells (0x5640a0, 0x56aa30): the original reads the
  cell's array from the grid again at each use, 8168 keeps it.
- 0x46aaa0, and 0x46ab70 which has it inline: the level in another
  register. 0x570a70, 0x5710c0, 0x5649f0: registers and the loop's offsets.
- 0x56acc0: a `SetSize` inline reads its count and data again. 0x56af10,
  0x478860: the two halves of an address added in the other order.
- 0x477130: an object held and let go of at once, folded into one store.
  0x477420, 0x4788f0, 0x55e3c0: tests and returns laid out otherwise. 0x478320: one
  comparison scheduled elsewhere.

### The levels saved, the weather made, and the map's steps

83 functions more, 53 matching, in the files of the section above and in
`src/tiles.cpp`, `src/steps.cpp`, `src/levelsave.cpp` and
`src/levelstatics.cpp`:

- `src/weather.cpp`: the effects made and moved by the wind (0x56fda0), and a level's weather read, written and
  destroyed.
- `src/grid.cpp`, with `src/resize.h`: the levels' arrays and maps read,
  written and destroyed.
- `src/levelsave.cpp`: a level without its grid: read (0x560b10), written
  (0x5613e0) and destroyed (0x55ed40).
- `src/steps.cpp`: what is made by up to eight steps at a place
  (TimedSteps), each with its time, direction and distance, from an
  entry of kind 0x10004.
- `src/tiles.cpp`: the tiles for four corners' kinds, turned (0x565130,
  0x5652a0), and the regions a way is found through (0x568f40, 0x568fd0).
- `src/mapview.cpp`: the view read and written, the scale that fits the
  level in it (0x56c540), and what the info type `g_private_info_type` shows of a
  tile (0x56e980).
- `src/objects.cpp`: what runs between two objects (LinkBeam), seen
  while both are.
- `src/levelstatics.cpp`: the constructors and destructors of those files'
  globals.

Of the 30 equivalents, 18 only store the results of the stream's calls at
another point (nothing reads them). The others are registers and the order
of loads. 0x572310 and 0x5723f0 (the weather's effects read and written),
0x56a110 and 0x56ec60 (a level's points read) were also run beside the
original's code, as VC6 compiled them, on 3000 to 100000 random states
each: the same memory, calls and results.

0x56ec60 doesn't look whether its reads worked. If the first point's
number is read and its value isn't, the value stored is whatever the stack
had, in the original as in ours (there the original differs from itself
too). It isn't used: the stream's status stays set, so the reader of a
saved game (0x466730) gets 0 for the level from 0x706d90, which clears what
it was reading into once the stream has failed.
### The vehicles' steps, laying and repairing

`src/vehiclemove.cpp`: 13 functions of the vehicles' own class, 6
matching. A vehicle is made, let go of and put on a tile; a tick of the
step it's in (0x4a9f20 on the ground, 0x4b2480 for the kind 0x28) moves it along
a line or along one of the curves of `g_curve_points`, 47 points each,
turned and mirrored by three bits of +0x168; and its speed on a kind of
ground (0x4b5c20) comes from its parameters, the world's ticks and two of
the level's values. A tile has 15 heights a flying one can take, a bit each
(`g_heights_taken`): 0x4b2a40 takes them, 0x4b2b00, 0x4b2ce0 and 0x4b2e20
work out those it can go to.

`src/minelayer.cpp`: the vehicles that lay their ammunition on the ground
(`MineLayer`): at a point, over an area in one of three orders, or
along a list of tiles. `src/repair.cpp`: those that repair, capture,
paint and better others (`RepairVehicle`), and the part they do it with
(`RepairPart`). `src/unitlist.cpp` has 28 more of the lists'.

Every equivalent was run beside the original with an emulator. Three of
its differences aren't ones: 0x5336c0 pushes an argument before a call
that takes none, 0x535270 gives a position of three words by value, with
whatever is after it on the stack, and 0x537280 jumps to a function of its
own (0x537290) inside its size in the map.

### The buildings' states, sources and ammunition

`src/building.cpp` has 46 more functions of the buildings' class (0x41a6a0 to
0x434aa0), 25 matching and 21 equivalent:

- Put on the map (0x41bb10: its two objects at +0x124, its tile if it mines,
  whether it's on, what carries it; 0x41d300 from a saved game), taken over
  by another player (0x42e750, slot 394), and removed (0x42ff60).
- Switched on and off (0x41dae0), a source looked for (0x41fd20), and what
  the sources give shared among those they supply (0x41f410, 0x420030,
  0x420220, 0x422530, 0x422860); the carried ones (0x41ef80, 0x42f8f0).
- Its states' ticks (0x4258a0, 0x429090, 0x428510), its destruction
  (0x422380) and that of the ones that go with it, each within 240 ticks
  (0x4220b0, by the simulation's first generator).
- The two of its kind a building of kind 0x1b is joined to (0x42c590,
  0x42de40, 0x42e0a0) and the weather kind 0x18 makes (0x434aa0).
- What it makes: a production record changed (0x42fcd0), the vehicle let
  out (0x4307e0), the tile before its door cleared (0x433e10), and the
  transport for its money (0x4241b0).
- Ammunition: a building of kind 8 fills its own weapons (0x4304f0,
  0x430260) and a unit's (0x433ab0) with the best its player knows, as far
  as the money goes; those that ask wait at +0x2ac (0x431a00, 0x433270,
  0x431d30), and 0x426090 sends an idle unit once it's worth it.

Repeated code factored into inline members changes what VC6 keeps in
registers: 0x41dae0 went from 58 to 100 per cent with the door's tiles in
one (`mark_door`), and 0x433e10 matched with the kinds that make units in
another (`makes_units`). An id read before a virtual call and pushed after
it is an inline function's parameter with a local for the object (0x431ef0).

Three things that decided a match: a tile's place summed as its row, then its
column (0x41a6a0, with a POINT whose y is set first and the footprint's word
masked in place) isn't summed in another order by the compiler; a reference
held as `if (field_0) ++field_0->field_8`, read back from the field, keeps the
constructor's stores of 0 (0x431d30); and the two ways of paying, for all of it
and for a part, written out one after the other took 0x433ab0 from 35 to 87 per
cent.

The 21 equivalents were also run beside the original's in an emulator, on
made-up states. All agree on what was reached: at least nine tenths of the
blocks of 17, and of 0x41f410 89 per cent, 0x42e750 84, 0x4241b0 80 and
0x426090 66.

### The textures' images, the fog and the shadows

What the scene hands to the renderer (`src/renderer.h`), 25 functions, 12
matching and 13 equivalent.

- `src/texture.cpp`, 12 functions: a texture's images made (0x624530),
  uploaded when they're drawn (0x624fb0, 0x625070) and let go of. The ones
  uploaded are in 0xa5da78; when one more doesn't fit, they're sorted by the
  frame they were last drawn in and the oldest go until it does.
- `src/terrain.cpp`: the cells in sight, with each one's shadow and ground
  light (0x615340), its fog and distance (0x6225f0), the ground handed to
  the renderer (0x61d7f0), and the squares that show where the height to
  stand on isn't the ground's (0x61fb10).
- `src/geometry.cpp`: a mesh's shadows, 32 by 32 dots in a texture of their
  own: by the sun for each facing (0x610470), and from above (0x610930).
- `src/meshtext.cpp`: the rest of a mesh's text source, its lights
  (0x60d230), animations (0x60d690) and objects (0x60e1f0).

Every equivalent was run beside the original's code, as VC6 compiled both,
on random inputs, and all results are the same bit for bit. VC6 adds the
terms of one long sum in an order of its own; where that changed the last
bit, the sum is written as a statement for each term.

The game computes at 53 bits (see "Frames"), so where the original rounds a
value to a float in memory matters: a point can be off by 0.02 of a
coordinate where its terms cancel. The cells in sight (0x614a90, 0x614fd0) and
the points on the screen (0x61d750, 0x61fb10) say it in the source. What the
original keeps in the FPU is a `double`, and what it rounds goes through
`rounded()` (`src/terrain.cpp`), so a compiler that computes with SSE2 gets the
same. A `volatile float` isn't enough for VC6: it stores the value, and goes on
with the unrounded one in the FPU. `rounded()` copies the bits as an integer.

Left: the rain and the snow (0x616840, 0x616ee0, 0x617720), the tunnels
(0x618430, 0x61bdc0), the water and the lava (0x61daa0, 0x6204c0), and the
textures' reader (0x624860, 0x624cb0, 0x625810).

### The weapons and the builders

103 functions of the units' weapons (`src/weapon.h`, `src/weapon.cpp`) and of
the vehicles that build (`src/builder.h`, `src/builder.cpp`), 73 matching and
30 equivalents. Both lie in 0x43ca00 to 0x457990.

- `Weapon`, a weapon (kind 0x102), on a unit's mount or a building.
  Its state (+0x68) is 0 at rest, 1 out of ammunition, 2 looking for a target,
  3 and 4 turning to it, 5 firing, 6 and 7 done with it. In so far: made,
  read and written, put on its unit, loaded; its target given, checked and let
  go of; the turn and the raise of its barrel in a tick (0x44fab0, 0x450080),
  its muzzle's place (0x4502d0), the way of a shot from one point to another
  (0x44f7e0), and what stands in the way of one (0x454fe0 to 0x455890); its
  tick (0x451060), which goes through those states, and its firing (0x452da0),
  which makes the shots (`Shot`) by the kind of its ammunition.
- `BuilderVehicle`, a builder (kind 0x2c00101), a `Vehicle`. Its work
  (+0x198) is 1 for a building and 2 to 9 for the ground, done at the points of
  the list at +0x1bc. The actions 0x19 and 0x1a of its script start it
  (0x43e0b0), states 0x3f to 0x47 are its steps. In so far: its slots, the list
  (a point added, checked, gone on from), whether a tile is beside the point
  it's at (0x441880), its animations and effects, its streams (0x43d0d0,
  0x43d440), its script's actions (0x43e0b0), and one of the ways its points
  are laid (0x44cd90).
- The points' array's `SetSize` (`PositionArray`, 0x416590), and the builder's
  second array's (`GroundPointArray`), with that one's streams.

What it showed about the code:

- A list of `==` with `||` on a `WORD` field, written in the function, has the
  original's 16-bit compares and its blocks' order; an inline function with the
  same test has neither.
- VC6 doesn't inline a copy constructor for an argument handed over by value.
  The game's own is 0x42d320: `PositionArgument` in `src/position.h` declares one,
  and its name gives the address, so such a call can match.

The equivalents:

- registers and stack slots: 0x441d10, 0x441eb0, 0x44cd90, 0x44bde0, 0x44c5b0,
  0x44d670, 0x44f7e0, 0x450080, 0x4502d0, 0x4529e0, 0x452da0, 0x457030;
- what a stream returns, stored or tested though nothing looks at it: 0x43d0d0,
  0x43d440, 0x44e060, 0x44e190, 0x44f140, 0x44f490;
- a walk's index set to -1 twice in the original, with no call between the two:
  0x450a70, 0x450dc0, 0x454460;
- the blocks' order and shared returns: 0x441880, 0x441f60, 0x44d880, 0x44dbe0,
  0x44dd30, 0x44fab0, 0x451060, 0x452740; and 0x441b60, one rectangle's sides in another order.

All 30 were also run beside the original's code, on made-up states, with their
callees stubbed (0x44cd90 with 0x44d560 and 0x42d320 run for real, 0x452da0
with 0x457360 and 0x415f20). They agree, but for bytes nothing reads: the upper half of the `WORD` 0x452da0 gives the shots' `set_seen_by`. 0x44e060
and 0x44fab0 needed inputs chosen for them to get past 66% and 40% of their
blocks; it's 9 of 9 and 91 of 92 now. The weakest checked are 0x44cd90 (83 of
99 blocks), 0x451060 (335 of 373) and 0x452da0 (248 of 272).

Not yet: the shots' paths (0x454730, 0x455080, 0x455a70, 0x4564b0); the
builder's constructor and destructor (0x43ca80, 0x43cb60), the step of its work
(0x43d880), what it does to the ground (0x43eb60 to 0x441880) and how its other
points are laid (0x442a30, 0x449170; the rest is in
`src/ways.cpp` and `src/builderground.cpp`).

### A part's tick, its arrays, and the player's making (`src/partorders.cpp`, `src/arrays.cpp`)

`src/partorders.cpp` has the part's tick (0x4c8f70): it takes the orders
kept for it (a command for objects, or a production record added or
changed), carries them out, tells the buildings the time of day and the
light, ticks the units made of several objects and says the messages that
waited. Beside it are a level gone (0x4cb520) and the making of such a unit
(0x4cad60), with the id and number it gets (0x4cd1e0, 0x4cd6a0). The tick
and 0x4cb520 are the first functions in `src/` with `__try`: their frames
use the game's `_except_handler3`, and `tools/hook.py` binds
`__except_list` to 0, the offset in `fs`.

`src/arrays.cpp` has the player's and the part's arrays: made, grown, let
go of, read and written, the orders (0x4ca420, 0x4ca770, 0x4caa10 add
them). `src/player.cpp` and `src/part.cpp` get the constructors and
destructors, the travel-time table's users (0x4749f0, 0x474d50),
and what the waiting objects do (0x4ce990 to 0x4cf4c0).

Of the 66 new functions 42 match. The list walk's shape is found, and 21
functions that were equivalent for it now match (`src/lists.h`): the
remove is a member of the array, and `List::remove` takes `const int &`.
What the 24 equivalents differ in: the streams' readers and writers leave
the stream each call returns in a local nobody reads, the two `__try`
functions have other stack slots, and the rest are registers and
independent instructions in another order.

The `__except` filters are constants: the original's scope tables (0x74f8d8
for the tick, 0x74f8e8 for 0x4cb520; seven handlers in all) have filters
that return 1, and each handler goes on with the next object, as ours do.
So a fault in one object, an access violation included, is swallowed there.
A port has no such frames: it needs to decide what replaces them.

### Areas, the players' records, arrays and orders (`src/area.cpp`, `src/results.cpp`, `src/arraybases.cpp`, `src/orbit.cpp`)

`src/area.cpp` has the four functions that go through the objects in a
rectangle of cells for given players (0x4d1170, 0x4d16f0, 0x4d1d10,
0x4d22d0), with the arrays they keep between calls. `src/results.cpp` takes
the players' records as a level ends (0x46bad0) and has the windows' button
table (0x46bbc0, 0x46bca0). `src/arraybases.cpp` has the arrays' base
destructors, and how the research queue, the strings, the rectangles and the
plain records are read and written.

`src/orbit.cpp` is the vehicles ordered from orbit: an order made (0x46cc60:
its cost, room and time, from the vehicle's entry), copied, kept, and sent by
its carrier (0x473cd0). `src/player.cpp` gets the vehicles between buildings:
sent to those that wait (0x472a70), back from one (0x471f30), destroyed
(0x472200). `src/part.cpp` gets a building's number (0x4ce290: the lowest its
group has free), its building of kind 0x1d made (0x4cfa30), and what its
units and buildings are worth and can mine (0x4d00b0, 0x4d08f0).

Of the 60 new functions 31 match. Of the 29 equivalents, the saved games'
readers and writers leave out the stream each call returns and its mode,
which the original loads and doesn't use; the rest are registers, stack slots
and independent instructions in another order (`config/hooks.tsv`).

What goes through the stream reads and writes a record whole where the game
does (0x46bec0, 0x46c1a0: words only, no pointers).

The readers' and orders' equivalents (0x472a70, 0x471f30, 0x472200, 0x4ce290,
0x475f50, 0x4cfa30 and five of the arrays' readers) were run beside the
original's code on 30,000 made-up states each, their calls recorded: same
calls, results and memory.
So were the part's tick and 0x4cb520, with faults inside their `__try`
blocks and the C runtime's exception handler modelled.

### The dialogs over a level: making, researching, allies, saving

0x4f7d00 to 0x525740 is the game's own dialogs, over the library's windows
(`src/window.h`, `src/widgets.h`): their classes derive from
`Dialog`, each says its kind in slot 45, and their texts' keys name
them (`translateConstructor*`, `translateResearches*`,
`translateSaveLoad*`). `src/dialog.h` has them:

| kind | class | what it is | where |
| --- | --- | --- | --- |
| 10, 11 | `ConstructionDialog`, its pages `ProductionItemPage` | the construction and the production | 0x4f7f00 to 0x50bc60 |
| 12, 13 | `ResearchesDialog`, `LabPage` | the researches, a page for each kind | 0x50bcf0 to 0x5119e0 |
| 14 | `ResearchTree` | the research tree | 0x511e10 to 0x518040 |
| 15 to 18 | `PlayerChoiceDialog` and on | the players: one to choose, the alliances, an offer of one, the money given | 0x5182a0 to 0x51ac80 |
| 19 to 21 | `BackgroundWindow`, `StatisticsDialog`, `StatisticsPage` | a picture behind, the statistics, their pages | 0x51b140 to 0x521da0 |
| 22 | `FilesDialog` | a game saved or loaded | 0x521e20 to 0x524960 |
| 23 | `ScriptChoiceDialog` | the scripts to choose from | 0x524c60 to 0x524eb0 |

243 of its functions are ours, 197 of them matching. A dialog is made from
a resource (0x632a80) or a rectangle (0x632900) and has a procedure like
Windows' (0x6350e0 sets it): message 0 a command, 1 the dialog made, 2
closed, 0x101 a key, 0x113 a timer, 0x115 a list scrolled, 0xfffffdd8
another tab. What it doesn't take goes to 0x635430. Its static strings are
looked up the first time through and let go of at exit
(`src/dialogtext.h`).

- `src/allies.cpp` (79): the players' dialogs and the scripts', the default
  players' names (0x475880) and a text in a player's colour (0x519a00). The
  alliances have three lists that scroll and are chosen from together, and
  buttons for what the player chosen can be made.
- `src/savedialog.cpp` (27): the files by their titles, the last saved one
  chosen to load. A question (0x524960) is asked before a file is replaced
  or deleted, or loaded though the land has changed; 0x523cd0 looks for its
  answer by the timer. A new file's number is one more than the greatest.
  It pauses the game while it's open.
- `src/statistics.cpp` (21): the parts' records (`PartStatistics`) copied
  and sorted, five tabs; a page's numbers and bars grow for two seconds
  after it's shown (0x520680, 0x521b60), each to what 0x520750 finds. The
  right button goes to the next tab.
- `src/gamedialogs.cpp` (40): the construction's small functions; the
  research list's and the tree's money (all the parts' that have labs) and
  notice of a pause; the tree's scrolling, and its places, each with the
  ones under it and a button while it's among those shown.

- `src/researchpages.cpp` (34): a page for each kind of items: two columns
  of lines (`LabLine`), each with its item's buttons (research, give
  up, hold), its time and its place in the queue. 0x50ecf0 brings it up to
  date: all of it when the items have changed, else the queue's lines
  (0x50f3f0). Dragged with the right button it scrolls.
- `src/researchtree.cpp` (20): the tree laid out (0x5168f0): an item under
  the one it needs, each moved up as far as the places taken leave room
  (0x517560, 0x517660), the costs and the times added up from the one above
  that isn't done; the queue shown again where it differs (0x517f50).
- `src/construction.cpp` (22): the construction opened, its parts and models
  scrolled and dragged, the buttons that scroll, and the cost.

The 46 equivalents do the same operations; `config/hooks.tsv` has each
one's reason. Most are registers and scheduling. In 0x5189a0 it's the order
of blocks, 0x519a00 and 0x51b190 keep temporary strings in other slots, and
0x50d5a0, 0x50d5d0 and 0x51b670 leave a loop over the pages without the
original's extra 0.

All were also run beside the original's code on made-up states: they agree,
but for 0x518d00, 0x5190d0, 0x51ac80 and 0x5244e0, which call 0x715f20 with
another ecx, which it doesn't read, and 0x51b190, for which the emulator doesn't fill a
string.

Not done: the larger half of the construction ("The construction's designs"
below lists it), the lines' controls (0x50fa60, 0x5107b0), the tree's
making and drawing (0x512470, 0x512710, 0x514170, 0x515430, 0x516de0), the
statistics' pages made (0x51b380, 0x51bd50, 0x51c980, 0x520ab0, 0x520c50),
the save dialog's lists (0x522110, 0x522670, 0x522b40, 0x523530), and the
lists of 0x5184c0 and 0x524eb0.

Played by hand as well (a skirmish with the hook DLL): the construction,
the research list and the tree opened and scrolled; an alliance offered; a
game saved, replaced, deleted and loaded; the statistics, their tabs by the
right button, and back to the menu.
### Frames

The port's renderer will be checked against the original's. `hook/frames.cpp`
records what the original's OpenGL renderer draws: for chosen frames, the GL
calls and a picture (`run.py start --hook --trace T --renderer opengl
--frames TICKS --frames-dir DIR`). `tools/frames.py` plays the replay's
skirmish with it and compares frames:

```
tools/frames.py capture DIR      # five frames of the skirmish over our base; --ours: with our functions
tools/frames.py show DIR/7900.gl # its state, its calls counted; -v: each
tools/frames.py diff DIR1 DIR2   # their state, calls and pictures
make frames-check                # two runs of the original, compared: nothing of ours
tools/frames.py check --ours     # the original's run and ours
```

LoadOpenGL (0x5cdce0) fills `g_OpenGLProcs` through the executable's
`GetProcAddress` import. The DLL puts its own in that slot, which gives a stub
for each of the table's 355 entries: it records the call and goes on to the
real one with the stack and registers as they were. A frame is named by the
world tick it shows (`g_world_tick`) and runs from one `wglSwapBuffers` to the
next. The renderer uses 32 GL calls, all in immediate mode, and a `.gl` file
(`hook/frames.h`) holds the GL state at the start and each call with its
arguments. A `glBegin` to its `glEnd` is one record: the number of vertices, the
box around them, and hashes of their positions, colours, texture coordinates
and of the bound texture's images. The picture is the back buffer as it's about
to be shown. Both are the game's: they stay in `build/` or `scratch/`.

The tick thread deletes textures too (`glDeleteTextures`), where no GL context
is current, so nothing is deleted. The recorder leaves such calls out.

What draws and what ticks exclude each other (the semaphore `g_tick_mutex`), so
a frame always shows a whole tick. Two runs still differ, in:

- the cursor's animation, which goes by the frame counter `g_frame_count`,
  counted from the program's start;
- where the messages have scrolled to, and once the colours of 84 batches around
  an explosion, 30 ticks after it (by 1 in 255, over 2% of the screen): the time,
  as pinning the clock stops both, though the code that does it isn't traced;
- how far it draws: after a frame that took over 1/12 s, 0x5e2760 takes a
  quarter of a tile off the draw distance (`g_draw_distance`), and puts it back
  after quicker ones, up to what 0x615340 and 0x6225f0 allow. The ground is dark
  beyond it. On a machine with too much to do, two runs of the original
  differed in 74% of the pixels this way.

`--pin clock,pace` (`frames.py`'s default) pins them. `clock` makes the game's
clock (`game_clock`) stand still but for the world ticks, each moving it by a
tick's time, from the same start in every run, and where it doesn't hold,
nothing is recorded. `pace` draws one frame for every
tick, through the game's own setting (`g_longest_frame_interval` at 0, which it uses while
it saves its frames, 0x60a660), sets the frame counter by the tick, and starts
the draw distance at the farthest allowed. The C
runtime's `rand()` needs nothing more: the drawing seeds it from the clock in
every frame (0x5deb20). The three generators of the simulation don't depend on
the frames. `--camera X,Y,Z,A,B` puts the camera at the first tick
(`native_put_camera`), and nothing moves it then.

While the game is paused no tick comes, and `pace` gives it its own pace back:
the main loop would otherwise draw one frame and wait for the tick thread
forever, and never see the key that closes a briefing. So how many frames a
pause takes differs from run to run (`frames.py diff` says so); the frames
after it don't.

Measured, at 1024x768 on llvmpipe, two runs each: pinned, 11 frames of 11
agree in every call and every pixel, over the base (five ticks from 6200 to
7900) and over the fight (six from 7760 to 7960, the vehicle's explosion among
them). Unpinned, 3 of the 11 agree; the others differ in 225 to 15,509 pixels
(0.03% to 2%). At one frame of a tick a run takes about three and a half
minutes with four side by side. Pinned, ours agree with the original's in the
same 11 frames, with 3378 functions ours. 902 of them were called there: 11 of
the terrain's 30, 45 of the pages' 145 and 84 of the windows' 196. None of the
OpenGL renderer's own was ours yet.

The scenes are in `config/replay/scenes/`: marks, night, weather,
effects, campaign and tutorial, 125 frames with the base's five
(`build/lostsouls/frames/`). The renderer lights the meshes with SSE functions
when there's SSE, whose last bits are others (docs/RENDERER.md): `frames.py`
plays it with `run.py start --no-sse` (`Processor\Katmai` 0), and `--sse` has
them, for both of what's compared. The game takes them on Intel's processors
only, by the name `cpuid` gives, so `--sse` also says that there's SSE (the
recorder's pin `sse`). The menus are given their keys by the clock: with a
hundred other programs at work a capture may not get through them, and says
so; and one that got through at a second try can differ in the texture of the
text at the bottom left, not in a pixel. Neither is a difference: play it
again.

Two runs of the original agree in all 125 frames, and ours with it, in every
call and every pixel, with 7,067 functions ours: 3,335 of them were called, 114
of the 162 between 0x605000 and 0x61bbbf (the OpenGL renderer and the terrain
from outside) among them. `config/proven.tsv` has those that are in
the table by this (`frames-check`): it's no proof of what the scenes don't
reach.

Two scenes more, bars and site, show the units' bars: 140 frames in all. With
them and the scene's own drawing ours (`src/scene.h` and the files that include
it: the light, the objects gathered, their shadows, meshes, trees and marks),
every call and pixel is still the original's.

The scene beams shows what goes from one place to another: a builder's light on
what it builds, the building's laser wall and an electrical cannon's flashes,
by two orders of the harness's: 0xffee a beam between two units, 0xffed a shot,
each by its entry in the parameters (`hook/scene.h`).

What to do about a difference: `--hooks-off` with a seventh of our functions at
a time, seven side by side, finds the one it comes from in four rounds. The
rest was always rounding, the same four things: a value the original stores to
a float and reads back (`rounded` in `src/terrain.h`), one it keeps in the FPU
(a `double` here), the order a sum is made in, and which of two copies of a
value, the stored one or the kept one, a later product takes. The original's
`FST` against `FSTP` tells the last. And VC6 adds up in its own order whatever
the parentheses say, unless each addition is a statement (`added` in
`src/terrain.h`), and works out `1 / 31.0f` when it compiles to a double where
the original loads the float: such a number is written out. equivcheck lets a last bit
pass ("agrees, but"), so only the frames show it.

The FPU computes at 53 bits here: its control word is 0x027f in the thread that
draws, under OpenGL and under Direct3D, and in the tick thread. That's under
Wine. For a Direct3D device Windows' DirectDraw may set 24 bits, which wasn't
looked at. The recorder writes the word to hook.log, after `GL_RENDERER`.

Scenes play what the base's five frames don't. `--scene NAME` (`capture`,
`check`) takes `config/replay/scenes/NAME.tsv`: which game and ticks, and orders
given with the game's own ("Orders", below). Those of the harness's own that
make something to draw are in `hook/scene.h`: 0xfff7 puts the camera (in the
tunnels too), 0xfff6 makes weather, 0xfff5 switches a drawing setting or the
fog of war, 0xfff4 makes a mark or an explosion of a parameter entry, and 0xfff3
puts the clock on, to have it night.

| scene | game | frames | shows |
| --- | --- | --- | --- |
| `effects` | skirmish | 29 | a vehicle followed and under the cursor, snow, rain, a storm, a meteor, the ground's arrows, the tunnels in the dark, the fight |
| `marks` | skirmish | 56 | the vehicles' 27 tracks, an explosion for each of 94 meshes, the tunnels lit and with arrows |
| `campaign` | mission | 13 | the Lunar base, a unit chosen, the laser walls, the mission's snow, by day and by night |
| `tutorial` | tutorial | 7 | water and shores |
| `night` | skirmish | 6 | the base with its lights, a storm, the other base |
| `weather` | skirmish | 14 | wind, rain and snow over each other, a meteor rain, a storm, the base burning |

All 125 frames repeat: two runs of the original agree in every call and pixel,
and ours, with every function ours, agree with them. The scenes call 86 of our
functions that none of the replay's games does, 27 of them equivalents: 40 of
the OpenGL renderer's 50 (the games run on Direct3D), 10 of the weather's.
What still nothing calls, of what draws:

- `src/opengl.cpp`: 0x5fb4b0, 0x5fba50 (the stop), 0x5fc270 and 0x5fc890 (not
  reachable, docs/RENDERER.md), 0x600010, 0x600040 (a film's frame: Wine plays
  none, docs/RUNNING.md), 0x601fa0, 0x602020 and 0x602050. All match but 0x5fc270
  and 0x602050.
- `src/terrain.cpp`: 0x621b40, 0x6223d0 and 0x6230d0 (`Graph.Tunnels.Test`).
- `src/effects.cpp`: 0x5467d0, 0x5467f0, 0x546820, 0x546880, 0x5468c0, 0x54f9c0,
  0x54f9d0, 0x54fd10 and 0x54fd20, the last an equivalent.
- `src/weather.cpp`: 0x56f9a0, 0x570a70, 0x570c20, 0x570d70, 0x570db0 and
  0x5726c0, of which 0x570a70 is an equivalent.

The game makes tracks (0x4b4390) only on ground of kinds 1 and 3 (sand gives
1), which the skirmish's map hasn't, so `marks` makes them as it would. The
parameters are the update's: `tools/par.py dump` of `Update001.wd`'s
`EARTH2150.par` has the entries' numbers, the first archive's are others.

Hashes say that two batches differ, not by how much. A renderer that isn't the
original's, with vertices off in the last bit, will differ in most batches:
compare its pictures, or the boxes, and record the values if that's not enough.

### The units' ticks and arrays, artefacts, and the window

The rest of the easier functions around the units' base class
(`src/unitbase.cpp`, `src/unitroot.cpp`) and what stands beside them:

- `src/unitbase.cpp`: the constructor and the destructors, how a unit is
  saved (0x40ca20, 0x40cdb0), its tick (0x40e8e0, and 0x40eb60 for an
  artefact's carrier: cooling, the electronics coming back, repair every 16
  ticks, the shield), a shot's hit (0x40da00), the best unit around by
  distance, hit points or electronics (0x4126e0), and the nearest of its
  player's buildings of a kind (0x412f50).
- `src/unitarrays.cpp`: the arrays of commands and of units found
  (0x77ef4c), with the quicksort (0x416390) that 0x414040 has inline once,
  and the building of a kind that's next in turn (0x4131f0).
- `src/artefact.cpp`: `Artefact`, 0x416800 to 0x416f10.
- `src/objectmap.cpp`: the live objects by their number (0x7aaeb8), which
  only a multiplayer game fills.
- `src/mapfind.cpp`: the object on a tile of a layer, by kind.
- `src/window.cpp`: `WindowProc`, whether the game stands still (0x40b320),
  and the ticks' and frames' intervals (0x40b540 to 0x40b680). The three
  intervals are `volatile`: every function that has them reads them again
  after writing them, and 0x40a7d0 to 0x40a830 match because of it.

An array whose size is known not to be 0 before the loop counts down
without the test (`if (count != 0) for (; count--; )`), 0x413640.
### What the vehicles do next, and their ticks

`src/vehiclenext.cpp`: what a vehicle does once a step is done: on the
ground (0x4aa400), in the air (0x4adf70), and how high it flies on the
spot (0x4b21e0). The steps are a turn, from the middle of a tile to its
edge, from an edge to the middle or to another edge, or a wait, with the
times and frames in the tables at 0x764720 to 0x76480a.

`src/vehicletick.cpp`: the tick (0x4a8be0), by the action's state. All of
it is in a `__try`: a vehicle that faults is taken out of its list and its
part, what it held of the ground or the air is freed, and the game goes on.
The lists' tick (0x4c4b50) counts a fault as an empty list, and sending a
list to a point (0x4c40d0) counts one in the search for a route (0x567810,
not written) as no route; both are in `src/unitlist.cpp`.

`src/repair.cpp` has the actions 19 to 22 taken up (0x530a10) and the tick
that does them (0x52f9f0): the states 47 to 50 repair, capture, paint and
better the object. `src/vehicle.cpp` has the reader and writer (0x4a7e60,
0x4a81f0).

None of the ten matches; each was run beside the original with an
emulator, the three with a `__try` also with a call in it that faults. In
0x4adf70 the original reads two variables nothing has set when the low
bits of +0x15a are none of 8 to 11; ours has what's in their slots then.

### A level's grid saved, and its .mis header

13 functions, 9 matching:

- `src/misheader.cpp`: the `.mis` header (`src/misheader.h`; a level's
  +0x48): read in both versions, written, its starting points set and
  counted.
- `src/levelsave.cpp`: a level read (0x5602a0) and written (0x560cc0): its
  edges, the header, the `.lnd` by name, the grid's cells and the rest; and
  the grid emptied (0x55fd50): objects, the regions (`src/region.h`) with
  the links between them, the tunnels dug, what's kept by tile.
- `src/steps.cpp`: what a step makes, by its entry's kind (0x4b9160).
- `src/mapview.cpp`: a texture's image by its number, and a use of it over.

The equivalents: 0x560cc0, 0x56b380 and 0x56b5f0 store the stream calls'
unused results elsewhere; 0x55fd50 walks the cells as 0x5640a0 does.

### The renderer's interface and the OpenGL backend

`src/renderer.h` is the renderer's interface (docs/RENDERER.md has it slot by
slot), `src/opengl.cpp` the OpenGL backend, `src/openglprocs.h` the table of
OpenGL's functions (`g_OpenGLProcs`): 51 functions, 32 matching.

The interface isn't a class. It's a table of global function pointers,
0x9fe170 to 0x9fe33c, all `__stdcall`, which the start of each backend fills
with its own (Direct3D 0x5c1fa0, Glide 0x5e5990, OpenGL 0x5fb620).

- The devices found (0x5ffc90, 0x5fef40), the library loaded (0x5cdce0),
  the pixel format (0x5fb4b0), the context and the table (0x5fb620).
- The frame, textures, blending, depth and filter, and triangles with one
  colour a vertex (0x5fbb10 to 0x5fd5e0), a rectangle (0x5fedf0), a
  film's frame (0x600040), the screen read back (0x601ed0).
- A node's faces, drawn or kept for the end of the frame (0x5fbbf0,
  0x5fec30), and its vertices lit by the sun and the lights near it
  (0x5fd650), by the sun (0x5fe610) or all one colour (0x5fe1e0).
- The terrain (0x600130), the arrows (0x603550) and what lies on a cell
  (0x603d40), textures laid on it (0x6021b0, 0x602820, 0x602ea0).

What the original does that a port should know:

- OpenGL never draws fog: its slot for it (0x600120) always disables it,
  and the triangles ignore their vertices' fog. Direct3D has it.
- 0x5fb620 means to read OpenGL's version from its string, but calls
  `scanf`, not `sscanf`. Its version number is the window's size instead,
  so the code for OpenGL 1.0 (0x5fc270) never runs.
- y goes up from the bottom for vertices under OpenGL and down from the
  top under the others (`g_projection_scale_y`'s sign); a rectangle's always goes
  down.

The sums of floats are in the original's order, and rounded where it rounds
them: at the 53 bits the FPU has under OpenGL, another order moves a
texture on the terrain by a last bit.

`make replay-check` runs under Direct3D and calls none of this, so it was
played with `tools/frames.py`: the skirmish (five frames, ticks 6200 to 7900),
the mission and the tutorial (three each, up to tick 6240). With these
functions ours and the rest the original's, each frame has the original's
calls and pixels. So do the skirmish and the mission with everything ours.
A last bit shows: while the farthest depth 0x614a90 keeps was off by one, the
mission's ground had other vertices, and about 1200 pixels differed by 1 or 2
of 255.

Not called in any of those games, nor in the scenes since ("Frames" above):
0x5fba50 (the stop), 0x5fc270, 0x5fc890, 0x600010, 0x600040, 0x601fa0, 0x602020
and 0x602050. Six of them match, and the two equivalents (0x5fc270, 0x602050),
as 0x5fe1e0, 0x602ea0 and 0x603550, which the scenes call, were run
beside the original in an emulator. Of 0x5fef40, the devices without a driver
weren't reached either way.
0x5fb4b0 (a match) runs only when the device has no pixel format of its own;
it didn't in the scenes.

The equivalents are other registers, stack slots and loops' directions;
config/hooks.tsv has each one's.

### The player and its part saved, a level gone, a row ordered from orbit (`src/playersave.cpp`, `src/levelgone.cpp`, `src/orbitrow.cpp`)

`src/playersave.cpp` reads and writes a player (0x46d750, 0x46de80) and its
part in a level (0x4c8080, 0x4c84d0), field by field, and moves the bar shown
meanwhile (0x46b9e0: each step has its share in the table at 0x788b68).
`src/levelgone.cpp` has 0x46e970: a level goes, and the player's part with
it. What the player keeps of its units, buildings and orders is let go of,
and what it paid for research counts as the base's. `src/orbitrow.cpp` has
0x473050: a vehicle ordered from orbit (command 0x124), or one for each
of a row of tiles (0x125), which the builder's walk (0x441eb0) finds.
`src/console_variables.cpp` makes nine of the console's variables.

Of the 17 new functions 11 match. The way the game's stream functions are
inline is in `src/serial.h`: a value read whose stream is asked whether it's
still good, though nobody uses the answer (`read_word`), gives the
original's code. Eight of the arrays' readers that were equivalents match
with it. Where the stream is only kept in a local nobody reads
(`read_value`, `write_value`), VC6 8168 stores it at another point, which
is all that 0x46d750, 0x46de80, 0x4c8080 and 0x4c84d0 differ in, but for the
order of a few loads and some stack slots.

All six equivalents were run beside the original's code on made-up states:
the savers and readers reached 96 to 100 per cent of their blocks, 0x46e970
88 and 0x473050 88. They agree, but for the two unset bytes after a position
handed over by value (0x473050 to 0x441eb0), which nothing reads.

### Saved games, and the starts of a game

`src/saved.cpp` has the saved games: written (0x466ed0) and read (0x466730),
the header the load dialog reads too, whether a file can be loaded
(0x467b20: its levels must be there, with the ids they were saved with), the
paths, by number (999999 is the last game played, 99999 the autosave, 20000
to 20003 the quick saves in turn, 40000 and up a mission's end), and the
titles. `src/start.cpp` has the starts: a campaign (0x464e60), a game from
the dialogs' settings (0x465ce0) and the editor (0x466270), and the sizes of
eight hash tables (0x464c50). `src/state.h` and `src/progress.h` have what
they share: the change of state and the progress window.

Two orders of the replay's own save the game and load it (`hook/saves.cpp`).
Type 0xfff9 saves: to `replay.sav` in the run's output directory (under
`build/`), or, by its first parameter, as the game does itself: 1 its quick
save (0x4691f0), 2 the save at a mission's end (0x467270). Type 0xfff8 loads
`replay.sav`. The load pauses the game first, as the game's dialog does, and
runs from the window's thread: a tick thread told to stop during a tick
leaves without releasing its semaphore, and the next one waits for it
forever. Loading sets the tick counter back, so the trace goes on from the
save's tick as another part, and the check compares every part.

- `save` is the skirmish, saved at tick 7480 and loaded at 7680
  (`config/replay/save.tsv`), then
  saved quickly four times, so that the fourth empties the first's slot, and
  as at a mission's end.
- `savelc` is the campaign's base, saved at 6845 and loaded at 7045
  (`config/replay/savelc.tsv`).

A saved game is never the same bytes twice, with our functions or without.
The header has an id made for the file and the time. An object is written
with its address, which names it to those that point to it, and with
PlacedObject's +0x4c and +0x50: the numbers of the frame (0x9fe274, counted
by the drawing, 0x5e2760) and of the main loop's round (0xa60f8c, counted by
0x688fa0) in which it was last seen. How many frames there have been by a
tick depends on the machine. So does GameInterface's +0x1fc, written by
0x47da80: the main loop's rounds since the program started (0x77ad2c, counted
by 0x40ab60) when the game was made, less 10000.
So the check compares each saved game with ours to the original's, and the
original's to the one of the check before (kept in `build/lostsouls/replay/`): it
prints both counts, and fails where ours differs and the original's two runs
don't. The first check has nothing to compare to and says so. What a save
holds is also checked by the game going on from it.

The equivalents differ in registers, stack slots, or the order of the
branches, and each reason is in `config/hooks.tsv`. 0x4652f0, which
fills the campaigns' dialog, is in `src/campaigns.cpp`.
### The schema's objects, the music and what else stands on the map (`src/schema.cpp`, `src/music.cpp`, `src/scenery.cpp`)

0x4b8fd0 to 0x4c0900 is the end of the parameter database and a class of the
map's. `src/schema.cpp` is 206 functions the compiler made itself: for each
of the 101 objects and the two arrays that say what a parameter file holds,
the one that makes it at start and the one that takes it down at exit. The
file is only the objects' definitions, and VC6 makes the functions.
`src/paramfile.cpp` has the rest of the database: the `.par` files loaded,
the first and those after it (0x4baa50, 0x4ba780), and a file's value and id
in the index (0x4baca0). `src/music.cpp` is the music (the game's +0x2dc),
its tracks and what a saved game keeps of them.

`src/scenery.cpp` is Scenery, what stands on the map without being a
unit, told apart by the bits of its entry's value 0x54. A bridge's tiles are
changed as it's put there and taken away, and the vehicle on it is hit
unless it can be on the water below. A wall looks at the walls beside it, takes the
piece and the turn that join them, and tells them to do the same. Another
kind is where vehicles dock (0x4c0570, 0x4c0880).

`tools/fcompare.py` no longer counts what follows a function: a size in the
map that runs into the next function is cut there, and the padding after the
last `ret` is left out on both sides. Two rows that were equivalents only
for that are matches.

0x54be40 and 0x54bfb0 are PlacedObject's methods, though neither uses its
object: their callers here set `ecx`.

### The meshes' readers

`src/mesh.cpp`: the header every `.msh` starts with
(`Mesh::ReadMeshHeader`, 0x5fac40, the meshes' base's slot 4),
a geometry mesh (0x612e40, `GeometryMesh`'s slot 4) and its chain of
nodes (0x6126d0, `MeshNode`); src/mesh.h has the header's and the
node's fields (docs/FORMATS.md, "Meshes"). The first two match. The
header's blocks are read as the game reads them, a block at a time into
fields of fixed width that hold no pointers. The node reads its vertex
count and blocks in an inline function of their own (with the three
returns in one, as the original has them), the faces' and the keys'
arrays through MFC's SetSize inline (`array_set_size`) or out of line
(0x612ea0, 0x613120), and one variable for the name's length and the
four counts. It's an equivalent: after the faces, VC6 8168 puts the
count's address in edx where the original has eax, three times. The
four replays agree; each game reads 42 to 115 geometry meshes through
0x612e40 and 11 to 58 headers through the original's address (the
trees' reader, 0x5d4800, calls it). 0x6126d0 counts none: only ours call
it, 0x612e40 and itself for the next node, straight.

### The game's arrays, what lies on the ground, and the shots (`src/gamearrays.cpp`, `src/groundobjects.cpp`, `src/harvester.cpp`)

0x491db0 to 0x4a510a isn't one thing. It starts with the rest of the game
object (`GameInterface`): its commands sent and carried out for the other
machines (0x492c80 to 0x4949xx), then its arrays out of line (0x43a420 to
0x498ed0) with a few functions the linker kept one copy of for everybody
(0x4969b0, 0x409790, 0x497830, 0x4048d0). Four classes on the map follow:
a mount that turns by itself (0x498ed0, the kind 0x802), what a vehicle
lays on the ground (0x4994b0, 0x801), the vehicle the script natives
0x49c850 to 0x49cdd0 ask about a building and a tile (0x49a130,
0x4c00101; its natives between its slots) and the shots (0x49ce10,
0x10401), whose tick is a function by kind (0x49d150). The last few, from
0x4a2ca0, are the shots' helpers: what a point or a line hits.

100 functions, 87 of them matching: how those arrays are made, resized,
read, written and let go of; the first two classes but for 0x499060 and
0x499750, their ticks' work; the vehicle's slots the natives call, and how
it's let go of; the shots made of an entry, given their unit and their
target, and let go of. Three things the matches needed: `novtable` on an
array's class, or the compiler stores a vtable of its own; a virtual call
on a local through a pointer, as an inline function has it, since VC6 binds
it on the object itself; and the call's function in the order of the
original's `case`s, which the comparer tells apart (0x49d150).

The 13 equivalents: eleven streams' functions, whose unused results VC6
8168 stores before the next arguments and the original after some of
them; 0x49a130, the order of a constructor's stores; and 0x49cd80, a word
read as a word where the original masks a dword.

### The rest of the game object, and a building's tip (`src/received.cpp`, `src/buildingtip.cpp`)

What was left of 0x491db0 to 0x499600, 66 functions: the commands and the
records other machines send, decoded and carried out (0x4934d0 to
0x495ba0); the players' files' ids (0x496160 to 0x4963e0); the tip of a
building the mouse stays on (0x496590 to 0x496a20); the groups a building's
vehicles go to (0x4920c0, 0x4924e0); the question before a mission is left,
the pause and the voices (`src/interface.cpp`); what the mount 0x802 does
around it (0x499060); and arrays out of line.

53 match. Of the 13 equivalents, ten differ by registers and the order of a
few loads. The other three (0x491db0, 0x491de0, 0x491e10) are static
strings' destructors the map cuts into pieces, so the comparer sees only
their start; the original's 40 bytes are the same as 0x491e40's, which
matches, but for the string's address. Their later pieces
aren't functions and have no rows.

0x4953b0 copies a name into 256 bytes without looking at its length: the
original's bug, kept.

### The views, the looks and the stack of windows (0x668e00 to 0x683900)

A map first. Nothing in the range calls DirectPlay or Winsock, and there's
no lobby code: the network game's setup is before it (0x64afb0 to 0x65ce10),
DirectPlay after it (from 0x68f000).

| Range | What it does | Evidence |
|---|---|---|
| 0x668ef0-0x6693df | a frame's views and windows drawn (0x668ef0); what's under the mouse, a view or a window, and the cursor for it (0x668f50, 0x669240) | calls 0x5e4e20 and 0x67b2e0; callers 0x5e2760, 0x5e3f60 |
| 0x669400-0x669e5f | a level given its cameras and views, and taken from them (0x669400, 0x669640); the screen's state set (0x669850) | `g_views`, `g_levels`; callers in `src/levels.cpp` |
| 0x669e70-0x66b08f | a message wrapped into lines and shown as labels in the panel `g_text_panel` (0x669e70, 0x669fa0, 0x66a240), the marks in its text found (0x66af80) | the labels' constructor 0x638730 |
| 0x66b090-0x66b60f | the game's speed, the window with the level's map (`MapScroller`) | `src/views.cpp` |
| 0x66b610-0x66d6ff | cameras (`Camera`), views (`View`), and their arrays | vtables, `src/view.h` |
| 0x66d710-0x66e99f | the statics of the looks, fonts, sounds, textures and windows; a look read (0x66dc90) and the file of them (0x66e190) | the arrays from 0xa5e444 to 0xa60168 |
| 0x66e9a0-0x670c3f | fonts: their files found and kept by name (0x66e9a0 to 0x66ebe0), one read or drawn by GDI (0x66f400), a character's rectangle | CreateFontA, DrawTextA, GetDIBits, the registry |
| 0x670c40-0x67a8af | a window's images (`WindowLook`): the look's pieces (0x671830, 14,964 bytes), the text laid out (0x674fb0 to 0x678e70), the caret, a picture | vtables; slot 4 of the windows' root |
| 0x67a8b0-0x67dd6f | the root window's own slots, and the stack of windows: drawn, ticked, given the mouse and the keys, removed, reordered | `Window`'s vtable, `g_shown_windows` |
| 0x67dd70-0x67ee1f | those arrays' and maps' SetSize and destructors | vtables |
| 0x67ee20-0x680b9f | menus from the program's resources (`MenuItem` an item, `MenuWindow` a menu) | GetMenuItemCount, GetMenuItemInfoA |
| 0x680ba0-0x6839ff | the window a mission is chosen in, with the turning globe | the ids of its meshes, from `MissionDialog\EarthZ` on, and of its texts, `translateChooseMission` and others |

Four files have the small and the middling functions of it:

- `src/looks.cpp`: the arrays' and maps' statics and destructors, a look's
  states let go of, a state's piece and texture, the images' destructors.
  `src/looks.h` has the types.
- `src/windowstack.cpp`: the stack of windows and what the root does when
  it's placed, drawn, moved and hit; the character of a text at a point;
  a piece repeated along an edge.
- `src/menu.cpp`, `src/menu.h`: the menus' items under the mouse, their
  bits, a menu shown, its items' and columns' places.
- `src/cameras.cpp`: a camera and a view made, a camera put in a view, a
  record gone from under the others, the frame's drawing.

Every window on the screen is in one array, the last the topmost. A click
goes to the window that has the keys if it keeps the mouse too, else to the
topmost at the point; a key goes to the one that has them, else down the
stack until a window takes it. Drawing starts at the last window that covers
all below it, one layer (slot 8) at a time.

VC6 needs the holders of a window written so that a set returns what it was
given (`(held && captured) || held.set(topmost)`): then the six functions
for the mouse's buttons match. In a `__try` every inline accessor's result
keeps a stack slot, so `count()` and `at()` have to be used where the game
used them (0x67a8b0, 0x67b2e0).

Equivalents run beside the original on made-up states agree, but for two
kinds. 0x67a8b0 and 0x67b2e0 have `__try` frames, which that harness can't
run. 0x679740 hands a 16-bit state over with the high half of a register
that isn't cleared; the original hands over the whole field. The callee
(0x497830) takes 16 bits. The harness's stand-in for it takes 32, and where
those look like an address it writes there, so eight of 80 runs differ.

Left: the big ones (0x671830, 0x671240, 0x674fb0 to 0x678e70, 0x66f400,
0x66e190, 0x66dc90), the fonts' files, the levels' views (0x669400, 0x669640,
0x669850) and three functions of the mission window (below).

### The menus' making and the mission window

The menus' making and layout (`src/menu.cpp`, 0x67f4e0 to 0x680ba0): 9
functions, all matching.

The mission window (`src/missionwindow.cpp`, 0x680ba0 to 0x683970): the button
over the first view that opens it, or ends the mission from its view, and the
window's own procedure, a globe that turns with a mark for each mission.
g_mission_window_state's bits say what's shown and what's moving. 12 functions, 11
matching; 0x6815c0, which shows the button, has one test's arms the other way
round. A look by its number and the button's place are inline functions that
return a value: written in place, the registers differ.

Left: 0x681910 (the lists and buttons), 0x682100 (the globe's meshes and
marks) and 0x682710 (the mission's text cut into lines).

## What the instructions tell

`make tellcheck` (`tools/tellcheck.py`, after the objects are built) compares
each function that isn't a `match` with the original's by its instructions
alone. It follows a value from where it was loaded (a field, a global, a
call's answer) and lists the places that one side treats as signed and the
other as unsigned (`jl` for `jb`, `movsx` for `movzx`, `sar` for `shr`,
`idiv` for `div`), the virtual slots and the strings that only one side uses,
and the bytes of arguments taken off. `ALL=1` adds what the compilers often do
differently themselves: calls (inline on one side), constants and fields' bytes,
and where a value is told apart (less than 5 here, than 4 there). What an
inlined function, a folded constant or a pointer moved by a loop explains is
left out of those.

It finds what `equivcheck` misses: a comparison that needs a negative value, a
command that needs a rare kind, a branch that Lost Souls added and no run got
to. A function that `equivcheck` agrees on can still be listed here, and be
wrong. The usual cause is one type (`field_10[]` is DWORD: compared with an
int it's unsigned), so look at the field's or parameter's type first.

What was read and is right goes into `config/tellcheck.tsv` (
`config/tellcheck.tsv`) with why, and isn't listed again.

`make consts-check` (`tools/constcheck.py`) does the same for the constants:
the fields, the bits of a field, what a field is compared with and the
variables that only one side has, or the original more often. Bits that one
side tests and the other only sets or clears are `tested`: a mask that lost
one of its bits, though the function has that bit elsewhere. `--all` lists a
mask that the other side has only in parts, too. What was read
goes into `config/constcheck.tsv`. An
item `*` is for all of a function's, where another check covers them (the two
functions of SSE, by hand-check).

Its silence proves little. Of 95 errors planted in our own `equiv` functions, a
random few of each of fourteen kinds, it lists 17 by itself and 32 with
`ALL=1`: every wrong string (8 of 8), 7 of the 24 wrong signs and widths, but
only 3 of 18 dropped conditions, 4 of 17 dropped calls or stores and 10 of 27
wrong bounds, comparisons and numbers, all but two of these only with `ALL=1`.
Of 68 numbers put off by one in comparisons, `--kind bound` lists 54 (79%).
A sign shows
only where the value is widened, shifted or compared, and what's kept in a
local isn't followed far. So it goes beside `equivcheck` and reading, not
instead of them.

`make floats-check` (`tools/floatcheck.py`) follows the FPU through each side,
every way into a place by itself, and lists the sums that are of the same terms
in another order (`order`) or rounded to a float at another place (`round`).
Both change the last bit, which `equivcheck` by itself lets pass (it allows 16
in a float's last place), and a unit moved by one ends elsewhere after some
minutes. VC6 orders a sum as it likes, whatever the parentheses say: `added()`
(`src/terrain.h`) keeps an order, `rounded()` a rounding. `OUT=1` looks at our
functions that are in no table. What was read and makes no difference goes into
`config/floatcheck.tsv`. Where a value
can't be named, its sums are only counted. `--all` lists what one side alone
computes as well (`only`): most of it is a matter of names, but a missing
rounding can hide there, so those lines are to be read too. The proof is
`equivcheck.py --exact NAME`, or hand-check.

## Whom they call

`make calls-check` (`tools/callcheck.py`, after the objects are built) counts the
calls in each function that isn't a `match`, by whom they call (a function, a
vtable's slot, an import), and compares the counts with the original's. Nothing
is run. What the compiler does by itself is taken out by rule: equal ends joined
or repeated, a slot's call that is direct on the other side, a function in line
on one side, the C library's own. What's left is `missing` (ours never makes the
call), `extra` (the original never does) or `count`, with `not run` where no run
of `equivcheck` got to it.

What was read and is right goes into `config/callcheck.tsv` (
`config/callcheck.tsv`): address, callee, why. What comes up after
that is new: read it first.

Arguments, conditions and the order of calls aren't looked at. `make calls-test`
runs the tool on small made-up functions, among them one call too many, one
missing and one to another function.

How much it sees was tried with errors planted in our compiled functions (three
in each that has nothing listed, `--plant 3`): of the calls turned to another
function 2,337 of 2,607 are listed, of those made twice 1,958 of 2,603, of those
dropped 2,072 of 2,791. The rest hide where equal ends are joined or a callee is
in line, so an empty list doesn't replace reading what no run reached.

## Read before or after a call

`array[i] = call()` works out the place after the call in VC6's code when it's
written so, and before it when the place is a reference; an argument of an
inline function is worked out before what the function does, and a `const &`
one where it's used. The original has all of these, and where the callee
changes the field in between, the two aren't the same. `make late-check`
(`tools/latecheck.py`, Lost Souls) lists the candidates without running
anything: beside each call that both versions make, the fields that one loads
before it and the other only after it, if the callee may store at that offset.
It follows the code to the next calls, sets those calls side by side that have
the most alike about them (a compiler joins the ends of ways that are alike, so
their number differs), and tells fields by their offset alone. So a listed
function is read (`FN=` shows both codes at the call), and some are nothing: a
local's release elsewhere, the same address by another base. All that both
lists had were read, and what was real is mended; `make late-test` tries the
tool on made-up functions. In our code it came from an inline function's
by-value argument (`T *const &` reads it where it's used), from a member kept
in a local, and from a comparison whose call isn't on the original's side.
With `--again` it lists the fields that both read before a call and only one
looks up again after it, along every way to the next calls: a switch on a
state whose case ends by a call that may move the state on, where the original
asks about it again (0x45be20, 0x52f9f0). Most of that list is nothing: the
same code laid out in another order.
`equivcheck --change N` finds the same by running, where an input gets there.

## Running both

`make equivcheck` (`tools/equivcheck.py`) runs the original function and our
compiled one in an x86 emulator (Unicorn, one of the tools' Python packages;
nothing of it ships), on the same made-up states, many times, and compares
what each does. It's for the functions marked `equiv`: the replays play only
some of them, and reading misses things.

```
make equivcheck                       # every equiv and fix row (some minutes)
make equivcheck FN=0x41f120           # one function, by address or name; V=1 for the details
make equivcheck OBJ=part              # every function of src/part.cpp
make equivcheck STATUS=match SAMPLE=200
make equivcheck TREE=../w-other FN=...  # another checkout's objects (after its make hook)
make equivcheck BREAK=7 SAMPLE=100    # test the tool: break our bytes 7 ways each
make equivcheck-test                  # the tool on small made-up functions, without the game
```

**What's run.** Nothing the function calls runs: each call is written down
and stood in for, both sides getting the same result and the same effects
for the same call. Memory is made when it's first read, from the run's seed:
small numbers, flags, the constants the function compares with, or pointers
to further made-up objects, whose virtual functions are known by where they
came from. What the original stops at teaches the tool what's a pointer.
Code and constants are the executable's own, and so is `.data`, but for what
an instruction stores to and what starts as zero, unless the code shows that
to be text (a literal's end, an empty string some code scans). The inputs
are steered: what was read before a branch nobody took is changed until the
branch goes the other way.

How many bytes a virtual call takes off the stack comes from the depths where
paths meet and from the methods at that offset of the game's virtual tables
(`config/classes.tsv`): none that takes another number is assumed as long as
the function's own depths can be explained without.

**What's compared.** The calls in order, each one's target, `this` and
arguments; all memory outside the frame as it stands at each call and at the
end; the result (both halves of one of 64 bits); the saved registers and the stack. The order of stores
between two calls, and what's left in the frame, don't count.

- A narrow argument or result counts only in the bytes its type has: VC6
  leaves whatever was in the rest of the register. Which bytes an argument
  has comes from what the callee reads and from our declaration. Where the
  callee reads more than we declare, a difference there is shown softly. So
  is an upper half that's plainly left over: an address's, or in ours
  another with other leftovers in the registers.
- A function we declare `void` fails if it leaves another `eax` than the
  original does and a direct caller in the original uses it (or hands it on
  to one that does). If only pointers lead to it, there's a note.
- `fs:[0]`, the chain of exception handlers, must be put back. Nothing is
  thrown, so a `__except`'s block isn't reached.
- What nothing has written (locals before they're set, registers a call has
  clobbered) has other contents in each of three more runs of the original.
  What varies among them doesn't count, and a run whose course depends on it
  is left out.
- What an argument points at in the frame is compared, as far as the
  function has written it. The first dword counts, unless the callee was
  run by itself through all its blocks and never read it. The dwords
  behind it may be other locals: unless the callee was seen to read them, a
  difference there is shown softly. Where a callee's runs show that its next
  argument is the size (the streams' calls), only that many bytes count.
- `ecx` counts if the callee reads it before setting it, or hands it on to a
  function that does (0x429250 only passes its `this` to 0x429280).
- An output the callee's code writes on every path to its return is always
  filled; one it writes on some paths is, in some runs.
- What Windows fills in is filled whole (`FILLS` in the tool): that the call may
  fail isn't tried.
  So is the dword that `sscanf` reads to and that `strtol` puts the end in.
- `ecx` and `edx` hold something else after each call, but where the function
  goes on with what it had there and the callee never touches it (VC6 knows
  what the functions of its own file use), or where the result has 64 bits.
- Two addresses of constants are the same if all the bytes there are, never
  if the game writes to them. A difference prints the strings.
- A static of ours is paired with the original's from where the two
  functions refer to it. If the pairing isn't plain, the function isn't run.
- A callee only one side calls, because the other has it inline, is run in
  both. That's noted under the result.

**What it says.** One line a function, with the blocks reached and the runs
that ended; more in `build/equivcheck/ADDRESS.txt`, everything in
`build/equivcheck/results.tsv`.

| verdict | meaning |
|---|---|
| `agrees` | no difference, and at least 90% of the blocks of both were reached |
| `agrees, part` | no difference, but the rest of the code wasn't reached: read that part |
| `agrees, but` | a difference only if a call changes memory it may not touch, or in something that may not count; the line says which. Read it |
| `disagrees` | a difference: ours is wrong, or the tool is. The `.txt` has the shortest run that shows it |
| `differs: fix` | the same for a `fix` row, which is meant to differ |
| `not run` | with the reason |

A number that differs from the original's only in its last bits is never passed:
it's an `agrees, but`, marked `(rounding)`, and the line says in how many runs.
What a function returns in the FPU has to be the same to the last bit. That shows
a sum added up in another order only where a run's numbers bring it out.

What differs only in runs whose made-up calls write where their arguments point,
or change memory, is an `agrees, but`. For what's passed to a call that has to be
shown: without the calls' doing (or with memory from the start as they left it) both
versions get to that call and pass the same; or what's passed rests, in one of
them only, on what a call left in a local; or on the same fields in both, one of
which was loaded again after a call. Otherwise it's a `disagrees`.
So is what's passed before both stop at the same place.

Two compilers can take a value that is no number (a NaN) different ways at one
comparison: 12.00.8168's `<` holds for it and the game's compiler's doesn't.
`--numbers` makes up no such value (nor -1, whose bits are one). A function that
disagrees and agrees with `--numbers` differs only there, or for a -1: read which.

A difference is put down to such a value ("only for a value that is no
number", an `agrees, but`) by one test only: with the same values, every x87
comparison that came out unordered is made to come out equal, in both versions,
and then nothing may differ. So it doesn't matter which cell held the NaN, or
whether it was worked out (0/0), and a difference with another cause stays a
`disagrees` though a NaN is about. The first form of the test, which took NaNs
out of the cells, counted small negative whole numbers as such and hid planted
mistakes; `tools/equivcheck_test.py` (`no_number`) has eleven.

How many bytes an import takes off the stack comes from VC6's libraries. Where
VC6 isn't, it comes from `import_sizes.tsv` beside the map, which any run where
it is writes; without either, what lies past an import's arguments is compared.

A disagreement is only the tool's fault once the original's code shows why.
0x60cf70 was taken for a false alarm, two copies of one string, and was a
wrong string.

**What it can't see.** What a callee makes of its arguments, and anything
that needs two functions together. A block it doesn't reach (some can't be:
the inlined half of a `SetSize(0)`, say); the `.txt` lists them. A loop that
runs for thousands of blocks. The upper bytes of a result we declare
narrow, or a `void` function's that only virtual calls use. Whether a declared type is right, if both
sides move the same bytes. (Which results have two halves was checked otherwise:
the functions after whose calls the original's callers read `edx` are those we
declare so, and no others, December 2026.) Two statics of the same kind exchanged throughout.
At most four minutes of the processor's time (`--time 2`: twice that, for a
slower machine) go into one function, so the largest are barely covered
(0x70ff60: 19%, 0x70e3d0: 8%).
Reading what one callee does with its arguments stops after an eighth of that.
Blocks that no run comes to: a callee that only one side has there makes the
verdict `agrees, but` and is named; a store there isn't compared.
A read of a local that nothing has set, where the original does it too. And
it runs our function alone, not the hook around it: `make replay-check` is
still needed.

**When a block isn't reached**, values can be given for a function in
`config/equivcheck.tsv`, one cell a line: the address, the cell's path as
the reports print it (`*` for any hex digits), its values in hex separated
by commas (`|80` sets bits, `@PATH` copies another cell), and a note. Four
runs in five then use them; with `=` before the values every run does, for what
the game never has otherwise (the one vtable whose class has the method, a
count that is never negative): say in the note how that's known. For the path, `CALLEE>arg0+4`, `CALLEE>ecx+4` or
`CALLEE>[address]` says what a call leaves there (an array's length, say); an
import goes by its name, `SystemTimeToFileTime>arg1+0`, a virtual one by its
path, where `*` is any object: `[*+a8]>arg0`.
What a call returns is `CALLEE()`; a virtual one, `[[ecx+0]+98]()`. A
callee's own lines hold too when it's run by itself to see what it reads and
writes. `CALLEE>out arg0` says besides that the callee doesn't read the place
before it writes it, so that what was there isn't compared: read all of the
callee before giving one. Where a run shows that it does read it, it's compared
all the same. And `run` for the path, with callees' addresses for values, runs
those themselves instead of standing in for them (`--real` for one function:
a `memmove` that shifts a queue). `longer`, with a number, lets a run do so
many times as much as the longest otherwise: a loop over a picture's pixels.
`returns`, with callees (addresses, or a virtual one's path), says that they give
back the place they're told to make something in: each has then made it there.
`size CALLEE argN`, with a number, says how many bytes the callee reads of what
argument N points at, so that what lies past them isn't compared.

**An `agrees` is one sample.** The inputs come from one seed and go where the
two codes they're given lead, so another sweep may find what this one never
tried: `--seed N` makes other inputs, `--lead ours` goes after our branches and
comparisons first, and `--change N` adds N inputs on which the calls change
memory. There, what one side keeps over a call and the other loads again after
it is told by itself (`only ours loads [ecx+dc] again after ...`), with the
stores the callee has to such a cell: each is read, since it's a slip of ours
where the callee may change it. `--beside TREE` takes two versions of ours, and
runs the inputs that a check of either chooses on both: whether a difference is
new, or was there and not come upon.

**How well it does** (December 2026). Of 800 `match` functions, picked by a
hash, none disagrees; 98% of their blocks are reached. Then 300 functions'
bytes of ours were broken, up to seven ways each, one at a time:

| break | how many | noticed | only softly | missed |
|---|---|---|---|---|
| a branch turned round | 394 | 97.7% | 0 | 9 |
| a comparison off by one | 75 | 74.7% | 1 | 18 |
| a constant changed | 400 | 91.0% | 5 | 31 |
| a store dropped | 281 | 96.4% | 2 | 8 |
| an offset changed | 484 | 95.7% | 2 | 19 |
| all, in code it reached | 1593 | 96.2% | 9 | 52 |
| all, in code it didn't | 41 | 17.1% | 1 | 33 |

Again in December 2026, on 129 functions (up to five breaks
each, the ones both versions had), before the checker learned to try values
together, to leave unread outputs out and to guess less, and after it: of the
breaks in code it reached, 96.9% of 524 were noticed before and 97.3% of 526
after; 13 were missed.

The misses that were read mostly change nothing a caller can see (a store
that's written over, a limit that gives the same either way), but not all of
them were read. So an `agrees` is good evidence for the code it reached, and
none for the rest; a loop's or a range's limit is what to check by eye.

**What still disagrees** among the `equiv` rows, as far as it was read:

- Real, but small: the last bits of floats, where ours rounds at other
  points (0x5fe1e0, 0x60d690). 0x614a90, 0x614fd0 and 0x61d750 were listed
  here until they were made to round as the original does. 0x625e40 to
  0x625f80 leave another `eax`, as destructors whose result nothing should
  use.
- Made-up numbers that are NaN, which compare by the operands' order
  (0x610470, 0x5fd650; 0x600130 probably).
- The tool's: outputs nobody filled. `sscanf` "succeeds" without writing
  (0x60e1f0, 0x65f360), a stream's read fails (0x56ec60), a callee sets an
  output only sometimes (0x451060). Each side then uses what its own slot
  held. And the unused half of a dword (0x535270).
- 0x70ff60 hasn't been settled. 0x603550 can't be run: its statics can be
  paired with the original's in two ways.
### The shots (0x49ce10 to 0x4a6930, `src/shot.cpp`, `src/shotarrays.cpp`)

What a shot (`Shot`, `src/shot.h`) does from tick to tick. It's shot
at a point (0x49dcd0), an object (0x49dfe0) or a point of an object's part
(0x49e210), set going by its kind (0x4a2ca0 to 0x4a3e30), and moved by the
function its kind has (`field_78`):

- 1, 3 and 15 (0x49f960) are there at once, and do their harm a share at a time;
- 6 (0x49faa0) turns to where it's shot at, then goes there, then straight on;
  with another `field_80` it follows its target (0x4a0560), and so does 9
  (0x4a0c50), which falls (17, 0x4a1370) once its target's gone;
- 7 and 14 (0x4a1b70) go up, are gone for as long as it takes, and come down;
- 10 (0x4a1760) falls as it goes; 12 and 13 (0x4a29c0) and 16 (0x4a2800) go
  straight; the kinds without one of their own drop (0x4a26a0);
- 18 (0x49f670) is a wave: those in reach are hit as it comes to them, less the
  farther they are.

On every new half of a tile, and on each tick while it's close to something,
0x4a42c0 says what's at the next point (0x4a4c80 for a shot that follows its
target): nothing, something close, something hit, or the level's edge. A shot
goes through its own unit and through the units of its player's part, unless
that's what it was shot at. 0x49e8e0 does the harm to an object, 0x49ead0 is for
the ground and what a vehicle laid there, 0x4a5830 and 0x4a5d10 leave the mark.

Two of the original's own: 0x4a2ca0 stores the heading where the slope goes,
then the slope over it, so the kinds 12 and 13 keep the heading they had; and
0x49faa0 tests a flag (`field_11c`) it only ever sets to 0.

The angles are 256 a turn. The directions come from `src/angles.h`, a table of
arc tangents (0x775ec8) by the smaller side over the larger; a part of a length
goes through a `float` in memory and is rounded there, as `nearest` does it.

45 functions, 17 of them matching. The equivalents are the same work with other
registers and another order of blocks. Each was run beside the original on
made-up states, and they agree, but for the fourth byte of a facing (three
bytes) that 0x4a5830 hands on, which nothing reads. The least reached are
0x4a6180 (36% of its blocks), 0x4a42c0 (72%), 0x4a4c80 (76%) and 0x4a0c50 (79%).

0x4a2310 (those that shoot rockets down told of one) keeps what it has found in
a sorted set, now in `src/found.h`. So does 0x49eca0 (all around a point), which
is still the original's.

### The rest of 0x74d5a0's vehicle and the laid object's tick

`src/harvester.cpp` has the rest of the vehicle of the natives 0x49c850 to
0x49cdd0 (0x49a110 to 0x49c4a0): read and written, its tick, its states and
what it takes on. 0x499750, in `src/groundobjects.cpp`, is a laid object's
tick: every seventh it looks for an enemy on its tile, and goes off under it.
With the shots' two and the small ones beside them, 26 functions, 16 of them
matches. The equivalents:

- 0x49a460 and 0x49a5c0 (the stream calls' unused results), 0x49b680,
  0x49bbc0, 0x49bdc0 and 0x4a6930 agree beside the original, with every block
  reached but in 0x49bbc0 (81%).
- 0x49a860 and 0x49c0a0 agree but for bytes nothing reads: a register's upper
  half pushed with a byte, and what's after a position's six bytes.
- 0x499750 agrees, 79% of its blocks reached.
- 0x49eca0 is written but left out: the emulator never gets into its walk over
  the map's cells, and no replay calls it.

Two functions are too long for that search and have a check of their own, for
Lost Souls. `make register-check` runs the natives' registration once on each
side and compares its calls in order, then again with allocations that fail.
`make index-check` (`tools/indexcheck.py`)
runs the index's builder, its reader of files and archives and its removal of
names whole, over the original's own streams and maps, with Windows' file and
registry calls answered from made-up files, and compares the two indexes. Every
second run is of a few names, ids and stamps in files written anew between, so
that copies meet and tables empty. With
`--install`, it's the install's files, compared also with what `tools/wd.py`
reads. Locals are filled with one byte first: the original compares a file's stamp it
hasn't set when the index has the file already.

`make queue-check` (`tools/queuecheck.py`) plays a network game's turns with
two to four machines, each an emulator with the whole executable, by our
functions and by the original's, the receiving thread and its sender too.
DirectPlay's slots are answered by a network that
loses, delays and reorders what needn't arrive, while orders are given and
machines pause, stall, fall silent and leave. Every message, order carried
out and event has to be the same, byte for byte, and the machines left have to
carry out the same orders in the same sequence.

`make hand-check` (`tools/handcheck.py`) runs single functions that
equivcheck's made-up callees can't take far, with the game's own functions
under them and Windows answered: the texts' coding, a line of chat, the
start's check of the files, the crash's report, numbers and ids read from a
line, texts put together and cut, a script's image read, linked and kept, a level's
ground worked out, the map editor's slopes, and its panel with every page and
control.

`make goal-check` does it for the `RegisterGoal_*` natives, 126 of one
shape, whose strings equivcheck doesn't make up.

`config/proven.tsv` names what such a check proves, with what it
covered, and what somebody other than its writer read whole:
`tools/hooktable.py` puts those in the table by it, and says so in their
notes. Everything else has to have 60% of its blocks run by equivcheck.
Nothing notices when a function in that file changes, so check it again then.

What equivcheck disagrees on goes in only by `config/hooks-read.tsv`
(`hooktable.py read`): somebody who didn't write it read it block by block and
says what the difference is, for the code with that hash and no other.

### Reading what no run reached

`agrees, part` says nothing about the blocks no run came to: somebody has to
read them against the original, and a table row counts once that's done.
`make blocks FN=NAME` (`tools/blocks.py`) makes it short. It runs the function
for a minute, then shows each hole: the blocks of the original's that hang
together and that nothing reached, and beside them ours that correspond, found
by the branches that lead there (the same runs came to them), the calls, the
numbers, the fields and the variables. Lines that are the same but for the
registers stand beside each other, a `|` marks the others, and what only one
side has is named first. It shows by what condition each side goes there, which
is the first thing to read: what's inside is of no use behind the wrong one.
"Both made to go in there" is a hint: from runs that came to the jump before,
the jump is turned on both sides, and what they do then is compared. That says
something about what's in the hole, nothing about the condition.

```
tools/blocks.py show NAME --minutes 5     # a longer run first; what it reaches needn't be read
tools/blocks.py read NAME WHO "the same"  # recorded: config/blocks-read.tsv
tools/blocks.py list 500000 580000        # the table's functions with something left to read
tools/blocks.py check                     # rows whose code has changed since (make blocks-check)
tools/blocks.py take FILE                 # what equivcheck --blocks printed on another machine
```

After the holes come the ways: where runs came to a block and to one it leads
to, but never went from the one to the other. A wrong turn there shows in no
block.

A row has the address, the name, the hash of our code, the blocks (offsets,
the original's `|` ours; `50>75` is a way), who read them and what was found. It holds for the
code with that hash only. A later run that reaches more leaves it as it is; one
that stops elsewhere shows the blocks that weren't read. Runs of the same code
add up in `build/lostsouls/equivcheck/unreached.tsv`.

Two kinds of block aren't left to the reader. `tools/x86dead.py` works out, for
each version by itself, which blocks no state leads to (VC6 leaves many where a
destructor is inlined after its pointer was set to null): they aren't counted.
It knows a range, a few numbers or some bits of each register and cell, forgets
all memory at a call but the locals nothing points at, and all that a pointer
may point at when another is written through. Of the blocks that runs of 7,831
functions reached, it calls none dead; equivcheck refuses a function where a run
reaches one. And a block that's reached only where the original then stops (at a
null pointer, in a loop of billions) counts if ours stops at the same: the calls
and memory up to there are compared, but of what's stored after the last call
only what both stored. The report says how many those are.

### Two versions of ours

An equivalent that's written better compiles to other code, and its proof
against the original was for the code before. `tools/samecheck.py` proves the
new version against the old one instead, which is quicker and can ask more:

```
make samecheck BASE=COMMIT FN=NAME        # none named: each function whose compiled code has changed
tools/samecheck.py --base COMMIT -v NAME  # with the listing of what's left to read
tools/samecheck.py --base COMMIT --keep WHO "what reading showed" NAME
```

The commit's source is compiled too, and both versions run in equivcheck's
emulator on the inputs its search finds. Both come from one compiler and nearly
the same source, so they have to make the same calls with the same arguments in
the same order, store the same bytes outside the frame in the same order
between two calls, and give the same result to the last bit. A function that's
in line in one version and called in the other is run in both. At the end, on
each input that came to something new, the numbers that don't change its way are
made any number, because the search prefers small ones, and small ones hide a
wrong mask.

What no run comes to is made to run: a jump that was only ever taken one way is
found in both versions by the values it compares, run after run. If both ask
the same of the same values, both are turned there, and what they do then is
compared. The jumps' reading is tested by itself (`make samecheck-test`).

**The rule.** A function whose base version has its proof (its row in
`hooks.tsv`, its unreached blocks read) keeps it if samecheck finds the two
versions the same and

- every block of both was run or made to run, or
- the ones left, which it lists, were read beside each other by somebody.

`--keep` writes that down in `config/same.tsv`: the hash of the new
code, that of the code before, what was compared and what reading showed.
`tools/hooktable.py` and `tools/blocks.py` then take a verdict, a reading or a
row of blocks of the older code for the newer one's, and the row in `hooks.tsv`
says so. Rows add up: a third version may rest on the second. A base without a
proof passes none on.

The verdicts: `same`; `same, read` (the same, with blocks left to read); `same,
but` (the same except for what it names: a store in another order, or a value
that one version keeps over a call and the other loads again, with the callees
that would have to change it); `differs`, with the first differences.

How far it gets depends on the function's size. `CarrierVehicle::tick_action`
(208 blocks) compared with itself had every block run, `advance_repairer` (245)
all but 13. `Vehicle::next_way_in_air` (721 blocks before its cut, 638 after),
given 15 minutes for the runs and 15 for the jumps, showed no hard difference in
3,289 runs, but 94 and 78 blocks were left, and some differences that only
turned jumps or changed memory gave were unexplained. On a function this large
it shortens the reading and doesn't replace it, so that one has no row: its
proof is what it had against the original. A cut is best made so that VC6's code
stays the same, or in a function small enough for the tool to close.

Mistakes planted in the source of those three and compiled with VC6: 17 were
compared (calls swapped, writes lost, comparisons turned round or off by one,
wrong states, fields and arguments), and all 17 differed. One, a wrong mask
(0xf0 for 0xe0), was missed until the runs with numbers of full width were
added. Another gave the same code, and one (two counts raised in the other
order) wasn't run to the end.

What it can't tell: that the base was right (that's equivcheck's and the
reader's), what callees do to memory beyond what's made up for them, and
anything on a way that's listed as left.

## Probes

The replay harness (docs/ROADMAP.md, phase 2) records the game's state as
it plays, to compare a run with our functions against one without. A probe
is ours, called in place of one of the original's calls: one line of
`config/probes.tsv` names the call site (an `E8` call, which the build
checks), its callee, and the probe in `hook/`. With `E2150_TRACE` set to a
file (`run.py start --hook --trace FILE`), the DLL points those calls at
the probes and opens the trace; without it, nothing changes.

The first probe is on the tick thread's call of the world tick
(0x40ae53, `tick_world`, a `__stdcall`): after each tick it writes a
record of the tick counters, the game's state, the three random
generators' states and the game's setup (each player's race, by number:
`g_players`, the race at +0x2c of `Player`, `src/player.h`; the
current level's cells), then a record of each player's part in each level
and of each live object in every level's cells, and a hash over those
(`hook/trace.h`).

The grid is `g_cells`: 64 cells a row, a cell four tiles each way,
each null or a list of the objects in it (items at +4, count at +8). The
world tick walks up to four levels (`g_levels`; the game has a surface
and tunnels), each with the tiles it covers at +8 to +0x14, and each
level's tick (0x5640a0) walks its cells and ticks every object whose bit 0
at +4 is set, dropping the others from the list. After the world tick
`g_current_level` holds the current level (0x4c8bc0's). The levels share the
grid, each in a region of its own: a campaign's base at cells 0,40 to
16,60, its mission's level beside it. The objects go into the trace level
by level (the order of `g_levels`), cell by cell, in each cell's order,
each cell once (`grid_cells`, `hook/world.h`), so a mission is traced while
the view is still on the base. Units are found by their cell in the same
cells. Every class seen in the grid
is a map object (`MapObject`, `src/unit.h`), and an object's record
holds:

- its class (its vtable) and cell;
- its position, the three words at +0x24 (x and y in 256ths of a tile,
  z's top three bits the layer: the position natives read their high
  bytes, `src/natives_unit.cpp`), and the bytes at +0x2a to +0x2c. The
  byte at +0x2a is the heading: in the skirmish's trace it turns as a
  vehicle does, 0 going up the map (y falling), 224 up and to the left;
- what the Get natives return, through the slots they call: hit points
  (slot 50), shield (52), temperature (56), electronics (58) and
  ammunition (60). In all 39 classes on the map object these read fields
  and nothing else, but ammunition, which in the units is the sum of the
  slot 60s of the four objects at +0x70 (0x410240; in 0x751ef0 plus
  +0x198): their classes haven't been checked one by one, but in the 39
  that slot reads too;
- for a unit or a building (slot 0's bits 0x101; all 16 such classes are
  on `CActive`): the type of the command it's carrying out (+0xd4),
  how many it has in turn (the array at +0xdc), the bits at +0xd8 and the
  index at +0xf0 that 0x40e620 steps through them with; and for a
  building of the kinds that hold money (+0xfc 0xb or 0x1f), the money it
  holds (+0x21c), which `GetMoney`'s 0x4c9980 adds to the player's.

A player's record is its part's money fields (`PlayerPart`: +0x48,
+0x134, +0x13c, +0x16c), read directly: `GetMoney`'s 0x4c9980 drops the
dead buildings from the part's list as it counts, so calling it would
change the game. Then its player's research and production
(`PlayerResearch`, the player's +0x58, `src/research.h`): how many
research items it has (the sorted array at +0xc, which `AddResearch`'s
0x52aac0 adds to), how many production records, and a hash over all 24
sorted arrays' words and each record's id, entry and bits (a record's
other fields include pointers), with the player's research queue folded
into it: the array at +0x12c (`ResearchQueue`, entries of 0x2c bytes,
each an item's index, its state and its progress) and the entry being
researched (+0x140), whose counts the record also carries. The player's
diplomacy ("Diplomacy" above) and the part's copy of its friends (+0x20)
are in the same hash.
A record is in it whole: what it makes, its costs, its places and its name.
`E2150_RESEARCH_DUMP=N` writes each player's records, queue and research
items at world tick N to `research.dump`.

The objects' slots are virtual calls, but every one reads and returns;
slot 0 returns a constant in every class.

A move given to a unit doesn't show at +0xd4: the units' slot 377 hands
it to the unit's own script (0x5363f0, 0x5364a0, by the command's kind of
parameters), and +0xd4 is the command from the unit's list. What a
unit's script holds isn't traced: its variables include objects'
addresses, which needn't be the same from run to run.

An object's +0x64, -1 from `PlacedObject`'s constructor, is what the
multiplayer encoder (0x493bd0) sends to name a unit. The earlier probe
read it from every object, and one of class 0x7573b8 held a value that
differed from run to run: that class is the map object alone, 0x3c
bytes, so +0x64 was past its end. `E2150_GRID_DUMP=N` writes the objects
at world tick N to `grid.dump` (cell, a unit's +0x64, vtable). The world
tick runs only in a game, 20 times a second.

`tools/trace.py show [-v]` lists a trace's games and records (with `-v`,
each one's players and objects); `trace.py diff A B` finds the first tick
where two games differ and says what differs there: the tick's own fields,
then the first player or object whose record differs, by its class and
cell, and each of its fields that differs. `replay.py check` says the same
when a game's two traces differ. A trace is about 5.5 KB a tick in the
skirmish (120 objects), 14 MB for a run.

`make replay-check` (`tools/replay.py check`) is the harness's test: it
plays each of its games twice through the hook DLL, once with every
function of `config/hooks.tsv` ours and once with all but the `fix`es the
original's (the clock fix stays, or the game would race on a fast CPU),
and the two traces must agree tick for tick. `replay.py play TRACE
[--game G]` plays one. Each run starts a fresh player and runs 2400
ticks, two minutes of game time.

The original's runs turn every function off with `*` and keep the fixes
with `!NAME`. Until this was found, they named every function, a list
that outgrew what the DLL reads once the table passed about 70
functions, so they ran with all of ours: the check compared ours with
ours. Each run now reads `hook.log`'s count of the functions made ours
and stops if it isn't the one intended.

The check's runs (each game with ours and with the original's) play side by
side, each a `run.py` instance of its own (`E2150_RUN`, docs/RUNNING.md),
and at four times the game's speed (`--speed`, default 4): the DLL sets
the clock's rate (`g_clock_rate`, in kHz) four times too low before the
game measures it, and every reader measures it only while it's 0, so every
interval the game times is four times shorter, the tick thread's among
them. The traces compare tick by tick and a paused game runs no ticks, so
the speed changes only how long a run takes: the campaign base at 4 and 8
times agreed with it at 1 over all 1200 ticks. The check takes about
ten minutes here on a busy machine (with four games, on an idle one, it was
three and a half): a minute or so of menus and briefings, then the 2400
ticks, which the games side by side play at about 20 a second each, not 80. `--jobs N` plays N at a time. The games:

- `skirmish`: the menu's first map on its own starting conditions ("Map
  default"): each side's base, turrets and a few vehicles, ED ours and UCS
  the computer's. The computer builds, spends and produces tanks, and the
  orders of `config/replay/skirmish.tsv` ("Orders" below) send one of our vehicles
  towards its base and tell the computer's first tank to attack our
  turret; on the way the tank meets the vehicle and shoots it until it's
  destroyed, about 1800 ticks in. The menu's default, one vehicle a side,
  did little in a minute: a vehicle moved.
- `lc`: a new Lunar Corporation campaign, in its main base, with no
  orders. Its script runs the mission natives: goals, briefings, the
  camera, a timer, the research and buildings allowed, a unit sent to the
  starting point (`CommandMove`). Each briefing pauses the game; when the
  trace has stopped growing for a few seconds, the harness presses Return,
  which closes it. A paused game runs no ticks, so the moment doesn't
  matter.
- `tutorial`: the Lunar Corporation's tutorial, a mission with its own
  map, three units and a script that briefs and then waits on the
  player, with no orders; its briefings are closed the same way.
- `mission`: the same campaign's base, and at tick 6445 its mission 0,
  chosen by the harness (`config/replay/mission.tsv`, "Orders" below).
  Its level loads beside the base's at the next tick, its script and its
  units run, and the trace holds both levels.
- `save`: the skirmish with other orders, saved and loaded, and `savelc`: the
  campaign's base, the same ("Saved games, and the starts of a game" below).
- `ui`: the skirmish again, played by mouse and keyboard ("Input" below).
- By input: `ui2`, `battle` to `battle3`, `goals`, `natives`, `keys`,
  `ed` and `ucs`, described in `tools/replay.py`'s head; "Scripts of ours"
  below for those that have one.

The three call 169 of the table's 1132 (the skirmish 94, the base 131, the
tutorial 49), where the two before called 143.

The menus are driven through `xdotool`, and a busy machine can lose a key or
a click, or draw what it does late. So each one is waited on: the part of the
screen it changes must change and come to rest, or it's given again
(`until` and `until_changed` in `tools/replay.py`). At a slow frame rate the game misses
about half of the clicks, with our functions and without. A click on the new
player's name shows by nothing but the letters typed after it, so the two are
given together until there are letters (`named`). A retry prints a
line, and an attempt that fails keeps its last screen as
`build/lostsouls/replay/GAME-SIDE.attemptN.png`. The first key still waits 15 seconds
after the main menu shows. Then the first tick's setup must be the one the
drive intends (`SETUP`: the players' races, the level's cells, and the objects
on the map by class and cell), or the game is stopped and played again, three
times at most, and the check fails with "setup". The objects are in it since a
skirmish on the menu's own starting conditions (one vehicle a side, races
drawn at random) came out with the map's races, and the check took it for a
difference at tick 1. "differ" is then a game that plays differently, not one
set up differently; a fault of ours in making the map would also say "setup",
in every attempt and only in the run with ours.

What the traces have shown so far:

- The simulation's random numbers are three LCGs (MSVC's constants,
  inlined at 92 sites), in `g_random_state`, `g_second_random_state` and
  `g_land_random_state`. 0x64c3a0 sets all three to 1 when a game starts, so a
  game's random numbers depend only on what happens in it.
- In a skirmish, every write to the first comes from the tick thread
  (a watchpoint on it, below), so the frame rate doesn't move it.
- A skirmish side left to chance is drawn with the C runtime's `rand()`
  in the menu (0x650270). It's never seeded, so 1 at the start of each
  thread, but the menu thread draws from it a varying number of times. Two
  runs with sides left to chance can start different games, so the
  harness plays a map whose starting conditions set the sides.
- With every object's position, heading, hit points, the Get natives'
  values and its commands, and the players' money, research and
  production, the original agrees
  with itself and with ours over the 2400 ticks of all the games.

## Orders

A replay needs the player's orders given at the same tick every time. The
game gives them two ways. In a single-player game the interface applies an
order to the selection as soon as it's given (0x493430 calls
`FUN_004caa10`), from its own thread, at no particular point of a tick. In
a multiplayer game it encodes the order (0x493bd0) and the tick thread
decodes and applies it before a world tick (0x4941d0, 0x494330), but the
encoding names units by an ID (+0x64) that's -1 in a single-player game.

So the harness gives orders its own way (`hook/orders.cpp`), at a tick
boundary, on the tick thread, as a script native does (`CommandMove`,
0x58be70): a new command (`allocate_command`'s pool, `construct(type)`)
for each unit, given through the unit's slot 377 (`src/unit.h`), then
released.
Units are named by their place in the grid at that boundary, their cell
and their rank among the cell's live objects, which is the same from run
to run while the grid hash agrees.

- `run.py start --hook --trace T --record FILE`: the probe on 0x49344e
  (the interface's call of `FUN_004caa10`) takes each order instead of
  applying it, holding its units; before the next world tick it's written
  to FILE and given.
- `run.py start --hook --trace T --orders FILE`: before each world tick
  the orders FILE has for it are given.

An order's target (an attack's unit, an escort's, `field_24` of the
command, `src/command.h`) is named the same way, and held while the
command is, as `CommandAttack` holds it.

`config/replay/GAME.tsv` holds a game's orders, one a line: the
world tick counter, the command's type, its 0x14 bytes of parameters (the
command's fields from +0x10 to +0x20, little-endian: `hook/world.h`,
`PARAMS`), its target as `cell:rank` or `-`, and its units as
`cell:rank`, or `pN` for player N. The check's five were written from a
trace (`trace.py show -v`): each unit and target where the trace has it
at that tick, in a run with the orders before it. An order whose unit
isn't there is given to none, which the trace shows as nothing happening.

The second has our builder build a research centre. The parameters of a type
are what the code that makes such a command sets, and the computer
player's AI makes the build order (0x1c, 0x57c910) for a builder: the
tile's x and y at +0x10 and +0x11, 0 at +0x12, the building's turn at
+0x13 (the global 0x9fbb68), and at +0x1c the building's entry id in the
parameters (its group's index << 16 and its own, as 0x4bb340 gives it:
`tools/par.py dump`). The Lunar Corporation's buildings are ordered
another way, through the player (0x124, 0x57ccb0). The AI's
0x105 (0x57d170) has a building make something: 1 at +0x10 and +0x11, and
at +0x18 the id of one of the player's production records (0x52e240
looks it up). A record's bits say which buildings make it (0x20 those
of kind 5 or 0x20, 2 of kind 7, neither of kind 6 or 0x20: a building's
kind is its entry's value 31, docs/FORMATS.md) and its +8 is the entry it
makes. The records are made in the game; `E2150_RESEARCH_DUMP` lists
them. The third order has our base (`EDBBA`, kind 5) make record 1, a
harvester (`EDUOH1`). `tools/mis.py dump` gives the level's starting
objects by their entries' names, and so which object in the trace is
which.

Some commands are a player's, not a unit's: the types 0x116 to 0x126
that the player's part carries out at once (`carry_out_player_command`), as the
diplomacy natives give theirs. An order for `pN` is given that way, to
player N's part in the current level (`hook/orders.h`, `PLAYER_CELL`).
0x116, which the research dialog makes (0x48eb60), puts a research item,
by its index at +0x18, in the player's research queue, with the ones it
needs that the player hasn't got (0x470090). The research centre then
researches it, paying as it goes. The items are the parameters' items
(docs/FORMATS.md). The fourth order has player 0 research item 5, one
of ED's that needs no other. Then it's held and let go on (0x118, twice),
taken out of the queue (0x117) and queued again, which plays the queue's
code in `src/research.cpp`.

A builder's works on the ground are the commands 0x1d to 0x1f and 0x21 to
0x24, one for each of the works 2 to 8 (0x540c00): the first tile's x, y and
layer at +0x10 to +0x12 and the second's at +0x13 to +0x15. Our builder, done
with the research centre, is given 0x1d (work 3) at tick 7050 and 0x1e (work
4) at 7660, which play `src/builder.cpp`'s points: it digs, and stands lower in
the trace.

The production records' orders go in three ways. The game's own 0x119 and
0x11a remove a record and move one to another's place. A design finished or
changed comes from the design dialog instead, through a queue the part's
tick empties (0x4c8f70); the harness has orders of its own that make the
same calls (`add_design`, `change_design`), with a design made from one of
the player's records or from a unit: 0xfffe and 0xfffd. And some of the
code only runs for a dialog, a script or a saved game: 0xfffc asks a
record's questions (what a player could make of it, what fits it), 0xfffb
writes the records and the parameter database to memory, reads them back
and writes that, and 0xfffa enables or researches an item. What those three
get back (every answer, every byte written) is hashed into each tick's hash
from then on, so a wrong answer shows as a difference. `hook/records.h` has
the parameters, and `config/replay/skirmish.tsv` the orders.

The last orders are our buildings'. 0x102 switches one the other way with
its first byte -1 (0x424350), and 0x103 starts or stops its destroying
itself, ten seconds later. They play 0x41d8d0, 0x41d9b0, 0x4205b0, 0x420760,
0x420220, 0x422860, 0x421930 and 0x422380. A function of ours that only ours
calls shows as 1 in calls.tsv ("Counting calls").

The harness calls the game's functions through their own addresses, even
those that are ours (`through_original`, `tools/hook.py`): the hook's jump
is there when ours is on. Linked straight to ours, the original's run would
carry out the orders with our code and agree with itself.

A campaign's mission is chosen in its base on the globe (0x6812c0, the
dialog): when the dialog closes it leaves the mission's number for the
campaign's next tick (0x5742a0), which hands it to the campaign script's
event 0 (`src/script.cpp`), and the script loads the mission's level. The
click comes at no particular tick, and the world ticks on while the
dialog is open. So the harness has an order of its own, type 0xffff
(`MISSION_ORDER`, `hook/orders.h`): before its tick it makes the dialog's
call, with the number in the parameters' first word, and the mission
starts at a tick that's the same in every run.

`replay.py record`
records orders through the interface instead (`run.py click --hold`: in a
game the mouse is DirectInput's, which misses a quick click), but its
clicks were placed for the menu's default skirmish; `replay.py orders
FILE` prints a recording as those lines.

## Input

The orders above pass the interface by. The game `ui` plays through it, with
the mouse and the keyboard given inside the game (`hook/input.cpp`,
`run.py start --input FILE`). `xdotool`'s input can't do that: it arrives
when the machine gets to it.

The game's main thread draws in a loop, and each time round has the interface
read the devices (0x684270) and act, holding the semaphore that keeps the
tick thread out. From the first world tick on, a probe on that call
(0x66888b) hands the file's events to the two functions 0x684270 hands
DirectInput's to (0x6845d0 the mouse's, 0x6848c0 the keyboard's), and reads
no device. Everything after them is the game's own.

The two threads take turns: a tick, a frame, a tick. A paused game (the menu,
a dialog that pauses) runs no ticks, and its frames go on. So a frame's
number, counted from the first world tick, says when an event comes whatever
the machine's load. The clock is pinned as for "Frames" (`--pin clock`), and
in a paused game each frame moves it.

`config/replay/ui.input.tsv` is that input, a line for each thing done
(`tools/inputs.py` has the words): the frame, `click`, `drag`, `key`, and
where on the 1024x768 screen. Places are pixels, so they hold for the
skirmish's map, its starting conditions and that screen only.

As each frame begins, what the interface shows is hashed into every later
tick's hash: every window with those in it (class, place, state, text),
the game object's fields for what's being done, the selection, the camera, the
cursor and what's under it. So a wrong panel is a difference in the trace. The
trace gives only the hash; the logs say more: a line for each frame where
something changed, in `build/lostsouls/replay/ui-ours.input.log` and the original's
beside it, to `diff`.

What a window draws isn't hashed, only what it holds.

One thing in the file isn't the player's: `statistics` opens that dialog as
the end of a campaign's mission does (0x5733c0), since no key does.

To write such input, `run.py start --live` has the game wait at the file's
end for more to be added, so each step can be looked at (`run.py shot`) before
the next is chosen.

## Scripts of ours

About a third of the script natives are called by none of the game's own
scripts, so no game reaches them. `tools/scriptmake.py` makes a compiled
script out of a text of ours, and the player's own script lends it the rest
(its header, its data, its natives' table):

- `over PATH`: our calls take the script's place (a game type, a mission).
- `beside PATH`: they run before each of the script's states, which stay (a
  unit's script).

A line is one call, `OBJECT.NAME#INDEX(ARGUMENTS)`, the native by its place
in the registrations (`build/lostsouls/map/script_bindings.tsv`), its name for the
reader. What a native returns is added up, and `show @player` makes the sum
that player's money, `stir` draws random numbers by it: so a wrong answer
shows in the ticks.

`config/replay/GAME.script` and `GAME.*.script` are written into
the run directory before the game starts, where the game finds them before
its archives, listed with their sha1 in `scripts-of-ours.txt` there, and
taken out by that list when it ends. The player's files aren't touched: with
a file of the same name there already the game isn't played, and one that has
changed since it was written stays. A person's recording
(`tools/recording.py start`) has none: replay.py refuses its instance.
`tools/scripts_test.py` (in `make selftest`) tries all of that in a made-up
directory.

## The games played

`tools/replay.py` plays these, with what they do in
`config/replay/`. Each of the eleven described here agrees with the
original's in every tick, also after a save is loaded, and the saves differ as
two runs of the original's do: only in addresses and one or two other bytes.

By orders ("Orders"), 2,400 ticks each: `skirmish`, `lc`, `tutorial`, `save` and
`savelc`. The skirmish is on the menu's first map with its own starting
conditions, a builder a side: ours builds a power plant, researches and drives
off, and the computer builds its base.

By input, frame by frame ("Input"):

- `ui` (7,300 ticks): the skirmish through its interface: the design, research,
  alliance, save, load and options dialogs, building, producing, groups, a
  platoon and the statistics.
- `ui2` (5,000): the console, a defeat, the menus after it, a campaign's start.
- `battle` (5,000): two armies of every race's units, weapons and buildings, set
  on each other, with mines, aircraft, money into the transporter, and a save in
  the fight loaded again. The console makes them out of `battle.ours.con` and
  `battle.theirs.con`, which the harness puts in the run directory before the
  game starts: the game only finds the files that were there by then.
  `NewOne x, y, angle CHASSIS # WEAPON@SMALL_ONE` makes a unit for the player
  whose turn it is (`SwitchToPlayer`), without ammunition until `IDKFA` fills
  up what's selected.
- `battle2` (3,900): what `battle` leaves out: the transporters that carry a
  vehicle, a builder's bridge, artefacts, artillery, earthquakes, capture, and a
  save loaded again.
- `battle3` (4,400): supply depots and the vehicles that bring ammunition, a
  mine and a harvester, minelayers' areas, lines and points, repairers' modes, a
  tunnel's entrance and a tunnel dug below it, a pair of teleports, and a save
  loaded while that goes on. The console's `camera` brings the view back to the
  surface; Tab goes below. An area is two clicks, not a drag. An entrance the
  console makes has nothing below it: a builder's has. A supplier works for a
  depot once it's selected and the depot clicked.
- `mission` (2,800): a mission of the Lunar Corporation's campaign played to its
  end. `mission.tsv` sends the player there, the console's cheats take the
  enemy's base away, the script sees its goals reached, and the button that ends
  it shows the statistics. The next is chosen on the globe, saved and loaded.

`goals`, `natives`, `keys`, `mouse`, `weapons` and `ed` are described in
`tools/replay.py`'s head and in "Scripts of ours".

`replay.py crossed` loads the save that the original wrote in a game with ours,
and the other way round, and each its own as a control: all agree for `save` and
`savelc`, but for one random generator that no save holds.

What the harness has to know of the game: a move is command 0x7, a building
0x20, production 0x12e and research 0x152, and money is held in the kinds of
building 0xb and 0x20.

## What the windows showed

A game played by input leaves a log of what its interface showed
(`build/lostsouls/replay/GAME-SIDE.input.log`): a line for each frame where it changed,
with hashes of the windows' classes, places, states and texts, of the game's
mode, the selection and the camera, and the mouse, what's under it and the
dialog open. `replay.py check` compares the two logs line by line, as far as
the shorter one goes (a game is stopped some ticks after those asked for), and
says how many lines that was. It isn't what's drawn: a wrong picture, colour or
mesh is in none of the lines, `make frames-check` is for those.
`tools/shown_test.py` (in `make selftest`) plants a difference in every part of
a line and wants each found; with two real logs it does so in those.

A game in replay.py's `AFTER` is played on by its input when it has ended,
through the statistics and the menus. There are no ticks there, so the log is
all that's compared, and it has to reach the input's last frame.

The port runs a script's code by a machine that knows the instructions of the
game's own script compiler and stops at any other, so ours are made of those.
`tools/scriptmake.py test TEXT...` runs every state as i386 code, by that
machine and as the port's C, and compares.

A script of ours can ask for what the game never does. A native that's
given a unit where none was made returns 0 and does nothing, so a game that
agrees proves only what was called with something: look at the units in the
trace (`tools/trace.py show -v`) and at the calls' file.

## Recordings

The harness's own games are 2400 ticks long. `tools/recording.py` lets a person
play the original as long as they like, and plays the game again.

```
tools/recording.py start            # play, on your screen; leave the game when done
tools/recording.py check scratch/recordings/NAME-1    # the original again, then ours
tools/recording.py show scratch/recordings/NAME-1     # what the player did, by tick
```

`start` runs the original (every function but the fixes) at its own speed, with
its menus and its sound effects, in a Wine desktop on `$DISPLAY`: 1024x768, or
`--size WxH`. Its instance is `record` (`build/lostsouls/run-record/`, a Wine prefix of
its own), so `orig-lostsouls/` isn't touched and its saved games stay in
`build/lostsouls/run-record/out/Players/`, where the next session finds them (its
`DataPath` has that directory too). To go on from a game saved in another
install, copy its player's directory there. The music is off unless `--music`
(docs/RUNNING.md, "Wine"). Each game played, from its load or start to the
next one, becomes a directory in `scratch/recordings/` (ignored), complete in
itself: `start.sav`, `events.bin`, `trace.gz` and `about.json`. It holds no
path, and the player's name in the saved game is replaced by as many `x`.
A campaign's saved game can hold its missions' texts, which `start` says and
`about.json` notes: such a recording doesn't go into the repository.

**What it starts from** is always a saved game. A game that's loaded is one
already. Of a skirmish or a campaign just started, the game itself makes a
save (999999, "the last game"); the DLL loads it at the next frame, so the
player sees the loading window twice. That's because a game loaded doesn't go
on as the one that was saved: the traces of `save` and `savelc` before and
after their loads differ in the generators' states from the first tick, and
in the campaign in a vehicle's position. The start event has the three states as
the first tick found them, and playing sets them.

**What is recorded** is what reaches the world from outside the tick thread. The
main thread draws and has the interface act holding the semaphore the tick
thread ticks under (0x40ab60, 0x40ad30), so it all falls between two ticks, and
`hook/recording.cpp` reads it just before the next:

- the queue of each player's part (+0x10c). In a single-player game the
  interface puts its orders there, to units or a player (0x4caa10), and the
  designs made and changed (0x4ca420, 0x4ca770); the part's tick empties
  it (0x4c8f70). Units and targets are named by their place in the grid, as
  in "Orders". Nothing is taken from the interface or given in its place, so
  the game played is the original's;
- four numbers of the campaign's, where they changed since the last tick: the
  mission chosen on the globe (0x5742a0) and what closing the mission's end
  leaves (0x574290);
- the lines given to the console (0x666726).

The game's simulation also runs in lockstep between machines, so it can't
depend on the camera, the selection or the level shown, and those aren't recorded.
A pause runs no ticks, and the speed only spaces them. A save made while playing
isn't an event. No native that returns a value reads the interface's globals
directly.

**Played**, the saved game is loaded from the main menu, without the menus being
driven, and each event done before its tick: orders and designs put into the same
queue by the same functions. No dialog's pause lasts longer than a frame, and one
frame a second is drawn; ticks come as fast as the machine makes them.

`check` first plays the original against the trace of the recorded game itself.
If they differ the recording is bad: something reached the world that wasn't
recorded, and nothing is said about ours. Then ours is compared with that run of the
original. The traces are short (each tick's own fields and its hash,
`E2150_TRACE_TICKS=short`: 60 bytes a tick), as a long game's objects would take
gigabytes. So a difference gives a tick, and `check --detail TICK` plays both
again and compares every object of the ticks around it.

The run directory is `build/lostsouls/run-record/`. Films are passed over
(docs/RUNNING.md, "Wine"). Tested on a hidden display with five games, a
skirmish and the Lunar Corporation's campaign: building, orders, an order in a
pause, saving and loading, speeds, a mission chosen on the globe and lost. The
original and ours agree in all of them.

**A black window that never ticks** was seen once (22 December, 17:53) in more
than a hundred starts. Within the same ten minutes the desktop's compositor
logged 45 page flips timed out in the nvidia driver, against 11 in the rest of
the day. The game hadn't drawn the menu's 60 frames before the save is loaded,
so none of the recording had been played. `check` starts such a run once more and
says so; if it stands still again, look for the cause in the game.

**The first one played** was a skirmish of 80,681 ticks (67 minutes) and 875
events. It found a crash no scripted game reached: 0x559410 asks a building
whether it can stand where a transport is to put it (0x429250), and ours called
that as a function without a `this`. The replays never order a building from
orbit (0x124), and `equivcheck` took `ecx` for nothing to a callee that only
passes it on. With both put right, the game agrees in all its ticks.

What can make a recording bad: an order to a unit that has no place in the grid
(one carried by another, say), which `start` prints as "has no place"; an input
of the interface's not found yet; and an executable of another version. A change
of `src/` or `hook/` doesn't, but one of the trace's version does.

## Watchpoints

`E2150_WATCH` set to up to four addresses (hex, comma-separated) makes the
DLL watch each for 4-byte writes in every thread, with the debug
registers, and write a line to `watch.log` for each write: the thread, the
address, the instruction after the writing one, and the value. An
address ending in `x` (`E2150_WATCH=5868e0x`) is watched for being run
instead, which tells whether a function is called: its line has the
address twice, then the return address, the caller. The
threads there at load are armed from the loader's thread, the later ones
arm themselves. It works under Wine here even with ptrace restricted.

## Counting calls

Whether a replay runs one of ours is what makes it evidence for that
function. `E2150_CALLS` (`run.py start --calls FILE`, `replay.py play
--calls TSV`) counts the calls to every function in the table, with no
limit like the watchpoints' four:
- The jump the DLL writes at the original's address goes through a stub
  that counts first (`lock inc`), then jumps to ours.
- The counts go to the file every 20 world ticks while tracing. A replay
  stops the game by killing it, so nothing would run at exit.
- Only calls through the original's address are counted: the game's, and
  ours that go through a thunk. A call from one of ours to another in
  `src/` goes straight there. So each of ours also starts with a breakpoint
  that goes the first time it's reached (`hook/reach.cpp`), and a function
  that only ours called is given 1.

`replay.py check` counts in each game's run with ours
(`build/lostsouls/replay/<game>.calls.tsv`) and says how many of the table's
functions each game called, and both together.

## The windows and the simple controls

`src/windows.cpp` is the base of every panel and dialog, `Dialog`
(0x632620 to 0x637770): made from a style and a place, its children added,
found by their ids and removed, their texts read and set, its procedure
(0x635430 when it has none of its own), and shown or hidden. A window whose
look has values of kind 3 slides in and out, a step a frame by those
hundredths; field_48's bits 24 to 31 are the step. The mouse goes to the
child that keeps it, or the one at the point; the keys to the one with the
focus; what no child takes goes to the window's procedure as Windows'
message.

`src/controls.cpp` is `Control`, the base of every control
(0x637790 to 0x6384b0), and the simple ones: texts, images, movies played on
a texture, and buttons (0x6384b0 to 0x63b100). `src/controls.h` has what
these two files and `src/widgets.cpp` share inline.

`src/dialogmade.cpp` makes a window of a dialog's resource (0x632a80, both
kinds of template), each of its controls by the resource's class and style
(0x6345e0), and the message window with its row of buttons (0x633540). A
button (0x639730) is made with its text beside it as a control of its own,
or, for a frame around others, with the lines and corners as four parts.
`src/briefing.cpp` opens the briefing's window (ShowBriefing, 0x62ec80) and
has its procedure, and what ends the credits.

- **106 of 133 match.** The other 27 have their reasons in the table: the
  registers, the order of two instructions, or a return shared or not.
- A mistake of the original's is kept: 0x635a30, the slide of a window
  without steps, writes a tenth of y over x, and y stays whole.
- 0x67a010, which makes a control's images of a texture, takes the control
  in ECX, though 0x639210 never loads it: running both showed it.
- Not done: the briefing's texts put in lines (0x62f890, 0x62fdb0), the
  credits (0x631010, 0x6313f0, 0x631a60, 0x631f70), and
  0x62ec00, one of an array's small functions in another compiler's code.

## The maps' files and the campaigns' dialog

`src/maps.cpp` opens a level's two files, the map (`.lnd`) and the mission
(`.mis`), and writes them (LoadMisAndLnd, SaveMisAndLnd, LoadLnd).
`src/campaigns.cpp` fills the campaigns' dialog (0x4652f0) with those found.
`src/briefing.cpp` now fills the briefing's window too (0x62f0f0), and shows
its goals again as they change (0x62ff10).

- **15 of 21 match.** The other 6 have their reasons in the table: registers,
  stack slots and the order of a few instructions.
- 13 older equivalents match, most through the shared headers' inline
  functions: an array made or emptied in place, the counts of a level's kinds.

### The construction's designs

`src/design.cpp` (102) has what the construction (`ConstructionDialog` in
`src/dialog.h`) does with a design, `VehicleDesign` in `src/production.h`:
the object, its equipment's places, a script and a name.

- The design is `field_188`. Its cost, its time and what its parts add up to
  are shown again as it changes (0x508340, 0x5099a0, 0x5096a0). 0x4ff9c0
  finds whether it differs from the player's record it began as, by its
  parts, its script and its name; the button that changes the record is
  enabled by that.
- 0x4feb40 is that button: a new design is added (0x504b60), or put in the
  record's place (0x5050b0). With nothing changed, the one chosen is
  scrolled to.
- 0x5046f0 finds a record in the pages and shows its page with it chosen;
  0x506f10 empties the dialog; 0x506c70 lists the scripts a kind of unit can
  be given, with the one it has chosen.
- 82 of the functions let go of a string or an array when the game ends. The
  strings of functions that aren't ours yet are together at the file's start.

The models, five more functions in `src/construction.cpp`: scrolled back,
forward and to one (0x4ff060, 0x4ff280, 0x4ff4b0), one chosen (0x4ffb80),
and all the lists' controls closed (0x507eb0). The one chosen stays pressed
wherever it's scrolled to, and with it those of the same make.

100 of the 107 match. The 7 equivalents were run beside the original's code
and agree. 0x4feb40 is written but left out: the emulator reached 18% of its
blocks, and no replay calls it.

Not done, with it 29 functions, 55 KB: the dialog made (0x4fb450, 11 KB) and its
procedure (0x4f80c0), 0x504b60 and 0x5052f0 behind its buttons, a part put in
the design (0x5027e0), a unit or a record shown (0x503a20, 0x504340), the
models shown (0x506160), the pages filled (0x50ad10, 0x50b050, 0x50b700), and
0x4f8d90, 0x4f9a20, 0x4fa1e0, 0x4fa670, 0x4ffd90, 0x500340, 0x5015a0,
0x501890, 0x502020, 0x5059a0, 0x505dd0, 0x506630, 0x507360, 0x508430,
0x508b20, 0x50a170 and 0x50a530.
### Bridges, tunnels and corners (0x442310 to 0x449170, `src/ways.cpp`, `src/builderground.cpp`)

A bridge is one or two tiles wide. Whether it can begin at a tile is
0x442530, 0x442660 and, to a side, 0x4426e0; whether it can end at one, and
the height it then has, 0x443dc0 and 0x444090. 0x4434b0 lays the one-tile
way: each point's third word is 0 for none, 1 for a middle part, 2 for an
end. A tunnel's way is 0x445d60 or 0x446090, dug at once by 0x445e20 and
0x446150.

A builder at a point lists the corners of the ground it's to change there
(0x447cd0), gives them heights about their mean (0x448d20), and looks for a
tile to stand on (0x446750) that they don't make too steep (0x4472f0).

0x4429a4, 0x4429ad, 0x4429b6 and 0x4429be are targets of 0x4426e0's switch,
not functions. Not there yet: the way of a bridge two tiles wide (0x442a30),
bridges put down at once (0x4442a0 and 0x445340, with their arrays'
destructors 0x445300 and 0x445cc0), and the builder's own (0x449170).
## The map editor (src/editor.cpp, src/editorland.cpp and the other src/editor*.cpp)

What's in 0x6b7408 to 0x6e2780, 196 functions, by address:

| range | what | evidence |
|---|---|---|
| 0x6b7440 to 0x6b86d0 | the networking's containers: 24 destructors, `SetSize`s and map entries' makers | the classes 0x75a768 to 0x75a810 have no other code, and every caller outside is in 0x691370 to 0x6b72d0 (docs/SUBSYSTEMS.md, winsock and DirectPlay). Not ours to decompile |
| 0x6b8740 to 0x6b8a10 | the console's six commands of the editor | their names at 0x77353c to 0x7735b4, which start with `Editor.` |
| 0x6b8a80 to 0x6b8c30 | its statics made and ended, its defaults | the C runtime's table; 0x464e60, 0x465ce0 and 0x466270 set the defaults |
| 0x6b8d80 to 0x6dc860 | the map editor: `MapEditor`, the game object of the state 3 | its vtable; 0x466270 makes it after the parameters called `Editor`; the language keys it asks for start with `translateEditor` |
| 0x409790 | an array of numbers' `SetSize` | 70 functions all over the game call it |
| 0x6dc8a0 to 0x6e2550, and on to 0x6e41e0 | an assembler of x86 instructions, never used | below |

The assembler puts machine code in a byte array (`0x64a640`): 0x6dfba0 makes
`enter` (0xc8, and 0x66 before it), 0x6e1090 the loops from 0xe0 on, and the
operands it takes have a kind first. Its functions are only in the four
tables 0xa89a68, 0xa89b08, 0xa89ba8 and 0xa89c48, by how many operands and
which of 39 groups, which 0x6e3d90, 0x6e3e70, 0x6e3f90 and 0x6e40d0 fill as
the program starts. Nothing in the executable refers to the tables again, so
nothing can call it. The port doesn't need it.

`src/editor.h` has the class. `src/editor.cpp` has the commands, the
defaults, the brushes' size and force, the saving dialog's procedure
(0x6cc100) and what the editor gives up as a level goes (0x6cc5a0).
`src/editorland.cpp` has what's done to the ground: its kinds, its heights
turned over (0x6cd350) or made rough (0x6d4580), its water, its resources and
its tunnels. The game uses some of it too: whether a building's place is flat
or can be levelled (0x6c62b0, 0x6c5320), a field's resources (0x6d57d0), and
the panel made again when the screen's size changes (0x6dc4e0).

- **32 of 50 match.** The other 18 have their reasons in the table: the
  registers, the order of tests, or blocks joined in another way.
- 0x6d57d0 clears no more of its way back than it has used, as the original.
- 0x6c5320 adds up how much ground levelling a place would move, then throws
  the sum away and gives 0. Ours gives the 0.
- `config/equivcheck.tsv` has its first values: a place inside the level's
  edges for 0x6c5320, without which a tenth of it is reached, and the kinds
  for 0x6c2db0.
- For Lost Souls 69 more are written, and with them all of it: the
  constructor and destructor, its lists and first command
  (`src/editormake.cpp`), its tick and the commands it does
  (`src/editortick.cpp`), the level shown and checked before it's saved
  (`src/editorlevel.cpp`), the objects (`src/editorobjects.cpp`), the
  starting points and markers (`src/editorpoints.cpp`), the modes, the brush
  and a ground from a .bmp (`src/editorbrush.cpp`), the tiles marked under it
  (`src/editormarks.cpp`), the painting (`src/editorpaint.cpp`), the heights
  under the brush (`src/editorheights.cpp`) and the slopes limited
  (`src/editorslopes.cpp`), the mouse and the keys (`src/editorinput.cpp`),
  the menu and its dialogs (`src/editordialogs.cpp`, `src/editoropen.cpp`,
  the players' `src/editorplayers.cpp`), the panel's pages made
  (`src/editorpages.cpp`) with their rows of buttons
  (`src/editorbuttons.cpp`), its list (`src/editorlist.cpp`) and what its
  controls do (`src/editorpanel.cpp`), what's put, tunnels among it
  (`src/editorput.cpp`, `src/editorputchosen.cpp`), and the ground and kinds
  made at random by a spectrum of waves (`src/editornoise.cpp`).
- The main menu opens it, on a flat level. The same clicks in the original
  and with these functions (ground painted, a power plant put, saved) gave a
  .lnd and a .mis that are the same but for their ids, which are new each
  time. Heights changed by the brush depend on how long the button is held.

### The marks on the tiles

`src/marks.cpp` and `src/marks.h` are what the interface draws on the map's
tiles, at 0x538da0 to 0x544812: `OrderMarks`, the game's +0x3c (vtable
0x752bd0). What it is comes from the code. A mark is 5 bits of a tile's word
(`g_tiles`), from 22 for the surface and 27 for the tunnels.
0x53e0a0 fills `g_mark_pictures`, which picks each mark's picture, and the one
name in the code is the console variable that 0x538da0 makes,
`interface.DrawWaterBasePlaces`. It has:

- **The place of the order being given.** 0x539ca0 to 0x53a130 begin one,
  each with its kind (+8, 0 to 9): 3 and 4 a bridge,
  two tiles wide and one (0x442530, 0x442660), 7 from one tile to another,
  8 a building turned a quarter at a time (0x53be40). 0x53bfb0 ends it, and 0x53dda0
  marks it again under the mouse. 0x53a1f0 gives a command's marks and the
  kinds of ground its units go on.
- **The orders given** (+0x94, `OrderedUnitMarks`, 0x30 bytes): the player's
  buildings ordered first, then one for each unit, each with its marks
  (`OrderMark`, 0x6c bytes). 0x543270 and 0x5433b0 take the points a
  builder or a mine layer is done with.
- **How far the buildings reach** (+0x74, by their +0xe8, and by +0xec as a
  source), and the tiles that are dug, bit 19 (+0x88).
  0x53e610, 0x53ed80, 0x53eff0 and 0x53f0d0, which 0x484bf0 calls,
  show each or not.
- **Where a building of kind 7 can be** (0x5441e0), tile by tile as the
  camera shows them, the answers kept in a bit a tile.

0x53df30 brings it up to date every 10 or 15 calls.

- **36 of 59 match.** The other 23 have their reasons in the table, most of
  them registers and stack slots of the same loops.
- Running the three that test a tile's ground (0x53c490, 0x53c850, 0x53ce10)
  beside the original showed `g_terrain_kinds` to be a byte a tile, not a word
  of 32 bits.
- Not done: the cursor over a tile (0x53a530, 5 KB) and its near copy
  0x53b950, a building's shape (0x53d3b0), another by its
  direction (0x53d150), the marks found of units' commands (0x53f330 to 0x543540 but
  for the above), what marks one (0x543af0), the buildings' reach found (0x53e790), and
  the saved games' reading and writing (0x5391a0, 0x5393a0, 0x5446e0).
## The looks' files and the text's size (0x669e70 to 0x678e70)

`src/lookfiles.cpp`, `src/text.cpp`, `src/messages.cpp`, `src/viewarray.cpp`,
and more of `src/views.cpp` and `src/cameras.cpp`: 21 functions, 13 matching.

- A file with looks (0x66e190) names its textures and sounds, has its fonts'
  records and then its looks, each with its states (0x66dc90). Where a
  setting asks for it, every such file's fonts are made as the game starts
  (0x66e9a0) and kept by the file's name until it
  ends.
- 0x678e70 measures a line in a font, 0x6788a0 breaks a text into lines and
  0x6785d0 is what the windows call: a text's size, or the place of one of an
  edited text's characters. 0x670980 makes a character's rectangle.
- 0x668f50 and 0x669240 are the mouse over the views.
- The equivalents differ in registers, the frame's slots and where a return
  is laid out.
- Not done: the fonts drawn by Windows (0x66f400), the images of a window
  (0x671240, 0x671830) and of its text (0x674fb0), and
  0x66a240, the messages' word wrap.

## Not yet

- The comparer and the table know nothing of C++ classes yet: a method's
  decorated name pairs with `Class::method` in `config/symbols.tsv`
  (`fcompare.plain`), but no class has been written. CLAUDE.md's rules
  for them (real fields, virtual functions, each type once) apply from
  the first one.
- The replay harness (docs/ROADMAP.md) will be what proves a replaced
  function plays the same. It has its first probe, its traces with each
  object's state and the players' money, research and production,
  `make replay-check` with a skirmish that fights, builds, produces and
  researches, a campaign's base, its tutorial and a mission from the
  base, every level's grid, and orders by tick with targets, to units or
  players. Still to come: more of each object's state as its fields
  become known (a unit's script's state).
