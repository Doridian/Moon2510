// Whether the way from a weapon to what it's to hit is clear (Class_0072d8d4,
// src/weapon.h): near enough, not past its turn or its barrel's, nothing
// between. src/weapon.cpp has the rest of the weapon.
#include <windows.h>
#include "weapon.h"
#include "angles.h"
#include "building.h"
#include "lists.h"

// The ground's height and the water's, by tile
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" WORD DAT_008180a0[256][256];

// How high a tile is, or the tunnels' middle under it
static __forceinline int height(int x, int y, int layer)
{
    if (layer)
        return 0x800;
    int water = DAT_008180a0[y][x] & 0x1fff;
    return DAT_0099c8b8[y][x] >= water ? DAT_0099c8b8[y][x] : water;
}

// Where it fires from
static __forceinline void muzzle(Class_0072d8d4 *weapon, Type_004127b0 *position, BYTE *facing)
{
    weapon->unit()->FUN_004152c0(position, facing);
    position->field_4 += weapon->field_66;
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5 || weapon->field_72 & 8)
        position->field_4 += weapon->field_ec;
}

// How far something is as a kind of weapon has it: some over the ground alone
static __forceinline int far_off(Class_0072d8d4 *weapon, const Type_004127b0 *from,
                                 const Type_004127b0 *to)
{
    int kind = weapon->values()->field_68;
    if (kind == 11 || kind == 8 || kind == 17)
        return ::length_of(magnitude(to->field_0 - from->field_0),
                           magnitude(to->field_2 - from->field_2));
    return ::length_of(magnitude(to->field_0 - from->field_0),
                       magnitude(to->field_2 - from->field_2),
                       magnitude(to->field_4 - from->field_4));
}

// Whether a point is too far past the end of its turn, with its unit facing so
static __forceinline int is_past_turn(Class_0072d8d4 *weapon, const Type_004127b0 *from,
                                      const Type_004127b0 *to, BYTE facing)
{
    if (!weapon->field_5c && weapon->field_72 & 0x20) {
        signed char off = angle_of(to->field_0 - from->field_0, to->field_2 - from->field_2)
                          - facing - weapon->field_56;
        if ((BYTE)magnitude(off) > weapon->field_58
            && (BYTE)magnitude(off) - weapon->field_58 > weapon->values()->field_4c)
            return 1;
    }
    return 0;
}

// And past those of its barrel's
static __forceinline int is_past_barrel(Class_0072d8d4 *weapon, const Type_004127b0 *from,
                                        const Type_004127b0 *to)
{
    if (weapon->field_72 & 0x40)
        switch (weapon->values()->field_68) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 12:
        case 13: {
            int up = slope_of(to->field_4 - from->field_4,
                              ::length_of(magnitude(from->field_0 - to->field_0),
                                          magnitude(from->field_2 - to->field_2)));
            int low = (signed char)weapon->field_61;
            if (up < low || up > (signed char)weapon->field_60)
                if ((int)weapon->values()->field_50 < (up < low ? low - up : up - low))
                    return 1;
        }
        }
    return 0;
}

// The way to a tile
BYTE Class_0072d8d4::FUN_00452c80(int x, int y, int z)
{
    Type_004127b0 from(0, 0, 0);
    BYTE facing;
    Type_004127b0 to(x * 0x100 + 0x80, y * 0x100 + 0x80, z * 0x2000 + height(x, y, z));
    muzzle(this, &from, &facing);
    if (from.field_4 >> 13 != z)
        return 0;
    if (far_off(this, &from, &to) > FUN_004554c0())
        return 0;
    if (!FUN_00453ce0(by_value(to), &from))
        return 3;
    if (!field_5c && field_72 & 0x20 && is_past_turn(this, &from, &to, FUN_0045e680(facing)))
        return 1;
    if (is_past_barrel(this, &from, &to))
        return 2;
    return PATH_CLEAR;
}

// The way to an object, kept until one of them is another
BYTE Class_0072d8d4::FUN_00453620(Class_00730aec *object, Type_004127b0 *to, Type_004127b0 *aim,
                                  Type_004127b0 *from, BYTE facing)
{
    if (object == field_f0 && to->field_0 == field_f4.field_0 && to->field_2 == field_f4.field_2
        && to->field_4 == field_f4.field_4 && from->field_0 == field_fa.field_0
        && from->field_2 == field_fa.field_2 && from->field_4 == field_fa.field_4
        && facing == field_100)
        return field_101;
    hold(field_f0, (Class_0073d150 *)object);
    field_f4.copy(*to);
    field_fa.copy(*from);
    field_100 = facing;
    if ((from->field_4 ^ to->field_4) & 0xe000)
        return 0;
    int distance = far_off(this, from, to);
    int kind = values()->field_68;
    if ((kind == 11 || kind == 8 || kind == 17) && object) {
        int whole = ::length_of(magnitude(object->field_24.field_0 - from->field_0),
                                magnitude(object->field_24.field_2 - from->field_2));
        if (whole <= distance)
            distance = whole;
    }
    if (distance > FUN_004554c0()) {
        field_101 = 0;
        return 0;
    }
    if (!FUN_00453bf0(object, aim, from)) {
        field_101 = 3;
        return 3;
    }
    if (is_past_turn(this, from, to, facing)) {
        field_101 = 1;
        return 1;
    }
    if (is_past_barrel(this, from, to)) {
        field_101 = 2;
        return 2;
    }
    field_101 = PATH_CLEAR;
    return PATH_CLEAR;
}

// --- along a curve --------------------------------------------------------------

extern "C" float DAT_00a69900[256];     // the cosines and the sines by 256ths of a turn
extern "C" float DAT_00a69d00[256];

