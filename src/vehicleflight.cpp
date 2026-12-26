// The way a flying vehicle goes on from a tile (Vehicle::next_way_in_air,
// src/vehicle.h): its route's next step, with the heights to fly at chosen for
// the steps after it, and the route looked for again where there are none.
// A height is 0 to 14 above the ground, 1 more in Vehicle::route, whose bytes are the
// route's tiles: from (the low half) and to. The heights a tile has are a word
// of bits.
#include <windows.h>
#include "vehicleway.h"
#include "player.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "vehiclebits.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

extern "C" WORD __stdcall search_air_way(int to_x, int to_y, int x, int y);
extern "C" unsigned __int64 __stdcall pack_air_route(int x, int y, int layer);
extern "C" unsigned __int64 __stdcall route_in_air(int x, int y, int to_x, int to_y, int facing);
extern "C" unsigned __int64 __stdcall join_routes(unsigned __int64 first, unsigned __int64 second);

// The route's tiles from where it is: where, how each is flown over (bit 0:
// up or down, bit 1: up), and the heights it can be flown over at
struct Tile {
    BYTE x;
    BYTE y;
};
extern "C" Tile g_flight_tiles[20];
extern "C" BYTE g_flight_tile_flags[20];
extern "C" WORD g_flight_tile_heights[20];

enum { TILE_CHANGES = 1, TILE_UP = 2 };

// What of that is planned
struct AirPlan {
    int first;                          // the first tile that has no height chosen yet
    int last;                           // the last there's a height for
    int last_ground;                    // twice the ground's height there
};

#define GROUND(x, y) (g_height_halves[y][x] & 0xfff)
#define AT(x, y, height) ((GROUND(x, y) + (height) * 32) * 2 - 64)
#define KIND_OF(vehicle) ((vehicle)->entry_values[VALUE_MOVES] & MOVES_MASK)
#define KIND() KIND_OF(this)

// The heights of a tile that are taken, by what stands there and what flies
#define TAKEN(x, y) ((1 << top_half(x, y)) - 1 | g_heights_taken[y][x] & 0x7fff)

// The heights from one to another, both in; and how it changes there
static __forceinline int heights_between(int from, int to, BYTE &flags)
{
    int heights = 0;
    if (from == to) {
        flags &= ~TILE_CHANGES;
    } else {
        if (from < to)
            flags |= TILE_UP;
        else
            flags &= ~TILE_UP;
        flags |= TILE_CHANGES;
    }
    if (from > to) {
        do {
            heights |= 1 << from;
            from--;
        } while (from >= to);
    } else {
        do {
            heights |= 1 << from;
            from++;
        } while (from <= to);
    }
    return heights;
}

// The one of these heights that's nearest, -1 if there's none
static __forceinline int nearest(int heights, int wanted)
{
    int up = wanted;
    int down = wanted;
    for (int away = 0; away < 15; away++, up++, down--) {
        if (up < 15 && heights & 1 << up)
            return wanted + away;
        if (down >= 0 && heights & 1 << down)
            return wanted - away;
    }
    return -1;
}

static __forceinline int in_heights(int height)
{
    if (height < 0)
        return 0;
    return height < 15 ? height : 14;
}

// Its height on a tile where it stands
__forceinline int Vehicle::stands_at(int x, int y)
{
    Position position(x << 8, y << 8, 0);
    BYTE facing[3];                     // with how it leans, which is put there
    facing[0] = heading;
    facing[1] = 0;
    facing[2] = 0;
    return (WORD)settle_on_ground(&position, facing, 1, 0);
}

// MFC's RemoveAll, the regions' destructor called
static __forceinline void drop_all(RegionArray &regions)
{
    if (regions.elements) {
        HeldReference *gone = (HeldReference *)regions.elements;
        for (int count = regions.count; count; count--, gone++)
            gone->let_go_called();
        deallocate(regions.elements);
        regions.elements = 0;
    }
    regions.count = regions.room = 0;
}

