# The recorded games

The game played again and again by itself, the same each time, and what comes of
it written down tick by tick: that's how a change shows that nothing plays
differently. The port's games are held beside traces that the original wrote.

```
make port-replay                       # all the games by the port, against the original's traces
make port-replay GAME=skirmish,lc      # some of them
make port-replay FAST=1                # a first answer, in a minute or two: see below
tools/trace.py diff A B                # where two traces differ, and in what
```

They're played side by side, eight at a time (`J=N`), each when it's its turn
(docs/PORT.md, "One queue"), in a run of its own. Two runs of the same game at a
time need a name each: `E2150_RUN=NAME`, which their directories and traces get.

The program is `tools/port.py link --harness`: the port with `port/harness/` in
it, whose `play/` gives the orders and the input and writes the trace. How it's
driven and what it has found is in docs/PORT.md, "The replay".

## Fast, and what counts

**What counts before a merge is the run without `FAST=1`.** It goes through the
menus with the mouse and the keys, and draws as a player's game does. `FAST=1` (`tools/port_replay.py --fast`) is for a first answer while you work.
Both compare the same ticks with the same trace, as strictly. What only the run that
counts has:

- the menus' pages used as a player does, but in `goals` and `mouse`, which are
  started with the mouse either way: the campaign's page of the Eurasian Dynasty
  and a briefing closed by a key are in no other;
- all the frames of the games without input (`skirmish`, `save`, `lc`, `savelc`,
  `tutorial`, `weather`), and what is drawn between two ticks where there's time: where drawing disturbs the game, or
  finds something else under the mouse, the fast run may not see it. The games
  with input draw a frame for each tick in both;
- the pace that a player's game has: what goes wrong between threads.

Neither looks at the pictures: that's `tools/port_replay.py --pictures`.

Two faults put into the game to try them were found by both, in the same games at
the same ticks: a hit that takes one point too many, in 7 of 18 games; and what's
done every 21 ticks going wrong from tick 2048 on, in `battle` alone. So a fault can
pass most of the games: before a merge it's all of them.

## The original's traces

`build/lostsouls/port/original/G.original.trace`, with the speed it was played at
beside it (`G.original.trace.speed`) and, for some of the games played by input,
what the windows showed (`G.original.input.log`). They hold the game's own data, so
they aren't in the repository, and **they can't be made again from here**: they
were written by the original program with a library of ours in it, which left the
repository in December 2026 (tag `vc6-last`: `make port-originals`, with Wine and
Visual C++ 6). Keep them, and don't write over them. For a new game there's no
original to compare with: what can be shown is that the port plays it as before.

## The trace

