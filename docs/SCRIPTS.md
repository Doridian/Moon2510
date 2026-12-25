# Scripts: the VM's native functions

Campaigns, missions, game types, units and AI players are compiled scripts
(`.ecoMP`, in `Scripts.wd` and the update archives). This is what is known so
far about how the executable exposes its functions to them, and how it calls
them. `make script-bindings` (`tools/script_bindings.py`) regenerates the
registrations' numbers here from the Ghidra project, into
`build/lostsouls/map/script_bindings.tsv`.

## Registration

One routine, `ScriptNatives_RegisterAll` (`006e8190`), registers every
native: **1346 registrations of 1188 distinct functions** (117 natives
are registered more than once, likely under different object types).
Each registration is

```
desc = operator new(0x3c);
ScriptNative::ScriptNative(desc, native, flag, name, return_type, arg_type..., 0);
```

- `native`: the C++ function the script calls.
- `flag`: 0 or 1. A native registered with 0 takes one argument more
  than its types list, first, before the listed ones. Scripts push it
  last, from the script's own frame. The evidence is the natives' own
  code: they remove their arguments themselves, and 1294 of the 1346
  registrations end in `ret 4 * (arguments + 1 - flag)`. Two more
  end in a jump. 49 are six natives (0x6ccd70, 0x6e8010, 0x6e8040, 0x6e8070,
  0x6e80a0, 0x6e8100), registered with flag 0 and one argument but ending in
  `ret 4`: the compiler's own helpers, which take no hidden argument ("The
  type helpers", below). The last is a mistake of the game's: native 356
  (0x4c6980, `UnitList`) is registered with one argument and takes two. No
  script of the game's calls it. One that did, by its registration, would
  lose its place on the stack and fault as it returns.
- `name`: always the same empty string (`0077ac84`). Names aren't
  attached here, and the routine references no native's name at all
  (its only strings are event and constant names). **Scripts
  call natives by their registration index**: the constructor appends
  each native to the table at `0x00a89d0c` and keeps its index, and a
  script's native calls are (code offset, index) pairs linked against
  that table (docs/FORMATS.md, "The compiled scripts"). The highest
  index any script uses is 1345, the last registration.
- `return_type`, `arg_type...`: refcounted type objects loaded from
  globals (`00a89d30`, `00a89d3c`, ...), the list ending in 0.

