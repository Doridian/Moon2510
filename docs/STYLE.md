# What our code should look like

Somebody who has never seen a file of `src/` should be able to change it. Names
are docs/NAMING.md's; this is about structure. The limit is what's proven: a
function that matches must go on matching, and an equivalent's proof is tied to
a hash of its compiled code (docs/HOOK.md). So the first choice is always a form
that VC6 compiles to the same bytes, and there are more of those than one would
think: of the five functions tried first (381, 573, 415, 540 and 487 lines) the
first three have 112, 371 and 345 now, the fourth 497, and none of the 8,369
functions' hashes changed. The last (`SelectionPage::refresh_building_text`) took no cut
worth having: such functions exist too.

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

## What keeps the compiled code

| device | what VC6 does with it |
| --- | --- |
| `static __forceinline` function outside the class, the object its first parameter (`Vehicle *vehicle`) | always inlined, whatever its size and however often it's called. **The one to use.** |
| the same, as a member defined outside its class | inlined up to a budget only (60 plain statements went in, 80 didn't; less in a large caller), then called. Not for this |
| parameters by reference for what the piece changes (`int &now`), or a returned value | the same as without the function |
| comments, blank lines, a local's name | nothing |
| `enum` constants | the numbers. But see "Declarations" |
| a statement or a declaration moved, `if`/`else` turned round, a condition put in a variable, an early `return` for a nested `if` | often other code: try it |
| a condition made a function (`is_power_plant(building)`), a macro made a function | other code more often than not in large functions; try it |

What's cut out can be a run of statements that ends in the normal way. A
`return`, `break` or `goto` out of its middle can't, unless every way through it
returns. In functions that are full of arithmetic on locals about half of the
cuts give two locals each other's place in the frame, which is another hash; in
those that mostly call others nearly none does. A cut that changes the code may
be kept out and the next one still work, so they're tried one at a time.

**Budget.** Where a caller inlines much, one more piece can push an old
`__forceinline` member (`HeldReference::let_go`) out of line. The hashes show it
as a new function. Take the larger pieces first, and stop there.

**Declarations.** VC6's code for a few large functions depends on how much was
declared before them, even if nothing uses it: two new enums in src/command.h
changed 9 functions of 8,369, none of them a match: from one instruction moved
to 13 more of them (0x6568b0).
So a header of constants is included by the `.cpp` files that use it, not by
other headers, and the hashes of all functions are looked at, not only those of
the file that was changed.

New helpers count as declarations too: in src/statisticspages.cpp seven cuts of
one function kept its code and each changed another's, further down.

## The check

    make hook-objects, then every function's hash (tools/hooktable.py, hashes())
    against the one before

Nothing changed: nothing to prove, neither for matches nor for equivalents. A
commit that only restructures says so ("the compiled code the same") and has
nothing else in it. One that has to change code is a commit of its own and
names the functions.

## When other code is worth it

Never for a function that matches. For an equivalent, only if it can't be read
otherwise (over 150 lines, no cut that keeps the code) and you do all of this
in the same branch: `make equivcheck FN=` until it's clean, the blocks no run
reached read again beside the original (`make blocks FN=`), `make tellcheck`,
`make calls-check`, the replay, and its rows in `hooks-read.tsv`,
`blocks-read.tsv` and `proven.tsv` renewed by who read it. Collect the changes one wants there and make them at once.

If the version before had all that, comparing the two versions of ours is
enough: `make samecheck BASE=COMMIT FN=NAME`, the blocks it lists read, and the
row kept with `--keep` (docs/HOOK.md, "Two versions of ours").

## Macros

A macro is right for what a function can't do: a `case` label (`TEN`), a string
literal put together, a static with its guard (`START_STATIC`), tables. One
that stands for an expression or for statements becomes an inlined function if
the code stays; if it doesn't, it stays a macro and its comment says so. It's
defined just above its only user, takes all it uses as arguments (none that
quietly needs a local called `changed` in new code), and is in UPPER_CASE.

## Forms only the old compiler needs

`/* fake: why */` (CLAUDE.md) marks what nobody would have written: a variable
with two uses, an assignment to itself, a `volatile`, a `goto` in place of a
loop. The mark says what it's for ("keeps the count in edi"), so that it can go
once the match isn't needed or a natural form is found. `__forceinline` and the
order of declarations aren't marked. A comment that explains assembly rather than
the game ("the original pushes it first") belongs into such a mark or into the
row of hooks.tsv, not into the running text.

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
