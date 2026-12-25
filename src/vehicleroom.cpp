// The vehicles making room for each other: one that finds another where it
// goes has it move aside, by the way that takes the fewest ticks, and those
// in that one's way in turn. And the effects that go with a vehicle.
#include <windows.h>
#include "vehicle.h"
#include "player.h"
#include "effects.h"
#include "mesh.h"
#include "mapfind.h"
#include "region.h"
#include "lists.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);
extern "C" WORD next_room_search_number();  // a new number for a search
extern "C" WORD g_room_search_number;   // the last one
extern "C" const signed char g_way_steps_x[8];  // the ways' steps in x,
extern "C" const signed char g_way_steps_y[8];  // and in y;

int Vehicle::ask_for_room(int x, int y, int layer, int way, int steps,
                          unsigned __int64 route)
{
    Vehicle *other;
    if (way < 8 && (!flies() || flags & FLAGS_DOWN) || way == 8) {
        other = 0;
        standing_vehicle_on(x, y, layer, (CountedObject **)&other);
    } else {
        other = 0;
        object_at_height(x, y, layer, (CountedObject **)&other);
    }
    if (!other)
        return -20;
    if (!IS_A(other, OBJECT_VEHICLE)) {
        other->give_up();
        return -20;
    }
    if (!other->flies()) {
        int wait;
        if (other->is_free())
            wait = -(int)other->step_ticks_left;
        else
            wait = other->ticks_of_steps(0, 0);
        if (wait > 0) {
            release(other);
            return -1 - wait;
        }
    } else if (!is_free_in_air()) {         // itself, not the other
        other->give_up();
        return -20;
    }
    room_search_number = next_room_search_number();
    room_search_ticks = 0xffff;
    int ticks = other->ticks_to_make_room(steps, route, !flies() || flags & FLAGS_DOWN ? 2 : 0);
    if (ticks < 0) {
        release(other);
        return ticks;
    }
    flags = flags & ~(FLAG_LETS_ANOTHER_GO | FLAG_MAKES_ROOM) | FLAG_WAITS_FOR_ROOM;
    waited_way = way | 0xf0;
    ticks = other->make_room(ticks, way);
    release(other);
    return -ticks;
}

