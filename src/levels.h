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
extern "C" SavedRect g_all_level_edges;              // the levels' edges, all of them within

extern "C" PartStatisticsArray g_mission_records;  // the records of a mission's players: emptied
                                        // as a level is put in

extern "C" int is_one_level_file();         // whether a level is read or written alone
extern "C" int one_level_index();           // its index in g_levels
extern "C" int __stdcall destroy_player(Player *player);
extern "C" int __stdcall FUN_00468fd0(int a);         // the game destroyed
extern "C" int __stdcall FUN_00469000(Level *level, int index, int number);
extern "C" int __stdcall FUN_004691d0(Level *level, int everything_goes);
extern "C" Level *__stdcall level_at_tile(int x, int y);
extern "C" Player *__stdcall FUN_00469510(int number, int colour, int race, int kind, int shown,
                                          int outlives_level, const WCHAR *name);
extern "C" GameInterface *__stdcall FUN_004695b0(Player *player, int level);
extern "C" void FUN_00469920();
extern "C" void __stdcall FUN_00469930(int time);
extern "C" void __stdcall FUN_00469a00(Player *player);             // a player put in
extern "C" void __stdcall enter_game_state(int state);  // the state entered (src/state.h)

#endif
