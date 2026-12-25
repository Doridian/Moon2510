// What other machines sent, looked through before the game reads it. The
// original believes all of it (docs/NETPLAY.md, "What's checked").
#ifndef MOON_RECEIVED_H
#define MOON_RECEIVED_H

#include <windows.h>

// Told for each one that's refused: a line in the log for the first ones, and
// after them only in what's kept for a fault (refused.cpp)
void moon_refused(const char *format, ...) __attribute__((format(printf, 1, 2)));

// Whether a message for the turns' queue is one that it can read
// (turncheck.cpp). With the turns' mutex held
bool moon_turn_message_is_good(const BYTE *message, DWORD size, DWORD from);

// Whether a player's order is one that the game gives, whose numbers are of
// things there can be (ordercheck.cpp). By the world and the order alone, so
// that all machines find the same
bool moon_order_is_good(const BYTE *order, int size, int player);
const char *moon_wrong_in_order(const BYTE *order, int size, int player);   // the reason, or 0

// The setup before a game (setupcheck.cpp): what a guest sent the host, and the
// host's state as a guest has it. `scripts`: how many scripts of
// computer players the first state had, or -1 if this is the first
bool moon_guest_message_is_good(const BYTE *message, int size, int player);
bool moon_host_state_is_good(const BYTE *state, int size, int scripts);
// Whether a file's name, joined to a directory, stays inside it
bool moon_path_stays_inside(const char *path);

#endif