// It stays, its route forgotten but for where it is
static __forceinline void stay_where_it_is(Vehicle *vehicle, int *height, int *after)
{
    *height = *after = vehicle->position.z;
    vehicle->way &= ROUTE_REGIONS | 7;
    vehicle->route = ((int)vehicle->route & 15) << 4 | (int)vehicle->route & 15;
}

// The heights chosen for the steps from the one planned on, in its route (as
// many as it has room for) and taken
static __forceinline void take_heights(Vehicle *vehicle, int planned, int last)
{
    int bits = planned * 8;
    for (int i = planned; i <= last; i++, bits += 8) {
        if (bits >= 0x38)
            break;
        int heights = g_flight_tile_heights[i];
        int least, most;
        for (least = 0; least < 15; least++)
            if (heights & 1 << least)
                break;
        for (most = 14; most >= 0; most--)
            if (heights & 1 << most)
                break;
        int goes_up = g_flight_tile_flags[i] & TILE_UP;
        int in = goes_up ? least : most;
        int out = goes_up ? most : least;
        vehicle->route &= ~((unsigned __int64)0xff << bits);
        vehicle->route |= (__int64)((out + 1) << 4 | (in + 1)) << bits;
        vehicle->occupy_heights(1, g_flight_tiles[i].x, g_flight_tiles[i].y, in, out, 1);
    }
}

// The heights it can go up to where it starts, till the first that's taken
static __forceinline void heights_from_ground(Vehicle *vehicle, int x, int y)
{
    int heights = 0;
    int up;
    for (up = 0; up < 15; up++) {
        if (TAKEN(x, y) & 1 << up)
            break;
        if (up > 0) {
            heights |= 1 << (up - 1);
            g_flight_tile_flags[0] |= TILE_CHANGES;
        }
    }
    if (up == 15)
        heights |= 0x4000;
    g_flight_tile_heights[0] = heights;
}

// The height it's to be at in the end: the ground's or the highest if it's told to, or 4
static __forceinline int wanted_height(Vehicle *vehicle)
{
    int wanted;
    if (vehicle->way & ROUTE_ENDS && vehicle->destination_flags & DESTINATION_HEIGHT)
        wanted = (vehicle->destination_flags & DESTINATION_HEIGHT) > 2 ? 14 : 0;
    else
        wanted = 4;
    return wanted;
}

// Its route forgotten, to be looked for again to where it's going now
static __forceinline void begin_route(Vehicle *vehicle, int x, int y)
{
    drop_all(vehicle->route_regions);
    vehicle->routed_y = vehicle->destination_y;
    vehicle->routed_x = vehicle->destination_x;
    vehicle->leave_route(x, y, 1);
    vehicle->way = 0;
}

// It goes on as it was decided the last time
static __forceinline int go_on_as_decided(Vehicle *vehicle, int x, int y, int *height, int *after)
{
    int to_x = x, to_y = y;
    step(to_x, to_y, (int)vehicle->way & 7);
    if (!vehicle->route) {
        *height = vehicle->position.z & 0x1fff;
        *after = vehicle->stands_at(to_x, to_y);
    } else {
        *height = AT(x, y, (int)(vehicle->route >> 4) & 15);
        if (!(vehicle->route & 0xff00)) {
            *after = vehicle->stands_at(x, y);
            return IS_THERE;
        }
        *after = AT(to_x, to_y, (int)(vehicle->route >> 8) & 15);
    }
    return (int)vehicle->way & 7;
}