int Vehicle::ticks_to_make_room(int steps, unsigned __int64 route, int up)
{
    int best = 0x7fffffff;
    Vehicle *other = 0;
    if (room_search_number == g_room_search_number)
        return (short)room_search_ticks;
    room_search_number = g_room_search_number;
    room_search_ticks = 0xffff;
    if (flags & (FLAGS_ROOM | FLAG_THROUGH_BUILDING | FLAGS_STAYS))
        return -1;
    int x = tile_x();
    int y = tile_y();
    int on = layer();
    if (flies()) {
        if (!is_free_in_air())
            return -1;
        if ((!flies() || flags & FLAGS_DOWN) && player_part()->get_level()->wind_strength >= 12)
            return -1;
        if (((unsigned)this->route & 15) + up < 15) {
            if (!(g_heights_taken[y][x] & 1 << ((this->route ? up : 0) + ((unsigned)this->route & 15) + 1))) {
                int ticks = (up * 5 + 5) * 2;
                if (ticks >= 0) {
                    best = ticks;
                    waited_way = up + 9;
                }
            } else {
                release(other);
                other = 0;
                object_at_height(x, y, ((unsigned)this->route & 15) + (this->route ? up : 0) + 1,
                                 (CountedObject **)&other);
                if (other) {
                    int ticks = other->ticks_to_make_room(steps - 1, route >> 3,
                                                          ((unsigned)this->route & 15)
                                                        - ((unsigned)other->route & 15)
                                                        + (this->route ? 0 : -2) + up + 3);
                    if (ticks >= 0 && (ticks += (up * 5 + 5) * 2) >= 0) {
                        best = ticks;
                        waited_way = up + 9;
                    }
                }
            }
        }
    } else {
        int wait;
        if (is_free())
            wait = -(int)step_ticks_left;
        else
            wait = ticks_of_steps(0, 0);
        if (wait > 0) {
            release(other);
            return -wait;
        }
        // Each way but the route's own, and at last that one, if it's three
        // times as quick
        for (int i = 0; i < 9; i++) {
            if (steps > 0 && ((int)route & 7) == i)
                continue;
            int way = i;
            if (i == 8) {
                if (steps <= 0)
                    continue;
                way = (int)route & 7;
            }
            int across = x;
            int down = y;
            if (way == 1 || way == 6)
                across++;
            if (way == 7)
                across--;
            if (way == 7 || way == 2 || way == 6)
                down++;
            if (!(g_tiles[down][across] & 1 << (way % 2 + (way / 4 + on * 2 + 2) * 2)))
                continue;
            int to_x = g_way_steps_x[way] + x;
            int to_y = g_way_steps_y[way] + y;
            DWORD tile = g_tiles[to_y][to_x];
            BYTE ground = g_speed_by_ground[on ? (tile >> (on + 0x12) & 1 ? 0 : 15) : tile & 15];
            if (ground == 0xff || !entry_values[VALUE_SPEEDS + ground])
                continue;
            int there = tile >> (on * 3 + 12) & 7;
            if (there == 0) {
                int ticks = ticks_of_steps(1, &way);
                if (i == 8 ? ticks * 3 < best : ticks < best) {
                    best = ticks;
                    waited_way = way;
                }
            } else if (there == 2 || there == 3 || there == 1) {
                release(other);
                other = 0;
                standing_vehicle_on(to_x, to_y, on, (CountedObject **)&other);
                if (other) {
                    int ticks = other->ticks_to_make_room(steps - 1, route >> 3, up);
                    if (ticks >= 0) {
                        ticks += ticks_of_steps(1, &way);
                        if (ticks >= 0 && (i == 8 ? ticks < best * 3 : ticks < best)) {
                            best = ticks;
                            waited_way = way;
                        }
                    }
                }
            }
        }
    }
    if (best == 0x7fffffff)
        best = -1;
    room_search_ticks = best;
    release(other);
    return (short)best;
}

// A region put after the others the vehicle's way goes through
static __forceinline void add_region(RegionArray &regions, MapRegion *region)
{
    int index = regions.count;
    regions.set_size(index + 1, -1, 1);
    regions.elements[index].set(region);
}

// The way put at its start, one step: on from there to where it was going
// (at its own destination it comes back, unless DESTINATION_CAN_CHANGE
// makes the next tile its destination)
static __forceinline void set_step(Vehicle *vehicle, int way, int x, int y, int to_x,
                                   int to_y, int on, unsigned bits)
{
    if (vehicle->destination_x == x && vehicle->destination_y == y
        && (vehicle->destination_flags & DESTINATION_LAYER) >> 1 == on) {
        if (!(vehicle->destination_flags & DESTINATION_CAN_CHANGE)) {
            vehicle->way = (__int64)0x14000000 << 32
                                 | (unsigned)(g_opposite_ways[way] << 3 | way);
        } else {
            vehicle->destination_x = to_x;
            vehicle->destination_y = to_y;
            vehicle->destination_flags = (on ? 2 : 0) | vehicle->destination_flags & 1 | 0xfffc;
            vehicle->way = (__int64)0xc000000 << 32 | (unsigned)way;
        }
        vehicle->set_gives_way(1);
        if (!vehicle->IsMoving())
            vehicle->set_action_state(VEHICLE_MOVES);
    } else {
        vehicle->way = (__int64)bits << 32 | (unsigned)way;
    }
    vehicle->kept_way = vehicle->way;
    vehicle->route_regions.set_size(0, -1, 1);
    add_region(vehicle->route_regions, region_at(x, y, on,
        vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT));
    MapRegion *next = region_at(to_x, to_y, on, vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT);
    if (vehicle->route_regions.elements[0].region != next)
        add_region(vehicle->route_regions, next);
}

