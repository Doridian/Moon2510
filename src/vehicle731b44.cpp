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
#include "buildingkind.h"
#include "objectkind.h"

#pragma inline_depth(255)

// The null reference, in .rdata
static CountedObject *const DAT_00731b40 = 0;

extern "C" int DAT_0074119c;            // how much of a tile's resources a load takes

// A tile changed, for the map view (0x56a730: what's changed, by number)
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The next tile with resources for a player's part from one, into out
extern "C" int __stdcall FUN_0049a820(PlayerPart *part, int x, int y, int layer,
                                      Position *out);

// Whether there are no resources within 2 tiles of one
extern "C" int __stdcall FUN_0049b010(int x, int y);

// The tile 0x49b8b0 finds
extern "C" Position DAT_0076cbc4;

// An effect of its ended
static __forceinline void end_effect(PuffSource *&slot)
{
    if (slot)
        slot->FUN_005461a0();
    clear(slot, DAT_00731b40);
}

// Told to the building it's at that it leaves; how, by its kind of vehicle
static __forceinline int stays(Class_00731b44 *vehicle)
{
    DWORD kind = vehicle->entry_values[38] >> 3 & 7;
    return kind == 3 || kind == 4 || kind == 5;
}

static __forceinline void leave(Class_00731b44 *vehicle)
{
    if (vehicle->field_1ac) {
        if (vehicle->building)
            vehicle->building->FUN_004239f0(stays(vehicle) ? 2 : 1);
        vehicle->field_1ac = 0;
    }
}

// The same, where there's a building
static __forceinline void leave_building(Class_00731b44 *vehicle)
{
    if (vehicle->field_1ac && vehicle->building) {
        vehicle->building->FUN_004239f0(vehicle->flies() ? 2 : 1);
        vehicle->field_1ac = 0;
    }
}

// Whether two positions are on the same tile
static __forceinline int same_tile(const Position &a, const Position &b)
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
        ++object->references;
    release(old);
}

// Whether a part's player is one of another's friends
static __forceinline int is_friend_of(PlayerPart *own, PlayerPart *part)
{
    return own->is_friend(part);
}

// Its building, while it's live
static __forceinline int has_building(Class_00731b44 *vehicle)
{
    return vehicle->building && vehicle->building->flags & 2;
}

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(Class_00731b44 *unit, int frame)
{
    if (frame < unit->mesh->frames(2))
        unit->animation_frames[2] = (BYTE)frame;
}

// The resources of a tile
static __forceinline BYTE resources(const Position &position)
{
    return g_resources[position.tile_y()][position.tile_x()];
}

extern "C" void FUN_00498c40()
{
    DAT_0076cbc4.clear();
}

Class_00731b44 *Class_00731b44::construct()
{
    Vehicle::construct();
    building = 0;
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
    field_1c4.z = 2;
    return this;
}

Class_00731b44 *Class_00731b44::FUN_00498cf0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(field_1bc, 2);
    let_go(building);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00731b44::FUN_00498d90(int entry)
{
    if (!FUN_004a5ca0(entry))
        return 0;
    int room = entry_values[0xd0 / 4];
    int frames = ((const BYTE *)&mesh->field_14)[1];
    if (!frames)
        frames = 1;
    if (room < frames)
        animation_frames[2] = room;
    return 1;
}

void Class_00731b44::FUN_00498de0(int a)
{
    leave(this);
    FUN_004a6000(a);
}

void Class_00731b44::FUN_00498e50()
{
    clear(building, DAT_00731b40);
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
    FUN_004a6ef0();
}

void Class_00731b44::FUN_00498f30(Level *level)
{
    FUN_004a6f70(level);
    if (building && building->player_part()->get_level() == level)
        clear(building, DAT_00731b40);
}

