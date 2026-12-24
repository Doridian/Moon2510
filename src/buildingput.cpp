// A building (Building, src/building.h) put at a tile: the ground
// made level there, at once or, for one that's put up, as it goes on; a
// harbour's no higher than its water lets it be; and a tunnel dug under.
#include <windows.h>
#include "building.h"
#include "editor.h"
#include "level.h"
#include "levels.h"
#include "player.h"
#include "vehicle.h"
#include "mesh.h"
#include "buildingkind.h"
#include "objectkind.h"

extern "C" WORD DAT_0097c8b8[256][256];     // the tunnels' ground, 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];     // by tile the tunnels' look; 'A' where none

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height, float *volume);

// The ground's height, and the tunnels' floor
static __forceinline int height_at(int x, int y, int layer)
{
    return layer == 0 ? g_ground_height[y][x] : 0x800;
}

static __forceinline int is_wet(int x, int y, int layer)
{
    DWORD tile = g_tiles[y][x];
    BYTE ground = layer == 0 ? (BYTE)tile & 15 : tile >> ((BYTE)layer + 18) & 1 ? 0 : 15;
    return (DAT_0073a894 & 1 << ground) != 0;
}

// Whether it's a building of a kind
static __forceinline int is_a(MapObject *object, int kind)
{
    return object && (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
        && ((Building *)object)->values()->kind == kind;
}

// Its terrain painted as a building's
static __forceinline void paint(const RECT &tiles)
{
    for (int y = tiles.top; y <= tiles.bottom; y++)
        for (int x = tiles.left; x <= tiles.right; x++) {
            DAT_008780a0[y][x] = DAT_008780a0[y][x] & 0xfb | 3;
            tell_map(8, x, y, 0);
        }
}

// The tunnels' floor dug under it and a tile further to the left and up,
// where there's none: a look for the corners, and three in turn elsewhere
static __forceinline void dig_under(const RECT &tiles, int look)
{
    int turn = 1;
    for (int y = tiles.top - 1; y <= tiles.bottom; y++)
        for (int x = tiles.left - 1; x <= tiles.right; x++) {
            DWORD tile = g_tiles[y][x];
            if (tile & 0x80000 || DAT_007b00a0[y][x] == 'A')
                continue;
            DAT_0097c8b8[y][x] -= 0x200;
            g_tiles[y][x] = tile | 0x80000;
            tell_map(1, x, y, 1);
            tell_map(1, x, y, 1);
            if ((y == tiles.top - 1 || y == tiles.bottom) && (x == tiles.left - 1 || x == tiles.right))
                DAT_007b00a0[y][x] = look;
            else {
                DAT_007b00a0[y][x] = look + turn;
                turn = turn % 3 + 1;
            }
        }
}

// The water's height in front of a harbour's door, so many tiles from it, or
// -1
static __forceinline int water_before(unsigned cells, int left, int top, int column, int row, int side,
                                      int away, int layer)
{
    int i;
    switch (side) {
    case 0:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - row * 4 - i) && is_wet(left + i, top + row - away, layer))
                return g_water_height[top + row - away][left + i] & 0x1fff;
        break;
    case 1:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column) && is_wet(left + column + away, top + i, layer))
                return g_water_height[top + i][left + column + away] & 0x1fff;
        break;
    case 2:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - row * 4 - i) && is_wet(left + i, top + row + away, layer))
                return g_water_height[top + row + away][left + i] & 0x1fff;
        break;
    case 3:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column) && is_wet(left + column - away, top + i, layer))
                return g_water_height[top + i][left + column - away] & 0x1fff;
        break;
    }
    return -1;
}

