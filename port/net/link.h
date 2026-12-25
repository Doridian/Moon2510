// The connection between the programs of a network game, as the game asks for
// it (docs/NETPLAY.md, "The seam"). Two stand behind it: the hub's
// (port/net/hub) and the tests' (port/net/testlink.cpp), one of them linked.
//
// Every program talks to one hub, which passes messages on, numbers the players
// and says who the host is. There's one session a program at a time.
//
// What holds for all of these functions:
// - They may be called from any thread, several at once. Only link_host and
//   link_join wait for the network (15 seconds at most); the others return at
//   once, whatever the network does.
// - They never call the game. They leave the FPU's control word, the signals'
//   handlers and the signals' mask of the caller's thread as they were.
// - Texts are UTF-8. Those given end with a 0. Those got in a buffer have no 0
//   behind them: their length is the size.
// - Nothing that comes is trusted: a size beyond the limits below, a player that
//   isn't there or bytes that make no sense end the connection they came by, or
//   are dropped, and never reach the game. What a message says is the
//   game's to check: a peer can send any bytes.
#ifndef MOON_NET_LINK_H
#define MOON_NET_LINK_H

#ifdef __cplusplus
extern "C" {
#endif

// The most of each, in bytes (texts: without the 0). More is refused by the one
// who sends it, and again by the hub
enum {
    LINK_PLAYERS_MOST = 16,             // players in a session
    LINK_MESSAGE_MOST = 0x40000,        // a message
    LINK_DATA_MOST = 256,               // a player's data
    LINK_DESCRIPTION_MOST = 0x1000,     // the session's description
    LINK_CHAT_MOST = 1024,              // a line of chat
    LINK_NAME_MOST = 64,                // a player's name
    LINK_INVITE_MOST = 512              // an invite
};

// A player's number is 1 or more. The hub gives them out rising, and never one
// twice in a session. -1 is all the others, 0 nobody.
enum { LINK_ALL = -1 };

// What happened. Fields not named with a kind are 0.
typedef struct {
    int kind;                           // LINK_*
    int player;
    int size;                           // how many bytes it has for the buffer
    int value;
} LinkEvent;

enum {
    // Nothing (link_next gave 0)
    LINK_NOTHING = 0,
    // A message of `player`'s, for this program or for all: `size` bytes, 1 or
    // more. `value`: 1 it was sent surely, 0 not
    LINK_MESSAGE = 1,
    // `player` is in the session; the bytes are its name. Never for oneself
    LINK_CAME = 2,
    // `player` isn't any more. `value`: 1 it left (link_close), 2 the host put
    // it out, 3 its connection was lost. Never for oneself
    LINK_GONE = 3,
    // `player` has set its data: the bytes are it. Never for oneself
    LINK_DATA = 4,
    // `player` is the host from now on, since the one before is gone. All are
    // told, the new host itself too. Not told at the start: link_host_player
    // knows
    LINK_HOST_NOW = 5,
    // A line of chat of `player`'s: the bytes are it
    LINK_CHAT = 6,
    // A sure message of this program's to `player` (LINK_ALL: to all) is done
    // with. `value`: its number, when the hub has written it to everyone it was
    // for who's still there; less its number, when it was cancelled, or the
    // one it was for is gone. Exactly one for each sure message that link_send
    // gave a number, unless LINK_LOST comes first. Whether the games there have
    // read it, this doesn't say. The next part of a file waits for it, so that
    // the hub needn't keep more than one
    LINK_SENT = 7,
    // This program isn't in the session any more. `value`: 1 the connection was
    // lost, 2 the host put it out, 3 the hub has ended the session. It's the
    // last: after it link_next gives 0 and link_send 0, until link_close
    LINK_LOST = 8,
    // The invite is another from now on, and those before are no good: the bytes
    // are the new one, as link_host gives it. To the host only: when it has put a
    // player out, who knew the one before; when a hub that runs by itself has
    // renewed its certificate; and to a player that becomes the host
    LINK_INVITE = 9
};

// The order of what link_next gives:
// - Everything but the unsure messages comes in the order the hub had it, the
//   same for all players: sure messages, LINK_CAME, LINK_GONE, LINK_DATA,
//   LINK_HOST_NOW, LINK_CHAT. (LINK_INVITE too, for the host.) What one sends itself it isn't given; LINK_SENT has
//   no place in this order.
// - An unsure message may be lost, come late, or in another order. Never twice,
//   never in part.
// - Nothing of a player's, unsure messages too, comes before its LINK_CAME or
//   after its LINK_GONE.
// - The host's LINK_GONE is followed by LINK_HOST_NOW, with nothing of any
//   player's between them. The new host is the one with the lowest number.
// - After link_join the first are a LINK_CAME for each player that was there,
//   rising, each followed by its LINK_DATA if it has set any.

// A session made, this player the first in it and its host. `listen` is where the
// hub listens, an address and a port ("127.0.0.1:2510", "[::1]:0": any port
// that's free). `invite` gets the text the others need for link_join, with a 0
// after it: printable ASCII without blanks. 1, or 0 and link_error: it can't
// listen there, the invite has no room, there's a session already
int link_host(const char *listen, const char *name, char *invite, int invite_size);

// The session of an invite joined. The first player in a hub that runs by itself
// is the host, so link_host_player may be this one after link_join too. 1, or 0
// and link_error: the invite is wrong, nobody answers, the hub's certificate
// isn't the invite's, the session is full, there's a session already
int link_join(const char *invite, const char *name);

// This player's number and the host's, 0 without a session (LINK_LOST's coming
// changes neither; link_close does). The host's, the players' data and the
// description are as of the last event link_next gave: a new host is the host
// once its LINK_HOST_NOW has been taken
int link_own_player(void);
int link_host_player(void);

// A message to a player or to LINK_ALL, 1 to LINK_MESSAGE_MOST bytes, copied before
// this returns. `sure`: 1 it arrives, in order; 0 it may be lost, and is
// if it hasn't left after two seconds. Its number, 1 or more, never one twice in
// a session; 0 if it's refused: a size beyond the limits, a player that's
// this one or isn't there, no session, or too much waiting (LINK_WAITING_MOST
// bytes of sure messages; for unsure ones the library may do so sooner).
// To LINK_ALL with nobody there is fine: it's done with at once
enum { LINK_WAITING_MOST = 0x1000000 };
int link_send(int to, const void *data, int size, int sure);

// A sure message cancelled: 1 if it hadn't left yet and won't arrive, 0 if it has
// or isn't known. LINK_SENT comes either way
int link_cancel(int message);

// How many of link_send's messages haven't left this program yet, both kinds. The
// game leaves unsure messages out above a few
int link_waiting(void);

// The next thing that happened: 1, the event and its bytes in the buffer. 0:
// nothing did, and the event is LINK_NOTHING. -1: the bytes don't fit in
// `size`; the event is filled in, its `size` what's needed, the buffer isn't
// touched, and the event stays the next one
int link_next(LinkEvent *event, void *buffer, int size);

// This player's data, up to LINK_DATA_MOST bytes, told to all, and to those
// who come later: 1, or 0 when refused
int link_set_data(const void *data, int size);
// A player's data, this one's own too: how many bytes it has, 0 for none or
// no such player. They're only put in the buffer if they fit
int link_player_data(int player, void *buffer, int size);

// A player put out, by the host only: 1, or 0 when refused. LINK_GONE follows, and
// for that player LINK_LOST
int link_put_out(int player);

// A line of chat to a player or to LINK_ALL, 1 to LINK_CHAT_MOST bytes and the 0.
// It arrives, in order. 1, or 0 when refused
int link_chat(int to, const char *text);

// The session's description, by the host only: bytes of the game's, up to
// LINK_DESCRIPTION_MOST, which the hub gives to all in the session and to any
// who ask before joining. 1, or 0 when refused. No event tells of it
int link_describe(const void *data, int size);
// The description: how many bytes it has, 0 for none. They're only put in the buffer
// if they fit
int link_description(void *buffer, int size);

// The session left, if there's one, and everything of it forgotten: events not
// taken, messages waiting. What was sent surely before still goes, for a
// second at most (this doesn't wait for it, unless the program's end would stop
// it). A program that made the session with link_host takes the hub with it: the
// others get LINK_LOST, 3. link_host and link_join can be called again
void link_close(void);

// What went wrong with this thread's last call that gave 0, in English, for the log and
// the player. Never null; good until the thread's next call
const char *link_error(void);

#ifdef __cplusplus
}
#endif

#endif
