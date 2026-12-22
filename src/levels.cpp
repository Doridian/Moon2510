// The levels, the players and the game: made, put in their places and
// destroyed (0x468ec0 to 0x469b20)
#include <windows.h>
#include "player.h"
#include "game.h"
#include "levels.h"
#include "mission.h"
#include "view.h"
#include "mapview.h"
#include "state.h"

extern "C" int DAT_00767a2c;
extern "C" int DAT_00767b28;
extern "C" int DAT_00767b2c;
extern "C" int DAT_00767b30;
extern "C" int DAT_00767b34;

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
    (RECT &)DAT_00767a58 = edges;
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

extern "C" Class_0073a940 *__stdcall FUN_00469370(int width, int height)
{
    return flat_level(width, height, CALLS_DESTROY);
}

extern "C" Class_00730a1c *__stdcall FUN_00469510(int number, int colour, int race, int kind, int b, int c,
                                                  const WCHAR *name)
{
    return make_player(number, colour, race, kind, b, c, name, false);
}

extern "C" Class_00730f90 *__stdcall FUN_004695b0(Class_00730a1c *player, int level)
{
    return make_game(player, level);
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

extern "C" int DAT_00745424;            // whether the game saves itself, and
extern "C" int DAT_00745428;            // after how many minutes
extern "C" int DAT_00767b3c;            // the menus' ticks

extern "C" int FUN_00464b20();          // the game saved by itself (src/saved.cpp)
extern "C" int __stdcall FUN_005715a0();
extern "C" int __stdcall FUN_00571440(int bits);
extern "C" void FUN_004b55c0();
extern "C" void __stdcall FUN_0056c120(int a);
extern "C" void __stdcall FUN_0056b430(int left, int top, int right, int bottom, int a, int b);

// The index in DAT_00767aac of the level a view's camera looks at
static __forceinline int level_of(const Class_0073c828 *view)
{
    return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_88;
}

// A tick of the world: the players, the scripts, each level and the game;
// in the menus and the editor only the game. bits say what's due as well:
// 1 each 19 ticks and 2 each 21, and all of them once the levels change.
extern "C" int __stdcall FUN_00469610(unsigned bits)
{
    if (DAT_00745420 >= 3) {
        DAT_00767b3c++;
        DAT_00767abc = DAT_00767a68->FUN_0047e0a0()->FUN_004c82b0();
        DAT_00767a68->FUN_0047e0b0(bits);
        if (DAT_00767b3c % 11 == 0)
            FUN_0056c120(0);
        if (FUN_00403080(-1) && DAT_00767aac[level_of(FUN_00403080(-1))])
            DAT_00767abc = FUN_00469880(-1);
        return 0;
    }
    DAT_00767a50++;
    if (DAT_00745424 && DAT_00745428 && DAT_00740f20
        && DAT_00767a50 % (unsigned)(DAT_00740f20 * DAT_00745428 * 60) == 0)
        FUN_00464b20();
    FUN_005715a0();
    int changed = DAT_00767b34;
    if (DAT_00767a50 % 21 == 0)
        bits |= 2;
    if (changed)
        bits |= 6;
    if (DAT_00767a50 % 19 == 0 || changed)
        bits |= 1;
    FUN_004b55c0();
    int i;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->FUN_0046df20(bits);
    FUN_00571440(bits);
    for (i = 0; i < 4; i++) {
        if (DAT_00767aac[i]) {
            DAT_00767abc = DAT_00767aac[i];
            DAT_00767abc->FUN_00561460(bits);
        }
    }
    DAT_00767abc = DAT_00767a68->FUN_0047e0a0()->FUN_004c82b0();
    DAT_00767a68->FUN_0047e0b0(bits);
    if (changed) {
        FUN_0056b430(-1, -1, -1, -1, -1, 1);
        DAT_00767b34 = 0;
    }
    if (DAT_00767a50 % 11 == 0)
        FUN_0056c120(0);
    if (current_view_level())
        DAT_00767abc = current_view_level();
    return 0;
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
    int i;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->LS_0046e880(level, a);
    if (DAT_009d08c4 == level)
        FUN_00569b90(level);
    FUN_00658c30(level);
    FUN_005fca60();
    if (DAT_00767a68)
        DAT_00767a68->FUN_0047d9a0(level, a);
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->FUN_0046d0d0(level, a);
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i] && !DAT_00767a6c[i]->field_50)
            FUN_00468ee0(DAT_00767a6c[i]);
}

extern "C" void __stdcall FUN_00469a00(Class_00730a1c *player)
{
    put_in(player);
}

// The game's state changed
extern "C" void __stdcall FUN_00469a40(int state)
{
    change(state, CALLS_NONE);
}

// The same without looking at what it was, nor keeping it
extern "C" void __stdcall FUN_00469b20(int state)
{
    enter(state, CALLS_NONE);
}