// The one that waits below it is let come up. 0 if that one is still busy
static __forceinline int let_come_up(Vehicle *vehicle, int x, int y, int waits,
    Held<Vehicle> &other)
{
    if (((int)vehicle->route & 15) - 1 < 4) {
        other.object = 0;
        standing_vehicle_on(x, y, 0, (CountedObject **)&other.object);
        if (!other.object) {
            other.object = 0;
            object_at_height(x, y, top_half(x, y), (CountedObject **)&other.object);
        }
    } else {
        int from = ((int)vehicle->route & 15) - waits + 3;
        if (from < 0)
            from = 0;
        other.object = 0;
        object_at_height(x, y, from, (CountedObject **)&other.object);
    }
    if (!other.object || !other.object->is_free_in_air())
        return 0;
    other.object->step_ticks_left = 1;
    other.object->flags &= ~FLAG_WAITS_FOR_ROOM;
    other.object->flags |= FLAG_NEXT_TILE_TAKEN;
    other.object->flags |= FLAG_MAKES_ROOM;
    if (other.object->flags & FLAG_ON_GROUND) {
        g_heights_taken[y][x] |= 3;
        other.object->route = 0x11;
        other.object->flags |= FLAG_TAKES_OFF;
    } else if (other.object->route > 15) {
        for (int i = 0; i <= (other.object->waited_way & 15) - 9; i++) {
            g_heights_taken[y][x] |= 1 << (((int)other.object->route & 15) + 1 + i);
            other.object->route += 0x10;
        }
    }
    return 1;
}

// It has just left the ground: the one that waits to come there is let go on
static __forceinline int let_come_after(Vehicle *vehicle, int x, int y, Held<Vehicle> &other)
{
    set_occupant(x, y, 0, OCCUPANT_MOVES);
    int to_x = x, to_y = y;
    step(to_x, to_y, g_opposite_ways[vehicle->waited_way >> 4]);
    other.object = 0;
    standing_vehicle_on(to_x, to_y, 0, (CountedObject **)&other.object);
    if (!other.object || !other.object->is_free_in_air())
        return 0;
    other.object->step_ticks_left = 1;
    other.object->flags |= FLAG_NEXT_TILE_TAKEN;
    other.object->flags &= ~FLAG_WAITS_FOR_ROOM;
    other.object->flags |= FLAG_MAKES_ROOM;
    return 1;
}

// To the height it's to end at
static __forceinline int go_to_end_height(Vehicle *vehicle, int x, int y, int *height, int *after)
{
    if (vehicle->route <= 15) {
        *after = vehicle->destination_height;
        *height = vehicle->destination_height;
    } else {
        int lowest = top_half(x, y);
        if (lowest)
            lowest++;
        if (lowest != ((int)vehicle->route & 15) - 1
            || ((int)vehicle->route & 15) != ((int)(vehicle->route >> 4) & 15)) {
            int down = vehicle->hover_over_tile(x, y, height);
            *after = *height;
            return down >= 0 ? IS_THERE : down;
        }
        int to;
        if (!(vehicle->destination_flags & DESTINATION_NO_ANGLE)
            && (BYTE)(vehicle->destination_flags & DESTINATION_ANGLE)
            != vehicle->heading
            && KIND_OF(vehicle) != 3) {
            to = AT(x, y, (int)vehicle->route & 15);
        } else {
            to = vehicle->destination_height;
            vehicle->route &= 15;
        }
        *after = to;
        *height = to;
    }
    return IS_THERE;
}

