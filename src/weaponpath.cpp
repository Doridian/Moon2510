// Whether the way from a weapon to what it's to hit is clear (Weapon,
// src/weapon.h): near enough, not past its turn or its barrel's, nothing
// between. src/weapon.cpp has the rest of the weapon.
#include <windows.h>
#include "weapon.h"
#include "angles.h"
#include "building.h"
#include "lists.h"
#include "weaponpath.h"

// The ground's height and the water's, by tile
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];

// How high a tile is, or the tunnels' middle under it
static __forceinline int height(int x, int y, int layer)
{
    if (layer)
        return 0x800;
    int water = g_water_height[y][x] & 0x1fff;
    return g_ground_height[y][x] >= water ? g_ground_height[y][x] : water;
}

// Where it fires from
static __forceinline void muzzle(Weapon *weapon, Position *position, BYTE *facing)
{
    weapon->unit()->next_position(position, facing);
    position->z += weapon->field_66;
    if (weapon->values()->firing_kind >= 3 && weapon->values()->firing_kind <= 5 || weapon->weapon_flags & 8)
        position->z += weapon->muzzle_height;
}

// How far something is as a kind of weapon has it: some over the ground alone
static __forceinline int far_off(Weapon *weapon, const Position *from,
                                 const Position *to)
{
    int kind = weapon->values()->firing_kind;
    if (kind == 11 || kind == 8 || kind == 17)
        return ::length_of(magnitude(to->x - from->x),
                           magnitude(to->y - from->y));
    return ::length_of(magnitude(to->x - from->x),
                       magnitude(to->y - from->y),
                       magnitude(to->z - from->z));
}

// Whether a point is too far past the end of its turn, with its unit facing so
static __forceinline int is_past_turn(Weapon *weapon, const Position *from,
                                      const Position *to, BYTE facing)
{
    if (!weapon->turns_all_round && weapon->weapon_flags & 0x20) {
        signed char off = angle_of(to->x - from->x, to->y - from->y)
                          - facing - weapon->middle_heading;
        if ((BYTE)magnitude(off) > weapon->turn_range
            && (BYTE)magnitude(off) - weapon->turn_range > weapon->values()->turn_tolerance)
            return 1;
    }
    return 0;
}

// And past those of its barrel's
static __forceinline int is_past_barrel(Weapon *weapon, const Position *from,
                                        const Position *to)
{
    if (weapon->weapon_flags & 0x40)
        switch (weapon->values()->firing_kind) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 12:
        case 13: {
            int up = slope_of(to->z - from->z,
                              ::length_of(magnitude(from->x - to->x),
                                          magnitude(from->y - to->y)));
            int low = (signed char)weapon->lowest_tilt;
            if (up < low || up > (signed char)weapon->highest_tilt)
                if ((int)weapon->values()->barrel_tolerance < (up < low ? low - up : up - low))
                    return 1;
        }
        }
    return 0;
}

// The way to a tile
BYTE Weapon::find_path_to_tile(int x, int y, int z)
{
    Position from(0, 0, 0);
    BYTE facing;
    Position to(x * 0x100 + 0x80, y * 0x100 + 0x80, z * 0x2000 + height(x, y, z));
    muzzle(this, &from, &facing);
    if (from.z >> 13 != z)
        return PATH_NONE;
    if (far_off(this, &from, &to) > weapon_range())
        return PATH_NONE;
    if (!gets_to_point(by_value(to), &from))
        return PATH_BLOCKED;
    if (!turns_all_round && weapon_flags & 0x20
        && is_past_turn(this, &from, &to, heading_if_carrier_faces(facing)))
        return PATH_PAST_TURN;
    if (is_past_barrel(this, &from, &to))
        return PATH_PAST_BARREL;
    return PATH_CLEAR;
}

