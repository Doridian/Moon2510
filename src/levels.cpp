// The levels, the players and the game: made, put in their places and
// destroyed (0x468ec0 to 0x469b20)
#include <windows.h>
#include "player.h"
#include "game.h"
#include "levels.h"
#include "mission.h"
#include "view.h"
#include "mapview.h"

// The object at DAT_00767a38: only the function 0x469000 calls is known
class Type_0046abb0 {
public:
    int FUN_0046abb0(int a, int b, int c);
};

extern "C" Type_0046abb0 DAT_00767a38;
extern "C" int DAT_00767a2c;
extern "C" int DAT_00767b28;
extern "C" int DAT_00767b2c;
extern "C" int DAT_00767b30;
extern "C" int DAT_00767b34;
extern "C" int DAT_00740f18;
extern "C" int DAT_00740f20;
extern "C" int DAT_00745420;                // the game's state
extern "C" int DAT_009dcd60;                // 1 below state 4
extern "C" HANDLE DAT_00759f24;

extern "C" void __stdcall FUN_0040af20(int a);
extern "C" void __stdcall FUN_0040b260(int rate);
extern "C" void __stdcall FUN_0040b2c0(int a, int b);
extern "C" void FUN_00414210();
extern "C" void FUN_0054bf50();
extern "C" void FUN_00553750();
extern "C" void FUN_00571090();
extern "C" int __stdcall FUN_005d8fd0(Class_00730a1c *player);
extern "C" int __stdcall FUN_005d9090(Class_00730a1c *player);
extern "C" void FUN_005f01c0();
extern "C" void FUN_005fca60();
extern "C" int __stdcall FUN_006589d0(Class_0073a940 *level);
extern "C" void __stdcall FUN_00658c30(Class_0073a940 *level);
extern "C" int __stdcall FUN_00658e90(int state, int a);
extern "C" int __stdcall FUN_00697de0(int state);

extern "C" int FUN_00468ec0()
{
    return DAT_00767b28;
}

extern "C" int FUN_00468ed0()
{
    return DAT_00767a2c;
}

// What's told that a player is going
static __forceinline void take_out(Class_00730a1c *player)
{
    if (DAT_009d08c8 == player)
        FUN_00569c70(player);
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            DAT_00767aac[i]->FUN_0055d320(player);
    FUN_005d8fd0(player);
}

// A player destroyed, or all of them
extern "C" int __stdcall FUN_00468ee0(Class_00730a1c *player)
{
    if (!player) {
        for (int i = 0; i < 16; i++) {
            Class_00730a1c *each = DAT_00767a6c[i];
            if (each) {
                take_out(each);
                if (DAT_00767a6c[i])
                    DAT_00767a6c[i]->FUN_0046bc90(1);
                DAT_00767a6c[i] = 0;
            }
        }
        return 1;
    }
    int number = player->field_34;
    Class_00730a1c *found = DAT_00767a6c[number];
    if (found != player)
        return 0;
    take_out(found);
    if (DAT_00767a6c[number])
        DAT_00767a6c[number]->FUN_0046bc90(1);
    DAT_00767a6c[number] = 0;
    return 1;
}

// The game destroyed
extern "C" int __stdcall FUN_00468fd0(int)
{
    if (!DAT_00767a68)
        return 0;
    DAT_00767a68->FUN_006ef080(1);
    DAT_00767a68 = 0;
    return 1;
}

