// What the map view shows: which level, as which player sees it, and by
// whose sight
#include <windows.h>
#include <math.h>
#include "levels.h"
#include "mapview.h"
#include "renderer.h"
#include "mission.h"
#include "game.h"
#include "serial.h"
#include "vehicle.h"

// Where it's drawn: only its rectangle is known
struct Type_009d08c0 {
    BYTE unknown_00[0x20];
    RECT field_20;
};

extern "C" Type_009d08c0 *DAT_009d08c0;     // 0 while there's none
extern "C" Class_0073ae70 *DAT_0078a06c;    // its surfaces, a texture; 0 while there are none
extern "C" int DAT_0078a010;                // its surfaces across and down: twice that many squared
extern "C" Type_006ffa90 DAT_0078a000;      // what it shows of the level, in points
extern "C" Type_006ffa90 DAT_0078a018;

extern "C" int __stdcall FUN_00569f30(int scale);

// What 0x56c310 looks up, by tile
extern "C" int DAT_009d08b8;
extern "C" DWORD DAT_008dc8a0[256][256];
extern "C" BYTE DAT_008ac8a0[][512][256];
extern "C" BYTE DAT_008bc8a0[][512][256];
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];
extern "C" BYTE DAT_0078c0a0[256][256][2];
extern "C" WORD DAT_007e80a0[256][256];
extern "C" BYTE DAT_00a671fc[256];          // how many bits each byte has set
extern "C" Class_0073d150 *DAT_0073a874;    // 0
extern "C" void __stdcall FUN_00549750(int x, int y, int layer, Class_0073d150 **out);

// All of it drawn again, for the player's bit and those whose sight the
// level's bits 8 to 11 ask for: its own, its allies', neutrals', enemies'
static __forceinline void refresh()
{
    int scale = DAT_009d08c4->field_24;
    DAT_0078b094 = DAT_009d08c8->field_30;
    DAT_0078b096 = 0;
    if (DAT_009d08c4->field_28 & 0x100)
        DAT_0078b096 = DAT_009d08c8->field_30;
    if (DAT_009d08c4->field_28 & 0x200)
        DAT_0078b096 |= DAT_009d08c8->field_3c;
    if (DAT_009d08c4->field_28 & 0x400)
        DAT_0078b096 |= DAT_009d08c8->field_46;
    if (DAT_009d08c4->field_28 & 0x800)
        DAT_0078b096 |= DAT_009d08c8->field_48;
    DAT_009d08c4->field_24 = 0;
    FUN_00569f30(scale);
}