A probe is called in place of the world tick by the tick thread (0x40ae53,
`tick_world`, a `__stdcall`): the linker sends the call there
(`tools/port.py`, `PROBED`). With `E2150_TRACE` set to a file it runs the tick
and then writes a record of the tick counters, the game's state, the three random
generators' states and the game's setup (each player's race, by number:
`g_players`, the race at +0x2c of `Player`, `src/player.h`; the
current level's cells), then a record of each player's part in each level
and of each live object in every level's cells, and a hash over those
(`port/harness/play/trace.h`).

The grid is `g_cells`: 64 cells a row, a cell four tiles each way,
each null or a list of the objects in it (items at +4, count at +8). The
world tick walks up to four levels (`g_levels`; the game has a surface
and tunnels), each with the tiles it covers at +8 to +0x14, and each
level's tick (0x5640a0) walks its cells and ticks every object whose bit 0
at +4 is set, dropping the others from the list. After the world tick
`g_current_level` holds the current level (0x4c8bc0's). The levels share the
grid, each in a region of its own: a campaign's base at cells 0,40 to
16,60, its mission's level beside it. The objects go into the trace level
by level (the order of `g_levels`), cell by cell, in each cell's order,
each cell once (`grid_cells`, `port/harness/play/world.h`), so a mission is traced while
the view is still on the base. Units are found by their cell in the same
cells. Every class seen in the grid
is a map object (`MapObject`, `src/unit.h`), and an object's record
holds:

- its class (its vtable) and cell;
- its position, the three words at +0x24 (x and y in 256ths of a tile,
  z's top three bits the layer: the position natives read their high
  bytes, `src/natives_unit.cpp`), and the bytes at +0x2a to +0x2c. The
  byte at +0x2a is the heading: in the skirmish's trace it turns as a
  vehicle does, 0 going up the map (y falling), 224 up and to the left;
- what the Get natives return, through the slots they call: hit points
  (slot 50), shield (52), temperature (56), electronics (58) and
  ammunition (60). In all 39 classes on the map object these read fields
  and nothing else, but ammunition, which in the units is the sum of the
  slot 60s of the four objects at +0x70 (0x410240; in 0x751ef0 plus
  +0x198): their classes haven't been checked one by one, but in the 39
  that slot reads too;
- for a unit or a building (slot 0's bits 0x101; all 16 such classes are
  on `CActive`): the type of the command it's carrying out (+0xd4),
  how many it has in turn (the array at +0xdc), the bits at +0xd8 and the
  index at +0xf0 that 0x40e620 steps through them with; and for a
  building of the kinds that hold money (+0xfc 0xb or 0x1f), the money it
  holds (+0x21c), which `GetMoney`'s 0x4c9980 adds to the player's.

A player's record is its part's money fields (`PlayerPart`: +0x48,
+0x134, +0x13c, +0x16c), read directly: `GetMoney`'s 0x4c9980 drops the
dead buildings from the part's list as it counts, so calling it would
change the game. Then its player's research and production
(`PlayerResearch`, the player's +0x58, `src/research.h`): how many
research items it has (the sorted array at +0xc, which `AddResearch`'s
0x52aac0 adds to), how many production records, and a hash over all 24
sorted arrays' words and each record's id, entry and bits (a record's
other fields include pointers), with the player's research queue folded
into it: the array at +0x12c (`ResearchQueue`, entries of 0x2c bytes,
each an item's index, its state and its progress) and the entry being
researched (+0x140), whose counts the record also carries. The player's
diplomacy (docs/GAME.md, "Diplomacy") and the part's copy of its friends (+0x20)
are in the same hash.
A record is in it whole: what it makes, its costs, its places and its name.
`E2150_RESEARCH_DUMP=N` writes each player's records, queue and research
items at world tick N to `research.dump`.

The objects' slots are virtual calls, but every one reads and returns;
slot 0 returns a constant in every class.

A move given to a unit doesn't show at +0xd4: the units' slot 377 hands
it to the unit's own script (0x5363f0, 0x5364a0, by the command's kind of
parameters), and +0xd4 is the command from the unit's list. What a
unit's script holds isn't traced: its variables include objects'
addresses, which needn't be the same from run to run.

An object's +0x64, -1 from `PlacedObject`'s constructor, is what the
multiplayer encoder (0x493bd0) sends to name a unit. The earlier probe
read it from every object, and one of class 0x7573b8 held a value that
differed from run to run: that class is the map object alone, 0x3c
bytes, so +0x64 was past its end. `E2150_GRID_DUMP=N` writes the objects
at world tick N to `grid.dump` (cell, a unit's +0x64, vtable). The world
tick runs only in a game, 20 times a second.

`tools/trace.py show [-v]` lists a trace's games and records (with `-v`,
each one's players and objects); `trace.py diff A B` finds the first tick
where two games differ and says what differs there: the tick's own fields,
then the first player or object whose record differs, by its class and
cell, and each of its fields that differs. A trace is about 5.5 KB a tick in the
skirmish (120 objects), 14 MB for a run.

What the traces have shown:

- The simulation's random numbers are three LCGs (MSVC's constants,
  inlined at 92 sites), in `g_random_state`, `g_second_random_state` and
  `g_land_random_state`. 0x64c3a0 sets all three to 1 when a game starts, so a
  game's random numbers depend only on what happens in it.
- In a skirmish, every write to the first comes from the tick thread
  (seen by a watchpoint), so the frame rate doesn't move it.
- A skirmish side left to chance is drawn with the C runtime's `rand()`
  in the menu (0x650270). It's never seeded, so 1 at the start of each
  thread, but the menu thread draws from it a varying number of times. Two
  runs with sides left to chance can start different games, so the
  harness plays a map whose starting conditions set the sides.

## Orders

A replay needs the player's orders given at the same tick every time. The
game gives them two ways. In a single-player game the interface applies an
order to the selection as soon as it's given (0x493430 calls
`FUN_004caa10`), from its own thread, at no particular point of a tick. In
a multiplayer game it encodes the order (0x493bd0) and the tick thread
decodes and applies it before a world tick (0x4941d0, 0x494330), but the
encoding names units by an ID (+0x64) that's -1 in a single-player game.

So the harness gives orders its own way (`port/harness/play/orders.cpp`), at a tick
boundary, on the tick thread, as a script native does (`CommandMove`,
0x58be70): a new command (`allocate_command`'s pool, `construct(type)`)
for each unit, given through the unit's slot 377 (`src/unit.h`), then
released.
Units are named by their place in the grid at that boundary, their cell
and their rank among the cell's live objects, which is the same from run
to run while the grid hash agrees.

- `E2150_ORDERS_OUT=FILE`: the probe on the interface's call of
  `FUN_004caa10` (0x49344e) takes each order instead of applying it, holding its
  units; before the next world tick it's written to FILE and given.
  `tools/replay.py orders FILE` prints them as the lines below. In the port nothing
  calls that probe yet (see "Recordings").
- `E2150_ORDERS_IN=FILE`: before each world tick the orders FILE has for it
  are given.

An order's target (an attack's unit, an escort's, `field_24` of the
command, `src/command.h`) is named the same way, and held while the
command is, as `CommandAttack` holds it.

`config/replay/GAME.tsv` holds a game's orders, one a line: the
world tick counter, the command's type, its 0x14 bytes of parameters (the
command's fields from +0x10 to +0x20, little-endian: `port/harness/play/world.h`,
`PARAMS`), its target as `cell:rank` or `-`, and its units as
`cell:rank`, or `pN` for player N. They were written from a
trace (`trace.py show -v`): each unit and target where the trace has it
at that tick, in a run with the orders before it. An order whose unit
isn't there is given to none, which the trace shows as nothing happening.

The skirmish's second has our builder build a research centre. The parameters of a type
are what the code that makes such a command sets, and the computer
player's AI makes the build order (0x1c, 0x57c910) for a builder: the
tile's x and y at +0x10 and +0x11, 0 at +0x12, the building's turn at
+0x13 (the global 0x9fbb68), and at +0x1c the building's entry id in the
parameters (its group's index << 16 and its own, as 0x4bb340 gives it:
`tools/par.py dump`). The Lunar Corporation's buildings are ordered
another way, through the player (0x124, 0x57ccb0). The AI's
0x105 (0x57d170) has a building make something: 1 at +0x10 and +0x11, and
at +0x18 the id of one of the player's production records (0x52e240
looks it up). A record's bits say which buildings make it (0x20 those
of kind 5 or 0x20, 2 of kind 7, neither of kind 6 or 0x20: a building's
kind is its entry's value 31, docs/FORMATS.md) and its +8 is the entry it
makes. The records are made in the game; `E2150_RESEARCH_DUMP` lists
them. The third order has our base (`EDBBA`, kind 5) make record 1, a
harvester (`EDUOH1`). `tools/mis.py dump` gives the level's starting
objects by their entries' names, and so which object in the trace is
which.

