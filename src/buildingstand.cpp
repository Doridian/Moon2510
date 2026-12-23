// Whether a building (Class_0072c744, src/building.h) can stand somewhere:
// each tile of its footprint free, its doors' tiles open to vehicles, the
// ground level enough, and no building beside it much higher or lower.
#include <windows.h>
#include "building.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "mesh.h"

extern "C" BYTE DAT_007b00a0[256][256];     // by tile the tunnels' look; 'A' where none

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a280(unsigned bits, unsigned __int64 *joined);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height, float *volume);
extern "C" int __stdcall FUN_006af180(const int *corners);
// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);

// A cell of a footprint with a cell more on each side, by its bit
static __forceinline int has_cell(unsigned __int64 rows, int down, int along)
{
    return (((unsigned __int64)1 << (45 - down * 8 - along)) & rows) != 0;
}

static __forceinline int is_inside(const RECT &edges, int x, int y)
{
    return x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom;
}

// Whether a vehicle can be on a tile: no building there, and its ground one
// they can drive on
static __forceinline int is_open(const Type_004127b0 &point)
{
    unsigned tile = DAT_008dc8a0[point.field_2 >> 8][point.field_0 >> 8];
    if (((BYTE)(tile >> ((BYTE)point.field_4 * 3 + 12)) & 7) == 4)
        return 0;
    BYTE ground;
    if (point.field_4 == 0)
        ground = (BYTE)tile & 15;
    else
        ground = tile >> ((BYTE)point.field_4 + 18) & 1 ? 0 : 15;
    return ((DAT_0073a890 & 0xffff) & 1 << ground) != 0;
}

// Whether none is on the tile already, or it's of no matter: any, or it's
// the one tile that may be taken
static __forceinline int is_free(int x, int y, int any, int one, const Type_004127b0 *taken)
{
    unsigned tile = DAT_008dc8a0[y][x];
    if (!(tile & 0x7000) && (tile & 15) != 5)
        return 1;
    return any || (one && x == taken->field_0 && y == taken->field_2 && taken->field_4 == 0);
}

// Whether a building stands on a tile beside, over 0x30 higher or lower
static __forceinline int is_uneven(int x, int y, int height, Held<Class_0072c744> &found)
{
    if ((DAT_008dc8a0[y][x] & 0x7000) != 0x4000)
        return 0;
    FUN_00549010(x, y, 0, (Class_0073d150 **)&found.field_0);
    if (!found.field_0 || (found.field_0->FUN_00404110() & 0x10101) != 0x10101)
        return 0;
    int at = found.field_0->field_fc == 0x24 ? found.field_0->field_260
                                             : found.field_0->field_24.field_4;
    return abs(at - height) > 0x30;
}