int Class_00731b44::FUN_00498fa0(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_value(stream, field_198);
    read_value(stream, field_19c);
    read_value(stream, field_1a0);
    read_value(stream, field_1a4);
    let_go(building);
    building = 0;
    stream->read_object((CountedObject **)&building);
    read_value(stream, field_1ac);
    read_position(stream, field_1b0);
    read_value(stream, field_1b6);
    read_value(stream, field_1b8);
    for (int i = 0; i < 2; i++) {
        let_go(field_1bc[i]);
        field_1bc[i] = 0;
        stream->read_object((CountedObject **)&field_1bc[i]);
    }
    read_position(stream, field_1c4);
    return 1;
}

int Class_00731b44::FUN_00499120(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    write_value(stream, field_198);
    write_value(stream, field_19c);
    write_value(stream, field_1a0);
    write_value(stream, field_1a4);
    stream->write_object(building);
    write_value(stream, field_1ac);
    write_position(stream, field_1b0);
    write_value(stream, field_1b6);
    write_value(stream, field_1b8);
    for (int i = 0; i < 2; i++)
        stream->write_object(field_1bc[i]);
    write_position(stream, field_1c4);
    return 1;
}

void Class_00731b44::FUN_00499260(Class_0072eaac *cursors)
{
    FUN_004a9160(cursors);
    cursors->field_4.field_0[5] = 4;
    cursors->field_4.field_0[0x2b] = 7;
    cursors->field_4.field_0[0x2c] = 7;
    cursors->field_4.field_0[0x31] = 7;
    cursors->field_4.field_0[0x32] = 7;
}