// A level put in its place, if that's free and its edges are whole cells of
// 16 tiles within the map; the players and the game are told. number is the
// player told apart from the others, for any but the surface
extern "C" int __stdcall FUN_00469000(Class_0073a940 *level, int index, int number)
{
    DAT_00767b34 = 1;
    DAT_00767a38.FUN_0046abb0(0, -1, 1);
    DAT_00767b2c = 0;
    DAT_00767b30 = 0;
    if (DAT_00767aac[index])
        return 0;
    RECT whole = level->field_8;
    if (whole.left < 0 || whole.right > 256 || whole.top < 0 || whole.bottom > 256
        || (whole.left & 15) || (whole.right & 15) || (whole.top & 15) || (whole.bottom & 15))
        return 0;
    RECT edges = level->field_8;
    int i;
    for (i = 0; i < 4; i++) {
        if (DAT_00767aac[i]) {
            RECT other = DAT_00767aac[i]->field_8;
            if (other.left < edges.left)
                edges.left = other.left;
            if (other.right > edges.right)
                edges.right = other.right;
            if (other.top < edges.top)
                edges.top = other.top;
            if (other.bottom > edges.bottom)
                edges.bottom = other.bottom;
        }
    }
    DAT_00767a58 = edges;
    DAT_00767aac[index] = level;
    DAT_00767abc = level;
    int told = index ? number : -1;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->FUN_0046d030(level, told < 0 ? 0 : i == told ? 1 : 2);
    if (DAT_00767a68)
        DAT_00767a68->FUN_0047d950(level);
    FUN_006589d0(level);
    if (!DAT_009d08c4)
        FUN_00569ad0(level);
    level->FUN_00561440();
    return 1;
}

extern "C" void __stdcall FUN_00469980(Class_0073a940 *level, int a);

