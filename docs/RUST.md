# Rust?

An evaluation from December 2026 (issue #180): what a port to Rust would give, what
stands against it, and one small trial. Nothing of the game was changed for it.

**The answer: not now.** `src/` can't move as long as VC6 has to compile it. In the
code that could move, Rust would have helped with 5 of the 103 faults counted here. What finds the
same kinds in C++ is mostly there already and should run more often ("The recommendation").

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
| **Layouts, vtables**: `set_vftable`, generated tables, objects of the original's sizes | each class would be declared again for Rust, by hand or by a generator: the kind of fault we're getting rid of | ends, but it's work: 243,000 lines are written so |
| **Global state**: 665 variables in headers alone, objects that point at each other and count their holders | `unsafe` at each touch | stays. It has to be put in order first, in any language, or the Rust is C++ in other words |
| **Numbers**: the ticks rest on the x87 at 53 bits, by g++'s `-mfpmath=387` | Rust has no such switch | stays as long as replays and saves have to agree ("The numbers") |
| **Replays** as the proof | a help: they don't mind the language | stays, and is what makes any change possible |
| **SDL3, Vulkan, the hub in Go** | SDL3 and Vulkan are C interfaces, usable from Rust with others' bindings; the hub is behind `port/net/link.h` | stays as it is: nothing gained by moving |
| **Builds**: Nix, the AppImage's container, GitHub, a Mac, Windows later | each needs a Rust toolchain; crates are more to watch and to name in NOTICES.md | stays |

## The numbers

Tried beside the trial: 20 million sums `a * b + c * d` of `float`s, as in turning a point.

| | Differ from g++'s x87 |
| --- | --- |
| `f32`, as one would write it | 3,522,608; as whole numbers 57 |
| `f64` between, `f32` only where it's stored | 0; as whole numbers 0 |
| `sin` of Rust's library | 63,805 |
| the FPU's own `fsin`, by `asm!` | 0 |

So the same results are possible, but not by writing natural Rust: every expression has to
say where it rounds, as VC6 did (docs/PORT.md lists 825 places in C++ where that matters), and
the sines need `unsafe`. Another trap: a float too large for 64 bits becomes
0 in the original, and -1 by `as i64 as i32`. This is one form of expression, not a game. It's the
same question as clang's `-ffp-eval-method=double`, which hasn't been proven by a game either.

## The trial

`port/runtime/turncheck.cpp`, the check of what other machines send the turns' queue, in Rust behind a C
function, linked into a C++ test with the C++ one as it is.

- **Size**: 205 lines for 194, all safe (`#[forbid(unsafe_code)]`), and 37 for the C interface, which has the
  only `unsafe`; on the C++ side a struct of the game's state declared again (10 lines)
  and a function that fills it (12).
- **Time**: about four minutes for an agent, the test included. It's a small
  piece that touches nothing else, so that says little about `src/`.
- **The build**: `cargo` and `rustc` 1.100 (a download of Nix's, up to 1.8 GB unpacked with all they
  need), no crates, 0.15 s; 1.5 KB more code in the program. A message takes 49 ns for 41, most
  likely for the state handed over.
- **The first run found a fault in the C++**: a part of a file from a machine whose number is 16 or more
  has `is_good` read past `g_next_order_numbers` (line 168). The Rust, written after
  it line by line, panicked there. The value isn't used, so it's harmless, and whether
  a real game ever has such a number then wasn't looked into. g++'s sanitizers show it as well,
  given the same messages: our tests never gave such a number.
- **It also found one in the Rust**: a limit off by one, 3 answers of 5 million. The compiler had nothing to say about that;
  the comparison did.
- After both were mended in the Rust: 20 million messages, 5.6 million of them let through, no difference.

It was built with g++ on Linux only, and never put into the game.

## The ways

| | Effort | What could break | The proof |
| --- | --- | --- | --- |
| **Everything at once** | the whole project again: 243,000 lines, and 26,000 of the port's | all of it, and for long nothing runs that could be compared | replays, but only at the end |
| **Piece by piece behind C** | small for what takes bytes and gives an answer; large as soon as the game's objects are touched | the declarations on both sides; panics that cross into C++ | both versions over the same data, then the replays tick for tick |
| **Only new code** | small | a second language for everybody who works on `port/` | tests, as now |
| **C++, with sanitizers, linters, fuzzing** | smallest, most of it exists | nothing: the program stays the same | a fault put in on purpose is found |

If piece by piece, in this order:

1. **The network messages' checks** (`turncheck`, `ordercheck`, `setupcheck`: 670 lines). The best fit, and the
   least gain: they're written and tested. `ordercheck` asks the game's parameters, so it's
   no longer only bytes.
2. **Readers of players' and mods' files.** The most gain, as those come from anybody. But the readers are
   `src/`'s and fill the game's objects. What can go in front is a check of the file
   as a whole, as for scripts.
3. **The scripts' machine** (`eco_machine.h`, 364 lines) checks each access already, and its natives take the game's
   objects.
4. **The renderer** last: 3,000 lines, mostly calls of Vulkan's, which are `unsafe` in Rust too.

## The recommendation

**Not now, and nothing half-way either: no Rust in the build.** First the cheap things, in C++:

1. **The first step**: `make turns-check` and `make setup-check`, which run under the address
   and undefined-behaviour sanitizers and need nothing of the game, on GitHub for each pull request (they
   aren't there); a test of `turncheck.cpp` alone with states and messages by chance, as the trial's; and
   line 168 mended. Small, and taken out again as easily.
2. Then a fuzzer for each reader of outside data, beginning with what mods bring, and docs/IMPROVING.md's points 1
   and 3 (#179): each name declared once, texts of a checked length. They take away what
   Rust would prevent in `src/`.

A **small** use, a new check or reader in `port/` that takes bytes and gives an answer, becomes worth it if faults
of the first two kinds go on turning up in `port/`'s own readers in spite of that. The trial shows that it's easy;
one build option would keep the C++ one beside it until it's proven.

A **larger** one needs all of these:

- the port no longer has to match, so `src/` is free of VC6;
- whole games are the original's tick for tick with `double` between, without the x87 (worth
  having for clang and arm64 anyway);
- the global state is in order by subject, so that a piece has a border;
- somebody wants to look after two languages for the years it takes.

## Not checked

The list of faults was sorted by reading what's written about each, not by writing each in Rust; a few could stand
a row higher or lower, and faults nobody wrote down aren't in it. Not tried: Rust in a real game or replay, for Windows, a Mac
or in the AppImage's container, SDL3 or Vulkan from Rust, tools that translate C++ to
Rust, other expressions than the one above.
