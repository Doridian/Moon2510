# Rust?

*Written while `src/` still had to compile with Visual C++ 6 and to match the original's code.
That ended soon after (tag `vc6-last`): what stands here against Rust for that reason alone
no longer does, and `equivcheck` is a tool of then.*

An evaluation from December 2026 (issue #180), in two rounds: what a port to Rust would give, what stands
against it, what it would look like in this code, and three ways to go about it. Nothing of
the game was changed for it, and no Rust is in the build.

**The answer is still: not now.** What changed in the second round is why:

- **The arithmetic is no obstacle.** Each kind the simulation uses gives the same bits in Rust when it's
  written with `f64` between and whole numbers that wrap. Written naturally, it doesn't. It's about
  60 lines in 17 files.
- **Parts of `port/` could move, one at a time**, about 5,300 lines first. A harder trial, the network game's message
  queue, did exactly what the C++ does over 80 million made-up events. It found no fault in the C++ that matters, so
  it would cost work and gain little.
- **`src/` has no order to move in.** 306 files with 203,000 lines call each other in a circle, and VC6 still has to compile them.
  Good Rust needs the game's state and its objects arranged otherwise, and that can be done in C++ first,
  where every step can be compared.

| Question | Where |
| --- | --- |
| What would Rust have prevented? | "What it would have prevented" |
| Which parts could move, and how easily? | "The map" |
| Would a game still be the same to the bit? | "The arithmetic" |
| What does the game's own code look like in Rust? | "Two pieces of the game" |
| How do Rust and C++ live in one program? | "The trial" |
| What would one do first, second, third? | "Three roads" |

## What it would have prevented

Counted: the faults written down in December in the review of the code for names, the
search for faults, the linters' first run, the network game's reviews and docs/NETPLAY.md's
lists, and what docs/PORT.md tells of the first native games; the original's faults and
ours, each once, a kind of the 64-bit list as one. Not counted: differences between ours and the original
found by the checkers, which are mistakes of translation, and two that aren't settled.

| | Faults | Examples |
| --- | --- | --- |
| **Prevented**: safe Rust can't say it, or its library does it right | 28 | a sound's name in a text written past 260 bytes; values nobody set; two threads in the same text buffers; a `memset` by count for bytes; an address cut to an `int`; a function declared in two ways |
| **Contained**: still wrong, but it stops there with a message instead of reading or writing elsewhere | 20 | orders with a number past a table's end; `g_channels[-1]`; a byte read before a text |
| **No help** | 55 | orders carried out twice after a takeover; the wrong list copied; 2 MB of orders kept for good; a tick's float rounded otherwise |

- By source (prevented, contained, no help): names' review 2, 1, 19; search for faults 1, 5, 0;
  linters 8, 4, 3; the network game 3, 8, 28; the first native games and 64 bits 14, 1, 5; the trial 0, 1, 0.
- **43 of the 48 it would help with are in `src/`**, where Rust can't go yet. 14 of the 28
  prevented exist only because VC6's code was brought to another compiler and to 64 bits.
  They're mended.
- 12 of the 48 are set off by what's in a file or a message. A check in front of the old
  code stops many of those, in either language: the port has such checks.
- "Contained" is still the end of the game, unless the panic is caught where the C++ calls. For an order
  that all machines carry out, that's the end on all of them. And at least three of the
  20 are harmless reads that a panic would have made a crash.

Keeping agents in check works for the first two rows. For the third it's the replays,
`equivcheck` and tests that do it, whatever the language.

## What stands against it

| | Now | Once the port no longer has to match |
| --- | --- | --- |
| **VC6** compiles `src/`, function by function against the original: 4,932 match, 3,286 are equivalents with their proof | nothing of `src/` can be Rust without being there twice | ends |
| **The circle**: 306 of 398 files reach each other by calls | no piece of `src/` can move without a border on all sides | stays, until the code is cut by subject |
| **Global state**: 3,524 variables; 703 are used by more than one of the groups below, 59 by five or more | `unsafe` at each touch | stays. It has to be put in order first, in any language |
| **Layouts, vtables**: a unit's class has 315 virtual functions, a mark on the ground 361 slots | declared again for Rust, by hand or by a generator | ends, but it's work |
| **Numbers** | solved, see "The arithmetic" | the same |
| **Replays** as the proof | a help: they don't mind the language | stays, and is what makes any change possible |
| **SDL3, Vulkan, the hub in Go** | C interfaces, usable from Rust; the hub is behind `port/net/link.h` | nothing gained by moving |
| **Builds**: Nix, the AppImage's container, GitHub | each needs a Rust toolchain ("The trial") | stays |

## The map

Counted by a tool over clang's syntax tree of all of `src/` and `port/` (268,809 lines): who calls whom, and which variables, classes
and virtual functions each file uses. `Asked for` is how many of a group's functions others call, `asks for` how many
functions of others it calls. Each of those, each shared variable and each class would be declared a second time at the border.

### `port/`, easiest first

| Part | Lines | Asked for | Asks for | Shared variables | Others' classes | What could prove a move |
| --- | --- | --- | --- | --- | --- | --- |
| **Could move as they are** | | | | | | |
| settings | 356 | 8 | 0 | 1 | 0 | its own test |
| font, scaling | 532 | 7 | 3 | 0 | 1 | its test (`gdi`), pictures compared |
| the hub's library linked | 489 | 16 | 1 | 0 | 0 | `make hub-check`, `make net-check` |
| files, Steam | 699 | 21 | 1 | 1 | 0 | their tests |
| music, mixer | 780 | 11 | 4 | 0 | 2 | their tests |
| clock, threads, log | 676 | 29 | 3 | 1 | 5 | their tests |
| checks of messages | 667 | 5 | 10 | 8 | 15 | `make turns-check`, `setup-check`, `orders-check` |
| the scripts' machine | 630 | 5 | 3 | 1 | 9 | `make eco-c-test`, replays |
| the queue of the network game, a part of `session.cpp` | 450 | 16 | 8 | 6 | 3 | its test, and the trial's |
| **Could move, for little or for much work** | | | | | | |
| Vulkan | 1,953 | 1 | 2 | 0 | 7 | pictures compared. Its calls stay `unsafe` |
| window, events (SDL) | 1,035 | 28 | 11 | 0 | 2 | its tests. Its calls stay `unsafe` |
| minimap | 499 | 7 | 9 | 19 | 11 | none but looking |
| **The game's other half: only after `src/`** | | | | | | |
| finding and loading the game | 657 | 20 | 10 | 2 | 2 | starting it |
| menu pages | 636 | 9 | 26 | 8 | 8 | `make net-check` |
| renderer | 1,032 | 6 | 41 | 76 | 17 | `make render-check`, pictures compared |
| the C runtime, texts | 681 | 68 | 4 | 0 | 2 | everything uses it: replays |
| same version, sums of the world | 741 | 9 | 37 | 17 | 36 | `make same-check` |
| the session, 1,186 lines with its queue | 736 | 23 | 55 | 25 | 12 | `make net-check` |
| main, crash, frames, the rest | 1,670 | 44 | 57 | 82 | 14 | replays |
| what Windows did | 2,596 | 149 | 114 | 50 | 36 | `platform-check` in part |

Beside those: 689 lines of `port/include`, which only C++ needs, and 7,781 of tests and harness. The queue's numbers are the trial's own border;
the session's are for all of it.

### `src/`, least entangled first

| Group | Lines | Asked for | Asks for | Shared variables | Others' classes | Virtual functions called | Groups that use it |
| --- | --- | --- | --- | --- | --- | --- | --- |
| numbers, tables | 554 | 12 | 4 | 8 | 4 | 0 | 11 |
| network turns | 3,730 | 37 | 95 | 88 | 12 | 11 | 12 |
| weapons, shots | 5,505 | 36 | 94 | 19 | 26 | 40 | 9 |
| the computer player | 7,563 | 20 | 136 | 24 | 51 | 58 | 7 |
| what's bound to Windows | 5,321 | 21 | 190 | 86 | 34 | 10 | 11 |
| files, streams | 8,172 | 91 | 143 | 31 | 24 | 27 | 17 |
| map editor | 9,561 | 17 | 230 | 62 | 50 | 17 | 7 |
| scripts, their natives | 26,499 | 75 | 246 | 57 | 48 | 277 | 13 |
| texts, arrays, counted objects | 6,517 | 259 | 76 | 50 | 63 | 24 | 23 |
| buildings | 14,194 | 180 | 284 | 48 | 58 | 65 | 14 |
| map, regions | 15,444 | 199 | 282 | 206 | 64 | 67 | 18 |
| drawing | 21,846 | 208 | 278 | 336 | 77 | 72 | 19 |
| saved games, a game's start | 9,527 | 102 | 408 | 153 | 74 | 47 | 16 |
| units, vehicles | 35,738 | 257 | 411 | 84 | 74 | 153 | 16 |
| players, research, commands | 17,081 | 316 | 442 | 103 | 110 | 76 | 20 |
| windows, pages | 55,572 | 364 | 791 | 345 | 121 | 158 | 20 |

For all of them the proof is the same: replays tick for tick, and pictures before and after (`tools/port_replay.py --pictures`) for what's drawn. No group has a test of its own.

**There's no first file.** Only 22 files call no other file, with 2,443 lines. 306 files, 282 of them in `src/` and 24 in `port/`,
with 203,474 lines together, reach each other by calls. So "from the bottom up" isn't a way through `src/`.

## The arithmetic

Every kind of expression was written in C++, built with the port's own flags (`tools/port.py`, g++ 16.2), and in Rust (1.101) twice: as one would
write it, and as it has to be. Both ran over the same 100 million values a kind: usual sizes, or any bits, and then
a quarter of them with edges among them: zeros, the smallest and largest, infinities, NaN, 2^31, 2^63.

What the flags pin down: `-mfpmath=387` (between two stores everything has 53 bits, with the control word at 0x027f), `-ffp-contract=off` (no fused
multiply and add), `-fwrapv` (a sum too large wraps), `-msse3` (a float is cut to a whole number without being rounded first).

"Natural" is `f32` for a `float`, `as i32` for a cast, `+` for a sum. "As it must" is: `f64` between, `as f32` only
where the C++ stores it; `wrapping_add` and its like; two small functions for casts out of range.

| Kind | How often: simulation, drawing and windows, `port/` | Natural: differ, of 100 million | As it must |
| --- | --- | --- | --- |
| **`float`s, one operation, stored** | 186, 737, 62 | 0 | 0 |
| **`float`s, two or more operations** | 51, 307, 35 | | |
| `a * b + c` | | 16.6 million | 0 |
| `a + b + c` | | 19.1 million | 0 |
| `a * b + c * d` | | 24.5 million | 0 |
| a length, by `sqrt` | | 15.8 million | 0 |
| **`double`s**, also with a `float` among them | 252, 933, 16 | 0 | 0 |
| **A whole number made a `float`** | 198, 519, 92 | large ones 24.8 million, small ones 0 | 0 |
| **A `float` made a whole number** | 58, 332, 25 | | |
| `(int)(a * b)` | | 8.9 million | 0 |
| `(int)(a * b + c * d)` | | 17.1 million | 0 |
| any value, also out of range, to `int` | | 20.0 million | 0 |
| the same by `__int64`, as the original does | | 12.7 million | 0 |
| to a `WORD` | | 28.6 million | 0 |
| **A result compared** without being stored | 4, 51, 1 | 0; next to the limit 16.7 million | 0 |
| **A local `float` used on** | 209, 707, 32 | 31.3 million | 0, see below |
| **Whole numbers added, multiplied** | 7,217 with a sign in the simulation, 1,239 of them with `BYTE`s or `WORD`s | too large: panics, or wraps, by a build option | 0 |
| **`BYTE`s added** (C++ makes them `int` first) | in those | 47.8 million | 0 |
| **Division, remainder** | 649 and 97 with a sign | 0 | 0 |
| **Shifts by a variable** | 432 in the simulation | a count of 32 or more panics: 50 million | 0 |
| **A signed number compared with an unsigned** | 26, 5, 1 | doesn't compile; made alike the wrong way 35.8 million | 0 |
| **Cut to fewer bits** | 2,337 in the simulation | 0 with `as` | 0 |
| **`sin`, `cos`, `tan`, `atan2`, `log`, `pow`, `sqrt`** | 3 tables, 1 `atan2`, 12 `sqrt` | 0: on Linux both call the C library | 0 |
| **Order of evaluation** | 144 calls in the simulation | differs: g++ takes arguments right to left, Rust left to right | written one after another |

So for the question in the issue: **yes, all of it can be the same, but most `float` sums not by writing them naturally.**

- **The one kind that can't be had** without the x87: `double`s multiplied or divided whose result is too small for a normal
  `double` (below 10^-307). 16,493 of 100 million with any bits differ in the last place. Nothing in the game
  comes near that. That was judged by reading, not measured in a game.
- **The game's own forms** were tried over all their values, where that's possible: a way along an angle (16.8 million), a place
  on a vehicle (1,070 million), the root of a whole number (2,147 million), a slope's angle (268 million), a turned point,
  a time by a rate. As it must: none differs. Naturally: 6.3 million places on a vehicle, 3 million roots, 118 angles.
- **It's a small part of the code.** (The simulation: all groups of `src/` but drawing, windows and pages, the editor and what's bound to Windows.) In its files 380 of the `float` expressions are in `terrain.cpp`, for drawing.
  What can decide a tick is about 60 lines in 17 files; the rest counts in whole numbers, with angles in 256ths of a turn from
  tables.