The type objects are all of one class (vtable `0075a9d0`, 0x60 bytes,
made at the routine's start), each with a kind number at +8 and its size,
4, at +0xc. What the natives do with them settles four:

| type object | kind | | registrations | evidence |
| --- | --- | --- | --- | --- |
| `00a89d3c` | 1 | an integer | 322 return it, 2710 arguments | `GetNumber` returns the player's number with it; `SetMoney`'s amount |
| `00a89d30` | 2 | a string | 2 return it, 1843 arguments | `EnableResearch`'s and `EnableBuilding`'s name, passed on as one |
| a local at -8 | | nothing | 990 returns | the return type of the natives that return nothing (`SetMoney`, `SetTimer`, `ChooseEnemy`) |
| a local at -0x70 | | a player | 2 returns, 18 arguments | `GetPlayer` returns a player's part, `ChooseEnemy` and `GiveTo` take one |

The others are locals of the routine too: -0xc (23 returns, 69
arguments), -0x54 (6 returns, 33 arguments: `GiveTo`'s second) and about 20
more with a few uses each. The `CommandUserObject` natives are registered
twice, for -0x54 and for -0xc.

**Natives share names.** 533 natives report a name that one to 126 other
natives report too, each registered with other argument types: overloads.
`GetNumberOfBuildings` is registered with one, two and four integers;
`RegisterGoal`, `AddBriefing`, `SetConsoleText2` and
`SetConsoleTextCol2` 126 or 127 times each, for the combinations of their
arguments' types. The two `GetMoneySentToOrbit` share their types too.
An overload is named by its script name and its registration index
(`GetNumberOfBuildings_537`, `_538`, `_539`; `RegisterGoal_940`, ...),
which is unique, needs no knowledge of the types, and leaves the types in
`build/lostsouls/map/script_bindings.tsv`; `tools/script_bindings.py --propose`
writes them.

`ScriptNative::ScriptNative` (`006e76a0`) is the descriptor's constructor
(vtable `0075a9f4`): it copies the name, stores the native, takes a
reference on the return type and appends each argument type. The class
name is ours, descriptive: the executable has no RTTI.

## Errors and names

When a native gets bad arguments it calls one of the 16
`ReportScriptError_*` functions (`006e44c0`-`006e4790`), one per argument
signature (`_V` none, `_I`/`_II`/... integers, `_S` a string, `_X` a
pointer, mixes), passing the object, **its own name**, and the arguments.
This is the evidence for natives' names:

- 741 of the 1188 natives report a name;
- 208 names are reported by exactly one native. Those natives are named in
  `config/lostsouls/symbols.tsv`, each with its registration index;
- four names (`AddBriefing`, `RegisterGoal`, `SetConsoleText2`,
  `SetConsoleTextCol2`) are reported by 126 or 127 natives each. The
  original code passes a borrowed name there, so it says nothing about
  those natives. A few names are reported by two or three natives, likely
  one method on different object types. Neither is used as evidence.

`make script-bindings PROPOSE=1` prints symbols.tsv lines for any native
whose reported name has become unique and isn't in the file yet.

The 447 natives that report no name are named from their own code, where
it says what they are: the fields they read and the functions that set
those fields (`IsAlly`, `IsEnemy` and `IsNeutral` read the bits that
`SetAlly`'s, `SetEnemy`'s and `SetNeutral`'s commands set), the strings
they use (`SetAIScript`'s directory), what the scripts pass them and do
with their results (`GetPositionX_67` goes where `GetPointX` goes), and
for the units' natives, the function in the slot they call in the
classes that fill it (`GetMaxHP_68`'s slot 51 is what `RegenerateHP`
raises the hit points to). A native that does what a named one does
under another registration, or one of a family (the position natives),
is named by its registration as the overloads are. 45 are named so far;
the rest keep their address names. Most of those call a unit's slot
whose functions (many beside the natives, 0x4b6470 to 0x4b87c0) ask the
unit for an action ("The units' slots", below), or read fields that
aren't worked out yet.

## The units' slots

Most unnamed natives call one slot of their unit (`src/natives_unit.cpp`),
so they're named as their slot's functions are worked out, and the slot
in `src/unit.h` takes the name too. A slot that a native reporting its
name calls has that name: `GetHP`, `GetShield`, `GetTemperature`,
`GetElectronics` and `GetAmmo` (slots 50, 52, 56, 58 and 60, each also
its Max native's), `ChangePlayer` (394, also `GiveTo`'s).

Many of the vehicles' slots (`Vehicle`'s, 103 to 168, beside their
natives from 0x4b6440 on) ask the unit for an **action**. Their
base, the unit with a script (`ScriptedUnit`, `src/unit.cpp`), keeps
the action asked for at +0x100 (`UnitAction`: its number, a point,
a word and an object) and the state it's in at +0xf8. The setters
(0x5368c0 with the number alone, 0x5368f0 with a word, 0x5369a0 with a
point, 0x5369f0 with both) store it and, while the state is 0, have slot
400 take it up at once (0x536860); otherwise the unit's tick does when
the state goes back to 0 (0x536660). Slot 399 is the action's tick.
- Action 1 is the base's: slot 400 (0x536710, through 0x536750) moves
  its word into +0x114 and goes to state 1, and slot 399 (0x5366b0)
  counts that down a tick at a time, then calls slot 402 with 1 and goes
  back to 0. Slot 402 (0x537100) sets the bit 0x800000 of +4 with 0 and
  clears it with 1. `Wait` asks for it (slot 81, 0x5371b0), `IsWaiting`
  tells state 1 (slot 82, 0x5371f0).
- Actions 2 to 12 are the vehicles' (slot 400, 0x4a9590, through
  0x4a9650). 2 to 8 take a point as the vehicle's destination (0x4b2f30,
  +0x11c to +0x11e: x, y, then z with other bits by the action), 9 a word
  there, 10 the tile it's on (0x4b30d0), and go to state 2 (9 to 3, 12
  to 4). In states 2 and 3 the vehicles' slot 399 (0x4a8be0) moves them
  (0x4a9f20, or for the units whose value 38 has bits 3 to 5 at 3 to 5,
  0x4adf70 and 0x4b2480)
  while the bit 0x1000 of +4 is set, and goes back to 0 once it isn't.
  11 and 12 are only for those units. `MoveToPoint` asks for 2 (slot 103,
  0x4b6470), `MoveToObject` for 2, 3 or 5 with an object's point (slot
  111, 0x4b6820), `StopMoving_77` for 10 (slot 112), `Land` for 11 (slot
  113), and `IsMoving_73` reads the bit (slot 116). Slots 104 to 110 ask
  for 3 to 8 the same way, with other bits at +0x11e: what those bits do
  isn't established, so their natives (0x4b64b0, 0x4b6520, ...) keep their
  address names.
