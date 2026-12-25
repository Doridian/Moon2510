// A vehicle taken off its tile (Vehicle's slot 16, src/vehicle.h): the
// tile left free, or left to those that wait for it.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "player.h"
#include "objectkind.h"

extern "C" const BYTE g_opposite_ways[8];  // the ways back, by way

// What stands on a tile, held; and a flying one, by the height it's at
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

static __forceinline int occupied(DWORD cell, int layer)
{
    return (BYTE)(cell >> (layer * 3 + 12) & 7);
}

// The one that waits for the tile, if there is any
#define LET_GO() clear(waiting, 0)
#define ON_GROUND(x, y, layer) FUN_005499b0(x, y, layer, (CountedObject **)&waiting)
#define IN_AIR(x, y, height) object_at_height(x, y, height, (CountedObject **)&waiting)

// Its tile, or its place in the air, nobody's
static __forceinline void free_tiles(Vehicle *vehicle, int x, int y, int layer)
{
    if (!(vehicle->flags & 0x20000 && occupied(g_tiles[y][x], layer) == 4)
        && !(vehicle->flags & 0x8000000)) {
        vehicle->FUN_00547ad0(vehicle->flies() ? 0x20 : 0x10, x, y, layer, 0);
        if (vehicle->flies() && vehicle->route) {
            if (vehicle->route <= 15) {
                vehicle->FUN_004b22f0(0, x, y, top_half(x, y), ((int)vehicle->route & 15) - 1, 1);
            } else {
                vehicle->LS_004b2930(x, y, 1);
                vehicle->FUN_004b22f0(0, x, y, ((int)vehicle->route & 15) - 1,
                             ((int)(vehicle->route >> 4) & 15) - 1, 1);
            }
        } else {
            vehicle->FUN_00547380(0, x, y, layer, 1);
        }
    }
}

void Vehicle::FUN_004a6000(int a)
{
    CountedObject *object = 0;
    Vehicle *waiting = 0;
    __try {
        ++references;
        int x = tile_x();
        int y = tile_y();
        int layer = position.z >> 13;
        if (a != 1 && flags & 0x20000) {
            // Out of the building it is in or goes into
            int to_x = x, to_y = y;
            if (occupied(g_tiles[y][x], layer) != 4) {
                int way;
                if (this->way & (__int64)0x2000000 << 32)
                    way = (int)this->way & 7;
                else
                    way = g_opposite_ways[(int)this->way & 7];
                step(to_x, to_y, way);
            }
            FUN_00549010(to_x, to_y, layer, &object);
            if (object && IS_A(object, OBJECT_BUILDING))
                ((CActive *)object)->FUN_00547ac0_s334(this);
        }
        x = tile_x();
        y = tile_y();
        layer = position.z >> 13;
        if (flags & 4) {
            free_tiles(this, x, y, layer);
            place_at(&position, &heading, 2);
            if (flags & 0x2000 && !(flags & 0x8000000)) {
                int to_x = x, to_y = y;
                step(to_x, to_y, (int)way & 7);
                if (!flies())
                    FUN_00547380(0, to_x, to_y, layer, 0);
                flags &= ~0x2000;
            }
        }
        if (flags & 0x1000) {
            clear_flags(0x10);
            if (flags & 0x20)
                flags |= 0x10;
            flags &= ~0x1000;
        }
        FUN_004b34c0(field_17c, -1, 0x31, 0x31, 1, 1);
        FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        if (flags & 0x4000) {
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
                int up = route ? (field_15a & 15) - 9 : 0;
                LET_GO();
                IN_AIR(x, y, ((int)route & 15) + 1 + up);
            }
            if ((field_15a & 15) != 15 && waiting)
                waiting->field_15a |= 0xf0;
            flags |= 0x10000;
        }
        if (flags & 0x10000 && !(flags & 0x8000000)) {
            // Another waits for it: it can go on
            int way = field_15a >> 4;
            if (way < 8) {
                int to_x = x, to_y = y;
                step(to_x, to_y, g_opposite_ways[field_15a >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                DWORD &cell = g_tiles[y][x];
                if (occupied(cell, layer) != 4)
                    cell = cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
                to_x = x, to_y = y;
                step(to_x, to_y, g_opposite_ways[field_15a >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->can_start = 1;
                    waiting->flags |= 0x2000;
                    waiting->flags &= ~0x4000;
                    waiting->flags |= 0x10000;
                }
            } else if (way == 8) {
                LET_GO();
                IN_AIR(x, y, 0);
                LET_GO();
                IN_AIR(x, y, top_half(x, y));
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->can_start = 1;
                    waiting->FUN_00547380(1, x, y, layer, 1);
                    waiting->flags |= 0x2000;
                    waiting->flags &= ~0x4000;
                    waiting->flags |= 0x10000;
                }
            } else if (way >= 9 && way <= 11) {
                int height = ((int)route & 15) - 1;
                if (height < 4) {
                    LET_GO();
                    ON_GROUND(x, y, 0);
                    if (!waiting)
                        IN_AIR(x, y, top_half(x, y));
                } else {
                    LET_GO();
                    IN_AIR(x, y, ((int)route & 15) - 3);
                }
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->can_start = 1;
                    waiting->flags &= ~0x4000;
                    waiting->flags |= 0x2000;
                    waiting->flags |= 0x10000;
                    if (!(waiting->flags & 0x40000)) {
                        DAT_007e80a0[y][x] |= 1 << (((int)waiting->route & 15) + 1);
                        waiting->route += 0x10;
                    } else {
                        DAT_007e80a0[y][x] |= 1;
                        DAT_007e80a0[y][x] |= 2;
                        waiting->route = 0x11;
                        waiting->flags |= 0x100000;
                    }
                }
            }
        }
    } __except (1) {
    }
    flags &= ~0x1c000;
    if (a == 0 || a == 2)
        player_part()->FUN_004cb810(this, a ? 3 : 0);
    ScriptedUnit::FUN_0040d610(a);
    Vehicle *self = this;
    let_go(self);
    let_go(waiting);
    let_go(object);
}