void Class_00731b44::FUN_004992a0(PlayerPart *part, int b)
{
    PlayerPart *own = player_part();
    volatile int common;                // kept, but not read again
    if (!part || (common = part->player->player_bit & own->friends) == 0) {
        FUN_0049a2a0(1);
        clear(building, DAT_00731b40);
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
    CActive::FUN_00411e70();
    if (action_state == 0x10)
        FUN_0049ad00();
}

// A load of a tile's resources gone, off the level's too, and the map view told
static __forceinline void take_load(int x, int y)
{
    BYTE &cell = g_resources[y][x];
    int taken = DAT_0074119c;
    if (cell < taken)
        taken = cell;
    cell -= taken;
    if (g_map_level == g_current_level)
        FUN_0056a730(4, x, y, 0);
    g_current_level->header.field_18 -= taken;
    if (g_map_level == g_current_level)
        FUN_0056a730(4, x, y, 0);
}

// A tick of its action: down to the ground (0xd), loading (0xf to 0x11), to
// its building (0x12 to 0x15), at it (0x16) and unloading (0x17). 0xe, 0x14
// and 0x18: given up on the way.
int Class_00731b44::FUN_004993f0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (action_state) {
    case 0xd:
    case 0xe:
        if (!FUN_004a90d0()) {
            set_done(0);
            if (action_state == 0xd) {
                field_1a4 = 1;
                field_1a0 = entry_values[0xd4 / 4] - animation_frames[2];
                set_flags(0x20);
                set_action_state(0xf);
                return 1;
            }
            leave_building(this);
            set_done(1);
            if (timed_flags & 0x20)
                clear_flags(0x20);
            set_action_state(0);
        }
        return 1;
    case 0xf:
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, animation_frames[2] + 1);
            return 1;
        }
        field_19c = entry_values[0xc8 / 4];
        show_frame(this, entry_values[0xd8 / 4]);
        FUN_0049ad00();
        field_1a4 = 1;
        field_1a0 = entry_values[0xdc / 4] - animation_frames[2];
        set_action_state(0x10);
        return 1;
    case 0x10:
        if (field_19c > 0)
            --field_19c;
        else if (field_19c == 0) {
            field_19c = -1;
            int y = tile_y();
            int x = tile_x();
            if (g_resources[y][x] > 0) {
                ++field_198;
                take_load(x, y);
            }
            if (FUN_0049b010(position.tile_x(), position.tile_y()))
                FUN_004107d0(0x16, &position, 0);
            if (field_198 < entry_values[0xc4 / 4] && g_resources[tile_y()][tile_x()] > 0)
                field_19c = entry_values[0xc8 / 4];
        }
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, animation_frames[2] + 1);
            return 1;
        }
        if (field_19c == -1) {
            show_frame(this, entry_values[0xe0 / 4]);
            FUN_0049af70();
            lift();
            set_action_state(0x11);
            return 1;
        }
        show_frame(this, entry_values[0xd8 / 4]);
        FUN_0049ad00();
        field_1a4 = 1;
        field_1a0 = entry_values[0xdc / 4] - animation_frames[2];
        set_action_state(0x10);
        return 1;
    case 0x11:
    case 0x12:
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, field_1a4 + animation_frames[2]);
            return 1;
        }
        clear_flags(0x20);
        show_frame(this, entry_values[0xd0 / 4]);
        if (action_state != 0x11 && building) {
            turn_in_place(field_1b6, field_1b8);
            set_action_state(0x13);
            return 1;
        }
        set_done(1);
        set_action_state(0);
        return 1;
    case 0x13:
    case 0x14:
        if (!FUN_004a90d0()) {
            if (flies())
                FUN_004a9150();
            set_done(0);
            if (action_state == 0x13) {
                set_action_state(0x15);
                return 1;
            }
            leave_building(this);
            set_done(1);
            set_action_state(0);
        }
        return 1;
    case 0x15:
        if (has_building(this)) {
            if (!building->FUN_004239b0(flies() ? 2 : 1)) {
                set_action_state(0x15);
                return 1;
            }
            building->FUN_004239c0(flies() ? 2 : 1);
            field_1ac = 1;
            set_action_state(0x16);
            return 1;
        }
        clear(building, DAT_00731b40);
        set_done(1);
        set_action_state(0);
        return 1;
    case 0x16:
        if (has_building(this)) {
            if (building->FUN_00423a00(flies() ? 2 : 1)) {
                field_19c = field_198 * 60;
                set_action_state(0x17);
                return 1;
            }
            set_action_state(0x16);
            return 1;
        }
        field_1ac = 0;
        clear(building, DAT_00731b40);
        set_done(1);
        set_action_state(0);
        return 1;
    case 0x17:
        if (has_building(this)) {
            if (field_19c > 0) {
                --field_19c;
                return 1;
            }
            building->FUN_00423850(field_198);
            field_198 = 0;
            building->FUN_004239f0(flies() ? 2 : 1);
            field_1ac = 0;
            set_done(1);
            set_action_state(0);
            return 1;
        }
        field_1ac = 0;
        clear(building, DAT_00731b40);
        set_done(1);
        set_action_state(0);
        return 1;
    case 0x18:
        leave_building(this);
        set_done(1);
        set_action_state(0);
        return 1;
    default:
        return 0;
    }
}

void Class_00731b44::FUN_00499c70()
{
    switch (asked_action.action) {
    case 0xe:
    case 0xf:
        if (action_state == 0 || (action_state > 0xc && action_state <= 0x18))
            FUN_00499cc0();
        else
            FUN_004a8980();
        break;
    default:
        if (action_state >= 0xd && action_state <= 0x18)
            FUN_0049a2a0(0);
        else
            FUN_004a8980();
    }
}

// Whether its third animation is under way: it lifts what it loads with
// before anything else
static __forceinline int is_down_to_load(Class_00731b44 *vehicle)
{
    return vehicle->action_state == 0xf || vehicle->action_state == 0x10 || vehicle->action_state == 0x11
        || vehicle->action_state == 0x12;
}

