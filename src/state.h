// The game's state (DAT_00745420): 0 a campaign, 1 and 2 a game started from
// the dialogs, 3 the editor, 4 no game, 5 before the first; its changes, and
// the levels, players and games made, as the game has them inline
#ifndef E2150_STATE_H
#define E2150_STATE_H

#include <windows.h>
#include "player.h"
#include "game.h"
#include "mission.h"
#include "levels.h"
#include "mapview.h"
#include "counted.h"
#include "globals.h"

extern "C" int DAT_00745420;
extern "C" int DAT_009dcd60;            // 1 below state 4
extern "C" int DAT_00740f18;
extern "C" int DAT_00740f20;

// What the money, the time and three others are divided by: the terrain's, or
// a game's defaults
extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
extern "C" int DAT_0074112c;
extern "C" int DAT_00748e98;
extern "C" int DAT_00748e9c;

extern "C" int __stdcall FUN_0040af20(int run);     // the tick thread stopped (0), or started
extern "C" void __stdcall FUN_0040b260(int rate);
extern "C" void __stdcall FUN_0040b2c0(int a, int b);
extern "C" void FUN_00414210();
extern "C" void FUN_0054bf50();
extern "C" void FUN_00553750();
extern "C" int FUN_00571090();
extern "C" void __stdcall FUN_005d8fd0(Class_00730a1c *player);
extern "C" void __stdcall FUN_005d9090(Class_00730a1c *player);
extern "C" void FUN_005f01c0();
extern "C" void FUN_005fca60();
extern "C" int __stdcall FUN_006589d0(Class_0073a940 *level);
extern "C" void __stdcall FUN_00658c30(Class_0073a940 *level);
extern "C" int __stdcall FUN_00658e90(int state, int a);
extern "C" void __stdcall FUN_00697de0(int state);

// A handle that closes itself
struct Type_004639c0 {
    __forceinline void close()
    {
        HANDLE handle = field_0;
        if (handle) {
            field_0 = 0;
            CloseHandle(handle);
        }
    }
    void FUN_004639c0(int set);         // an event set or reset

    HANDLE field_0;
};

extern "C" Type_004639c0 DAT_00759f24;

static __forceinline void destroy_game()
{
    if (DAT_00767a68) {
        DAT_00767a68->FUN_006ef080(1);
        DAT_00767a68 = 0;
    }
}

// Which of its two small functions a change of state calls; the others are
// inline
enum {
    CALLS_NONE = 0,
    CALLS_DESTROY = 1,                  // 0x468fd0, the game destroyed
    CALLS_EVENT = 2                     // 0x4639c0, the event set
};

// Everything of a game destroyed
static __forceinline void destroy_all(int calls)
{
    FUN_00553750();
    FUN_0054bf50();
    FUN_00569460();
    FUN_004691d0(0, 1);
    FUN_00468ee0(0);
    if (calls & CALLS_DESTROY)
        FUN_00468fd0(0);
    else
        destroy_game();
    FUN_00571090();
    FUN_00414210();
}

// The game's state entered: from 4 up, everything of a game destroyed
static __forceinline void enter(int state, int calls)
{
    if (state >= 4)
        destroy_all(calls);
    DAT_00767a50 = state == 3 ? 0x2000 : 0x1800;
    FUN_00658e90(state, 1);
    DAT_009dcd60 = state < 4;
    FUN_00697de0(state);
    if (calls & CALLS_EVENT)
        DAT_00759f24.FUN_004639c0(1);
    else
        SetEvent(DAT_00759f24.field_0);
    if (state == 4)
        FUN_005f01c0();
    FUN_0040b2c0(DAT_00740f18, state == 2 ? 1 : 5);
    FUN_0040af20(state <= 3);
}

static __forceinline void change(int state, int calls)
{
    if (DAT_00745420 != state) {
        enter(state, calls);
        DAT_00745420 = state;
    }
}

// No game
static __forceinline void leave()
{
    if (DAT_00745420 != 4) {
        FUN_00469b20(4);
        DAT_00745420 = 4;
    }
}

// 0x560c60 for a level, or all of them until one returns 0
static __forceinline int each_level(Class_0073a940 *level, int a)
{
    Class_0073a940 *current = DAT_00767abc;
    int done = 0;
    for (int i = 0; i < 4; i++) {
        if ((DAT_00767aac[i] == level && level) || (!level && DAT_00767aac[i])) {
            DAT_00767abc = DAT_00767aac[i];
            if (!DAT_00767abc->FUN_00560c60(a)) {
                break;
            }
            done = 1;
        }
    }
    DAT_00767abc = current;
    return done;
}

// A flat level of a size made in the surface's place; 0 if it couldn't be,
// and the state is 4 then
static __forceinline Class_0073a940 *flat_level(int width, int height, int calls)
{
    int state = DAT_00745420;
    FUN_004691d0(0, 1);
    Class_0073a940 *level = (Class_0073a940 *)FUN_006f32e0(sizeof(Class_0073a940));
    level = level ? level->FUN_0055bae0(0, 0) : 0;
    if (!level->FUN_0055c5d0(width, height, 0, 0)) {
        if (calls & CALLS_EVENT)
            leave();
        else
            change(4, calls);
        return 0;
    }
    FUN_00469000(level, 0, -1);
    each_level(level, 1);
    if (state == 3)
        change(3, calls);
    return level;
}

// A player told of the levels, and shown on the map view if none is
static __forceinline void put_in(Class_00730a1c *player)
{
    FUN_005d9090(player);
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            DAT_00767aac[i]->FUN_0055d300(player);
    if (!DAT_009d08c8)
        FUN_00569bb0(player);
}

// How many levels there are
static __forceinline int count_levels()
{
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            count++;
    return count;
}

// A player made, by its number, and put in (by 0x469a00, or inline); 0 if it
// couldn't be
static __forceinline Class_00730a1c *make_player(int number, int colour, int race, int kind, int b,
                                                 int c, const WCHAR *name, bool called)
{
    Class_00730a1c *player = (Class_00730a1c *)FUN_006f32e0(sizeof(Class_00730a1c));
    player = player ? player->FUN_0046b990() : 0;
    if (!player->FUN_0046ce50(1 << number, colour, race, (kind == 16) + 1, b, name))
        return 0;
    DAT_00767a6c[player->field_34] = player;
    if (called)
        FUN_00469a00(player);
    else
        put_in(player);
    player->field_50 = c;
    return player;
}

// A game made for a player's part in a level
static __forceinline Class_00730f90 *make_game(Class_00730a1c *player, int level)
{
    Class_00730f90 *game = (Class_00730f90 *)FUN_006f32e0(sizeof(Class_00730f90));
    game = game ? game->FUN_0047b4b0() : 0;
    if (!DAT_00767a68)
        DAT_00767a68 = game;
    game->FUN_0047d650(player->FUN_0046ded0(level));
    game->FUN_006ffb70();
    FUN_00569bb0(player);
    return game;
}

#endif