- **The tables don't depend on the library.** None of their 768 values is close to where rounding would turn: the nearest is 319,555 of a `double`'s last
  places away. The first round's "the sines need `unsafe`" was wrong: it compared with the x87's own `fsin`, which the port doesn't use.
- **Without an x87 it's the same too.** The same sums on arm64 (emulated) gave the same results in every kind but the libraries' own `sin`, `log`
  and so on. That's good for the C++ as well: 60 lines written with `double` between would do for clang and arm64.
- **Order**: 45 of 276 places with several calls in one expression were read. All only ask for something, and none changes what another
  reads. Two random numbers in one expression occur nowhere in the simulation.
- **One more trap**: Rust's `HashMap` has another order in each run. The simulation must not go through one.

**Seen beside it**: `src/port.h` says that the port's compilers round whatever is stored in a `float`. g++ with the x87 doesn't for a local
variable: it keeps it at 53 bits (`-O1` and `-O2`). clang with `-ffp-eval-method=double` does round it. In the 60 lines that matter it makes no difference, but a
build by clang differs there from today's elsewhere.

## Two pieces of the game

Each was written twice, as a direct translation and as good Rust, and run beside the real C++ from `src/`.

| | `line_tiles` (`src/points.cpp`) | marks on the ground (`src/groundmarks.cpp`) |
| --- | --- | --- |
| What it is | the tiles under a line: numbers in, a list out | burnt earth, tracks: two classes in a chain of six, seven other classes used, random numbers, objects that make others and remove themselves |
| The C++ | 128 lines | 228 lines, 28 of them for saves, not translated |
| Direct | 98 lines, all in `unsafe` | 217 lines, all in `unsafe`. **About 70 of them declare the C++'s things again**: 36 fields, 10 of 361 slots, 8 functions, 7 variables |
| Good | 62 lines with a test, no `unsafe` | 187 lines, no `unsafe`, about 75 of them the level and its objects, which others would share |
| Checked | 8.5 million lines, 2,000 million tiles: 0 differences for both | 5,000 made-up levels, 931,000 ticks, 18.7 million things done: 0 differences for both |
| Speed, a call | C++ 800 ns, direct 607, good 602 | not measured |

