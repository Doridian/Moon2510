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

// action_state: it comes down onto resources, lowers what it loads with (the
// mesh's third animation), loads until it's full or the tile is empty, lifts it
// again; and at a building it turns, waits for its place there, goes in and
// unloads
enum HarvesterState {
    HARVESTER_IDLE = 0,
    HARVESTER_COME_DOWN = 0xd,
    HARVESTER_END_COMING_DOWN = 0xe,    // given up: only the move is ended
    HARVESTER_LOWER = 0xf,
    HARVESTER_LOAD = 0x10,
    HARVESTER_LIFT = 0x11,
    HARVESTER_LIFT_THEN_UNLOAD = 0x12,
    HARVESTER_TURN = 0x13,
    HARVESTER_END_TURN = 0x14,          // given up, too
    HARVESTER_WAIT_FOR_PLACE = 0x15,
    HARVESTER_GO_IN = 0x16,
    HARVESTER_UNLOAD = 0x17,
    HARVESTER_LEAVE = 0x18
};

// Its values: how much it carries, how long a load takes, and frames of the
// third animation: where lowering and loading begin and end, and lifting
enum HarvesterValue {
    HARVESTER_LOADS = 0xc4 / 4,
    HARVESTER_LOAD_TIME = 0xc8 / 4,
    FRAME_LIFTED = 0xd0 / 4,
    FRAME_LOWERED = 0xd4 / 4,
    FRAME_LOADING = 0xd8 / 4,
    FRAME_LOADING_END = 0xdc / 4,
    FRAME_LIFTING = 0xe0 / 4
};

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
    if (action_state == HARVESTER_LOAD)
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

static __forceinline void end_action(Class_00731b44 *harvester)
{
    harvester->set_done(1);
    harvester->set_action_state(HARVESTER_IDLE);
}

// The place at the building it stands or flies at, as the building counts them
static __forceinline int place_at_building(Class_00731b44 *harvester)
{
    return harvester->flies() ? 2 : 1;
}

// The building is gone: nothing to unload at
static __forceinline void forget_building(Class_00731b44 *harvester)
{
    clear(harvester->building, DAT_00731b40);
    end_action(harvester);
}

static __forceinline void begin_lowering(Class_00731b44 *harvester)
{
    harvester->field_1a4 = 1;
    harvester->field_1a0 = harvester->entry_values[FRAME_LOWERED] - harvester->animation_frames[2];
    harvester->set_flags(0x20);
    harvester->set_action_state(HARVESTER_LOWER);
}

static __forceinline void end_coming_down(Class_00731b44 *harvester)
{
    leave_building(harvester);
    harvester->set_done(1);
    if (harvester->timed_flags & 0x20)
        harvester->clear_flags(0x20);
    harvester->set_action_state(HARVESTER_IDLE);
}

// The loading animation from its first frame, with its two effects
static __forceinline void begin_loading_frames(Class_00731b44 *harvester)
{
    show_frame(harvester, harvester->entry_values[FRAME_LOADING]);
    harvester->FUN_0049ad00();
    harvester->field_1a4 = 1;
    harvester->field_1a0 = harvester->entry_values[FRAME_LOADING_END] - harvester->animation_frames[2];
    harvester->set_action_state(HARVESTER_LOAD);
}

// A tick of a load: once it's in, the time for the next one begins if there's
// room for it and something left here (field_19c is -1 if not)
static __forceinline void load(Class_00731b44 *harvester)
{
    if (harvester->field_19c > 0) {
        --harvester->field_19c;
        return;
    }
    if (harvester->field_19c != 0)
        return;
    harvester->field_19c = -1;
    int y = harvester->tile_y();
    int x = harvester->tile_x();
    if (g_resources[y][x] > 0) {
        ++harvester->field_198;
        take_load(x, y);
    }
    if (FUN_0049b010(harvester->position.tile_x(), harvester->position.tile_y()))
        harvester->FUN_004107d0(0x16, &harvester->position, 0);
    if (harvester->field_198 < harvester->entry_values[HARVESTER_LOADS]
        && g_resources[harvester->tile_y()][harvester->tile_x()] > 0)
        harvester->field_19c = harvester->entry_values[HARVESTER_LOAD_TIME];
}

