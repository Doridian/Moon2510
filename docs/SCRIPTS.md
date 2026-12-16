# Scripts: the VM's native functions

Campaigns, missions and AI players are compiled scripts (`.eco`, in
`Scripts.wd`). This is what is known so far about how the executable
exposes its functions to them. `make script-bindings`
(`tools/script_bindings.py`) regenerates every number here from the
Ghidra project, into `build/map/script_bindings.tsv`.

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
  itself (CLAUDE.md, "Don't guess names").

## The type helpers

The six natives whose `ret` doesn't fit their flag are registered once
per type, mostly in threes with consecutive indices (105-107 for the type
at -0xc, 1000-1002 for -0x228's, ...), and scripts call them where they
copy or drop a value. Assigning an object to a variable compiles to the
value pushed twice, a call to the type's 0x6d1e00 (it pops one copy), the
variable's old value pushed and a call to 0x6d1dd0, then the remaining copy
popped into the variable. So the scripts call them with the value alone,
and the code agrees:
- 0x6d1e00 takes a reference on the object (+8, as the counted base,
  `src/counted.h`).
- 0x6d1dd0 releases one, as the game does inline elsewhere.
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
- 0x6d1ed0, the integers': 4 bytes (0x6f4590, 0x6f4990).
- 0x6d1e30, the players': an object (0x6ef240 reads one into the variable,
  0x6ef0b0 writes one).
- 0x6d1e60, the counted types': as the players', but before it reads, it
  releases the object the variable holds.

All six are in `src/natives_runtime.cpp`, with two flag 1 natives beside
them (indices 9 and 7, 582 call sites) that hand a string or an integer to
0x619740 with a `%s` or `%d` format.

## The natives' objects

What a flag 0 native gets as its hidden first argument depends on the
native. The first known:

- The player natives (`AddMoney`, `GetMoney`, `GetRace`, `GetNumber`, the
  military units limit, ...) get a player's part in the current level,
  `Class_00733b90`. Their methods sit among that class's constructor and
  vtable slots, and +8 is its player, `Class_00730a1c` (docs/HOOK.md, "The
  script natives"; `src/player.h`).
- The mission natives (`GetPlayer`, `SetTimer`, `EndMission`, the goals,
  the points, ...) get a level's mission, `Class_0073ac24`
  (`src/mission.h`). `GetPlayer` reads the players' parts from +8, which
  that class's own methods fill (0x5903d0, 0x590430), and only the
  campaigns' mission scripts and the game types' scripts call these
  natives (`eco.py natives`, by script): a script has one object, so the
  point and goal natives those scripts call get the same one.
- `GetLeft`, `GetTop`, `GetRight` and `GetBottom` read +0x4c's +8, +0xc,
  +0x10 and +0x14: a level's edges (`Class_0073a940`), as in the mission,
  whose level is at +0x4c. No script calls them, so whose object they get
  isn't established.

## Not established yet

- The type objects beyond the four above, and the meaning of the `.eco`
  header word and of the handler slots' second field.
- Three of the type helpers (0x6d1e60, 0x6d1ed0, 0x6d1e30), and what the
  registration flag means for the helpers.
- The natives that report no name (399), which need evidence from their
  own code.
