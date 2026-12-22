// The vehicle of the kind 0x4c00101 (src/vehicle731b44.h): how it's made and
// let go of, the building and the tile it's given, and what the script
// natives ask of them.
#include <windows.h>
#include "vehicle731b44.h"
#include "lists.h"

#pragma inline_depth(255)

// The null reference, in .rdata
extern "C" Class_0073d150 *const DAT_00731b40;

// The next tile for a player's part from one, by layer, into out
extern "C" int __stdcall FUN_0049a820(Class_00733b90 *part, int x, int y, int layer,
                                      Type_004127b0 *out);

// The tile 0x49b8b0 finds
extern "C" Type_004127b0 DAT_0076cbc4;

// An effect of its ended
static __forceinline void end_effect(Class_007367d0 *&slot)
{
    if (slot)
        slot->FUN_005461a0();
    clear(slot, DAT_00731b40);
}

// Told to the building it's at that it leaves; how, by its kind of vehicle
static __forceinline int stays(Class_00731b44 *vehicle)
{
    DWORD kind = vehicle->field_10[38] & 0x38;
    return kind == 0x18 || kind == 0x20 || kind == 0x28;
}

static __forceinline void leave(Class_00731b44 *vehicle)
{
    if (vehicle->field_1ac) {
        if (vehicle->field_1a8)
            vehicle->field_1a8->FUN_004239f0(stays(vehicle) ? 2 : 1);
        vehicle->field_1ac = 0;
    }
}

Class_00731b44 *Class_00731b44::FUN_00498c60()
{
    FUN_004a59b0();
    field_1a8 = 0;
    field_1b0.clear();
    for (int i = 0; i < 2; i++)
        field_1bc[i] = 0;
    field_1c4.clear();
    field_198 = 0;
    field_1b6 = 0;
    field_1b8 = 0;
    field_1ac = 0;
    set_vftable(this, &vftable);
    field_ca |= 0x20;
    field_1a4 = 1;
    field_1c4.field_4 = 2;
    return this;
}

Class_00731b44 *Class_00731b44::FUN_00498cf0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(field_1bc, 2);
    let_go(field_1a8);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00731b44::FUN_00498d90(int entry)
{
    if (!FUN_004a5ca0(entry))
        return 0;
    int room = field_10[0xd0 / 4];
    int frames = field_14->field_14 >> 8 & 0xff;
    if (!frames)
        frames = 1;
    if (room < frames)
        field_3c[2] = room;
    return 1;
}

void Class_00731b44::FUN_00498de0(int a)
{
    leave(this);
    FUN_004a6000(a);
}

void Class_00731b44::FUN_00499260(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[6] = 4;
    cursors[0x20] = 7;
    cursors[0x21] = 7;
    cursors[0x26] = 7;
    cursors[0x27] = 7;
}

void Class_00731b44::FUN_004992a0(Class_00733b90 *part, int b)
{
    Class_00733b90 *own = FUN_00477690();
    volatile int common;                // kept, but not read again
    if (!part || (common = part->field_8->field_30 & own->field_24) == 0) {
        FUN_0049a2a0(1);
        clear(field_1a8, DAT_00731b40);
    }
    FUN_004a7e20(part, b);
}

void Class_00731b44::FUN_00499330()
{
    FUN_004a7db0();
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
}

void Class_00731b44::FUN_004993d0()
{
    Class_0072b6fc::FUN_00411e70();
    if (field_f8 == 0x10)
        FUN_0049ad00();
}

void Class_00731b44::FUN_00499c70()
{
    switch (field_100.field_0) {
    case 0xe:
    case 0xf:
        if (field_f8 == 0 || (field_f8 > 0xc && field_f8 <= 0x18))
            FUN_00499cc0();
        else
            FUN_004a8980();
        break;
    default:
        if (field_f8 >= 0xd && field_f8 <= 0x18)
            FUN_0049a2a0(0);
        else
            FUN_004a8980();
    }
}

void Class_00731b44::FUN_0049a4e0()
{
    FUN_004a8f40();
    FUN_0049a2a0(1);
    clear(field_1a8, DAT_00731b40);
}

