// The game's side of a network game's connection (port/net/session.cpp), as the
// port's start and its menus use it. What the game itself asks of the
// connection is src/network.h and src/turntransport.h.
#ifndef MOON_NET_SESSION_H
#define MOON_NET_SESSION_H

// A session made, listening at an address, or joined by an invite, with the name of
// the player whose file is read. The session's page can be shown after it
// (show_menu_page, 0x86 the host's, 0x87 a guest's). 0: why not is
// moon_session_error's
int moon_session_host(const char *listen);
int moon_session_join(const char *invite);
// What the others need to join, as the host has it now, copied: its length, 0 without a session
// (as good as a key to the session: for the player's eyes, never for the log)
int moon_session_invite(char *invite, int size);
const char *moon_session_error();

// Each frame, on the main thread: a session asked for on the command's line begun
// once there's a menu, and a player told why a session has ended
void moon_net_frame();
// What's asked for on the command's line, and where the invite of a session made so
// is shown
extern void (*moon_invite_to)(const char *invite);
void moon_session_ask(const char *listen, const char *invite, const char *name);

#endif
