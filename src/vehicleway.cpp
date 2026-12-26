// The way a vehicle on the ground goes on from a tile (Vehicle::next_way,
// src/vehicle.h): the next step of its route, the route looked for
// again once it's done or can't be gone, and what's in the way.
#include <windows.h>
#include "vehicleway.h"
#include "player.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "vehiclebits.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

extern "C" const signed char g_way_steps_x[8];  // the ways' steps in x,
extern "C" const signed char g_way_steps_y[8];  // and in y
extern "C" RouteSpeeds g_route_speeds;          // its speeds, for the search
extern "C" const WORD g_route_limits[8];

static __forceinline int is_vehicle(Vehicle *object)
{
    return object && IS_A(object, OBJECT_VEHICLE);
}

// Which of the two kinds of ways it goes, for the regions
#define KIND_OF(vehicle) ((vehicle)->entry_values[VALUE_MOVES] >> GOES_SHIFT & 1)
#define KIND() KIND_OF(this)
#define FIND_ON_GROUND(x, y)                                                                      \
    (clear(found.object, 0), standing_vehicle_on(x, y, layer, (CountedObject **)&found.object))

// Aslant, between two others: whether one of them crosses it (6), or none (0)
static __forceinline int crossed(Vehicle *vehicle, int x, int y, int layer, int way,
                                 Held<Vehicle> &found)
{
    int one_x = x, one_y = y;
    step(one_x, one_y, (int)vehicle->way & 3);
    if (occupant(one_x, one_y, layer) == OCCUPANT_MOVES) {
        int other_x = x, other_y = y;
        step(other_x, other_y, (way + 3) % 4);
        if (occupant(other_x, other_y, layer) == OCCUPANT_MOVES) {
            int crossing;
            int across;
            FIND_ON_GROUND(other_x, other_y);
            if (is_vehicle(found.object)) {
                crossing = found.object->flags & FLAG_MOVING
                                   && found.object->flags & FLAG_NEXT_TILE_TAKEN
                               ? (int)found.object->way & 7
                               : -1;
                across = (((int)vehicle->way & 7) + 1) % 4 + 4;
            } else {
                one_x = x, one_y = y;
                step(one_x, one_y, (int)vehicle->way & 3);
                FIND_ON_GROUND(one_x, one_y);
                if (!is_vehicle(found.object))
                    return 0;
                crossing = found.object->flags & FLAG_MOVING
                                   && found.object->flags & FLAG_NEXT_TILE_TAKEN
                               ? (int)found.object->way & 7
                               : -1;
                across = (((int)vehicle->way & 7) - 1) % 4 + 4;
            }
            if (crossing == across)
                return 6;
        }
    }
    return 0;
}

// Whether all of what's left of its way is taken by those that stand
static __forceinline int is_taken(Vehicle *vehicle, int x, int y, int layer)
{
    int steps = (int)STEPS(vehicle->way);
    int at_x = x, at_y = y;
    for (int i = 0; i < steps; i++) {
        int on = (int)((unsigned __int64)vehicle->way >> i * 3) & 7;
        at_x += g_way_steps_x[on];
        at_y += g_way_steps_y[on];
        int stands = occupant(at_x, at_y, layer);
        if (stands != 2 && stands != 3)
            return 0;
    }
    return steps >= 0;
}

// How fast it goes on each kind of ground given to the search: as its group does, if it
// goes in one
static __forceinline void set_speeds(Vehicle *vehicle)
{
    const int *speeds = vehicle->flags & FLAG_IN_GROUP && vehicle->leader
                            ? vehicle->leader->slowest_speeds(vehicle)
                            : (const int *)&vehicle->entry_values[VALUE_SPEEDS];
    for (int i = 0; i < 16; i++) {
        if (g_speed_by_ground[i] == 0xff || !speeds[g_speed_by_ground[i]])
            ((WORD *)&g_route_speeds)[i] = 0;
        else
            ((WORD *)&g_route_speeds)[i] = speeds[g_speed_by_ground[i]];
    }
}

