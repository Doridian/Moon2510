// The vehicle of the kind 0x4c00101 (src/vehicle731b44.h): how it's made and
// let go of, the building and the tile it's given, and what the script
// natives ask of them.
#include <windows.h>
#include <stdlib.h>
#include "vehicle731b44.h"
#include "command.h"
#include "interface.h"
#include "levels.h"
#include "lists.h"
#include "mesh.h"
#include "objects.h"
#include "player.h"
#include "script.h"
#include "serial.h"

#pragma inline_depth(255)

// The null reference, in .rdata
static Class_0073d150 *const DAT_00731b40 = 0;

extern "C" int DAT_0074119c;            // how much of a tile's resources a load takes

// A tile changed, for the map view (0x56a730: what's changed, by number)
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The next tile with resources for a player's part from one, into out
extern "C" int __stdcall FUN_0049a820(Class_00733b90 *part, int x, int y, int layer,
                                      Type_004127b0 *out);

// Whether there are no resources within 2 tiles of one
extern "C" int __stdcall FUN_0049b010(int x, int y);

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
    DWORD kind = vehicle->field_10[38] >> 3 & 7;
    return kind == 3 || kind == 4 || kind == 5;
}

static __forceinline void leave(Class_00731b44 *vehicle)
{
    if (vehicle->field_1ac) {
        if (vehicle->field_1a8)
            vehicle->field_1a8->FUN_004239f0(stays(vehicle) ? 2 : 1);
        vehicle->field_1ac = 0;
    }
}

// The same, where there's a building
static __forceinline void leave_building(Class_00731b44 *vehicle)
{
    if (vehicle->field_1ac && vehicle->field_1a8) {
        vehicle->field_1a8->FUN_004239f0(vehicle->flies() ? 2 : 1);
        vehicle->field_1ac = 0;
    }
}

// Whether two positions are on the same tile
static __forceinline int same_tile(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return a.tile_x() == b.tile_x() && a.tile_y() == b.tile_y() && a.layer() == b.layer();
}

// A slot set to share an object, the old one let go of after
template <class T>
static __forceinline void share_object(T *&slot, T *object)
{
    T *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// Whether a part's player is one of another's friends
static __forceinline int is_friend_of(Class_00733b90 *own, Class_00733b90 *part)
{
    return own->is_friend(part);
}

// Its building, while it's live
static __forceinline int has_building(Class_00731b44 *vehicle)
{
    return vehicle->field_1a8 && vehicle->field_1a8->field_4 & 2;
}

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(Class_00731b44 *unit, int frame)
{
    if (frame < unit->field_14->frames(2))
        unit->field_34[2] = (BYTE)frame;
}

// The resources of a tile
static __forceinline BYTE resources(const Type_004127b0 &position)
{
    return DAT_009bc8b8[position.tile_y()][position.tile_x()];
}

extern "C" void FUN_00498c40()
{
    DAT_0076cbc4.clear();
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
    field_c2 |= 0x20;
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
    int frames = ((const BYTE *)&field_14->field_14)[1];
    if (!frames)
        frames = 1;
    if (room < frames)
        field_34[2] = room;
    return 1;
}

void Class_00731b44::FUN_00498de0(int a)
{
    leave(this);
    FUN_004a6000(a);
}

void Class_00731b44::FUN_00498e50()
{
    clear(field_1a8, DAT_00731b40);
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
    FUN_004a6ef0();
}

void Class_00731b44::FUN_00498f30(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    if (field_1a8 && field_1a8->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_1a8, DAT_00731b40);
}

int Class_00731b44::FUN_00498fa0(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_value(stream, field_198);
    read_value(stream, field_19c);
    read_value(stream, field_1a0);
    read_value(stream, field_1a4);
    let_go(field_1a8);
    field_1a8 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_1a8);
    read_value(stream, field_1ac);
    read_position(stream, field_1b0);
    read_value(stream, field_1b6);
    read_value(stream, field_1b8);
    for (int i = 0; i < 2; i++) {
        let_go(field_1bc[i]);
        field_1bc[i] = 0;
        stream->FUN_006ef240((Class_0073d150 **)&field_1bc[i]);
    }
    read_position(stream, field_1c4);
    return 1;
}