int Vehicle::make_room(int ticks, int from)
{
    Vehicle *other = 0;
    int y = tile_y();
    int way = waited_way;
    waited_way = from << 4 | waited_way;
    int x = tile_x();
    flags &= ~FLAGS_ROOM;
    int on = layer();
    if (!flies()) {
        int to_y = g_way_steps_y[way] + y;
        int to_x = g_way_steps_x[way] + x;
        DWORD &tile = g_tiles[to_y][to_x];
        int shift = on * 3 + 12;
        if (tile >> shift & 7) {
            standing_vehicle_on(to_x, to_y, on, (CountedObject **)&other);
            if (other)
                other->make_room(ticks, way);
            step_ticks_left = 0x7fff;
            step_ticks = 0x7fff;
            way_wait_ticks = 20;
            flags |= FLAG_WAITS_FOR_ROOM;
            set_step(this, way, x, y, to_x, to_y, on, 0x8000000);
            IsMoving();
            route_regions.set_size(0, -1, 1);
        } else {
            flags |= FLAG_MAKES_ROOM;
            set_step(this, way, x, y, to_x, to_y, on, 0xc000000);
            if (is_free_in_air())
                step_ticks_left = 1;
            flags |= FLAG_NEXT_TILE_TAKEN;
            tile = tile & ~(7 << shift) | 1 << shift;
            IsMoving();
            way_wait_ticks = ticks;
            if (way_wait_ticks > 0xfff || way_wait_ticks == 0)
                way_wait_ticks = 1;
        }
        int step = ticks_of_steps(1, &way) + 1;
        release(other);
        return step;
    }
    if (way < 9 || way > 11)
        return 1;
    WORD &heights = g_heights_taken[tile_y()][tile_x()];
    int height = (unsigned)route & 15;
    if (heights & 1 << (height + 1 + (route ? way - 9 : 0))) {
        other = 0;
        object_at_height(x, y, height + 1 + (route ? way - 9 : 0), (CountedObject **)&other);
        if (other)
            ticks = other->make_room(ticks, way);
        flags |= FLAG_WAITS_FOR_ROOM;
        way_wait_ticks = 20;
        step_ticks_left = 0x7fff;
        step_ticks = 0x7fff;
        if (!IsMoving())
            set_action_state(VEHICLE_MOVES);
        release(other);
        return ticks + 10;
    }
    if (height == 0) {
        flags |= FLAG_TAKES_OFF;
        heights |= 3;
        route = 0x11;
    } else {
        for (int i = 0; i <= way - 9; i++)
            heights |= 1 << (((unsigned)route & 15) + 1 + i);
        route += (way - 8) * 16;
    }
    flags |= FLAG_NEXT_TILE_TAKEN | FLAG_MAKES_ROOM;
    if (is_free_in_air())
        step_ticks_left = 1;
    way_wait_ticks = ticks;
    if (way_wait_ticks > 0xfff || way_wait_ticks == 0)
        way_wait_ticks = 1;
    if (!IsMoving())
        set_action_state(VEHICLE_MOVES);
    release(other);
    return 10;
}

// One of a pair of effects made at a place of the vehicle's mesh (NO_PLACE: at its middle)
static __forceinline void put_effect(Vehicle *vehicle, CountedObject *&slot, int entry,
                                     int place, const Position &point, int puffs_go_along,
                                         int turns)
{
    PuffSource *place_for_it = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
    PuffSource *effect = place_for_it ? place_for_it->construct() : 0;
    let_go(slot);
    slot = effect;
    effect->make_from_entry(entry);
    if (turns)
        ((PuffSource *)slot)->turn_with_followed();
    else
        ((PuffSource *)slot)->go_with_followed();
    ((PuffSource *)slot)->set_seen_by(vehicle->players_seeing());
    if (place == NO_PLACE) {
        ((PuffSource *)slot)->place_at(&vehicle->position, &vehicle->heading, 1);
    } else {
        Position position(point);
        ((PuffSource *)slot)->place_at(&position, &vehicle->heading, 1);
    }
    ((PuffSource *)slot)->follow(vehicle);
    ((PuffSource *)slot)->use_second_state();
    if (!puffs_go_along)
        ((PuffSource *)slot)->keep_puffs_in_place();
}