extern "C" int __stdcall FUN_00569510(Class_0073d078 *stream)
{
    if (!DAT_0078a018.FUN_006ffa90(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, DAT_0078b096);
    read_value(stream, DAT_0078b094);
    read_value(stream, DAT_0078a010);
    if (!DAT_0078a000.FUN_006ffa90(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef240((Class_0073d150 **)&DAT_009d08c8);
    stream->FUN_006ef240((Class_0073d150 **)&DAT_009d08c4);
    return 1;
}

extern "C" int __stdcall FUN_005695a0(Class_0073d078 *stream)
{
    if (!DAT_0078a018.FUN_006ffaf0(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, DAT_0078b096);
    write_value(stream, DAT_0078b094);
    write_value(stream, DAT_0078a010);
    if (!DAT_0078a000.FUN_006ffaf0(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0((Class_0073d150 *)DAT_009d08c8);
    stream->FUN_006ef0b0((Class_0073d150 *)DAT_009d08c4);
    return 1;
}

int Class_0073ae70::FUN_00569a10(unsigned number)
{
    return image(number);
}

void Class_0073ae70::FUN_00569a50(unsigned number)
{
    if (--field_8 == 0)
        field_1c.field_4[image(number)].FUN_0061aaf0();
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
    // The map's level is the current one meanwhile
    Class_0073a940 *current = DAT_00767abc;
    DAT_00767abc = DAT_009d08c4;
    if (DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8 && DAT_0078a06c)
        refresh();
    DAT_00767abc = current;
    return 1;
}

extern "C" void FUN_00569d50()
{
    refresh();
}

// The scale at which all of the level fits: how many points a tile has, a
// power of 2, or negative the tiles a point has; -1 without a level or a
// place to draw it
extern "C" int FUN_00569de0()
{
    if (!DAT_009d08c4 || !DAT_009d08c0)
        return -1;
    RECT tiles = DAT_009d08c4->field_8;
    RECT room = DAT_009d08c0->field_20;
    int edge = DAT_009d08c4->field_34;
    tiles.left += edge;
    tiles.top += edge;
    tiles.right -= edge;
    tiles.bottom -= edge;
    if (tiles.right - tiles.left <= room.right - room.left
        && tiles.bottom - tiles.top <= room.bottom - room.top) {
        int down = (room.bottom - room.top) / (tiles.bottom - tiles.top);
        int scale = (room.right - room.left) / (tiles.right - tiles.left);
        if (scale >= down)
            scale = down;
        return (int)pow(2.0, (int)(log(scale) / log(2.0)));
    }
    int down = (room.bottom - room.top - tiles.top + tiles.bottom - 1) / (room.bottom - room.top);
    int across = (room.right - room.left - tiles.left + tiles.right - 1) / (room.right - room.left);
    int scale = across > down ? -across : -down;
    return (int)-pow(2.0, (int)(log(-scale) / log(2.0)));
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
    int scale = DAT_009d08c4->field_24;
    if (scale >= 0)
        return 1;
    return (DAT_0078a000.left - x) / scale != (DAT_0078a000.left - other_x) / scale
        || (DAT_0078a000.top - y) / scale != (DAT_0078a000.top - other_y) / scale;
}

// A point of the view's as the tiles it shows, from the first to the last;
// the level, or 0 where there's none
extern "C" Class_0073a940 *__stdcall FUN_0056bf40(int *x, int *y, int *last_x, int *last_y)
{
    if (!DAT_009d08c4)
        return 0;
    int scale = DAT_009d08c4->field_24;
    if (scale > 0) {
        *x = *last_x = (*x + DAT_0078a000.left) / scale;
        *y = *last_y = (*y + DAT_0078a000.top) / scale;
    } else if (scale < 0) {
        *x = DAT_0078a000.left - *x * scale;
        *y = DAT_0078a000.top - *y * scale;
        *last_x = *x - scale - 1;
        *last_y = *y - scale - 1;
    } else
        return 0;
    if (*x >= DAT_009d08c4->field_8.left + 1 && *y >= DAT_009d08c4->field_8.top + 1
        && *last_x < DAT_009d08c4->field_8.right - 1 && *last_y < DAT_009d08c4->field_8.bottom - 1)
        return DAT_009d08c4;
    return 0;
}

// The game told of the middle of the tiles at a point
extern "C" int __stdcall FUN_0056c0a0(int x, int y, int b)
{
    int last_x, last_y;
    if (FUN_0056bf40(&x, &y, &last_x, &last_y)) {
        Type_004127b0 position(((x + last_x) / 2 << 8) + 0x7f, ((y + last_y) / 2 << 8) + 0x7f, 0);
        DAT_00767a68->FUN_004880f0(&position, b);
    }
    return 1;
}

static __forceinline unsigned bits_set(unsigned value)
{
    unsigned count = 0;
    for (unsigned i = 0; i < sizeof value; i++)
        count += DAT_00a671fc[((BYTE *)&value)[i]];
    return count;
}

// What's shown of a tile for testing, by the console's choice
// (DAT_009d08b8, 0x55b550): its bits, its player's sight, the weather, ...
extern "C" unsigned __stdcall FUN_0056c310(int x, int y, int layer)
{
    unsigned result = 0;
    switch (DAT_009d08b8) {
    case 0:
        result = DAT_008dc8a0[y][x];
        if (layer)
            return result >> (layer + 18) & 1 ? 0 : 15;
        return result & 15;
    case 1:
        return DAT_0089c8a0[layer][0][y][x];
    case 2:
        return DAT_008ac8a0[layer][y][x];
    case 3:
        return DAT_008bc8a0[layer][y][x];
    case 4:
        return DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7;
    case 5:
        return DAT_0078b09c[y >> 2][x >> 2] > 0;
    case 6:
        return DAT_0078c0a0[y][x][0] & 15;
    case 7:
        return DAT_007e80a0[y][x] & 0x7fff;
    case 8: {
        Class_0073d150 *object = DAT_0073a874;
        FUN_00549750(x, y, layer, &object);
        if (object) {
            if ((object->FUN_00404110() & 0xc00101) == 0xc00101) {
                if (object->field_4 & 0x4000)
                    result = 1;
                if (object->field_4 & 0x8000)
                    result |= 2;
                if (object->field_4 & 0x10000)
                    result |= 4;
            }
            if (object)
                object->give_up();
        }
        return result;
    }
    case 9: {
        Class_0073d150 *object = DAT_0073a874;
        FUN_00549750(x, y, layer, &object);
        if (object) {
            if ((object->FUN_00404110() & 0xc00101) == 0xc00101) {
                if (object->field_4 & 0x800000)
                    result = 1;
                if (object->field_4 & 0x1000000)
                    result |= 2;
                if (object->field_4 & 0x400000)
                    result |= 4;
                if (object->field_4 & 0x20000)
                    result |= 8;
            }
            if (object)
                object->give_up();
        }
        return result;
    }
    case 10:
        return bits_set(DAT_007e80a0[y][x] & 0x7fff);
    }
    return 0;
}

// The current level's bits set, unless they're negative, and shown; the
// bits it has
extern "C" int __stdcall FUN_0055b450(int bits)
{
    if (bits >= 0) {
        Class_0073a940 *level = DAT_00767abc;
        level->field_28 = bits;
        if (DAT_009d08c4 == level && DAT_009d08c0 && DAT_009d08c4 && DAT_009d08c8 && DAT_0078a06c)
            refresh();
    }
    return DAT_00767abc->field_28;
}