Some commands are a player's, not a unit's: the types 0x116 to 0x126
that the player's part carries out at once (`carry_out_player_command`), as the
diplomacy natives give theirs. An order for `pN` is given that way, to
player N's part in the current level (`port/harness/play/orders.h`, `PLAYER_CELL`).
0x116, which the research dialog makes (0x48eb60), puts a research item,
by its index at +0x18, in the player's research queue, with the ones it
needs that the player hasn't got (0x470090). The research centre then
researches it, paying as it goes. The items are the parameters' items
(docs/FORMATS.md). The fourth order has player 0 research item 5, one
of ED's that needs no other. Then it's held and let go on (0x118, twice),
taken out of the queue (0x117) and queued again, which plays the queue's
code in `src/research.cpp`.

A builder's works on the ground are the commands 0x1d to 0x1f and 0x21 to
0x24, one for each of the works 2 to 8 (0x540c00): the first tile's x, y and
layer at +0x10 to +0x12 and the second's at +0x13 to +0x15. Our builder, done
with the research centre, is given 0x1d (work 3) at tick 7050 and 0x1e (work
4) at 7660, which play `src/builder.cpp`'s points: it digs, and stands lower in
the trace.

The production records' orders go in three ways. The game's own 0x119 and
0x11a remove a record and move one to another's place. A design finished or
changed comes from the design dialog instead, through a queue the part's
tick empties (0x4c8f70); the harness has orders of its own that make the
same calls (`add_design`, `change_design`), with a design made from one of
the player's records or from a unit: 0xfffe and 0xfffd. And some of the
code only runs for a dialog, a script or a saved game: 0xfffc asks a
record's questions (what a player could make of it, what fits it), 0xfffb
writes the records and the parameter database to memory, reads them back
and writes that, and 0xfffa enables or researches an item. What those three
get back (every answer, every byte written) is hashed into each tick's hash
from then on, so a wrong answer shows as a difference. `port/harness/play/records.h` has
the parameters, and `config/replay/skirmish.tsv` the orders.

