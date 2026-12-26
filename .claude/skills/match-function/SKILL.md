---
name: match-function
description: How a function of Earth 2150 Lost Souls is decompiled or rewritten in Moon2510 so that it matches the original or is proven equivalent. Use when writing or changing the code of a function in src/ that has a row in config/lostsouls/hooks.tsv, or when a function doesn't match.
---

# Match a function

The rules are CLAUDE.md's, the details docs/DECOMPILING.md's and docs/HOOK.md's. The order that works:

1. **Read before writing**: the function's row in `config/lostsouls/hooks.tsv` with its note, its callers, the class it belongs to. Types and fields exist mostly; look for them before making new ones.
2. Write what the code means, in the natural form. Then `make compare OBJ=x.obj V=1`.
3. Where it differs, the usual reasons: a value of its own for each thing, a declaration's place, signedness, `x = a + x`, an inlined helper. Not: random variants until fewer lines differ.
4. A form only the compiler needs is marked `/* fake: why */`, after the natural one was tried.
5. Doesn't match: `make equivcheck FN=NAME` says `agrees`, `make tellcheck` lists nothing unexplained, and the blocks no run reached are read against the original. The row says `equiv`, why, and what isn't clean.
6. Then the replays (skill `prove-change`): it counts once it's been played.

Nothing of the original goes into the repository: no listing, no decompiler's output, no text of the game.