int Class_00731b44::FUN_00499120(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    write_value(stream, field_198);
    write_value(stream, field_19c);
    write_value(stream, field_1a0);
    write_value(stream, field_1a4);
    stream->FUN_006ef0b0(field_1a8);
    write_value(stream, field_1ac);
    write_position(stream, field_1b0);
    write_value(stream, field_1b6);
    write_value(stream, field_1b8);
    for (int i = 0; i < 2; i++)
        stream->FUN_006ef0b0(field_1bc[i]);
    write_position(stream, field_1c4);
    return 1;
}

void Class_00731b44::FUN_00499260(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[6] = 4;
    cursors[0x2c] = 7;
    cursors[0x2d] = 7;
    cursors[0x32] = 7;
    cursors[0x33] = 7;
}

void Class_00731b44::FUN_004992a0(Class_00733b90 *part, int b)
{
    Class_00733b90 *own = FUN_00477690();
    volatile int common;                // kept, but not read again
    if (!part || (common = part->field_8->field_30 & own->field_20) == 0) {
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

// A load of a tile's resources gone, off the level's too, and the map view told
static __forceinline void take_load(int x, int y)
{
    BYTE &cell = DAT_009bc8b8[y][x];
    int taken = DAT_0074119c;
    if (cell < taken)
        taken = cell;
    cell -= taken;
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(4, x, y, 0);
    DAT_00767abc->field_48.field_18 -= taken;
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(4, x, y, 0);
}

// A tick of its action: down to the ground (0xd), loading (0xf to 0x11), to
// its building (0x12 to 0x15), at it (0x16) and unloading (0x17). 0xe, 0x14
// and 0x18: given up on the way.
int Class_00731b44::FUN_004993f0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case 0xd:
    case 0xe:
        if (!FUN_004a90d0()) {
            FUN_00536610(0);
            if (field_f8 == 0xd) {
                field_1a4 = 1;
                field_1a0 = field_10[0xd4 / 4] - field_34[2];
                FUN_00477830(0x20);
                FUN_00535bb0(0xf);
                return 1;
            }
            leave_building(this);
            FUN_00536610(1);
            if (field_1c & 0x20)
                FUN_00477880(0x20);
            FUN_00535bb0(0);
        }
        return 1;
    case 0xf:
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, field_34[2] + 1);
            return 1;
        }
        field_19c = field_10[0xc8 / 4];
        show_frame(this, field_10[0xd8 / 4]);
        FUN_0049ad00();
        field_1a4 = 1;
        field_1a0 = field_10[0xdc / 4] - field_34[2];
        FUN_00535bb0(0x10);
        return 1;
    case 0x10:
        if (field_19c > 0)
            --field_19c;
        else if (field_19c == 0) {
            field_19c = -1;
            int y = tile_y();
            int x = tile_x();
            if (DAT_009bc8b8[y][x] > 0) {
                ++field_198;
                take_load(x, y);
            }
            if (FUN_0049b010(field_24.tile_x(), field_24.tile_y()))
                FUN_004107d0(0x16, &field_24, 0);
            if (field_198 < field_10[0xc4 / 4] && DAT_009bc8b8[tile_y()][tile_x()] > 0)
                field_19c = field_10[0xc8 / 4];
        }
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, field_34[2] + 1);
            return 1;
        }
        if (field_19c == -1) {
            show_frame(this, field_10[0xe0 / 4]);
            FUN_0049af70();
            lift();
            FUN_00535bb0(0x11);
            return 1;
        }
        show_frame(this, field_10[0xd8 / 4]);
        FUN_0049ad00();
        field_1a4 = 1;
        field_1a0 = field_10[0xdc / 4] - field_34[2];
        FUN_00535bb0(0x10);
        return 1;
    case 0x11:
    case 0x12:
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, field_1a4 + field_34[2]);
            return 1;
        }
        FUN_00477880(0x20);
        show_frame(this, field_10[0xd0 / 4]);
        if (field_f8 != 0x11 && field_1a8) {
            FUN_004a8fc0(field_1b6, field_1b8);
            FUN_00535bb0(0x13);
            return 1;
        }
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 0x13:
    case 0x14:
        if (!FUN_004a90d0()) {
            if (flies())
                FUN_004a9150();
            FUN_00536610(0);
            if (field_f8 == 0x13) {
                FUN_00535bb0(0x15);
                return 1;
            }
            leave_building(this);
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    case 0x15:
        if (has_building(this)) {
            if (!field_1a8->FUN_004239b0(flies() ? 2 : 1)) {
                FUN_00535bb0(0x15);
                return 1;
            }
            field_1a8->FUN_004239c0(flies() ? 2 : 1);
            field_1ac = 1;
            FUN_00535bb0(0x16);
            return 1;
        }
        clear(field_1a8, DAT_00731b40);
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 0x16:
        if (has_building(this)) {
            if (field_1a8->FUN_00423a00(flies() ? 2 : 1)) {
                field_19c = field_198 * 60;
                FUN_00535bb0(0x17);
                return 1;
            }
            FUN_00535bb0(0x16);
            return 1;
        }
        field_1ac = 0;
        clear(field_1a8, DAT_00731b40);
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 0x17:
        if (has_building(this)) {
            if (field_19c > 0) {
                --field_19c;
                return 1;
            }
            field_1a8->FUN_00423850(field_198);
            field_198 = 0;
            field_1a8->FUN_004239f0(flies() ? 2 : 1);
            field_1ac = 0;
            FUN_00536610(1);
            FUN_00535bb0(0);
            return 1;
        }
        field_1ac = 0;
        clear(field_1a8, DAT_00731b40);
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 0x18:
        leave_building(this);
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    default:
        return 0;
    }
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

