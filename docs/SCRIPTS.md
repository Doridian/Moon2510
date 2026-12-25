# Scripts: the VM's native functions

Campaigns, missions, game types, units and AI players are compiled
scripts (`.eco`, in `Scripts.wd`). This is what is known so far about how
the executable exposes its functions to them, and how it calls them. `make script-bindings`
(`tools/script_bindings.py`) regenerates every number here from the
Ghidra project, into `build/map/script_bindings.tsv`. It describes the
first game; what Lost Souls adds is in docs/LOSTSOULS.md, "The scripts".

## Registration

One routine, `ScriptNatives_RegisterAll` (`006d1f60`), registers every
native: **1240 registrations of 1099 distinct functions** (101 natives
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
  code: they remove their arguments themselves, and 1194 of the 1240
  registrations end in `ret 4 * (arguments + 1 - flag)`. The other 46 are
  six natives (0x547ac0, 0x6d1dd0, 0x6d1e00, 0x6d1e30, 0x6d1e60,
  0x6d1ed0), each registered with flag 0 and one argument but ending in
  `ret 4`: the compiler's own helpers, which take no hidden argument
  ("The type helpers", below).
  Lost Souls has one more that doesn't fit, a mistake of the game's: native
  356 (0x4c6980, `UnitList`) is registered with one argument and takes two.
  No script of the game's calls it. One that did, by its registration,
  would lose its place on the stack and fault as it returns.
- `name`: always the same empty string (`00759e7c`). Names aren't
  attached here, and the routine references no native's name at all
  (its only strings are about 60 event and constant names). **Scripts
  call natives by their registration index**: the constructor appends
  each native to the table at `0x00a66ce4` and keeps its index, and a
  script's native calls are (code offset, index) pairs linked against
  that table (docs/FORMATS.md, "The compiled scripts"). The highest
  index any script uses is 1239, the last registration.
- `return_type`, `arg_type...`: refcounted type objects loaded from
  globals (`00a66d0c`, `00a66d18`, ...), the list ending in 0.

The type objects are all of one class (vtable `0073cf38`, 0x60 bytes,
made at the routine's start), each with a kind number at +8 and its size,
4, at +0xc. What the natives do with them settles four:

| type object | kind | | registrations | evidence |
| --- | --- | --- | --- | --- |
| `00a66d18` | 1 | an integer | 288 return it, 2571 arguments | `GetNumber` returns the player's number with it; `SetMoney`'s amount |
| `00a66d0c` | 2 | a string | 1839 arguments | `EnableResearch`'s and `EnableBuilding`'s name, passed on as one |
| a local at -8 | | nothing | 919 returns | the return type of the natives that return nothing (`SetMoney`, `SetTimer`, `ChooseEnemy`) |
| a local at -0x70 | | a player | 2 returns, 18 arguments | `GetPlayer` returns a player's part, `ChooseEnemy` and `GiveTo` take one |

The others are locals of the routine too: -0xc (26 returns, 93
arguments: `GiveTo`'s second, the `CommandUserObject` natives' first),
-0x228 (what `GetUnit` returns), and about 15 more with a few uses each.

**Natives share names.** 530 natives report a name that one to 126 other
natives report too, each registered with other argument types: overloads.
`GetNumberOfBuildings` is registered with one, two and four integers;
`RegisterGoal`, `AddBriefing`, `SetConsoleText2` and
`SetConsoleTextCol2` about 126 times each, for the combinations of their
arguments' types. The two `GetMoneySentToOrbit` share their types too.
An overload is named by its script name and its registration index
(`GetNumberOfBuildings_456`, `_457`, `_458`; `RegisterGoal_734`, ...),
which is unique, needs no knowledge of the types, and leaves the types in
`build/map/script_bindings.tsv`; `tools/script_bindings.py --propose`
writes them.

`ScriptNative::ScriptNative` (`006d13b0`) is the descriptor's constructor
(vtable `0073cf5c`): it copies the name, stores the native, takes a
reference on the return type and appends each argument type. The class
name is ours, descriptive: the executable has no RTTI.

## Errors and names

When a native gets bad arguments it calls one of the 16
`ReportScriptError_*` functions (`006cdef0`-`006ce1c0`), one per argument
signature (`_V` none, `_I`/`_II`/... integers, `_S` a string, `_X` a
pointer, mixes), passing the object, **its own name**, and the arguments.
This is the evidence for natives' names:

- 700 of the 1099 natives report a name;
- 170 names are reported by exactly one native. Those 167 natives (the
  rest collide with names already taken) are named in
  `config/symbols.tsv`, each with its registration index;
- four names (`AddBriefing`, `RegisterGoal`, `SetConsoleText2`,
  `SetConsoleTextCol2`) are reported by about 126 natives each. The
  original code passes a borrowed name there, so it says nothing about
  those natives. A few names are reported by two or three natives, likely
  one method on different object types. Neither is used as evidence.

`make script-bindings PROPOSE=1` prints symbols.tsv lines for any native
whose reported name has become unique and isn't in the file yet.

The 399 natives that report no name are named from their own code, where
it says what they are: the fields they read and the functions that set
those fields (`IsAlly`, `IsEnemy` and `IsNeutral` read the bits that
`SetAlly`'s, `SetEnemy`'s and `SetNeutral`'s commands set), the strings
they use (`SetAIScript`'s directory), what the scripts pass them and do
with their results (`GetPositionX_53` goes where `GetPointX` goes), and
for the units' natives, the function in the slot they call in the
classes that fill it (`GetMaxHP_54`'s slot 49 is what `RegenerateHP`
raises the hit points to). A native that does what a named one does
under another registration, or one of a family (the position natives),
is named by its registration as the overloads are. 45 are named so far;
the rest keep their address names. Most of those call a unit's slot
whose functions (many beside the natives, 0x4b5930 to 0x4b7780) ask the
unit for an action ("The units' slots", below), or read fields that
aren't worked out yet.

## The units' slots

Most unnamed natives call one slot of their unit (`src/natives_unit.cpp`),
so they're named as their slot's functions are worked out, and the slot
in `src/unit.h` takes the name too. A slot that a native reporting its
name calls has that name: `GetHP`, `GetShield`, `GetTemperature`,
`GetElectronics` and `GetAmmo` (slots 48, 50, 54, 56 and 58, each also
its Max native's), `ChangePlayer` (360, also `GiveTo`'s).

Many of the vehicles' slots (`Vehicle`'s, 97 to 156, beside their
natives at 0x4b5900 to 0x4b7b70) ask the unit for an **action**. Their
base, the unit with a script (`ScriptedUnit`, `src/unit.cpp`), keeps
the action asked for at +0x100 (`UnitAction`: its number, a point,
a word and an object) and the state it's in at +0xf8. The setters
(0x535e10 with the number alone, 0x535e40 with a word, 0x535ef0 with a
point, 0x535f40 with both) store it and, while the state is 0, have slot
365 take it up at once (0x535db0); otherwise the unit's tick does when
the state goes back to 0 (0x535bb0). Slot 364 is the action's tick.
- Action 1 is the base's: slot 365 (0x535c60, through 0x535ca0) moves
  its word into +0x114 and goes to state 1, and slot 364 (0x535c00)
  counts that down a tick at a time, then calls slot 367 with 1 and goes
  back to 0. Slot 367 (0x536610) sets the bit 0x800000 of +4 with 0 and
  clears it with 1. `Wait` asks for it (slot 77, 0x536690), `IsWaiting`
  tells state 1 (slot 78, 0x5366d0).
- Actions 2 to 12 are the vehicles' (slot 365, 0x4a8980, through
  0x4a8a40). 2 to 8 take a point as the vehicle's destination (0x4b2800,
  +0x11c to +0x11e: x, y, then z with other bits by the action), 9 a word
  there, 10 the tile it's on (0x4b29a0), and go to state 2 (9 to 3, 12
  to 4). In states 2 and 3 the vehicles' slot 364 (0x4a7ef0) moves them
  (0x4a9330, or for the units whose value 38 has bits 3 to 5 at 3 to 5,
  0x4ad420 and 0x4b1e30)
  while the bit 0x1000 of +4 is set, and goes back to 0 once it isn't.
  11 and 12 are only for those units. `MoveToPoint` asks for 2 (slot 97,
  0x4b5930), `MoveToObject` for 2, 3 or 5 with an object's point (slot
  105, 0x4b5ca0), `StopMoving_63` for 10 (slot 106), `Land` for 11 (slot
  107), and `IsMoving_59` reads the bit (slot 110). Slots 98 to 104 ask
  for 3 to 8 the same way, with other bits at +0x11e: what those bits do
  isn't established, so their natives (0x4b5970, 0x4b59e0, ...) keep their
  address names.
