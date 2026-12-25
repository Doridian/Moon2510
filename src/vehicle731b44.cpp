// The harvester (HarvesterVehicle, src/vehicle731b44.h): how it's made and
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
#include "objectflags.h"
#include "unitactions.h"
#include "unitvalues.h"
#include "vehiclebits.h"

#pragma inline_depth(255)

// The null reference, in .rdata
static CountedObject *const g_null_object_harvester = 0;

extern "C" int g_resource_load;         // how much of a tile's resources a load takes

// A tile changed, for the map view (redraw_map_tile: what's changed, by number)
extern "C" int __stdcall redraw_map_tile(unsigned a, unsigned x, unsigned y, unsigned layer);

// The next tile with resources for a player's part from one, into out
extern "C" int __stdcall find_resources_near(PlayerPart *part, int x, int y, int layer,
                                             Position *out);

// Whether there are no resources within 2 tiles of one
extern "C" int __stdcall has_no_resources_near(int x, int y);

// The tile HarvesterVehicle::own_find_harvest_tile finds
extern "C" Position g_found_harvest_tile;

// An effect of its ended
static __forceinline void end_effect(PuffSource *&slot)
{
    if (slot)
        slot->end_with_last_puff();
    clear(slot, g_null_object_harvester);
}

// Told to the building it's at that it leaves; how, by its kind of vehicle
static __forceinline int stays(HarvesterVehicle *vehicle)
{
    DWORD kind = vehicle->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
    return kind == 3 || kind == 4 || kind == 5;
}

static __forceinline void leave(HarvesterVehicle *vehicle)
{
    if (vehicle->is_at_building) {
        if (vehicle->building)
            vehicle->building->give_door_back(stays(vehicle) ? 2 : 1);
        vehicle->is_at_building = 0;
    }
}

// The same, where there's a building
static __forceinline void leave_building(HarvesterVehicle *vehicle)
{
    if (vehicle->is_at_building && vehicle->building) {
        vehicle->building->give_door_back(vehicle->flies() ? 2 : 1);
        vehicle->is_at_building = 0;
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
static __forceinline int has_building(HarvesterVehicle *vehicle)
{
    return vehicle->building && vehicle->building->flags & FLAG_EXISTS;
}

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(HarvesterVehicle *unit, int frame)
{
    if (frame < unit->mesh->frames(2))
        unit->animation_frames[2] = (BYTE)frame;
}

// The resources of a tile
static __forceinline BYTE resources(const Position &position)
{
    return g_resources[position.tile_y()][position.tile_x()];
}

extern "C" void clear_found_harvest_tile()
{
    g_found_harvest_tile.clear();
}

HarvesterVehicle *HarvesterVehicle::construct()
{
    Vehicle::construct();
    building = 0;
    building_place.clear();
    for (int i = 0; i < 2; i++)
        loading_effects[i] = 0;
    harvest_tile.clear();
    loads = 0;
    stand_heading = 0;
    stand_height = 0;
    is_at_building = 0;
    set_vftable(this, &vftable);
    weapon_flags |= 0x20;
    frame_step = 1;
    harvest_tile.z = 2;
    return this;
}

HarvesterVehicle *HarvesterVehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(loading_effects, 2);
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

int HarvesterVehicle::own_make_from_entry(int entry)
{
    if (!Vehicle::own_make_from_entry(entry))
        return 0;
    int room = entry_values[FRAME_LIFTED];
    int frames = ((const BYTE *)&mesh->animation_lengths)[1];
    if (!frames)
        frames = 1;
    if (room < frames)
        animation_frames[2] = room;
    return 1;
}

void HarvesterVehicle::own_leave_map(int how)
{
    leave(this);
    Vehicle::own_leave_map(how);
}

void HarvesterVehicle::own_release_all()
{
    clear(building, g_null_object_harvester);
    end_effect(loading_effects[0]);
    end_effect(loading_effects[1]);
    Vehicle::own_release_all();
}

void HarvesterVehicle::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    if (building && building->player_part()->get_level() == level)
        clear(building, g_null_object_harvester);
}

int HarvesterVehicle::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_value(stream, loads);
    read_value(stream, load_ticks);
    read_value(stream, frames_left);
    read_value(stream, frame_step);
    let_go(building);
    building = 0;
    stream->read_object((CountedObject **)&building);
    read_value(stream, is_at_building);
    read_position(stream, building_place);
    read_value(stream, stand_heading);
    read_value(stream, stand_height);
    for (int i = 0; i < 2; i++) {
        let_go(loading_effects[i]);
        loading_effects[i] = 0;
        stream->read_object((CountedObject **)&loading_effects[i]);
    }
    read_position(stream, harvest_tile);
    return 1;
}

