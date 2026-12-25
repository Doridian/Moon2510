// What other machines sent, looked through before the game reads it. The
// original believes all of it (docs/NETPLAY.md, "What's checked").
#ifndef MOON_RECEIVED_H
#define MOON_RECEIVED_H

#include <windows.h>

// Whether a message for the turns' queue is one that it can read
// (turncheck.cpp). With the turns' mutex held
bool moon_turn_message_is_good(const BYTE *message, DWORD size, DWORD from);

// Whether a player's order is one that the game gives, whose numbers are of
// things there can be (ordercheck.cpp). By the world and the order alone, so
// that all machines find the same
bool moon_order_is_good(const BYTE *order, int size, int player);

// The setup before a game (setupcheck.cpp): what a guest sent the host, and the
// host's state as a guest has it. `scripts`: how many scripts of
// computer players the first state had, or -1 if this is the first
bool moon_guest_message_is_good(const BYTE *message, int size, int player);
bool moon_host_state_is_good(const BYTE *state, int size, int scripts);
// Whether a file's name, joined to a directory, stays inside it
bool moon_path_stays_inside(const char *path);

#endif
