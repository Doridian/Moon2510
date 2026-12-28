# The network game

What the machines of a network game tell each other, how they stay
together, and where the port's own connector goes (docs/ROADMAP.md,
"Multiplayer"). DirectPlay itself isn't decompiled; this is the game's side,
read from the code and played by `make queue-check` with two to four
emulated machines (`tools/turns_check.py --original`). No game between real machines has been
played for it.

The code is in `src/turnqueue.cpp` and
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
| 1, 2 | a record of the production | `send_record_added`, `send_record_changed` | `order_record_added`, `order_record_changed` |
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
  (`start_network_game`), and so do six numbers beside it. `g_second_random_state` is for marks on the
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
| `next_setup_message`, `next_setup_message_of` | the next message, from any player or from one |
| `put_player_out` | a player put out |
| `read_session_description`, `set_session_description`, `read_found_session_description` | the session's description read, set, and that of one found |
| `network_player_flags` | who is the host |
| `g_turns_mutex`, `g_players_changed`, `g_host_last_heard`, `g_own_player` | held while they look; something changed; the host was heard of; the own player |

`send_lobby_line`, `tell_lobby_of_game` and `tell_matchmaker_left` belong to the matchmaker,
and can do nothing.

The files sent beside the turns (`src/transfers.cpp`), the thread
(`src/turnthread.cpp`) and the chat are ours, over `TurnTransport` in
`src/turnlink.h`. With the queue they need nine things of the connection; the
first six are answered in Python by `tools/original_turns.py`, the example to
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
sure channel beside it serves: "The hub" is what does it.

## The hub

The port's connection is a star: every program talks to one hub, which passes
messages on, numbers the players and says who the host is. The game asks for it
by `port/net/link.h`, which says what each function promises. Behind that:

| | |
|---|---|
| `port/net/hublink.cpp` | link.h's functions; opens the library, keeps the caller's thread as it was |
| `port/net/hub/` | Go: the hub (`hub.go`), the client each program has (`client.go`), what they say to each other (`protocol.go`), WebTransport (`webtransport.go`) |
| `port/net/hub/library/` | those two as a library, `libmoon2510-net.so`, for Windows `moon2510-net.dll` |
| `port/net/hub/server/` | the hub as a program of its own, `moon2510-hub` |

`make hub` builds both, `make hub-check` tests them. `tools/port.py link` puts the
library beside the program. It needs Go 1.26 or later, and Go's module proxy the
first time; `go.mod` and `go.sum` pin every module, and two builds from different
directories are the same byte for byte. `tools/hub.py build --target windows` and `check --target windows` do
both for Windows, in the shell that has its compiler (docs/PORT.md, "For Windows"); the check runs the hub's own tests in Wine, and has a program for
Windows and one for Linux in one session, too, each once as the host. Without Go the program is the same, and
hosting or joining says that it isn't in this build.

**The library is opened by the first `link_host` or `link_join`**, by its path
beside the program and no other, and has to have the number of this version
(`moon_net_version`). It isn't linked in, because Go starts with the program it's
in: six more threads and handlers of its own for five signals, in every game played
alone. Once open it can't be closed. `hublink.cpp` puts the x87's control word, MXCSR
and the blocked signals back after each call, and the
program's signal handlers after Go's start, so that a fault still ends in
`moon2510.log`. SIGURG stays Go's: its threads interrupt each other by it, and one
may, seldom, cut short a wait of the game's thread that has just been in the library.

**Host and hub.** A program that makes the session has the hub in it, and the session
ends with it: the others are told so at once, or find out by the silence if it
crashed. Somebody put out just before is still told that. `moon2510-hub` runs without a game; there the first to join is the host, and
when it goes, the lowest number still there is.

### What goes over the network

WebTransport over HTTP/3, so QUIC over UDP, encrypted, at the path `/moon2510`. The
client opens one stream, on which all that must arrive goes both ways, in frames: a
byte for the kind, four for the size, and the rest (`protocol.go`). The first is the
client's hello, with the protocol's version, the invite's key and a name. A second
stream, opened when it's needed, has what the host says of the session (who's put out,
the description) while its messages on the first are held up. Unsure
messages are datagrams, four bytes for who they're for or from before them. One that's
too large for a datagram goes on the stream; how large that is depends on the
network (about 1200 bytes at first, 1400 later on an ordinary one).

**The invite** is a link, `https://192.0.2.1:2510/moon2510#HASH.KEY`: the hub's
address, its certificate's SHA-256 and a key, 16 random bytes. The
certificate is made anew for each hub and signed by itself; clients take that one only,
whatever name is in it. The hub takes only those who have the key. So the invite is a
secret: it doesn't belong in a log or a bug report. A hub that listens at every address
of its machine puts those in the invite that aren't loopback or link-local, 8 at
most, and the client tries one after the other. They're IP addresses, never names, so
whoever opens an invite asks no name's server. Nothing outside is asked for the address
that a router shows: whoever plays over the internet forwards the UDP port and puts
their address in (`moon2510-hub -address`, or by hand).