// The one beside a tile that's on its way there
static __forceinline void find_who_comes(int to_x, int to_y, int layer, Held<Vehicle> &found)
{
    for (int i = 0; i < 8; i++) {
        int near_x = g_way_steps_x[i] + to_x;
        int near_y = g_way_steps_y[i] + to_y;
        FIND_ON_GROUND(near_x, near_y);
        if (is_vehicle(found.object) && found.object->flags & FLAG_NEXT_TILE_TAKEN
            && ((int)found.object->way & 7) == g_opposite_ways[i])
            break;
    }
}

// Sent elsewhere since its route was found: whether it has to look for another, or this
// one still leads there, without the regions behind the one it's sent to. (Not in place:
// VC6 then leaves a region's destructor out of line, which another object has already.)
static int has_to_look(Vehicle *vehicle)
{
    if (vehicle->route_regions.count <= 3 || vehicle->way & ROUTE_REGIONS)
        return 1;
    int ended = 0;
    MapRegion *before = region_at(vehicle->routed_x, vehicle->routed_y,
        vehicle->destination_flags & DESTINATION_ROUTED_LAYER,
        KIND_OF(vehicle));
    MapRegion *now = region_at(vehicle->destination_x, vehicle->destination_y, vehicle->destination_flags >> 1
                               & 1,
        KIND_OF(vehicle));
    if (before != now) {
        int i;
        for (i = vehicle->route_regions.count - 1; i >= 0; i--)
            if (vehicle->route_regions.elements[i].region == now)
                break;
#ifdef PORT
        if (is_mended(MEND_SHORTER_WAY)) {
            // What lies behind the new goal goes, so that it looks for its way there in time
            if (i < 0)
                ended = 1;
            else
                remove_from(vehicle->route_regions, i + 1, vehicle->route_regions.count - i - 1);
        } else
#endif
        // The original's slip: all of them if the new goal isn't on the way, none if it is
        if (i < 0)
            remove_from(vehicle->route_regions, i + 1, vehicle->route_regions.count - i - 1);
        if (vehicle->route_regions.count < 4)
            ended = 1;
        if (before && before->find(now) < 0)
            ended = 1;
    }
    return ended;
}

// Let through by the one that waited for it: that one goes first
static __forceinline void let_go_first(Vehicle *vehicle, int next, Held<Vehicle> &found)
{
    found.object->flags |= FLAG_NEXT_TILE_TAKEN;
    found.object->flags &= ~FLAG_WAITS_FOR_ROOM;
    found.object->flags |= FLAG_MAKES_ROOM;
    if (next)
        go_on(vehicle->way);
    if (vehicle->flags & FLAG_IN_GROUP)
        vehicle->kept_way = vehicle->way;
    vehicle->flags |= FLAG_LETS_ANOTHER_GO;
}

// One waits to come where it was a step ago, on the ground or down from the air: let
// go first, or 0 while that one can't yet
static __forceinline int let_through(Vehicle *vehicle, int x, int y, int layer, int next,
                                     Held<Vehicle> &found)
{
    if ((vehicle->waited_way & 0xf0) < 0x80) {
        // The one that waits to come where it was a step ago
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[(int)vehicle->way & 7]);
        if (occupant(last_x, last_y, layer) != OCCUPANT_BUILDING)
            set_occupant(last_x, last_y, layer, OCCUPANT_MOVES);
        int to_x = last_x, to_y = last_y;
        step(to_x, to_y, g_opposite_ways[vehicle->waited_way >> 4]);
        found.object = 0;
        standing_vehicle_on(to_x, to_y, layer, (CountedObject **)&found.object);
        if (!found.object || !found.object->is_free_in_air())
            return 0;
        found.object->step_ticks_left = 1;
        let_go_first(vehicle, next, found);
    }
    if ((vehicle->waited_way & 0xf0) == 0x80) {
        // One in the air, to come down there
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[(int)vehicle->way & 7]);
        clear(found.object, 0);
        object_at_height(last_x, last_y, top_half(last_x, last_y),
                         (CountedObject **)&found.object);
        if (!found.object->is_free_in_air())
            return 0;
        found.object->step_ticks_left = 1;
        found.object->set_footprint_tiles(1, last_x, last_y, layer, 1);
        let_go_first(vehicle, next, found);
    }
    return 1;
}

