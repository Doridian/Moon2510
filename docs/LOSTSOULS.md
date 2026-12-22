# Lost Souls

The main target since 22 December 2026. `MOON_GAME=lostsouls` before `make`
or a tool chooses it (tools/game.py); without it they work on the first
game, Escape from the Blue Planet, the baseline.

```
MOON_GAME=lostsouls make import     # orig-lostsouls/ from Steam app 259300, checked against lostsouls.sha1
MOON_GAME=lostsouls make analyze    # ghidra-lostsouls/, then build/lostsouls/map/
```

Its names, regions and classes are in `config/lostsouls/`.

## The two executables

| | Escape from the Blue Planet | Lost Souls |
|---|---|---|
| executable | `Earth2150.exe` 2.8.7.1 | `LostSouls.exe` 2.1.0.1 |
| linked | 26 July 2000 | 29 June 2004 |
| game region | 8,407 functions, 3,061,741 bytes | 8,781 functions, 3,159,351 bytes |
| C++ compiler (Rich header) | 12.00.8447 | 9044 (183 objects of product 49, 10 of product 48) |

They're one source tree, years apart. A first pairing by the shape of the
instructions (their mnemonics and kinds of operands) pairs 49% of the first
game's functions, 71% by size, and 98% of neighbouring pairs are in the
same order in both. Of the first game's functions of 32 bytes or more, 30%
are in Lost Souls byte for byte, addresses aside: a field added to a class
changes every function that reads beyond it.

The Moon Project's executable has the same version, sections of the same
size, and the same day's date.