static __forceinline void tick_loading(Class_00731b44 *harvester)
{
    load(harvester);
    if (harvester->field_1a0 > 0) {
        --harvester->field_1a0;
        show_frame(harvester, harvester->animation_frames[2] + 1);
    } else if (harvester->field_19c == -1) {
        show_frame(harvester, harvester->entry_values[FRAME_LIFTING]);
        harvester->FUN_0049af70();
        harvester->lift();
        harvester->set_action_state(HARVESTER_LIFT);
    } else {
        begin_loading_frames(harvester);
    }
}

static __forceinline void tick_lifting(Class_00731b44 *harvester)
{
    if (harvester->field_1a0 > 0) {
        --harvester->field_1a0;
        show_frame(harvester, harvester->field_1a4 + harvester->animation_frames[2]);
        return;
    }
    harvester->clear_flags(0x20);
    show_frame(harvester, harvester->entry_values[FRAME_LIFTED]);
    if (harvester->action_state != HARVESTER_LIFT && harvester->building) {
        harvester->turn_in_place(harvester->field_1b6, harvester->field_1b8);
        harvester->set_action_state(HARVESTER_TURN);
        return;
    }
    end_action(harvester);
}

static __forceinline void end_turn(Class_00731b44 *harvester)
{
    if (harvester->flies())
        harvester->FUN_004a9150();
    harvester->set_done(0);
    if (harvester->action_state == HARVESTER_TURN) {
        harvester->set_action_state(HARVESTER_WAIT_FOR_PLACE);
        return;
    }
    leave_building(harvester);
    end_action(harvester);
}

static __forceinline void wait_for_place(Class_00731b44 *harvester)
{
    if (!has_building(harvester)) {
        forget_building(harvester);
    } else if (!harvester->building->FUN_004239b0(place_at_building(harvester))) {
        harvester->set_action_state(HARVESTER_WAIT_FOR_PLACE);
    } else {
        harvester->building->FUN_004239c0(place_at_building(harvester));
        harvester->field_1ac = 1;
        harvester->set_action_state(HARVESTER_GO_IN);
    }
}

static __forceinline void go_in(Class_00731b44 *harvester)
{
    if (!has_building(harvester)) {
        harvester->field_1ac = 0;
        forget_building(harvester);
    } else if (harvester->building->FUN_00423a00(place_at_building(harvester))) {
        harvester->field_19c = harvester->field_198 * 60;
        harvester->set_action_state(HARVESTER_UNLOAD);
    } else {
        harvester->set_action_state(HARVESTER_GO_IN);
    }
}

// 60 ticks for each load, then all of them are the building's
static __forceinline void unload(Class_00731b44 *harvester)
{
    if (!has_building(harvester)) {
        harvester->field_1ac = 0;
        forget_building(harvester);
    } else if (harvester->field_19c > 0) {
        --harvester->field_19c;
    } else {
        harvester->building->FUN_00423850(harvester->field_198);
        harvester->field_198 = 0;
        harvester->building->FUN_004239f0(place_at_building(harvester));
        harvester->field_1ac = 0;
        end_action(harvester);
    }
}

// A tick of its action: 0 if it has none
int Class_00731b44::FUN_004993f0()
{
    if (FUN_004a7ef0())
        return 1;
    switch (action_state) {
    case HARVESTER_COME_DOWN:
    case HARVESTER_END_COMING_DOWN:
        if (FUN_004a90d0())
            return 1;
        set_done(0);
        if (action_state == HARVESTER_COME_DOWN)
            begin_lowering(this);
        else
            end_coming_down(this);
        return 1;
    case HARVESTER_LOWER:
        if (field_1a0 > 0) {
            --field_1a0;
            show_frame(this, animation_frames[2] + 1);
        } else {
            field_19c = entry_values[HARVESTER_LOAD_TIME];
            begin_loading_frames(this);
        }
        return 1;
    case HARVESTER_LOAD:
        tick_loading(this);
        return 1;
    case HARVESTER_LIFT:
    case HARVESTER_LIFT_THEN_UNLOAD:
        tick_lifting(this);
        return 1;

    case HARVESTER_TURN:
    case HARVESTER_END_TURN:
        if (!FUN_004a90d0())
            end_turn(this);
        return 1;
    case HARVESTER_WAIT_FOR_PLACE:
        wait_for_place(this);
        return 1;
    case HARVESTER_GO_IN:
        go_in(this);
        return 1;
    case HARVESTER_UNLOAD:
        unload(this);
        return 1;
    case HARVESTER_LEAVE:
        leave_building(this);
        end_action(this);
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
        if (action_state == HARVESTER_IDLE
            || (action_state > HARVESTER_COME_DOWN - 1 && action_state <= HARVESTER_LEAVE))
            FUN_00499cc0();
        else
            FUN_004a8980();
        break;
    default:
        if (action_state >= HARVESTER_COME_DOWN && action_state <= HARVESTER_LEAVE)
            FUN_0049a2a0(0);
        else
            FUN_004a8980();
    }
}