int HarvesterVehicle::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    write_value(stream, loads);
    write_value(stream, load_ticks);
    write_value(stream, frames_left);
    write_value(stream, frame_step);
    stream->write_object(building);
    write_value(stream, is_at_building);
    write_position(stream, building_place);
    write_value(stream, stand_heading);
    write_value(stream, stand_height);
    for (int i = 0; i < 2; i++)
        stream->write_object(loading_effects[i]);
    write_position(stream, harvest_tile);
    return 1;
}

void HarvesterVehicle::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
    cursors->cursors.cursor_by_target[5] = 4;
    cursors->cursors.cursor_by_target[0x2b] = 7;
    cursors->cursors.cursor_by_target[0x2c] = 7;
    cursors->cursors.cursor_by_target[0x31] = 7;
    cursors->cursors.cursor_by_target[0x32] = 7;
}

void HarvesterVehicle::own_change_player(PlayerPart *part, int given)
{
    PlayerPart *own = player_part();
    volatile int common;                // kept, but not read again
    if (!part || (common = part->player->player_bit & own->friends) == 0) {
        give_up_work(1);
        clear(building, g_null_object_harvester);
    }
    Vehicle::own_change_player(part, given);
}

void HarvesterVehicle::own_disable()
{
    Vehicle::own_disable();
    end_effect(loading_effects[0]);
    end_effect(loading_effects[1]);
}

void HarvesterVehicle::own_end_disabling()
{
    CActive::end_disabling();
    if (action_state == HARVESTER_LOAD)
        make_loading_effects();
}

// A load of a tile's resources gone, off the level's too, and the map view told
static __forceinline void take_load(int x, int y)
{
    BYTE &cell = g_resources[y][x];
    int taken = g_resource_load;
    if (cell < taken)
        taken = cell;
    cell -= taken;
    if (g_map_level == g_current_level)
        redraw_map_tile(4, x, y, 0);
    g_current_level->header.resources_left -= taken;
    if (g_map_level == g_current_level)
        redraw_map_tile(4, x, y, 0);
}

static __forceinline void end_action(HarvesterVehicle *harvester)
{
    harvester->set_gives_way(1);
    harvester->set_action_state(HARVESTER_IDLE);
}

// The place at the building it stands or flies at, as the building counts them
static __forceinline int place_at_building(HarvesterVehicle *harvester)
{
    return harvester->flies() ? 2 : 1;
}

// The building is gone: nothing to unload at
static __forceinline void forget_building(HarvesterVehicle *harvester)
{
    clear(harvester->building, g_null_object_harvester);
    end_action(harvester);
}

static __forceinline void begin_lowering(HarvesterVehicle *harvester)
{
    harvester->frame_step = 1;
    harvester->frames_left = harvester->entry_values[FRAME_LOWERED] - harvester->animation_frames[2];
    harvester->MapObject::begin_sounds(SOUND_WORKS);
    harvester->set_action_state(HARVESTER_LOWER);
}

static __forceinline void end_coming_down(HarvesterVehicle *harvester)
{
    leave_building(harvester);
    harvester->set_gives_way(1);
    if (harvester->sounds_made & SOUND_WORKS)
        harvester->end_sounds(SOUND_WORKS);
    harvester->set_action_state(HARVESTER_IDLE);
}

// The loading animation from its first frame, with its two effects
static __forceinline void begin_loading_frames(HarvesterVehicle *harvester)
{
    show_frame(harvester, harvester->entry_values[FRAME_LOADING]);
    harvester->make_loading_effects();
    harvester->frame_step = 1;
    harvester->frames_left = harvester->entry_values[FRAME_LOADING_END] - harvester->animation_frames[2];
    harvester->set_action_state(HARVESTER_LOAD);
}