// 0 if it can't; else what FUN_0042a030 says of its supply
BYTE Class_0072c744::FUN_00428630(const Type_004127b0 *position, int direction, int any, int one,
                                  Type_004127b0 *taken)
{
    RECT edges = { 0, 0, 0, 0 };
    Held<Class_0072c744> found(0, 0);
    int down;
    int along;
    if (!FUN_00477690()->LS_004d1090(position->field_0, position->field_2, position->field_4))
        return 0;
    if (position->field_4 == 1 && values()->field_7c != 0x19)
        return 0;
    if (values()->field_7c == 7)
        return FUN_004292d0(position, direction, any, one, taken);
    unsigned cells = field_14->field_1ac[direction];
    edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    cells &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 rows;
    FUN_0054a280(cells, &around);
    FUN_0054a2d0(cells, &rows);
    around &= ~rows;
    // Those that stand on what the ground has there
    int on_it = values()->field_7c == 9 || values()->field_7c == 0x1f || values()->field_7c == 0x20;
    int some = 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(rows, down, along))
                continue;
            int x = position->field_0 - left - 1 + along;
            int y = position->field_2 - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            int ground = DAT_008dc8a0[y][x] & 15;
            if (ground != 0 && ground != 2 && ground != 4 && ground != 7)
                return 0;
            if (!on_it && DAT_009bc8b8[y][x])
                return 0;
            if (!is_free(x, y, any, one, taken))
                return 0;
            if (FUN_0042a240(x, y, 0, &edges))
                return 0;
            if (values()->field_7c == 0x19 && FUN_0042a240(x, y, 1, &edges))
                return 0;
            if (on_it && DAT_009bc8b8[y][x])
                some = 1;
        }
    if (values()->field_7c == 0x19)
        for (down = 0; down < 6; down++)
            for (along = 0; along < 6; along++) {
                if (!has_cell(rows, down, along))
                    continue;
                int x = position->field_0 - left - 1 + along;
                int y = position->field_2 - up - 1 + down;
                if (!is_inside(edges, x, y))
                    return 0;
                if (position->field_4 == 1 && !(DAT_008dc8a0[y][x] & 0x80000))
                    return 0;
                if (!(DAT_008dc8a0[y][x] & 0x80000) && DAT_007b00a0[y][x] == 'A')
                    return 0;
                if (DAT_008dc8a0[y][x] & 0x38000
                    && !(one && x == taken->field_0 && y == taken->field_2 && taken->field_4 == 1))
                    return 0;
            }
    Type_004127b0 first(0, 0, 0);
    Type_004127b0 second(0, 0, 0);
    int has_first = 0;
    int kind = values()->field_7c;
    if (kind == 6 || kind == 0x21 || kind == 5 || kind == 0x10 || kind == 0x19 || kind == 0x1e
        || kind == 0x1d
        || ((kind == 9 || kind == 0x1f || kind == 0x20 || kind == 10 || kind == 0xb)
            && values()->field_f4 & 0x31)) {
        Type_004127b0 offset(0, 0, 0);
        int has_second = 0;
        WORD x = position->field_0 * 256 + 128;
        WORD y = position->field_2 * 256 + 128;
        if (kind == 6 || kind == 0x21 || kind == 5 || kind == 0x10 || kind == 0x1e) {
            field_14->FUN_005f0100(0x2f, direction << 6, &offset);
            if ((short)offset.field_0 != -0x8000) {
                first.field_0 = offset.field_0 + x;
                first.field_2 = offset.field_2 + y;
                first.field_4 = 0;
                has_first = 1;
            }
        } else if (kind == 0x19) {
            field_14->FUN_005f0100(0x2f, direction << 6, &offset);
            if ((short)offset.field_0 != -0x8000) {
                first.field_0 = offset.field_0 + x;
                first.field_2 = offset.field_2 + y;
                first.field_4 = position->field_4;
                has_first = 1;
                if (first.field_4 == 0) {
                    if (DAT_008dc8a0[first.field_2 >> 8][first.field_0 >> 8] & 0x80000) {
                        second.field_0 = first.field_0;
                        second.field_2 = first.field_2;
                        second.field_4 = 1;
                        has_second = 1;
                    } else if (DAT_007b00a0[first.field_2 >> 8][first.field_0 >> 8] == 'A')
                        return 0;
                } else {
                    second.field_0 = first.field_0;
                    second.field_2 = first.field_2;
                    second.field_4 = 0;
                    has_second = 1;
                }
            }
        } else if (kind == 0x1d) {
            field_14->FUN_005f0100(0x30, direction << 6, &offset);
            if ((short)offset.field_0 != -0x8000) {
                first.field_0 = offset.field_0 + x;
                first.field_2 = offset.field_2 + y;
                first.field_4 = 0;
                has_first = 1;
            }
        } else {
            field_14->FUN_005f0100(0x14, direction << 6, &offset);
            if ((short)offset.field_0 != -0x8000) {
                first.field_0 = offset.field_0 + x;
                first.field_2 = offset.field_2 + y;
                first.field_4 = 0;
                has_first = 1;
            }
            field_14->FUN_005f0100(0x15, direction << 6, &offset);
            if ((short)offset.field_0 != -0x8000) {
                second.field_0 = offset.field_0 + x;
                second.field_2 = offset.field_2 + y;
                second.field_4 = 0;
                has_second = 1;
            }
        }
        if (has_first && !is_open(first))
            return 0;
        if (has_second && !is_open(second))
            return 0;
    }
    RECT tiles = { 0, 0, 0, 0 };
    unsigned __int64 own;
    FUN_0054a2d0(cells, &own);
    FUN_0054a320(own, position->field_0 - left - 1, position->field_2 - up - 1, &tiles);
    int height;
    float volume;
    if (!FUN_006ae180(tiles, &FUN_00477690()->FUN_004c82b0()->field_8, &height, &volume))
        return 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(around, down, along))
                continue;
            int x = position->field_0 - left - 1 + along;
            int y = position->field_2 - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            if (is_uneven(x, y, height, found))
                return 0;
        }
    if (on_it && !some)
        return 0;
    if (has_first) {
        // The door's tile with the ground levelled round it
        int x = first.field_0 >> 8;
        int y = first.field_2 >> 8;
        int corners[4];
        for (int i = 0; i < 4; i++) {
            int at_x = i == 1 || i == 2 ? x + 1 : x;
            int at_y = i >= 2 ? y + 1 : y;
            corners[i] = at_x >= tiles.left && at_x <= tiles.right && at_y >= tiles.top
                                 && at_y <= tiles.bottom
                             ? height
                             : DAT_0099c8b8[at_y][at_x];
        }
        if (!FUN_006af180(corners))
            return 0;
    }
    if (values()->field_7c == 0x19)
        return FUN_0042a030(position, values()->field_d4 * 2);
    return FUN_0042a030(position, values()->field_d4);
}

