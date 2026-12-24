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

// What 0x56c310 looks up, by tile
extern "C" int DAT_009d08b8;
extern "C" DWORD g_tiles[256][256];
extern "C" BYTE DAT_008ac8a0[][512][256];
extern "C" BYTE DAT_008bc8a0[][512][256];
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];
extern "C" BYTE DAT_0078c0a0[256][256][2];
extern "C" WORD DAT_007e80a0[256][256];
extern "C" BYTE DAT_00a671fc[256];          // how many bits each byte has set
static CountedObject *const DAT_0073a874 = 0;   // 0, in .rdata
extern "C" void __stdcall FUN_00549750(int x, int y, int layer, CountedObject **out);

extern "C" int __stdcall FUN_00569510(Stream *stream)
{
    if (!g_shown_tiles.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, DAT_0078b096);
    read_value(stream, DAT_0078b094);
    read_value(stream, DAT_0078a010);
    if (!g_shown_area.read(stream))
        stream->status = STATUS_MISUSE;
    stream->read_object((CountedObject **)&DAT_009d08c8);
    stream->read_object((CountedObject **)&g_map_level);
    return 1;
}

extern "C" int __stdcall FUN_005695a0(Stream *stream)
{
    if (!g_shown_tiles.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, DAT_0078b096);
    write_value(stream, DAT_0078b094);
    write_value(stream, DAT_0078a010);
    if (!g_shown_area.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object((CountedObject *)DAT_009d08c8);
    stream->write_object((CountedObject *)g_map_level);
    return 1;
}

int Texture::FUN_00569a10(unsigned number)
{
    return image(number);
}

void Texture::FUN_00569a50(unsigned number)
{
    if (--field_8 == 0)
        texture_images.elements[image(number)].FUN_0061aaf0();
}

// The surface it's given isn't kept
extern "C" int __stdcall FUN_00569ab0(MapScroller *)
{
    g_map_scroller = 0;
    return 1;
}

// The level it shows, set and cleared
static __forceinline int show(Level *level)
{
    g_map_level = level;
    if (g_map_scroller && g_map_level && DAT_009d08c8)
        refresh();
    return 1;
}

extern "C" int __stdcall FUN_00569ad0(Level *level)
{
    return show(level);
}

extern "C" int __stdcall FUN_00569b90(Level *)
{
    g_map_level = 0;
    return 1;
}

// The player, the same
extern "C" int __stdcall FUN_00569bb0(Player *player)
{
    DAT_009d08c8 = player;
    if (g_map_scroller && g_map_level && DAT_009d08c8)
        refresh();
    return 1;
}

extern "C" int __stdcall FUN_00569c70(Player *)
{
    DAT_009d08c8 = 0;
    DAT_0078b096 = 0;
    return 1;
}

extern "C" int FUN_00569c90()
{
    // The map's level is the current one meanwhile
    Level *current = g_current_level;
    g_current_level = g_map_level;
    if (g_map_scroller && g_map_level && DAT_009d08c8 && DAT_0078a06c)
        refresh();
    g_current_level = current;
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
    if (!g_map_level || !g_map_scroller)
        return -1;
    RECT tiles = g_map_level->edges;
    RECT room = g_map_scroller->screen_place;
    int edge = g_map_level->border;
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
extern "C" int __stdcall FUN_0056ace0(Level *level)
{
    if (level == g_map_level && level)
        return 1;
    if (level)
        return show(level);
    int next = level_index(g_map_level) + 1;
    while (next <= level_index(g_map_level) + 4) {
        if (g_levels[next % 4])
            break;
        next++;
    }
    return show(g_levels[next % 4]);
}

// Whether two positions are shown at different points: always, at a scale
// of 0 or more
extern "C" int __stdcall FUN_0056aec0(int x, int y, int other_x, int other_y)
{
    if (!g_map_level || (x == other_x && y == other_y))
        return 0;
    int scale = g_map_level->field_24;
    if (scale >= 0)
        return 1;
    return (g_shown_area.left - x) / scale != (g_shown_area.left - other_x) / scale
        || (g_shown_area.top - y) / scale != (g_shown_area.top - other_y) / scale;
}

// A point of the view's as the tiles it shows, from the first to the last;
// the level, or 0 where there's none
extern "C" Level *__stdcall FUN_0056bf40(int *x, int *y, int *last_x, int *last_y)
{
    if (!g_map_level)
        return 0;
    int scale = g_map_level->field_24;
    if (scale > 0) {
        *x = *last_x = (*x + g_shown_area.left) / scale;
        *y = *last_y = (*y + g_shown_area.top) / scale;
    } else if (scale < 0) {
        *x = g_shown_area.left - *x * scale;
        *y = g_shown_area.top - *y * scale;
        *last_x = *x - scale - 1;
        *last_y = *y - scale - 1;
    } else
        return 0;
    if (*x >= g_map_level->edges.left + 1 && *y >= g_map_level->edges.top + 1
        && *last_x < g_map_level->edges.right - 1 && *last_y < g_map_level->edges.bottom - 1)
        return g_map_level;
    return 0;
}

// The game told of the middle of the tiles at a point
extern "C" int __stdcall FUN_0056c0a0(int x, int y, int b)
{
    int last_x, last_y;
    if (FUN_0056bf40(&x, &y, &last_x, &last_y)) {
        Position position(((x + last_x) / 2 << 8) + 0x7f, ((y + last_y) / 2 << 8) + 0x7f, 0);
        g_interface->FUN_004880f0(&position, b);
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
        result = g_tiles[y][x];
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
        return g_tiles[y][x] >> (layer * 3 + 12) & 7;
    case 5:
        return DAT_0078b09c[y >> 2][x >> 2] > 0;
    case 6:
        return DAT_0078c0a0[y][x][0] & 15;
    case 7:
        return DAT_007e80a0[y][x] & 0x7fff;
    case 8: {
        CountedObject *object = DAT_0073a874;
        FUN_00549750(x, y, layer, &object);
        if (object) {
            if ((object->class_bits() & 0xc00101) == 0xc00101) {
                if (object->flags & 0x4000)
                    result = 1;
                if (object->flags & 0x8000)
                    result |= 2;
                if (object->flags & 0x10000)
                    result |= 4;
            }
            if (object)
                object->give_up();
        }
        return result;
    }
    case 9: {
        CountedObject *object = DAT_0073a874;
        FUN_00549750(x, y, layer, &object);
        if (object) {
            if ((object->class_bits() & 0xc00101) == 0xc00101) {
                if (object->flags & 0x800000)
                    result = 1;
                if (object->flags & 0x1000000)
                    result |= 2;
                if (object->flags & 0x400000)
                    result |= 4;
                if (object->flags & 0x20000)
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
        Level *level = g_current_level;
        level->field_28 = bits;
        if (g_map_level == level) {
            Level *current = g_current_level;
            g_current_level = g_map_level;
            if (g_map_scroller && g_map_level && DAT_009d08c8 && DAT_0078a06c)
                refresh();
            g_current_level = current;
        }
    }
    return g_current_level->field_28;
}