- The vehicles' classes add actions of their own, 13 and up, asked for
  by their own slots (0x19 and 0x1a by `BuilderVehicle`'s 270 and 271,
  0xe and 0xf by `HarvesterVehicle`'s 178 and 179, ...).

The unit scripts are what tie these to the commands: a command of type t
goes to the script's slot t ("By kind", below), and the script's slot
for `CommandMove`'s type (7) passes its x, y and z straight to
`MoveToPoint`, `CommandStop`'s calls `StopMoving_63`, `CommandLand`'s
calls `Land` and `CommandEnter`'s passes its target to `MoveToObject`.
The script then waits in a state of its own while `IsMoving_59` is set,
or after `Wait` while `IsWaiting` is.

## What the scripts use

The scripts are compiled machine code that calls natives directly, so
there is no VM and nothing looks a native up by name at run time.
`.eco` files carry indices, not names, so they can't name the natives.
What they do give:

- **Which natives matter.** `make script-usage` writes
  `build/map/script_usage.tsv`: per registration, the native, its name if
  known, its flag, and its call sites and scripts. 365 distinct indices
  are called, 29,838 times, from the 279 scripts. Naming those first
  covers what the game's content uses.
- **How each is called.** `tools/eco.py dis` shows every call with its
  arguments as the script computes them. The code around a call is
  context for finding evidence, but it isn't evidence for a name by
  itself (docs/ANALYSIS.md, "Naming things").

## The type helpers

The six natives whose `ret` doesn't fit their flag are registered once
per type, mostly in threes with consecutive indices (105-107 for the type
at -0xc, 1000-1002 for -0x228's, ...), and scripts call them where they
copy or drop a value. Assigning an object to a variable compiles to the
value pushed twice, a call to the type's 0x6d1e00 (it pops one copy), the
variable's old value pushed and a call to 0x6d1dd0, then the remaining copy
popped into the variable. So the scripts call them with the value alone,
and the code agrees:
- 0x6d1e00, `ScriptHelper_Hold`, takes a reference on the object (+8, as
  the counted base, `src/counted.h`).
- 0x6d1dd0, `ScriptHelper_Release`, releases one, as the game does inline
  elsewhere.
- 0x547ac0 does nothing, for the types that need nothing done (the
  integers' 8 and 10; 478 and 479, 2,282 call sites). It's also the
  default of 37 of the units' slots.

The other three (0x6d1e60, the first of each three; 0x6d1ed0, index 5,
1,762 call sites; 0x6d1e30, index 477) save and load a script's
variables. `00a66d1c` is the stream a script's state goes through:
0x6ce550 (which reads) and 0x6ce5e0 (which writes) set it with 0x6d1e20.
Each helper gets a variable's address. While the stream's mode has its
read bit (docs/FORMATS.md, "The streams"), the helper reads the variable,
and otherwise it writes it:
- 0x6d1ed0, `ScriptHelper_SerializeInt`, the integers': 4 bytes (0x6f4590,
  0x6f4990).
- 0x6d1e30, `ScriptHelper_SerializePlayer`, the players': an object (0x6ef240 reads one into the variable,
  0x6ef0b0 writes one).
- 0x6d1e60, `ScriptHelper_SerializeCounted`, the counted types': as the
  players', but before it reads, it
  releases the object the variable holds.

All six are in `src/natives_runtime.cpp`, with two flag 1 natives beside
them (indices 9 and 7, 582 call sites) that hand a string or an integer to
0x619740 with a `%s` or `%d` format.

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
  that class's own methods fill (0x5903d0, 0x590430), and only the
  campaigns' mission scripts and the game types' scripts call these
  natives (`eco.py natives`, by script): a script has one object, so the
  point and goal natives those scripts call get the same one.
- `GetLeft`, `GetTop`, `GetRight` and `GetBottom` read +0x4c's +8, +0xc,
  +0x10 and +0x14: a level's edges (`Level`), as in the mission,
  whose level is at +0x4c. No script calls them, so whose object they get
  isn't established.

## Entering a script

What the engine calls in a script, when, with what, and what it does with
the answer. Every count below holds for all 279 scripts (`tools/eco.py
kinds` and `check`); the code is in `src/script.cpp`.

### A script and its running copies

A loaded script is a `LoadedScript` (0x19c bytes): its linked image
(`LinkedScriptImage`: the code, the data block, the native calls, the string
relocations, the handler slots, the events and the states, and the size
of the variables at +0xc0), a reference count at +0xc4, the 16-byte id the
archive's index gives the file at +0xc8, and at +0xd8 a second image as
read from the file, not linked, which a save game stores (0x6cfea0) and a
load links again (0x6cfc00). The loaded scripts are kept in a map from id
to script (MFC's `CMap` shape, `LoadedScriptTable`, at 0xa66cb8; 17 buckets,
hashed by 0x700500), so a script is loaded once: 0x6cf060 by path,
0x6cf5b0 by id, both taking a reference, and 0x6cef40 gives one back and
removes the script from the map at 0.

A script runs as a **running copy** (`RunningScript`, made by 0x6ce670):
one block of memory holding

| offset | what |
| --- | --- |
| -0xc | the owner, the object the natives get as their hidden argument (0 for a campaign or a game type) |
| -8 | ticks left to wait |
| -4 | the script, counted |
| +0 | the current state, an index into the states (the `.eco` file's entries) |
| +4 | the loop budget: 200, or 0x10000 for missions and campaigns (0x6ce660) |
| +8 | the script's variables, header - 8 bytes |

The engine passes the address of +0, "the variables", to every function it
calls. The `.eco` header word is the size of this block from +0, budget
and state included (every script's slot 1 saves exactly header / 4 words).
0x6ce670 zeroes it, so every script starts in state 0.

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

0x6ce4f0 is a copy's tick. If ticks are left to wait it counts one down;
otherwise it calls the current state's function, which sets the next
state at +0 and returns the ticks to wait before it (the game ticks 20
times a second). A state function takes no arguments.

### The events

The `.eco` file's table is the script's events: 0x6ce3a0, 0x6ce4b0,
0x6ce470, 0x6ce3f0 and 0x6ce430 call event n with 0, 1, 2, 3 and 4
arguments. An empty entry is not called, and the caller gets 0; otherwise
it gets the function's `eax`.

### The handler slots

0x6ce230, 0x6ce280, 0x6ce2c0, 0x6ce300 and 0x6ce350 call slot n with 0,
1, 3, 5 and 6 arguments, with the same rule for an empty slot. Two slots
are the same in every kind:

- Slot 0 releases what the variables hold: the copy's destructor
  (0x6ce200) calls it before giving the script back.
- Slot 1 reads or writes the variables, through the stream 0x6d1e20 set
  before it: the copy's load (0x6ce550) and save (0x6ce5e0) call it.

A slot's second word is 0, or the offset of a descriptor in the data
block (docs/FORMATS.md, "The compiled scripts"): a choice the player can
make, its name and its options' names as keys in the language table, and
where in the variables the choice is kept. The game reads descriptors
with 0x6cfa00 to 0x6cfbd0; the lobby and the units use them.

### By kind

The kind of a script shows in its counts of slots and events:

| kind | slots | events | scripts | owner | where the copy lives |
| --- | --- | --- | --- | --- | --- |
| AI player | 3 | 0 | 13 | the player's part (`PlayerPart`) | the AI, `PartAi` +0x2c8 (0x58d4c0, 0x58db80) |
| campaign | 3 | 19 | 16 | none | 0x9d0944 (0x570c60) |
| mission | 10 | 22 | 188 | the mission (`Mission`) | the mission +0x48 (0x590300) |
| game type | 10 | 22 | 14 | none in the lobby, the mission in a game | the lobby's +0xe4; the mission |
| unit | 125 | 9 or 0 | 48 | the unit (`ScriptedUnit`, `UnitList`) | the unit +0xf4 (0x535880, 0x4c1390) |

**AI player.** States only, ticked by the AI's tick (0x582160). Slots 0
and 1.

**Campaign.** Ticked by 0x571440 from the world's tick (0x469610):

- events 3 to 10: timers, every so many world ticks (0x571f00 sets one,
  0x7fffffff for none);
- event 0 (1 argument): a number 0x572320 leaves at 0x7497ec, once;
- event 1 (2 arguments: the number 0x572280 keeps at 0x9d0900, and the
  mission's end value that `EndMission` set): when a mission has ended
  (0x571440);
- event 2 (3 arguments: that number and two words): from the mission
  native 0x590740, through 0x5722c0;
- events 11 to 18 (4 arguments): from the native 0x572b10, whose n is
  0 to 8: n = 8 reads past the table, an off-by-one in the original.

**Mission and game type.** A level's mission (`Mission`) runs a
mission script, or a game type's in a skirmish. Its tick (0x5906a0, from
the level's tick 0x561460) calls the state, then events 0 to 7: timer i
fires when the level's tick count is a multiple of its period (`SetTimer`,
0x7fffffff for none). Then:

- event 10 (2 arguments: a number a map object carries at +0x78 and a
  player's part in the mission's level): from 0x416710, a slot of a map
  object's class, when the object's flags (+0x60) have bit 15 set, through
  0x5b54f0. A non-zero answer counts as the object having been used.
- events 11 and 12 (1 argument, an object): from the player's AI, as it
  drops the object from its lists (0x585ed0, 0x585ab0 through 0x5b5560,
  0x5b5580).
- event 13: as a mission ends (0x571440, through 0x5b5550).
- events 14 to 21 (4 arguments): from 0x572b10, as for a campaign
  (n = 8 reads past these too).

In the lobby a game type has no owner. After making its copy the lobby
calls slot 2 (0x63d070, 0x63e7f0, 0x63f8d0), then for slots 4 to 9 with a
descriptor shows the choice and calls the slot with the option chosen
(1 argument); events 9 and 8 (no arguments) decide what the lobby allows,
by their answers.

**Unit.** A unit class's slot 9 (0x535880 in the vehicles') makes the
copy, and its slot 40 (0x5358c0) ticks the copy after the unit's own
tick. The script's slot 3 (no arguments) is called by the class's slot 8
(0x5358a0), and its slot 4 (no arguments) by 0x5356e0, 0x535700 and
0x535750. Slots 5 to 124 are the **commands**: a
command of type t (its `+0xc`) given to a unit with a script goes to slot
t (0x5359e0; `UnitList`: 0x4c2020), with the command's argument
after the variables, in a shape the command type's table (0x75e3b0)
gives: none, a signed or unsigned byte, an object, three bytes, four
bytes and a word, or six bytes. A slot that returns 0 refuses the
command. The events come from the vehicles' vtables (0x4b7b80 to
0x4b7c30, 0x4b32c0) and 0x535850, 0x54dd60, 0x5323b0: 0, 6, 7 and 8 with
no arguments, 1, 2 and 5 with one, 3 and 4 with two.

## Translated to C

The port can't run the scripts' i386 code, so `tools/eco_c.py` translates
each to C (`make eco-c`), from the player's own files into `build/eco/`,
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
declarations are `build/eco/eco.h`, which the tool writes; the port's
runtime will define them. 143 scripts are the copies the game loads (of
279 in the archives, where the update archives replace some: docs/FORMATS.md,
"Which copy wins"), about 148,000 lines of C, and all of them compile with
`-Wall -Wextra -Werror`.

`make eco-c-test` checks the translations against the original's code.
`tools/eco_c_harness.c`, built 32-bit (`cc -m32`) for each script with
its translation, maps the script's code at a fixed address with its
relocations applied and its native calls sent to stubs, then calls every
state, event and slot both ways from the same variables and arguments,
for 32 seeds each. The fake natives answer small numbers, and now and
then larger ones, from the seed and the calls before, so that the
scripts' comparisons go both ways. Each run compares the natives called
and with what (a string or a variable's address by its offset), the
answer, and the variables after; a division that faults has to fault
both ways. All 279 agree: about 115,000 runs and a million native calls,
reaching 85% of the translations' blocks. The rest sit behind particular
values, a variable's case or a native's answer. Two deliberate mistakes
in the translator (`jl` as `<=`, a product off by one) each make dozens
of scripts differ.

In a 64-bit build of the port a variable stays 32 bits, and an object in one is
a handle: docs/PORT.md, "Addresses in 32-bit words", with what the scripts do
with objects and strings.

## Not established yet

- The type objects beyond the four above.
- What each unit event and command slot means for the unit, and what the
  game types' slot 3 and the units' slots 3 and 4 are for: their callers
  are known, their meaning isn't.
- Three of the type helpers (0x6d1e60, 0x6d1ed0, 0x6d1e30), and what the
  registration flag means for the helpers.
- The natives that report no name (354 of 399 still unnamed), which need
  evidence from their own code; most call the vehicles' slots 98 to 156,
  whose actions and fields aren't worked out.