// Whether its third animation is under way: it lifts what it loads with
// before anything else
static __forceinline int is_down_to_load(Class_00731b44 *vehicle)
{
    return vehicle->field_f8 == 0xf || vehicle->field_f8 == 0x10 || vehicle->field_f8 == 0x11
        || vehicle->field_f8 == 0x12;
}

void Class_00731b44::FUN_00499cc0()
{
    Type_00535210 action;
    start(action.field_10.field_0, 0);
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_00731b40);
    switch (action.field_0) {
    case 0xe:
        leave_building(this);
        if (layer() == 0 && resources(field_24) > 0
            && (!flies() || is_down() || !(DAT_008dc8a0[tile_y()][tile_x()] & 0x7000))
            && field_198 < field_10[0xc4 / 4]) {
            if (flies()) {
                FUN_004b2800(-1, -1, 1, 0xff, 0xff, -1);
                FUN_00535bf0(0xd);
            } else {
                field_1a4 = 1;
                field_1a0 = field_10[0xd4 / 4] - field_34[2];
                FUN_00477830(0x20);
                FUN_00536610(0);
                FUN_00535bf0(0xf);
            }
        } else if (!is_down_to_load(this)) {
            FUN_00536610(1);
            FUN_00535bf0(0);
        } else {
            FUN_0049af70();
            lift();
            FUN_00536610(0);
            FUN_00535bf0(0x11);
        }
        break;
    case 0xf:
        leave_building(this);
        if (!has_building(this))
            clear(field_1a8, DAT_00731b40);
        if (field_1a8 && same_tile(field_1b0, field_24) && field_198 > 0) {
            if (!is_down_to_load(this)) {
                if (!flies())
                    FUN_00536610(0);
                FUN_004a8fc0(field_1b6, field_1b8);
                FUN_00535bf0(0x13);
            } else {
                FUN_00536610(0);
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                FUN_00535bf0(0x12);
            }
        } else if (!is_down_to_load(this)) {
            FUN_00536610(1);
            FUN_00535bf0(0);
        } else {
            end_effect(field_1bc[0]);
            end_effect(field_1bc[1]);
            lift();
            FUN_00536610(0);
            FUN_00535bf0(0x11);
        }
        break;
    }
    let_go(action.field_10.field_0);
}