// In a building, that says how it's to go through it. 1 if it did, with what the
// way is in *result; 0 if it's left to the vehicle
static __forceinline int go_through_building(Vehicle *vehicle, int x, int y, int next, int *height,
    int *after, int *result, Held<Building> &building, Held<Vehicle> &found)
{
    int to_x = x, to_y = y;
    if (occupant(x, y, 0) != OCCUPANT_BUILDING)
        step(to_x, to_y, vehicle->way & ROUTE_ENDS ? (int)vehicle->way & 7
            : g_opposite_ways[(int)vehicle->way & 7]);
    first_object_on(to_x, to_y, 0, (CountedObject **)&building.object);
    int from_x = x, from_y = y;
    step(from_x, from_y, g_opposite_ways[(int)vehicle->way & 7]);
    if (!is_building(building.object))
        return 0;
    int through = building.object->step_through(vehicle, from_x, from_y);
    if (through == BY_ITSELF)
        return 0;
    if (through < 0 || through > 7) {
        *height = *after = vehicle->position.z & 0x1fff;
        *result = through == NO_WAY_IN ? -1 : through;
        return 1;
    }
    to_x = x, to_y = y;
    step(to_x, to_y, through);
    DWORD *cell = &g_tiles[to_y][to_x];
    if (g_speed_by_ground[*cell & 15] == 0xff
        || !vehicle->entry_values[VALUE_SPEEDS + g_speed_by_ground[*cell & 15]]) {
        *height = *after = vehicle->position.z & 0x1fff;
        *result = -200;
        return 1;
    }
    int what = *cell >> 12 & 7;
    if (what == OCCUPANT_BUILDING) {
        first_object_on(to_x, to_y, 0, (CountedObject **)&found.object);
        if ((CountedObject *)found.object != building.object) {
            *result = -2000;
            return 1;
        }
    }
    if (occupant(x, y, 0) == OCCUPANT_BUILDING
        && (what == OCCUPANT_GIVES_WAY || what == OCCUPANT_STAYS || what == OCCUPANT_MOVES)) {
        clear(found.object, 0);
        standing_vehicle_on(to_x, to_y, 0, (CountedObject **)&found.object);
        *height = *after = vehicle->position.z & 0x1fff;
        if (next) {
            *result = -20;
            return 1;
        }
        *result = vehicle->ask_for_room(to_x, to_y, 0, through, 1, (__int64)through);
        return 1;
    }
    if (what == OCCUPANT_NONE)
        *cell = *cell & ~OCCUPANT_MASK | OCCUPANT_MOVES << OCCUPANT_SHIFT;
    vehicle->flags |= FLAG_NEXT_TILE_TAKEN;
    vehicle->way = vehicle->way & ROUTE_ENDS | through;
    *height = vehicle->position.z & 0x1fff;
    *after = vehicle->stands_at(to_x, to_y);
    *result = through;
    return 1;
}

// One step of the route is behind it
static __forceinline void take_step_off(Vehicle *vehicle)
{
    unsigned __int64 steps = STEPS(vehicle->way);
    if (steps) {
        unsigned __int64 ends = vehicle->way & ROUTE_ENDS ? ROUTE_ENDS : 0;
        vehicle->way = (steps - 1) << 59
            | (unsigned __int64)vehicle->way >> 3 & (((unsigned __int64)1 << 54) - 1) | ends;
        vehicle->route >>= 8;
    }
}

// Whether its route has to be looked for from the start: it isn't whole, or it's to
// go elsewhere now and the regions it goes through don't lead there
static __forceinline int needs_new_route(Vehicle *vehicle)
{
    int i = vehicle->route_regions.count;
    while (--i >= 0)
        if (!(vehicle->route_regions.elements[i].region->ground_kind & 0x80))
            break;
    if (i >= 0)
        return 1;
    if (vehicle->routed_x == vehicle->destination_x && vehicle->routed_y == vehicle->destination_y)
        return 0;
    if (vehicle->route_regions.count < 4)
        return 1;
    MapRegion *before = region_at(vehicle->routed_x, vehicle->routed_y, 0,
        vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT & 1);
    MapRegion *now = region_at(vehicle->destination_x, vehicle->destination_y, 0,
        vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT & 1);
    if (before == now)
        return 0;
    for (i = vehicle->route_regions.count - 1; i >= 0; i--)
        if (vehicle->route_regions.elements[i].region == now)
            break;
#ifdef PORT
    if (is_mended(MEND_SHORTER_WAY)) {      // (as has_to_look, src/vehicleway.cpp)
        if (i < 0)
            return 1;
        remove_from(vehicle->route_regions, i + 1, vehicle->route_regions.count - i - 1);
    } else
#endif
    if (i < 0)
        remove_from(vehicle->route_regions, i + 1, vehicle->route_regions.count - i - 1);
    return vehicle->route_regions.count < 4 || before && before->find(now) < 0;
}

