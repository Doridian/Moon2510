// The levels, the players and the game put in their places and destroyed
// (src/levels.cpp)
#ifndef E2150_LEVELS_H
#define E2150_LEVELS_H

#include "player.h"
#include "part.h"
#include "string.h"
#include "position.h"

class GameInterface;

extern "C" Level *g_current_level;          // the current level
extern "C" SavedRect DAT_00767a58;                   // the levels' edges, all of them within

extern "C" Class_00730970 DAT_00767a38;    // the records of a mission's players: emptied
                                        // as a level is put in

extern "C" int FUN_00468ec0();              // whether a level is read or written alone
extern "C" int FUN_00468ed0();              // its index in g_levels
extern "C" int __stdcall FUN_00468ee0(Player *player);
extern "C" int __stdcall FUN_00468fd0(int a);         // the game destroyed
extern "C" int __stdcall FUN_00469000(Level *level, int index, int number);
extern "C" int __stdcall FUN_004691d0(Level *level, int a);
extern "C" Level *__stdcall FUN_00469320(int x, int y);
extern "C" Player *__stdcall FUN_00469510(int number, int colour, int race, int kind, int b, int c,
                                          const WCHAR *name);
extern "C" GameInterface *__stdcall FUN_004695b0(Player *player, int level);
extern "C" void FUN_00469920();
extern "C" void __stdcall FUN_00469930(int time);
extern "C" void __stdcall FUN_00469a00(Player *player);             // a player put in
extern "C" void __stdcall FUN_00469b20(int state);  // the state entered (src/state.h)

#endif