void Class_00731b44::FUN_00499cc0()
{
    UnitAction action;
    start(action.action_object.object, 0);
    action.FUN_0043bc50(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_00731b40);
    switch (action.action) {
    case 0xe:
        leave_building(this);
        if (layer() == 0 && resources(position) > 0
            && (!flies() || is_down() || !(g_tiles[tile_y()][tile_x()] & 0x7000))
            && field_198 < entry_values[0xc4 / 4]) {
            if (flies()) {
                set_destination(-1, -1, 1, 0xff, 0xff, -1);
                set_state(0xd);
            } else {
                field_1a4 = 1;
                field_1a0 = entry_values[0xd4 / 4] - animation_frames[2];
                set_flags(0x20);
                set_done(0);
                set_state(0xf);
            }
        } else if (!is_down_to_load(this)) {
            set_done(1);
            set_state(0);
        } else {
            FUN_0049af70();
            lift();
            set_done(0);
            set_state(0x11);
        }
        break;
    case 0xf:
        leave_building(this);
        if (!has_building(this))
            clear(building, DAT_00731b40);
        if (building && same_tile(field_1b0, position) && field_198 > 0) {
            if (!is_down_to_load(this)) {
                if (!flies())
                    set_done(0);
                turn_in_place(field_1b6, field_1b8);
                set_state(0x13);
            } else {
                set_done(0);
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                set_state(0x12);
            }
        } else if (!is_down_to_load(this)) {
            set_done(1);
            set_state(0);
        } else {
            end_effect(field_1bc[0]);
            end_effect(field_1bc[1]);
            lift();
            set_done(0);
            set_state(0x11);
        }
        break;
    }
    let_go(action.action_object.object);
}

void Class_00731b44::FUN_0049a2a0(int)
{
    leave_building(this);
    switch (action_state) {
    case 0xd:
    case 0xe:
        set_state(0xe);
        break;
    case 0xf:
    case 0x10:
        end_effect(field_1bc[0]);
        end_effect(field_1bc[1]);
        lift();
        // on to 0x12
    case 0x12:
        set_state(0x11);
        break;
    case 0x13:
    case 0x14:
        set_state(0x14);
        break;
    case 0x15:
    case 0x16:
    case 0x17:
        set_state(0x18);
        break;
    }
    end_effect(field_1bc[0]);
    end_effect(field_1bc[1]);
}

void Class_00731b44::FUN_0049a4e0()
{
    FUN_004a8f40();
    FUN_0049a2a0(1);
    clear(building, DAT_00731b40);
}