What the direct one looks like. Each call of a virtual function has its type written where it's called, and nothing checks it:

```rust
slot!(made, MAKE_FROM_ENTRY, (u32) -> i32, entry as u32);
slot!(made, SET_SEEN_BY, (u16), slot!(from, PLAYERS_SEEING, () -> u16,));
*cell(&(*made).position) |= mark_bits(made);
give_up(made);                          // the reference let go by hand, as in C++
```

And the good one, for the same:

```rust
fn leave_mark(&mut self, entry: EntryId, from: &Object) {
    let made = self.new_mark(entry);
    let bits = self.bits_of(&made, from.position);
    self.put(made, from);
    *self.cell(from.position) |= bits;
}
```

**The direct one is worse than the C++.** It's as unsafe, and it knows less: three bytes forgotten among the fields put
`hit_points` two bytes too early. It compiled. Only a comparison of all offsets with the C++'s found it. Such a list has to be made by a
tool and checked in each build.

**The good one isn't a translation.** What the borrow checker refuses, tried with this code's own forms:

| As in the C++ | What the compiler says | What's needed instead |
| --- | --- | --- |
| a mark keeps a pointer to its vehicle, and the vehicle goes on moving | E0499: borrowed twice | a handle: a place in the level's list and how many had it before |
| the list walked, each asked to act on the level | E0499 | the handles copied first, then one after another looked up |
| an object that removes itself in its own tick, then is asked something | E0499 | what's needed copied before, and "it's gone" as the answer |
| a global random number | E0133: `unsafe` | a field of the level, which is handed to all that need it |
| a pointer to the current level in a global | E0277: not for several threads | the same |

