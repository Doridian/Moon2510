// A building (Class_0072c744, src/building.h) put at a tile: the ground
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

extern "C" WORD DAT_0097c8b8[256][256];     // the tunnels' ground, 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];     // by tile the tunnels' look; 'A' where none

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height, float *volume);

// The ground's height, and the tunnels' floor
static __forceinline int height_at(int x, int y, int layer)
{
    return layer == 0 ? DAT_0099c8b8[y][x] : 0x800;
}

static __forceinline int is_wet(int x, int y, int layer)
{
    DWORD tile = DAT_008dc8a0[y][x];
    BYTE ground = layer == 0 ? (BYTE)tile & 15 : tile >> ((BYTE)layer + 18) & 1 ? 0 : 15;
    return (DAT_0073a894 & 1 << ground) != 0;
}

// Whether it's a building of a kind
static __forceinline int is_a(Class_00730aec *object, int kind)
{
    return object && (object->FUN_00404110() & 0x10101) == 0x10101
        && ((Class_0072c744 *)object)->values()->field_7c == kind;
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
            DWORD tile = DAT_008dc8a0[y][x];
            if (tile & 0x80000 || DAT_007b00a0[y][x] == 'A')
                continue;
            DAT_0097c8b8[y][x] -= 0x200;
            DAT_008dc8a0[y][x] = tile | 0x80000;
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
                return DAT_008180a0[top + row - away][left + i] & 0x1fff;
        break;
    case 1:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column) && is_wet(left + column + away, top + i, layer))
                return DAT_008180a0[top + i][left + column + away] & 0x1fff;
        break;
    case 2:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - row * 4 - i) && is_wet(left + i, top + row + away, layer))
                return DAT_008180a0[top + row + away][left + i] & 0x1fff;
        break;
    case 3:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column) && is_wet(left + column - away, top + i, layer))
                return DAT_008180a0[top + i][left + column - away] & 0x1fff;
        break;
    }
    return -1;
}