int Class_00731b44::FUN_0049a530(Building *building)
{
    if (building != this->building) {
        if (IS_A(building, OBJECT_BUILDING)
            && building->entry_values[0xf4 / 4] & 0x20
            && (building->building_kind == BUILDING_REFINERY
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC)
            && is_friend_of(player_part(), building->player_part())) {
            Building *old;
            start(old, this->building);
            share_object(this->building, building);
            if (field_1ac && old && old->flags & 2)
                old->FUN_004239f0(flies() ? 2 : 1);
            field_1ac = 0;
            int direction;
            this->building->FUN_0042e850(&field_1b0, &direction, flies() ? 2 : 0);
            field_1b6 = (BYTE)direction - (BYTE)entry_values[0xcc / 4] & 0xe0;
            field_1b8 = field_1b0.z;
            if (action_state == 0x13)
                set_state(0x14);
            else if (action_state == 0x15 || action_state == 0x16 || action_state == 0x17
                     || action_state == 0x18) {
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                set_state(0x18);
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
    return g_resources[y][x] > 0 && (WORD)DAT_0073a890 & 1 << (g_tiles[y][x] & 15)
        && !(g_tiles[y][x] & 0x7000);
}

extern "C" int __stdcall FUN_0049aa20(PlayerPart *part, int cell_x, int cell_y, int way,
                                      Position *out);

// Ring by ring of the grid's cells around the tile, to the level's edges
extern "C" int __stdcall FUN_0049a820(PlayerPart *part, int x, int y, int layer,
                                      Position *out)
{
    RECT edges = part->get_level()->edges;
    int first_x = edges.left >> 2;
    int last_x = (edges.right - 1) >> 2;
    int first_y = edges.top >> 2;
    int last_y = (edges.bottom - 1) >> 2;
    if (g_resources[y][x] > 0) {
        out->x = x;
        out->y = y;
        out->z = 0;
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
extern "C" int __stdcall FUN_0049aa20(PlayerPart *part, int cell_x, int cell_y, int way,
                                      Position *out)
{
    if (part->player->player_bit & DAT_00767f70[0][cell_y][cell_x])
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
                    out->x = x;
                    out->y = y;
                    out->z = 0;
                    return 1;
                }
        return 0;
    case 1:
        for (y = top; y <= bottom; y++)
            for (x = right; x >= left; x--)
                if (can_load(x, y)) {
                    out->x = x;
                    out->y = y;
                    out->z = 0;
                    return 1;
                }
        break;
    case 2:
        for (x = left; x <= right; x++)
            for (y = top; y <= bottom; y++)
                if (can_load(x, y)) {
                    out->x = x;
                    out->y = y;
                    out->z = 0;
                    return 1;
                }
        break;
    case 3:
        for (x = left; x <= right; x++)
            for (y = bottom; y >= top; y--)
                if (can_load(x, y)) {
                    out->x = x;
                    out->y = y;
                    out->z = 0;
                    return 1;
                }
        break;
    }
    return 0;
}

extern "C" int __stdcall FUN_0049b010(int x, int y)
{
    if (g_resources[y][x] > 0)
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
            if (g_resources[j][i] > 0)
                return 0;
    return 1;
}

// --- its effects -------------------------------------------------------------------

// Seen by the players that see another
static __forceinline void seen_with(PuffSource *effect, Class_00731b44 *unit)
{
    effect->set_seen_by(unit->FUN_00477df0());
}

// An effect at a point of its mesh, as it faces, in place of the one before
static __forceinline void show_at(Class_00731b44 *unit, int slot, PuffSource *&effect,
                                  Position &position, Position &point, BYTE *facing)
{
    if (unit->mesh->FUN_005f0030(slot, unit->heading, &point)) {
        if (effect)
            effect->FUN_005461a0();
        position.x = unit->position.x + point.x;
        position.y = unit->position.y + point.y;
        position.z = unit->position.z + point.z;
        facing[0] = unit->heading + 0x80;
        PuffSource *made = (PuffSource *)allocate_effect(sizeof(PuffSource));
        made = made ? made->construct() : 0;
        clear(effect, made);
        effect->make_from_entry(unit->entry_values[0xec / 4]);
        effect->FUN_00546100();
        seen_with(effect, unit);
        effect->place_at(&position, facing, 1);
        effect->FUN_005460e0();
        effect->FUN_00545d80(unit);
    }
}

void Class_00731b44::FUN_0049ad00()
{
    if (entry_values[0xec / 4] == -1)
        return;
    Position position(0, 0, 0);
    Position point(0, 0, 0);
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
    return field_1c4.z != 2;
}

void Class_00731b44::FUN_0049b0b0(Position *tile)
{
    tile->copy(field_1c4);
}

int Class_00731b44::FUN_0049b0e0()
{
    return building != 0;
}

void Class_00731b44::FUN_0049b0f0(Position *tile)
{
    tile->x = field_1b0.tile_x();
    tile->y = field_1b0.tile_y();
    tile->z = field_1b0.layer();
}

// A handler slot's texts, value and flags, as src/scriptunit.cpp has them
static __forceinline LoadedScript *script_of(RunningScript *script)
{
    return script->script.loaded;
}

static __forceinline int has(RunningScript *script, int slot)
{
    return script_of(script)->handlers.elements[slot].field_0 != 0;
}

static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    return has(script, slot)
        ? script_of(script)->FUN_006cfa00(slot, script->variables()) : g_empty_wide_text;
}

static __forceinline const WCHAR *text_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfb20(slot) : g_empty_wide_text;
}

static __forceinline const WCHAR *description_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfb60(slot) : g_empty_wide_text;
}

static __forceinline int flag_of(RunningScript *script, int slot, int bit)
{
    return has(script, slot) ? script_of(script)->FUN_006cfbd0(slot) & bit : 0;
}

static __forceinline int value_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->FUN_006cfba0(slot) : 0;
}