The last orders are our buildings'. 0x102 switches one the other way with
its first byte -1 (0x424350), and 0x103 starts or stops its destroying
itself, ten seconds later. They play 0x41d8d0, 0x41d9b0, 0x4205b0, 0x420760,
0x420220, 0x422860, 0x421930 and 0x422380.

A campaign's mission is chosen in its base on the globe (0x6812c0, the
dialog): when the dialog closes it leaves the mission's number for the
campaign's next tick (0x5742a0), which hands it to the campaign script's
event 0 (`src/script.cpp`), and the script loads the mission's level. The
click comes at no particular tick, and the world ticks on while the
dialog is open. So the harness has an order of its own, type 0xffff
(`MISSION_ORDER`, `port/harness/play/orders.h`): before its tick it makes the dialog's
call, with the number in the parameters' first word, and the mission
starts at a tick that's the same in every run.

## Input

The orders above pass the interface by. The game `ui` plays through it, with
the mouse and the keyboard given inside the game (`port/harness/play/input.cpp`,
`E2150_INPUT_IN=FILE`). `xdotool`'s input can't do that: it arrives
when the machine gets to it.

The game's main thread draws in a loop, and each time round has the interface
read the devices (0x684270) and act, holding the semaphore that keeps the
tick thread out. From the first world tick on, a probe on that call
(0x66888b) hands the file's events to the two functions 0x684270 hands
DirectInput's to (0x6845d0 the mouse's, 0x6848c0 the keyboard's), and reads
no device. Everything after them is the game's own.

The two threads take turns: a tick, a frame, a tick. A paused game (the menu,
a dialog that pauses) runs no ticks, and its frames go on. So a frame's
number, counted from the first world tick, says when an event comes whatever
the machine's load. The clock is pinned (`E2150_FRAMES_PIN=clock`), and
in a paused game each frame moves it.

`config/replay/ui.input.tsv` is that input, a line for each thing done
(`tools/inputs.py` has the words): the frame, `click`, `drag`, `key`, and
where on the 1024x768 screen. Places are pixels, so they hold for the
skirmish's map, its starting conditions and that screen only.