void Class_00731b44::FUN_0049a2a0(int)
{
    leave_building(this);
    switch (field_f8) {
    case 0xd:
    case 0xe:
        FUN_00535bf0(0xe);
        break;
    case 0xf:
    case 0x10:
        end_effect(field_1bc[0]);
        end_effect(field_1bc[1]);
        lift();
        // on to 0x12
    case 0x12:
        FUN_00535bf0(0x11);
        break;
    case 0x13:
    case 0x14:
        FUN_00535bf0(0x14);
        break;
    case 0x15:
    case 0x16:
    case 0x17:
        FUN_00535bf0(0x18);
        break;
    }
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
}

void Class_00731b44::FUN_0049a4e0()
{
    FUN_004a8f40();
    FUN_0049a2a0(1);
    clear(field_1a8, DAT_00731b40);
}

int Class_00731b44::FUN_0049a530(Class_0072c744 *building)
{
    if (building != field_1a8) {
        if ((building->FUN_00404110() & 0x10101) == 0x10101 && building->field_10[0xf4 / 4] & 0x20
            && (building->field_fc == 10 || building->field_fc == 31 || building->field_fc == 11
                || building->field_fc == 32)
            && is_friend_of(FUN_00477690(), building->FUN_00477690())) {
            Class_0072c744 *old;
            start(old, field_1a8);
            share_object(field_1a8, building);
            if (field_1ac && old && old->field_4 & 2)
                old->FUN_004239f0(flies() ? 2 : 1);
            field_1ac = 0;
            int direction;
            field_1a8->FUN_0042e850(&field_1b0, &direction, flies() ? 2 : 0);
            field_1b6 = (BYTE)direction - (BYTE)field_10[0xcc / 4] & 0xe0;
            field_1b8 = field_1b0.field_4;
            if (field_f8 == 0x13)
                FUN_00535bf0(0x14);
            else if (field_f8 == 0x15 || field_f8 == 0x16 || field_f8 == 0x17
                     || field_f8 == 0x18) {
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                FUN_00535bf0(0x18);
            }
            release(old);
        } else {
            return 0;
        }
    }
    return 1;
}

// --- where there are resources -----------------------------------------------------

// Whether a vehicle can load at a tile: some, ground to stand on, nothing there
static __forceinline int can_load(int x, int y)
{
    return DAT_009bc8b8[y][x] > 0 && (WORD)DAT_0073a890 & 1 << (DAT_008dc8a0[y][x] & 15)
        && !(DAT_008dc8a0[y][x] & 0x7000);
}

extern "C" int __stdcall FUN_0049aa20(Class_00733b90 *part, int cell_x, int cell_y, int way,
                                      Type_004127b0 *out);