- The vehicles' classes add actions of their own, 13 and up, asked for
  by their own slots (0x19 and 0x1a by `BuilderVehicle`'s 284 and 285,
  0xe and 0xf by `HarvesterVehicle`'s 190 and 191, ...).

The unit scripts are what tie these to the commands: a command of type t
goes to the script's slot t ("By kind", below), and the script's slot
for `CommandMove`'s type (7) passes its x, y and z straight to
`MoveToPoint`, `CommandStop`'s calls `StopMoving_77`, `CommandLand`'s
calls `Land` and `CommandEnter`'s passes its target to `MoveToObject`.
The script then waits in a state of its own while `IsMoving_73` is set,
or after `Wait` while `IsWaiting` is.

## What the scripts use

The scripts are compiled machine code that calls natives directly, so
there is no VM and nothing looks a native up by name at run time.
`.ecoMP` files carry indices, not names, so they can't name the natives.
What they do give:

- **Which natives matter.** `make script-usage` writes
  `build/lostsouls/map/script_usage.tsv`: per registration, the native, its
  name if known, its flag, and its call sites and scripts. 428 distinct
  indices are called, 42,532 times, from the 190 scripts. Naming those first
  covers what the game's content uses.
- **How each is called.** `tools/eco.py dis` shows every call with its
  arguments as the script computes them. The code around a call is
  context for finding evidence, but it isn't evidence for a name by
  itself (docs/ANALYSIS.md, "Naming things").

## The type helpers

The six natives whose `ret` doesn't fit their flag are registered once per
type, mostly in threes with consecutive indices (15-17 for the type at -0xc,
...), and scripts call them where they copy or drop a value. Assigning an
object to a variable compiles to the value pushed twice, a call to the type's
0x6e8040 (it pops one copy), the variable's old value pushed and a call to
0x6e8010, then the remaining copy popped into the variable. So the scripts
call them with the value alone, and the code agrees:
- 0x6e8040, `ScriptHelper_Hold`, takes a reference on the object (+8, as
  the counted base, `src/counted.h`).
- 0x6e8010, `ScriptHelper_Release`, releases one, as the game does inline
  elsewhere.
- 0x6ccd70 does nothing, for the types that need nothing done (the
  integers' 11 and 13; 560 and 561, 2,612 call sites). It's also the
  default of 25 of `CActive`'s slots.

The other three (0x6e80a0, the first of each three; 0x6e8100, index 8,
1,824 call sites; 0x6e8070, index 559) save and load a script's
variables. `00a89d40` is the stream a script's state goes through:
0x6e4b10 (which reads) and 0x6e4ba0 (which writes) set it with 0x6e8060.
Each helper gets a variable's address. While the stream's mode has its
read bit (docs/FORMATS.md, "The streams"), the helper reads the variable,
and otherwise it writes it:
- 0x6e8100, `ScriptHelper_SerializeInt`, the integers': 4 bytes (0x70c020,
  0x70c410).
- 0x6e8070, `ScriptHelper_SerializePlayer`, the players': an object (0x706d90 reads one into the variable,
  0x706c10 writes one).
- 0x6e80a0, `ScriptHelper_SerializeCounted`, the counted types': as the
  players', but before it reads, it
  releases the object the variable holds.

All six are in `src/natives_runtime.cpp`, with two flag 1 natives beside them
(`PrintString` and `PrintNumber`, indices 12 and 10, 402 call sites) that hand
a string or an integer to 0x624180 with a `%s` or `%d` format.

## The natives' objects

What a flag 0 native gets as its hidden first argument depends on the
native. The first known:

