# Decompiling

How our C++ is compiled and checked against the original. The loop for
decompiling a source file comes with phase 3 (docs/ROADMAP.md). For now
this is the compiler.

## The compiler

The game was built with Visual C++ 6 (Rich header, docs/LAYOUT.md): its
C++ and zlib with **12.00.9044**, the C runtime's objects with
**12.00.8047**. Ours is the release build, 12.00.8168, which differs from
9044 ("How near ours comes", below). Discs of Visual Studio 6 carry
different builds:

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

The Rich header has 183 C++ objects of product 49 and 10 C objects of
product 48, build 9044, and one MASM object of product 42, build 8803. The
public lists of these numbers call 48 and 49 "Utc12_2", C and C++, a second
branch of VC6's compiler, and 42 MASM 6.15. That fits Visual C++ 6 with
Service Pack 5 and the Processor Pack, which brought MASM 6.15. Not
verified: we have neither that compiler nor a document of Microsoft's that
names its build.

### The flags, from zlib

zlib 1.1.3 is open source and the game built it with its own compiler and
settings, so it pins the flags: `make zlib-check` (`tools/zlib_check.py`)
fetches it (sha256-pinned, into `build/zlib/`), compiles it through `vc6.sh`,
and compares every zlib function `config/lostsouls/symbols.tsv` names.

- `/O2 /Oy-`: optimised for speed, frame pointers kept. Without `/Oy-`
  no function is the same.
- `/Ob2`: any suitable function is inlined, not only those marked. The
  game has `init_block` in `_tr_init` and `inflate_blocks_reset` in
  `inflate_blocks_free`. Without it 5 matches fewer. The game's own code
  isn't built so (below).
- `/Gz`: `__stdcall` by default. zlib's internal `local` functions return
  with `ret N` in the game, so all of zlib was built this way. Without it 3
  match. The game's own code wasn't (below).
- `ZLIB_DLL` and `_WINDOWS`: zlib's exports declared `WINAPI`.
- No `/G6`: with it 7 match.

With these, **21 of zlib's 39 functions match byte for byte under
12.00.8168**, 16% of their bytes. The source is the same, so the rest is the
compiler alone: they are reported as equivalents.

### The game's own flags

**`cl /O2 /Oy-`**, with the default calling convention (`/Gd`), and no
`/GX`. The evidence:

- Calling convention: 13,569 of the game's calls clean the stack after
  them (`call; add esp, N`), so free functions are `__cdecl`. Its `ret N`
  functions are member functions (`__thiscall`). `/Gz` was zlib's own
  setting.
- Frame pointers: every game function that touches its stack has an `ebp`
  frame, 5,945 of 8,781. The others are leaf functions that never touch the
  stack (VC6 builds no frame for those even with `/Oy-`); only 4 address
  locals through `esp`.
- Exceptions: no C++ exception handling in the game's code (no
  `__CxxFrameHandler`, no throw, no RTTI). Its exception frames are SEH
  (`__try`) frames, registering `_except_handler3`.
- Optimisation: three small game functions written in C++ and compiled
  with VC6 (a reference-count release that deletes through a virtual
  destructor at 0040be20, a member setter dispatching on its argument at
  00410b70, a table lookup at 004034a0). With `/O2 /Oy-` all three match
  byte for byte. Without `/Oy-` the setter differs; with `/O1` the first
  two do. `/Ox` gives the same code here, and `/O2` is VC6's release
  default.
- Inlining: `/Ob1`, `/O2`'s own.
- No SSE, MMX or 3DNow! of the compiler's: the SSE in the game region is in
  five functions, written by hand (docs/RENDERER.md, "The SSE functions").

Per-file differences are possible (a file built with other settings), and
will show up as a file whose functions all miss the same way.

### How near ours comes

What 9044 does otherwise than 8168, found by comparing 314 functions whose
source is the same in both (a few of these are a buffer of another size, so
the source's doing after all):

- it doesn't test a value again that it has tested (86): the second null
  test before a `delete` is gone, for example, and so is a `test` after an
  instruction that set the flags (9);
- it drops loads whose result nobody uses, which 8168 keeps when they come
  from an inline function (23), and keeps more locals in registers (25);
- it orders instructions differently (56): a `push` or `lea` goes above the
  `mov` of `this` into `esi`;
- a call just before the return becomes `pop` and `jmp` (9), with the old
  `pop` and `ret` left behind it, unreached;
- it reads a byte or word where 8168 reads all 4 bytes (3), and picks other
  registers or another order of an address's (6).

So an equivalent function whose only differences are these is finished: write
that as its reason. Where the difference is anything else, it's in the source.
How often the bytes can come out the same goes by size:

| bytes | functions compared | byte for byte |
| --- | --- | --- |
| under 32 | 663 | 99% |
| 32 to 63 | 730 | 95% |
| 64 to 127 | 327 | 78% |
| 128 to 255 | 209 | 49% |
| 256 to 511 | 104 | 29% |
| 512 and more | 19 | 11% |

No flag of 8168 comes nearer. On zlib, where only the compiler differs, every
documented code generation flag, and the back end's own through `/d2`
(`noblend`, `p6gj`, `loopopt`, `Loop0` to `Loop255`, `nolock`, `bzalign`,
`ehopt`, `noehopt`, `basic`, `ide`, `vol1`, `A1`, `off`, `stkfill`,
`fastcap`, `cap`), give 21 matches or fewer, and most don't change the
code. On `src/` the documented flags and `noblend`, `p6gj`, `loopopt`,
`Loop32`, `nolock`, `bzalign`, `ehopt` and `noehopt` give as many matches as
plain `/O2 /Oy-` or fewer; `/G6` has 7 that it hasn't, `/Oa` one, but they
lose 786 and 129.

The exact compiler would let the bytes decide for the larger functions, where
now they rarely can. `tools/get_vc6.sh` takes a copy of its `VC98` as it does
the disc's.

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
  (0x589bb0 matched only with the local; 0x593860 only with `goal + 1` in
  a local, which changed the order of an address's two registers).
- **A signed compare on a pointer is an `int` loop.** VC6 turns `for (i =
  0; i < 4; i++) if (a[i] == x) ...` into a pointer walking `a`, compared
  with `jl` against the array's end; a loop over a pointer compares with
  `jb`. When the index is then moved into `eax` at a separate exit, the
  loop was an inline function returning it (0x5935a0's level lookup,
  which 0x4c8b80 and 0x5932a0 inline too). The comparer names the
  array's end by the address after it (`g_current_level` for the end of
  `g_levels[4]`), which is the same address.
- **A method is a member function** of its class, named by its address
  (`PlayerPart::FUN_004c9220`). `tools/hook.py` binds it and
  `tools/fcompare.py` places it by the address in the name.

To try variants of one function quickly, put it alone in a file with its
headers, compile it with `tools/vc6.sh /nologo /c /O2 /Oy- /W3`, and run
`tools/fcompare.py` on the object.