As each frame begins, what the interface shows is hashed into every later
tick's hash: every window with those in it (class, place, state, text),
the game object's fields for what's being done, the selection, the camera, the
cursor and what's under it. So a wrong panel is a difference in the trace. The
trace gives only the hash; the logs say more: a line for each frame where
something changed ("What the windows showed" below).

What a window draws isn't hashed, only what it holds.

One thing in the file isn't the player's: `statistics` opens that dialog as
the end of a campaign's mission does (0x5733c0), since no key does.

To write such input, `E2150_INPUT_LIVE` has the game wait at the file's end for
more to be added, so each step can be looked at before the next is chosen.

## Scripts of ours

About a third of the script natives are called by none of the game's own
scripts, so no game reaches them. `tools/scriptmake.py` makes a compiled
script out of a text of ours, and the player's own script lends it the rest
(its header, its data, its natives' table):

- `over PATH`: our calls take the script's place (a game type, a mission).
- `beside PATH`: they run before each of the script's states, which stay (a
  unit's script).

A line is one call, `OBJECT.NAME#INDEX(ARGUMENTS)`, the native by its place
in the registrations (`build/lostsouls/map/script_bindings.tsv`), its name for the
reader. What a native returns is added up, and `show @player` makes the sum
that player's money, `stir` draws random numbers by it: so a wrong answer
shows in the ticks.

`config/replay/GAME.script` and `GAME.*.script` are written into
the run directory before the game starts, where the game finds them before
its archives, listed with their sha1 in `scripts-of-ours.txt` there, and
taken out by that list when it ends. The player's files aren't touched: with
a file of the same name there already the game isn't played, and one that has
changed since it was written stays.
`tools/scripts_test.py` (in `make selftest`) tries all of that in a made-up
directory.

## The games played

What each does is in `config/replay/`, its menus in `tools/replay.py`. The port
agrees with the original's trace in every tick of each, also after a save is
loaded.

By orders ("Orders"), 2,400 ticks each: `skirmish`, `lc`, `tutorial`, `save` and
`savelc`. The skirmish is on the menu's first map with its own starting
conditions, a builder a side: ours builds a power plant, researches and drives
off, and the computer builds its base.

By input, frame by frame ("Input"):

- `ui` (7,300 ticks): the skirmish through its interface: the design, research,
  alliance, save, load and options dialogs, building, producing, groups, a
  platoon and the statistics.
- `ui2` (5,000): the console, a defeat, the menus after it, a campaign's start.
- `battle` (5,000): two armies of every race's units, weapons and buildings, set
  on each other, with mines, aircraft, money into the transporter, and a save in
  the fight loaded again. The console makes them out of `battle.ours.con` and
  `battle.theirs.con`, which the harness puts in the run directory before the
  game starts: the game only finds the files that were there by then.
  `NewOne x, y, angle CHASSIS # WEAPON@SMALL_ONE` makes a unit for the player
  whose turn it is (`SwitchToPlayer`), without ammunition until `IDKFA` fills
  up what's selected.
- `battle2` (3,900): what `battle` leaves out: the transporters that carry a
  vehicle, a builder's bridge, artefacts, artillery, earthquakes, capture, and a
  save loaded again.
- `battle3` (4,400): supply depots and the vehicles that bring ammunition, a
  mine and a harvester, minelayers' areas, lines and points, repairers' modes, a
  tunnel's entrance and a tunnel dug below it, a pair of teleports, and a save
  loaded while that goes on. The console's `camera` brings the view back to the
  surface; Tab goes below. An area is two clicks, not a drag. An entrance the
  console makes has nothing below it: a builder's has. A supplier works for a
  depot once it's selected and the depot clicked.
- `mission` (2,800): a mission of the Lunar Corporation's campaign played to its
  end. `mission.tsv` sends the player there, the console's cheats take the
  enemy's base away, the script sees its goals reached, and the button that ends
  it shows the statistics. The next is chosen on the globe, saved and loaded.

`goals`, `natives`, `keys`, `mouse`, `weapons`, `weather` and `ed` are described in
`tools/replay.py`'s head and in "Scripts of ours".

What the harness has to know of the game: a move is command 0x7, a building
0x20, production 0x12e and research 0x152, and money is held in the kinds of
building 0xb and 0x20.

**The menus** are driven through `xdotool`, and a busy machine can lose a key or
a click, or draw what it does late. So each one is waited on: the part of the
screen it changes must change and come to rest, or it's given again (`until` and
`until_changed` in `tools/replay.py`). A retry prints a line, and an attempt that
fails keeps its last screen. Then the first tick's setup must be the one the
drive intends (`SETUP`: the players' races, the level's cells, and the objects on
the map by class and cell), or the game is stopped and played again, three times
at most, and the check fails with "setup". "differ" is then a game that plays
differently, not one set up differently.

