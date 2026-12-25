// The vehicles' steps (Vehicle, src/vehicle.h): a vehicle made and put
// on a tile, a tick of the step it's in, and the heights the flying ones
// take, a bit each of 15.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "mission.h"
#include "objects.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"
#include "objectflags.h"
#include "unitvalues.h"

// What's found at a tile, held: standing_vehicle_on's in a layer (src/mapfind.h),
// object_at_height's at a level counted from the route's low four bits
extern "C" void __stdcall standing_vehicle_on(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

// The way through a turn: 47 points of a tile's 1/256ths from its middle,
// and the angle at each
struct Type_00745e04 {
    signed char field_0;
    signed char field_1;
    signed char field_2;
};
extern "C" const Type_00745e04 g_curve_points[10][47];

// By tile and layer, how high what's there reaches; by tile, the ground's
// own height
extern "C" WORD g_heights_reached[2][256][256];
extern "C" WORD g_ground_height[256][256];

// By tile: bit 2, whether there's a mark already
extern "C" BYTE g_tiles_with_mines[256][256];
extern "C" int g_second_random_state;   // the marks' random generator

// The building on a tile of its kind of ground (5): the slot given takes it,
// held
extern "C" void __stdcall bridge_part_at(int x, int y, int layer, MapObject **found);

Vehicle *Vehicle::construct()
{
    ScriptedUnit::construct();
    route_regions.elements = 0;
    route_regions.grow_by = 0;
    route_regions.room = 0;
    route_regions.count = 0;
    set_vftable(&route_regions, &RegionArray::vftable);
    memset(moving_effects, 0, sizeof moving_effects);
    memset(ground_effects, 0, sizeof ground_effects);
    followed_object = 0;
    set_vftable(this, &vftable);
    return this;
}

// An array of slots let go of, from the last
static __forceinline void let_go_backwards(CountedObject **slots, int count)
{
    slots += count;
    do {
        --slots;
        let_go(*slots);
    } while (--count);
}

// The destructor's parts, in the order the compiler gives them
static __forceinline void destroy(Vehicle *unit)
{
    let_go(unit->followed_object);
    let_go_backwards(unit->ground_effects, 2);
    let_go_backwards(unit->moving_effects, 2);
    set_vftable(&unit->route_regions, &RegionArray::vftable);
    if (unit->route_regions.elements) {
        HeldRegion *region = unit->route_regions.elements;
        for (int n = unit->route_regions.count; n; n--, region++)
            region->~HeldRegion();
        deallocate(unit->route_regions.elements);
        unit->route_regions.elements = 0;
    }
    set_vftable(&unit->route_regions, &ArrayRoot::vftable);
    unit->ScriptedUnit::destruct();
}

Vehicle *Vehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    ::destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

void Vehicle::destruct()
{
    set_vftable(this, &vftable);
    ::destroy(this);
}

int Vehicle::own_put_at_tile(int x, int y, int z, BYTE facing, int flags)
{
    DWORD cell = g_tiles[y][x];
    int kind = ground(cell, z);
    if (cell >> (z * 3 + 12) & 7)
        return 0;
    if (g_speed_by_ground[kind] == 0xff || !entry_values[VALUE_SPEEDS + g_speed_by_ground[kind]]
        && !(entry_values[VALUE_MOVES] & MOVES_PUT_ANYWHERE))
        return 0;
    step_roll = 0;
    PlacedObject::own_put_at_tile(x, y, z, facing, flags);
    settle_on_ground(&position, &heading, 1, 0);
    if (flags & FLAG_LIVE) {
        set_footprint_tiles((this->flags & FLAGS_STAYS ? 1 : 0) + 2, x, y, z, 1);
        show_on_tile((flies() ? 0x10 : 0) + 0x10, x, y, z, 1);
    }
    step_curve = -1;
    step_end_x = position.x;
    step_end_heading = heading;
    step_end_y = position.y;
    step_end_z = position.z & 0x1fff;
    destination_x = x;
    routed_x = x;
    step_ticks_left = 0;
    step_ticks = 0;
    field_179 = 0;
    wheel_frame = 0;
    curve_end_point = 0;
    step_end_frame = 0;
    step_tilt = 0;
    step_end_tilt = 0;
    step_frames = 0;
    curve_points = 0;
    step_turn = 0;
    step_z = 0;
    step_y = 0;
    step_x = 0;
    destination_y = y;
    routed_y = y;
    destination_flags = heading | 0xff0f;
    if (!flies())
        destination_flags = (z ? 3 : 0) | destination_flags & 0xfffc;
    if (flies())
        this->flags |= FLAG_ON_GROUND;
    route = 0;
    way = 0;
    kept_way = 0;
    route_regions.set_size(0, -1, 1);
    field_156 = 0;
    field_158 = 0;
    waited_way = 0;
    way_wait_ticks = 0;
    this->flags &= ~(FLAG_MOVING | FLAG_NEXT_TILE_TAKEN);
    player_part()->add_vehicle(this, 0, 0);
    return 1;
}

// The step's curve: which one in the low four bits of step_curve, turned or
// mirrored by the next three, and driven backwards with the last
__forceinline void Vehicle::follow_curve()
{
    int point = curve_end_point - (signed char)curve_points * step_ticks_left / step_ticks - 1;
    if (point < 0)
        point = 0;
    else if (point > 46)
        point = 46;
    int x, y, angle;
    int curve = (BYTE)step_curve & 15;
    switch ((BYTE)step_curve >> 4 & 7) {
    case 0:
        x = g_curve_points[curve][point].field_0;
        y = g_curve_points[curve][point].field_1;
        angle = g_curve_points[curve][point].field_2;
        break;
    case 1:
        x = -g_curve_points[curve][point].field_1;
        y = g_curve_points[curve][point].field_0;
        angle = g_curve_points[curve][point].field_2 + 0x40;
        break;
    case 2:
        x = -g_curve_points[curve][point].field_0;
        y = -g_curve_points[curve][point].field_1;
        angle = g_curve_points[curve][point].field_2 + 0x80;
        break;
    case 3:
        x = g_curve_points[curve][point].field_1;
        y = -g_curve_points[curve][point].field_0;
        angle = g_curve_points[curve][point].field_2 + 0xc0;
        break;
    case 4:
        x = -g_curve_points[curve][point].field_0;
        y = g_curve_points[curve][point].field_1;
        angle = -g_curve_points[curve][point].field_2;
        break;
    case 5:
        x = -g_curve_points[curve][point].field_1;
        y = -g_curve_points[curve][point].field_0;
        angle = 0x40 - g_curve_points[curve][point].field_2;
        break;
    case 6:
        x = g_curve_points[curve][point].field_0;
        y = -g_curve_points[curve][point].field_1;
        angle = 0x80 - g_curve_points[curve][point].field_2;
        break;
    case 7:
        x = g_curve_points[curve][point].field_1;
        y = g_curve_points[curve][point].field_0;
        angle = 0xc0 - g_curve_points[curve][point].field_2;
        break;
    default:
        __assume(0);
    }
    position.x = (position.x & 0xff80 | 0x80) + x;
    position.y = (position.y & 0xff80 | 0x80) + y;
    BYTE facing = angle;
    if (step_curve & 0x80)
        facing += 0x80;
    heading = facing;
}

// Its roll, by how it turned
__forceinline void Vehicle::roll_on(int before)
{
    if (!step_x && !step_y) {
        if (step_roll > 0)
            step_roll--;
        else if (step_roll < 0)
            step_roll++;
    } else {
        int roll = (signed char)(heading - before) * 4 - step_roll;
        if (roll < 0)
            step_roll--;
        else if (roll > 0)
            step_roll++;
    }
}

__forceinline void Vehicle::drop_waiting()
{
    // More than 200 ticks into a step of more than 0xf00: one tick is left, and
    // if it waits for room, the vehicle it asked for it (waited_way says where
    // that is) forgets that it did
    if (step_ticks > 0xf00 && step_ticks_left < step_ticks - 200) {
        step_ticks_left = 1;
        if (flags & FLAG_WAITS_FOR_ROOM) {
            CountedObject *found = 0;
            int x = tile_x();
            int y = tile_y();
            int way = waited_way & 15;
            if (way < 8) {
                step(x, y, way);
                standing_vehicle_on(x, y, layer(), &found);
            } else if (way == 8) {
                standing_vehicle_on(x, y, layer(), &found);
            } else if (way < 12) {
                object_at_height(x, y, ((int)route & 15) + 1 + (route ? way - 9 : 0), &found);
            }
            if ((waited_way & 15) != 15 && found)
                ((Vehicle *)found)->waited_way |= 0xf0;
            flags &= ~FLAG_WAITS_FOR_ROOM;
            let_go(found);
        }
    }
}

int Vehicle::FUN_004a9330()
{
    int before = (signed char)heading;
    if (step_ticks_left && !--step_ticks_left) {
        position.x = step_end_x;
        position.y = step_end_y;
        heading = step_end_heading;
        animation_frames[1] = step_end_frame;
        return 0;
    }
    if (!step_ticks_left)
        return 0;
    if ((BYTE)step_curve >= 0xfe) {
        position.x = step_end_x - (short)step_x * step_ticks_left / step_ticks;
        position.y = step_end_y - (short)step_y * step_ticks_left / step_ticks;
        heading = step_end_heading - (signed char)step_turn * step_ticks_left / step_ticks;
    } else {
        follow_curve();
    }
    place_at(&position, &heading, 0);
    animation_frames[1] = step_end_frame - (signed char)step_frames * step_ticks_left / step_ticks;
    roll_on(before);
    settle_on_ground(&position, &heading, 0, 0);
    drop_waiting();
    return 1;
}

// The same in the air (GOES_IN_AIR, GOES_IN_AIR_4): with the height, the tilt
// and the rotor's speed. With MOVES_ANY_WAY it doesn't turn as it goes
#define KIND_IN_AIR() (entry_values[VALUE_MOVES] & MOVES_MASK)
int Vehicle::move_on_in_air()
{
    int before = (signed char)heading;
    if (step_ticks_left && !--step_ticks_left) {
        position.x = step_end_x;
        position.y = step_end_y;
        position.z = step_end_z;
        if (KIND_IN_AIR() != MOVES_ANY_WAY)
            heading = step_end_heading;
        tilt = step_end_tilt;
        wheel_frame = step_end_frame;
        roll_on(before);
        if (KIND_IN_AIR() != MOVES_ANY_WAY && route > 15)
            roll = step_roll;
        return 0;
    }
    if (!step_ticks_left)
        return 0;
    if ((BYTE)step_curve >= 0xfe) {
        position.x = step_end_x - (short)step_x * step_ticks_left / step_ticks;
        position.y = step_end_y - (short)step_y * step_ticks_left / step_ticks;
        position.z = step_end_z - (short)step_z * step_ticks_left / step_ticks;
        if (KIND_IN_AIR() != MOVES_ANY_WAY)
            heading = step_end_heading - (signed char)step_turn * step_ticks_left / step_ticks;
    } else {
        BYTE facing = heading;
        follow_curve();
        position.z = step_end_z - (short)step_z * step_ticks_left / step_ticks;
        if (KIND_IN_AIR() == MOVES_ANY_WAY)
            heading = facing;
    }
    tilt = step_end_tilt - (signed char)step_tilt * step_ticks_left / step_ticks;
    wheel_frame = step_end_frame - (signed char)step_frames * step_ticks_left / step_ticks;
    roll_on(before);
    if (KIND_IN_AIR() != MOVES_ANY_WAY && route > 15)
        roll = step_roll;
    place_at(&position, &heading, 0);
    drop_waiting();
    return 1;
}

int Vehicle::FUN_004b1e30()
{
    int before = (signed char)heading;
    if (step_ticks_left && !--step_ticks_left) {
        position.x = step_end_x;
        position.y = step_end_y;
        position.z = step_end_z;
        heading = step_end_heading;
        animation_frames[1] = step_end_frame;
        return 0;
    }
    if (!step_ticks_left)
        return 0;
    if ((BYTE)step_curve >= 0xfe) {
        position.x = step_end_x - (short)step_x * step_ticks_left / step_ticks;
        position.y = step_end_y - (short)step_y * step_ticks_left / step_ticks;
        position.z = step_end_z - (short)step_z * step_ticks_left / step_ticks;
        heading = step_end_heading - (signed char)step_turn * step_ticks_left / step_ticks;
    } else {
        follow_curve();
    }
    place_at(&position, &heading, 0);
    animation_frames[1] = step_end_frame - (signed char)step_frames * step_ticks_left / step_ticks;
    int roll = (signed char)(heading - before) * 4 - step_roll;
    if (roll < 0)
        step_roll--;
    else if (roll > 0)
        step_roll++;
    return 1;
}

void Vehicle::own_set_footprint_tiles(int kind, int x, int y, int layer, int height)
{
    Held<MapObject> found((CountedObject *)0, 0);
    DWORD *cell = &g_tiles[y][x];
    *cell = *cell & ~(7 << (layer * 3 + 12)) | kind << (layer * 3 + 12);
    if (!height)
        return;
    if (kind) {
        g_heights_reached[layer][y][x] = height_on_tile(x, y, layer) + top_height;
    } else if (layer || (*cell & 15) != 5) {
        g_heights_reached[layer][y][x] = layer ? 0x800 : g_ground_height[y][x];
        return;
    } else {
        bridge_part_at(x, y, 0, &found.object);
        g_heights_reached[0][y][x] = found.object->position.z;
    }
}

// The heights from one to another, and as many more on either side as a
// vehicle takes, taken or given back
void Vehicle::occupy_heights(int on, int x, int y, int from, int to, int size)
{
    if (from < to) {
        int height = from - size > 0 ? from - size : 0;
        int last = to + size < 15 ? to + size : 14;
        for (; height <= last; height++) {
            if (on)
                g_heights_taken[y][x] |= 1 << height;
            else
                g_heights_taken[y][x] &= ~(1 << height);
        }
    } else {
        int height = from + size < 15 ? from + size : 14;
        int last = to - size > 0 ? to - size : 0;
        for (; height >= last; height--) {
            if (on)
                g_heights_taken[y][x] |= 1 << height;
            else
                g_heights_taken[y][x] &= ~(1 << height);
        }
    }
}

// Heights to be at added where there's room for the vehicle and the one
// below, or the one above, is there already; bit 0 of the flags if any was
WORD Vehicle::FUN_004b23e0(WORD heights, WORD taken, BYTE *flags, int size)
{
    int height;
    int room = size;
    for (height = 0; height < 15; height++) {
        if (taken & 1 << height)
            room = 0;
        else
            room++;
        if (room >= size * 2 + 1) {
            int middle = height - size;
            if (!(heights & 1 << middle) && middle - 1 >= 0 && heights & 1 << (middle - 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    for (; height < size + 15; height++) {
        room++;
        if (room >= size * 2 + 1) {
            int middle = height - size;
            if (!(heights & 1 << middle) && middle - 1 >= 0 && heights & 1 << (middle - 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    room = size;
    for (height = 14; height >= 0; height--) {
        if (taken & 1 << height)
            room = 0;
        else
            room++;
        if (room >= size * 2 + 1) {
            int middle = height + size;
            if (!(heights & 1 << middle) && height + size + 1 < 15
                && heights & 1 << (height + size + 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    for (; height >= -size; height--) {
        room++;
        if (room >= size * 2 + 1) {
            int middle = height + size;
            if (!(heights & 1 << middle) && height + size + 1 < 15
                && heights & 1 << (height + size + 1)) {
                heights |= 1 << middle;
                *flags |= 1;
            }
        }
    }
    return heights;
}

// The heights a vehicle can be at in a tile, from those it can be at in the
// one before: with room for it, and not further than it climbs in a step
WORD Vehicle::reachable_heights(WORD heights, WORD taken, int up, int size, int climb)
{
    int result = 0;
    int room = size;
    int height;
    for (height = 0; height < 15; height++) {
        if (!(taken & 1 << height))
            room++;
        else
            room = 0;
        if (room >= size * 2 + 1 && height + up <= size + climb + 14
            && heights & (((1 << (climb * 2 + 1)) - 1) << 14) >> (size - height - up + climb + 14))
            result |= 1 << (height - size);
    }
    for (; height < size + 15; height++) {
        room++;
        if (room >= size * 2 + 1 && height + up <= size + climb + 14
            && heights & (((1 << (climb * 2 + 1)) - 1) << 14) >> (size - height - up + climb + 14))
            result |= 1 << (height - size);
    }
    return result;
}

// The heights between the nearest two of which one is in the first set and
// the other in the third, through the second
WORD Vehicle::FUN_004b26f0(WORD from, WORD through, WORD to)
{
    int result = 0;
    int start = 0;
    int end = 0x7fffffff;
    int last = -1;
    int height;
    for (height = 0; height < 15; height++) {
        if (1 << height & from) {
            last = height;
        } else if (!(1 << height & through)) {
            last = -1;
        } else if (1 << height & to && last >= 0 && height - last < end - start) {
            start = last;
            end = height;
        }
    }
    last = -1;
    for (height = 15; height >= 0; height--) {
        if (1 << height & from) {
            last = height;
        } else if (!(1 << height & through)) {
            last = -1;
        } else if (1 << height & to && last >= 0 && last - height < abs(start - end)) {
            start = last;
            end = height;
        }
    }
    if (start < end) {
        for (height = start; height <= end; height++)
            result |= 1 << height;
    } else {
        for (height = end; height <= start; height++)
            result |= 1 << height;
    }
    return result;
}

void Vehicle::leave_track_on(int ground, int x, int y, int layer)
{
    if (ground != 1 && ground != 3)
        return;
    int free = (BYTE)~g_tiles_with_mines[y][x] >> 2 & 1;
    if (!free || entry_values[VALUE_TRACK_MARKS] == -1)
        return;
    GroundMark *mark = (GroundMark *)allocate_flash(sizeof(GroundMark));
    mark = mark ? mark->construct() : 0;
    g_second_random_state = g_second_random_state * 0x343fd + 0x269ec3;
    mark->make_from_entry((g_second_random_state >> 16 & 0x7fff)
            % g_parameters.groups.elements[(int)entry_values[VALUE_TRACK_MARKS] >> 16].entry_count
        + (entry_values[VALUE_TRACK_MARKS] & 0xffff0000));
    mark->set_seen_by(players_seeing());
    mark->place_at(&position, &heading, 1);
    mark->mark_cell();
    if (mark)
        mark->give_up();
}

WORD Vehicle::speed_on_ground(int ground, int x, int y, int layer)
{
    const int *speeds = flags & FLAG_IN_GROUP && leader ? leader->FUN_004c5400(this)
                                                       : (const int *)&entry_values[VALUE_SPEEDS];
    int speed = speeds[ground];
    if (speed) {
        int factor;
        if (FUN_00410c30() == 2
            && ((int)(g_world_tick >> 6 & 0xff) < 70 || (int)(g_world_tick >> 6 & 0xff) > 205
                || layer))
            factor = 2;
        else
            factor = 1;
        if (player_part()->get_level()->FUN_00568420(x, y, layer)) {
            if (flies() && player_part()->get_level()->wind_strength >= 12)
                factor = (factor > 1) + 4;
            else
                factor = (factor > 1) + 2;
        } else {
            if (flies() && player_part()->get_level()->wind_strength >= 12)
                factor = (factor > 1) + 3;
        }
        speed = (speed - rank_value(0)) * factor;
    }
    return speed;
}