// In a building, that says how it's to go through it: BY_ITSELF if it isn't one, or the
// building doesn't say
static __forceinline int way_through(Vehicle *vehicle, int x, int y, int layer, int next,
                                     Held<Building> &building, Held<Vehicle> &found)
{
    int to_x = x, to_y = y;
    if (occupant(x, y, layer) != OCCUPANT_BUILDING)
        step(to_x, to_y, vehicle->way & ROUTE_ENDS ? (int)vehicle->way & 7
            : g_opposite_ways[(int)vehicle->way & 7]);
    first_object_on(to_x, to_y, layer, (CountedObject **)&building.object);
    int from_x = x, from_y = y;
    step(from_x, from_y, g_opposite_ways[(int)vehicle->way & 7]);
    if (is_building(building.object)) {
        int way = building.object->step_through(vehicle, from_x, from_y);
        if (way != BY_ITSELF) {
            if (way < 0 || way > 7)
                return way == NO_WAY_IN ? -1 : way;
            to_x = x, to_y = y;
            step(to_x, to_y, way);
            DWORD cell = g_tiles[to_y][to_x];
            int kind = ground(cell, layer);
            if (g_speed_by_ground[kind] == 0xff
                || !vehicle->entry_values[VALUE_SPEEDS + g_speed_by_ground[kind]])
                return -200;
            int what = cell >> (layer * 3 + 12) & 7;
            if (what == OCCUPANT_BUILDING) {
                first_object_on(to_x, to_y, layer, (CountedObject **)&found.object);
                if ((CountedObject *)found.object != building.object)
                    return -2000;
            }
            if (occupant(x, y, layer) == OCCUPANT_BUILDING
                && (what == OCCUPANT_GIVES_WAY || what == OCCUPANT_STAYS
                    || what == OCCUPANT_MOVES)) {
                // Another is where it goes out
                FIND_ON_GROUND(to_x, to_y);
                FORGET(vehicle->way);
                if (!next) {
                    int facing = faced(vehicle->heading);
                    if (((int)vehicle->way & 7) == facing && facing >= 0)
                        return vehicle->ask_for_room(to_x, to_y, layer, way, 1, (__int64)way);
                }
                return -20;
            }
            if (what == OCCUPANT_NONE)
                set_occupant(to_x, to_y, layer, OCCUPANT_MOVES);
            vehicle->way = vehicle->way & (ROUTE_ENDS | ROUTE_REGIONS) | way;
            vehicle->flags |= FLAG_NEXT_TILE_TAKEN;
            return way;
        }
    }
    return BY_ITSELF;
}

// Into a building, at the end of its way: as it says, asked again once it's let in
static __forceinline int go_in(Vehicle *vehicle, int x, int y, int to_x, int to_y, int layer,
                               int next, Held<Vehicle> &found)
{
    first_object_on(to_x, to_y, layer, (CountedObject **)&found.object);
    if (!is_building(found.object))
        return -2000;
    int from_x = x, from_y = y;
    step(from_x, from_y, g_opposite_ways[(int)vehicle->way & 7]);
    int in = ((Building *)(CountedObject *)found.object)
                 ->step_through(vehicle, from_x, from_y);
    if (in >= 0 && in < 8 || in == NO_WAY_IN) {
        vehicle->flags |= FLAG_THROUGH_BUILDING | FLAG_STAYS_FOR_ACTION;
        if (occupant(x, y, layer) == OCCUPANT_GIVES_WAY)
            set_occupant(x, y, layer, OCCUPANT_STAYS);
        if (in == NO_WAY_IN)
            return -1;
        return vehicle->next_way(x, y, layer, next);
    }
    return in;
}