So these are needed before the first of the game's objects can be good Rust: one `Level` that owns what's in 703 shared variables, handles in
place of pointers and counted references, and one kind of object with an `enum` for what now are classes with 315 virtual functions.
**That's a different design, for all objects at once,** as each points at others. The counted references also decide when an object dies, which
decides a tick; with handles that has to come out the same.

The tests around the pieces were longer than the pieces: 47 lines for the first, 265 for the second.

## The trial

First round: `port/runtime/turncheck.cpp`, the check of a message, 194 lines without a state. 20 million messages gave the same answers; the
Rust panicked at an index in the C++ that was past its table, harmless and unknown before.

Second round: **what comes from the other programs of a network game**, `port/net/session.cpp`'s queue. It has a state (who's there, who's the host, what's
waiting), a thread, a lock, limits against players that send too much, and a line of chat that's made anew so that nobody can speak as another.

| | C++ | Rust |
| --- | --- | --- |
| Lines | 450 of `session.cpp` go | 533: 297 for the queue and the texts, without `unsafe`; 236 for the C interface, with all of it. Beside that a header of 48, and 84 new lines in `session.cpp` |
| The border | | 16 functions given to the C++, 3 called back, 5 of `link.h`'s |
| The test with hostile players (`port/net/tests/session.cpp`) | passes | passes, the same assertions |
| 80 million made-up events in 200,000 sessions, all that comes out compared | | **no difference** |
| Address and undefined-behaviour sanitizers | 2 remarks: a copy of 0 bytes from a null pointer | the C++ around it has the same |
| Thread sanitizer | nothing | nothing (needs the standard library built again, 19 s) |
| A turn's message of 200 bytes | 58 ns | 49 ns |
| A message of 64 KB | 27 microseconds | 28 microseconds |
| A line of chat | 0.44 microseconds | 0.67 microseconds |
| Compiling | `session.cpp` 1.7 s | 0.6 s, a change 0.5 s, a check without a build 0.1 s; what's left of `session.cpp` 0.9 s |
| The test program, stripped | 60 KB | 436 KB: Rust's library is 375 KB, once for all parts |