// Whether its third animation is under way: it lifts what it loads with
// before anything else
static __forceinline int is_down_to_load(Class_00731b44 *vehicle)
{
    return vehicle->action_state == HARVESTER_LOWER
        || vehicle->action_state == HARVESTER_LOAD
        || vehicle->action_state == HARVESTER_LIFT
        || vehicle->action_state == HARVESTER_LIFT_THEN_UNLOAD;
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
                set_state(HARVESTER_COME_DOWN);
            } else {
                field_1a4 = 1;
                field_1a0 = entry_values[0xd4 / 4] - animation_frames[2];
                set_flags(0x20);
                set_done(0);
                set_state(HARVESTER_LOWER);
            }
        } else if (!is_down_to_load(this)) {
            set_done(1);
            set_state(HARVESTER_IDLE);
        } else {
            FUN_0049af70();
            lift();
            set_done(0);
            set_state(HARVESTER_LIFT);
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
                set_state(HARVESTER_TURN);
            } else {
                set_done(0);
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                set_state(HARVESTER_LIFT_THEN_UNLOAD);
            }
        } else if (!is_down_to_load(this)) {
            set_done(1);
            set_state(HARVESTER_IDLE);
        } else {
            end_effect(field_1bc[0]);
            end_effect(field_1bc[1]);
            lift();
            set_done(0);
            set_state(HARVESTER_LIFT);
        }
        break;
    }
    let_go(action.action_object.object);
}

void Class_00731b44::FUN_0049a2a0(int)
{
    leave_building(this);
    switch (action_state) {
    case HARVESTER_COME_DOWN:
    case HARVESTER_END_COMING_DOWN:
        set_state(HARVESTER_END_COMING_DOWN);
        break;
    case HARVESTER_LOWER:
    case HARVESTER_LOAD:
        end_effect(field_1bc[0]);
        end_effect(field_1bc[1]);
        lift();
        // falls through
    case HARVESTER_LIFT_THEN_UNLOAD:
        set_state(HARVESTER_LIFT);
        break;
    case HARVESTER_TURN:
    case HARVESTER_END_TURN:
        set_state(HARVESTER_END_TURN);
        break;
    case HARVESTER_WAIT_FOR_PLACE:
    case HARVESTER_GO_IN:
    case HARVESTER_UNLOAD:
        set_state(HARVESTER_LEAVE);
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
            if (action_state == HARVESTER_TURN)
                set_state(HARVESTER_END_TURN);
            else if (action_state == HARVESTER_WAIT_FOR_PLACE || action_state == HARVESTER_GO_IN
                     || action_state == HARVESTER_UNLOAD || action_state == HARVESTER_LEAVE) {
                end_effect(field_1bc[0]);
                end_effect(field_1bc[1]);
                lift();
                set_state(HARVESTER_LEAVE);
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
    if (action_state == HARVESTER_COME_DOWN
        || action_state == HARVESTER_LOWER
        || action_state == HARVESTER_LOAD
        || action_state == HARVESTER_LIFT)
        return 1;
    return 0;
}

int Class_00731b44::FUN_0049b530()
{
    if (action_state == HARVESTER_LIFT_THEN_UNLOAD
        || action_state == HARVESTER_TURN
        || action_state == HARVESTER_END_TURN
        || action_state == HARVESTER_WAIT_FOR_PLACE

            || action_state == HARVESTER_GO_IN
            || action_state == HARVESTER_UNLOAD
            || action_state == HARVESTER_LEAVE)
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
