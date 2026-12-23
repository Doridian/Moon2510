// What the game asks of the machines' connection: DirectPlay's in the
// original, which isn't ported, so a connector of ours goes behind this
// (docs/SUBSYSTEMS.md, "The DirectPlay seam"). Players and transfers have
// numbers the connection gives.
#ifndef E2150_NETWORK_H
#define E2150_NETWORK_H

// A message to all the others, in full and in order: 0 if the session's lost
extern "C" int __stdcall FUN_00696a20(const void *data, int size);
// A file from another player awaited under a transfer's number, by a name or 0
extern "C" int __stdcall FUN_006974e0(int transfer, int player, const char *name);
// A transfer to or from a player given up
extern "C" int __stdcall FUN_00697ce0(int transfer, int player);
// A transfer to another player stopped, which is told of it
extern "C" int __stdcall FUN_006972a0(int transfer);

// What it tells the game, which the menu's pages look at with DAT_00a3e9b4 held
extern "C" HANDLE DAT_00a3e9b4;         // a semaphore of one
extern "C" int DAT_00a3e9dc;            // the players or what they've chosen changed
extern "C" unsigned __int64 DAT_00a3e9e0;   // when the host was last heard of
extern "C" int DAT_00a3ea14;            // this machine's player

#endif