- **Time**: a draft in a minute, and 5 minutes until nothing differed, for an agent. The measurements took as long again.
  A person would need longer for both.
- **Faults found in the C++: none that matters.** It had been reviewed and tested against hostile players before.
- **Faults made in the Rust or at its border: four**, all mistakes in what the program should do. The compiler saw none.
  1. The number of a file's part was noted after the part was sent, in two calls. The answer could have come between them. The C++
     held its lock over both. Neither a test nor a sanitizer showed this; it was found by reading.
  2. Ending the session forgot why it had ended, so the player wouldn't have been told. By reading.
  3. The reason could be told twice. By reading.
  4. A message two bytes too long, in the C++ around it. By the comparison.
- **A panic** is caught at the border: with a fault put in on purpose the log says so, the session is given up, and the program goes on. In the C++ the
  same fault reads past the end. That works because this part can be given up. An order of the simulation can't be.

### How it's built and debugged with the C++

- `cargo build` makes a `.a` that goes on g++'s command line like any other. `link.h`'s functions are found by the linker. No crates were used.
- A header and the Rust declarations say the same thing twice, by hand here. Tools exist that write one from the other (not tried).
- gdb shows both in one list of calls, with the lines, arguments and vectors of each language, if the Rust is a debug build. In an optimised one its functions are mostly inlined.
- The address sanitizer watched the C++ and what the Rust allocates, not the Rust's own accesses. The thread sanitizer watched both.