void Class_00731b44::FUN_0049af70()
{
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
}

int Class_00731b44::FUN_0049b0a0()
{
    return field_1c4.field_4 != 2;
}

void Class_00731b44::FUN_0049b0b0(Type_004127b0 *tile)
{
    tile->copy(field_1c4);
}

int Class_00731b44::FUN_0049b0e0()
{
    return field_1a8 != 0;
}

void Class_00731b44::FUN_0049b0f0(Type_004127b0 *tile)
{
    tile->field_0 = field_1b0.tile_x();
    tile->field_2 = field_1b0.tile_y();
    tile->field_4 = field_1b0.layer();
}

// --- what the natives ask, by the slots ------------------------------------------

void Class_00731b44::FUN_0049b480()
{
    FUN_00535e10(0xe);
}

void Class_00731b44::FUN_0049b4b0()
{
    FUN_00535e10(0xf);
}

int Class_00731b44::FUN_0049b4e0()
{
    if (field_f8 == 0xd || field_f8 == 0xf || field_f8 == 0x10 || field_f8 == 0x11)
        return 1;
    return 0;
}

int Class_00731b44::FUN_0049b530()
{
    if (field_f8 == 0x12 || field_f8 == 0x13 || field_f8 == 0x14 || field_f8 == 0x15
        || field_f8 == 0x16 || field_f8 == 0x17 || field_f8 == 0x18)
        return 1;
    return 0;
}

int Class_00731b44::FUN_0049b590(Class_0072c744 *building)
{
    if (building)
        return FUN_0049a530(building);
    leave(this);
    clear(field_1a8, DAT_00731b40);
    return 0;
}

Class_0072c744 *Class_00731b44::FUN_0049b660()
{
    if (field_1a8) {
        if (!(field_1a8->field_4 & 2)) {
            clear(field_1a8, DAT_00731b40);
            return 0;
        }
        return field_1a8;
    }
    return 0;
}

void Class_00731b44::FUN_0049b6f0(int x, int y, int layer)
{
    if (FUN_00414dc0(x, y, layer)) {
        field_1c4.field_0 = x;
        field_1c4.field_2 = y;
        field_1c4.field_4 = layer;
    }
}

void Class_00731b44::FUN_0049b750()
{
    field_1c4.field_4 = 2;
}

int Class_00731b44::FUN_0049b780()
{
    return field_1a8 ? field_1b0.tile_x() : 0;
}

int Class_00731b44::FUN_0049b7c0()
{
    return field_1a8 ? field_1b0.tile_y() : 0;
}

int Class_00731b44::FUN_0049b800()
{
    return field_1a8 ? field_1b0.layer() : 0;
}

int Class_00731b44::FUN_0049b840()
{
    return field_198 >= field_10[0xc4 / 4];
}

int Class_00731b44::FUN_0049b880()
{
    return field_198 > 0;
}

int Class_00731b44::FUN_0049b8b0()
{
    if (FUN_0049a820(FUN_00477690(), field_28.tile_x(), field_28.tile_y(), field_28.layer(),
                     &DAT_0076cbc4))
        return 1;
    DAT_0076cbc4.field_0 = field_28.tile_x();
    DAT_0076cbc4.field_2 = field_28.tile_y();
    DAT_0076cbc4.field_4 = field_28.layer();
    return 0;
}

int Class_00731b44::FUN_0049b940()
{
    return DAT_0076cbc4.field_0;
}

int Class_00731b44::FUN_0049b970()
{
    return DAT_0076cbc4.field_2;
}

int Class_00731b44::FUN_0049b9a0()
{
    return DAT_0076cbc4.field_4;
}

Class_0072c744 *Class_00731b44::FUN_0049b9d0()
{
    Class_0072c744 *building = FUN_00412f80(10);
    if (building && building->field_10[0xf4 / 4] & 0x20)
        return building;
    return 0;
}

Class_0072c744 *Class_00731b44::FUN_0049ba10()
{
    Class_0072c744 *building = FUN_00412f80(11);
    if (building && building->field_10[0xf4 / 4] & 0x20)
        return building;
    return 0;
}
