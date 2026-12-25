// What the setup of a network game asks of the machines' connection:
// DirectPlay's in the original, which isn't ported, so a connector of ours goes
// behind this (port/net/session.cpp; docs/SUBSYSTEMS.md, "The DirectPlay
// seam"). Players and transfers have numbers the connection gives.
#ifndef E2150_NETWORK_H
#define E2150_NETWORK_H

#include "turntransport.h"

// A message to all the others, in full and in order: 0 if the session's lost
extern "C" int __stdcall send_to_others(const void *data, int size);
// The next message come put in a buffer: its size, more than there's room for
// if it isn't put there, or 0 if the session's lost. From any player, or from
// one by its index
extern "C" int __stdcall next_setup_message(void *buffer, int size);
extern "C" int __stdcall next_setup_message_of(int player, void *buffer, int size);
// A player, by its index, put out of the session
extern "C" int __stdcall put_player_out(int player);
// The files between them (src/transfers.cpp, over src/turnlink.h).
// A file, by its id, sent to a player, by its index: the transfer's number
extern "C" int __stdcall send_file_to_player(const GUID *id, int player);
// A file from another player awaited under a transfer's number, by a name or 0
extern "C" int __stdcall await_file(int transfer, int player, const char *name);
// A transfer to or from a player given up
extern "C" int __stdcall give_up_transfer(int transfer, int player);
// A transfer that waits to begin is sent from now on: the other player wants it
extern "C" int __stdcall begin_transfer(int transfer);

// The session's own description, as the others see it: read into a buffer, its
// size, and set
extern "C" int __stdcall read_session_description(BYTE *buffer, int size);
extern "C" int __stdcall set_session_description(const BYTE *buffer, int size);
// And one found, from its text to the buffer: its size
extern "C" int __stdcall read_found_session_description(const char *text, BYTE *buffer, int size);
// The online lobby's: told a line; told that the session's game begins (0) or
// goes on (1); and its page closed as the setup is left
extern "C" void __stdcall send_lobby_line(const char *line);
extern "C" void __stdcall tell_lobby_of_game(int goes_on);
extern "C" void __cdecl tell_matchmaker_left();

// What's known of a player, by its number, in bits (NETWORK_HOST: it's the
// host): 0 when the connection has said so. The game asks the transport itself.
enum { NETWORK_HOST = 0x100 };
static __forceinline int network_player_flags(int player, DWORD *flags)
{
    return g_turn_transport->GetPlayerFlags(player, flags);
}

// What it tells the game, which the menu's pages look at with g_turns_mutex held
extern "C" HANDLE g_turns_mutex;        // a semaphore of one
extern "C" int g_players_changed;       // the players or what they've chosen changed
extern "C" unsigned __int64 g_host_last_heard;  // when the host was last heard of
extern "C" int g_own_player;            // this machine's player

#endif