// Ring by ring of the grid's cells around the tile, to the level's edges
extern "C" int __stdcall FUN_0049a820(Class_00733b90 *part, int x, int y, int layer,
                                      Type_004127b0 *out)
{
    RECT edges = part->FUN_004c82b0()->field_8;
    int first_x = edges.left >> 2;
    int last_x = (edges.right - 1) >> 2;
    int first_y = edges.top >> 2;
    int last_y = (edges.bottom - 1) >> 2;
    if (DAT_009bc8b8[y][x] > 0) {
        out->field_0 = x;
        out->field_2 = y;
        out->field_4 = 0;
        return 1;
    }
    int right = x >> 2;
    int left = right;
    int bottom = y >> 2;
    int top = bottom;
    int bottom_done = 0;
    int top_done = 0;
    int right_done = 0;
    int left_done = 0;
    int i;
    while (left > first_x || right < last_x || top > first_y || bottom < last_y) {
        if (!left_done)
            for (i = top; i <= bottom; i++)
                if (FUN_0049aa20(part, left, i, 1, out))
                    return 1;
        if (left != right) {
            if (!right_done)
                for (i = top; i <= bottom; i++)
                    if (FUN_0049aa20(part, right, i, 0, out))
                        return 1;
            if (!top_done)
                for (i = left + 1; i <= right - 1; i++)
                    if (FUN_0049aa20(part, i, top, 3, out))
                        return 1;
            if (!bottom_done)
                for (i = left + 1; i <= right - 1; i++)
                    if (FUN_0049aa20(part, i, bottom, 2, out))
                        return 1;
        }
        if (left > first_x)
            left--;
        else
            left_done = 1;
        if (right < last_x)
            right++;
        else
            right_done = 1;
        if (top > first_y)
            top--;
        else
            top_done = 1;
        if (bottom < last_y)
            bottom++;
        else
            bottom_done = 1;
    }
    return 0;
}

// A tile to load at in a cell its player's bits aren't in: row by row from the
// left (0) or the right (1), or column by column from the top (2) or the bottom (3)
extern "C" int __stdcall FUN_0049aa20(Class_00733b90 *part, int cell_x, int cell_y, int way,
                                      Type_004127b0 *out)
{
    if (part->field_8->field_30 & DAT_00767f70[0][cell_y][cell_x])
        return 0;
    int left = cell_x * 4;
    int top = cell_y * 4;
    int right = left + 3;
    int bottom = top + 3;
    int x, y;
    switch (way) {
    case 0:
        for (y = top; y <= bottom; y++)
            for (x = left; x <= right; x++)
                if (can_load(x, y)) {
                    out->field_0 = x;
                    out->field_2 = y;
                    out->field_4 = 0;
                    return 1;
                }
        return 0;
    case 1:
        for (y = top; y <= bottom; y++)
            for (x = right; x >= left; x--)
                if (can_load(x, y)) {
                    out->field_0 = x;
                    out->field_2 = y;
                    out->field_4 = 0;
                    return 1;
                }
        break;
    case 2:
        for (x = left; x <= right; x++)
            for (y = top; y <= bottom; y++)
                if (can_load(x, y)) {
                    out->field_0 = x;
                    out->field_2 = y;
                    out->field_4 = 0;
                    return 1;
                }
        break;
    case 3:
        for (x = left; x <= right; x++)
            for (y = bottom; y >= top; y--)
                if (can_load(x, y)) {
                    out->field_0 = x;
                    out->field_2 = y;
                    out->field_4 = 0;
                    return 1;
                }
        break;
    }
    return 0;
}

extern "C" int __stdcall FUN_0049b010(int x, int y)
{
    if (DAT_009bc8b8[y][x] > 0)
        return 0;
    int left = x - 2;
    if (left < 0)
        left = 0;
    int right = x + 2;
    if (right >= 256)
        right = 255;
    int top = y - 2;
    if (top < 0)
        top = 0;
    int bottom = y + 2;
    if (bottom >= 256)
        bottom = 255;
    for (int j = top; j <= bottom; j++)
        for (int i = left; i <= right; i++)
            if (DAT_009bc8b8[j][i] > 0)
                return 0;
    return 1;
}

// --- its effects -------------------------------------------------------------------

// Seen by the players that see another
static __forceinline void seen_with(Class_007367d0 *effect, Class_00731b44 *unit)
{
    effect->FUN_0054b6f0(unit->FUN_00477df0());
}