int Class_0072c744::FUN_00418310(int x, int y, int layer, int direction, int flags)
{
    RECT tiles = { 0, 0, 0, 0 };
    FUN_005466c0(x, y, layer, direction, flags);
    field_104.field_0 = field_24.field_0;
    field_104.field_2 = field_24.field_2;
    field_104.field_4 = field_14->field_17c[0] + field_24.field_4;
    FUN_00477690()->FUN_004c82b0();
    if (field_fc == 0x1a) {
        FUN_00477690()->FUN_004cc200(this);
        if (field_294 && !(field_294->field_4 & 4)) {
            field_294->FUN_0054b6f0(FUN_00477df0());
            field_294->FUN_0049bd80(x, y, layer == 0, direction, 1);
        }
        FUN_0041d6a0(1);
        if (layer == 1)
            field_248 = 0;
        Class_0072c744 *print = field_238 ? (Class_0072c744 *)field_238 : this;
        unsigned cells = print->FUN_00546c20(direction);
        int left = cells >> 30;
        int up = cells >> 28 & 3;
        cells &= 0xffff;
        unsigned __int64 rows;
        FUN_0054a2d0(cells, &rows);
        FUN_0054a320(rows, x - left - 1, y - up - 1, &tiles);
        field_24c = tiles;
        if (is_a(field_238, 0x1d)) {
            // The tile its transport comes down on with it
            Type_004127b0 point(0, 0, 0);
            Type_004127b0 offset(0, 0, 0);
            ((Class_0072c744 *)field_238)->field_14->FUN_005f0100(0x30, direction, &offset);
            point.FUN_00413220(&field_24);
            point.FUN_00418d30(&offset);
            if (point.field_2 >> 8 < y)
                field_24c.top--;
            else if (point.field_2 >> 8 > y)
                field_24c.bottom++;
            else if (point.field_0 >> 8 < x)
                field_24c.left--;
            else if (point.field_0 >> 8 > x)
                field_24c.right++;
        }
        if (is_a(field_238, 7)) {
            int column;
            int row;
            unsigned side;
            ((Class_0072c744 *)field_238)->FUN_0042a9e0(direction >> 6, &column, &row, &side);
            if (side == 0)
                field_24c.top++;
            else if (side == 3)
                field_24c.left++;
        }
        field_260 = layer * 0x2000 + height_at(x, y, layer);
        if (field_248) {
            float volume;
            FUN_006ae180(field_24c, &FUN_00477690()->FUN_004c82b0()->field_8, &field_260, &volume);
        }
        field_24.field_4 = field_260;
        if (field_248) {
            if (is_a(field_238, 7)) {
                int column;
                int row;
                unsigned side;
                ((Class_0072c744 *)field_238)->FUN_0042a9e0(direction >> 6, &column, &row, &side);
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
            field_264 = abs(greatest) / field_1a0;
            if (field_264 == 0)
                field_264 = 1;
        }
        if (layer == 1
            && ((field_238 && ((Class_0072c744 *)field_238)->values()->field_7c != 0x19)
                || !field_29c)) {
            int look = ((Class_0072c744 *)field_238)->values()->field_b0;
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
    if (water - 0x20 >= DAT_0099c8b8[y][x] && (DAT_008180a0[y][x] & 0x1fff) > DAT_0099c8b8[y][x])
        return;
    DAT_0099c8b8[y][x] = water - 0x20;
    tell_map(2, x, y, 0);
    DAT_008180a0[y][x] = DAT_008180a0[y][x] & 0xe000 | water;
    tell_map(2, x, y, 0);
    if (!(DAT_008dc8a0[y][x] & 0x7000) && (DAT_008dc8a0[y][x] & 15) != 5)
        DAT_0095c8b8[0][y][x] = water - 0x20;
}

// Finished there at once: a, with what stands on it
void Class_0072c744::FUN_00418d50(int x, int y, int layer, int direction, int a)
{
    RECT tiles = { 0, 0, 0, 0 };
    Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
    int water = -1;
    int height;
    if (layer != 0) {
        if (values()->field_7c != 0x19 || !field_29c) {
            unsigned cells = FUN_00546c20(direction);
            unsigned __int64 rows;
            FUN_0054a2d0(cells & 0xffff, &rows);
            FUN_0054a320(rows, x - (cells >> 30) - 1, y - (cells >> 28 & 3) - 1, &tiles);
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
        FUN_0054a320(rows, x - left - 1, y - up - 1, &tiles);
        RECT level_tiles = tiles;
        if (values()->field_7c == 0x1d) {
            Type_004127b0 point(0, 0, 0);
            int out;
            FUN_00434580(&field_24, field_2a, &point, &out);
            if (point.field_2 >> 8 < y)
                level_tiles.top--;
            else if (point.field_2 >> 8 > y)
                level_tiles.bottom++;
            else if (point.field_0 >> 8 < x)
                level_tiles.left--;
            else if (point.field_0 >> 8 > x)
                level_tiles.right++;
        }
        unsigned side = 0;
        int row = 0;
        int column = 0;
        if (values()->field_7c == 7) {
            FUN_0042a9e0(direction >> 6, &column, &row, &side);
            if (side == 0)
                level_tiles.top++;
            else if (side == 3)
                level_tiles.left++;
        }
        if (field_260 && abs(field_260 - DAT_0099c8b8[y][x]) <= 0x100)
            height = field_260;
        else {
            float volume;
            height = DAT_0099c8b8[y][x];
            FUN_006ae180(level_tiles, &FUN_00477690()->FUN_004c82b0()->field_8, &height, &volume);
        }
        if (values()->field_7c == 7) {
            water = water_before(cells, x - left, y - up, column, row, side, 1, 0);
            if (water == -1)
                water = water_before(cells, x - left, y - up, column, row, side, 2, 0);
            if (water != -1 && water && water + 0x20 < height)
                height = water + 0x20;
        }
        for (int at_y = level_tiles.top; at_y <= level_tiles.bottom; at_y++)
            for (int at_x = level_tiles.left; at_x <= level_tiles.right; at_x++) {
                if (values()->field_7c == 7 && is_wet(at_x, at_y, 0))
                    continue;
                DAT_0099c8b8[at_y][at_x] = height;
                tell_map(2, at_x, at_y, 0);
                if (!(DAT_008dc8a0[at_y][at_x] & 0x7000) && (DAT_008dc8a0[at_y][at_x] & 15) != 5)
                    DAT_0095c8b8[0][at_y][at_x] = height;
            }
        paint(tiles);
        int look = values()->field_b0;
        if (look != -1 && (values()->field_7c != 0x19 || field_29c)) {
            dig_under(tiles, look);
            RECT around;
            around.left = tiles.left - 3;
            around.top = tiles.top - 3;
            around.bottom = tiles.bottom + 2;
            around.right = tiles.right + 2;
            level->FUN_00561180(&around, 1);
        }
    }
    field_24.field_4 = height;
    if (values()->field_7c == 7 && layer == 0 && water > 0 && abs(height - water) < 0x200) {
        // The way ships leave it, dug from one point to the other
        Type_004127b0 from(0, 0, 0);
        Type_004127b0 to(0, 0, 0);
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
        int at_x = from.field_0 >> 8;
        int at_y = from.field_2 >> 8;
        int steps = 0;
        do {
            sink(at_x, at_y, water);
            sink(at_x + 1, at_y, water);
            sink(at_x, at_y + 1, water);
            sink(at_x + 1, at_y + 1, water);
            if (at_x == to.field_0 >> 8 && at_y == to.field_2 >> 8)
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
    if (a && field_fc != 0x23)
        FUN_0041b520();
    int kind = values()->field_7c;
    if (kind != 0x1b && (kind != 0x19 || (field_24.field_4 & 0xe000) != 0x2000)) {
        if (kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15)
            FUN_00477690()->field_134.field_3c++;
        else
            FUN_00477690()->field_134.field_40[1]++;
    }
}