**A briefing** pauses the game; when the trace has stopped growing for a few
seconds, Return closes it. A paused game runs no ticks, so the moment doesn't
matter.

## What the windows showed

A game played by input leaves a log of what its interface showed
(`build/lostsouls/port/replay/GAME.input.log`): a line for each frame where it changed,
with hashes of the windows' classes, places, states and texts, of the game's
mode, the selection and the camera, and the mouse, what's under it and the
dialog open. `tools/port_replay.py` compares it with the original's line by line, as far as
the shorter one goes (a game is stopped some ticks after those asked for), and
says how many lines that was. It isn't what's drawn: a wrong picture, colour or
mesh is in none of the lines ("Frames" is for those).
`tools/shown_test.py` (in `make selftest`) plants a difference in every part of
a line and wants each found; with two real logs it does so in those.

A game in replay.py's `AFTER` is played on by its input when it has ended,
through the statistics and the menus. There are no ticks there, so the log is
all that's compared, and it has to reach the input's last frame.

The port runs a script's code by a machine that knows the instructions of the
game's own script compiler and stops at any other, so ours are made of those.
`tools/scriptmake.py test TEXT...` runs every state as i386 code, by that
machine and as the port's C, and compares.

A script of ours can ask for what the game never does. A native that's
given a unit where none was made returns 0 and does nothing, so a game that
agrees proves only what was called with something: look at the units in the
trace (`tools/trace.py show -v`).

## Recordings

The harness's own games are some thousand ticks long. A recording is a game that a
person played, as long as they liked, and it's played again by

```
tools/port_replay.py --recording scratch/recordings/NAME-1   # the port, against what was recorded
tools/recording.py show scratch/recordings/NAME-1            # what the player did, by tick
```

It's a directory, complete in itself: `start.sav`, `events.bin`, `trace.gz` and
`about.json`. It holds no path, and the player's name in the saved game is
replaced by as many `x`. A campaign's saved game can hold its missions' texts, which
`about.json` notes: such a recording doesn't go into the repository.

The two there are were played with the original. **New ones can't be made at the
moment**: `port/harness/play/recording.cpp` has the code (`E2150_RECORD_DIR`), but in
the port nothing calls its probes for a game started, loaded or chosen and for a
line of the console. Only the library in the original did. To have it back, wrap
those functions as `tools/port.py`'s `PROBED` does the tick, and take the tool that
packs a session from the tag `vc6-last` (`tools/recording.py`).

**What it starts from** is always a saved game. A game that's loaded is one
already. Of a skirmish or a campaign just started, the game itself makes a
save (999999, "the last game"); the harness loads it at the next frame, so the
player sees the loading window twice. That's because a game loaded doesn't go
on as the one that was saved: the traces of `save` and `savelc` before and
after their loads differ in the generators' states from the first tick, and
in the campaign in a vehicle's position. The start event has the three states as
the first tick found them, and playing sets them.

