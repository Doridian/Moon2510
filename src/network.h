// What the game asks of the machines' connection: DirectPlay's in the
// original, which isn't ported, so a connector of ours goes behind this
// (docs/SUBSYSTEMS.md, "The DirectPlay seam"). Players and transfers have
// numbers the connection gives.
#ifndef E2150_NETWORK_H
#define E2150_NETWORK_H

// A message to all the others, in full and in order: 0 if the session's lost
extern "C" int __stdcall FUN_00696a20(const void *data, int size);
// The next message come put in a buffer: its size, more than there's room for
// if it isn't put there, or 0 if the session's lost. From any player, or from
// one by its index
extern "C" int __stdcall FUN_00696a70(void *buffer, int size);
extern "C" int __stdcall FUN_006969b0(int player, void *buffer, int size);
// A player, by its index, put out of the session
extern "C" int __stdcall FUN_00696f40(int player);
// The files between them (src/transfers.cpp, over src/turnlink.h).
// A file, by its id, sent to a player, by its index: the transfer's number
extern "C" int __stdcall FUN_00697020(const GUID *id, int player);
// A file from another player awaited under a transfer's number, by a name or 0
extern "C" int __stdcall FUN_006974e0(int transfer, int player, const char *name);
// A transfer to or from a player given up
extern "C" int __stdcall FUN_00697ce0(int transfer, int player);
// A transfer to another player stopped, which is told of it
extern "C" int __stdcall FUN_006972a0(int transfer);

// The session's own description, as the others see it: read into a buffer, its
// size, and set
extern "C" int __stdcall FUN_00696c90(BYTE *buffer, int size);
extern "C" int __stdcall FUN_00696ad0(const BYTE *buffer, int size);
// And one found, from its text to the buffer: its size
extern "C" int __stdcall FUN_00696ea0(const char *text, BYTE *buffer, int size);
// The matchmaker's: told a line, a list's file told for the session, and
// the session's place at it given up
extern "C" void __stdcall FUN_00685330(const char *line);
extern "C" void __stdcall FUN_006954b0(int a);
extern "C" void __cdecl FUN_00695d60();
// What's known of a player, by its number, in bits (NETWORK_HOST: it's the
// host): 0 when the connection has said so. The game asks DirectPlay itself.
enum { NETWORK_HOST = 0x100 };
#ifdef PORT
int network_player_flags(int player, DWORD *flags);
#else
#include <dplay.h>
extern "C" IDirectPlay3 *DAT_00a3ea00;  // the session (an IDirectPlay4A, which is one)
static __forceinline int network_player_flags(int player, DWORD *flags)
{
    return DAT_00a3ea00->GetPlayerFlags(player, flags);
}
#endif

// What it tells the game, which the menu's pages look at with DAT_00a3e9b4 held
extern "C" HANDLE DAT_00a3e9b4;         // a semaphore of one
extern "C" int DAT_00a3e9dc;            // the players or what they've chosen changed
extern "C" unsigned __int64 DAT_00a3e9e0;   // when the host was last heard of
extern "C" int DAT_00a3ea14;            // this machine's player

#endif