// The way to an object, kept until one of them is another
BYTE Weapon::find_path(MapObject *object, Position *to, Position *aim,
                       Position *from, BYTE facing)
{
    if (object == path_target && to->x == path_end.x && to->y == path_end.y
        && to->z == path_end.z && from->x == path_start.x
        && from->y == path_start.y && from->z == path_start.z
        && facing == path_facing)
        return path_state;
    hold(path_target, (CountedObject *)object);
    path_end.copy(*to);
    path_start.copy(*from);
    path_facing = facing;
    if ((from->z ^ to->z) & 0xe000)
        return PATH_NONE;
    int distance = far_off(this, from, to);
    int kind = values()->firing_kind;
    if ((kind == 11 || kind == 8 || kind == 17) && object) {
        int whole = ::length_of(magnitude(object->position.x - from->x),
                                magnitude(object->position.y - from->y));
        if (whole <= distance)
            distance = whole;
    }
    if (distance > weapon_range()) {
        path_state = PATH_NONE;
        return PATH_NONE;
    }
    if (!gets_to_object(object, aim, from)) {
        path_state = PATH_BLOCKED;
        return PATH_BLOCKED;
    }
    if (is_past_turn(this, from, to, facing)) {
        path_state = PATH_PAST_TURN;
        return PATH_PAST_TURN;
    }
    if (is_past_barrel(this, from, to)) {
        path_state = PATH_PAST_BARREL;
        return PATH_PAST_BARREL;
    }
    path_state = PATH_CLEAR;
    return PATH_CLEAR;
}

// --- along a curve --------------------------------------------------------------

extern "C" float g_cosines[256];        // the cosines and the sines by 256ths of a turn
extern "C" float g_sines[256];

// What's at a point: 3 something, given back, 4 the ground, by src/shot.cpp
extern "C" int __stdcall what_is_at(const Position *position, CountedObject **object,
                                    CountedObject *except, int a);

// How far two points are, in the same layer
static __forceinline int between(const Position *a, const Position *b)
{
    int z = magnitude((a->z & 0x1fff) - (b->z & 0x1fff));
    int y = magnitude(a->y - b->y);
    int x = magnitude(a->x - b->x);
    return ::length_of(x, y, z);
}

// How much higher a step is, of a way so long
static __forceinline int rise(const Position *from, const Position *to)
{
    int length = between(from, to);
    if (length > 0)
        return (to->z - from->z) * 0x4000 / length;
    return 0;
}

// The height of the middle of an arc that begins `off` steeper than its chord,
// `flat` long
static __forceinline void raise_middle(Position *middle, int off, int flat)
{
    off &= 0xff;
    middle->z = (WORD)((1.0f - g_cosines[off]) / g_sines[off] * flat * 0.5f
                       + middle->z);
}