// Its route looked for: with a tile where others cross taken for the time (6), or the way
// from its region to the next one shut (0x8000)
static __forceinline void look_for_route(Vehicle *vehicle, int x, int y, int layer, int what,
                                         int to_x, int to_y, MapRegion *here, MapRegion *there)
{
    set_speeds(vehicle);
    if (what == 6)
        set_occupant(to_x, to_y, layer, OCCUPANT_BUILDING);
    else if (what == 0x8000)
        here->set_neighbour_closed(here->neighbour_index(there), 1);
    if (vehicle->way & ROUTE_REGIONS)
        empty(vehicle->route_regions);
    if (!(vehicle->flags & FLAG_IN_GROUP) || !vehicle->leader
        || !(vehicle->way = vehicle->leader->route_for(vehicle, &vehicle->route_regions))) {
        vehicle->way = find_route(x, y, layer, vehicle->routed_x, vehicle->routed_y,
            vehicle->destination_flags & DESTINATION_ROUTED_LAYER,
                vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7, &g_route_speeds,
            g_route_limits, &vehicle->route_regions);
        if (vehicle->flags & FLAG_IN_GROUP && vehicle->leader)
            vehicle->leader->restore_occupants_for(vehicle);
    }
    if (vehicle->flags & FLAG_IN_GROUP)
        vehicle->kept_way = vehicle->way;
    if (what == 0x8000)
        here->set_neighbour_closed(here->neighbour_index(there), 0);
    else if (what == 6)
        set_occupant(to_x, to_y, layer, OCCUPANT_NONE);
}

// Not sent anywhere: it's to stay where it is, once the count in the highest four bits
// has run out
static __forceinline void stay_or_count(Vehicle *vehicle, int x, int y, int layer)
{
    if (!(vehicle->destination_flags & DESTINATION_STEPS)) {
        vehicle->destination_y = y;
        vehicle->destination_x = x;
        vehicle->destination_flags = vehicle->destination_flags & ~DESTINATION_LAYER
            | (layer ? 2 : 0) | DESTINATION_ANY_STEPS;
    } else {
        vehicle->destination_flags = (vehicle->destination_flags & DESTINATION_STEPS) - 0x1000
            | vehicle->destination_flags & 0xfff;
    }
}

// Whether one more search for a route is allowed, which is counted
static __forceinline int may_search()
{
    if (g_flight_means[0].least <= (int)g_flight_means[0].numbers.elements[0]
        || g_flight_means[0].mean <= g_flight_means[0].sum)
        return 0;
    g_flight_means[0].sum++;
    g_flight_means[0].numbers.elements[0]++;
    return 1;
}

