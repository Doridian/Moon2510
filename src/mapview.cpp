// What the map view shows: which level, as which player sees it, and by
// whose sight
#include <windows.h>
#include "levels.h"
#include "mapview.h"

// Where it's drawn: only its rectangle is known
struct Type_009d08c0 {
    BYTE unknown_0[0x20];
    RECT field_20;
};

extern "C" Type_009d08c0 *DAT_009d08c0;     // 0 while there's none
extern "C" int DAT_0078a06c;                // its surfaces, an array; 0 while there are none
extern "C" int DAT_0078a000;                // where a position's cell counts from, x
extern "C" int DAT_0078a004;                // and y

extern "C" int __stdcall FUN_00569f30(int scale);

// All of it drawn again, for the player's bit and those whose sight the
// level's bits 8 to 11 ask for: its own, its allies', neutrals', enemies'
static __forceinline void refresh()
{
    int scale = DAT_009d08c4->field_20;
    DAT_0078b094 = DAT_009d08c8->field_30;
    DAT_0078b096 = 0;
    if (DAT_009d08c4->field_24 & 0x100)
        DAT_0078b096 = DAT_009d08c8->field_30;
    if (DAT_009d08c4->field_24 & 0x200)
        DAT_0078b096 |= DAT_009d08c8->field_3c;
    if (DAT_009d08c4->field_24 & 0x400)
        DAT_0078b096 |= DAT_009d08c8->field_42;
    if (DAT_009d08c4->field_24 & 0x800)
        DAT_0078b096 |= DAT_009d08c8->field_44;
    DAT_009d08c4->field_20 = 0;
    FUN_00569f30(scale);
}

// The surface it's given isn't kept
extern "C" int __stdcall FUN_00569ab0(Type_009d08c0 *)
{
    DAT_009d08c0 = 0;
    return 1;
}

// The level it shows, set and cleared
static __forceinline int show(Class_0073a940 *level)
{
    DAT_009d08c4 = level;
    if (DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8)
        refresh();
    return 1;
}

extern "C" int __stdcall FUN_00569ad0(Class_0073a940 *level)
{
    return show(level);
}

extern "C" int __stdcall FUN_00569b90(Class_0073a940 *)
{
    DAT_009d08c4 = 0;
    return 1;
}

// The player, the same
extern "C" int __stdcall FUN_00569bb0(Class_00730a1c *player)
{
    DAT_009d08c8 = player;
    if (DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8)
        refresh();
    return 1;
}

extern "C" int __stdcall FUN_00569c70(Class_00730a1c *)
{
    DAT_009d08c8 = 0;
    DAT_0078b096 = 0;
    return 1;
}

extern "C" int FUN_00569c90()
{
    if (DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8 && DAT_0078a06c)
        refresh();
    return 1;
}

extern "C" void FUN_00569d50()
{
    refresh();
}

// The level given shown, or without one the next there is, around to the
// one shown now
extern "C" int __stdcall FUN_0056ace0(Class_0073a940 *level)
{
    if (level == DAT_009d08c4 && level)
        return 1;
    if (level)
        return show(level);
    int next = level_index(DAT_009d08c4) + 1;
    while (next <= level_index(DAT_009d08c4) + 4) {
        if (DAT_00767aac[next % 4])
            break;
        next++;
    }
    return show(DAT_00767aac[next % 4]);
}

// Whether two positions are shown at different points: always, at a scale
// of 0 or more
extern "C" int __stdcall FUN_0056aec0(int x, int y, int other_x, int other_y)
{
    if (!DAT_009d08c4 || (x == other_x && y == other_y))
        return 0;
    int scale = DAT_009d08c4->field_20;
    if (scale >= 0)
        return 1;
    return (DAT_0078a000 - x) / scale != (DAT_0078a000 - other_x) / scale
        || (DAT_0078a004 - y) / scale != (DAT_0078a004 - other_y) / scale;
}

// The current level's bits set, unless they're negative, and shown; the
// bits it has
extern "C" int __stdcall FUN_0055b450(int bits)
{
    if (bits >= 0) {
        Class_0073a940 *level = DAT_00767abc;
        level->field_24 = bits;
        if (DAT_009d08c4 == level && DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8 && DAT_0078a06c)
            refresh();
    }
    return DAT_00767abc->field_24;
}
