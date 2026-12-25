# Classes: the hierarchy from the vtables

LostSouls.exe was built without RTTI, so no class names or type descriptors
are in it. What's left is what MSVC 6's code does with vtables, and that's
enough for a hierarchy. `tools/classes.py` turns the map's vtable candidates
(`build/lostsouls/map/vtables.tsv`) into `config/lostsouls/classes.tsv`, the
same way every time:

    make classes         # write config/lostsouls/classes.tsv (names and evidence kept)
    make classes-check   # the file agrees with the project
    tools/classes.py --stats             # counts, and the conflicts
    tools/classes.py --explain 007463d4  # the evidence for one class

Both need the game and the Ghidra project (`make analyze`), so CI can't run
them. Run `make classes-check` before you commit a change to the file.

## Method

1. **Vtables.** A candidate is a vtable when some instruction in the game
   region stores it into an object: `mov [reg+d], VT`, or `mov reg, VT`
   followed by `mov [reg2+d], reg`.
2. **Deleting destructors.** A scalar deleting destructor ends `ret 4`,
   tests bit 0 of its argument (under /Oy-: `mov al, byte ptr [ebp+8]` …
   `test al, 1`) and then calls operator delete. The scan covers every
   vtable slot and every function that stores a vtable. operator delete is
   whatever those functions call last most often (`00735d24`). The call
   before the test is the destructor. A deleting destructor that stores
   vtables itself has the destructor inlined.
3. **operator new** is what's called last before a vtable is stored into
   eax (`0070aca0`). After `push N; call new`, stores into the returned
   pointer are an inline construction, and a call on it (ecx) is a call to
   a constructor. `N` is the object's size.
4. **Roles.** Some roles are certain:
   - The deleting destructors and the destructors they call are destructors.
   - What's called on a new object is a constructor.

   A constructor stores its bases' vtables first and its own last. A
   destructor stores its own first and its bases' after. The certain
   writers give bases, and those bases settle each other writer's role
   where its store order fits them. Failing that, a writer returning
   `this` in eax is a constructor, and one that doesn't is a destructor.
5. **Bases.** Every writer's chain of stores votes for its bases, and so
   do the following calls on `this`:
   - In a constructor: a call to another class's constructor before its
     own store.
   - In a destructor: a call to another class's destructor after its own
     store.

   A writer that inlines two levels votes for the grandparent too, so among
   the candidates the one that has the others as ancestors wins. If the
   candidates aren't related at all, the most voted one is written with a
   `?` after it.
6. **Slots and parts.** `new` counts the slots that differ from the base's
   at the same index: added, or overridden. A vtable a constructor stores
   at `[this+d]` with `d > 0` is a part. It's either a second base or a
   member object with a vtable of its own, and nothing yet tells the two
   apart.

## Criteria for rejecting a candidate

The map has 424 candidates. A candidate runs from a pointer to a function
that some instruction carries as its operand (a constructor's `mov [reg],
VT`) to the next such pointer. Ghidra's constant propagation also refers
to a slot that a call reads through a known vtable (`call [eax+4]`). Counting
those references would cut vtables short at their slot 1 and leave some with
fewer slots than their own subclasses. The 11 that no instruction ever stores
into an object are rejected. They're only loaded or called through, so they're
tables of function pointers, or switch and jump tables, not vtables.

## Counts (the LostSouls.exe `make import` checks)

| | |
| --- | --- |
| vtables | 413 (of 424 candidates) |
| scalar deleting destructors | 316 |
| roots | 104: 7 with subclasses (`007463d4`, `0075a2f8`, `0075a65c`, `0075ab30`, `0075abf0`, `0075ac08`, `0075ac24`), 97 alone |
| classes with a base | 309 |
| deepest | 6 bases above a class |
| most direct subclasses | `007463d4`, 194 |
| others with many children | `007587d8` (15), `0075a2f8` (12), `00759330` (8), `0074e1e0` (7) |
| with constructors / destructor / size | 155 / 297 / 102 |
| with parts | 51 |
| base flagged `?` | 11 |

`tools/classes.py --stats` prints these figures.

## What's uncertain

- **`?` bases (11).** In every one of them, a writer stores the class's
  vtable together with two unrelated candidate bases. That's usually
  `007463d4` against `0075abf0`, `0075ac08` or `0075ac24`. The usual cause is a
  function that builds two objects, or one embedded in the other, both
  through `this`. Read the writers with `--explain` before trusting those
  rows.
- **Roles decided only by "returns `this`".** These are right for
  ordinary code, but a destructor that happens to leave `this` in eax
  passes for a constructor.
- **Lengths.** A vtable's length comes from the map, which stops at the
  next label or non-pointer. Two vtables laid out back to back can make
  the first one look longer than it is.
- **Parts.** A part is a second base or a member, and the file doesn't
  say which.

## Naming a class

Every class is `Class_<vtable>` until evidence names it. To name one:

1. Find evidence in the game's own data or code, the same evidence that
   names a function ([ANALYSIS.md](ANALYSIS.md), "Naming things"). For
   example, a string the class's code uses for its own name, a script or
   save-file key that's read into exactly that object, or an error message
   that names it. What a method does is not a name. Neither are names from
   other games, from other builds without proof that they're the same
   class, or from memory.
2. In `config/lostsouls/classes.tsv`, change the `name` column and write the
   evidence in `evidence` (addresses, the string). Keep the rest of the
   row: `make classes` regenerates everything except these two columns.
3. If you want the vtable named in Ghidra under your own name, add a line to
   `config/lostsouls/symbols.tsv` with kind `vtable` and name
   `<Name>::vftable`, and the same evidence. Then run `python3 -I
   tools/symbols.py --sort`. Otherwise `make analyze` labels every vtable
   `<name>::vftable` from `config/lostsouls/classes.tsv`, as an analysis
   label.
4. Run `make analyze classes-check symbols-check`.

One class has a name of the developers': `CActive` (`00746770`), by the debug
strings of two functions in its slots. Those of the others are ours
(docs/NAMING.md), in `config/lostsouls/names.tsv`.

### Classes without a vtable

A class with no virtual functions has no vtable to name it after, and
`config/lostsouls/classes.tsv` doesn't list it. Until evidence names one, it's
`Type_<address>`, after the function that best defines it, given in the
header where it's declared. The first is the game's string,
`ByteText` (`src/string.h`), after the function that makes its
buffer. The same evidence as for a class names one.