// An effect at a point of its mesh, as it faces, in place of the one before
static __forceinline void show_at(Class_00731b44 *unit, int slot, Class_007367d0 *&effect,
                                  Type_004127b0 &position, Type_004127b0 &point, BYTE *facing)
{
    if (unit->field_14->FUN_005f0030(slot, unit->field_2a, &point)) {
        if (effect)
            effect->FUN_005461a0();
        position.field_0 = unit->field_24.field_0 + point.field_0;
        position.field_2 = unit->field_24.field_2 + point.field_2;
        position.field_4 = unit->field_24.field_4 + point.field_4;
        facing[0] = unit->field_2a + 0x80;
        Class_007367d0 *made = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
        made = made ? made->FUN_00544f50() : 0;
        clear(effect, made);
        effect->FUN_004768f0(unit->field_10[0xec / 4]);
        effect->FUN_00546100();
        seen_with(effect, unit);
        effect->FUN_00477700(&position, facing, 1);
        effect->FUN_005460e0();
        effect->FUN_00545d80(unit);
    }
}

void Class_00731b44::FUN_0049ad00()
{
    if (field_10[0xec / 4] == -1)
        return;
    Type_004127b0 position(0, 0, 0);
    Type_004127b0 point(0, 0, 0);
    BYTE facing[3];
    facing[0] = 0;
    facing[1] = 0;
    facing[2] = 0;
    show_at(this, 36, field_1bc[0], position, point, facing);
    show_at(this, 37, field_1bc[1], position, point, facing);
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

// A handler slot's texts, value and flags, as src/scriptunit.cpp has them
static __forceinline Class_0073ceec *script_of(Type_006ce670 *script)
{
    return script->field_8.field_0;
}

static __forceinline int has(Type_006ce670 *script, int slot)
{
    return script_of(script)->field_84.field_4[slot].field_0 != 0;
}

static __forceinline const WCHAR *name_of(Type_006ce670 *script, int slot)
{
    return has(script, slot)
        ? script_of(script)->FUN_006cfa00(slot, script->variables()) : LSDAT_0077ae2c;
}

static __forceinline const WCHAR *text_of(Type_006ce670 *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfb20(slot) : LSDAT_0077ae2c;
}

static __forceinline const WCHAR *description_of(Type_006ce670 *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfb60(slot) : LSDAT_0077ae2c;
}

static __forceinline int flag_of(Type_006ce670 *script, int slot, int bit)
{
    return has(script, slot) ? script_of(script)->FUN_006cfbd0(slot) & bit : 0;
}

static __forceinline int value_of(Type_006ce670 *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfba0(slot) : 0;
}

static __forceinline void put(LSType_00715ff0 &string, const WCHAR *text)
{
    if (text)
        string.assign(text);
}

void Class_00731b44::FUN_0049b120(Class_00731024 *commands)
{
    for (int slot = 5; slot <= 138; slot++) {
        const WCHAR *name = name_of(field_f4, slot);
        if (name && *name && (slot != 6 || flies())) {
            const WCHAR *text = text_of(field_f4, slot);
            const WCHAR *description = description_of(field_f4, slot);
            int first = flag_of(field_f4, slot, 1);
            int second = flag_of(field_f4, slot, 2);
            int value = value_of(field_f4, slot);
            Type_0047ae00 command;
            command.field_0 = slot;
            command.field_4 = text != 0;
            command.field_8 = 0;
            command.field_c = second;
            command.field_10 = first;
            command.field_14.assign(name);
            command.field_18 = 0;
            put(command.field_1c, text);
            command.field_20 = value;
            put(command.field_24, description);
            commands->FUN_00477e30(command);
        }
    }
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
    if (FUN_0049a820(FUN_00477690(), field_24.tile_x(), field_24.tile_y(), field_24.layer(),
                     &DAT_0076cbc4))
        return 1;
    DAT_0076cbc4.field_0 = field_24.tile_x();
    DAT_0076cbc4.field_2 = field_24.tile_y();
    DAT_0076cbc4.field_4 = field_24.layer();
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

// Whether its script has a name for a command, 6 only while it flies
int Class_00731b44::LS_0049c7d0(int command)
{
    if (command == 6) {
        const WCHAR *name = name_of(field_f4, command);
        return name && *name && flies();
    }
    return LS_00537010(command);
}
