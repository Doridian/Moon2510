# Formats

The game's file formats, each from the code that reads it. Tools that read
and write them live in `tools/`. Their output, which is the game's data,
goes in ignored directories (`dump/`, `build/`), never in the repository
(CLAUDE.md, "Nothing of the game").

So far: the streams every file goes through, the `.wd` archives, the
compiled scripts (`.eco`), the textures (`.tex`), the parameters
(`.par`), the language table (`.lan`), the sound packs (`.wpk`), the
meshes (`.msh`), and the levels and terrains (`.lnd`, `.mis`, the
terrains' `.dat`).

## Streams

The game reads and writes every file through one small family of stream
classes (0x6f3db0–0x6f5bf0, in the file layer of docs/SUBSYSTEMS.md). None
has a name with evidence yet, so they go by their vtables:

| vtable | what | its fields after the base's |
| --- | --- | --- |
| 0x73d078 | the base: buffered, optionally zlib | |
| 0x73d08c | a file (`CreateFileA` at 0x6f4c80) | `HANDLE` |
| 0x73d0a0 | memory: a growable buffer (0x6f5250) | buffer, size, limit, growth step |
| 0x73d0b4 | a file that is added to the index when it is closed (0x6f5bf0) | its path |
| 0x73cfb0 | a stream over another stream (0x6eeed0) | the inner stream, ... |

The base (0x6f3e20 sets it up, 0x6f3f60 finishes it) holds a mode, a
status, a 0x200-byte buffer, the count consumed so far, a length limit and
a start offset. The mode is a set of bits, of which these are understood
(0x6f3e20 refuses a mode that is both read and write, or neither):

| bits | meaning |
| --- | --- |
| 0x0001 | read |
| 0x0002 | write |
| 0xf000 | a zlib level: when it is non-zero, reads inflate (0x6f4030) and writes deflate at that level |

The archives use mode 0x6001 for compressed data (read, level 6) and 1
for stored data. A subclass fills the buffer through the vtable's third
slot. 0x6f4590 reads n bytes and is what the rest of the game calls (182
callers).

## The `.wd` archives

`WDFiles/*.wd`, 21 archives in the Steam install. 0x6f8570 reads one into
the game's index of files, and 0x6f59d0 opens a file through that index:
from the archive that holds it, or from the disk. The archives are found
by a directory search at start-up (docs/SUBSYSTEMS.md, "Files and the
`.wd` archives"). `tools/wd.py` lists,
extracts and rebuilds them, and `make wd-check` rebuilds every archive in
`orig/` and compares it with the original byte for byte.

All integers are little-endian. A string is a u8 length and that many
bytes, with no terminator: a Windows path in the game's 8-bit codepage.

### Layout

| part | what |
| --- | --- |
| header | a zlib stream when the header's flag 0x01 is set, else the bytes as they are |
| members | each entry's data, one after another in directory order: a zlib stream when the entry's flag 0x01 is set, else the bytes as they are |
| directory | a zlib stream when the header's flag 0x01 is set |
| trailer | u32: the directory's distance from the end of the file, these four bytes included |

0x6f8570 opens the file inflating first and looks for the header's tag.
When the tag isn't there it opens the file again without inflating. The
header's flag 0x01 has to agree with how it was opened. To find the
directory it seeks to 4 bytes before the end, reads the trailer, and opens
the file again at the directory's offset.

### Header

| field | type | |
| --- | --- | --- |
| tag | 3 bytes | `ff a1 d0`, compared as `(u32 & 0xffffff) == 0xd0a1ff` |
| flags | u8 | |
| name | string | if flags & 0x08 |
| value | u32 | if flags & 0x10. An archive's is `0x02004457` (`"WD"`, 0, 2), compared at 0x6f8570; anything else is refused |
| id | 16 bytes | if flags & 0x20 |
| archive | string | if flags & 0x40: the archive that holds the file, as for an entry (below) |

Every archive in the install has flags 0x31: compressed, a value and an
id, but no name.

### Directory

| field | type | |
| --- | --- | --- |
| stamp | u64 | kept with the archive in the index |
| count | u16 | |
| entries | count × entry | |

Each entry:

| field | type | |
| --- | --- | --- |
| path | string | the name the game asks for, `Directory\file.ext` |
| flags | u8 | |
| offset | u32 | of the member, from the start of the file |
| stored size | u32 | the member's bytes in the archive |
| size | u32 | its bytes once inflated |
| name | string | if flags & 0x08 |
| value | u32 | if flags & 0x10. When its high half isn't zero, the game takes it as the member's magic, and the member doesn't hold one ([levels](#levels-and-terrains-lnd-mis-dat)) |
| id | 16 bytes | if flags & 0x20 |
| archive | string | if flags & 0x40: another archive's name, which holds the data. The reader looks it up among the archives it knows and adds it if it isn't there |

The entries' flags in the install are 0x00, 0x01, 0x03, 0x05, 0x09, 0x11,
0x19, 0x21, 0x2b, 0x31, 0x39 and 0x3b. Neither 0x6f8570 nor 0x6f59d0 reads
bits 0x02 or 0x04. No archive in the install uses 0x40.

The stamp is a Windows `FILETIME`: the reader compares it with the
last-write times of loose files ("Which copy wins" below). Every
archive's falls between September 1999 and August 2000.

Most ids read as version-1 GUIDs from 1999–2000. Some of the update
archives' ids don't.

### Compression

Members, headers and directories are zlib streams (`78 9c`) made by zlib
1.1.3 at level 6, the copy linked into the game (`make zlib-check`). zlib
1.1.3's `compress2` at level 6 gives every one of them back byte for byte.
Modern zlib gives back only a few of them, so `tools/wd.py` builds 1.1.3
from its pinned source (the one `tools/zlib_check.py` fetches) with the
system's C compiler.

One archive (`Update001.wd`) holds three paths twice, with the same data
each time. `tools/wd.py extract` writes such a file once. When a path
repeats with different data, the second copy goes in `.dup/<entry>/`, and
the manifest names it.

### The index

The archives aren't mounted as such: every file the start-up search finds
goes into one index of names (the object at `g_index`, made by
0x6f6940), and an archive's members are added to it as names of their own.
Steam's `DataPath` is `<install>/>`, and `>` matches any path, across
directories (0x6f8320), so the search (0x6f7e70, 0x6f8120) hands 0x6f8570
every file under the install. In each directory it takes first the
subdirectories, recursively, then the directory's own files, each in
`FindFirstFileA`'s order. A file's name in the index is its path below the
searched directory (`WDFiles\Levels.wd`), a member's is its path in the
directory (`Levels\!351.lnd`).

The index holds:

- the names, a hash table keyed by text with case ignored (the hash is
  0x6ffde0's, the comparison the C runtime's `_stricmp`): each name's
  flags, offset, size, the entry's name and value, its id, and which file
  holds it;
- the files that hold them (+0x38): each one's full path and stamp, the
  directory's stamp for an archive and the last-write time for a loose
  file;
- the ids (+0x1c): a hash table from an id to the name that has it.

For each file 0x6f8570 adds the file itself, with its header's flags and
id when it has a header (a loose file can be stored compressed behind
one), and then, when the header's value is the archive's, each member.
0x6f59d0, the opener, looks a name up (0x6f7530), and opens the file that
holds it at the member's offset, inflating when its flag 0x01 is set.

A file's own entry starts after its header: the header's size as read
(the tag, and each field its flags have), or for a compressed header
the size it takes deflated again, which the reader finds by writing the
header to memory through a deflating stream (0x6f5d30). That only
agrees with the file when it was made by the same zlib at the same
level.

An entry whose flag 0x40 names another archive is held there: the
lookup (0x6f7530) follows it. When that archive's name starts with `>`,
the rest is an id, and the ids' table gives the name to look up instead;
otherwise the archive's name is looked up as a name. Either way the
lookup goes on until it reaches an entry without the flag.

When the reader reads a file it already has, it first takes out every
name that file held (and their ids), so a file read again replaces what
it held.

### Which copy wins

When a name is already in the index, 0x6f8570 compares the stamps of the
two files that hold it, as 64-bit numbers (0x6fb021 for an archive's
members, 0x6f952e for a file on its own):

- **The newer copy wins.** The new one replaces the name only if its
  file's stamp is strictly greater. On an equal stamp the copy added
  first stays: in the install that only decides between the paths
  `Update001.wd` holds twice, and there the first entry wins.
- **A losing copy with an id of its own** is kept under another name:
  `>` and its id as text (0x6fcb80, lowercase, `8-4-4-4-12` digits), and
  the ids' table points that id there. This happens when both copies have
  ids (flag 0x20) and they differ. Otherwise the loser is dropped. A
  newer copy moves the old one to its `>` name. An older one goes to its
  own `>` name, unless a copy there is at least as new.
- **The order of the search** only matters for equal stamps. So
  `FindFirstFileA`'s order, which differs between file systems (Wine on
  Linux lists in the directory's own order), doesn't change the result
  for the install.

Because loose files are dated by their last-write time, a loose file with
a member's path (`Parameters\Earth.par` under the install) is newer than
any archive and wins: the game's data can be replaced without rebuilding
an archive.

In the Steam install, 599 names are held more than once, and the newer
copy is always in an update archive. `Update001.wd` replaces members of
`Scripts.wd`, `Meshes.wd`, `Levels.wd`, `Interface.wd`, `InterfaceEx.wd`,
`Textures.wd` and `Parameters.wd`, and `Update002.wd` those of
`Sounds.wd`. Of the replaced copies, 249 stay reachable by their ids and
358 are dropped. The number in an update's name decides nothing: of the
seven archives holding `Sounds\waveloop.inf`, `Update002.wd`'s copy wins,
since `Update003.wd` to `Update007.wd` are a day older. All seven copies
are the same.

`tools/wd.py resolve NAME...` says which file the game opens a name from,
and `tools/wd.py overrides` lists every name held more than once with the
copy that wins. Both apply this rule to the install in `orig/` (or
`--root DIR`), searched in NTFS's order.

### Using `tools/wd.py`

```
tools/wd.py list orig/WDFiles/Parameters.wd    # the header and the directory
make wd-extract                                # every archive into dump/wd/<archive>/, with dump/wd/<archive>.json
tools/wd.py build dump/wd/Scripts.wd.json -o build/Scripts.wd   # an archive again, from that tree
tools/wd.py resolve 'Sounds\waveloop.inf'      # which archive the game opens a name from
tools/wd.py overrides                          # every name held more than once, and the copy that wins
make wd-check                                  # every archive in orig/ rebuilt in memory and compared
```

The manifest (`<archive>.json`) keeps what the tree can't: the header,
the stamp, and each entry's order, flags and optional fields. `build`
works out the offsets and sizes. An edited or added member therefore
needs only the file and its line in the manifest. A rebuilt archive with
changed members is no longer the original, but it is laid out the way the
game's reader expects.

## The compiled scripts (`.eco`)

279 files in `Scripts.wd` and `Update001.wd`: campaigns, missions, game
types, units and AI players. **A script is i386 machine code**, made by the developers'
script compiler and linked when it is loaded. There is no bytecode and
no interpreter. 0x6d0520 reads a script and 0x6d0310 writes one. 0x6cf060
and 0x6cf5b0 load and link one, and keep it in a table keyed by a 16-byte
id, so a script is loaded once. 0x6cfea0 writes a script after a u32 and
its id, and 0x6cfc00 reads that back and links it: a save game holds the
script as the file had it, unlinked. What calls into a script, and with
what, is in docs/SCRIPTS.md, "Entering a script".
`tools/eco.py` parses, disassembles and counts them. `make eco-check`
parses all 279 and writes each back byte for byte.

All integers are little-endian u32s.

| field | what | linked by |
| --- | --- | --- |
| magic | `ECO\0` (`0x004f4345`) | |
| version | 1, the only one the reader takes; 2 in Lost Souls | |
| header | the size in bytes of a running copy's variables, the state and the loop budget included (+0xc0 of the script object). Between 8 and 96 in the install | |
| strings | a count, then that many bytes: NUL-terminated strings, addressed by their offset | |
| string relocations | a count, then u32 code offsets: each is an imm32 that gets the strings' address added | the loaders, 0x6cfc00 |
| native calls | a count, then (u32 code offset, u32 native index) pairs: each offset is the rel32 of an `e8` call, set to the native's address | 0x6d02d0 |
| entries | the states: a count, then u32 code offsets of functions, every one relocated. Each starts `push ebp; mov ebp, esp` | 0x6cf580 |
| handlers | a count, then 20-byte slots: a code offset (0 for an empty slot, relocated otherwise), the offset of the slot's descriptor in the strings block or 0, and three u32s that are always 0 | the loaders, 0x6cfc00 |
| table | the events: a count, then u32 code offsets, relocated where non-zero | 0x6cf540 |
| code | a count, then the machine code | |

A native index is the native's **registration index**: `ScriptNative`'s
constructor (0x6d13b0) appends each native to the table at `0x00a66ce4`
and keeps its position in the descriptor, and 0x6d02d0 links a call as
`rel32 = table[index] - (site + 4)`. docs/SCRIPTS.md has what this says
about the natives.

The handler table's length depends on the kind of script: 10 slots in
the 202 mission and game type scripts, 125 in the 48 unit scripts, and 3
in the 29 AI player and campaign scripts. The events: 22 for missions and
game types, 19 for campaigns, 9 or none for units, none for AI players.

The strings block holds more than strings: each string is preceded by a
zero u32, and a slot's descriptor (read by 0x6cfa00 to 0x6cfbd0) is u32s
in the same block:

| offset | what |
| --- | --- |
| +0 | the number of options |
| +4 | the offset in the variables of the option chosen |
| +8 | a word the game reads with 0x6cfba0, 128 where there's none |
| +0xc | flags, bits 0 and 1, read with 0x6cfbd0 |
| +0x10 | the name's key: a string's offset, less 4 |
| +0x14 | the options' keys, one u32 each |

A key is looked up in the language table (0x6eda90). Only slots 4 to 9 of
the game types and some of the units' command slots have one.

### The code

The compiler uses only 25 instructions in 70 operand forms across all
234,708 instructions (`mov`, `push`, `pop`, `call`, `ret`, `jmp`, the
conditional jumps, `cmp`, `and`, `or`, `xor`, `add`, `sub`, `neg`,
`lea`, `cdq`, `mul`, `imul`, `div`, `idiv`). Every function has an EBP
frame. Natives and the scripts' own functions remove their arguments
themselves (`ret n`), and nothing cleans up after a call.

Two of three mods for Lost Souls that were read have scripts of a later build
of the compiler, which makes four more: `inc eax` and `dec eax`, and `and` and
`or` of a register with a place (`and eax, [ebp - n]`). The translator and the
port's machine take these too.

An x86-64 port can't call into this code as it is. The subset is small
enough to translate each script to C once, from the player's own files:
`tools/eco_c.py` does, and runs every translation beside the original's
code to compare them (docs/SCRIPTS.md, "Translated to C"). The native
calls go through the same index table (docs/ROADMAP.md, phase 4).

### Using `tools/eco.py`

```
tools/eco.py info dump/wd/Scripts.wd/Scripts/units/AdvancedTank.eco   # the blocks
tools/eco.py dis  dump/wd/Scripts.wd/Scripts/units/AdvancedTank.eco   # the code, annotated
tools/eco.py kinds    # per kind of script, the states, events and slots filled, and their arguments
make script-usage     # every native's call sites across all scripts, build/map/script_usage.tsv
make eco-check        # all 279 scripts parse, link inside their code, and write back byte for byte
```

`make eco-check` also checks docs/SCRIPTS.md's account of entering a
script against every script: its kind from its counts of slots and
events, the arguments each state, event and known slot pops (its `ret`),
each descriptor inside the strings block, and slot 1 saving header / 4
words.

`dis` labels the states, the events (with the arguments the engine
passes) and the handler slots (by meaning where it's known, with their
descriptors' offsets), shows each string a relocation
points at, and names each native call by its index, its address and its
name where `config/symbols.tsv` has one. That takes
`build/map/script_bindings.tsv` (`make script-bindings`). Its output
quotes the game's strings, so it stays out of the repository.

## Textures (`.tex`)

581 files, mostly in `Textures.wd` and the interface archives. 0x619e40
reads one file, and 0x61a2b0 reads each image in it. `tools/tex.py`
parses them and exports PNGs. `make tex-check` parses all 581 (5,655
images) and writes each back byte for byte.

All integers are little-endian u32s.

| field | | |
| --- | --- | --- |
| magic | `TEX\0` (`0x00584554`) | |
| version | 1 | |
| flags | | |
| count a | if flags & 0x80000000 | |
| count b | if flags & 0x40000000 | |
| count c | if flags & 0x10000000 | |
| images | one image when a × b × c is less than 2, read with the file's flags; else a × b × c of them, each after its own magic, version and flags | |

The counts' meanings aren't established. In the install they are
(a, 1, 1) with a from 2 to 512, or (1, 2, 1) and (1, 4, 1).

Each image:

| field | | |
| --- | --- | --- |
| format | the pixel format | |
| width | if flags & 0x01000000, else 1 | |
| height | if flags & 0x02000000, else 1 | |
| mips | if flags & 0x04, else 1: the levels that follow, each a quarter of the one before | |
| four words | one each if flags & 0x10000, 0x20000, 0x40000, 0x80000. Meaning not established | |
| pixels | width × height, then each smaller level | |

An image must have flag 0x02, or 0x61a2b0 refuses it. The formats it
reads are 0x8 (one byte per pixel), 0x8888 (four bytes per pixel) and
0x20000888 (a u32 size, then a blob that 0x61ae50 decodes). Every image
in the install is 0x8888. Bits 0x20 and 0x400 occur in image flags but
0x61a2b0 doesn't read them.

The 0x8888 bytes are **R, G, B, A** in that order. That's read from the
textures, not yet from the code that uploads them. Lava comes out red
and fire orange in that order, and both would be blue the other way
round.

```
tools/tex.py info dump/wd/Textures.wd/Textures/fire.tex   # flags, counts, images
tools/tex.py png  dump/wd/Textures.wd/Textures/*.tex      # PNGs into dump/tex/
make tex-check                                            # all of them, byte for byte
```

## Parameters (`.par`)

Two files, one in `Parameters.wd` and the update's in `Update001.wd`,
each beside text files the reader doesn't use. 0x4ba160 reads one, and
each kind of record has its own reader, a virtual function of the class
it loads into. `tools/par.py` parses them and dumps them as JSON. `make
par-check` parses both and writes each back byte for byte.

All integers are little-endian u32s. A string is a length, then that many
bytes, with no terminator.

| field | | |
| --- | --- | --- |
| magic | `PAR\0` (`0x00524150`) | anything else and 0x4ba160 gives up |
| word | read, then not used by 0x4ba160 | 0x99 in both |
| groups | a collection (0x4ba7d0) of groups | |
| items | a collection (0x4ba940) of items | |

A collection is a count, a word (kept by the collection unless it's -1;
0 in both files), then that many records, each loaded by its class's
slot 1.

A group (`ParameterGroup`, 0x47af00) is two words, then a count of
entries and the entries. An entry (`ParameterEntry`, 0x550230) describes
itself:

| field | | |
| --- | --- | --- |
| name | a string | |
| words | a count, then that many words | none or one in the install |
| kinds | a count, then that many bytes | |
| values | one per kind: a word if its kind is 0, else a string | the kinds in the install are 0 and 1 |

So the file can be read and rebuilt without knowing what a field means.
The meanings are in the code that reads an entry's values once loaded,
not in the file. The groups' two words take 24 pairs of values (the first
0 to 3, the second 1 to 10). Most pairs have one layout of kinds for all
their entries, some up to ten, and a group holds 1 to 55 entries. What
the words mean isn't established.

Once loaded, the database is the global at 0x767ac0 (`ParameterDatabase`,
loaded by 0x4b9d40 through its slot 1, 0x4ba160): its groups are an array
at +4, each with its entries at +0x10, 0x1c bytes apart. An entry keeps
its name at +4, its words at +0xc, its kinds at +0x14 and its values at
+0x18 (0x550230). A map object names its entry by a word at +0xc, the
group's index in the high half and the entry's in the low, and keeps a
pointer to the entry's values at +0x10 (0x4768f0). So the code reads a
unit's parameters as values by their index: `GetNumberOfUnits_460` reads
the 38th, bits 3 to 5 of which sort the units into four kinds.

An item (`ResearchItem`, 0x531910) has fixed fields: six words, two
strings, a word, a string, a word, then a count and that many words (none
to two in the install). `AddResearch` looks its name up among them
(0x4ba6b0 compares the first string, case blind), so they're the research
the players can have. The count and words at the end are the items it
needs: 0x46e880, which queues an item for research, queues each of them
the player hasn't got first. The first word is the item's own index; the
second is 1, 2 or 3 for most items, the race of the side whose names
they carry, or 0: 0x46ee30 compares it with the player's race
(`Player` +0x2c), taking 0 for any. The next four are its cost
and its time, each a campaign's and then a skirmish's: 0x531eb0 and
0x531f20 take the skirmish's where fewer than two levels are loaded,
and divide the cost by 0x748e9c's value and multiply the time by 1200
over 0x748e98's (src/params.h). What the rest mean isn't established.

### What the values are

An entry's values are a C struct, read by offset: a word is 4 bytes, and a
string is held as a pointer, so value *n* is at offset 4*n*. Which struct
it is comes from the entry itself, and the game checks it once the file is
loaded: at the end of 0x4b9d40, 0x4ba3d0 indexes the entries by name (each
must be used once) and 0x4bd4e0 checks them against a schema
that static objects register before WinMain (their initializers are at
0x4bb180–0x4bccf0). 0x4b9d40 ignores both answers, so a file that breaks
the schema is loaded all the same.

**Value 0 is the kind of object the entry makes.** Each kind is the
constant that slot 0 of one class returns, and a class's kind has its
base's bits: kind 0 is the map object (`MapObject`, whose slot 0
returns 0), kind 1 `PlacedObject` on it, 0x101 `CActive` on that,
0x10101 the building (`Building`) on that. A registration (0x4bcda0)
gives a kind's struct size: an entry of exactly that kind has that many
words, and one of a kind built on it at least as many (0x4bd6b0). Another
(0x4bd150) marks a string in a kind's struct as the name of another entry
(or empty). The word after it is -1 in the file, and the loader puts the
named entry's id there (0x4bd790, through 0x4ba660's lookup by name), so
the code follows it without searching. Groups of types 7 to 10 (a group's
second word) hold data, not objects, and these checks skip them.