// Whether a shot that begins at an angle gets to an object, or within a tile
// of a point: 1 if straight there, 2 if only over the middle of its arc
int Weapon::shot_gets_there(const Position *from, int angle, CountedObject *object,
                            const Position *to)
{
    CountedObject *met = 0;
    Position at(0, 0, 0);
    int straight = 1;
    int curved = 1;
    Position middle(*from);
    int x = middle.x << 8;
    int y = middle.y << 8;
    int curve_z = middle.z << 8;
    int z = curve_z - (short)field_66;     // a 256th of what it's raised by, as the original has it
    int length = between(from, to);
    int way_x, way_y, way_z;
    if (length > 0) {
        way_x = (to->x - from->x) * 0x4000 / length;
        way_y = (to->y - from->y) * 0x4000 / length;
        way_z = (to->z - from->z) * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
        way_z = 0;
    }
    int i = 0;
    int count = (length + 0x100) / 64;
    middle.x += (to->x - from->x) / 2;
    middle.y += (to->y - from->y) / 2;
    middle.z += (to->z - from->z) / 2;
    int flat = ::length_of(magnitude(from->x - to->x),
                           magnitude(from->y - to->y));
    int off = angle - slope_of((to->z & 0x1fff) - (from->z & 0x1fff), flat);
    int curve_x = x;
    int curve_y = y;
    int curve_rise;
    if (off) {
        raise_middle(&middle, off, flat);
        curve_rise = rise(from, &middle);
    } else {
        curve_rise = 0;
        curved = 0;
    }
    int half = count / 2;
    while (i < count) {
        i++;
        if (i == half && curved) {
            curve_rise = rise(&middle, to);
            curve_x = middle.x << 8;
            curve_y = middle.y << 8;
            curve_z = middle.z << 8;
        }
        if (straight) {
            x += way_x;
            y += way_y;
            z += way_z;
        }
        if (curved) {
            curve_x += way_x;
            curve_y += way_y;
            curve_z += curve_rise;
        }
        if (straight) {
            at.x = x >> 8;
            at.y = y >> 8;
            at.z = z >> 8;
            if ((short)at.z < 0)
                at.z = 0;
            switch (what_is_at(&at, &met, mounted_on, 0)) {
            case 3:
                if (object ? met == object && met != mounted_on : between(&at, to) < 0x100) {
                    let_go(met);
                    return 1;
                }
                if (met != mounted_on) {
                    straight = 0;
                    if (!curved) {
                        let_go(met);
                        return 0;
                    }
                }
                break;
            case 4:
                let_go(met);
                return 0;
            }
        }
        if (curved) {
            at.x = curve_x >> 8;
            at.y = curve_y >> 8;
            at.z = curve_z >> 8;
            if ((short)at.z < 0)
                at.z = 0;
            switch (what_is_at(&at, &met, mounted_on, 0)) {
            case 3:
                if (object ? met == object && met != mounted_on : between(&at, to) < 0x100) {
                    let_go(met);
                    return 2;
                }
                if (met != mounted_on) {
                    curved = 0;
                    if (!straight) {
                        let_go(met);
                        return 0;
                    }
                }
                break;
            case 4:
                let_go(met);
                return 0;
            }
        }
    }
    let_go(met);
    return 1;
}

// And one that always goes by the arc, at its parameters' angle
int Weapon::arc_gets_there(const Position *from, CountedObject *object,
                           const Position *to)
{
    CountedObject *met = 0;
    Position at(0, 0, 0);
    Position middle(*from);
    int x = middle.x << 8;
    int y = middle.y << 8;
    int z = middle.z << 8;
    int length = between(from, to);
    int way_x, way_y;
    if (length > 0) {
        way_x = (to->x - from->x) * 0x4000 / length;
        way_y = (to->y - from->y) * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
    }
    int i = 0;
    int count = (length + 0x100) / 64;
    middle.x += (to->x - from->x) / 2;
    middle.y += (to->y - from->y) / 2;
    middle.z += (to->z - from->z) / 2;
    int flat = ::length_of(magnitude(from->x - to->x),
                           magnitude(from->y - to->y));
    int off = values()->open_barrel_angle
              - slope_of((to->z & 0x1fff) - (from->z & 0x1fff), flat);
    int way_z = 0;
    if (off) {
        raise_middle(&middle, off, flat);
        way_z = rise(from, &middle);
    }
    int half = count / 2;
    while (i < count) {
        i++;
        if (i == half) {
            way_z = rise(&middle, to);
            x = middle.x << 8;
            y = middle.y << 8;
            z = middle.z << 8;
        }
        x += way_x;
        y += way_y;
        z += way_z;
        at.x = x >> 8;
        at.y = y >> 8;
        at.z = z >> 8;
        if ((short)at.z < 0)
            at.z = 0;
        switch (what_is_at(&at, &met, mounted_on, 0)) {
        case 3:
            if (object ? met == object && met != mounted_on : between(&at, to) < 0x100) {
                let_go(met);
                return 1;
            }
            if (met != mounted_on) {
                let_go(met);
                return 0;
            }
            break;
        case 4:
            let_go(met);
            return 0;
        }
    }
    let_go(met);
    return 1;
}