static __forceinline void put(WideText &string, const WCHAR *text)
{
    if (text)
        string.assign(text);
}

void Class_00731b44::FUN_0049b120(SelectionCommandArray *commands)
{
    for (int slot = 5; slot <= 138; slot++) {
        const WCHAR *name = name_of(script, slot);
        if (name && *name && (slot != 6 || flies())) {
            const WCHAR *text = text_of(script, slot);
            const WCHAR *description = description_of(script, slot);
            int first = flag_of(script, slot, 1);
            int second = flag_of(script, slot, 2);
            int value = value_of(script, slot);
            MenuCommand command;
            command.command_type = slot;
            command.field_4 = text != 0;
            command.field_8 = 0;
            command.field_c = second;
            command.field_10 = first;
            command.command_name.assign(name);
            command.field_18 = 0;
            put(command.field_1c, text);
            command.field_20 = value;
            put(command.field_24, description);
            commands->add(command);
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
    if (action_state == 0xd || action_state == 0xf || action_state == 0x10 || action_state == 0x11)
        return 1;
    return 0;
}

int Class_00731b44::FUN_0049b530()
{
    if (action_state == 0x12 || action_state == 0x13 || action_state == 0x14 || action_state == 0x15
        || action_state == 0x16 || action_state == 0x17 || action_state == 0x18)
        return 1;
    return 0;
}

int Class_00731b44::FUN_0049b590(Building *building)
{
    if (building)
        return FUN_0049a530(building);
    leave(this);
    clear(this->building, DAT_00731b40);
    return 0;
}

Building *Class_00731b44::FUN_0049b660()
{
    if (building) {
        if (!(building->flags & 2)) {
            clear(building, DAT_00731b40);
            return 0;
        }
        return building;
    }
    return 0;
}

void Class_00731b44::FUN_0049b6f0(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        field_1c4.x = x;
        field_1c4.y = y;
        field_1c4.z = layer;
    }
}

void Class_00731b44::FUN_0049b750()
{
    field_1c4.z = 2;
}

int Class_00731b44::FUN_0049b780()
{
    return building ? field_1b0.tile_x() : 0;
}

int Class_00731b44::FUN_0049b7c0()
{
    return building ? field_1b0.tile_y() : 0;
}

int Class_00731b44::FUN_0049b800()
{
    return building ? field_1b0.layer() : 0;
}

int Class_00731b44::FUN_0049b840()
{
    return field_198 >= entry_values[0xc4 / 4];
}

int Class_00731b44::FUN_0049b880()
{
    return field_198 > 0;
}

int Class_00731b44::FUN_0049b8b0()
{
    if (FUN_0049a820(player_part(), position.tile_x(), position.tile_y(), position.layer(),
                     &DAT_0076cbc4))
        return 1;
    DAT_0076cbc4.x = position.tile_x();
    DAT_0076cbc4.y = position.tile_y();
    DAT_0076cbc4.z = position.layer();
    return 0;
}

int Class_00731b44::FUN_0049b940()
{
    return DAT_0076cbc4.x;
}

int Class_00731b44::FUN_0049b970()
{
    return DAT_0076cbc4.y;
}

int Class_00731b44::FUN_0049b9a0()
{
    return DAT_0076cbc4.z;
}

Building *Class_00731b44::FUN_0049b9d0()
{
    Building *building = FUN_00412f80(10);
    if (building && building->entry_values[0xf4 / 4] & 0x20)
        return building;
    return 0;
}

Building *Class_00731b44::FUN_0049ba10()
{
    Building *building = FUN_00412f80(11);
    if (building && building->entry_values[0xf4 / 4] & 0x20)
        return building;
    return 0;
}

// Whether its script has a name for a command, 6 only while it flies
int Class_00731b44::LS_0049c7d0(int command)
{
    if (command == 6) {
        const WCHAR *name = name_of(script, command);
        return name && *name && flies();
    }
    return LS_00537010(command);
}