// What's at a point: 3 something, given back, 4 the ground, by src/shot.cpp
extern "C" int __stdcall FUN_004a3020(const Type_004127b0 *position, Class_0073d150 **object,
                                      Class_0073d150 *except, int a);

// How far two points are, in the same layer
static __forceinline int between(const Type_004127b0 *a, const Type_004127b0 *b)
{
    int z = magnitude((a->field_4 & 0x1fff) - (b->field_4 & 0x1fff));
    int y = magnitude(a->field_2 - b->field_2);
    int x = magnitude(a->field_0 - b->field_0);
    return ::length_of(x, y, z);
}

// How much higher a step is, of a way so long
static __forceinline int rise(const Type_004127b0 *from, const Type_004127b0 *to)
{
    int length = between(from, to);
    if (length > 0)
        return (to->field_4 - from->field_4) * 0x4000 / length;
    return 0;
}

// The height of the middle of an arc that begins `off` steeper than its chord,
// `flat` long
static __forceinline void raise_middle(Type_004127b0 *middle, int off, int flat)
{
    off &= 0xff;
    middle->field_4 = (WORD)((1.0f - DAT_00a69900[off]) / DAT_00a69d00[off] * flat * 0.5f
                             + middle->field_4);
}

// Whether a shot that begins at an angle gets to an object, or within a tile
// of a point: 1 if straight there, 2 if only over the middle of its arc
int Class_0072d8d4::FUN_00453fc0(const Type_004127b0 *from, int angle, Class_0073d150 *object,
                                 const Type_004127b0 *to)
{
    Class_0073d150 *met = 0;
    Type_004127b0 at(0, 0, 0);
    int straight = 1;
    int curved = 1;
    Type_004127b0 middle(*from);
    int x = middle.field_0 << 8;
    int y = middle.field_2 << 8;
    int curve_z = middle.field_4 << 8;
    int z = curve_z - (short)field_66;     // a 256th of what it's raised by, as the original has it
    int length = between(from, to);
    int way_x, way_y, way_z;
    if (length > 0) {
        way_x = (to->field_0 - from->field_0) * 0x4000 / length;
        way_y = (to->field_2 - from->field_2) * 0x4000 / length;
        way_z = (to->field_4 - from->field_4) * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
        way_z = 0;
    }
    int i = 0;
    int count = (length + 0x100) / 64;
    middle.field_0 += (to->field_0 - from->field_0) / 2;
    middle.field_2 += (to->field_2 - from->field_2) / 2;
    middle.field_4 += (to->field_4 - from->field_4) / 2;
    int flat = ::length_of(magnitude(from->field_0 - to->field_0),
                           magnitude(from->field_2 - to->field_2));
    int off = angle - slope_of((to->field_4 & 0x1fff) - (from->field_4 & 0x1fff), flat);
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
            curve_x = middle.field_0 << 8;
            curve_y = middle.field_2 << 8;
            curve_z = middle.field_4 << 8;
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
            at.field_0 = x >> 8;
            at.field_2 = y >> 8;
            at.field_4 = z >> 8;
            if ((short)at.field_4 < 0)
                at.field_4 = 0;
            switch (FUN_004a3020(&at, &met, field_50, 0)) {
            case 3:
                if (object ? met == object && met != field_50 : between(&at, to) < 0x100) {
                    let_go(met);
                    return 1;
                }
                if (met != field_50) {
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
            at.field_0 = curve_x >> 8;
            at.field_2 = curve_y >> 8;
            at.field_4 = curve_z >> 8;
            if ((short)at.field_4 < 0)
                at.field_4 = 0;
            switch (FUN_004a3020(&at, &met, field_50, 0)) {
            case 3:
                if (object ? met == object && met != field_50 : between(&at, to) < 0x100) {
                    let_go(met);
                    return 2;
                }
                if (met != field_50) {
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
int Class_0072d8d4::FUN_00454af0(const Type_004127b0 *from, Class_0073d150 *object,
                                 const Type_004127b0 *to)
{
    Class_0073d150 *met = 0;
    Type_004127b0 at(0, 0, 0);
    Type_004127b0 middle(*from);
    int x = middle.field_0 << 8;
    int y = middle.field_2 << 8;
    int z = middle.field_4 << 8;
    int length = between(from, to);
    int way_x, way_y;
    if (length > 0) {
        way_x = (to->field_0 - from->field_0) * 0x4000 / length;
        way_y = (to->field_2 - from->field_2) * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
    }
    int i = 0;
    int count = (length + 0x100) / 64;
    middle.field_0 += (to->field_0 - from->field_0) / 2;
    middle.field_2 += (to->field_2 - from->field_2) / 2;
    middle.field_4 += (to->field_4 - from->field_4) / 2;
    int flat = ::length_of(magnitude(from->field_0 - to->field_0),
                           magnitude(from->field_2 - to->field_2));
    int off = values()->field_58
              - slope_of((to->field_4 & 0x1fff) - (from->field_4 & 0x1fff), flat);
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
            x = middle.field_0 << 8;
            y = middle.field_2 << 8;
            z = middle.field_4 << 8;
        }
        x += way_x;
        y += way_y;
        z += way_z;
        at.field_0 = x >> 8;
        at.field_2 = y >> 8;
        at.field_4 = z >> 8;
        if ((short)at.field_4 < 0)
            at.field_4 = 0;
        switch (FUN_004a3020(&at, &met, field_50, 0)) {
        case 3:
            if (object ? met == object && met != field_50 : between(&at, to) < 0x100) {
                let_go(met);
                return 1;
            }
            if (met != field_50) {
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