// It's where it was going, but that tile is another's: whether there's one near it
// to go to instead
static __forceinline int goes_to_another_tile(Vehicle *vehicle, int x, int y)
{
    int near_x = x, near_y = y;
    vehicle->occupy_heights(0, x, y, ((int)vehicle->route & 15) - 1,
                            ((int)(vehicle->route >> 4) & 15) - 1, 1);
    int found_one = vehicle->find_free_air_place(1, vehicle->way, &near_x, &near_y,
        vehicle->destination_flags & DESTINATION_NEAR_ENOUGH);
    vehicle->occupy_heights(1, x, y, ((int)vehicle->route & 15) - 1,
                            ((int)(vehicle->route >> 4) & 15) - 1, 1);
    if (!found_one || near_x == x && near_y == y)
        return 0;
    vehicle->destination_x = near_x;
    vehicle->destination_y = near_y;
    vehicle->destination_flags = 0xffff;
    return 1;
}

// The tiles that have their heights already put into the plan, the first one's
// heights as wide as they can be if it's done afresh. at_x, at_y: the last of them
static __forceinline int plan_what_is_chosen(Vehicle *vehicle, int x, int y, int fresh, int &at_x,
    int &at_y)
{
    memset(g_flight_tile_heights, 0, sizeof g_flight_tile_heights);
    memset(g_flight_tile_flags, 0, sizeof g_flight_tile_flags);
    at_x = x;
    at_y = y;
    g_flight_tiles[0].x = x;
    g_flight_tiles[0].y = y;
    if (!fresh) {
        g_flight_tile_heights[0] = heights_between(((int)vehicle->route & 15) - 1,
                                                   ((int)(vehicle->route >> 4) & 15) - 1,
                                                   g_flight_tile_flags[0]);
    } else if (!vehicle->route) {
        heights_from_ground(vehicle, x, y);
    } else {
        int at = ((int)vehicle->route & 15) - 1;
        vehicle->occupy_heights(0, x, y, at, at, 1);
        int heights = heights_between(((int)vehicle->route & 15) - 1,
                                      ((int)(vehicle->route >> 4) & 15) - 1,
                                      g_flight_tile_flags[0]);
        g_flight_tile_heights[0] = vehicle->add_next_heights(heights, TAKEN(x, y),
                                       &g_flight_tile_flags[0], 1);
        at = ((int)vehicle->route & 15) - 1;
        vehicle->occupy_heights(1, x, y, at, at, 1);
    }
    int count = 1;
    int bits = 8;
    int ways = 0;
    while (vehicle->route >> bits) {
        step(at_x, at_y, (int)((unsigned __int64)vehicle->way >> ways) & 7);
        g_flight_tiles[count].x = at_x;
        g_flight_tiles[count].y = at_y;
        g_flight_tile_heights[count] =
            heights_between(((int)(vehicle->route >> bits) & 15) - 1,
                            ((int)(vehicle->route >> (bits + 4)) & 15) - 1,
                            g_flight_tile_flags[count]);
        ways += 3;
        count++;
        bits += 8;
    }
    return count;
}

// Back from a tile that has no height left to the last one before it where it can
// change its height, and hasn't yet: -1 if there's none
static __forceinline int back_to_change(Vehicle *vehicle, int count)
{
    int i = count;
    do {
        i--;
        while (i >= 0 && g_flight_tile_flags[i] & TILE_CHANGES) {
            g_flight_tile_flags[i] &= ~TILE_CHANGES;
            i--;
        }
        if (i < 0)
            break;
        g_flight_tile_heights[i] = vehicle->add_next_heights(g_flight_tile_heights[i],
                                                             TAKEN(g_flight_tiles[i].x, g_flight_tiles[i].y),
                                                             &g_flight_tile_flags[i], 1);
    } while (!(g_flight_tile_flags[i] & TILE_CHANGES));
    return i;
}

