# The network game

What the machines of a network game tell each other, how they stay
together, and where the port's own connector goes (docs/ROADMAP.md,
"Multiplayer"). DirectPlay itself isn't decompiled; this is the game's side,
read from the code and played by `make queue-check` with two to four
emulated machines (docs/HOOK.md). No game between real machines has been
played for it.

Addresses are Lost Souls'. The code is in `src/turnqueue.cpp` and
`src/turns.cpp` (the turns), `src/setupnetwork.cpp` and `src/setupstart.cpp`
(before a game), `src/orders.cpp` and `src/received.cpp` (the orders).
All numbers are little-endian; an int is 32 bits.

## In short

- **Lockstep.** Every machine runs the whole world. Only orders are sent,
  gathered in turns, and all machines carry out the same turn at the same
  tick.
- **One machine decides.** The session's host puts everyone's orders in
  turns and sends those. The others follow: they send their orders to it, and
  carry them out only when they come back in a turn.
- **Messages may be lost, late or out of order.** Turns and orders are
  numbered, kept until the others have them, and asked for again. Only a
  change of the deciding machine needs messages that surely arrive.
- **Nothing in the original checks that the worlds are the same.** The port
  does: see "Being in step" and "That the worlds agree".

## Orders

An order is one of four messages of the game's, by its first byte. They're
given to the queue by 0x6b0f80 and carried out by 0x4925a0, which gets the
bytes and the number of the player they're from.

| kind | what | written by | carried out by |
|---|---|---|---|
| 0 | a command (`CommandMessage`) | `give_command` | `command_received` |
| 1, 2 | a record of the production | `send_record_added`, `send_record_changed` | `FUN_004c99a0`, `FUN_004c9d00` |
| 3 | a player's files (`PlayerFilesMessage`) | `send_player_files` | `player_files_received` |

A command:

| at | size | |
|---|---|---|
| 0 | 1 | 0 |
| 4 | 4 | how many bytes in all |
| 8 | 1 | the player's number |
| 0xc | 2 | the command's type (`src/command.h`) |
| 0xe | 6 | its parameters |
| 0x14 | 12 | three more numbers |
| 0x20 | 4 | its target's number, or 0 |
| 0x24 | 1 | which kind of objects it's for |
| 0x26 | 2 | how many objects' numbers follow |
| 0x28 | | their low words, then their high ones |

A player's files: 3; at 4 the size; at 8 the player's number; at 0xc and
0x1c two ids; at 0x2c how many ids follow, 16 bytes each. Each machine sends
its own once a game has begun. The command 0x15f and the records of the
production aren't sent until every player's have come (`field_86c`).

A record of the production: 1 or 2; at 4 the size; at 8 the player's number;
from 0xc seven numbers; at 0x34 four pairs of them; at 0x54 the length of a
name and at 0x58 the name, in UTF-16.

The bytes between the fields aren't set, so two machines' orders can't be
compared byte for byte. The turns' length and the ticks a second are changed
by commands too (0xac, for one), so all machines change them in the same turn.

## Turns

The clock ticks 20 times a second. A turn is five ticks unless a command
changed it, so a quarter of a second. A thread (0x6aee30) receives; each tick
(0x6b1390) carries out the next turn if it's due and sends what there is.

A follower gives its orders numbers when it first sends them; all orders in
one message share a number. The machine that decides takes, for each player,
the orders up to the next number it expects, puts them in the turn, and sends
the turn to all. A turn without orders gets an empty one of the deciding
machine's own, so every turn is sent and can be missed.

Every message starts with its size and `PART_SEVERAL`, then has parts, each
with its size first (which counts itself). With a single part the first eight
bytes are left out. After a part's size comes a number: 0 or more is a turn's
or an order's, less is one of these.

| part | name | what follows |
|---|---|---|
| -1 | `PART_SEVERAL` | parts |
| -2 | `PART_AGAIN` | ints: the turns that are missing. From the machine that decides: a byte, whose orders, then ints, their numbers |
| -3 | `PART_FILE` | a part of a file: an int, the transfer's number, then the bytes |
| -4 | `PART_HAVE` | from a follower: the last turn carried out, the last order's number it has given. From the machine that decides: the last turn that all have (an int) and who is waited for (a byte, 0xff nobody) |
| -5 | `PART_STATE` | an int, one of the states below, and what goes with it |

A turn, from the machine that decides: the size, the turn's number, then for
each order

| at | size | |
|---|---|---|
| 0 | 4 | this order's size, these nine bytes counted |
| 4 | 4 | the order's number, as its owner gave it |
| 8 | 1 | whose it is, 0 to 15 |
| 9 | | the order |

Orders, from a follower: the size, their number, then for each an int (its
size, these four bytes counted) and the order.