int Building::FUN_00418310(int x, int y, int layer, int direction, int flags)
{
    RECT tiles = { 0, 0, 0, 0 };
    FUN_005466c0(x, y, layer, direction, flags);
    field_104.x = position.x;
    field_104.y = position.y;
    field_104.z = mesh->footprint_heights[0] + position.z;
    player_part()->get_level();
    if (building_kind == BUILDING_COPULA) {
        player_part()->FUN_004cc200(this);
        if (field_294 && !(field_294->flags & 4)) {
            field_294->set_seen_by(FUN_00477df0());
            field_294->FUN_0049bd80(x, y, layer == 0, direction, 1);
        }
        switch_power(1);
        if (layer == 1)
            field_248 = 0;
        Building *print = field_238 ? (Building *)field_238 : this;
        unsigned cells = print->FUN_00546c20(direction);
        int left = cells >> 30;
        int up = cells >> 28 & 3;
        cells &= 0xffff;
        unsigned __int64 rows;
        FUN_0054a2d0(cells, &rows);
        edges_of_bits(rows, x - left - 1, y - up - 1, &tiles);
        field_24c = tiles;
        if (is_a(field_238, 0x1d)) {
            // The tile its transport comes down on with it
            Position point(0, 0, 0);
            Position offset(0, 0, 0);
            ((Building *)field_238)->mesh->point_of_slot(0x30, direction, &offset);
            point.assign(&position);
            point.FUN_00418d30(&offset);
            if (point.y >> 8 < y)
                field_24c.top--;
            else if (point.y >> 8 > y)
                field_24c.bottom++;
            else if (point.x >> 8 < x)
                field_24c.left--;
            else if (point.x >> 8 > x)
                field_24c.right++;
        }
        if (is_a(field_238, 7)) {
            int column;
            int row;
            unsigned side;
            ((Building *)field_238)->FUN_0042a9e0(direction >> 6, &column, &row, &side);
            if (side == 0)
                field_24c.top++;
            else if (side == 3)
                field_24c.left++;
        }
        field_260 = layer * 0x2000 + height_at(x, y, layer);
        if (field_248) {
            float volume;
            FUN_006ae180(field_24c, &player_part()->get_level()->edges, &field_260, &volume);
        }
        position.z = field_260;
        if (field_248) {
            if (is_a(field_238, 7)) {
                int column;
                int row;
                unsigned side;
                ((Building *)field_238)->FUN_0042a9e0(direction >> 6, &column, &row, &side);
                int water = water_before(cells, x - left, y - up, column, row, side, 1, layer);
                if (water != -1 && water && water + 0x20 < field_260)
                    field_260 = water + 0x20;
            }
            int greatest = 0;
            for (int at_y = field_24c.top; at_y <= field_24c.bottom; at_y++)
                for (int at_x = field_24c.left; at_x <= field_24c.right; at_x++) {
                    if (is_a(field_238, 7) && is_wet(at_x, at_y, layer))
                        continue;
                    int by = field_260 - height_at(at_x, at_y, layer);
                    if (abs(by) > abs(greatest))
                        greatest = by;
                }
            paint(tiles);
            field_264 = abs(greatest) / state_ticks;
            if (field_264 == 0)
                field_264 = 1;
        }
        if (layer == 1
            && ((field_238 && ((Building *)field_238)->values()->kind != 0x19)
                || !field_29c)) {
            int look = ((Building *)field_238)->values()->field_b0;
            if (look == -1)
                look = 0;
            dig_under(tiles, look);
        }
    } else
        FUN_00418d50(x, y, layer, direction, 1);
    if (flags & 1)
        FUN_00547380(4, -1, -1, -1, -1);
    return 1;
}

// A corner of the way out of a harbour dug under the water, unless it's deep
// enough
static __forceinline void sink(int x, int y, int water)
{
    if (water - 0x20 >= g_ground_height[y][x] && (g_water_height[y][x] & 0x1fff) > g_ground_height[y][x])
        return;
    g_ground_height[y][x] = water - 0x20;
    tell_map(2, x, y, 0);
    g_water_height[y][x] = g_water_height[y][x] & 0xe000 | water;
    tell_map(2, x, y, 0);
    if (!(g_tiles[y][x] & 0x7000) && (g_tiles[y][x] & 15) != 5)
        DAT_0095c8b8[0][y][x] = water - 0x20;
}