// A tick of a load: once it's in, the time for the next one begins if there's
// room for it and something left here (load_ticks is -1 if not)
static __forceinline void load(HarvesterVehicle *harvester)
{
    if (harvester->load_ticks > 0) {
        --harvester->load_ticks;
        return;
    }
    if (harvester->load_ticks != 0)
        return;
    harvester->load_ticks = -1;
    int y = harvester->tile_y();
    int x = harvester->tile_x();
    if (g_resources[y][x] > 0) {
        ++harvester->loads;
        take_load(x, y);
    }
    if (has_no_resources_near(harvester->position.tile_x(), harvester->position.tile_y()))
        harvester->say_message_at(0x16, &harvester->position, 0);
    if (harvester->loads < harvester->entry_values[HARVESTER_LOADS]
        && g_resources[harvester->tile_y()][harvester->tile_x()] > 0)
        harvester->load_ticks = harvester->entry_values[HARVESTER_LOAD_TIME];
}

static __forceinline void tick_loading(HarvesterVehicle *harvester)
{
    load(harvester);
    if (harvester->frames_left > 0) {
        --harvester->frames_left;
        show_frame(harvester, harvester->animation_frames[2] + 1);
    } else if (harvester->load_ticks == -1) {
        show_frame(harvester, harvester->entry_values[FRAME_LIFTING]);
        harvester->end_loading_effects();
        harvester->lift();
        harvester->set_action_state(HARVESTER_LIFT);
    } else {
        begin_loading_frames(harvester);
    }
}

static __forceinline void tick_lifting(HarvesterVehicle *harvester)
{
    if (harvester->frames_left > 0) {
        --harvester->frames_left;
        show_frame(harvester, harvester->frame_step + harvester->animation_frames[2]);
        return;
    }
    harvester->end_sounds(SOUND_WORKS);
    show_frame(harvester, harvester->entry_values[FRAME_LIFTED]);
    if (harvester->action_state != HARVESTER_LIFT && harvester->building) {
        harvester->turn_in_place(harvester->stand_heading, harvester->stand_height);
        harvester->set_action_state(HARVESTER_TURN);
        return;
    }
    end_action(harvester);
}

static __forceinline void end_turn(HarvesterVehicle *harvester)
{
    if (harvester->flies())
        harvester->forget_height_to_keep();
    harvester->set_gives_way(0);
    if (harvester->action_state == HARVESTER_TURN) {
        harvester->set_action_state(HARVESTER_WAIT_FOR_PLACE);
        return;
    }
    leave_building(harvester);
    end_action(harvester);
}

static __forceinline void wait_for_place(HarvesterVehicle *harvester)
{
    if (!has_building(harvester)) {
        forget_building(harvester);
    } else if (!harvester->building->is_door_free(place_at_building(harvester))) {
        harvester->set_action_state(HARVESTER_WAIT_FOR_PLACE);
    } else {
        harvester->building->take_door(place_at_building(harvester));
        harvester->is_at_building = 1;
        harvester->set_action_state(HARVESTER_GO_IN);
    }
}

static __forceinline void go_in(HarvesterVehicle *harvester)
{
    if (!has_building(harvester)) {
        harvester->is_at_building = 0;
        forget_building(harvester);
    } else if (harvester->building->is_door_ready(place_at_building(harvester))) {
        harvester->load_ticks = harvester->loads * 60;
        harvester->set_action_state(HARVESTER_UNLOAD);
    } else {
        harvester->set_action_state(HARVESTER_GO_IN);
    }
}

// 60 ticks for each load, then all of them are the building's
static __forceinline void unload(HarvesterVehicle *harvester)
{
    if (!has_building(harvester)) {
        harvester->is_at_building = 0;
        forget_building(harvester);
    } else if (harvester->load_ticks > 0) {
        --harvester->load_ticks;
    } else {
        harvester->building->receive_loads(harvester->loads);
        harvester->loads = 0;
        harvester->building->give_door_back(place_at_building(harvester));
        harvester->is_at_building = 0;
        end_action(harvester);
    }
}