The states:

| state | name | what follows | what |
|---|---|---|---|
| 2 | `STATE_WAITS` | from the machine that decides, a turn | the sender waits, or all are to at that turn |
| 3 | `STATE_PAUSE` | a byte, always 0 | a follower asks for the pause's end; the pause itself is an order |
| 4 | `STATE_NEW` | a turn | the sender decides from now on |
| 5 | `STATE_HAS` | turns and orders | what a follower has, for the new one |
| 6 | `STATE_ALL` | a turn | everyone has answered: the game goes on |

What isn't confirmed is repeated while a message stays under 0x200 bytes. A
turn is dropped by the machine that decides once all 16 bits of its mask are
set; places without a machine count as having it.

The times, all set by 0x690ef0:

| | |
|---|---|
| a machine behind is waited for | 45 s, in the first turn 180 s |
| everyone's answer to a new deciding machine | 45 s; followers wait 90 s for one |
| something is sent at least every | 2 s |
| between two messages that must arrive | at least 10 s |

A follower whose next turn hasn't come stops two ticks before it's due, and
goes on when it comes. The machine that decides stops when somebody is too
many turns behind. Who is waited for, and for how long still, is shown.

## Being in step

There's **no check of the worlds**. The four kinds of orders above are all
that anything gives the queue (0x6b0f80 has four callers), and the queue's
parts are the five above: none has a sum, a count or a random number of the
world's. The queue makes sure of the same orders in the same turns, and the
rest is trust. Machines that have drifted apart go on so, unnoticed.

What the worlds' agreeing rests on:

- `g_random_state`, the world's random numbers, starts at 1 on every machine
  (`FUN_0063cc90`), and so do six numbers beside it. `g_second_random_state` is for marks on the
  ground and other looks, and may differ once a game runs.
- The programs must be the same: the host's state begins with the id of its
  executable, and a guest with another one can't join. The kind of game, the
  map and the map's terrain are compared by their ids, and sent if missing.
- The ticks a second, the turn's length and the number command 0xad sets are
  the host's, sent with the start.

The port adds a check ("That the worlds agree").

## Before a game

The host makes the session; a guest finds and joins it. These pages
(0x650be0, 0x654530, 0x655040) call DirectPlay themselves and aren't ported.
Then all sit at the session's page. Messages here must arrive, in order.

**A guest's**, to all, written by `send_to_others`: the sender's number and a
kind, both ints, then

| kind | what |
|---|---|
| 1 | two bytes: the place and the race it has chosen |
| 2 | a file it lacks: the id (16 bytes) and the transfer's bits |
| 4 | an int: the number of a transfer it now awaits |
| 8 | nothing: it wants no files |
| 0x10 | an int: the number of a transfer it has begun |
| 0x20 | an int: what it lacks, 0 for nothing. Every 3 seconds: it's alive |
| 0x40 | an int, how many, and the ids of the files it has |

**The host's** is the whole state each time, written by `send_state`, every
5 seconds and when something changes:

1. The game (`SessionSettings`): its executable's id; a count of the states
   sent; an int of bits (0: the races are the map's, 2: the game starts, 4:
   it's called off, 8: the start is near); who is in each of the 15 places,
   an int each (-1 closed, 0 free, less than 0x100 a computer player, else
   0x100 and a player's index); 15 bytes, their races; the size of the kind of
   game's choices, and those; how many scripts of computer players there are;
   how many ids follow, and those.
2. The players: each its number and its name, then 0.
3. What's said to single players: the player's number, what (1 a file comes,
   2 send this one, 3 stop a transfer, 4 a file comes after all, 5 which files
   have you), and what goes with it; then 0. In the start's message there are
   three ints here instead: command 0xad's number, the turn's length and the
   ticks a second.

A guest is ready when it has told its files, says that it lacks none, and has
none that the host still wants. The host's start needs two players that are
ready and puts out the others. It counts five seconds down, then sends the
start; every machine then starts the game by itself, from the state.

A player not heard of for 45 seconds is put out; a host not heard of for as
long ends the session for a guest.

## Leaving

- **A follower** that leaves, or that the connection says is gone, is taken
  out by the machine that decides (0x6b5160): its bit is set in every turn, so
  nobody waits for it, and its player is told gone. One that is waited for
  too long is put out the same way. The followers don't decide that by
  themselves.
- **The machine that decides**: DirectPlay names a new host, and that machine
  takes over.

The takeover:

1. The new one (0x6b5600) drops the turns that weren't begun, takes its own
   orders back out of them and numbers them anew. It sends `STATE_NEW` with
   the first turn it doesn't have.
2. Each follower (0x6b5b50) stops, drops the turns not begun as well, takes
   its own orders back, and answers with `STATE_HAS`: the turns from that one
   on that it has carried out, each as in a turn's message, then
   {8, -1, the first order's number} and its waiting orders, each a size and
   the bytes.
3. The new one (0x6b6120) puts in the turns it lacks and keeps the orders.
   With everyone's answer, or once 45 seconds are over, it sends `STATE_ALL`,
   and the game goes on.

These three must arrive.

## The seam

`src/network.h` declares what the game asks of a connection before a game.
A connector of the port's fills in:

| | |
|---|---|
| `send_to_others` | a message to all the others |
| `FUN_00696a70`, `FUN_006969b0` | the next message, from any player or from one |
| `put_player_out` | a player put out |
| `FUN_00696c90`, `FUN_00696ad0`, `FUN_00696ea0` | the session's description read, set, and that of one found |
| `network_player_flags` | who is the host |
| `g_turns_mutex`, `g_players_changed`, `DAT_00a3e9e0`, `g_own_player` | held while they look; something changed; the host was heard of; the own player |

`FUN_00685330`, `FUN_006954b0` and `FUN_00695d60` belong to the matchmaker,
and can do nothing.

The files sent beside the turns (`src/transfers.cpp`), the thread
(`src/turnthread.cpp`) and the chat are ours, over `TurnTransport` in
`src/turnlink.h`. With the queue they need nine things of the connection; the
first six are answered in Python by `tools/queuecheck.py`, the example to
follow:

- a message sent to one or to all, surely or not;
- the next message, with its sender;
- how many messages still wait to be sent (above a few, unsure ones are left
  out);
- a player's data (its number 0 to 15);
- a player put out;
- the news: a player came, is gone, or changed its data; this machine is the
  host now; a line of chat; a message has been sent;
- a part of a file sent, surely, with a number for the message: the news that
  it has gone has the next part sent;
- such a message cancelled;
- a line of chat sent to one or to all.

Order isn't needed, nor is arrival except where it's said above. So UDP with a
sure channel beside it serves: an unreliable and a reliable data channel of
libdatachannel's.

## What the port does otherwise

Our C++ does what the original does, faults included, when VC6 compiles it.
The port's is mended where the source says `#ifdef PORT // mend: NAME`
(`src/turnqueue.cpp`, `src/turns.cpp`, `src/turnthread.cpp`); the comments
there say what the original does. `make turns-check` plays the port's queue
natively, several machines in one program over a made-up network, under the
address and undefined-behaviour sanitizers (`tools/turns_check.py`,
`port/tests/turns/`):

- the games of `tools/queuecheck.py` by the same seeds; `--original N`
  compares them, with all mends out, with the original's in the emulator;
- rougher ones: up to eight machines, hosts leaving one after another, and
  every order given has to be carried out in the end;
- ones in which a machine sends nonsense, and ones in which one world is
  another from some time on;
- made ones (`port/tests/turns/made_games.h`): a few events each, which go wrong
  every time without the mend they're named after.

`turns_check.py --mends` takes each mend out alone. A game counts as showing
it only if the same game goes right with all of them in, and is named.

Most faults come with a takeover:

- **`numbers`, orders carried out twice, or never.** A follower's orders of one
  message share one number. When a new machine takes over, both it and the
  follower count those that still wait one by one. From then on the
  follower's next number is too low by the rest: its new orders are taken for
  old ones, or put in a turn again at the takeover after. The port numbers
  each order as it's given. The same mend covers waiting orders that keep
  `INT_MIN` for a number, where the original looks for two thousand million
  missing ones and hangs.
- **`twice`, orders carried out twice, the other cause.** A follower that is behind
  takes its orders back out of the turns it hasn't carried out, and tells the
  new machine that they wait. That one may have those turns, and puts the
  orders in another as well, on all machines alike. The port skips a machine's
  orders up to its last one that's in a turn. As every order keeps the number
  its own machine gave it, a new one is never below that.
- **`owner`** An order taken back isn't told whose it is.
- **`place`** One taken back goes behind younger ones that weren't sent yet.
- **`again`** For each order in a turn it lacked, the new machine removes that
  player's first waiting order, and without one reads past the array's end.
- **`turn`** The turn just about to be carried out is dropped: the machine is
  out of step from there on.
- **`own`** The new machine counts that turn as carried out by itself. If the others
  have it, it's thrown away before: out of step as well.
- **`stands`** A machine that stands before a turn it lacks goes on when it takes over,
  asks the others only for the turns after it, and gives that turn's number to
  one of its own: two machines that did nothing wrong are out of step.
- **`behind`** The new machine goes on from the last turn that anybody has, and leaves
  out those before that it hasn't carried out.
- **`reached`** A turn told by a follower gets a random mask of who has it.
- **`asked`** A machine doesn't ask for its next turn if it's further on than the
  one that takes over: the game stands for good.
- **`over`** A takeover that ends because a machine left never counts as over: when
  another leaves, the game goes on, in a pause too.
- **`player`** An order's owner is off by 16 for each time its turn was sent.

And without one:

- **`old`** A late copy of a turn that was carried out is put before the others,
  which aren't found after that.
- **`room`** More is copied than the last message had.
- **`gone`** The orders of a machine that left, waiting for one that never comes, are
  asked for as long as the game lasts.
- **`waited`** A pause that ends while a machine lacks turns isn't counted as
  waiting for it. If it never comes it isn't put out, and the game stands for good.
- **`alone`** The same if the last other machine leaves in a pause that began
  while the game waited.

One fault that this list used to have is none. The machine that decides reads
the byte of `STATE_PAUSE` from the wrong place, where there's always 0; but no
machine ever sends anything else, as a player pauses the game by an order.

The new host is the hub's to name. The programs' ids and the data's are
compared as in the original.

## What's checked

The original believes the sizes, counts and numbers in whatever comes. The
port looks through each message before the game's code sees it, and drops it
whole if the game itself couldn't have sent it. The log says so, for the first 50.

- **Turns** (`port/runtime/turncheck.cpp`): sizes, numbers in reach, and who may
  say what. A follower takes turns, states and sums only from the machine that
  decides, and a takeover only from the session's host: guests can write to each
  other directly.
- **Orders** (`port/runtime/ordercheck.cpp`), just before they're carried out.
  Every machine carries out every order, so an order may be refused only by what
  all have alike: the order, the players there and the parameters. Nothing that
  one machine alone knows may count, or the check itself drives the worlds apart.
- **The pages before a game** (`port/runtime/setupcheck.cpp`): what a guest gets
  from the host and the host from its guests, unpacked first, to 2 MB at most.
- **Files** (`src/transfers.cpp`): the parts' sizes and sequence, 128 MB
  at most, and a name that would leave its directory is refused.

`tools/setup_check.py` tries the pages' checks with good messages and changed
ones, `tools/netplay.py --garbage SEED` gives made-up orders in a real game of
two programs, and `tools/netplay.py --files N` sends files, whole and changed.

What isn't prevented:

- **Cheating.** An order that the game could give but that isn't fair (another's money
  spent, a player told gone) is carried out, on all machines alike.
- **A host that lies.** It decides, so what it says counts. A machine that lies at a
  takeover can put orders into a turn in another player's name.
- **Files asked for.** The host can ask a guest for any file in the game's index.
- **Maps and scripts** that are sent are read by the game's own readers, which
  aren't hardened.
- **Floods.** Nothing limits how many good messages come.

## That the worlds agree

Every 8th turn each machine sums its world (`port/runtime/worldsum.cpp`): one sum
for each of the four levels (units, buildings, things on the ground, the
players' parts there), and one for what's of no level (the random numbers, the
research, the diplomacy). It's what the replay harness traces. Left out is what
a machine has to itself: the interface, the second random numbers.

A follower sends 36 bytes to the machine that decides, which compares them with
its own of the same turn (`port/runtime/worldcheck.cpp`). When they differ, all
players are told whose game it is and at which tick, once. Both machines' logs
get both sums of each level and the last 64 orders. The game goes on: nobody is
put out for it.

Which part of a level isn't the same the sums don't say: compare the
machines' traces for that (`tools/netplay.py`).

### Several maps in one game

Not done, but nothing here is in its way: the sums cover all of `g_levels`.
`g_current_level` is the level being worked on, which the ticks set for each in
turn (`src/levels.cpp`). From the drawing and the interface it still has the level that
this machine shows, and what runs before a tick sets it could go by that. Read so far:

- **The orders are carried out in that state**, before the world's tick
  (`src/turns.cpp`). What an order can reach reads `g_current_level` in places:
  the ways' bounds (`src/regionways.cpp`), the ground under a site
  (`src/site.cpp`), `src/unitroot.cpp`, `src/objects.cpp`, `src/steps.cpp`. Which of them an
  order comes to by itself, and not a tick later, hasn't been followed. If one does,
  machines that show different maps drift apart. Setting it to the unit's own
  level before each order would settle that.
- **An order is always the player's part 0's** (`GameInterface::command_received`):
  what's built from orbit, or given to another player, is level 0's.
- `tick_world` runs a few things before its loop over the levels: 0x5715a0 and
  0x571440 (the campaign's script) have no work in a skirmish, 0x4b55c0 reads no
  level, and the players' 0x46df20 sets the level for each part itself.