// The tiles of its route, and the heights each can be flown over at from the one
// before: up to where there are none, or as far as it could get before (reached)
static __forceinline void plan_heights(Vehicle *vehicle, int x, int y, AirPlan *plan)
{
    int fresh = vehicle->route == 0;
    int reached = -1;
    for (;;) {
        int at_x, at_y;
        int count = plan_what_is_chosen(vehicle, x, y, fresh, at_x, at_y);
        int before = GROUND(at_x, at_y) * 2;
        plan->first = count;
        while (count >= 0 && (unsigned __int64)count <= STEPS(vehicle->way)) {
            if (reached >= 0 && count > reached)
                break;
            step(at_x, at_y, (int)((unsigned __int64)vehicle->way >> (count - 1) * 3) & 7);
            int now = GROUND(at_x, at_y) * 2;
            WORD heights = vehicle->reachable_heights(g_flight_tile_heights[count - 1], TAKEN(at_x, at_y),
                                                      (now - before) / 64, 1, 1);
            g_flight_tiles[count].x = at_x;
            g_flight_tiles[count].y = at_y;
            g_flight_tile_heights[count] = heights;
            g_flight_tile_flags[count] &= ~TILE_CHANGES;
            if (!heights) {
                if (!fresh)
                    break;
                int back = back_to_change(vehicle, count);
                if (back < 0) {
                    reached = count - 1;
                    count = -1;
                    if (vehicle->route)
                        fresh = 0;
                    break;
                }
                at_x = g_flight_tiles[back].x;
                at_y = g_flight_tiles[back].y;
                now = GROUND(at_x, at_y) * 2;
                count = back;
            }
            count++;
            before = now;
        }
        plan->last = count - 1;
        plan->last_ground = before;
        if (count <= (int)STEPS(vehicle->way) && count >= 0 && (reached < 0 || !fresh)) {
            // Not with what it had chosen already
            if (!(vehicle->route >> 8)) {
                if (fresh)
                    return;
                fresh = 1;
            } else {
                vehicle->leave_route(x, y, 1);
            }
            plan->first = 1;
        }
        if (count > (int)STEPS(vehicle->way) || reached >= 0 && count == reached + 1)
            return;
    }
}

// One more of the searches of a kind that a tick may have, if there's one left
static __forceinline int may_search(int kind)
{
    if ((int)g_flight_means[kind].numbers.elements[0] >= g_flight_means[kind].least
        || g_flight_means[kind].sum >= g_flight_means[kind].mean)
        return 0;
    g_flight_means[kind].sum++;
    g_flight_means[kind].numbers.elements[0]++;
    return 1;
}

// No height for the first step. 1 if it waits, with what the way is in *result; 0 if
// the route is to be looked for again
static __forceinline int waits_for_height(Vehicle *vehicle, int x, int y, int tries, int &searched,
    int *height, int *after, int *result)
{
    if (!g_flight_tile_heights[0]) {
        // It can't leave its height
        if (may_search(0)) {
            *height = *after = vehicle->position.z;
            vehicle->way &= ROUTE_REGIONS | 7;
            *result = vehicle->ask_for_room(x, y, 0, 9, 0, 0);
            return 1;
        }
        *result = -40;
    } else if (tries < 2) {
        return 0;
    } else if (tries != 2 && searched) {
        *result = -40;
    } else if (tries != 2 || !may_search(1)) {
        *result = -20;
    } else {
        searched = 1;
        return 0;
    }
    stay_where_it_is(vehicle, height, after);
    return 1;
}

// The ground at one of the plan's tiles, twice its height
static __forceinline int ground_at(int i)
{
    return GROUND(g_flight_tiles[i].x, g_flight_tiles[i].y) * 2;
}

// The heights of one of the plan's tiles that can be flown to from those of another
static __forceinline WORD heights_from(Vehicle *vehicle, int from, int i, int rise)
{
    return vehicle->reachable_heights(g_flight_tile_heights[from],
                                      TAKEN(g_flight_tiles[i].x, g_flight_tiles[i].y),
                                      rise / 64, 1, 1);
}