| Where | What it would need |
| --- | --- |
| Nix | `cargo` and `rustc` in `flake.nix` |
| GitHub | the toolchain is a step more, in `ci.yml` and `build.yml` |
| The AppImage | a toolchain in the container's image, as that has no network; crates fetched before, as Go's modules are |
| Windows | there's no build of the port yet. The library compiles for `x86_64-pc-windows-gnu` as it is. The program would be linked with six of Windows' own libraries more (`kernel32 ntdll userenv ws2_32 dbghelp synchronization`), and by MinGW's g++: with Microsoft's compiler it's another target |
| macOS, arm64 | compiles for `aarch64-apple-darwin`, `x86_64-apple-darwin` and `aarch64-unknown-linux-gnu` as it is; needs Apple's linker |
| NOTICES.md | Rust's library, and each crate |

Only the libraries were compiled for those systems. No program was linked or started there.

C functions are the same everywhere. **C++'s own names aren't**: a direct translation as above calls them by their mangled names and by the slot, and both are
others with Microsoft's compiler.

## Three roads

Sizes are lines as counted in "The map". The Rust of this round came out at 0.5 to 1.2 times the C++'s lines.

### Road 1: new parts only

What's written new in `port/` and takes bytes or plain values may be Rust.

| Step | Before it | The game after it | What could go wrong |
| --- | --- | --- | --- |
| 1. The toolchain in Nix, GitHub and the container, with an empty library linked | somebody wants it and will look after it | the same, 0 to 375 KB larger | a contributor without Rust can't build: a prebuilt library or an option is needed |
| 2. One new part. The best one: a check of the files that mods and players bring, in front of `src/`'s readers | the format is written down (docs/FORMATS.md has them) | the same for good files; bad ones are refused with a message | a good file refused: every file of the game goes through it once |
| 3. A fuzzer for it, on GitHub | step 2 | the same | |
| 4. The next new part, or none | step 2 has found or prevented something | | two languages for one part's sake |

**Size**: one module of 200 to 600 lines at a time. **Where to stop**: after each step. Taking it out again is one module.

### Road 2: `port/`, module by module

| Step | What | Lines | Before it |
| --- | --- | --- | --- |
| 1 | Road 1's step 1 | | |
| 2 | the check of messages and the session's queue: both are written and compared | 1,100 | the trials' comparisons kept as tests; `turns-check` and `setup-check` on GitHub |
| 3 | settings; files, Steam; the clock, threads and log | 1,700 | a rule for texts and paths at the border |
| 4 | music, mixer; font, scaling | 1,300 | samples and pictures compared to the bit |
| 5 | the scripts' machine | 630 | `eco-c-test` against both |
| 6 | the hub's library linked | 490 | |
| | **A good place to stop: about 5,300 lines, 9 parts** | | |
| 7 | the window, Vulkan, the minimap | 3,500 | others' bindings for SDL and Vulkan, or our own; a decision, as most of it stays `unsafe` |
| 8 | the rest, 8,700 lines | | only after `src/`: it's the game's other half, and gives it functions of Windows' and the C runtime |

For each module: the Rust beside the C++, a build option for which one is used, the same test over both, the same made-up data
through both and all that comes out compared, then the replays, `turns-check` and a network game. The C++ goes a release later, not at once.

- **The game stays playable and comparable** after each, as the simulation isn't touched. Steps 2 and 5 are the ones that reach it.
- **What could go wrong**: what the trial showed. A lock held over two things in C++ and over one in Rust; a state that something else
  still asks for after the end; the two declarations of the border drifting apart; panics that cross it.
- **What it gives**: of the 48 faults that Rust would help with, 5 were in `port/`.

### Road 3: everything, `src/` too

Nearly all of its first half is work in C++.

| Step | What | Size | Before it |
| --- | --- | --- | --- |
| 1 | VC6 let go: the port no longer has to match function by function | a decision | the decompilation is done; replays of whole games of every kind, as they're the only proof from then on |
| 2 | The arithmetic without the x87, in C++ | about 60 lines | replays to the end by clang or on arm64 |
| 3 | The global state in structs by subject, handed over instead of reached for (docs/IMPROVING.md, "Global state by subject") | 703 shared variables, all 332 files | 1 |
| 4 | Handles in place of pointers and counted references among the game's objects | some 95,500 lines: units, buildings, weapons, the map, players, the computer player | 3; when an object dies has to stay the same to the tick |
| 5 | The simulation apart from drawing and windows, with a narrow border | about 150,500 lines on one side, 92,300 on the other | 3 |
| | **A good place to stop: what's better by then is better in C++ too** | | |
| 6 | Road 2's steps 1 to 6 | 5,300 lines | |
| 7 | What's at the edge: numbers and tables, readers of files, texts and arrays | 15,200 lines | 3 |
| 8 | The simulation, **in one piece**, beside the C++, both fed the same orders and their states compared after each tick | about 135,000 lines | 2 to 5, 7 |
| 9 | Drawing, windows, pages, the editor, or never | 92,300 lines | 8 |