// Finished there at once: a, with what stands on it
void Building::FUN_00418d50(int x, int y, int layer, int direction, int a)
{
    RECT tiles = { 0, 0, 0, 0 };
    Level *level = player_part()->get_level();
    int water = -1;
    int height;
    if (layer != 0) {
        if (values()->kind != 0x19 || !field_29c) {
            unsigned cells = FUN_00546c20(direction);
            unsigned __int64 rows;
            FUN_0054a2d0(cells & 0xffff, &rows);
            edges_of_bits(rows, x - (cells >> 30) - 1, y - (cells >> 28 & 3) - 1, &tiles);
            int look = values()->field_b0;
            if (look == -1)
                look = 0;
            dig_under(tiles, look);
        }
        height = (WORD)(layer * 0x2000 + 0x800);
    } else {
        unsigned cells = FUN_00546c20(direction);
        int left = cells >> 30;
        int up = cells >> 28 & 3;
        cells &= 0xffff;
        unsigned __int64 rows;
        FUN_0054a2d0(cells, &rows);
        edges_of_bits(rows, x - left - 1, y - up - 1, &tiles);
        RECT level_tiles = tiles;
        if (values()->kind == 0x1d) {
            Position point(0, 0, 0);
            int out;
            FUN_00434580(&position, heading, &point, &out);
            if (point.y >> 8 < y)
                level_tiles.top--;
            else if (point.y >> 8 > y)
                level_tiles.bottom++;
            else if (point.x >> 8 < x)
                level_tiles.left--;
            else if (point.x >> 8 > x)
                level_tiles.right++;
        }
        unsigned side = 0;
        int row = 0;
        int column = 0;
        if (values()->kind == 7) {
            FUN_0042a9e0(direction >> 6, &column, &row, &side);
            if (side == 0)
                level_tiles.top++;
            else if (side == 3)
                level_tiles.left++;
        }
        if (field_260 && abs(field_260 - g_ground_height[y][x]) <= 0x100)
            height = field_260;
        else {
            float volume;
            height = g_ground_height[y][x];
            FUN_006ae180(level_tiles, &player_part()->get_level()->edges, &height, &volume);
        }
        if (values()->kind == 7) {
            water = water_before(cells, x - left, y - up, column, row, side, 1, 0);
            if (water == -1)
                water = water_before(cells, x - left, y - up, column, row, side, 2, 0);
            if (water != -1 && water && water + 0x20 < height)
                height = water + 0x20;
        }
        for (int at_y = level_tiles.top; at_y <= level_tiles.bottom; at_y++)
            for (int at_x = level_tiles.left; at_x <= level_tiles.right; at_x++) {
                if (values()->kind == 7 && is_wet(at_x, at_y, 0))
                    continue;
                g_ground_height[at_y][at_x] = height;
                tell_map(2, at_x, at_y, 0);
                if (!(g_tiles[at_y][at_x] & 0x7000) && (g_tiles[at_y][at_x] & 15) != 5)
                    DAT_0095c8b8[0][at_y][at_x] = height;
            }
        paint(tiles);
        int look = values()->field_b0;
        if (look != -1 && (values()->kind != 0x19 || field_29c)) {
            dig_under(tiles, look);
            RECT around;
            around.left = tiles.left - 3;
            around.top = tiles.top - 3;
            around.bottom = tiles.bottom + 2;
            around.right = tiles.right + 2;
            level->ground_changed(&around, 1);
        }
    }
    position.z = height;
    if (values()->kind == 7 && layer == 0 && water > 0 && abs(height - water) < 0x200) {
        // The way ships leave it, dug from one point to the other
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        int facing;
        int other;
        FUN_00410c40(&from, &facing);
        FUN_005e4480_s331(&to, &other);
        int way;
        if (facing > 0xe0 || facing <= 0x20)
            way = 0;
        else if (facing <= 0x60)
            way = 1;
        else if (facing <= 0xa0)
            way = 2;
        else
            way = 3;
        int at_x = from.x >> 8;
        int at_y = from.y >> 8;
        int steps = 0;
        do {
            sink(at_x, at_y, water);
            sink(at_x + 1, at_y, water);
            sink(at_x, at_y + 1, water);
            sink(at_x + 1, at_y + 1, water);
            if (at_x == to.x >> 8 && at_y == to.y >> 8)
                break;
            switch (way) {
            case 0:
                at_y--;
                break;
            case 1:
                at_x++;
                break;
            case 2:
                at_y++;
                break;
            case 3:
                at_x--;
                break;
            default:
                steps = 4;
            }
        } while (steps++ < 4);
    }
    if (a && building_kind != BUILDING_UNDER_COPULA)
        FUN_0041b520();
    int kind = values()->kind;
    if (kind != 0x1b && (kind != 0x19 || (position.z & 0xe000) != 0x2000)) {
        if (kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15)
            player_part()->statistics.field_3c++;
        else
            player_part()->statistics.field_40[1]++;
    }
}