// The height it comes to the plan's new tiles at, -1 if there's none
static __forceinline int height_before(Vehicle *vehicle, int first)
{
    if (!g_flight_tile_flags[first - 1]) {
        for (int height = 0; height < 15; height++)
            if (g_flight_tile_heights[first - 1] & 1 << height)
                return height;
        return -1;
    }
    if (vehicle->route & (unsigned __int64)0xff << (first * 8 - 8))
        return ((int)(vehicle->route >> (first * 8 - 8)) & 15) - 1;
    return 0;
}

// Where it changes its height, just before the new tiles: to the next one's. from: its
// height, before: twice the ground's on the tile after it
static __forceinline void change_height(Vehicle *vehicle, int first, int from, int before)
{
    int last = first - 1;
    int x = g_flight_tiles[last].x;
    int y = g_flight_tiles[last].y;
    int now = GROUND(x, y) * 2;
    __int64 whole = 0xff << (first * 8 - 8);
    if (!(vehicle->route & whole)) {
        vehicle->route = 1;
    } else {
        vehicle->occupy_heights(0, x, y, ((int)(vehicle->route >> (first * 8 - 8)) & 15) - 1,
                                ((int)(vehicle->route >> (first * 8 - 4)) & 15) - 1, 1);
        vehicle->route &= ~(__int64)(0xf << (first * 8 - 4));
    }
    from -= now / 64;
    int chosen = nearest(heights_from(vehicle, first, last, now - before), in_heights(from));
    vehicle->route |= (__int64)(chosen + 1) << (first * 8 - 4);
    vehicle->occupy_heights(1, x, y, from, chosen, 1);
    if (!(vehicle->route & whole))
        g_flight_tile_flags[last] |= TILE_CHANGES | TILE_UP;
}

// One height for each of the new tiles: at the last the one nearest to what's wanted
// there, and in between towards it
static __forceinline void choose_heights(Vehicle *vehicle, const AirPlan *plan)
{
    int first = plan->first, last = plan->last;
    int before = plan->last_ground;
    int to = nearest(g_flight_tile_heights[last], wanted_height(vehicle));
    int from = height_before(vehicle, first);
    g_flight_tile_heights[last] = 1 << to;
    from += (g_height_halves[g_flight_tiles[first - 1].y][g_flight_tiles[first - 1].x] & 0xfe0) * 2 >> 6;
    to += (g_height_halves[g_flight_tiles[last].y][g_flight_tiles[last].x] & 0xfe0) * 2 >> 6;
    for (int i = last - 1; i >= first; i--) {
        int now = ground_at(i);
        WORD on = heights_from(vehicle, i + 1, i, now - before);
        if (!(g_flight_tile_flags[i] & TILE_CHANGES)) {
            int want = (to - from) * (i - first + 1) / (last - first + 1) - now / 64 + from;
            g_flight_tile_heights[i] = 1 << nearest(g_flight_tile_heights[i] & on, in_heights(want));
        } else {
            WORD through = g_flight_tile_heights[i];
            g_flight_tile_heights[i] = vehicle->heights_between(
                heights_from(vehicle, i - 1, i, now - ground_at(i - 1)), through, on);
        }
        before = now;
    }
    if (first > 0 && g_flight_tile_flags[first - 1] & TILE_CHANGES)
        change_height(vehicle, first, from, before);
    take_heights(vehicle, first, last);
}

// Whether the next steps are to have their heights chosen: up to four ahead, once the
// route is long enough or whole
static __forceinline int wants_heights(Vehicle *vehicle)
{
    if (STEPS(vehicle->way) <= 9 && !(vehicle->way & ROUTE_ENDS))
        return 0;
    int steps = (int)STEPS(vehicle->way);
    int ahead = steps < 4 ? steps : 4;
    return !(vehicle->route & (unsigned __int64)0xff << ahead * 8);
}