- **Why step 8 is one piece**: 306 files in a circle. Cut anywhere, the border needs the objects of both sides, in the C++'s layout, and that's the
  direct translation, which is worse than what's there.
- **The game stays playable** through steps 1 to 7, and stays the C++'s until step 8 agrees in all replays. **Comparable** needs a sum of the
  whole state after each tick, in both. `port/runtime/worldsum.cpp` makes such a sum of what all machines have alike; whether anything is missing in it for this wasn't looked into.
- **What could go wrong**: step 8 taking years while the C++ goes on changing, with every change made twice; the order in which objects tick or die; saves, which hold the
  old layouts; and nobody left who knows why something is as it is.
- **What it gives**: 43 of the 48 faults. 14 of the 28 prevented came from leaving VC6 and 32 bits, and are mended.
- **Where to stop**: after 2, 3, 4, 5, 6 or 7. Not in the middle of 8.

## The recommendation

**Not now, and nothing half-way either: no Rust in the build.** The arithmetic was the open question, and it's answered well. But
it was never what decides it. What does:

- In `port/`, where Rust could go, there's little for it to prevent: the queue had no fault that Rust would have prevented, and all four that
  were made on the way were of the kind it doesn't see.
- In `src/`, where the faults are, the work is to put the state in order, and that's C++ work.

What to do instead, cheapest first:

1. **The trial's comparison as a test of the C++**: made-up events by chance for the session's queue, with what must hold after each. And
   `make turns-check` and `make setup-check` on GitHub for each pull request: they need nothing of the game, and still aren't there.
2. **A fuzzer for each reader of outside data**, beginning with what mods bring.
3. **The 60 lines of arithmetic** with `double` said in the source. It frees the port of the x87, for clang and arm64.
4. **The global state by subject**, docs/IMPROVING.md. It's the first half of road 3, and worth it if the second never comes.

If somebody wants to begin with Rust all the same: road 1, with the check of files that mods bring.

**What would change the answer:**

| If | Then |
| --- | --- |
| faults that Rust prevents keep turning up in `port/`'s own readers, in spite of 1 and 2 | road 1 |
| somebody who prefers Rust wants to look after `port/` for years | road 2, to its stopping place |
| players bring many files of their own, or strangers play on open servers | road 1 at once, for those readers |
| VC6 is let go, and road 3's steps 2 to 5 are done | the question is worth asking again for the simulation |
| nobody wants two languages in one program | never, and nothing is lost |

## Not checked

- **No game and no replay ran with Rust in it.** The pieces ran beside the C++ in programs of their own. The trial's queue wasn't in a network game between two machines.
- **Whole numbers that overflow** weren't counted in a running game. How many of the 7,217 places ever do isn't known; written to wrap, it doesn't matter.
- The order of evaluation: 45 of 276 places were read.
- That no `double` in the game gets as small as 10^-307 is by reading.
- Nothing ran on Windows or on a Mac, and arm64 was emulated. The AppImage's container wasn't tried.
- Clang's way (`-ffp-eval-method=double`) still hasn't played a game to its end.
- The marks' saves, their speed, and what "good" Rust does to the order in which all objects tick: the made-up levels had marks and simple objects only.
- The counts by the tool: six files of `src/` that the port leaves out were read only in part. Calls through tables of functions aren't seen, so the borders are rather larger than counted.
- Not tried: SDL3 and Vulkan from Rust, crates, tools that write the border's declarations or translate C++.
- The faults were sorted by reading what's written about each, not by writing each in Rust. Faults nobody wrote down aren't in the list.
- All times are an agent's, on small pieces that touch little. They say nothing about `src/`.