void Vehicle::replace_effects(CountedObject **slots, int entry, int first, int second,
                              int puffs_go_along, int turns)
{
    Position point(0, 0, 0);
    if (slots[0]) {
        ((PuffSource *)slots[0])->end_with_last_puff();
        let_go(slots[0]);
        slots[0] = 0;
    }
    if (entry != -1 && (first == NO_PLACE || mesh->position_of_slot(first, heading, &point))) {
        point.x += position.x;
        point.y += position.y;
        point.z += position.z;
        put_effect(this, slots[0], entry, first, point, puffs_go_along, turns);
    }
    if (slots[1]) {
        ((PuffSource *)slots[1])->end_with_last_puff();
        let_go(slots[1]);
        slots[1] = 0;
    }
    if (entry != -1 && second < NO_PLACE && mesh->position_of_slot(second, heading, &point)) {
        point.x += position.x;
        point.y += position.y;
        point.z += position.z;
        put_effect(this, slots[1], entry, 0, point, puffs_go_along, turns);
    }
}

extern "C" const BYTE g_bit_counts[256];    // how many bits a byte has

// Something held where another was, and that let go of
static __forceinline void hold_found(Vehicle *&slot, Vehicle *object)
{
    Vehicle *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// Whether there's room on a tile for the vehicles that fly: the ground's
// steepness (its number in g_tile_nibbles) and what's over it leave some
int Vehicle::find_free_air_place(int left, __int64 ways, int *x, int *y, int strict)
{
    int best = 0x7fffffff;
    int i = -1;
    Vehicle *other = 0;
    if (left < -5)
        return 0x7fffffff;
    int bits = 0;
    unsigned over = g_heights_taken[*y][*x];
    for (unsigned byte = 0; byte < 4; byte++)
        bits += g_bit_counts[((BYTE *)&over)[byte]];
    if ((!strict || bits < 3) && top_half(*x, *y) + bits < 10)
        return 0;
    if (left == 1) {
        int waiting = -1;
        CellArray **cell = &g_cells[(*y >> 2) * GRID_WIDTH + (*x >> 2)];
        while (List<ByDestructor>::next_live(*cell, i)) {
            hold_found(other, (Vehicle *)((MapObject *)(*cell)->elements[i])->vehicle());
            if (IS_A(other, OBJECT_VEHICLE)
                && other->position.x == (*x << 8 | 0x80)
                && other->position.y == (*y << 8 | 0x80)
                && !(other->position.z & 0xe000) && flies() && other->route)
                waiting++;
        }
        if ((!strict || !waiting) && waiting < 4 - (top_half(*x, *y) + 2) / 3) {
            let_go(other);
            return 0;
        }
    }
    int best_x, best_y;
    for (int turn = route & 15; turn < (int)(route & 15) + 1; turn++) {
        if (left > 0 && (int)(ways & 7) == turn % 9)
            continue;
        int way = turn % 9;
        if (way == 8) {
            if (left <= 0)
                continue;
            way = (int)(ways & 7);
        }
        int next_x = g_way_steps_x[way] + *x;
        int next_y = g_way_steps_y[way] + *y;
        if ((g_height_halves[next_y][next_x] & 0xf000) == 0xf000)
            continue;
        int steps = find_free_air_place(left - 1, (int)((unsigned __int64)ways >> 3), &next_x, &next_y,
                                        strict);
        if (steps < best) {
            best_x = next_x;
            best_y = next_y;
            best = steps;
        }
    }
    if (best < 0x7fffffff) {
        *x = best_x;
        *y = best_y;
        let_go(other);
        return best + 1;
    }
    let_go(other);
    return 0;
}