**What is recorded** is what reaches the world from outside the tick thread. The
main thread draws and has the interface act holding the semaphore the tick
thread ticks under (0x40ab60, 0x40ad30), so it all falls between two ticks, and
`port/harness/play/recording.cpp` reads it just before the next:

- the queue of each player's part (+0x10c). In a single-player game the
  interface puts its orders there, to units or a player (0x4caa10), and the
  designs made and changed (0x4ca420, 0x4ca770); the part's tick empties
  it (0x4c8f70). Units and targets are named by their place in the grid, as
  in "Orders". Nothing is taken from the interface or given in its place, so
  the game played is the original's;
- four numbers of the campaign's, where they changed since the last tick: the
  mission chosen on the globe (0x5742a0) and what closing the mission's end
  leaves (0x574290);
- the lines given to the console (0x666726).

The game's simulation also runs in lockstep between machines, so it can't
depend on the camera, the selection or the level shown, and those aren't recorded.
A pause runs no ticks, and the speed only spaces them. A save made while playing
isn't an event. No native that returns a value reads the interface's globals
directly.

**Played**, the saved game is loaded from the main menu, without the menus being
driven, and each event done before its tick: orders and designs put into the same
queue by the same functions. No dialog's pause lasts longer than a frame, and one
frame a second is drawn; ticks come as fast as the machine makes them.

The traces are short (each tick's own fields and its hash,
`E2150_TRACE_TICKS=short`: 60 bytes a tick), as a long game's objects would take
gigabytes. `E2150_TRACE_TICKS=FIRST-LAST` has every object of those ticks.

**The first one played** was a skirmish of 80,681 ticks (67 minutes) and 875
events. It found a crash no scripted game reached: 0x559410 asks a building
whether it can stand where a transport is to put it (0x429250), and ours called
that as a function without a `this`.

What can make a recording bad: an order to a unit that has no place in the grid
(one carried by another, say), which the log says as "has no place"; and another
version of the trace.

## Frames

`port/harness/play/frames.cpp` records what's drawn with OpenGL: for chosen
frames, the GL calls and a picture. `tools/port_replay.py --frames TICKS DIR` has
the skirmish do it, `--pictures DIR --scene NAMES` takes pictures alone, by
Vulkan too, and `tools/frames.py` reads and compares both:

```
tools/frames.py show DIR/7900.gl # its state, its calls counted; -v: each
tools/frames.py diff DIR1 DIR2   # their state, calls and pictures
tools/frames.py pictures DIR1 DIR2   # how many pixels differ, by how much
```

LoadOpenGL (0x5cdce0) fills `g_OpenGLProcs` through the executable's
`GetProcAddress`. The harness puts its own there, which gives a stub
for each of the table's 355 entries: it records the call and goes on to the
real one with the stack and registers as they were. A frame is named by the
world tick it shows (`g_world_tick`) and runs from one `wglSwapBuffers` to the
next. The renderer uses 32 GL calls, all in immediate mode, and a `.gl` file
(`port/harness/play/frames.h`) holds the GL state at the start and each call with its
arguments. A `glBegin` to its `glEnd` is one record: the number of vertices, the
box around them, and hashes of their positions, colours, texture coordinates
and of the bound texture's images. The picture is the back buffer as it's about
to be shown. Both are the game's: they stay in `build/` or `scratch/`.

The tick thread deletes textures too (`glDeleteTextures`), where no GL context
is current, so nothing is deleted. The recorder leaves such calls out.

What draws and what ticks exclude each other (the semaphore `g_tick_mutex`), so
a frame always shows a whole tick. Two runs of the original still differed, in:

- the cursor's animation, which goes by the frame counter `g_frame_count`,
  counted from the program's start;
- where the messages have scrolled to, and once the colours of 84 batches around
  an explosion, 30 ticks after it (by 1 in 255, over 2% of the screen): the time,
  as pinning the clock stops both, though the code that does it isn't traced;