| kind | class | words | names of other entries at |
| --- | --- | --- | --- |
| 0 | `MapObject` | 14 | 6, 8, 10, 12 |
| 0x1 | `PlacedObject` | 21 | |
| 0x2 | `Mount` | 19 | |
| 0x101 | `CActive` | 31 | 22, 24 |
| 0x102 | `Weapon` | 37 | 24, 35 |
| 0x201 | `Scenery` | 24 | 22 |
| 0x10101 | `Building` (the building) | 82 | 16 values from 34 to 79 |
| 0x20101 | `UnitList` (the unit with a list) | none of its own | |
| 0xc00101 | `Vehicle` | 49 | 39, 41, 43, 45, 47 |
| 0x10004 | `TimedSteps` (on the counted base, not a map object) | 57 | 17 to 52, every fifth |

The check (0x4bd4e0, with 0x4bd6b0, 0x4bd790, 0x4bd890) and the lookups
by name (0x4ba660 for an entry's id, 0x4ba6b0 for an item's index) are
decompiled in `src/params.cpp`, the database's types in `src/params.h`.
`tools/par.py` holds the whole schema (36 kinds, `KIND_SIZES`,
`KIND_REFS`, `KIND_CLASSES`). Every registered kind is the slot 0 constant
of exactly one class in `config/classes.tsv`, and the classes' bases agree
with the bits.