// The route looked for further, on from its last tile. 0 if there's no way
static __forceinline int find_more(Vehicle *vehicle, int x, int y, int tries)
{
    int end_x = x, end_y = y;
    unsigned __int64 steps = STEPS(vehicle->way);
    for (int i = 0; i >= 0 && (unsigned __int64)i < steps; i++)
        step(end_x, end_y, (int)((unsigned __int64)vehicle->way >> i * 3) & 7);
    unsigned __int64 more = 0;
    if (tries != 2)
        more = route_in_air(end_x, end_y, vehicle->destination_x, vehicle->destination_y,
                            KIND_OF(vehicle) == 3 ? -1 : faced(vehicle->heading));
    else if (search_air_way(end_x, end_y, vehicle->routed_x, vehicle->routed_y))
        more = pack_air_route(end_x, end_y, 0);
    vehicle->way = join_routes(vehicle->way, more);
    return vehicle->way != 0;
}

int Vehicle::next_way_in_air(int x, int y, int *height, int *after, int next)
{
    Held<Building> building((CountedObject *)0, 0);
    Held<Vehicle> found((CountedObject *)0, 0);
    int result;
    // The original reads it unset: its slot has the height its caller found at a corner of the
    // vehicle (the ground's, 768 or more on every map, or the water's), or 0 where a route's
    // rest was given up on arriving. With 1 it waits 40, not 20
    int searched = 1;
    if (flags & FLAG_NEXT_TILE_TAKEN)
        return go_on_as_decided(this, x, y, height, after);
    if (flags & FLAG_MAKES_ROOM) {
        int waits = waited_way >> 4;
        if (route && waits >= 9 && waits <= 11) {
            if (!let_come_up(this, x, y, waits, found))
                return -20;
        } else if (route == 0x11 && waits < 8 && (waited_way & 15) > 8 && (waited_way & 15) < 12) {
            if (!let_come_after(this, x, y, found))
                return -20;
        }
        flags &= ~FLAG_MAKES_ROOM;
    }
    if (flags & FLAG_WAITS_FOR_ROOM)
        return -0x7fff;
    if (flags & FLAG_KEEPS_HEIGHT)
        return go_to_end_height(this, x, y, height, after);
    if (route && route <= 15) {
        // It has left the ground
        if (!IsMoving())
            flags |= FLAG_MOVING;
        route |= route << 4;
        *height = *after = AT(x, y, (int)route & 15);
        return LOOK_AGAIN;
    }
    if (flags & FLAG_THROUGH_BUILDING) {
        if (go_through_building(this, x, y, next, height, after, &result, building, found))
            return result;
        flags &= ~(FLAG_THROUGH_BUILDING | FLAG_STAYS_FOR_ACTION);
    }
    if (!route && player_part()->get_level()->wind_strength >= 12)
        return -200;
    if (next)
        take_step_off(this);
    int from_start = needs_new_route(this);
    if (x == destination_x && y == destination_y) {
        if (route >> 8)
            searched = 0;
        leave_route(x, y, 1);
        if (route && !next && (step_x || step_y) && goes_to_another_tile(this, x, y)) {
            from_start = 1;
        } else {
            *height = route ? AT(x, y, (int)(route >> 4) & 15) : stands_at(x, y);
            return IS_THERE;
        }
    }
    for (int tries = from_start;; tries++) {
        if (!from_start && wants_heights(this)) {
            AirPlan plan;
            plan_heights(this, x, y, &plan);
            if (plan.last != 0)
                choose_heights(this, &plan);
            else if (waits_for_height(this, x, y, tries, searched, height, after, &result))
                return result;
            else
                from_start = 1;
            if (!STEPS(way)) {
                *height = AT(x, y, (int)(route >> 4) & 15);
                return LOOK_AGAIN;
            }
            if (route & 0xff00) {
                flags |= FLAG_NEXT_TILE_TAKEN;
                *height = AT(x, y, (int)(route >> 4) & 15);
                step(x, y, (int)way & 7);
                *after = AT(x, y, (int)(route >> 8) & 15);
                return (int)way & 7;
            }
        }
        if (from_start || route_regions.count == 0) {
            begin_route(this, x, y);
            from_start = 0;
        }
        if (!find_more(this, x, y, tries)) {
            *height = *after = position.z & 0x1fff;
            way = KIND() == 3 ? 0 : faced(heading);
            return LOOK_AGAIN;
        }
    }
}