**The key changes**, and the invites given out before are no good from then on, when

- the host puts a player out: that one knew the key;
- the session is over, the last player gone: the next one has its own;
- the hub renews its certificate.

Who's in the session stays in it. The host is told the new invite each time
(`LINK_INVITE`), as is a player that becomes the host, and `moon2510-hub` prints it. A
player whose connection was lost joins again by the invite it has, while others are
still there and nobody was put out. Those put out are known by the key alone, not by
their address or name: who's given the new invite by a friend is in again.

### Silence, and waiting for a slow machine

Two clocks, for two things:

- **The connection**: 20 seconds without a packet, and it's lost (`LINK_GONE`, 3).
  While nothing comes, each side sends something every second. (QUIC would do that too,
  but waits twice as long after each try: a break of 14 seconds could end between two of
  them, too late for the next.) The library's own threads send and answer,
  so a game that loads, stands still or is behind isn't silent, however long it takes.
  Only a program that has ended, a machine that sleeps, or a network that's cut is.
- **The turns**: the original waits 45 seconds for a machine that's behind, 180 in the
  first turn ("Turns"), and then has it put out. That goes by what the game
  itself says, and is as it was.

So a slow machine gets its 45 seconds, and one that's gone is out after 20 without the
others waiting for the rest. A break of less than 20 seconds loses unsure messages only.

