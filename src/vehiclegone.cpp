// A vehicle taken off its tile (Class_00732688's slot 16, src/vehicle.h): the
// tile left free, or left to those that wait for it.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "player.h"

extern "C" const BYTE DAT_0073a888[8];   // the ways back, by way

// What stands on a tile, held; and a flying one, by the height it's at
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, Class_0073d150 **out);
extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);

static __forceinline int occupied(DWORD cell, int layer)
{
    return (BYTE)(cell >> (layer * 3 + 12) & 7);
}

// The one that waits for the tile, if there is any
#define LET_GO() clear(waiting, 0)
#define ON_GROUND(x, y, layer) FUN_005499b0(x, y, layer, (Class_0073d150 **)&waiting)
#define IN_AIR(x, y, height) FUN_00549c30(x, y, height, (Class_0073d150 **)&waiting)

void Class_00732688::FUN_004a6000(int a)
{
    Class_0073d150 *object = 0;
    Class_00732688 *waiting = 0;
    __try {
        ++field_8;
        int x = tile_x();
        int y = tile_y();
        int layer = field_24.field_4 >> 13;
        if (a != 1 && field_4 & 0x20000) {
            // Out of the building it is in or goes into
            int to_x = x, to_y = y;
            if (occupied(DAT_008dc8a0[y][x], layer) != 4) {
                int way;
                if (field_128 & (__int64)0x2000000 << 32)
                    way = (int)field_128 & 7;
                else
                    way = DAT_0073a888[(int)field_128 & 7];
                step(to_x, to_y, way);
            }
            FUN_00549010(to_x, to_y, layer, &object);
            if (object && (object->FUN_00404110() & 0x10101) == 0x10101)
                ((Class_0072b6fc *)object)->FUN_00547ac0_s334((int)this);
        }
        x = tile_x();
        y = tile_y();
        layer = field_24.field_4 >> 13;
        if (field_4 & 4) {
            if (!(field_4 & 0x20000 && occupied(DAT_008dc8a0[y][x], layer) == 4)
                && !(field_4 & 0x8000000)) {
                FUN_00547ad0(flies() ? 0x20 : 0x10, x, y, layer, 0);
                if (flies() && field_138) {
                    if (field_138 <= 15) {
                        FUN_004b22f0(0, x, y, top_half(x, y), ((int)field_138 & 15) - 1, 1);
                    } else {
                        LS_004b2930(x, y, 1);
                        FUN_004b22f0(0, x, y, ((int)field_138 & 15) - 1,
                                     ((int)(field_138 >> 4) & 15) - 1, 1);
                    }
                } else {
                    FUN_00547380(0, x, y, layer, 1);
                }
            }
            FUN_00477700(&field_24, &field_2a, 2);
            if (field_4 & 0x2000 && !(field_4 & 0x8000000)) {
                int to_x = x, to_y = y;
                step(to_x, to_y, (int)field_128 & 7);
                if (!flies())
                    FUN_00547380(0, to_x, to_y, layer, 0);
                field_4 &= ~0x2000;
            }
        }
        if (field_4 & 0x1000) {
            FUN_00477880(0x10);
            if (field_4 & 0x20)
                field_4 |= 0x10;
            field_4 &= ~0x1000;
        }
        FUN_004b34c0(field_17c, -1, 0x31, 0x31, 1, 1);
        FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        if (field_4 & 0x4000) {
            // It waited itself: the one it waited for told that nobody does
            int way = field_15a & 15;
            if (way < 8) {
                int to_x = x, to_y = y;
                step(to_x, to_y, way);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
            } else if (way == 8) {
                LET_GO();
                ON_GROUND(x, y, layer);
            } else if (way >= 9 && way <= 11) {
                int up = field_138 ? (field_15a & 15) - 9 : 0;
                LET_GO();
                IN_AIR(x, y, ((int)field_138 & 15) + 1 + up);
            }
            if ((field_15a & 15) != 15 && waiting)
                waiting->field_15a |= 0xf0;
            field_4 |= 0x10000;
        }
        if (field_4 & 0x10000 && !(field_4 & 0x8000000)) {
            // Another waits for it: it can go on
            int way = field_15a >> 4;
            if (way < 8) {
                int to_x = x, to_y = y;
                step(to_x, to_y, DAT_0073a888[field_15a >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                DWORD &cell = DAT_008dc8a0[y][x];
                if (occupied(cell, layer) != 4)
                    cell = cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
                to_x = x, to_y = y;
                step(to_x, to_y, DAT_0073a888[field_15a >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->field_160 = 1;
                    waiting->field_4 |= 0x2000;
                    waiting->field_4 &= ~0x4000;
                    waiting->field_4 |= 0x10000;
                }
            } else if (way == 8) {
                LET_GO();
                IN_AIR(x, y, 0);
                LET_GO();
                IN_AIR(x, y, top_half(x, y));
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->field_160 = 1;
                    waiting->FUN_00547380(1, x, y, layer, 1);
                    waiting->field_4 |= 0x2000;
                    waiting->field_4 &= ~0x4000;
                    waiting->field_4 |= 0x10000;
                }
            } else if (way >= 9 && way <= 11) {
                int height = ((int)field_138 & 15) - 1;
                if (height < 4) {
                    LET_GO();
                    ON_GROUND(x, y, 0);
                    if (!waiting)
                        IN_AIR(x, y, top_half(x, y));
                } else {
                    LET_GO();
                    IN_AIR(x, y, ((int)field_138 & 15) - 3);
                }
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->field_160 = 1;
                    waiting->field_4 &= ~0x4000;
                    waiting->field_4 |= 0x2000;
                    waiting->field_4 |= 0x10000;
                    if (!(waiting->field_4 & 0x40000)) {
                        DAT_007e80a0[y][x] |= 1 << (((int)waiting->field_138 & 15) + 1);
                        waiting->field_138 += 0x10;
                    } else {
                        DAT_007e80a0[y][x] |= 1;
                        DAT_007e80a0[y][x] |= 2;
                        waiting->field_138 = 0x11;
                        waiting->field_4 |= 0x100000;
                    }
                }
            }
        }
    } __except (1) {
    }
    field_4 &= ~0x1c000;
    if (a == 0 || a == 2)
        FUN_00477690()->FUN_004cb810(this, a ? 3 : 0);
    Class_0073619c::FUN_0040d610(a);
    Class_00732688 *self = this;
    let_go(self);
    let_go(waiting);
    let_go(object);
}
