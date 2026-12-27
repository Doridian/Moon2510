# Names in src/

What the original's strings name has the developers' name
(docs/ANALYSIS.md, "Naming things"). Everything else gets a descriptive one
of ours, in `config/names*.tsv`, or keeps its address name
(`FUN_0046f700`, `Class_0074c2d0::field_30`) until somebody has read it.

## The table

`names*.tsv` has a line for each name: the address name, ours, its kind,
the address or the field's offset, and what in the code it rests on.
It is the one place that ties a name of ours to an address. It's in several
files because the guard takes none over 512 KB: `names.tsv` (classes, globals),
`names-functions.tsv`, and `names-members-1.tsv` to `-3` by whose member it is;
`take` puts each line where it belongs.

**The address name stays the key.** The tables in `config/`, the tools'
output and old notes go by it, before and after a renaming, so a better name
later changes `src/` and one line here. `game.named()` and every tool's
command line take either name (`tools/exe.py Player::part_in`).

| | |
| --- | --- |
| `tools/names.py find X` | what's named so: a name, `0x46f700`, `FUN_0046f700` |
| `tools/names.py take FILE` | lines `present name`, `new name`, `what it rests on`, with tabs between, into the table; it says which it refused and why |
| `tools/names.py apply` | the table's names into `src/`, `port/` and `docs/` |
| `tools/names.py apply --renames FILE` | the same, and better names for what has one, lines as for `take` |
| `tools/names.py rename OLD NEW WHY` | a better name for one that has one, in the table and in the code |
| `tools/names.py proof OLD NEW [--before REV]` | whether two directories of objects are the same but for the names: OLD's are those of the table at REV (HEAD, if the renaming isn't committed yet), NEW's of the table as it is |
| `make names-check` | the table is well-formed (CI) |

New code may use a new name from the start: give it its line in the table,
with the address name it would have had.

`apply` knows by clang whose `field_4` each one is, and reads the code again
afterwards: every name has to stand for what it did, or nothing is changed.
Where a parameter or a local has the same name it writes `this->`, also for
what stands after a `for (int count = ...)`: the original compiler's `count` lived
on to the block's end, clang's doesn't. The proof found that; run it every time.

The port is linked and plays a game after a renaming too (`tools/port.py link`,
docs/PORT.md): compiling it doesn't show a tool that still goes by a name. The
tools list address names and translate (`names.old`).

Code that still says a renamed thing's address name doesn't compile, and
`apply` can't tell whose it is there. So a branch from before a renaming takes
over `names.tsv` and `tools/names*`, applies them to itself, and merges then:
both sides have made the same change (`git merge -s ours`).

In `src/`'s comments `field_4` and `0x4236f0` become names too, where the class
or function around them says which is meant.

Lines a longer name takes over 110 characters are wrapped at a comma or an
operator, the rest under its parenthesis, a comment's at a space; `apply` lists
those it leaves (macros, no such place).

## Style

- Classes, structs and unions are CamelCase: `PlayerPart`. The developers'
  are as they wrote them: `CActive`.
- Everything else is snake_case: functions, members, parameters, locals.
  Globals begin with `g_`. Constants and macros are UPPER_CASE.
- Script natives and other names of the developers' stay as they are.
- A function is called for what it does (`pay`, `load_mesh`), one that only
  asks for what it answers (`level_index`, `is_paused`). `get_` is for a
  function beside a field of that name. `set_` and `get_` say no more than
  that: a function that also tells others is named for that.
- `construct`, `destruct` and `deleting_destructor` are the compiler's.
- A virtual function has one name in the whole chain. A class's own function
  for a base's slot is another function, so it has another name:
  `own_<slot name>` (`own_read`, `own_tick`), unless it does something that
  has a better one.
- `x_called` is `x` out of line: the original has the function inline in most
  places and calls it in some, and which it is where has to be said.
- What a file's or an area's code sets a released reference to is
  `g_null_object_<area>`: there are many, all 0 for good.
- A field that says how many is `count` or `x_count`, not `size`; a pointer
  isn't marked as one; what's held by reference isn't either.
- No abbreviations but `id`, `ai`, `x`, `y`, `z`. Spelled as the comments
  are: `colour`.
- A file is named after what it holds, in the singular, without
  underscores: `building.h`, `buildingdoors.cpp`.

## What makes a good name

It says what the code was seen to do, and no more. If two people would
expect something else from it, it's wrong; if you'd have to guess, leave the
address. Say in the table where it can be checked: who sets it, who reads
it, which native returns it.

| address name | ours | why |
| --- | --- | --- |
| `Class_0074c2d0` | `Player` | one for the whole game: number, colour, race, name |
| `Class_0074f870` | `PlayerPart` | not `LevelPlayer`: it's a player's part in one level, as every comment says |
| `Type_004126d0` | `Position` | three words, x, y and z; not `Vector`: nothing adds two |
| `Class_0074c3a0::field_2a` | `heading` | the native `GetHeading` returns it |
| `Class_00747940::field_fc` | `building_kind` | not `type` (a command's), nor `kind`, which other classes use for other things |
| `Class_0074f870::FUN_004c9810` | `pay` | it takes money and adds it up by reason; `sub_money` would hide the second |
| `Class_0074f870::FUN_004c8bc0` | `get_level` | returns the field `level` and nothing else |
| `FUN_0070aca0` | `allocate_cleared` | malloc, then zeros; the table says that nothing checks the result |
| `DAT_00788bc4` | `g_world_tick` | counts the world's ticks, not the frames |
| `Class_00747940::field_19c` | (stays) | set and compared in eleven places, and nobody knows yet what for |