// A tick of its action: 0 if it has none
int HarvesterVehicle::own_carry_out_action()
{
    if (Vehicle::own_carry_out_action())
        return 1;
    switch (action_state) {
    case HARVESTER_COME_DOWN:
    case HARVESTER_END_COMING_DOWN:
        if (tick_move())
            return 1;
        set_gives_way(0);
        if (action_state == HARVESTER_COME_DOWN)
            begin_lowering(this);
        else
            end_coming_down(this);
        return 1;
    case HARVESTER_LOWER:
        if (frames_left > 0) {
            --frames_left;
            show_frame(this, animation_frames[2] + 1);
        } else {
            load_ticks = entry_values[HARVESTER_LOAD_TIME];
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
        if (!tick_move())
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

void HarvesterVehicle::own_take_up_action()
{
    switch (asked_action.action) {
    case 0xe:
    case 0xf:
        if (action_state == HARVESTER_IDLE
            || (action_state > HARVESTER_COME_DOWN - 1 && action_state <= HARVESTER_LEAVE))
            take_up_harvesting();
        else
            Vehicle::own_take_up_action();
        break;
    default:
        if (action_state >= HARVESTER_COME_DOWN && action_state <= HARVESTER_LEAVE)
            give_up_work(0);
        else
            Vehicle::own_take_up_action();
    }
}

// Whether its third animation is under way: it lifts what it loads with
// before anything else
static __forceinline int is_down_to_load(HarvesterVehicle *vehicle)
{
    return vehicle->action_state == HARVESTER_LOWER
        || vehicle->action_state == HARVESTER_LOAD
        || vehicle->action_state == HARVESTER_LIFT
        || vehicle->action_state == HARVESTER_LIFT_THEN_UNLOAD;
}

void HarvesterVehicle::take_up_harvesting()
{
    UnitAction action;
    start(action.action_object.object, 0);
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_harvester);
    switch (action.action) {
    case ACTION_LOAD:
        leave_building(this);
        if (layer() == 0 && resources(position) > 0
            && (!flies() || is_down() || !(g_tiles[tile_y()][tile_x()] & OCCUPANT_MASK))
            && loads < entry_values[HARVESTER_LOADS]) {
            if (flies()) {
                set_destination(-1, -1, 1, 0xff, 0xff, -1);
                set_state(HARVESTER_COME_DOWN);
            } else {
                frame_step = 1;
                frames_left = entry_values[FRAME_LOWERED] - animation_frames[2];
                MapObject::begin_sounds(SOUND_WORKS);
                set_gives_way(0);
                set_state(HARVESTER_LOWER);
            }
        } else if (!is_down_to_load(this)) {
            set_gives_way(1);
            set_state(HARVESTER_IDLE);
        } else {
            end_loading_effects();
            lift();
            set_gives_way(0);
            set_state(HARVESTER_LIFT);
        }
        break;
    case ACTION_UNLOAD:
        leave_building(this);
        if (!has_building(this))
            clear(building, g_null_object_harvester);
        if (building && same_tile(building_place, position) && loads > 0) {
            if (!is_down_to_load(this)) {
                if (!flies())
                    set_gives_way(0);
                turn_in_place(stand_heading, stand_height);
                set_state(HARVESTER_TURN);
            } else {
                set_gives_way(0);
                end_effect(loading_effects[0]);
                end_effect(loading_effects[1]);
                lift();
                set_state(HARVESTER_LIFT_THEN_UNLOAD);
            }
        } else if (!is_down_to_load(this)) {
            set_gives_way(1);
            set_state(HARVESTER_IDLE);
        } else {
            end_effect(loading_effects[0]);
            end_effect(loading_effects[1]);
            lift();
            set_gives_way(0);
            set_state(HARVESTER_LIFT);
        }
        break;
    }
    let_go(action.action_object.object);
}

void HarvesterVehicle::give_up_work(int)
{
    leave_building(this);
    switch (action_state) {
    case HARVESTER_COME_DOWN:
    case HARVESTER_END_COMING_DOWN:
        set_state(HARVESTER_END_COMING_DOWN);
        break;
    case HARVESTER_LOWER:
    case HARVESTER_LOAD:
        end_effect(loading_effects[0]);
        end_effect(loading_effects[1]);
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
    end_effect(loading_effects[0]);
    end_effect(loading_effects[1]);
}

void HarvesterVehicle::own_stop_action()
{
    Vehicle::own_stop_action();
    give_up_work(1);
    clear(building, g_null_object_harvester);
}

int HarvesterVehicle::set_unloading_building(Building *building)
{
    if (building != this->building) {
        if (IS_A(building, OBJECT_BUILDING)
            && building->entry_values[VALUE_DOCKS] & 0x20
            && (building->building_kind == BUILDING_REFINERY
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC)
            && is_friend_of(player_part(), building->player_part())) {
            Building *old;
            start(old, this->building);
            share_object(this->building, building);
            if (is_at_building && old && old->flags & FLAG_EXISTS)
                old->give_door_back(flies() ? 2 : 1);
            is_at_building = 0;
            int direction;
            this->building->next_exit_point(&building_place, &direction, flies() ? 2 : 0);
            stand_heading = (BYTE)direction - (BYTE)entry_values[UNLOADING_ANGLE] & 0xe0;
            stand_height = building_place.z;
            if (action_state == HARVESTER_TURN)
                set_state(HARVESTER_END_TURN);
            else if (action_state == HARVESTER_WAIT_FOR_PLACE || action_state == HARVESTER_GO_IN
                     || action_state == HARVESTER_UNLOAD || action_state == HARVESTER_LEAVE) {
                end_effect(loading_effects[0]);
                end_effect(loading_effects[1]);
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
    return g_resources[y][x] > 0 && (WORD)g_ground_kinds_to_stand & 1 << (g_tiles[y][x] & 15)
        && !(g_tiles[y][x] & OCCUPANT_MASK);
}

extern "C" int __stdcall find_tile_to_harvest(PlayerPart *part, int cell_x, int cell_y, int way,
                                              Position *out);

// Ring by ring of the grid's cells around the tile, to the level's edges
extern "C" int __stdcall find_resources_near(PlayerPart *part, int x, int y, int layer,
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
                if (find_tile_to_harvest(part, left, i, 1, out))
                    return 1;
        if (left != right) {
            if (!right_done)
                for (i = top; i <= bottom; i++)
                    if (find_tile_to_harvest(part, right, i, 0, out))
                        return 1;
            if (!top_done)
                for (i = left + 1; i <= right - 1; i++)
                    if (find_tile_to_harvest(part, i, top, 3, out))
                        return 1;
            if (!bottom_done)
                for (i = left + 1; i <= right - 1; i++)
                    if (find_tile_to_harvest(part, i, bottom, 2, out))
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
extern "C" int __stdcall find_tile_to_harvest(PlayerPart *part, int cell_x, int cell_y, int way,
                                              Position *out)
{
    if (part->player->player_bit & g_unseen_cells[0][cell_y][cell_x])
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

extern "C" int __stdcall has_no_resources_near(int x, int y)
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
static __forceinline void seen_with(PuffSource *effect, HarvesterVehicle *unit)
{
    effect->set_seen_by(unit->players_seeing());
}

// An effect at a point of its mesh, as it faces, in place of the one before
static __forceinline void show_at(HarvesterVehicle *unit, int slot, PuffSource *&effect,
                                  Position &position, Position &point, BYTE *facing)
{
    if (unit->mesh->position_of_slot(slot, unit->heading, &point)) {
        if (effect)
            effect->end_with_last_puff();
        position.x = unit->position.x + point.x;
        position.y = unit->position.y + point.y;
        position.z = unit->position.z + point.z;
        facing[0] = unit->heading + 0x80;
        PuffSource *made = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        made = made ? made->construct() : 0;
        clear(effect, made);
        effect->make_from_entry(unit->entry_values[LOADING_EFFECT]);
        effect->show_to_seers_of_followed();
        seen_with(effect, unit);
        effect->place_at(&position, facing, 1);
        effect->use_second_state();
        effect->follow(unit);
    }
}

void HarvesterVehicle::make_loading_effects()
{
    if (entry_values[LOADING_EFFECT] == -1)
        return;
    Position position(0, 0, 0);
    Position point(0, 0, 0);
    BYTE facing[3];
    facing[0] = 0;
    facing[1] = 0;
    facing[2] = 0;
    show_at(this, 36, loading_effects[0], position, point, facing);
    show_at(this, 37, loading_effects[1], position, point, facing);
}

void HarvesterVehicle::end_loading_effects()
{
    end_effect(loading_effects[0]);
    end_effect(loading_effects[1]);
}

int HarvesterVehicle::has_source_tile()
{
    return harvest_tile.z != 2;
}

void HarvesterVehicle::get_source_tile(Position *tile)
{
    tile->copy(harvest_tile);
}

int HarvesterVehicle::has_target_tile()
{
    return building != 0;
}

void HarvesterVehicle::get_target_tile(Position *tile)
{
    tile->x = building_place.tile_x();
    tile->y = building_place.tile_y();
    tile->z = building_place.layer();
}

// A handler slot's texts, value and flags, as src/scriptunit.cpp has them
static __forceinline LoadedScript *script_of(RunningScript *script)
{
    return script->script.loaded;
}

static __forceinline int has(RunningScript *script, int slot)
{
    return script_of(script)->handlers.elements[slot].function != 0;
}

static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    return has(script, slot)
        ? script_of(script)->present_state_text(slot, script->variables()) : g_empty_wide_text;
}

static __forceinline const WCHAR *text_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->handler_second_name(slot) : g_empty_wide_text;
}

static __forceinline const WCHAR *description_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->handler_description(slot) : g_empty_wide_text;
}

static __forceinline int flag_of(RunningScript *script, int slot, int bit)
{
    return has(script, slot) ? script_of(script)->get_handler_flags(slot) & bit : 0;
}

static __forceinline int value_of(RunningScript *script, int slot)
{
    return has(script, slot) ? script_of(script)->handler_key(slot) : 0;
}

static __forceinline void put(WideText &string, const WCHAR *text)
{
    if (text)
        string.assign(text);
}

void HarvesterVehicle::own_add_script_commands(SelectionCommandArray *commands)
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
            command.has_second_name = text != 0;
            command.units_differ = 0;
            command.is_hidden = second;
            command.works_by_key = first;
            command.command_name.assign(name);
            command.parameter = 0;
            put(command.second_name, text);
            command.key = value;
            put(command.description, description);
            commands->add(command);
        }
    }
}

// --- what the natives ask, by the slots ------------------------------------------

void HarvesterVehicle::own_start_loading()
{
    start_action(ACTION_LOAD);
}

void HarvesterVehicle::own_start_unloading()
{
    start_action(ACTION_UNLOAD);
}

int HarvesterVehicle::own_is_loading()
{
    if (action_state == HARVESTER_COME_DOWN
        || action_state == HARVESTER_LOWER
        || action_state == HARVESTER_LOAD
        || action_state == HARVESTER_LIFT)
        return 1;
    return 0;
}

int HarvesterVehicle::own_is_unloading()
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

int HarvesterVehicle::own_set_harvest_building(Building *building)
{
    if (building)
        return set_unloading_building(building);
    leave(this);
    clear(this->building, g_null_object_harvester);
    return 0;
}

Building *HarvesterVehicle::own_get_harvest_building()
{
    if (building) {
        if (!(building->flags & FLAG_EXISTS)) {
            clear(building, g_null_object_harvester);
            return 0;
        }
        return building;
    }
    return 0;
}

void HarvesterVehicle::own_set_harvest_tile(int x, int y, int layer)
{
    if (is_in_level(x, y, layer)) {
        harvest_tile.x = x;
        harvest_tile.y = y;
        harvest_tile.z = layer;
    }
}

void HarvesterVehicle::own_clear_harvest_tile()
{
    harvest_tile.z = 2;
}

int HarvesterVehicle::own_harvest_place_x()
{
    return building ? building_place.tile_x() : 0;
}

int HarvesterVehicle::own_harvest_place_y()
{
    return building ? building_place.tile_y() : 0;
}

int HarvesterVehicle::own_harvest_place_layer()
{
    return building ? building_place.layer() : 0;
}

int HarvesterVehicle::own_is_harvester_full()
{
    return loads >= entry_values[HARVESTER_LOADS];
}

int HarvesterVehicle::own_has_harvest()
{
    return loads > 0;
}

int HarvesterVehicle::own_find_harvest_tile()
{
    if (find_resources_near(player_part(), position.tile_x(), position.tile_y(), position.layer(),
                            &g_found_harvest_tile))
        return 1;
    g_found_harvest_tile.x = position.tile_x();
    g_found_harvest_tile.y = position.tile_y();
    g_found_harvest_tile.z = position.layer();
    return 0;
}

int HarvesterVehicle::own_found_harvest_x()
{
    return g_found_harvest_tile.x;
}

int HarvesterVehicle::own_found_harvest_y()
{
    return g_found_harvest_tile.y;
}

int HarvesterVehicle::own_found_harvest_layer()
{
    return g_found_harvest_tile.z;
}

Building *HarvesterVehicle::own_nearest_unloading_refinery()
{
    Building *building = nearest_building_of_kind(10);
    if (building && building->entry_values[VALUE_DOCKS] & 0x20)
        return building;
    return 0;
}

Building *HarvesterVehicle::own_nearest_unloading_base()
{
    Building *building = nearest_building_of_kind(11);
    if (building && building->entry_values[VALUE_DOCKS] & 0x20)
        return building;
    return 0;
}

// Whether its script has a name for a command, 6 only while it flies
int HarvesterVehicle::own_has_command(int command)
{
    if (command == 6) {
        const WCHAR *name = name_of(script, command);
        return name && *name && flies();
    }
    return ScriptedUnit::own_has_command(command);
}
