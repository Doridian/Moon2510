// The levels, the players and the game put in their places and destroyed
// (src/levels.cpp)
#ifndef E2150_LEVELS_H
#define E2150_LEVELS_H

#include "player.h"

class Class_00730f90;

extern "C" Class_0073a940 *DAT_00767abc;    // the current level
extern "C" RECT DAT_00767a58;               // the levels' edges, all of them within

extern "C" int FUN_00468ec0();              // whether a level is read or written alone
extern "C" int FUN_00468ed0();              // its index in DAT_00767aac
extern "C" int __stdcall FUN_00468ee0(Class_00730a1c *player);
extern "C" int __stdcall FUN_00469000(Class_0073a940 *level, int index, int number);
extern "C" int __stdcall FUN_004691d0(Class_0073a940 *level, int a);
extern "C" Class_0073a940 *__stdcall FUN_00469320(int x, int y);
extern "C" Class_00730a1c *__stdcall FUN_00469510(int number, int race, int kind, int b, int c,
                                                  const char *name);
extern "C" Class_00730f90 *__stdcall FUN_004695b0(Class_00730a1c *player, int level);
extern "C" void FUN_00469920();
extern "C" void __stdcall FUN_00469930(int time);

#endif
