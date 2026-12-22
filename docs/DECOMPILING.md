# Decompiling

How our C++ is compiled and checked against the original. The loop for
decompiling a source file comes with phase 3 (docs/ROADMAP.md). For now
this is the compiler.

## The compiler

The game was built with Visual C++ 6 (Rich header, docs/LAYOUT.md): its
C++ and zlib with **12.00.8447**, the C runtime's objects with
**12.00.8168**. Discs of Visual Studio 6 carry different builds:

| disc | `VC98/BIN/CL.EXE` |
| --- | --- |
| Visual C++ 6.0 (the standalone product's disc) | 12.00.8168, the release build: use this |
| Visual Studio 6.0 Enterprise, disc 1 | 12.00.8141, an earlier build |

`tools/get_vc6.sh DISC.iso` (or a mounted disc's directory) copies `VC98`
and the DLLs it loads to `$VC6_DIR` (default
`~/.local/share/moon2510/vc6`), outside the repository: it's Microsoft's
and is never committed. It needs `7z` or `bsdtar` for an ISO. Then
`tools/vc6.sh` runs `cl` (or `vc6.sh link ...`) under Wine, in its own
32-bit prefix under `$VC6_DIR`, headless.

12.00.8447 is a later build, from one of the Visual Studio 6 service
packs. We don't need it for the first game: nothing we have shows it
compiling anything differently from 8168. All 39 of zlib's functions
(below) and over 4,700 of the game's come out byte for byte. So where a
function of ours has the same operations in other registers, look for
another way to write it before putting it down to the compiler.

Lost Souls was compiled with 12.00.9044, which does differ, and which no
flag of 8168 stands in for: docs/LOSTSOULS.md, "The compiler".

### The flags, from zlib

zlib 1.1.3 is open source and the game built it with its own compiler and
settings, so it pins the flags: `make zlib-check` (`tools/zlib_check.py`)
fetches it (sha256-pinned, into `build/zlib/`), compiles it through
`vc6.sh`, and compares every zlib function `config/symbols.tsv` names.

- `/O2 /Oy-`: optimised for speed, frame pointers kept. Without `/Oy-`
  no function is the same.
- `/Ob2`: any suitable function is inlined, not only those marked. The
  game has `init_block` in `_tr_init` and `inflate_blocks_reset` in
  `inflate_blocks_free`. Without it 14 of the 39 functions differ (until
  December 2026 we took those 14 for 8447's doing). The game's own code
  isn't built so (below).
- `/Gz`: `__stdcall` by default. zlib's internal `local` functions return
  with `ret N` in the game, so all of zlib was built this way. The game's
  own code wasn't (below).
- `ZLIB_DLL` and `_WINDOWS`: zlib's exports declared `WINAPI`.
- No `/G6`: with it 7 of the 39 match. `/G3`, `/G4`, `/G5` and `/GB` all
  give the same code.

With these, **all 39 of zlib's functions match byte for byte under
12.00.8168**.

### The game's own flags

**`cl /O2 /Oy-`**, with the default calling convention (`/Gd`), and no
`/GX`. The evidence:

- Calling convention: about 12,000 of the game's call sites clean the
  stack after the call (`call; add esp, N`), so free functions are
  `__cdecl`. Its `ret N` functions are member functions (`__thiscall`).
  `/Gz` was zlib's own setting.
- Frame pointers: every game function that touches its stack has an `ebp`
  frame. The ~2,200 without one are leaf functions that never touch the
  stack (VC6 builds no frame for those even with `/Oy-`); only 2 address
  locals through `esp`.
- Exceptions: no C++ exception handling (no `__CxxFrameHandler`, no
  throw, no RTTI). The 32 exception frames are SEH (`__try`) frames, all
  registering `_except_handler3`.
- Optimisation: three small game functions written in C++ and compiled
  with VC6 (a reference-count release that deletes through a virtual
  destructor at 0040bb50, a member setter dispatching on its argument at
  00410bf0, a table lookup at 00403080). With `/O2 /Oy-`, the first two
  match byte for byte. Without `/Oy-` the setter differs; with `/O1`
  both do. `/Ox` gives the same code here, and `/O2` is VC6's release
  default. The table lookup has the same instructions with registers and
  blocks swapped, which comes from how the C++ is written, not from the
  flags.

- Inlining: `/Ob1`, `/O2`'s own. With `/Ob2` 314 of our matches are
  lost and none is gained.
- Each other flag was tried on all of `src/` (the 4,716 functions with
  the original's bytes): `/Os`, `/Oa`, `/Ow`, `/Oi-`, `/Op`, `/GX` and
  `/G6` lose from 63 to 4,017 matches. Five functions match only with one
  of them (0x0042f870 without `/Oy-`, 0x0050c830 with `/Os`, 0x00553f00,
  0x005546e0 and 0x00556310 with `/G6`), but what's around them doesn't,
  so it's their source that isn't right yet.

Per-file differences are possible (a file built with other settings), and
will show up as a file whose functions all miss the same way.

## The comparer

`tools/fcompare.py` (docs/ANALYSIS.md, "The comparer") reads VC6's COFF
objects as they are:

- static functions start functions too: VC6 doesn't mark them as functions
  in the symbol table;
- a function ends where its switch jump tables begin (VC6 puts them after
  the function's code, as runs of absolute relocations), and the padding
  before them (`mov edi, edi`, `lea` no-ops, `int3`, `nop`) isn't part of
  it;
- calls to a static function in the same object have no relocation and are
  named from the object's symbol table;
- the compiler's anonymous symbols (`$L` jump tables, `??_C@` string
  literals) pair with addresses the original hasn't named yet. A named
  function on our side that pairs with an unnamed one in the original is a
  name to add (`-v` lists them), with the match as its evidence.

## Matching

What has made VC6's output match so far (`src/`, docs/HOOK.md):

- **The calling convention is in the `ret`.** A free function ending in
  `ret N` is `__stdcall` (the script natives and their error reports), a
  member function's is `__thiscall`. Everything else is `__cdecl`.
- **Blocks come out in the source's order.** `if (p) { ...; return x; }
  report(); return 0;` and `if (!p) { report(); return 0; } ...` compile
  to the same instructions with the blocks swapped. Write the `if` the way
  the original lays its blocks out: what falls through comes first.
- **A conditional whose result is tested again** (`x = !set ? -1 :
  point.x; if (x >= 0) x += left;`) gives a jump-threaded `-1` path and a
  test VC6 can't drop, where two `return`s wouldn't.
- **Locals change register allocation.** The same expression with an
  index read once into a local (`int n = player->field_1c;`) or read
  twice from the object can compile with different registers; try both
  (0x587b60 matched only with the local; 0x5909c0 only with `goal + 1` in
  a local, which changed the order of an address's two registers).
- **A whole-word load before a byte store is an `int` in between.**
  0x586af0 loads a player's number (`int`) as a word and stores its low
  byte; `(BYTE)player->field_1c` loads only the byte. It matched with the
  number read through an inline function returning `int`.
- **A signed compare on a pointer is an `int` loop.** VC6 turns `for (i =
  0; i < 4; i++) if (a[i] == x) ...` into a pointer walking `a`, compared
  with `jl` against the array's end; a loop over a pointer compares with
  `jb`. When the index is then moved into `eax` at a separate exit, the
  loop was an inline function returning it (0x5906f0's level lookup,
  which 0x4c8270 and 0x5903d0 inline too). The comparer names the
  array's end by the address after it (`DAT_00767abc` for the end of
  `DAT_00767aac[4]`), which is the same address.
- **A method is a member function** of its class, named by its address
  (`Class_00733b90::FUN_004c9220`). `tools/hook.py` binds it and
  `tools/fcompare.py` places it by the address in the name.

To try variants of one function quickly, put it alone in a file with its
headers, compile it with `tools/vc6.sh /nologo /c /O2 /Oy- /W3`, and run
`tools/fcompare.py` on the object.
