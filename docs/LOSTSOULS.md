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

## The files

`orig-lostsouls/` has 17 archives in `WDFiles/` and files on their own in
`Interface/` and `Language/`. The format tools take both. Each check runs on
either game; Lost Souls' output goes to `build/lostsouls/` and
`dump/lostsouls/`. Every file below is read whole and written back byte for
byte:

| check | Escape from the Blue Planet | Lost Souls |
| --- | --- | --- |
| `wd-check` | 21 archives | 17 |
| `tex-check` | 581 textures, 5,655 images | 619, 6,090 |
| `wpk-check` | 566 sound packs | 289 |
| `msh-check` | 1,179 meshes | 1,155 |
| `lnd-check` | 124 levels, 7 tile sets | 149, 8 |
| `mis-check` | 124 missions, 59,307 object lines | 149, 365,060 |
| `par-check` | 2 files | 4 |
| `lan-check` | 1 file, 3,309 pairs | 5, 3,861 |
| `eco-check` | 279 scripts | 190 |
| `eco-c-test` | 279 scripts, 84.9% of their blocks run | 190, 79.0% |

These count every copy. Where several files hold a name, `wd.loaded` gives
the one the game uses: 119 of the 190 scripts, 83 of the 149 levels.

### Which copy wins

The rule is the first game's (docs/FORMATS.md, "Which copy wins"): one index
of names over every file and every archive's members, in which the strictly
newer stamp wins, an equal one keeps the first, and a losing copy with
another id stays reachable by it. There's no list of archives and no order
among them: an update's number and an `Ex` in a name decide nothing. The
code: the index 0x70e3d0, the search 0x70f960 and 0x70fbb0, the reader of a
file or an archive 0x70ff60 (its comparisons at 0x7125fb and 0x710d86), the
lookup 0x70f120.

An archive's stamp is in its directory, and a loose file's is its last-write
time, usually the day it was installed, so in practice loose files win. In the Steam install 217 names are held more than once, and the
copies that win are in `update002.wd` (160), `Update21.wd` (33) and
`Interface/` (24). 55 of the losing copies stay reachable by their ids and
193 are dropped. The `Ex` archives hold names of their own.

The registry key is `Software\Reality Pump\LostSouls\BaseGame`, with the
first game's values.

### What changed in the formats

The archives, textures, sound packs, meshes, levels, tile sets and missions
didn't change: Lost Souls' readers take the same fields. The others:

- **`.lan`**: version 2 has its texts in UTF-16, each length counting
  characters (0x705b30, 0x716a40); the keys are as before. The reader
  refuses no version: any other is read as version 1 and its texts converted
  by `MultiByteToWideChar` (0x717dd0). `Language21eng.lan` is version 1, the
  other four 2. 0x705e60 loads every `Language\*.lan` of the index into one
  table, sorted by name without case, and a later file's text replaces an
  earlier's.
- **`.eco`** is `.ecoMP`, version 2. Only the version differs (0x6e6a20 reads
  it, 0x6e6810 writes it). A script calls natives by their index, and the
  indices moved, so neither game's scripts fit the other.
- **`.par`**: the same layout. The schema (registered at 0x4bbc70-0x4bd9e0)
  differs in one kind, 0x202, of 48 words instead of 44. The reader
  (0x4bae60) stops at the last record, and two of the four files have a zero
  byte after it. In `Update21.wd`'s, two entries each name an entry twice
  that no file has. The game's check finds that, but its caller 0x4baa50
  doesn't look at the answer, and the entries' ids stay -1. `par-check` counts
  them and passes.
- `Terrains\Terrains.dat` isn't a tile set but a list of names in text, which
  the executable never names. `lnd-check` leaves it out.

## The scripts

### The natives

Lost Souls registers 1,346 natives (0x6e8190), 1,188 distinct functions; the
first game 1,240 and 1,099. They were paired by the names their errors
report, their types, their code and their order:

- **The same**: 1,239 of the first game's registrations. Every name reported
  there is reported here.
- **Gone**: one, a second registration of `SetConsoleText`, which is still
  registered once.
- **New**: 107 registrations of 90 functions. Those that report a name:

| about | new names |
| --- | --- |
| recorded commands | `BeginRecord`, `EndRecord`, `BeginQuickRecord`, `EndQuickRecord`, `ExecuteRecord`, `RepeatRecordExecution` |
| transporters | `CommandTransporterGetUnit`, `CommandTransporterPutUnit`, `CommandTransporterPutUnitToPoint`, `CommandTransporterDropUnit`, `CommandTransporterDropUnitToPoint`, `CommandTransporterSetAutoGetUnit`, `CommandTransporterSetAutoPutUnit` |
| commands allowed | `EnableCommand`, `IsCommandEnabled`, `IsCommandDisabled` |
| recycling | `GetBuildingTypeRecyclePercent`, `SetBuildingTypeRecyclePercent`, `GetDefaultUnitsRecyclePercent`, `SetDefaultUnitsRecyclePercent`, `GetObjectRecyclePercent`, `SetObjectRecyclePercent` |
| buildings | `BuildingTurnOnOff`, `BuildingSuperAttack`, `BuildingAutodestruction`, `SoldBuilding` |
| weather buildings | `BuildingCreateRain`, `BuildingCreateSnow`, `BuildingCreateRainStorm`, `BuildingCreateMeteorRain`, `BuildingCreateWind`, `BuildingRemoveCloud` |
| the rest | `AddUnitToSpecialTab`, `GetSideColor`, `SetSideColor`, `GetTerrainType`, `EnableUnitSounds`, `EnableBuildingSounds`, and second forms of `GetScriptUnit` (#549) and `ShowArea` (#1096) |

`SelectUnit` reports its name only here; the first game has the function
(0x5b55a0). The scripts call 48 of the 107, and none that the first
game's scripts call is gone. #309 to #328 belong to a new kind of object.
#356 (0x4c6980) takes 12 bytes of arguments off the stack where its
registration pushes 8; no script calls it.

### Slots and events

- **Campaign**: 20 events instead of 19. Event 2 is new: event 1's arguments
  again, once the ended mission is gone (0x5734f7). The old events 2 to 18
  are 3 to 19.
- **Unit**: 139 slots instead of 125, for the command types up to 0x8a
  (0x5364a0, the table 0x4579e0 fills). Types 5 to 17 are the same and 18 to
  21 new; the old 18 to 42 are 22 to 46; 47 to 54 are new, the transporter's
  commands among them; the old 43 and up are 12 higher.
- Missions and game types, and the AI players, have the same ones.