int Vehicle::next_way(int x, int y, int layer, int next)
{
    int to_x = 0x7fffffff, to_y = 0x7fffffff;
    Held<Building> building((CountedObject *)0, 0);
    Held<Vehicle> found((CountedObject *)0, 0);
    int ended = 0;
    if (flags & FLAG_NEXT_TILE_TAKEN)
        return (int)way & 7;
    if (flags & FLAG_MAKES_ROOM) {
        if (!let_through(this, x, y, layer, next, found))
            return -20;
        flags &= ~FLAG_MAKES_ROOM;
    }
    if (flags & FLAG_LETS_ANOTHER_GO) {
        if (next)
            return LOOK_AGAIN;
        flags &= ~FLAG_LETS_ANOTHER_GO;
        if (way & ROUTE_STEPS) {
            // It goes one step on, and no further
            to_x = x, to_y = y;
            step(to_x, to_y, (int)way & 7);
            destination_x = to_x;
            destination_y = to_y;
            destination_flags = destination_flags & ~DESTINATION_LAYER | (layer ? 2 : 0);
            way &= ROUTE_REGIONS | 7;
        }
        return -(int)way_wait_ticks;
    }
    if (flags & FLAG_WAITS_FOR_ROOM)
        return -0x7fff;
    if (flags & FLAG_THROUGH_BUILDING) {
        int through = way_through(this, x, y, layer, next, building, found);
        if (through != BY_ITSELF)
            return through;
        flags &= ~(FLAG_THROUGH_BUILDING | FLAG_STAYS_FOR_ACTION);
    }
    int listed = flags & FLAG_IN_GROUP;
    if (listed && next)
        go_on(kept_way);
    int i = route_regions.count;
    while (--i >= 0)
        if (!(route_regions.elements[i].region->ground_kind & 0x80))
            break;
    if (i >= 0 || route_regions.count == 0)
        ended = 1;
    if (next)
        go_on(way);
    if (listed)
        way = kept_way;
    if (!ended
        && !(routed_x == destination_x && routed_y == destination_y
             && (destination_flags >> 1 & 1) == (destination_flags & 1)))
        ended = has_to_look(this);
    if (!(destination_flags & DESTINATION_ANY_STEPS))
        stay_or_count(this, x, y, layer);
    if (x == destination_x && y == destination_y && layer == (destination_flags >> 1 & 1)
        && !(way & ROUTE_STEPS))
        return IS_THERE;
    MapRegion *here = 0, *there = 0;
    for (int tries = 0;; tries++) {
        int what = 0;
        if (!ended) {
            if (way & ROUTE_STEPS) {
                int way = (int)this->way & 7;
                to_x = x, to_y = y;
                step(to_x, to_y, way);
                what = occupant(to_x, to_y, layer);
                if (what == OCCUPANT_NONE) {
                    if (way >= 4)
                        what = crossed(this, x, y, layer, way, found);
                } else if (flags & FLAG_IN_GROUP
                    && (what == OCCUPANT_MOVES || what == OCCUPANT_GIVES_WAY
                        || what == OCCUPANT_STAYS)) {
                    // Who's there, or comes there
                    FIND_ON_GROUND(to_x, to_y);
                    if (!found.object)
                        find_who_comes(to_x, to_y, layer, found);
                }
                if (what == OCCUPANT_NONE) {
                    set_occupant(to_x, to_y, layer, OCCUPANT_MOVES);
                    flags |= FLAG_NEXT_TILE_TAKEN;
                    return (int)this->way & 7;
                }
                if (flags & FLAG_IN_GROUP && (what == OCCUPANT_GIVES_WAY || what == OCCUPANT_STAYS
                    || what == OCCUPANT_MOVES)
                    && is_vehicle(found.object) && found.object->flags & FLAG_IN_GROUP
                    && found.object->leader == leader && leader
                    && leader->asks_to_go_first(this, found.object)) {
                    FORGET(this->way);
                    return -20;
                }
                if (tries == 0) {
                    // Another route, if there have been few searches
                    FORGET(this->way);
                    if (!may_search()) {
                        kept_way = this->way;
                        return -40;
                    }
                } else {
                    int other = 0;
                    if (tries == 1) {
                        here = region_at(x, y, layer, KIND());
                        there = region_at(to_x, to_y, layer, KIND());
                        other = here != there;
                    }
                    if (other) {
                        // And one that doesn't go into that region so
                        what = 0x8000;
                        FORGET(this->way);
                    } else {
                        if ((what == OCCUPANT_GIVES_WAY || what == OCCUPANT_STAYS)
                            && this->way & ROUTE_ENDS
                            && STEPS(this->way) <= 4
                                && destination_flags & DESTINATION_NEAR_ENOUGH) {
                            if (is_taken(this, x, y, layer)) {
                                // It's near enough
                                FORGET(this->way);
                                kept_way = this->way;
                                return LOOK_AGAIN;
                            }
                        }
                        if (what == OCCUPANT_BUILDING && STEPS(this->way) == 1)
                            return go_in(this, x, y, to_x, to_y, layer, next, found);
                        unsigned __int64 route = this->way;
                        FORGET(this->way);
                        if (next)
                            return -20;
                        int facing = faced(heading);
                        if (((int)this->way & 7) != facing || facing < 0)
                            return -20;
                        return ask_for_room(to_x, to_y, layer, (int)route & 7, (int)(route >> 59),
                                            route);
                    }
                }
            }
        }
        if (ended || route_regions.count == 0 && !(flags & FLAG_IN_GROUP)) {
            // From the start
            empty(route_regions);
            destination_flags &= ~DESTINATION_ROUTED_LAYER;
            routed_x = destination_x;
            routed_y = destination_y;
            if (destination_flags & DESTINATION_LAYER)
                destination_flags |= DESTINATION_ROUTED_LAYER;
            way = 0;
            ended = 0;
        }
        if (way & ROUTE_STEPS)
            continue;
        look_for_route(this, x, y, layer, what, to_x, to_y, here, there);
        if (!(way & ROUTE_STEPS)) {
            way = faced(heading);
            return LOOK_AGAIN;
        }
    }
}