// The same for a harbour, whose door's side has to be at the water
BYTE Class_0072c744::FUN_004292d0(const Type_004127b0 *position, int direction, int any, int one,
                                  Type_004127b0 *taken)
{
    RECT edges = { 0, 0, 0, 0 };
    Held<Class_0072c744> found(0, 0);
    int down;
    int along;
    int i;
    unsigned cells = field_14->field_1ac[direction];
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    int column;
    int row;
    unsigned side;
    FUN_0042a9e0(direction, &column, &row, &side);
    int door_x = position->field_0 - left + column;
    int door_y = position->field_2 - up + row;
    int wet = 0;
    switch (side) {
    case 0:
        for (i = 0; i < 4; i++)
            if (1 << (15 - row * 4 - i) & cells
                && DAT_0073a894 & 1 << (DAT_008dc8a0[door_y - 1][position->field_0 - left + i] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 1:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column)
                && DAT_0073a894 & 1 << (DAT_008dc8a0[position->field_2 - up + i][door_x + 1] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 2:
        for (i = 0; i < 4; i++)
            if (1 << (15 - row * 4 - i) & cells
                && DAT_0073a894 & 1 << (DAT_008dc8a0[door_y + 1][position->field_0 - left + i] & 15)) {
                wet = 1;
                break;
            }
        break;
    case 3:
        for (i = 0; i < 4; i++)
            if (cells & 1 << (15 - i * 4 - column)
                && DAT_0073a894 & 1 << (DAT_008dc8a0[position->field_2 - up + i][door_x - 1] & 15)) {
                wet = 1;
                break;
            }
        break;
    }
    if (!wet)
        return 0;
    cells &= 0xffff;
    edges = FUN_00477690()->FUN_004c82b0()->field_8;
    unsigned __int64 around;
    unsigned __int64 rows;
    FUN_0054a280(cells, &around);
    FUN_0054a2d0(cells, &rows);
    around &= ~rows;
    int margin = FUN_00477690()->FUN_004c82b0()->field_34;
    if (door_x - edges.left - margin < 4 || edges.right - margin - door_x < 4
        || door_y - edges.top - margin < 4 || edges.bottom - margin - door_y < 4)
        return 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(rows, down, along))
                continue;
            int x = position->field_0 - left - 1 + along;
            int y = position->field_2 - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            int ground = DAT_008dc8a0[y][x] & 15;
            if (ground != 0 && ground != 2 && ground != 4 && ground != 6 && ground != 7)
                return 0;
            if (DAT_009bc8b8[y][x])
                return 0;
            if (!is_free(x, y, any, one, taken))
                return 0;
            if (FUN_0042a240(x, y, 0, &edges))
                return 0;
            if (values()->field_7c == 0x19 && FUN_0042a240(x, y, 1, &edges))
                return 0;
        }
    Type_004127b0 point((WORD)(position->field_0 * 256 + 128),
                        (WORD)(position->field_2 * 256 + 128), 0);
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x2f, direction << 6, &offset);
    if ((short)offset.field_0 != -0x8000) {
        point.field_0 += offset.field_0;
        point.field_2 += offset.field_2;
        if ((DAT_008dc8a0[point.field_2 >> 8][point.field_0 >> 8] & 0x7000) == 0x4000)
            return 0;
    }
    RECT tiles = { 0, 0, 0, 0 };
    unsigned __int64 own;
    FUN_0054a2d0(cells, &own);
    FUN_0054a320(own, position->field_0 - left - 1, position->field_2 - up - 1, &tiles);
    int height;
    float volume;
    if (!FUN_006ae180(tiles, &FUN_00477690()->FUN_004c82b0()->field_8, &height, &volume))
        return 0;
    for (down = 0; down < 6; down++)
        for (along = 0; along < 6; along++) {
            if (!has_cell(around, down, along))
                continue;
            int x = position->field_0 - left - 1 + along;
            int y = position->field_2 - up - 1 + down;
            if (!is_inside(edges, x, y))
                return 0;
            if (is_uneven(x, y, height, found))
                return 0;
        }
    return FUN_0042a030(position, values()->field_d4);
}
