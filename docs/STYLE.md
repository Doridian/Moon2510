# What our code should look like

Somebody who has never seen a file of `src/` should be able to change it. Names
are docs/NAMING.md's; this is about structure. The limit is what plays: the game has to
go on as the original does, to the tick, so what's done and in which order stays as it is,
and only how it's written changes.

## A function

- One screen, or two. Beyond 150 lines it's cut into pieces, each a function
  with a name that says what it does, and a line above it where the name can't
  say enough. What's left reads as the list of what happens.
- A `switch` over commands or messages is a list: one line for each case, and a
  function for each that needs more than a call (`GameInterface::do_interface_command`,
  src/gamekeys.cpp). Such a list, or a table of registrations, may be long.
- A piece that's in the code twice is a function once: `go_to_edge` in
  src/vehiclenext.cpp was four statements in two places.
- Variables are declared where they get their value, one meaning each. A
  function that needs the same five locals as its neighbour wants to be a class.

## The check

A change of form only (names, a function cut up, a declaration moved) is shown by the
port's objects before and after: `tools/names.py proof` for names, and where the compiler
orders the pieces otherwise, the recorded games (docs/REPLAY.md). A commit that only
restructures says so and has nothing else in it. One that changes what the code does is a
commit of its own and names the functions.

**What the order decides.** Three things in the simulation can change without a line
looking wrong: the order in which random numbers are drawn, the order in which a sum of
floats is made and where it's rounded (`rounded` and `added` in `src/terrain.h`), and the
order in which objects are walked over. Keep all three.

## Macros

A macro is right for what a function can't do: a `case` label (`TEN`), a string
literal put together, a static with its guard (`START_STATIC`), tables. One
that stands for an expression or for statements becomes an inlined function. It's
defined just above its only user, takes all it uses as arguments (none that
quietly needs a local called `changed` in new code), and is in UPPER_CASE.

## Forms that only the old compiler needed

`src/` was written so that Visual C++ 6 made the original's bytes of it, which is no
longer asked for. `/* fake: why */` marks what nobody would have written: a variable with
two uses, an assignment to itself, a `volatile`, a `goto` in place of a loop. Such a form
may go when its function is touched, with the check above. So may a `__forceinline` that
only stood for the compiler's budget. Comments that explain the old assembly go with them.

## Comments

Above a function: what it does and for whom, in a sentence, and what its
arguments mean if their names don't say. Within it: why, or what a stretch is
for; not what the line says anyway. A field's or a constant's meaning stands
where it's declared, once. What isn't understood is said to be so ("0x87: nobody
knows yet what opens it") rather than left out. Addresses only where they help
to find something, not as a name for a thing that has one.

## Numbers

A number that means something has a name: an `enum` of its own, with the
values' evidence in the comment above it, in a header of its own if several
files use it.

- `CommandNumber` (src/commandnumbers.h): what's told to units, buildings and
  the interface, by the natives' and the language table's names.
- `ObjectKind` (src/objectkind.h), with `IS_A(object, OBJECT_VEHICLE)`; `BuildingKind`
  (src/buildingkind.h); `Race` (src/race.h).
- The game's state (src/gamestate.h) and the bits of its turns (src/turnflags.h).
- Windows' own names for window messages, keys and styles; `sizeof` for sizes.

Constants the developers named get their name in our spelling; one we know only
in part gets the part (`BUILDING_MINE_LC`). A number nobody understands stays a
number, in hex if it's bits. One of a row (`case first + 3`) is computed from the
first. 0, 1 and -1, coordinates and shifts by a tile's size need no name where
the line says what they are.