Somebody who's connected and doesn't take what's sent, or takes less than 8 KB a second,
holds the others up: the hub can't keep everything for it. It's out once something has
waited 8 seconds for it, and after 3 when so much waits that the host can't go on
(4 MB of the host's messages). One that takes more than that isn't out, however much
waits. Nor does a break in the network count: after 5 seconds without a word the
first clock above is the one that matters. Once it's over, those 8 seconds begin anew after
as long again as the break was: what was on its way goes out at QUIC's next try, which can
be that far off.

### Limits

A peer can send anything. The hub ends the connection of one that sends a frame that
makes no sense or is larger than its kind may be (before making room for it), and
drops datagrams that make none. The client treats the hub the same way.

| | |
|---|---|
| players | 16 |
| what the hub keeps of one sender's until the receivers have it | 1 MB, of the host's 4 MB, or 4096 messages; it doesn't read on, and only that sender waits |
| unsure messages waiting for one receiver | 512, 1 MB, 2 seconds |
| from one guest, counted once for everyone it's for, 60 bytes more for each message | 1 MB a second of frames, more waits; 512 KB a second of datagrams, more is lost; after a pause 4 MB at once |
| from the host | 4 times that; no limit in the program that has the hub |
| connections that haven't joined | 64, 8 from one address, 10 seconds each |
| players from one address | 4 (`moon2510-hub -players-of-address`); those on the hub's own machine aren't counted |
| addresses in an invite | 8 |
| what waits for the game to take it | 16 MB; 4096 unsure messages |

An address is an IPv4 address or an IPv6 network of 64 bits. It counts from the moment
it has answered (QUIC's Retry, one more round trip for everyone who joins) to the end
of that connection, wherever it moves to; packets with forged senders leave nothing in
the hub. Somebody with a great many addresses can still keep others from joining, though
not disturb those who play.

What a game needs of these, measured with `tools/netplay.py --hub --orders`, all of UDP's
bytes counted (each program's orders came by chance and were few; fights with large
armies weren't played):

| | from a guest, bytes a second | in its busiest second | to a guest | in its busiest second |
|---|---|---|---|---|
| 4 players, 4 times the usual speed | 870 | 10 262 | 1365 | 8736 |
| 6 players, 4 times the usual speed | 6437 | 12 824 | 5249 | 10 759 |
| 14 players, twice the usual speed | 727 | 12 947 | 2124 | 11 435 |

Counted for each of the others, the busiest second of a guest among 14 is 170 KB. For the
most that's thinkable, a message of 0x200 bytes at each of 20 ticks to 15 others, it's
170 KB as well. No files are sent ("The same game").

### Browsers

No web version is planned, and none has been tried. What it would rest on:

- webtransport-go 0.14 speaks draft 16 of WebTransport over HTTP/3, takes the older
  `webtransport` token as well, which browsers were still said to send in 2026, and says
  the settings that Safari asks for. Its authors test it with Chrome. The drafts still change.
- A browser takes a certificate by its hash (`serverCertificateHashes`) if it's X.509v3
  with an ECDSA key on P-256 and valid for 14 days at most. Ours is, for 13, one of
  them past (`TestCertificateForBrowsers`). A hub that runs longer makes a new one, and a
  new invite, after 7 days once nobody plays, after 11 in any case.
- The hub lets a page of any site connect: the key is what counts.
- Two streams, datagrams and nothing else is used, all of which a page has.

### What was tried

All on one machine's loopback; no game between two machines has been played yet.
`tools/netplay.py --hub` plays a skirmish of native programs over it and compares their
traces, with packets lost and held up if asked to.
`make hub-check` looks for published holes in the modules (govulncheck, if there's a
network), then runs the hub's tests, with Go's race detector (a network that loses
5 and 20 of a hundred packets and swaps others, a client that goes silently, the host's
going, another certificate and key, garbage from clients and from a hub, floods, a
full session, and `attack_test.go`, what a review of the hub found: guests that don't
read, forged and half handshakes, old invites), then two programs by link.h:
control words, signals and handlers looked at before and after every call, faults
that must reach the program's own report.

## The port's connection

`port/net/link.h` is what the port's game asks of a connection: a C interface
that is only asked and never calls, with each function's and event's meaning
beside it. Behind it goes one of three, chosen with `tools/port.py link --net`:
`hub` ("The hub"), which players get, `none` (`port/net/nolink.cpp`: there's
never a session, and it says so) or `test` (`port/net/testlink.cpp`: a Unix
socket to a hub on this machine, for the checks below), which the harness's
programs have if nothing else is said.

`port/net/session.cpp` answers the game's side of the seam above with it:

- A thread asks `link_next`, and puts what came in a queue that the game's
  receiving thread empties through `TurnTransport::Receive`. News become
  DirectPlay's messages from player 0 (`src/turnmessages.h`) there.
- A message's first byte tells a turn queue's from one of the setup. A guest's
  setup messages go to the host only and are read one by one; of the host's
  state the last one counts, and it can be read again, as DirectPlay's data of
  a player could.
- A guest's page takes a session without a state for lost. So it's shown when
  the first state is there and the host has said that the session is open.
- Whoever comes when the game has started or starts is put out by the host.
- What waits is limited: 4096 pieces of news or 16 MB, beyond which nothing more
  is taken from the connection; 256 setup messages or 512 KB of each guest,
  beyond which it's put out. Setup messages in a running game are dropped.
- A line of chat begins with a name, which the original has the sender write. Here
  the receiving side takes that off and puts the name in front that the
  hub knows, with a number if two have the same. Characters that show nothing or
  turn a line around are taken out of names and lines.

What a player is told of the session's end or change:

| | told | the game |
|---|---|---|
| a guest leaves | the original's line | goes on |
| the host leaves, and the hub stays | that line, then that the host has left and who the new one is | goes on |
| the host leaves, and the hub was in its program | the host has left | is over |
| the host puts this player out, or a machine is 45 seconds behind | put out | is over for this player |
| the connection breaks for 20 seconds | the connection is lost | is over for this player |

A game that's over so ends once the message is read. It can't be saved any more then:
a save is an order in the turns, and there are none after the connection's end. While the
session runs, the host can save it for everybody, and the game does so by itself
("Saved and gone on with"): from the last such save they can go on. **Open**: saving at the
end itself, to go on alone from there.

### The menu's pages

`port/net/pages.cpp` has one page in place of the two that asked DirectPlay for
its providers and sessions. A session is hosted there, or joined by an invite. The
session's own pages are the original's; the host's has a line more, with the
invite, a button that copies it and who can join.

- **Hosting is for this computer only** (127.0.0.1) until the player ticks that
  others can reach it. Then the hub listens at every address, on UDP port
  2510, always the same one because a router may have to be told of it. The choice isn't
  kept for the next start.
- Joining asks on a thread of its own, as it can take 15 seconds.
- The page says why a session couldn't be joined, and why one has ended, in short
  words of its own (`moon_words_for`). What the hub's library said goes to the log,
  without the addresses in it.
- An invite is shown over several lines, broken anywhere: the game breaks a text at
  blanks only, so the page puts ends of lines into it and takes them out again. The
  fields have room for one with three addresses. A longer one is shortened in its middle, but
  copied and joined by whole.
- The host's page follows the invite: once somebody is put out there's
  another, and the old one is no good.
- Control and V pastes, in every text field of the port. Enter joins, Escape goes back.
- Once somebody has joined, going back from the host's page asks first, as it closes
  the session for everybody: Escape, the button and the window's close button.
  A second click on that one closes the window whatever happens.

A program begins a session by itself with `--host ADDRESS[:PORT]` (2510 if there's none)
or `--join FILE`, and `--name NAME`. FILE has the invite, `-` is the standard input: an invite is as
good as a key, and a command's line can be read by everybody on the machine. So
it's never in the log either, which says for how many addresses one was made.

## Playing it here

`tools/netplay.py` plays one game among native programs on this machine, each
its own process on a hidden display, and compares their traces with each other
tick for tick as they're written:

```
tools/port.py link --harness
tools/port.py link --harness --net hub                  # the same over the port's own hub
make hub                                                # and that as a program of its own
make net-check                                          # what's to hold, some minutes
tools/netplay.py --players 2 --orders --loss 5 --delay 40 --jitter 60 --ticks 20000 \
    --map 6 --boxes 0x45e:3,0x461:0,0x52f:3,0x530:3
```

Without more, the hub is in the tool. With `--hub` it's the port's own in the first
program, with `--server` it's `moon2510-hub`, which stays when the first host leaves. It loses, delays and swaps the unsure messages by a
seed. `--orders` has each program give its own units orders by chance, through
`GameInterface::give_command` as a click does, so they reach all through the
turns. Chance goes by the frames, so no two runs are the same; what's to be
the same are the programs of one run. `--map` and `--boxes` choose on the
host's page: the lines above give bases, money and two computer players. A map
needs a place for each player: the host's start puts out who has none, as the
original's does, so the harness doesn't start such a game and says why.
`--kind` chooses the kind of game, and writes the kinds and their choices into
the program's `hook.log`.

What's compared is everything traced of the world but `g_second_random_state`,
which is for looks. The hash is told apart, as it has what a program's own
harness read back. At the first difference the game stops, and the last
hundred ticks of each stay in `build/lostsouls/port/net/N.last` for
`tools/trace.py diff`. The tool also says every 2000 ticks how many objects are
gone and hit points lost: a game where nothing happens shows nothing.

**Whether orders do anything** two equal worlds can't show. So with `--orders` each
program looks at a unit 100 ticks after its order: whether its place, command, leader,
lights, production or state is another. The same is done with units taken by
chance, to compare. Many units change by themselves, so what proves more is
"taken up": within those ticks the unit's script held the order. A unit whose
script has no handler for an order drops it at once: one without weapons never takes up
an attack. Map 6 has only such units; `--map 9 --kind 0 --boxes 0x461:0`
starts with armed ones. A vehicle that comes out of a factory is told by itself.

**Whether they arrive as given** is what `--kinds` shows: an order of every kind there is,
with made-up contents, and designs. What the other programs get has to be the same, byte for byte
and in the same order. They arrive in the functions that a game played alone calls.

A game fails, too, if a message or order was refused ("What's checked"), as none
of the programs sends a bad one, but with `--garbage`.

`--leave N:TICKS` has program N leave, `--cut N:TICKS` breaks its connection. The others
have to go on and stay the same. After a cut the two sides decide turns of their own, so that program
isn't compared any more, and has to say that its connection is lost. `--cut N:TICKS:SECONDS` mends it after that
time: with less than 20 seconds all have to go on, and all are compared. `--pause N:TICKS:SECONDS` has program N
pause the game, in which no world may go on, and let it go on.

`--windows N,...`, or `all`, takes the build for Windows for these programs, in Wine, and Linux' for the others,
over the port's own hub. `net_pages.py` and `same_check.py` have it too. `make net-check-windows` plays what's
to hold.

`--give-up N:TICKS` plays a game to its end: program N blows its buildings up and has its
vehicles attack each other, and the other has to find and destroy the last.

`--save TICKS` has the host save after so many ticks. The game is played on, all programs end, start anew, go
on with the save and have to play the same ticks again. `--absent N`: program N doesn't come back, and a computer plays for
it; `--other-name N`: it comes as another player, with a copy of the save; `--mends NAMES`: the game is
begun with these faults mended, and the programs that go on with it aren't told so.

`tools/save_pages.py` clicks through saving, the page of saved games and going on with one, for a guest without the save
or with a damaged one, too.

`tools/net_pages.py` clicks through the menu's pages with two programs: every wrong
invite, a good one, long ones, one changed by single keys, a guest that leaves before its
page's first tick, a player put out, the new invite, the host that leaves, a guest that
stands still for 45 seconds. `--shots DIR` takes pictures, for which
it needs a graphics card. There every session listens on 127.0.0.1, also with other computers
allowed on the page.

**Whether it can fail** is a check of its own: `--cheat N` has program N give its
orders to its own world only. The traces must differ, and do, at the first tick
after the first such order.

## What the port does otherwise

The original's faults are mended in the port, each under a mark of its own.
The port's is mended where the source says `#ifdef PORT // mend: NAME`
(`src/turnqueue.cpp`, `src/turns.cpp`, `src/turnthread.cpp`); the comments
there say what the original does. `make turns-check` plays the port's queue
natively, several machines in one program over a made-up network, under the
address and undefined-behaviour sanitizers (`tools/turns_check.py`,
`port/tests/turns/`):

- the games of `tools/original_turns.py` by the same seeds; `--original N`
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
- **`drawn`** The thread that receives messages shows who's waited for, a pause and its end
  itself, and gives the order that a player has left. The main thread
  lays out its own texts meanwhile, chat lines for one, with the same buffers
  (`Window::make_text_images`), and reads what the other has just freed. In the port that
  thread only notes what there is, and the next frame shows it (`port/runtime/turnsframe.h`).
  `turns_check.py` finds whatever it shows itself again; `tools/attack_games.py text-race`
  has a guest that chats without end and is silent most of the time.

One fault that this list used to have is none. The machine that decides reads
the byte of `STATE_PAUSE` from the wrong place, where there's always 0; but no
machine ever sends anything else, as a player pauses the game by an order.

Three more lie outside the queue:

- **What's on a building's weapon taken off alone.** The construction dialog gives
  an order for it (0x157 with bit 2 and entry -1), and when the weapon has turned round,
  `WeaponChange::own_tick` makes an object of entry -1. The original ends there, and all
  machines of a network game with it, as each carries the order out: its own code run in the
  emulator faults on reading that entry, or, if there's something to read there, on the
  object that wasn't made. A building whose weapon doesn't turn has the same fault in
  `CActive::change_weapon`, by the order itself. The port only takes it off, in both.
  `MOON_TAKE_OFF=TICK` (port/harness/device.cpp) has the harness do it with every
  building of a game: a mission's 15 weapons stay and lose what was on them. Without the
  mends the port crashes at the first, either way.
- **Ready before it has looked.** The original's guest says that it lacks nothing before
  it has compared the host's game with its own files, and one that was ready for
  one map stays so when the host takes another. The port's guest says so only
  once it has looked, at once then, and the host asks again after each change.
- **Left before the host has named it.** A guest that goes back from the session's page
  looks for itself among the players of the host's last state, and leaves the session if it's
  there. In the page's first two ticks it has read none yet, and one without a place on the map
  is never among them. It went back all the same but stayed connected, silent, until the host put it
  out after 45 seconds, and that made the invite no good for anybody. The port's
  guest leaves in any case.

The new host is the hub's to name.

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
- **Files** (`src/transfers.cpp`), if they're sent at all ("The same game"): the parts' sizes and sequence, 128 MB
  at most, and a name that would leave its directory is refused. A file is in the
  player's `Unfinished` directory until all of it is there.

A check that's too strict is as bad as none, so it's tried from both sides.
`tools/orders_check.py` plays games, a person's recorded ones too, and puts every
order of the interface, and every command that computer players, scripts and
buttons give a unit, through the orders' check: none may be refused, and every
type that `src/` makes must be known to it (`make orders-check`). For the kinds that
no game gives, the interface's own functions make each once, with what the
game's player has.

`tools/setup_check.py` tries the pages' checks, and the one of the turns' messages,
with good messages and changed ones, `tools/netplay.py --garbage N` has program N give made-up orders in a real game of
two programs, those that once ended a program first, and
`tools/netplay.py --files N` sends files, whole and changed.

What isn't prevented:

- **Cheating.** An order that the game could give but that isn't fair (another's money
  spent, a player told gone) is carried out, on all machines alike.
- **A host that lies.** It decides, so what it says counts. A machine that lies at a
  takeover can put orders into a turn in another player's name.
- **Another program that says it's this one.** What "The same game" compares is what
  the other side says of itself. It's there for mistakes, not for cheats.
- **Floods.** Nothing limits how many good messages come. Chat is one: a frame lays out
  all lines that came during the last one, so a machine that takes longer for a line than
  the next one takes to come has longer and longer frames, until the flood ends.

### Still open

Found in a review in December 2026 and left for later. A player with a changed program can
end or stop the others' games with them. An honest one comes to none of them, as far as is
known, but the silence: a very bad connection does the same. Until they're mended, **an invite is only for people one trusts**. Somebody
without the invite reaches none of them. Nothing was found by which another player's
program could be made to run code or give out files; that's no proof that there's nothing.

`tools/attack_check.py` and `tools/attack_games.py` show the ones with a name in
brackets, and fail as long as they're there; so they're in no `make` target.

| who | what happens | mend |
|---|---|---|
| a guest | Two orders of 200 KB make a turn larger than a message may be (256 KB). It never arrives: the game stands, and honest guests are put out after 45 seconds (`turn_too_large`, `large-orders`) | a limit for an order, some KB, and one for a turn's sum: the rest goes in the next turn |
| a guest | Orders numbered up to 16,384 ahead are kept for good: 28 messages, 2 MB, keep the host busy for 21 seconds (`orders_kept`) | some dozens ahead, and a limit of waiting orders and bytes for each player |
| a guest | 16 bytes that claim 16,000 orders have all others asked for them again and again: 1.8 MB a second in a game of eight (`orders_that_never_come`) | the same limit, and only a few missing ones asked for at a time |
| a guest | Silent three seconds of every four, it slows the game to a crawl and is never put out | each player's waiting time added up and shown, and the host may put the player out |
| a guest | The order that a player has left (0xae), given for another: that one's things are gone | taken from the machine that decides alone |
| any player, with `moon2510-hub` | A part of a file while the game stands after the host has left makes its sender the one that decides (`place_taken`) | such parts refused while no files are sent, and never a reason to change who decides |
| the host | Its values for the script's variables include the script's state, an index that nobody checks: guests crash as the game starts (`script-state`) | a guest keeps its own first two, and the state is checked |
| the host | Turns up to 16,384 ahead are all kept: 572 MB in a guest (`turns_kept`) | as for orders |

The limits' numbers should come from what real games send (the largest order and turn, the
longest gap), with much room above: a good player with a bad connection must never be
put out by one.

## The same game

Machines stay in step only if they calculate the same from the same.

**The original** compares ids (GUIDs), never what's in the files: its own executable's,
a number built into it, and those of the kind of game's script, the map, its ground
and the computer players' scripts. The host has other players' files as well, their
units' scripts for one. What a guest lacks by id is sent to it. It doesn't look at the
parameters, the models or the units' scripts it has. So two machines can start with a
different balance, or with a map that was changed and kept its id, and part
later without a word.

**The port sends no files** (`moon_sends_files`, port/runtime/samegame.h: off, and only
the test harness turns it on). A host could ask a guest for any file in its
index, which has the player's saved games too, and maps and scripts from strangers would
go through readers that nobody has hardened. A request isn't answered and a file isn't taken, whoever
asks, and the log has a line for it. The page's box for downloads isn't shown.

Instead the host's state begins with sums (SHA-1), and the guest compares them with
its own (port/runtime/samegame.cpp):

| what | of | when it differs |
|---|---|---|
| the program | its sources: `src/`, `port/` without tests and harness (tools/port.py), so Windows and Linux count as the same | the guest leaves |
| the rules | which of the original's faults are mended (docs/PORT.md, "Mended faults") | the guest leaves |
| the parameters | the `.par` files loaded | the guest leaves |
| the units' scripts | all in the index | the guest leaves |
| the models | every `.msh`: a shot starts where its model's muzzle is | the guest leaves |
| the terrains | the tile sets' tables | the guest leaves |
| the map, the kind of game, the computer players' scripts | the files with the host's ids | the guest stays and isn't ready |

A guest that leaves is told why on the menu's page, and tells the others in the list where
players talk. One that lacks the map, or has another under its id, reads there which
map it is, by its title and its file, and that it has to be copied by hand; so does the host. The game's
index is made when the program starts, so it has to be started again after that. If the
host takes another map, the guest can be ready. If it starts, those who aren't are
put out, as in the original, and they're told what they lacked. The program's sum comes first
and is looked at before anything else is read: another version's messages may
look otherwise.

The files that all games have are read once, in 80 ms if the system has them at hand. The
map's and the scripts' take 1.3 ms for each of the host's states, of which there is one every 5 seconds.

`tools/same_check.py` (`make same-check`) plays all of these with three programs, and asks for a saved
game and sends one. With files allowed the same request brings the file, so the
check can fail. The first time it did: the parameters' sum was of nothing, because the game keeps the file's name without its folder.

## That the worlds agree

Every 8th turn each machine sums its world (`port/runtime/worldsum.cpp`): one sum
for each of the four levels (units, buildings, things on the ground, the
players' parts there), and one for what's of no level (the random numbers, the
research, the diplomacy). It's what the replay harness traces. Left out is what
a machine has to itself: the interface, the second random numbers.

A follower sends 36 bytes to the machine that decides, which compares them with
its own of the same turn (`port/runtime/worldcheck.cpp`). When they differ, all
players are told once whose game it is. The tick is in the log. Both machines' logs
get both sums of each level and the last 64 orders. The game goes on: nobody is
put out for it.

A sum takes 0.07 ms in a battle of 2,900 objects,
whose ticks take 6 ms (`MOON_TIME_SUMS=1` tells it for any game of the
harness). With one in every 8 turns that's less than two thousandths of the time.
`tools/netplay.py --cheat N` shows that it's found out: worlds that part at tick
6169 are told at 6175.

Which part of a level isn't the same the sums don't say: compare the
machines' traces for that (`tools/netplay.py`).

## Saved and gone on with

The original can't save a network game: its menu has nothing for it there, and the keys do nothing. The
port's can be saved by the host, for everybody, and gone on with later (#242).

**How it's used**

- The host has "Save" in the game's menu, and the key for a quick save. A guest is told that only
  the host can save. Everybody is told that the game is saved, as in a game alone.
- The game saves itself too, by the settings that there are for a game alone (every 5 minutes, if they
  weren't changed): the host's count. Of these the last three of each game are kept, and at most
  twelve over all games (`KEPT_OF_ALL`): with a new one the oldest goes, of whatever game it is. So a game that wasn't
  played for long can lose the last save that it made by itself. Quick saves are counted in the same way, but separately:
  another three of each game, twelve in all. Those saved by hand stay until they're deleted, or another of the same game
  gets the same title.
- "Continue saved game", on the page for network games, lists what this player has: title, map, time, who
  played, and whether it can be gone on with here. The host opens one as a session, and the others join by
  the invite. The map and the choices are the save's and can't be changed.
- Everybody gets the side back that had their name: a name is all that a player is known by. Somebody else
  gets the next open side. The host can give a side to itself, to a computer player, or leave it open, in the box
  that has the places in any session.
- **A computer takes over a side that's open at the start**, and all are told so. The side keeps its
  units, money and research, and gets one of the computer players' scripts that the game was made with. The next save still has
  the name of who's missing, who gets the side back when they come the next time: the script ends then.
- **Who leaves a running game, or loses the connection, loses all they have**: the original destroys everything of
  theirs (`clear_player_from_level`), and has no computer take over. So such a player gets a side back only from a save
  that was made before. The last ones that the game made by itself are there for that.
- Saves belong to a player's name on a computer, as those of a game alone do. Under another name one hasn't got them.

**How it's done.** The save is an order in the turns (its first byte is 4; `port/runtime/savedplay.cpp`), which only the
machine that decides may give. So it comes to all at the same tick, and each writes its own file as that tick is
over. The files are numbered from 200000 on, where the original's lists don't look. A file is one of the original's
saved games, with two things more behind what the original reads: what it leaves out (`port/runtime/wholesave.cpp`), and a note
(`port/runtime/savenote.cpp`) with the game's id, the tick, the sums of the world, the kind of game, the map, the
players, the mended faults and the file's own SHA-1. The page reads only the notes.

All wait while it's written: 20 to 30 ms in a game of eight with 5,000 objects, less than a tick. For that these saves are packed
less than the original's, with zlib's level 1 instead of 6 (880 KB instead of 620, and half the time). Only the file's header
keeps the usual level: the index packs it again at that level to know where it ends (`NameIndex::add_file`).

### Is a game that's loaded the same as one that played on?

**Not in the original, and now it is.** After a load the original's worlds part within a few ticks. What it
leaves out, or makes anew in another way:

| what | what it did |
|---|---|
| the random numbers | all three start from what the program happens to have |
| the ground, by tile and cell | worked out again from the objects, all at once. In a game it's changed a few tiles at a time, which isn't always the same: how wide the ground is, for one, which the ways found go by |
| the regions that ways are found through | made again, in another order and with other neighbours first |
| the ways under way | a vehicle's route through those regions, and the numbers of the last searches |
| how many ways were looked for lately | says how many may be in the next ticks |
| where things stand | put on the ground as it is by then |
| what a building's gun aims at | gone |
| what a computer's research costs | how fast a weapon fires is written twice, the second time in the cost's place; after a load the cost is whatever was there |
| the clouds | each drifts on by a step at the load, so it rains in other places from then on |
| the objects' numbers | given anew at the load. A network game's orders name objects by them |

The saves of network games have all of that. **Orders under way are lost**: what a player ordered in the last
moment before the save and what wasn't carried out by its tick isn't in it.

Shown with `tools/save_check.py trial`, in which a skirmish of computer players is saved, played on, loaded and played
again, with recordings of people's games (`MOON_SAVE_TRIAL`, port/harness/savetrial.cpp), in which tunnels are dug
and supplies flown, and with `tools/netplay.py --save`, which does it with whole network games and compares
all machines with the game that went on (the numbers are in the pull request).

**A game played alone is saved as before**, and has nothing more in it: the same size, and it goes on after a load
as the original's does.

**Campaigns** weren't followed up, as they can't be played over the network yet (#171). In two early trials, when less
was saved, the worlds were others after 1 tick and after 9. With all that's saved now, four saves in each of two missions
that a person played went on the same for 300 ticks. More wasn't tried, such as a save shortly before a mission's end.

### Does each machine write the same save by itself?

**The same world, not the same bytes.** A file has addresses for its objects' numbers, the time,
the title in the player's language and what the machine's own interface shows. But each machine can go on with its own, Linux and
Windows together, and all have the same worlds from the first tick on. So **nothing is sent**. The host's state names
the game's id, the tick and the world's sums, and each guest looks for its own save with those. One that hasn't got
it, or whose file isn't what its note says, is told so on the page, and the others too: it has to be copied by hand from
another player's computer, which works as any player's file is good for all. Version, mods and map are compared as
before any game ("The same game").

**The mended faults** (`MOON_MENDS`, docs/PORT.md) are the save's, not the machines': the note names those that the game was
begun with, everybody goes on with them, and gets their own back with the next game. So a save still plays the same after
an update that mends more. One with a name that this program doesn't have isn't gone on with, as another version's.

### What a player could learn from a save

Everything. It has the whole world, as every machine has it in lockstep anyway: all units and buildings, everybody's money,
research and orders, and what the fog hides. Loaded in a changed program, or as another side in a session of
one's own, it shows all that. It also lets somebody go back and play a part again knowing what comes. Not
prevented for now: it's cheating of the kind in "What isn't prevented".

**A damaged file** isn't loaded. Its sum is looked at before the session is made and before a guest is ready; and before any
saved game is loaded, also one of a game alone, it's unpacked to its end once, which finds what's cut off or changed by accident
(the original starts to load it, and may end the program in the middle). What the port adds is read with every number
looked at that it goes by, and every count (`Stream::holds`). The log says why a save isn't used, as of any file (docs/PORT.md,
"Damaged files"). `tools/save_check.py damaged` loads copies that are cut off, changed, and changed with their sums
put right. **The original's own part** isn't hardened against a file that somebody made on purpose: one from a stranger
is as good as a stranger's map. Nobody gets one over the network.

### Coming back after a lost connection

The second half of #242 isn't built. What's known for it:

- The state can be a save, from which the world goes on the same. In a game of eight with 5,000 objects it takes 20 to 30 ms
  to write and has 880 KB, some seconds to send for a player with a slow upload (it can be packed to two thirds).
- It has to be sent then, as who was away hasn't got it. A save from another machine is read by the original's loader, which believes
  what's in it. So either that is hardened, or only the host's is taken, whom one trusts already.
- Orders between the save's tick and the turn that who comes back starts with must be kept by the machine that
  decides and sent after it; or the game waits at the save's tick until they have loaded, which is simpler.
- Everything of who's gone is destroyed at once today (`clear_player_from_level`, by order 0xae). That has to wait until the
  others have decided to go on without them, or a computer has to take over then.
- `Turns` takes a player out for good (a bit in every turn). It needs the opposite: a player in again from a turn on, with
  the numbers of its orders begun anew.
- The hub lets a player in again by the same invite, if nobody was put out since, but as a new one with a new number. So who
  comes back is known by the name alone; something that only that player's machine has should tell.
- A side that a computer plays is given back already as a save is gone on with (`give_player`); in a running game that would have to be an order.

## Several maps in one game

The engine has room for four levels, and the campaigns use them. A network game
of several maps isn't built. One turn queue would serve all levels. What
stands in its way, read in the code and not tried:

- **A command doesn't name its level.** `GameInterface::command_received` gives it
  to the player's part in level 0 (`part_in(0)`), whatever level its units are
  in. The message has room for it: the bytes between its fields.
- **The session's state names one map.** `SessionSettings` has the ids of the
  kind, the map and the map's terrain at places 0, 1 and 2 of its list. A
  description, an invite and a start of the port's own give the maps as a
  list with a count.
- **The level shown isn't the same on all machines.** `g_current_level` is the
  level being worked on. `tick_world` sets it for each level in turn, but
  leaves it at the one shown (`current_view_level`) at its end, and the next
  tick calls `save_last_when_due`, `age_search_budgets`, each player's `tick` and
  `tick_campaign` before it sets it again; the turns' orders are carried out then
  too. What these read by `g_current_level` would differ between machines. With
  one level it can't. What an order can reach reads it in the ways' bounds
  (`src/regionways.cpp`), the ground under a site (`src/site.cpp`), `src/unitroot.cpp`,
  `src/objects.cpp` and `src/steps.cpp`; which of them it comes to by itself, and not a
  tick later, hasn't been followed. Setting the level to the unit's own before
  each order would settle that. The sums of the world cover all four levels.
- The world's code compares `g_map_level`, the level on the small map, with
  `g_current_level` in `src/bridgework.cpp`, `src/levelground.cpp` and
  `src/scenery.cpp`, but only to draw that map again: harmless.
- `src/console_commands.cpp` changes the world for the part shown
  (`g_interface->get_part()`), on this machine only. Whether a network game keeps
  those commands out isn't looked at yet.
