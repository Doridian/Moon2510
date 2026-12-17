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

When a path is already in the index, 0x6f8570 compares the two archives'
stamps as 64-bit numbers, and the two entries' ids, to decide which entry
stays. The exact rule waits for the function's decompilation. Read as a
Windows `FILETIME`, every archive's stamp falls between September 1999
and August 2000, but nothing in the reader treats it as a time.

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

### Using `tools/wd.py`

```
tools/wd.py list orig/WDFiles/Parameters.wd    # the header and the directory
make wd-extract                                # every archive into dump/wd/<archive>/, with dump/wd/<archive>.json
tools/wd.py build dump/wd/Scripts.wd.json -o build/Scripts.wd   # an archive again, from that tree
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
| version | 1, the only one the reader takes | |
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

An x86-64 port can't call into this code as it is. The subset is small
enough to translate each script to C once, from the player's own files,
or to interpret. Either way the native calls go through the same index
table (docs/ROADMAP.md, phase 4).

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

A group (`Class_00730f78`, 0x47af00) is two words, then a count of
entries and the entries. An entry (`Class_00738318`, 0x550230) describes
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

Once loaded, the database is the global at 0x767ac0 (`Class_00732cd4`,
loaded by 0x4b9d40 through its slot 1, 0x4ba160): its groups are an array
at +4, each with its entries at +0x10, 0x1c bytes apart. An entry keeps
its name at +4, its words at +0xc, its kinds at +0x14 and its values at
+0x18 (0x550230). A map object names its entry by a word at +0xc, the
group's index in the high half and the entry's in the low, and keeps a
pointer to the entry's values at +0x10 (0x4768f0). So the code reads a
unit's parameters as values by their index: `GetNumberOfUnits_460` reads
the 38th, bits 3 to 5 of which sort the units into four kinds.

An item (`Class_00735bb0`, 0x531910) has fixed fields: six words, two
strings, a word, a string, a word, then a count and that many words (none
to two in the install). Their meanings aren't established either.

```
tools/par.py info dump/wd/Parameters.wd/Parameters/EARTH2150.par   # counts, the groups' pairs
tools/par.py dump dump/wd/Parameters.wd/Parameters/EARTH2150.par   # JSON into dump/par/
make par-check                                                     # both, byte for byte
```

## The language table (`.lan`)

One file, in `Language.wd`. 0x6ee0e0 reads it, and puts each pair in the
game's table of strings by key, the same table 0x6eda90 looks strings up
in. `tools/lan.py` parses it and dumps the pairs as JSON. `make
lan-check` parses it and writes it back byte for byte.

| field | | |
| --- | --- | --- |
| magic | `LAN\0` (`0x004E414C`) | anything else and 0x6ee0e0 gives up |
| version | 1, the only one 0x6ee0e0 reads | |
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
describes their nodes. `make msh-check` parses all of them and writes each
back byte for byte.

Every mesh starts with the header 0x5efb40 reads: `MESH`
(`0x4853454D`), version 1 (0x5efb40 refuses anything else), four words,
then blocks of 0x30, 0xc0, 0x70, 0x20, 0x10, 0x10, 0x20, 0x188 and 8
bytes. That's 872 bytes. The object has four bytes between the second 0x10
block and the next one that the file doesn't fill. The header's first word
says which class reads the rest:

- **0, geometry** (983 files; 0x6080a0, then 0x607910): a word, then a
  chain of nodes. A node:

  | field | | |
  | --- | --- | --- |
  | vertices | a u32, the count | |
  | blocks | a u32 count, then that many 0xa0-byte blocks | four vertices each, ten fields of four floats; the reader scales the seventh and eighth fields by `DAT_009dd0c0` |
  | word | a u32 (+0x28) | |
  | texture | a string, the name 0x5ece90 is given | |
  | arrays | four: each a u32 count, then elements of 8, 12, 12 and 64 bytes | |
  | word, 12 bytes, a byte | +0x80, +0x84, +0x90 | |
  | more | a u32: if it isn't zero, another node follows | |

- **1, tree** (196 files; 0x5c9470, `Class_0073acf0`): 0x9c bytes of
  fixed fields, two strings (the second given to 0x5ece90), then a count
  and that many child meshes. Each child is a whole mesh with its own
  header, read by the same function (the child class's slot 4).

A string here is a u32 length, then that many bytes. What the header's
blocks and the arrays hold isn't established beyond their sizes.

```
tools/msh.py info dump/wd/Meshes.wd/meshes/disable.msh   # the kind and the nodes
make msh-check                                           # all of them, byte for byte
```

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
rest. 0x55c8c0 writes it all. 0x55d5b0 and 0x55e070 read it again, from
the id the level keeps at +0x48.

| field | | |
| --- | --- | --- |
| magic | `0x0300444c`, or none: the entry's value | |
| width, height | u32s | 1 to 256 and multiples of 16, or 0x55bf50 refuses them. 0x468060 wants the `.mis` header's |
| border | u32, at +0x30 | at least 0, and less than half the width and half the height (0x55bf50). 16 in all but one file |
| name | string, into +0x18 | a key of the language table in every file (`translate...`) |
| tile set | version 3: a string, the name for resource 0x1104 (`%s.dat`); version 4: 16 bytes, the tile set's id in the index | 0x55bf50 loads it with 0x562030 |
| grid a | width × height u16s, row by row | into 0x99c8b8 (rows of 256), copied to 0x95c8b8 |
| grid b | width × height bytes | into 0x7b00a0. 0x55bf50 fills 0x97c8b8 with `0x0a00` beside it |
| grid c | width × height bytes | into 0x8780a0 |
| grid d | width × height bytes | into 0x9bc8b8 |
| word | u32, at +0x28 | |
| grid e | width × height u16s | into 0x8180a0, two bytes at a time |

What the grids hold isn't established by the code yet. Seen in the files,
grid a is a smooth field (768 to 6,719), like a height map, and grid c
varies from one cell to the next (0 to 159). The word ranges from 914 to
5,573.

### The tile sets (`Terrains\*.dat`)

The `.lnd` names one of these. Their entries' names in `Terrains.wd` are
language keys ending in `TileSet`, hence the name here. 0x562030 reads
one:

| field | | |
| --- | --- | --- |
| magic | `0x04004454` and a string (the name), or none: the entry's value, and the entry's name | |
| byte | into 0x78b098 | 0 to 6, one per file. 0x55bf50 picks a pair of words from 0x73a8d0 by it, 0x5602e0 keeps it |
| entries | u16s, up to 0x201 of them, ended by `0xffff` when there are fewer | 0x562030 hashes each by its value, with its index. 492 in every file |
| texture | string | the name for resource 0x1103 (`%s.tex`), loaded by 0x5ce270: the matching `TerrainsEx.wd` texture |
| 32 bytes | into 0x78b074 | |

`Terrains\Tunnels.atd` is text, which 0x60d380 parses by its keywords
(`Tunnels`, `Tunnel`, `Point`, `Light1`, `Light2`); it has no tool yet.

### `.mis`

0x568b70 reads the header, the same in both versions but for the `.lnd`.
0x568e10 writes it (version 7).

| field | | |
| --- | --- | --- |
| magic | `0x0600444d`, or none: the entry's value | |
| name | string, at +0 | empty in the install |
| `.lnd` | version 6: a string, the name for resource 0x1301 (`%s.lnd`); version 7: 16 bytes, the `.lnd`'s id | at +4 as an id either way |
| byte | +0x14 | 0, 1 or 2 |
| word | u32, +0x18 | |
| width, height | u16s, +0x1c, +0x1e | the `.lnd`'s |
| word | u32, +0x20 | 1 in every file |
| slots | 16 × (u32, u8, u8), from +0x24, 8 bytes apart in memory | 0x468060 makes a player of slot *n* (mask `1 << n`) when its word has bit 0 and its first byte isn't `0xff`, with the word's bits 2 and 3 as an argument |

0x55eb20 reads the rest, after the `.lnd` (0x55f7d0 writes it):

| field | | |
| --- | --- | --- |
| changes | u16: when it isn't zero, the `.lnd`'s grids follow again: grids a to d as differences added to the `.lnd`'s, the word and grid e as they are | 0 in every file |
| pairs | u16 count, then that many (u32, u32) | into a hash at +0x178 by the first word |
| objects | strings, up to an empty one | |

When 0x468060 or 0x468830 runs it (the flag at 0x767b28 set), each
object is a line of text, parsed by 0x479420 and written by 0x479d50.
0x479420 tries `bridge %s %d, %d, %d, %d, %d` (0x745698), then thirteen
numbers, a name, `#` and four more names (0x745654), then nine numbers
and the same names (0x745620). The first two numbers are a position,
which it moves by the level's origin, as it does the tenth and
eleventh, and the twelfth and thirteenth. The fifth must be 0 to 15, a
player's slot (0x767a6c). The sixth is clamped to 0 to 100, and scales
the object's +0x44 in percent. The fourth goes to the object's slot
0x34 with the position. Others are clamped to fixed ranges. The
first name is a parameters entry's, looked up by 0x4ba660, and the four
after `#` too, each optionally `a@b`. What else the numbers mean isn't
established. Without the flag, the objects are binary, by cells of 4 ×
4 (0x56d370), which no file in the install uses.

```
tools/lnd.py info dump/wd/Levels.wd/Levels/!111.lnd dump/wd/Terrains.wd/Terrains/TEREN1.dat
tools/lnd.py png dump/wd/Levels.wd/Levels/!111.lnd    # each grid as a grey PNG into dump/lnd/!111/
tools/mis.py info dump/wd/Levels.wd/Levels/!111.mis   # the header and the counts
tools/mis.py dump dump/wd/Levels.wd/Levels/!111.mis   # JSON into dump/mis/
make lnd-check    # all 124 .lnd and 7 tile sets, byte for byte, each .lnd's tile set found
make mis-check    # all 124 .mis, byte for byte, each one's .lnd found with its size
```

A file extracted from an archive has lost its entry's value. The tools
read it as the higher version when its first word isn't the lower
version's magic, which is what the install holds.