What the base's words are, from the code that reads them:

- Value 1 is the object's mesh. The map object's slot 6 (0x4768f0), which
  sets an object's entry, passes it to 0x5ef7a0, which caches meshes by
  name and loads one with 0x5eebd0. That formats the name with the string
  resources 0x1201 and 0x1202, the name with `.msh` and with `.aod`, and
  opens them.
- Value 7, the id that value 6 names, is the entry 0x4768f0 gives
  0x675a30, whose result the object keeps at +0x18.
- Value 14, in a kind 1 struct (`PlacedObject`'s), is the object's most
  hit points. That class's slot 6 (0x546620) sets both +0x44 and +0x46 to
  it: +0x44 is what `GetHP` returns (slot 48, 0x54b690), and +0x46 is
  slot 49's (0x54b6a0), to which `RegenerateHP`'s 0x4152f0 raises +0x44.
- Value 31 of a building is its kind among buildings: 0x417cb0, the
  building's slot 6, copies it to +0xfc, which `GetNumberOfBuildings_457`
  compares with its argument.
- Value 38 of a unit, bits 3 to 5, sort the units in
  `GetNumberOfUnits_460`.

`make par-reads` (`tools/par_reads.py`) finds the rest of these reads: it
decompiles every function in the vtables of the map object's classes
(870 of them, 39 classes) and lists, from Ghidra's p-code, each load of a
value through the object's +0x10, with the kinds whose classes hold the
function, and what becomes of the value: the field of the object it's
stored in, the constant it's compared with or masked by, the call it's
passed to (`build/map/par_reads.tsv`). It finds 75 reads, most of them in
a class's slot 6, which copies what the class needs into its fields when
the object gets its entry: those fields are where the rest of the code
finds a value, so a field's meaning is the value's. Value 14 to +0x44 and
+0x46 and a building's value 31 to +0xfc are among them. Reads outside
the vtables (natives that read another object's values, the interface)
aren't covered.

The words that name entries name the same sort of entry throughout the
install (`tools/par.py refs`):

| kind | word | names |
| --- | --- | --- |
| 0 | 6 | a type 8 entry (sounds and talk: `CSoundPackData`, ...), which 0x4768f0 gives 0x675a30 by its id (value 7) |
| 0 | 8, 10, 12 | entries of kinds 0x80401, 0x20401, 0x10004, 0x40401, 0x20201, 0x201 |
| 0x101 | 22 | a type 8 entry |
| 0x101 | 24 | a type 7 entry: a `CShieldGeneratorData`, the only struct of type 7 |
| 0x102 | 24 | a kind 0x10401 entry, for every 0x102 |
| 0xc00101 | 39, 41, 43, 45 | kind 0x80401 entries |
| 0xc00101 | 47 | a kind 0x20401 entry |
| 0x10101 | 42, 54 | another building |

And each group type holds the entries of a few kinds only, in both files:

| type | kinds |
| --- | --- |
| 1 | 0xc00101 and the four built on it (`Vehicle`'s) |
| 2 | 0x102 |
| 3 | 0x10401 |
| 4 | 0x10101 (buildings) |
| 5 | the other kinds on 0x1 (on 0x101, 0x201, 0x401 and 0x801), 0x1002 (on 0x2) and 0x10004 |
| 6 | 0x2, 0x202, 0x402, 0x802 |
| 7 to 10 | data |

The data groups' entries are structs the game names in its registrations
(0x4bcf90, 0x4bd310; the names are strings it passes). 0x4bd4e0 checks the
sizes of types 7 and 9 only: types 8 and 10 hold several structs, which
it doesn't tell apart there.

| type | structs (words) |
| --- | --- |
| 7 | `CShieldGeneratorData` (5) |
| 8 | `CSoundPackData` (8), `CTalkPackData` (7), `CPlayerTalkPackData` (23) |
| 9 | `CSpecialUpdateLinkData` (2): value 0 names an entry, its id in value 1 |
| 10 | `CTalkPackDelaysData` (7), `CPlayerTalkPackDelaysData` (23), `CMusicPackData` (19), `CMeshButtonData` (5), `CPlayerInterfaceMeshesData` (16), `CSpecialMeshData` (2), `CExperienceLevelData` (6), `CSpecialNameData` (1) |

A group's first word is 0 to 3. The entries of groups 1, 2 and 3 have
names that start with the three sides' (ED, UCS, LC), the same numbers
the players' races have (+0x2c of `Player`); those of group 0
don't. What the second word means beyond 7 to 10 isn't established; the
kinds show what each group holds (`tools/par.py schema`).

```
tools/par.py info dump/wd/Parameters.wd/Parameters/EARTH2150.par   # counts, the groups' pairs
tools/par.py dump dump/wd/Parameters.wd/Parameters/EARTH2150.par   # JSON into dump/par/
tools/par.py schema dump/wd/Parameters.wd/Parameters/EARTH2150.par # entries by kind, and the check
tools/par.py refs dump/wd/Parameters.wd/Parameters/EARTH2150.par   # what the names name
make par-check                                                     # both: byte for byte, and the schema
```

## The language table (`.lan`)

One file, in `Language.wd`. 0x6ee0e0 reads it, and puts each pair in the
game's table of strings by key, the same table 0x6eda90 looks strings up
in. `tools/lan.py` parses it and dumps the pairs as JSON. `make
lan-check` parses it and writes it back byte for byte.

| field | | |
| --- | --- | --- |
| magic | `LAN\0` (`0x004E414C`) | anything else and 0x6ee0e0 gives up |
| version | 1, the only one 0x6ee0e0 reads; Lost Souls has 2 as well (docs/LOSTSOULS.md) | |
| count | the pairs | 3,309 in the install, every key different |
| pairs | a key, then its text | |

Each string is read by 0x6ff0e0: a u32 length, then that many bytes. It
makes the game's string buffer: a reference count (1), the capacity, the
length, then the characters and a terminator, which isn't in the file.

```
tools/lan.py info dump/wd/Language.wd/Language/language.lan   # the pairs
tools/lan.py dump dump/wd/Language.wd/Language/language.lan   # JSON into dump/lan/
make lan-check                                                # byte for byte
```

## Sound packs (`.wpk`)

566 files, 283 in `Sounds.wd` and the same names again in
`Update002.wd`. 0x677000 opens one by name (the `sounds` directory, the
name, `.wpk`) and reads it. `tools/wpk.py` parses them and lists their
entries. `make wpk-check` parses all 566 (4,000 entries) and writes each
back byte for byte.

| field | | |
| --- | --- | --- |
| magic | `WPK\0` (`0x004B5057`) | |
| version | 0 | 0x677000 refuses any other magic or version |
| counts a, b, c | three u32s, kept at +0x1c, +0x20 and +0x24 | (a, 0, 0) in 350 packs, all three non-zero in 216 |
| size | a u32: the bytes after the header | |
| entries | a + b + c of them | |

Each entry is a u32, then a sound's path ending in a zero byte. 0x677000
keeps the word and hands the path to 0x6762a0, which loads the sound. The
word is 100 in 3,892 of the 4,000 entries. What the counts and the word
mean isn't established.

```
tools/wpk.py info dump/wd/Sounds.wd/Sounds/BS_Build.wpk   # counts and entries
make wpk-check                                            # all of them, byte for byte
```

## Meshes (`.msh`)

1,179 files, almost all in `Meshes.wd`. `tools/msh.py` parses them and
names their fields, `make msh-check` parses all of them, recomputes the
header fields the game derives from others and writes each back byte for
byte, and `tools/msh.py obj` writes a mesh's geometry as Wavefront OBJ.

```
tools/msh.py info -v dump/wd/Meshes.wd/meshes/UCSBBA.msh   # the header's fields and the nodes'
tools/msh.py obj dump/wd/Meshes.wd/meshes/UCSBBA.msh -f 99 # to dump/msh/, each animation at its last frame
make msh-check                                             # all of them, byte for byte
```

### Loading

0x5ef7a0 keeps the meshes in a table by name and loads a missing one with
`LoadMesh` (0x5eebd0). That opens the name with string resource 0x1201
(the `.msh`) and, failing that, 0x1202 (a text source, `.aod`), and falls
back to `XXDEFAULT`. A `.msh` gets its class from the value of its index
entry: 1 (the 196 trees) the tree, `TreeMesh` (0x430 bytes), none
the geometry, `GeometryMesh` (0x670). Both derive from
`Mesh`, whose slot 4 is `ReadMeshHeader` (0x5efb40) and slot 5
its writer (0x5efdc0). The class's slot 4 reads the rest: 0x6080a0 the
geometry, 0x5c9470 the tree.

The archives hold one text source (`Update001.wd`, `meshes\UCSBBA.aod`,
beside its `.msh`). The game's reader of them, for a source whose first
line is `Dynamic` (0x600c60, then `ParseMeshObject`, 0x603300) or a tree
(0x5c8710), fills the same fields as the `.msh` readers, and its keywords
are where the fields' names below come from. The text's y is negated as
it's read; a `.msh` holds the game's coordinates. For geometry it also
computes the header's derived fields (0x607220, 0x6070e0), which a `.msh`
holds already. Comparing UCSBBA's two, the `.msh`'s x and y are the
source's moved by -0.5.

Coordinates: z is up, and the footprint's cells (below) are 1.0 wide.
Fixed-point values are in 1/256 (0x736190 and 0x73ac98 convert).

### The header

Every mesh starts with the header `ReadMeshHeader` reads: `MESH`
(`0x4853454D`), version 1 (anything else refused), then the fields below,
read into the object from +0xc. The file has no room for +0x1bc..+0x1c0.
File offset = object offset - 4 up to +0x1bc, - 8 after.

| object | size | field | |
| --- | --- | --- | --- |
| +0xc | 4 | kind | 0 geometry, 1 tree |
| +0x10 | 4 | footprint | the cells of a 4x4 grid the object stands on: cell x + 4y is bit 15 - (x + 4y) |
| +0x14 | 4 | frames | the frame counts of four animations, animation a in byte 3 - a (`Animation a, n` in the source) |
| +0x18 | 4 | frame | the current frame of each animation, likewise; 0 in the files. 0x604410 reads it for every node |
| +0x1c | 0x30 | points | slots 1 to 4 again, as floats (x, y, z); (-0.5, -0.5, 0) when unused |
| +0x4c | 0xc0 | spot lights 1 to 4 | 0x30 each, below |
| +0x10c | 0x70 | omni lights 1 to 4 | 0x1c each, below |
| +0x17c | 0x20 | heights | an i16 per footprint cell: its height in 1/256 |
| +0x19c | 0x10 | cell flags | a byte per cell, four flags (the four integers of its `Box` line) |
| +0x1ac | 0x10 | facings | the footprint turned to each of four facings (0x607220): the low 16 bits the cells, the top byte four 2-bit numbers from their extent |
| +0x1c0 | 0x20 | facing flags | a u64 per facing: the cells' flags turned likewise, four bits a cell |
| +0x1e0 | 0x188 | slots 1 to 49 | 8 bytes each, below (the object's +0x1d8 + 8n) |
| +0x368 | 8 | extent | four u16: the top level's vertices' \|max y\|, \|min y\|, \|max x\|, \|min x\| in 1/256 (0x6070e0). 0x547e30, on the map's grid, reads them |

The footprint comes from the source's `Box x, y, z, f1, f2, f3, f4` lines
(`ParseMeshBoxes`, 0x601f30): the cell from x and y, the height from z, the
flags from f1 to f4 (bits 0 to 3). `make msh-check` turns every footprint
as 0x607220 does and compares the facings' low bits, and recomputes the
extent.

**Slots** (`ParseMeshSlots`, 0x602090): points where things go. Each is
three i16, x, y, z in 1/256 (`0x8000` each when the mesh has no such
slot), a byte, the direction from the line's first point to its second
(256 to a turn), and a byte from its tenth value (0x80 when it has none).
A source names a slot with two letters and a number, and the table at
0x751538 gives each code its slots:

| slots | code | | slots | code |
| --- | --- | --- | --- | --- |
| 1-4 | `BC`, `SC` (also the floats at +0x1c) | | 33-36 | `WT` |
| 5-8 | `MI` (the node it's given in gets bit 0x1000 << (n - 1)) | | 37-38 | `CH` |
| 9-12 | `SS` | | 39-40 | `ST` |
| 13-16 | the spot lights' positions | | 41-42 | `SE` |
| 17-20 | the omni lights' positions | | 43-44 | `SK` |
| 21-24 | `TR` | | 45 | `IN` |
| 25-28 | `HT` | | 46 | `CE` |
| 29-32 | `SM` | | 47, 48, 49 | `PR`, `MV`, `LN` |

What the codes stand for isn't established beyond `MI` and `BC`: the
renderer (0x604410) asks the object drawn (its slot 0x84, with i from 0
to 3) for what's attached to it, draws attachment i at slot 5 + i in the
node that has bit 0x1000 << i, and the attachment's own attachments at the
attachment mesh's points (+0x1c). 0x605f50 gives slot 5 + i's position the
same way, for 0x44cab0 and 0x44e700.

**Lights** (`ParseMeshLights`, 0x602340), from `Light n, ...` (twelve
floats: a point, a second point, three values, and a colour) and `Omni n,
...` (seven: a point, a value, a colour). The positions go to the slots
above as well. A spot light, 0x30 bytes:

| | field | from |
| --- | --- | --- |
| +0 | x, y, z | the first point |
| +0xc | r, g, b | the last three values |
| +0x18 | reach | the distance to the second point (an octagonal estimate) |
| +0x1c | heading | the direction to the second point in x, y, 0 to 255 (a u32) |
| +0x20 | | tan(the seventh value / 2): the cone |
| +0x24 | | the eighth value × reach / 2 |
| +0x28 | | the second point's height over the first, per unit across |
| +0x2c | | the ninth value |

An omni light, 0x1c bytes: x, y, z, r, g, b, then its value. Only two
meshes have one.

### Geometry (kind 0)

After the header, 0x6080a0 reads a u32 (+0x5d4) and then the first node,
which is embedded in the mesh at +0x5d8 (`MeshNode`, 0x94 bytes,
read by 0x607910). A node:

| node | field | | |
| --- | --- | --- | --- |
| +0x14 | vertices | u32 | the count |
| +0x4 | vertex blocks | u32 count, then 0xa0 bytes each | four vertices each, below |
| +0x28 | flags | u32 | below |
| +0x2c | texture | a string | the name, given to 0x5ece90, which keeps the textures by name and falls back to `Textures\Default.tex` (00750e24) |
| +0x34 | faces | u32 count, 8 bytes each | three u16 vertex indices, a u16 of flags |
| +0x48 | scales | u32 count, 12 bytes each | x, y, z: one per frame of the node's animation (`TcbScale` keys, interpolated) |
| +0x5c | translations | u32 count, 12 bytes each | the node's position at each frame (`Translation`) |
| +0x70 | rotations | u32 count, 64 bytes each | a 4x4 matrix per frame (`TcbRotation`) |
| +0x80 | animation | u32 | which of the four animations the keys follow (0 to 3) |
| +0x84 | position | 3 floats | the node's place when it has no translations (`Position`) |
| +0x90 | barrel | u8 | the barrel's angle, 256 a turn (`Barrel`'s radians times 128/3.14159, 0x603300), with flag 0x200 |
| +0x24 | more | u32 | not zero: another node follows (read into a new one) |

The vertex blocks are four vertices side by side: field k of a block is
four floats at +0x10k, one per vertex (vertex i is lane i % 4 of block
i / 4):

| field | | |
| --- | --- | --- |
| 0, 1, 2 | position x, y, z | `VertexList` |
| 3, 4, 5 | normal x, y, z | `NormalList`; unit length in every file |
| 6, 7 | u, v | `UVVertexList`, v as 1 - the source's. The reader multiplies both by 0x9dd0c0, which the renderer sets: 256 under Glide (0x5da010), 1 under Direct3D (0x5b67e0) and OpenGL (0x5f0530) |
| 8 | | 0 in every file (the text reader writes 0) |
| 9 | two u16 per vertex | at +0x90 + 2·lane an earlier vertex with the same normal, at +0x98 + 2·lane one at the same position; 0xffff if none |

A face is three of the node's vertices; the source's faces name a
position, a texture coordinate and a normal each, and the reader makes a
vertex per distinct combination (0x6012c0). Bit 0 of the flags is always
set; bit 1 when the face's normal points up (its z over 0.5). Faces are
clockwise in the game's coordinates seen from the front.

Each array of keys has one element per frame of the node's animation (the
header's `frames`); an empty one leaves the node static. Every rotation in
the files is orthonormal, with no translation.

The flags:

| bits | | |
| --- | --- | --- |
| 0-7 | levels closed | how many levels end before this node |
| 0x100 | `ViewerFaced` | turned to face the viewer |
| 0x200 | `Barrel` | turned by an angle the drawing sets (0x9dcd98, from the attached object's +0x2f) |
| 0x400 | `Rotor` | turned about z by another (0x9dcd9c) |
| 0x800 | child | opens a level: the node has its own transform under the current one (a nested `Object`) |
| 0x1000 << i | | holds attachment i (`MI` slot i + 1, above) |

The nodes are a tree written as a chain. The renderer (0x604410, the
geometry class's slot 6) keeps a stack of matrices: for each node it pops
as many as the low byte says; a node with 0x800 pushes the current one and
builds its own on it: the translation for the current frame (else the
position), the barrel's and rotor's turns, the rotation for the frame,
the scale for the frame, each applied before the ones above (row vectors:
0x5ee050 multiplies M × current). A node without 0x800 is drawn with the
current one. The u32 at +0x5d4 is the count of levels closed after the
last node. The frame is the header's byte for the node's animation.
`tools/msh.py obj -f N` places the nodes this way at frame N (or each
animation's last), barrel and rotor at rest, and writes y negated, as the
source had it, so that the faces are counter-clockwise.

The buildings' first animation (EDBBAB's, for one) raises their parts
from below the ground: frame 0 is the building not yet built.

### Trees (kind 1)

0x5c9470 (`TreeMesh`'s slot 4) reads 0x9c bytes of fields after the
header, two strings, then a count and that many child meshes, each a
whole mesh with its own header, read by its class's slot 4 (all 251 in the
files are trees). The fields, with the keywords of their text reader
(0x5c8710):

| object | field | |
| --- | --- | --- |
| +0x370 | effect | the kind after `Object`: 1 `Explosion`, 2 `Track`, 3 `ScaleableObject`, 4 `MappedExplosion`, 5 `FlatExplosion`, 6 `Laser`, 7 `LaserWall`, 8 `Shockwave`, 9 `line`, 10 `Sphere`, 11 `ElectricalCannon`, 12 `Lighting`, 13 `Smoke`, 14 `Kilwater`; 0 none |
| +0x374 | `LightType` | 0 `Const`, 1 `Pyramid`, 2 `Trapezium`, 3 `Random` |
| +0x378 | `Frames` | five i32: the first frame, the count (last - first + 1), the fourth value, the fifth, the third |
| +0x38c | | two floats: 1 / the fourth and 1 / the fifth |
| +0x394 | `Size` | a rectangle, x0, y0, x1, y1 (`Width w`: ±w/2) |
| +0x3a4 | `Size2` | another; `Size` and `Width` set it too |
| +0x3b4 | | `Size`'s fifth value, then half its width |
| +0x3c0 | `Additive` | i32 |
| +0x3c4 | `Light` | r, g, b, times the fourth value |
| +0x3d0 | `Color` | four floats |
| +0x3e0 | `Alpha` | its integer, then its two floats in reverse |
| +0x3ec | `Scale` | two floats in reverse |
| +0x3f4 | `Position` | x, y, z (sets `Position2` too) |
| +0x400 | `Position2` | x, y, z |

The strings: the name (`Mesh`, +0x410) and a texture (`Texture`, +0x414,
given to 0x5ece90). A string is a u32 length, then that many bytes.

### What's left

The meaning of most slot codes, of the lights' three plain values and the
facings' top byte; where the barrel's and rotor's angles come from; the mesh-level arrays at +0x608..+0x658,
which no reader fills; the tree's third, fourth and fifth `Frames` values.

## Levels and terrains (`.lnd`, `.mis`, `.dat`)

What the archives hold of them:

| archive | members |
| --- | --- |
| `Levels.wd` | 107 `.lnd`, 107 `.mis` |
| `Update001.wd` | 17 `.lnd`, 17 `.mis` (one pair twice), among its other members |
| `Terrains.wd` | 7 `.dat` (the tile sets below), 1 `.atd` |
| `TerrainsEx.wd` | 9 `.tex`: textures, which `make tex-check` covers |

The other update archives hold none. `Update001.wd`'s other `.dat` files
are the interface's, of another kind (value `0x01004449`).

A level is a pair: the `.lnd` holds the terrain, the `.mis` the mission
on it. Their paths aren't strings in `.rdata`: 0x462c40 and 0x465e80
build them from the executable's string table (`LoadStringA`), a
directory and a pattern: resources 0x1300 and 0x1301 (`Levels`,
`%s.lnd`), 0x1302 (`%s.mis`), 0x1100 and 0x1104 (`Terrains`, `%s.dat`).
The readers were found by their magics instead.

**The magic.** Each of these files starts with a magic, two letters, a
zero and a version: `LD` for the `.lnd` (`0x0300444c`, version 3), `MD`
for the `.mis` (`0x0600444d`), `TD` for the tile sets (`0x04004454`).
The readers (0x468060, 0x468bf0, 0x5602e0, 0x562030) first look the
path up in the index (0x6f7530) and take the entry's value. When the
value's high half isn't zero it is the magic, and the file doesn't hold
one. That's the next version: `0x0400444c`, `0x0700444d`, `0x05004454`.
The writers (0x55c8c0, 0x468830) make that version, and give the magic
to 0x6f5d30, which adds the file to the index with it. In the install, 31
levels are at the lower version and 93 at the higher; all 7 tile sets at
the higher. A file found by its id opens through 0x6f5780, and 0x6f7a70
turns an id into the entry's path.

All integers are little-endian. A string is 0x6ff0e0's: a u32 length,
then that many bytes, with no terminator.

### `.lnd`

0x468060 (a level: the `.mis`, then its `.lnd`) and 0x468bf0 (a `.lnd`
alone) read the magic, the width and the height, and 0x55bf50 reads the
rest into the level (Level, src/player.h) and the grids below.
0x55c8c0 writes it all. 0x55d5b0 and 0x55e070 read it again, from the id
the level keeps at +0x48.

The grids hold a value per point of the level, row by row: the cells'
corners, as 0x6abd00 takes a cell's four, (x, y), (x+1, y), (x+1, y+1)
and (x, y+1). In memory each is 256 × 256, the level at its place in it.

| field | | meaning |
| --- | --- | --- |
| magic | `0x0300444c`, or none: the entry's value | |
| width, height | u32s | 1 to 256 and multiples of 16, or 0x55bf50 refuses them. 0x468060 wants the `.mis` header's |
| border | u32, at +0x30 | at least 0, and less than half the width and half the height (0x55bf50). 16 in all but one file. 0x560c60 walls that many rows and columns off at each edge: height 0x1fff and class 0xff (0x8dc8a0) |
| name | string, into +0x18 | a key of the language table in every file (`translate...`) |
| tile set | version 3: a string, the name for resource 0x1104 (`%s.dat`); version 4: 16 bytes, the tile set's id in the index | 0x55bf50 loads it with 0x562030 |
| heights | u16s, into 0x99c8b8 and 0x95c8b8 | the ground's height. An object put on the surface takes it as its position's third word (0x4397c0, 0x498030, through slot 13); in the tunnels the word is 0x2000 × layer + 0x800 instead. 0x95c8b8 is the height by layer, 0x10000 points each: the surface's from this grid, the tunnels' (0x97c8b8) 0x800 where there's a tunnel and 0xa00 elsewhere (0x560c60) |
| tunnels | bytes, into 0x7b00a0 | below 0x40 the point is in a tunnel, and the value is the tunnel's kind in `Tunnels.atd`: 0x560c60 marks those points (bit 19 of 0x8dc8a0, which 0x4a2f70 reads for layer 1) and 0x60d7a0 draws the tunnels with the kind's points and lights. 0x40: no tunnel (0x55c5d0's default). 0x41: forbidden: 0x443ce0 won't dig there, and 0x60d7a0 draws those points when the console variable `Graph.Tunnels.Forbidden` (0x751a2c) is on |
| terrain | bytes, into 0x8780a0 | bits 0 to 2 the point's terrain kind, which picks the cells' tiles (below). The editor's texture buttons are controls 0x4d8 + kind (0x6c16e0 hands 0x6a7890 the kind), its brush writes the kind here (0x6b51c0), and the table at 0x753bc0 pairs each control with its language key, `translateEditorTexture` and the kind's name: 0 `Soil2`, 1 `Rock1`, 2 `Rock2`, 3 `Soil1`, 4 `Grass1`, 5 `Sand1`, 6 `Sand2`, 7 `Grass2`. Bit 3 goes into the tile key (0x6abd00 passes it to 0x562620). Bit 7 picks, in 0x6c3d80, between two numbers for each of the cell's sides; it isn't established what for (the diagonal that halves the cell, perhaps). Bits 5 and 6 are 0 in the install, bit 4 set at some points |
| resources | bytes, into 0x9bc8b8 | what there is to mine at the point. 0x4993f0 (slot 364 of HarvesterVehicle) takes up to 0x74119c's worth from it and the same from the level's +0x5c, which ResourcesLeftInMoney (0x5b5310) returns scaled; +0x5c starts as this grid's sum (the `.mis` header's resources, 0x55eb20), and 0x4d0640 sums the grid too, scaled the same way. Multiples of 5 in the install |
| map's base height | u32, at +0x28 | the height the map's height colours count from: 0x56a730 (the map's picture) takes (height − it) / +0x2c as the colour's index. 914 to 5,573 |
| water | u16s, into 0x8180a0 | bits 0 to 12 the water's height, 0 where there's none: 0x612f30 draws it with `Terrains\Water.tex` (or 0x615a90 with `Terrains\Lava.tex`, by the `.mis`) where it's above the ground, 0x56a730 colours the map there, and 0x4a2f70 gives it as the height to stand on where it's higher, for some of the cells' classes (0x73a894). Bits 13 to 15 aren't read, and the editor (0x6b1f60) keeps them when it drains a point; bit 13 is set at some points in the install |

0x8dc8a0, beside them, isn't in the file: a word per point, whose bits 0
to 3 0x6abbd0 makes from the four corners' kinds. 0x91c8b8 neither: each
cell's tile, which 0x6abd00 picks.

`tools/lnd.py info` names the grids' contents, `png` writes each grid
(the heights at 16 bits), and `preview` draws a level from the install
into `dump/`, as the map does (`map.png`, the tile set's colour of each
point's kind, water in blue) and with each cell's tile from its texture
(`tiles.png`). The tiles' edges meet, which checks the tile keys and the
terrain kinds.

### The tile sets (`Terrains\*.dat`)

The `.lnd` names one of these. Their entries' names in `Terrains.wd` are
language keys ending in `TileSet`, hence the name here. 0x562030 reads
one:

| field | | meaning |
| --- | --- | --- |
| magic | `0x04004454` and a string (the name), or none: the entry's value, and the entry's name | |
| byte | into 0x78b098 | 0 to 6, one per file. It picks a pair of words at 0x73a8d0, between which 0x568340 (and 0x55bf50, into the level's +0xe8) moves as the world tick's low 14 bits go round (scripts set them through 0x572a10). 0x568150, 0x568160, 0x568180 and 0x5681a0 test it against 0, 1 to 3, 5 to 7 and 7 |
| tile keys | u16s, up to 0x201 of them, ended by `0xffff` when there are fewer | tile *n*'s key. 492 in every file |
| texture | string | the name for resource 0x1103 (`%s.tex`), loaded by 0x5ce270: the matching `TerrainsEx.wd` texture, whose image *n* (64 × 64) is tile *n* |
| map colours | 8 × 4 bytes, into 0x78b074 | each terrain kind's colour on the map: 0x56a730 sums the first three bytes of the kinds of a block's points, one by one, and the fourth is 0xff. That the order is R, G, B is the data's look, not the code's |

A cell's key is its corners' kinds, 3 bits each from bit 9 down in the
order above, and 0x1000 for the first corner's bit 3 (0x562620). 0x562790
turns a key to its least form among the four turns of its corners and
the four of their mirror image, and gives the turn (bits 0 to 1) and the
mirror (bit 2). 0x562030 hashes the tiles by their keys' least forms;
0x562620 gives a cell's candidates, each with the turn and mirror to draw
it with (bits 9 to 11 beside the tile's number), and 0x6abd00 picks one of
them.

`Terrains\Tunnels.atd` is text, which 0x60d380 reads line by line
through 0x60d2f0 (blanks before and control characters after dropped,
lines starting with `//` skipped). It starts with `Tunnels` and `{` and
ends at `}`; in between, a line starting with `Tunnel` opens the block of
the kind its number gives, which `{` follows and `}` ends. In a block,
`Point` lines (an index, then five numbers: `%d,%f,%f,%f,%f,%f`) and
`Light1` and `Light2` lines (five numbers) fill the kind's 0xc0 bytes at
0x9dd1a0: point *i* at 0x18 × *i* (the first four numbers, then the fifth
scaled by 0x9dd0bc at +0x14), the lights at +0x90 and +0xa8, each a flag
that it's there and its five numbers. Points 0 to 5 that a block leaves
out are the one before's (point 0: 0, 0, 0, 1 and a constant), and the
kinds no block gives are the kind before's. Kinds are the tunnels grid's
values: 0x60d7a0 takes the kind of each point in a tunnel and, where a
neighbour has no tunnel, raises three of the corner's vertex floats to at
least each light's last three numbers (a colour, as it looks). What the
points' numbers do in the tunnels' shape isn't traced yet.
`make lnd-check` reads it as 0x60d380 does and checks every line is used.

### `.mis`

0x568b70 reads the header, the same in both versions but for the `.lnd`.
0x568e10 writes it (version 7). The level's constructor (0x55bae0) copies
it to the level's +0x44, so each field's offset there is +0x44 more.

| field | | meaning |
| --- | --- | --- |
| magic | `0x0600444d`, or none: the entry's value | |
| name | string, at +0 | empty in the install |
| `.lnd` | version 6: a string, the name for resource 0x1301 (`%s.lnd`); version 7: 16 bytes, the `.lnd`'s id | at +4 as an id either way; 0x55bf50 checks the `.lnd` against it |
| water | byte, +0x14 | 0 or 1: the water grid is water (0x612f30 draws it); 2: lava (0x615a90, with `Terrains\Lava.tex`). 0x56a730 colours the map's water by it (0x78b068), by the depth when it's 0 or 1. 66, 36 and 22 files |
| resources | u32, +0x18 | the resources' total: the level's +0x5c, what ResourcesLeftInMoney scales. In every file it is the resources grid's sum. Unless the low 4 bits of 0x55eb20's last argument are 15, 0x55eb20 scales the grid by them in fifteenths and sets +0x5c to its new sum |
| width, height | u16s, +0x1c, +0x1e | the `.lnd`'s |
| flags | u32, +0x20 | bit 0: the size and the `.lnd` are known, so 0x55bf50 checks them (it sets the bit). 1 in every file |
| players | 16 × (u32, u8, u8), from +0x24, 8 bytes apart in memory (the bytes at +0, the word at +4) | each player's slot: the bytes are its starting point's x and y from the level's left and top edges (GetStartingPointX and GetStartingPointY, 0x587b00 and 0x587b60, read them at the level's +0x68). The word's bit 0 says the point is set (those natives test it) and 0x468060 makes the player (mask `1 << n`), when the first byte isn't `0xff`, with the word's bits 2 and 3 as its race (0x46ce50's argument, GetRace's). 1 to 3 in the install. Bit 1 isn't established |

0x55eb20 reads the rest, after the `.lnd` (0x55f7d0 writes it):

| field | | meaning |
| --- | --- | --- |
| changes | u16: when it isn't zero, the `.lnd`'s grids follow again: the heights, tunnels, terrain and resources as differences added to the `.lnd`'s, the map's base height and the water as they are | 0 in every file |
| points | u16 count, then that many (u32, u32) | the level's points, which the scripts name by number: hashed at the level's +0x178 by the first word, and read by 0x562890 for PointExist, GetPointX, GetPointY and GetPointZ (0x5b5150 to 0x5b52a0). The second word's bits 0 to 7 are x and 8 to 15 y, from the level's left and top edges; bit 16 is GetPointZ's, the layer (0 the surface, 1 the tunnels, as units' positions have it); from bit 17, a word 0x562890 hands out masked with 0x8fff, which no native returns (0 in the install) |
| objects | strings, up to an empty one | |

When 0x468060 or 0x468830 runs it (the flag at 0x767b28 set), each
object is a line of text, parsed by 0x479420 and written by 0x479d50.
0x479420 tries `bridge %s %d, %d, %d, %d, %d` (0x745698), then thirteen
numbers, a name, `#` and four more names (0x745654), then nine numbers
and the same names (0x745620). A bridge is a parameters entry's name, its
position and three numbers 0x4be510 takes. For the others, by place:

| number | | meaning |
| --- | --- | --- |
| 1, 2 | x, y | from the level's left and top edges (0x479420 adds the level's +8 and +0xc) |
| 3 | layer, at most 1 | slot 13's third: 0 the surface, 1 the tunnels (0x5466c0 makes it the position's height's top bits) |
| 4 | | slot 13's fourth, a byte 0x5466c0 puts beside the position. 0, 64, 128 or 192 in the install: a direction, as it looks |
| 5 | player, 0 to 15 | the slot of the player it belongs to (0x767a6c); the line is dropped otherwise |
| 6 | hit points, 0 to 100 | percent of the object's +0x44, GetHP's (slot 48, 0x54b690) |
| 7 | 0 to 0x3fc | into the object's +0xc0 |
| 8 | electronics, 0 to 100 | percent, as 1024ths into +0xa2, GetElectronics' (slot 56, 0x410300); over the entry's +0x48, slot 355 is called |
| 9 | −1 to 2 | given to the unit's making (0x474d90) when its entry's +0x68 isn't negative |
| 10, 11 and 12, 13 | positions, −1 for none | of objects that 0x42d6a0 joins to this one when both are of the kind 0x1b (the entry's +0x7c), moved by the level's origin |

The first name is the parameters entry the object is made from, looked
up by 0x4ba660; the four after `#` too, each optionally `a@b` (two
entries), into the object's four slots when its entry leaves them free
(−1). Without the flag, the objects are binary, by cells of 4 × 4
(0x56d370), which no file in the install uses.

```
tools/lnd.py info dump/wd/Levels.wd/Levels/!111.lnd dump/wd/Terrains.wd/Terrains/TEREN1.dat
tools/lnd.py png dump/wd/Levels.wd/Levels/!111.lnd    # each grid as a grey PNG into dump/lnd/!111/
tools/lnd.py preview !111                             # map.png and tiles.png into dump/lnd/!111/
tools/mis.py info dump/wd/Levels.wd/Levels/!111.mis   # the header, the players, the counts
tools/mis.py dump dump/wd/Levels.wd/Levels/!111.mis   # JSON into dump/mis/, the object lines read
make lnd-check    # all 124 .lnd, 7 tile sets and Tunnels.atd
make mis-check    # all 124 .mis, byte for byte, each one's .lnd found with its size and resources
```

A file extracted from an archive has lost its entry's value. The tools
read it as the higher version when its first word isn't the lower
version's magic, which is what the install holds.
