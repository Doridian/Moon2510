// The way a vehicle on the ground goes on from a tile (Vehicle's
// 0x4aab10, src/vehicle.h): the next step of its route, the route looked for
// again once it's done or can't be gone, and what's in the way.
#include <windows.h>
#include "vehicleway.h"
#include "player.h"
#include "objectkind.h"

extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y
extern "C" Type_00564e10 DAT_0076cc4c;          // its speeds, for the search
extern "C" const WORD DAT_00746388[8];

static __forceinline int is_vehicle(Vehicle *object)
{
    return object && IS_A(object, OBJECT_VEHICLE);
}

// Which of the two kinds of ways it goes, for the regions
#define KIND_OF(vehicle) ((vehicle)->entry_values[38] >> 3 & 1)
#define KIND() KIND_OF(this)
#define FIND_ON_GROUND(x, y)                                                                      \
    (clear(found.object, 0), FUN_005499b0(x, y, layer, (CountedObject **)&found.object))

// Aslant, between two others: whether one of them crosses it (6), or none (0)
static __forceinline int crossed(Vehicle *vehicle, int x, int y, int layer, int way,
                                 Held<Vehicle> &found)
{
    int one_x = x, one_y = y;
    step(one_x, one_y, (int)vehicle->way & 3);
    if (occupant(one_x, one_y, layer) == 1) {
        int other_x = x, other_y = y;
        step(other_x, other_y, (way + 3) % 4);
        if (occupant(other_x, other_y, layer) == 1) {
            int crossing;
            int across;
            FIND_ON_GROUND(other_x, other_y);
            if (is_vehicle(found.object)) {
                crossing = found.object->flags & 0x1000
                                   && found.object->flags & 0x2000
                               ? (int)found.object->way & 7
                               : -1;
                across = (((int)vehicle->way & 7) + 1) % 4 + 4;
            } else {
                one_x = x, one_y = y;
                step(one_x, one_y, (int)vehicle->way & 3);
                FIND_ON_GROUND(one_x, one_y);
                if (!is_vehicle(found.object))
                    return 0;
                crossing = found.object->flags & 0x1000
                                   && found.object->flags & 0x2000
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
        at_x += DAT_0073a878[on];
        at_y += DAT_0073a880[on];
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
    const int *speeds = vehicle->flags & 0x400000 && vehicle->leader
                            ? vehicle->leader->FUN_004c5400(vehicle)
                            : (const int *)&vehicle->entry_values[0x7c / 4];
    for (int i = 0; i < 16; i++) {
        if (DAT_00745d08[i] == 0xff || !speeds[DAT_00745d08[i]])
            ((WORD *)&DAT_0076cc4c)[i] = 0;
        else
            ((WORD *)&DAT_0076cc4c)[i] = speeds[DAT_00745d08[i]];
    }
}

// The one beside a tile that's on its way there
static __forceinline void find_who_comes(int to_x, int to_y, int layer, Held<Vehicle> &found)
{
    for (int i = 0; i < 8; i++) {
        int near_x = DAT_0073a878[i] + to_x;
        int near_y = DAT_0073a880[i] + to_y;
        FIND_ON_GROUND(near_x, near_y);
        if (is_vehicle(found.object) && found.object->flags & 0x2000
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
    MapRegion *before = region_at(vehicle->field_154, vehicle->field_155, vehicle->field_11e & 1,
        KIND_OF(vehicle));
    MapRegion *now = region_at(vehicle->field_11c, vehicle->field_11d, vehicle->field_11e >> 1 & 1,
        KIND_OF(vehicle));
    if (before != now) {
        int i;
        for (i = vehicle->route_regions.count - 1; i >= 0; i--)
            if (vehicle->route_regions.elements[i].region == now)
                break;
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
    found.object->flags |= 0x2000;
    found.object->flags &= ~0x4000;
    found.object->flags |= 0x10000;
    if (next)
        go_on(vehicle->way);
    if (vehicle->flags & 0x400000)
        vehicle->field_130 = vehicle->way;
    vehicle->flags |= 0x8000;
}

// One waits to come where it was a step ago, on the ground or down from the air: let
// go first, or 0 while that one can't yet
static __forceinline int let_through(Vehicle *vehicle, int x, int y, int layer, int next,
                                     Held<Vehicle> &found)
{
    if ((vehicle->field_15a & 0xf0) < 0x80) {
        // The one that waits to come where it was a step ago
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[(int)vehicle->way & 7]);
        if (occupant(last_x, last_y, layer) != 4)
            set_occupant(last_x, last_y, layer, 1);
        int to_x = last_x, to_y = last_y;
        step(to_x, to_y, g_opposite_ways[vehicle->field_15a >> 4]);
        found.object = 0;
        FUN_005499b0(to_x, to_y, layer, (CountedObject **)&found.object);
        if (!found.object || !found.object->is_free_in_air())
            return 0;
        found.object->can_start = 1;
        let_go_first(vehicle, next, found);
    }
    if ((vehicle->field_15a & 0xf0) == 0x80) {
        // One in the air, to come down there
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[(int)vehicle->way & 7]);
        clear(found.object, 0);
        object_at_height(last_x, last_y, top_half(last_x, last_y),
                         (CountedObject **)&found.object);
        if (!found.object->is_free_in_air())
            return 0;
        found.object->can_start = 1;
        found.object->FUN_00547380(1, last_x, last_y, layer, 1);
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
    if (occupant(x, y, layer) != 4)
        step(to_x, to_y, vehicle->way & ROUTE_ENDS ? (int)vehicle->way & 7
            : g_opposite_ways[(int)vehicle->way & 7]);
    FUN_00549010(to_x, to_y, layer, (CountedObject **)&building.object);
    int from_x = x, from_y = y;
    step(from_x, from_y, g_opposite_ways[(int)vehicle->way & 7]);
    if (is_building(building.object)) {
        int way = building.object->FUN_00437920(vehicle, from_x, from_y);
        if (way != BY_ITSELF) {
            if (way < 0 || way > 7)
                return way == NO_WAY_IN ? -1 : way;
            to_x = x, to_y = y;
            step(to_x, to_y, way);
            DWORD cell = g_tiles[to_y][to_x];
            int kind = ground(cell, layer);
            if (DAT_00745d08[kind] == 0xff || !vehicle->entry_values[0x7c / 4 + DAT_00745d08[kind]])
                return -200;
            int what = cell >> (layer * 3 + 12) & 7;
            if (what == 4) {
                FUN_00549010(to_x, to_y, layer, (CountedObject **)&found.object);
                if ((CountedObject *)found.object != building.object)
                    return -2000;
            }
            if (occupant(x, y, layer) == 4 && (what == 2 || what == 3 || what == 1)) {
                // Another is where it goes out
                FIND_ON_GROUND(to_x, to_y);
                FORGET(vehicle->way);
                if (!next) {
                    int facing = faced(vehicle->heading);
                    if (((int)vehicle->way & 7) == facing && facing >= 0)
                        return vehicle->FUN_004b38f0(to_x, to_y, layer, way, 1, (__int64)way);
                }
                return -20;
            }
            if (what == 0)
                set_occupant(to_x, to_y, layer, 1);
            vehicle->way = vehicle->way & (ROUTE_ENDS | ROUTE_REGIONS) | way;
            vehicle->flags |= 0x2000;
            return way;
        }
    }
    return BY_ITSELF;
}

// Into a building, at the end of its way: as it says, asked again once it's let in
static __forceinline int go_in(Vehicle *vehicle, int x, int y, int to_x, int to_y, int layer,
                               int next, Held<Vehicle> &found)
{
    FUN_00549010(to_x, to_y, layer, (CountedObject **)&found.object);
    if (!is_building(found.object))
        return -2000;
    int from_x = x, from_y = y;
    step(from_x, from_y, g_opposite_ways[(int)vehicle->way & 7]);
    int in = ((Building *)(CountedObject *)found.object)
                 ->FUN_00437920(vehicle, from_x, from_y);
    if (in >= 0 && in < 8 || in == NO_WAY_IN) {
        vehicle->flags |= 0x820000;
        if (occupant(x, y, layer) == 2)
            set_occupant(x, y, layer, 3);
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
        set_occupant(to_x, to_y, layer, 4);
    else if (what == 0x8000)
        here->FUN_00562d50(here->FUN_00562d90(there), 1);
    if (vehicle->way & ROUTE_REGIONS)
        empty(vehicle->route_regions);
    if (!(vehicle->flags & 0x400000) || !vehicle->leader
        || !(vehicle->way = vehicle->leader->FUN_004c59f0(vehicle, &vehicle->route_regions))) {
        vehicle->way = FUN_00564e10(x, y, layer, vehicle->field_154, vehicle->field_155,
            vehicle->field_11e & 1, vehicle->entry_values[38] >> 3 & 7, &DAT_0076cc4c,
            DAT_00746388, &vehicle->route_regions);
        if (vehicle->flags & 0x400000 && vehicle->leader)
            vehicle->leader->FUN_004c5ae0(vehicle);
    }
    if (vehicle->flags & 0x400000)
        vehicle->field_130 = vehicle->way;
    if (what == 0x8000)
        here->FUN_00562d50(here->FUN_00562d90(there), 0);
    else if (what == 6)
        set_occupant(to_x, to_y, layer, 0);
}

// Not sent anywhere: it's to stay where it is, once the count in the highest four bits
// has run out
static __forceinline void stay_or_count(Vehicle *vehicle, int x, int y, int layer)
{
    if (!(vehicle->field_11e & 0xf000)) {
        vehicle->field_11d = y;
        vehicle->field_11c = x;
        vehicle->field_11e = vehicle->field_11e & ~2 | (layer ? 2 : 0) | 0x800;
    } else {
        vehicle->field_11e = (vehicle->field_11e & 0xf000) - 0x1000 | vehicle->field_11e & 0xfff;
    }
}

// Whether one more search for a route is allowed, which is counted
static __forceinline int may_search()
{
    if (DAT_0076cc98[0].field_0 <= (int)DAT_0076cc98[0].field_c.elements[0]
        || DAT_0076cc98[0].field_4 <= DAT_0076cc98[0].field_20)
        return 0;
    DAT_0076cc98[0].field_20++;
    DAT_0076cc98[0].field_c.elements[0]++;
    return 1;
}

int Vehicle::next_way(int x, int y, int layer, int next)
{
    int to_x = 0x7fffffff, to_y = 0x7fffffff;
    Held<Building> building((CountedObject *)0, 0);
    Held<Vehicle> found((CountedObject *)0, 0);
    int ended = 0;
    if (flags & 0x2000)
        return (int)way & 7;
    if (flags & 0x10000) {
        if (!let_through(this, x, y, layer, next, found))
            return -20;
        flags &= ~0x10000;
    }
    if (flags & 0x8000) {
        if (next)
            return LOOK_AGAIN;
        flags &= ~0x8000;
        if (way & ROUTE_STEPS) {
            // It goes one step on, and no further
            to_x = x, to_y = y;
            step(to_x, to_y, (int)way & 7);
            field_11c = to_x;
            field_11d = to_y;
            field_11e = field_11e & ~2 | (layer ? 2 : 0);
            way &= ROUTE_REGIONS | 7;
        }
        return -(int)field_15c;
    }
    if (flags & 0x4000)
        return -0x7fff;
    if (flags & 0x20000) {
        int through = way_through(this, x, y, layer, next, building, found);
        if (through != BY_ITSELF)
            return through;
        flags &= ~0x820000;
    }
    int listed = flags & 0x400000;
    if (listed && next)
        go_on(field_130);
    int i = route_regions.count;
    while (--i >= 0)
        if (!(route_regions.elements[i].region->field_10 & 0x80))
            break;
    if (i >= 0 || route_regions.count == 0)
        ended = 1;
    if (next)
        go_on(way);
    if (listed)
        way = field_130;
    if (!ended
        && !(field_154 == field_11c && field_155 == field_11d
             && (field_11e >> 1 & 1) == (field_11e & 1)))
        ended = has_to_look(this);
    if (!(field_11e & 0x800))
        stay_or_count(this, x, y, layer);
    if (x == field_11c && y == field_11d && layer == (field_11e >> 1 & 1)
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
                if (what == 0) {
                    if (way >= 4)
                        what = crossed(this, x, y, layer, way, found);
                } else if (flags & 0x400000 && (what == 1 || what == 2 || what == 3)) {
                    // Who's there, or comes there
                    FIND_ON_GROUND(to_x, to_y);
                    if (!found.object)
                        find_who_comes(to_x, to_y, layer, found);
                }
                if (what == 0) {
                    set_occupant(to_x, to_y, layer, 1);
                    flags |= 0x2000;
                    return (int)this->way & 7;
                }
                if (flags & 0x400000 && (what == 2 || what == 3 || what == 1)
                    && is_vehicle(found.object) && found.object->flags & 0x400000
                    && found.object->leader == leader && leader
                    && leader->FUN_004c5b40(this, found.object)) {
                    FORGET(this->way);
                    return -20;
                }
                if (tries == 0) {
                    // Another route, if there have been few searches
                    FORGET(this->way);
                    if (!may_search()) {
                        field_130 = this->way;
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
                        if ((what == 2 || what == 3) && this->way & ROUTE_ENDS
                            && STEPS(this->way) <= 4 && field_11e & 4) {
                            if (is_taken(this, x, y, layer)) {
                                // It's near enough
                                FORGET(this->way);
                                field_130 = this->way;
                                return LOOK_AGAIN;
                            }
                        }
                        if (what == 4 && STEPS(this->way) == 1)
                            return go_in(this, x, y, to_x, to_y, layer, next, found);
                        unsigned __int64 route = this->way;
                        FORGET(this->way);
                        if (next)
                            return -20;
                        int facing = faced(heading);
                        if (((int)this->way & 7) != facing || facing < 0)
                            return -20;
                        return FUN_004b38f0(to_x, to_y, layer, (int)route & 7, (int)(route >> 59),
                                            route);
                    }
                }
            }
        }
        if (ended || route_regions.count == 0 && !(flags & 0x400000)) {
            // From the start
            empty(route_regions);
            field_11e &= ~1;
            field_154 = field_11c;
            field_155 = field_11d;
            if (field_11e & 2)
                field_11e |= 1;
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