- The player natives (`AddMoney`, `GetMoney`, `GetRace`, `GetNumber`, the
  military units limit, ...) get a player's part in the current level,
  `PlayerPart`. Their methods sit among that class's constructor and
  vtable slots, and +8 is its player, `Player` (docs/HOOK.md, "The
  script natives"; `src/player.h`).
- The mission natives (`GetPlayer`, `SetTimer`, `EndMission`, the goals,
  the points, ...) get a level's mission, `Mission`
  (`src/mission.h`). `GetPlayer` reads the players' parts from +8, which
  that class's own methods fill (0x5932a0, 0x593300), and only the
  campaigns' mission scripts and the game types' scripts call these
  natives (`eco.py natives`, by script): a script has one object, so the
  point and goal natives those scripts call get the same one.
- Natives 309 to 328 belong to one kind of object (0x40c00101, the vtable
  `00754f10`, on the vehicles'): 309 to 325 call its slots 320 to 304, one each.
- `GetLeft`, `GetTop`, `GetRight` and `GetBottom` read +0x4c's +8, +0xc,
  +0x10 and +0x14: a level's edges (`Level`), as in the mission,
  whose level is at +0x4c. No script calls them, so whose object they get
  isn't established.

## Entering a script

What the engine calls in a script, when, with what, and what it does with
the answer. Every count below holds for all 190 scripts (`tools/eco.py
kinds` and `check`); the code is in `src/script.cpp`.

### A script and its running copies

A loaded script is a `LoadedScript` (0x19c bytes): its linked image
(`LinkedScriptImage`: the code, the data block, the native calls, the string
relocations, the handler slots, the events and the states, and the size
of the variables at +0xc0), a reference count at +0xc4, the 16-byte id the
archive's index gives the file at +0xc8, and at +0xd8 a second image as
read from the file, not linked, which a save game stores (0x6e6410) and a
load links again (0x6e6160). The loaded scripts are kept in a map from id
to script (MFC's `CMap` shape, `Class_0073cedc`, at 0xa89ce8; 17 buckets,
hashed by 0x7186f0), so a script is loaded once: 0x6e55f0 by path,
0x6e5b20 by id, both taking a reference, and 0x6e54c0 gives one back and
removes the script from the map at 0.

A script runs as a **running copy** (`RunningScript`, made by 0x6e4c20):
one block of memory holding

| offset | what |
| --- | --- |
| -0xc | the owner, the object the natives get as their hidden argument (0 for a campaign or a game type) |
| -8 | ticks left to wait |
| -4 | the script, counted |
| +0 | the current state, an index into the states (the `.ecoMP` file's entries) |
| +4 | the loop budget: 200, or 0x10000 for missions and campaigns (0x6e4c10) |
| +8 | the script's variables, header - 8 bytes |

The engine passes the address of +0, "the variables", to every function it
calls. The `.ecoMP` header word is the size of this block from +0, budget
and state included (every script's slot 1 saves exactly header / 4 words).
0x6e4c20 zeroes it, so every script starts in state 0.

The loop budget: each function of a script that loops loads the budget
into `edi`, and each backward jump first does `sub edi, 1` and leaves the
function when it reaches 0. A runaway loop ends after 200 (or 65536)
turns instead of hanging the game.

### The calling convention

Every function the engine calls (states, events, slots) is `__stdcall`
with the variables first: it pops its arguments (`ret 4 * (1 + n)`) and
returns its answer in `eax`. It keeps `ebx`, `esi`, `edi` and `ebp`. On
entry it pushes `esi`, `ebx` and `ecx`, sets `esi` to the variables and
`ebx` to the owner (`[esi - 0xc]`), and calls the natives with `ebx` as
the hidden first argument of flag 0 natives. The script's own functions,
called from these, only save `ebp` and share the caller's `esi`, `ebx`
and `edi`. Argument counts below are the script's, without the
variables; they're what the original pushes, and every script's `ret`
agrees.

### The tick and the states

0x6e4ab0 is a copy's tick. If ticks are left to wait it counts one down;
otherwise it calls the current state's function, which sets the next
state at +0 and returns the ticks to wait before it (the game ticks 20
times a second). A state function takes no arguments.

### The events

The `.ecoMP` file's table is the script's events: 0x6e4960, 0x6e49b0,
0x6e4a70, 0x6e49f0 and 0x6e4a30 call event n with 0, 1, 2, 3 and 4
arguments. An empty entry is not called, and the caller gets 0; otherwise
it gets the function's `eax`.

### The handler slots

0x6e47f0, 0x6e4840, 0x6e4880, 0x6e48c0 and 0x6e4910 call slot n with 0,
1, 3, 5 and 6 arguments, with the same rule for an empty slot. Two slots
are the same in every kind:

- Slot 0 releases what the variables hold: the copy's destructor
  (0x6e47d0) calls it before giving the script back.
- Slot 1 reads or writes the variables, through the stream 0x6e8060 set
  before it: the copy's load (0x6e4b10) and save (0x6e4ba0) call it.

A slot's second word is 0, or the offset of a descriptor in the data
block (docs/FORMATS.md, "The compiled scripts"): a choice the player can
make, its name and its options' names as keys in the language table, and
where in the variables the choice is kept. The game reads descriptors
with 0x6e5f60 to 0x6e6130; the lobby and the units use them.

### By kind

The kind of a script shows in its counts of slots and events:

| kind | slots | events | scripts | owner | where the copy lives |
| --- | --- | --- | --- | --- | --- |
| AI player | 3 | 0 | 8 | the player's part (`PlayerPart`) | the AI, `PartAi` +0x2c8 (0x590550, 0x590bf0) |
| campaign | 3 | 20 | 9 | none | 0x9f1b24 (0x572c10) |
| mission | 10 | 22 | 98 | the mission (`Mission`) | the mission +0x48 (0x5931d0) |
| game type | 10 | 22 | 42 | none in the lobby, the mission in a game | the lobby's +0xe4; the mission |
| unit | 139 | 9 or 0 | 33 | the unit (`ScriptedUnit`, `UnitList`) | the unit +0xf4 (0x536360, 0x4c1cd0) |

**AI player.** States only, ticked by the AI's tick (0x584210). Slots 0
and 1.

**Campaign.** Ticked by 0x5733c0 from the world's tick (0x46ae20):

- events 4 to 11: timers, every so many world ticks (0x573e70 sets one,
  0x7fffffff for none);
- event 0 (1 argument): a number 0x5742a0 leaves at 0x7682f8, once;
- event 1 (2 arguments: the number 0x5741d0 keeps at 0x9f1adc, and the
  mission's end value that `EndMission` set): when a mission has ended
  (0x5733c0);
- event 2 (2 arguments): event 1's again, once the ended mission is gone
  (0x5734f7);
- event 3 (3 arguments: that number and two words): from the mission
  native 0x5935e0, through 0x574240;
- events 12 to 19 (4 arguments): from the native 0x574b40, whose n is
  0 to 8: n = 8 reads past the table, an off-by-one in the original.

**Mission and game type.** A level's mission (`Mission`) runs a
mission script, or a game type's in a skirmish. Its tick (0x593550, from
the level's tick 0x5640a0) calls the state, then events 0 to 7: timer i
fires when the level's tick count is a multiple of its period (`SetTimer`,
0x7fffffff for none). Then:

- event 10 (2 arguments: a number a map object carries at +0x70 and a
  player's part in the mission's level): from 0x416bc0, a slot of a map
  object's class, when its entry's flags (+0x60) have bit 15 set, through
  0x5c0da0. A non-zero answer counts as the object having been used.
- events 11 and 12 (1 argument, an object): from the player's AI, as it
  drops the object from its lists (0x588130, 0x587d50 through 0x5c0e10,
  0x5c0e30).
- event 13: as a mission ends (0x5733c0, through 0x5c0e00).
- events 14 to 21 (4 arguments): from 0x574b40, as for a campaign
  (n = 8 reads past these too).

In the lobby a game type has no owner. After making its copy the lobby
calls slot 2 (0x64c760, 0x64e4c0, 0x64f660), then for slots 4 to 9 with a
descriptor shows the choice and calls the slot with the option chosen
(1 argument); events 9 and 8 (no arguments) decide what the lobby allows,
by their answers.

**Unit.** A unit class's slot 9 (0x536360 in the vehicles') makes the copy,
and its slot 42 (0x5363a0) ticks the copy after the unit's own tick. The
script's slot 3 (no arguments) is called by the class's slot 8 (0x536380), and
its slot 4 (no arguments) by 0x5361f0, 0x536200 and 0x536240. Slots 5 to 138
are the **commands**: a command of type t (its `+0xc`) given to a unit with a
script goes to slot t (0x5364a0; `UnitList`: 0x4c28d0), with the command's
argument after the variables, in a shape the command type's table (0x77f1a4)
gives: none, a signed or unsigned byte, an object, three bytes, four bytes and
a word, or six bytes. A slot that returns 0 refuses the command. The events
come from the vehicles' vtables (0x4b8b70 to 0x4b8c20, 0x4b39c0) and 0x536330,
0x54dc30, 0x5330a0: 0, 6, 7 and 8 with no arguments, 1, 2 and 5 with one, 3
and 4 with two.

## Translated to C

The port can't run the scripts' i386 code, so `tools/eco_c.py` translates each
to C (`make eco-c`), from the player's own files into `build/lostsouls/eco/`,
like everything else made from them. The compiler's subset makes that a
translation instruction by instruction, checked as it goes:

- Every memory operand is a variable (`[esi + n]`, the copy's words below
  them at `[esi - n]`) or the frame (`[ebp - n]`, the arguments at
  `[ebp + n]`); there's no computed address.
- Every function has an EBP frame, and its stack is as deep at each
  instruction whichever path reaches it. The frame becomes an array, word
  n at `[ebp - 4n]`, pushes and locals alike, and a call takes its
  arguments from its top (the natives' counts from their registrations,
  the helpers one, the script's own functions their `ret`'s).
- `esi`, `ebx` and `edi` (the variables, the owner, the loop budget) are
  shared by the script's functions ("The calling convention"), so they're
  a context every function gets. `eax`, `ecx` and `edx` are each
  function's own: each must be set on every path before it's read, a call
  setting `eax` and clobbering the other two. A function whose `eax`
  isn't set on every path to its return has no answer: slot 0 of the
  units pushes and pops the engine's `eax`, so it gives back whatever the
  engine had there.
- A conditional jump's condition is the instruction before it that sets
  the flags, with no jump target between them: a `cmp`, an `and eax, eax`,
  `sub edi, 1` for the loop budget.

Words are `eco_word`, as wide as a pointer, since variables hold strings
and objects; arithmetic is 32-bit, as the original's. Natives are called
through `eco_native(index, argc, argv)`, first argument first, and each
script is an `eco_script` of its states, slots (with their descriptors)
and events, entered with the variables and the engine's arguments. The
declarations are `build/lostsouls/eco/eco.h`, which the tool writes; the port's
runtime will define them. 119 scripts are the copies the game loads (of
190 in the archives, where the update archives replace some: docs/FORMATS.md,
"Which copy wins"), and all of them compile with `-Wall -Wextra -Werror`.

`make eco-c-test` checks the translations against the original's code.
`tools/eco_c_harness.c`, built 32-bit (`cc -m32`) for each script with its
translation, maps the script's code at a fixed address with its relocations
applied and its native calls sent to stubs, then calls every state, event and
slot both ways from the same variables and arguments, for 32 seeds each. The
fake natives answer small numbers, and now and then larger ones, from the seed
and the calls before, so that the scripts' comparisons go both ways. Each run
compares the natives called and with what (a string or a variable's address by
its offset), the answer, and the variables after; a division that faults has
to fault both ways. All 190 agree, reaching 79% of the translations' blocks.
The rest sit behind particular values, a variable's case or a native's answer.
Two deliberate mistakes in the translator (`jl` as `<=`, a product off by one)
each make dozens of scripts differ.

In a 64-bit build of the port a variable stays 32 bits, and an object in one is
a handle: docs/PORT.md, "Addresses in 32-bit words", with what the scripts do
with objects and strings.

## Not established yet

- The type objects beyond the four above.
- What each unit event and command slot means for the unit, and what the
  game types' slot 3 and the units' slots 3 and 4 are for: their callers
  are known, their meaning isn't.
- Three of the type helpers (0x6e80a0, 0x6e8100, 0x6e8070), and what the
  registration flag means for the helpers.
- The natives that report no name (402 of 447 still unnamed), which need
  evidence from their own code; most call the vehicles' slots 104 to 168,
  whose actions and fields aren't worked out.
