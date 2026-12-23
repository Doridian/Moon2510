// The buildings (Class_0072c744, src/building.h) and the tiles they stand
// on: what goes with each of its footprint's when it's put there or taken
// away, and what flies over them moved out of the way or hit.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "command.h"
#include "mesh.h"

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);
// What stands or flies on a tile at a height in tiles, into a slot
extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);

// The ground's height by tile, its low 12 bits in halves
extern "C" WORD DAT_007c00a0[256][256];

// How high the footprint's cell is, turned to a facing
static __forceinline int cell_height(const Class_0073ae94 *mesh, int facing, int along, int down)
{
    switch (facing) {
    case 0:
        return (WORD)mesh->field_17c[along * 4 + 3 - down];
    case 1:
        return (WORD)mesh->field_17c[along + down * 4];
    case 2:
        return (WORD)mesh->field_17c[12 - along * 4 + down];
    default:
        return (WORD)mesh->field_17c[15 - along - down * 4];
    }
}

// Slot 357: each tile of the footprint told what stands there and how high
// (what 0: nothing any more), its highest point kept, and the tiles around
// shown again. Not for what stands on another's
void Class_0072c744::FUN_00419e80(int what, int x, int y, int layer, int direction)
{
    if (!what
        && ((field_120 & 0x10 && values()->field_ac != -1)
            || (field_fc == 0x1a && field_150 == 0x17 && field_25c != -1)))
        return;
    if (layer == -1 || y == -1 || x == -1) {
        x = field_24.tile_x();
        y = field_24.tile_y();
        layer = field_24.layer();
    }
    if (direction == -1)
        direction = field_2a;
    unsigned cells = FUN_00546c20(direction);
    int cell = 0x8000;
    int left = x - (cells >> 30);
    int up = cells >> 28 & 3;
    int top = y - up;
    cells &= 0xffff;
    int down;
    int along;
    if (!what) {
        for (down = 0; down < 4; down++)
            for (along = 0; along < 4; along++) {
                if (cell & cells) {
                    int height = cell_height(field_14, direction >> 6, along, down);
                    FUN_0054bcf0(0, left + along, top + down, layer, height);
                    FUN_00547ad0(0x40, left + along, top + down, layer, 0);
                }
                cell >>= 1;
            }
    } else {
        int highest = -10;
        for (down = 0; down < 4; down++)
            for (along = 0; along < 4; along++) {
                if (cell & cells) {
                    int height = cell_height(field_14, direction >> 6, along, down);
                    FUN_0054bcf0(what, left + along, top + down, layer, height);
                    FUN_00547ad0(0x40, left + along, top + down, layer, 1);
                    if (height > highest) {
                        highest = height;
                        x = left + along;
                        y = top + down;
                    }
                }
                cell >>= 1;
            }
        field_104.field_0 = (WORD)(x * 0x100 + 0x80);
        field_104.field_2 = (WORD)(y * 0x100 + 0x80);
        field_104.field_4 = (WORD)(field_24.field_4 + highest);
    }
    unsigned __int64 rows;
    RECT edges = { 0, 0, 0, 0 };
    FUN_0054a2d0(cells, &rows);
    FUN_0054a320(rows, left - 1, top - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&edges, layer);
}

// What's on a tile at a height hit by it
__forceinline void hit_at(int x, int y, int height, Class_0073d150 *&found)
{
    FUN_00549c30(x, y, height, &found);
    if (found) {
        Class_0072b6fc *unit = (Class_0072b6fc *)found;
        unit->FUN_0054a1c0(&unit->field_24, 0, 0x7fff, 3);
    }
}

// Or told to fly away, five tiles on, unless it's going somewhere else
// already
__forceinline void drive_off(int x, int y, int height, Class_0073d150 *&found)
{
    FUN_00549c30(x, y, height, &found);
    if (found) {
        Class_00732688 *vehicle = (Class_00732688 *)found;
        if (!vehicle->IsMoving()
            || vehicle->FUN_005487b0(vehicle->field_11c, vehicle->field_11d, 0)) {
            Class_0072dd94 *command = make_command(7);
            command->field_10[1] = (BYTE)y;
            command->field_10[0] = (BYTE)(x + 5);
            command->field_10[2] = 0;
            vehicle->FUN_005463a0_s346(command);
            command->give_up();
        }
    }
}

// What flies over its tiles as it goes up or down by so much: what it
// touches is hit; put there (a), what's under or over it is sent away
void Class_0072c744::FUN_0041aef0(int a, int by)
{
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    Class_0073d150 *found = 0;
    if (a && field_120 & 0x10) {
        int base = (field_24.field_4 - 2 * (DAT_007c00a0[y][x] & 0xfff)) / 64;
        if (base > 14)
            return;
        unsigned cells = field_14->field_1ac[field_2a >> 6];
        int left = x - (cells >> 30);
        int top = y - (cells >> 28 & 3);
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & (cells & 0xffff)) {
                    int at_x = left + along;
                    int at_y = top + down;
                    if (DAT_007e80a0[at_y][at_x] & 0x7fff) {
                        int highest = (cell_height(field_14, field_2a >> 6, along, down) >> 6) + base;
                        if (highest > 14)
                            highest = 14;
                        int height;
                        for (height = base; height <= highest; height++)
                            hit_at(at_x, at_y, height, found);
                        for (; height <= 14; height++)
                            drive_off(at_x, at_y, height, found);
                    }
                }
                cell >>= 1;
            }
    } else {
        int base = (field_24.field_4 - 2 * (DAT_007c00a0[y][x] & 0xfff)) / 64;
        if (base < 1 || base > 16)
            return;
        int count;
        if (base < 15) {
            if (!a) {
                count = by / 64;
                if (count == 0)
                    count = 1;
                if (count > base + 1)
                    count = base + 1;
            } else
                count = 1;
        } else {
            if (!a)
                return;
            base = 14;
            count = 0;
        }
        unsigned cells = field_14->field_1ac[field_2a >> 6];
        int left = x - (cells >> 30);
        int top = y - (cells >> 28 & 3);
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & (cells & 0xffff)) {
                    int at_x = left + along;
                    int at_y = top + down;
                    if (DAT_007e80a0[at_y][at_x] & 0x7fff) {
                        int up = cell_height(field_14, field_2a >> 6, along, down) >> 6;
                        if (up + base > 14)
                            up = 14 - base;
                        int i;
                        for (i = -up; i < count; i++)
                            hit_at(at_x, at_y, base - i, found);
                        if (a)
                            for (i = base - count; i >= 0; i--)
                                drive_off(at_x, at_y, i, found);
                    }
                }
                cell >>= 1;
            }
    }
    let_go(found);
}