// A level destroyed, or all of them; the current one is what it was, or the
// last there is
extern "C" int __stdcall FUN_004691d0(Class_0073a940 *level, int a)
{
    Class_0073a940 *current = DAT_00767abc;
    int done = 0;
    int i;
    for (i = 0; i < 4; i++) {
        Class_0073a940 *each = DAT_00767aac[i];
        if ((each == level && level) || (!level && each)) {
            DAT_00767abc = each;
            each->FUN_00561450();
            FUN_00469980(DAT_00767aac[i], a);
            DAT_00767abc = DAT_00767aac[i];
            DAT_00767abc->FUN_0055cdb0();
            if (DAT_00767aac[i])
                DAT_00767aac[i]->FUN_0055bdd0(1);
            DAT_00767aac[i] = 0;
            done = 1;
        }
    }
    if (!level) {
        DAT_00767abc = 0;
        return done;
    }
    if (level != current) {
        DAT_00767abc = current;
        return done;
    }
    DAT_00767abc = 0;
    for (i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            DAT_00767abc = DAT_00767aac[i];
    return done;
}

// 0x560c60 for a level, or all of them until one returns 0
static __forceinline int each_level(Class_0073a940 *level, int a)
{
    Class_0073a940 *current = DAT_00767abc;
    int done = 0;
    for (int i = 0; i < 4; i++) {
        Class_0073a940 *each = DAT_00767aac[i];
        if ((each == level && level) || (!level && each)) {
            DAT_00767abc = each;
            if (!DAT_00767abc->FUN_00560c60(a)) {
                DAT_00767abc = current;
                return done;
            }
            done = 1;
        }
    }
    DAT_00767abc = current;
    return done;
}

extern "C" int __stdcall FUN_004692a0(Class_0073a940 *level, int a)
{
    return each_level(level, a);
}

// The level a tile is in, or 0
extern "C" Class_0073a940 *__stdcall FUN_00469320(int x, int y)
{
    for (int i = 0; i < 4; i++) {
        if (DAT_00767aac[i] && x >= DAT_00767aac[i]->field_8.left && x < DAT_00767aac[i]->field_8.right
            && y >= DAT_00767aac[i]->field_8.top && y < DAT_00767aac[i]->field_8.bottom)
            return DAT_00767aac[i];
    }
    return 0;
}

static __forceinline void destroy_game()
{
    if (DAT_00767a68) {
        DAT_00767a68->FUN_006ef080(1);
        DAT_00767a68 = 0;
    }
}

// The game's state entered: from 4 up, everything of a game destroyed (the
// game by 0x468fd0 in 0x469370 alone, inline in the others)
static __forceinline void enter(int state, bool call)
{
    if (state >= 4) {
        FUN_00553750();
        FUN_0054bf50();
        FUN_00569460();
        FUN_004691d0(0, 1);
        FUN_00468ee0(0);
        if (call)
            FUN_00468fd0(0);
        else
            destroy_game();
        FUN_00571090();
        FUN_00414210();
    }
    DAT_00767a50 = state == 3 ? 0x2000 : 0x1800;
    FUN_00658e90(state, 1);
    DAT_009dcd60 = state < 4;
    FUN_00697de0(state);
    SetEvent(DAT_00759f24);
    if (state == 4)
        FUN_005f01c0();
    FUN_0040b2c0(DAT_00740f18, state == 2 ? 1 : 5);
    FUN_0040af20(state <= 3);
}

static __forceinline void change(int state, bool call)
{
    if (DAT_00745420 != state) {
        enter(state, call);
        DAT_00745420 = state;
    }
}

// A flat level of a size made in the surface's place; 0 if it couldn't be,
// and the state is 4 then
extern "C" Class_0073a940 *__stdcall FUN_00469370(int width, int height)
{
    int state = DAT_00745420;
    FUN_004691d0(0, 1);
    Class_0073a940 *level = (Class_0073a940 *)FUN_006f32e0(sizeof(Class_0073a940));
    level = level ? level->FUN_0055bae0(0, 0) : 0;
    if (!level->FUN_0055c5d0(width, height, 0, 0)) {
        change(4, true);
        return 0;
    }
    FUN_00469000(level, 0, -1);
    each_level(level, 1);
    if (state == 3)
        change(3, true);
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

// A player made, by its number, and put in; 0 if it couldn't be
extern "C" Class_00730a1c *__stdcall FUN_00469510(int number, int race, int kind, int b, int c,
                                                  const char *name)
{
    Class_00730a1c *player = (Class_00730a1c *)FUN_006f32e0(sizeof(Class_00730a1c));
    player = player ? player->FUN_0046b990() : 0;
    if (!player->FUN_0046ce50(1 << number, race, (kind == 16) + 1, b, name))
        return 0;
    DAT_00767a6c[player->field_34] = player;
    put_in(player);
    player->field_4c = c;
    return player;
}

// A game made for a player's part in a level
extern "C" Class_00730f90 *__stdcall FUN_004695b0(Class_00730a1c *player, int level)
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

// view_by_index (src/view.h), its two cases for the current view sharing
// the array's read
static __forceinline Class_0073c828 *a_view(int index)
{
    if (index == -1) {
        if (DAT_009dc90c < 0 || DAT_009dc90c > 2)
            return 0;
    } else if (index >= 0)
        return DAT_00a3d22c[index];
    return DAT_00a3d22c[DAT_009dc90c];
}

// The level a view's camera looks at (-1 for the current view), or 0
extern "C" Class_0073a940 *__stdcall FUN_00469880(int index)
{
    if (index < -1 || index >= 3)
        return 0;
    if (!a_view(index))
        return 0;
    Class_0073c828 *view = a_view(index);
    return DAT_00767aac[DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_88];
}

extern "C" void FUN_00469920()
{
    DAT_00767b34 = 1;
}

// The time of day set, in 256 parts: the next time it comes
extern "C" void __stdcall FUN_00469930(int time)
{
    unsigned part = time * 64;
    DAT_00767a50 = (DAT_00767a50 & 0x3fff) < part
        ? (DAT_00767a50 & ~0x3fff) + part
        : (DAT_00767a50 & ~0x3fff) + 0x4000 + part;
    FUN_0040b260(DAT_00740f20);
}

// What's told that a level is going; the players that go with it destroyed
extern "C" void __stdcall FUN_00469980(Class_0073a940 *level, int a)
{
    if (DAT_009d08c4 == level)
        FUN_00569b90(level);
    FUN_00658c30(level);
    FUN_005fca60();
    if (DAT_00767a68)
        DAT_00767a68->FUN_0047d9a0(level, a);
    int i;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->FUN_0046d0d0(level, a);
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i] && !DAT_00767a6c[i]->field_4c)
            FUN_00468ee0(DAT_00767a6c[i]);
}

extern "C" void __stdcall FUN_00469a00(Class_00730a1c *player)
{
    put_in(player);
}

// The game's state changed
extern "C" void __stdcall FUN_00469a40(int state)
{
    change(state, false);
}

// The same without looking at what it was, nor keeping it
extern "C" void __stdcall FUN_00469b20(int state)
{
    enter(state, false);
}