- how far it draws: after a frame that took over 1/12 s, 0x5e2760 takes a
  quarter of a tile off the draw distance (`g_draw_distance`), and puts it back
  after quicker ones, up to what 0x615340 and 0x6225f0 allow. The ground is dark
  beyond it. On a machine with too much to do, two runs of the original
  differed in 74% of the pixels this way.

`E2150_FRAMES_PIN=clock,pace` (what `tools/port_replay.py` sets) pins them. `clock` makes the game's
clock (`game_clock`) stand still but for the world ticks, each moving it by a
tick's time, from the same start in every run, and where it doesn't hold,
nothing is recorded. `pace` draws one frame for every
tick, through the game's own setting (`g_longest_frame_interval` at 0, which it uses while
it saves its frames, 0x60a660), sets the frame counter by the tick, and starts
the draw distance at the farthest allowed. The C
runtime's `rand()` needs nothing more: the drawing seeds it from the clock in
every frame (0x5deb20). The three generators of the simulation don't depend on
the frames. `E2150_CAMERA=X,Y,Z,A,B` puts the camera at the first tick
(`native_put_camera`), and nothing moves it then.

While the game is paused no tick comes, and `pace` gives it its own pace back:
the main loop would otherwise draw one frame and wait for the tick thread
forever, and never see the key that closes a briefing. So how many frames a
pause takes differs from run to run (`frames.py diff` says so); the frames
after it don't.

Pinned, two runs of the original agreed in every call and every pixel of all the
scenes' frames, and so did our functions in the original's place. The original's
frames that are kept say whether the port still draws the same (docs/PORT.md).

The renderer lights the meshes with SSE functions when there's SSE, whose last
bits are others (docs/RENDERER.md).

The FPU computed at 53 bits under Wine: its control word was 0x027f in the thread
that draws, under OpenGL and under Direct3D, and in the tick thread. For a
Direct3D device Windows' DirectDraw may set 24 bits, which wasn't looked at.

Scenes play what the base's five frames don't. `--scene NAME` takes
`config/replay/scenes/NAME.tsv`: which game and ticks, and orders
given with the game's own ("Orders" above). Those of the harness's own that
make something to draw are in `port/harness/play/scene.h`: 0xfff7 puts the camera (in the
tunnels too), 0xfff6 makes weather, 0xfff5 switches a drawing setting or the
fog of war, 0xfff4 makes a mark or an explosion of a parameter entry, and 0xfff3
puts the clock on, to have it night.

| scene | game | frames | shows |
| --- | --- | --- | --- |
| `effects` | skirmish | 29 | a vehicle followed and under the cursor, snow, rain, a storm, a meteor, the ground's arrows, the tunnels in the dark, the fight |
| `marks` | skirmish | 56 | the vehicles' 27 tracks, an explosion for each of 94 meshes, the tunnels lit and with arrows |
| `campaign` | mission | 13 | the Lunar base, a unit chosen, the laser walls, the mission's snow, by day and by night |
| `tutorial` | tutorial | 7 | water and shores |
| `night` | skirmish | 6 | the base with its lights, a storm, the other base |
| `bars`, `site` | skirmish | 15 | the units' bars |
| `beams` | skirmish | | a builder's light, a laser wall, an electrical cannon's flashes |
| `weather` | skirmish | 14 | wind, rain and snow over each other, a meteor rain, a storm, the base burning |

The game makes tracks (0x4b4390) only on ground of kinds 1 and 3 (sand gives
1), which the skirmish's map hasn't, so `marks` makes them as it would. The
parameters are the update's: `tools/par.py dump` of `Update001.wd`'s
`EARTH2150.par` has the entries' numbers, the first archive's are others.

Hashes say that two batches differ, not by how much. A renderer that isn't the
original's, with vertices off in the last bit, will differ in most batches:
compare its pictures, or the boxes, and record the values if that's not enough.
