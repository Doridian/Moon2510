// A vehicle taken off its tile (Vehicle::own_leave_map, src/vehicle.h): the
// tile left free, or left to those that wait for it.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "player.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitactions.h"
#include "vehiclebits.h"


// What stands on a tile, held; and a flying one, by the height it's at
extern "C" void __stdcall standing_vehicle_on(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

static __forceinline int occupied(DWORD cell, int layer)
{
    return (BYTE)(cell >> (layer * 3 + 12) & 7);
}

// The one that waits for the tile, if there is any
#define LET_GO() clear(waiting, 0)
#define ON_GROUND(x, y, layer) standing_vehicle_on(x, y, layer, (CountedObject **)&waiting)
#define IN_AIR(x, y, height) object_at_height(x, y, height, (CountedObject **)&waiting)

// Its tile, or its place in the air, nobody's
static __forceinline void free_tiles(Vehicle *vehicle, int x, int y, int layer)
{
    if (!(vehicle->flags & FLAG_THROUGH_BUILDING
        && occupied(g_tiles[y][x], layer) == OCCUPANT_BUILDING)
        && !(vehicle->flags & FLAG_FALLING)) {
        vehicle->show_on_tile(vehicle->flies() ? 0x20 : 0x10, x, y, layer, 0);
        if (vehicle->flies() && vehicle->route) {
            if (vehicle->route <= 15) {
                vehicle->occupy_heights(0, x, y, top_half(x, y), ((int)vehicle->route & 15) - 1, 1);
            } else {
                vehicle->give_up_route_heights(x, y, 1);
                vehicle->occupy_heights(0, x, y, ((int)vehicle->route & 15) - 1,
                             ((int)(vehicle->route >> 4) & 15) - 1, 1);
            }
        } else {
            vehicle->set_footprint_tiles(0, x, y, layer, 1);
        }
    }
}

void Vehicle::own_leave_map(int how)
{
    CountedObject *object = 0;
    Vehicle *waiting = 0;
    __try {
        ++references;
        int x = tile_x();
        int y = tile_y();
        int layer = position.z >> 13;
        if (how != 1 && flags & FLAG_THROUGH_BUILDING) {
            // Out of the building it is in or goes into
            int to_x = x, to_y = y;
            if (occupied(g_tiles[y][x], layer) != OCCUPANT_BUILDING) {
                int way;
                if (this->way & (__int64)0x2000000 << 32)
                    way = (int)this->way & 7;
                else
                    way = g_opposite_ways[(int)this->way & 7];
                step(to_x, to_y, way);
            }
            first_object_on(to_x, to_y, layer, &object);
            if (object && IS_A(object, OBJECT_BUILDING))
                ((CActive *)object)->forget_leaving_vehicle(this);
        }
        x = tile_x();
        y = tile_y();
        layer = position.z >> 13;
        if (flags & FLAG_ON_MAP) {
            free_tiles(this, x, y, layer);
            place_at(&position, &heading, 2);
            if (flags & FLAG_NEXT_TILE_TAKEN && !(flags & FLAG_FALLING)) {
                int to_x = x, to_y = y;
                step(to_x, to_y, (int)way & 7);
                if (!flies())
                    set_footprint_tiles(0, to_x, to_y, layer, 0);
                flags &= ~FLAG_NEXT_TILE_TAKEN;
            }
        }
        if (flags & FLAG_MOVING) {
            end_sounds(SOUND_RUNS);
            if (flags & FLAG_REPAIRS_ITSELF)
                flags |= FLAG_REPAIRING;
            flags &= ~FLAG_MOVING;
        }
        replace_effects(moving_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
        replace_effects(ground_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
        if (flags & FLAG_WAITS_FOR_ROOM) {
            // It waited itself: the one it waited for told that nobody does
            int way = waited_way & 15;
            if (way < 8) {
                int to_x = x, to_y = y;
                step(to_x, to_y, way);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
            } else if (way == 8) {
                LET_GO();
                ON_GROUND(x, y, layer);
            } else if (way >= 9 && way <= 11) {
                int up = route ? (waited_way & 15) - 9 : 0;
                LET_GO();
                IN_AIR(x, y, ((int)route & 15) + 1 + up);
            }
            if ((waited_way & 15) != 15 && waiting)
                waiting->waited_way |= 0xf0;
            flags |= FLAG_MAKES_ROOM;
        }
        if (flags & FLAG_MAKES_ROOM && !(flags & FLAG_FALLING)) {
            // Another waits for it: it can go on
            int way = waited_way >> 4;
            if (way < 8) {
                int to_x = x, to_y = y;
                step(to_x, to_y, g_opposite_ways[waited_way >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                DWORD &cell = g_tiles[y][x];
                if (occupied(cell, layer) != OCCUPANT_BUILDING)
                    cell = cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
                to_x = x, to_y = y;
                step(to_x, to_y, g_opposite_ways[waited_way >> 4]);
                LET_GO();
                ON_GROUND(to_x, to_y, layer);
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->step_ticks_left = 1;
                    waiting->flags |= FLAG_NEXT_TILE_TAKEN;
                    waiting->flags &= ~FLAG_WAITS_FOR_ROOM;
                    waiting->flags |= FLAG_MAKES_ROOM;
                }
            } else if (way == 8) {
                LET_GO();
                IN_AIR(x, y, 0);
                LET_GO();
                IN_AIR(x, y, top_half(x, y));
                if (waiting) {
                    if (waiting->is_free_in_air())
                        waiting->step_ticks_left = 1;
                    waiting->set_footprint_tiles(1, x, y, layer, 1);
                    waiting->flags |= FLAG_NEXT_TILE_TAKEN;
                    waiting->flags &= ~FLAG_WAITS_FOR_ROOM;
                    waiting->flags |= FLAG_MAKES_ROOM;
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
                        waiting->step_ticks_left = 1;
                    waiting->flags &= ~FLAG_WAITS_FOR_ROOM;
                    waiting->flags |= FLAG_NEXT_TILE_TAKEN;
                    waiting->flags |= FLAG_MAKES_ROOM;
                    if (!(waiting->flags & FLAG_ON_GROUND)) {
                        g_heights_taken[y][x] |= 1 << (((int)waiting->route & 15) + 1);
                        waiting->route += 0x10;
                    } else {
                        g_heights_taken[y][x] |= 1;
                        g_heights_taken[y][x] |= 2;
                        waiting->route = 0x11;
                        waiting->flags |= FLAG_TAKES_OFF;
                    }
                }
            }
        }
    } __except (1) {
    }
    flags &= ~FLAGS_ROOM;
    if (how == 0 || how == 2)
        player_part()->remove_vehicle(this, how ? 3 : 0);
    ScriptedUnit::own_leave_map(how);
    Vehicle *self = this;
    let_go(self);
    let_go(waiting);
    let_go(object);
}
