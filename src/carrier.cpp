// The vehicles that carry a load from one building to another
// (CarrierVehicle, src/carrier.h)
#include <windows.h>
#include "carrier.h"
#include "globals.h"
#include "mapfind.h"
#include "player.h"
#include "serial.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_carrier = 0;

// Where own_load_place_x found it would go: the two after it give the rest
extern "C" Position g_place_to_go;

// action_state. It turns to the place, waits until the building has a load for
// it (or room for one), reaches there with its mount, and draws back; a new
// action may come at any time, and is begun once it has drawn back
enum CarrierState {
    CARRIER_IDLE = 0,
    CARRIER_TURN_TO_TAKE = 0x19,
    CARRIER_END_TURN_TO_TAKE = 0x1a,    // given up: only the turn is ended
    CARRIER_WAIT_TO_TAKE = 0x1b,
    CARRIER_REACH_TO_TAKE = 0x1c,
    CARRIER_TAKE = 0x1d,
    CARRIER_DRAW_BACK_TAKING = 0x1e,
    CARRIER_DRAW_BACK_TAKING_THEN_TAKE = 0x1f,
    CARRIER_DRAW_BACK_TAKING_THEN_GIVE = 0x20,
    CARRIER_TURN_TO_GIVE = 0x21,
    CARRIER_END_TURN_TO_GIVE = 0x22,
    CARRIER_WAIT_TO_GIVE = 0x23,
    CARRIER_REACH_TO_GIVE = 0x24,
    CARRIER_GIVE = 0x25,
    CARRIER_DRAW_BACK_GIVING = 0x26,
    CARRIER_DRAW_BACK_GIVING_THEN_TAKE = 0x27,
    CARRIER_DRAW_BACK_GIVING_THEN_GIVE = 0x28,
    CARRIER_END_WAIT = 0x29
};

// field_19c: where it takes from
enum CarrierSource {
    TAKES_FROM_BUILDING = 1,
    TAKES_FROM_GROUND = 2
};

// Whether a thing on the ground is one that can be taken: its values' bit 5
static __forceinline int is_load(CountedObject *const &object)
{
    return IS_A(object, OBJECT_SCENERY)
        && ((MapObject *)object)->entry_values[0x54 / 4] & 0x20;
}

// Whether a mount is one that carries
static __forceinline int is_carrying(MapObject *mount)
{
    return (mount->class_bits() & 0x402) == 0x402;
}

// Whether two positions are on the same tile, in the same layer
static __forceinline int same_tile(const Position &a, const Position &b)
{
    return (WORD)high_byte(a.x) == (WORD)high_byte(b.x)
        && (WORD)high_byte(a.y) == (WORD)high_byte(b.y)
        && ((a.z ^ b.z) & 0xe000) == 0;
}

// Whether a held building is still there; forgotten if it isn't
static __forceinline int is_there(Building *building)
{
    return building && building->flags & FLAG_EXISTS;
}

// Whether a building has a place for carriers
static __forceinline int has_dock(Building *building)
{
    return building->entry_values[VALUE_DOCKS] & 0x11;
}

__forceinline void CarrierVehicle::unreserve()
{
    if (has_reserved) {
        if (reserved_building)
            reserved_building->give_up_reservation();
        clear(reserved_building, g_null_object_carrier);
        has_reserved = 0;
    }
}

__forceinline void CarrierVehicle::reserve(Building *const &building)
{
    unreserve();
    Building *old = reserved_building;
    reserved_building = building;
    if (building)
        ++building->references;
    let_go(old);
    reserved_building->reserve();
    has_reserved = 1;
}

// --- made, let go of, saved ---------------------------------------------------

CarrierVehicle *CarrierVehicle::construct()
{
    Vehicle::construct();
    carrying_mount = 0;
    source_tile.copy(Position(0, 0, 0));
    source_building = 0;
    source_place.copy(Position(0, 0, 0));
    receiving_building = 0;
    receiving_place.copy(Position(0, 0, 0));
    reserved_building = 0;
    set_vftable(this, &vftable);
    weapon_flags |= 4;
    source_kind = 0;
    has_reserved = 0;
    return this;
}

CarrierVehicle *CarrierVehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(reserved_building);
    let_go(receiving_building);
    let_go(source_building);
    let_go(carrying_mount);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int CarrierVehicle::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_object(stream, carrying_mount);
    read_value(stream, source_kind);
    read_position(stream, source_tile);
    read_object(stream, source_building);
    read_position(stream, source_place);
    read_object(stream, receiving_building);
    read_position(stream, receiving_place);
    read_value(stream, has_reserved);
    read_object(stream, reserved_building);
    read_value(stream, standing_heading);
    read_value(stream, standing_height);
    return 1;
}

int CarrierVehicle::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    stream->write_object(carrying_mount);
    write_value(stream, source_kind);
    write_position(stream, source_tile);
    stream->write_object(source_building);
    write_position(stream, source_place);
    stream->write_object(receiving_building);
    write_position(stream, receiving_place);
    write_value(stream, has_reserved);
    stream->write_object(reserved_building);
    write_value(stream, standing_heading);
    write_value(stream, standing_height);
    return 1;
}

void CarrierVehicle::own_release_all()
{
    clear(source_building, g_null_object_carrier);
    clear(receiving_building, g_null_object_carrier);
    if (reserved_building) {
        reserved_building->give_up_reservation();
        clear(reserved_building, g_null_object_carrier);
    }
    has_reserved = 0;
    Vehicle::own_release_all();
}

void CarrierVehicle::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    if (source_building && source_building->player_part()->get_level() == level) {
        clear(source_building, g_null_object_carrier);
    }
    if (receiving_building && receiving_building->player_part()->get_level() == level) {
        clear(receiving_building, g_null_object_carrier);
    }
    if (reserved_building && reserved_building->player_part()->get_level() == level) {
        reserved_building->give_up_reservation();
        clear(reserved_building, g_null_object_carrier);
    }
}

void CarrierVehicle::own_leave_map(int how)
{
    if (has_reserved) {
        if (reserved_building) {
            reserved_building->give_up_reservation();
            clear(reserved_building, g_null_object_carrier);
        }
        has_reserved = 0;
    }
    Vehicle::own_leave_map(how);
}

void CarrierVehicle::own_after_set_up()
{
    find_carrying_mount();
    ScriptedUnit::own_after_set_up();
}

void CarrierVehicle::find_carrying_mount()
{
    for (int i = 0; i < 4; i++) {
        MapObject *mount = child(i);
        if (mount && (is_carrying(mount) || (mount = mount->child(i)) != 0 && is_carrying(mount))) {
            WorkingMount *old = carrying_mount;
            carrying_mount = (WorkingMount *)mount;
            ++mount->references;
            let_go(old);
            return;
        }
    }
}

// --- its action ---------------------------------------------------------------

void CarrierVehicle::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
    cursors->cursors.cursor_by_target[0x94 / 4] = 5;
    cursors->cursors.cursor_by_target[0x98 / 4] = 5;
    cursors->cursors.cursor_by_target[0xf0 / 4] = 6;
    cursors->cursors.cursor_by_target[0xa4 / 4] = 7;
    cursors->cursors.cursor_by_target[0xa8 / 4] = 7;
    cursors->cursors.cursor_by_target[0xbc / 4] = 7;
    cursors->cursors.cursor_by_target[0xc0 / 4] = 7;
}

void CarrierVehicle::own_change_player(PlayerPart *part, int given)
{
    if (!player_part()->is_friend(part)) {
        give_up_action(1);
        clear(source_building, g_null_object_carrier);
        clear(receiving_building, g_null_object_carrier);
    }
    Vehicle::own_change_player(part, given);
}

// Nothing under way any more, and the action done
static __forceinline void end_action(CarrierVehicle *carrier)
{
    carrier->set_gives_way(1);
    carrier->set_action_state(CARRIER_IDLE);
}

// A tick of the turn it began in place: whether it still turns
static __forceinline int still_turns(CarrierVehicle *carrier)
{
    if (carrier->tick_move())
        return 1;
    if (carrier->flies()) {
        carrier->forget_height_to_keep();
        carrier->set_gives_way(0);
    }
    return 0;
}

// It stands right: at a building it waits for a load, on the ground it reaches
// for what lies there, if that's still there
static __forceinline void begin_taking(CarrierVehicle *carrier)
{
    if (carrier->source_kind == TAKES_FROM_BUILDING) {
        carrier->set_action_state(CARRIER_WAIT_TO_TAKE);
        return;
    }
    Held<CountedObject> found(0, 0);
    first_object_on(carrier->source_tile.x, carrier->source_tile.y, carrier->source_tile.z, &found.object);
    if (found.object && is_load(found.object)) {
        carrier->carrying_mount->begin_reaching_out();
        carrier->set_action_state(CARRIER_REACH_TO_TAKE);
    } else {
        end_action(carrier);
    }
}

static __forceinline void wait_for_load(CarrierVehicle *carrier)
{
    if (!is_there(carrier->source_building)) {
        clear(carrier->source_building, g_null_object_carrier);
        end_action(carrier);
    } else if (carrier->source_building->has_load_to_take()) {
        carrier->reserve(carrier->source_building);
        carrier->carrying_mount->begin_reaching_out();
        carrier->set_action_state(CARRIER_REACH_TO_TAKE);
    } else {
        carrier->set_action_state(CARRIER_WAIT_TO_TAKE);
    }
}

// The load into its mount, from the building or off the ground
static __forceinline void take_load(CarrierVehicle *carrier)
{
    if (carrier->source_kind == TAKES_FROM_BUILDING) {
        carrier->unreserve();
        if (is_there(carrier->source_building)) {
            Held<MapObject> load(carrier->source_building->take_load_out().object);
            if (load.object)
                carrier->carrying_mount->put_load_on(load.object);
        }
        carrier->source_kind = 0;
    } else {
        Held<CountedObject> found(0, 0);
        first_object_on(carrier->source_tile.x, carrier->source_tile.y, carrier->source_tile.z,
                        &found.object);
        if (found.object && is_load(found.object)) {
            ((MapObject *)found.object)->leave_map(0);
            carrier->carrying_mount->put_load_on((MapObject *)found.object);
        }
        carrier->source_kind = 0;
    }
    carrier->carrying_mount->begin_drawing_load_back();
    carrier->set_action_state(CARRIER_DRAW_BACK_TAKING);
}

static __forceinline void wait_for_room(CarrierVehicle *carrier)
{
    if (!is_there(carrier->receiving_building)) {
        clear(carrier->receiving_building, g_null_object_carrier);
        end_action(carrier);
    } else if (carrier->receiving_building->has_room_for_load()) {
        carrier->reserve(carrier->receiving_building);
        carrier->carrying_mount->begin_reaching_out_with_load();
        carrier->set_action_state(CARRIER_REACH_TO_GIVE);
    } else {
        carrier->set_action_state(CARRIER_WAIT_TO_GIVE);
    }
}

static __forceinline void give_load(CarrierVehicle *carrier)
{
    carrier->unreserve();
    if (is_there(carrier->receiving_building)) {
        Held<MapObject> load(carrier->carrying_mount->take_load_off().object);
        carrier->receiving_building->put_load_in(load.object);
    }
    carrier->carrying_mount->begin_drawing_back_empty();
    carrier->set_action_state(CARRIER_DRAW_BACK_GIVING);
}

// Its mount is back: done, or the turn for the action that came meanwhile. done: the
// state that's done after it, the one after that takes
static __forceinline void end_drawing_back(CarrierVehicle *carrier, int done)
{
    carrier->unreserve();
    if (carrier->action_state == done) {
        end_action(carrier);
    } else if (carrier->action_state == done + 1) {
        carrier->turn_in_place(carrier->standing_heading, carrier->standing_height);
        carrier->set_action_state(CARRIER_TURN_TO_TAKE);
    } else {
        carrier->turn_in_place(carrier->standing_heading, carrier->standing_height);
        carrier->set_action_state(CARRIER_TURN_TO_GIVE);
    }
}

int CarrierVehicle::tick_action()
{
    if (own_carry_out_action())
        return 1;
    switch (action_state) {
    case CARRIER_TURN_TO_TAKE:
    case CARRIER_END_TURN_TO_TAKE:
        if (still_turns(this))
            return 1;
        // Looked up again: the end of the turn may have changed it
        if (action_state == CARRIER_TURN_TO_TAKE)
            begin_taking(this);
        else {
            unreserve();
            end_action(this);
        }
        return 1;
    case CARRIER_WAIT_TO_TAKE:
        wait_for_load(this);
        return 1;
    case CARRIER_REACH_TO_TAKE:
        if (!carrying_mount->play_forward())
            set_action_state(CARRIER_TAKE);
        return 1;
    case CARRIER_TAKE:
        ::take_load(this);
        return 1;
    case CARRIER_DRAW_BACK_TAKING:
    case CARRIER_DRAW_BACK_TAKING_THEN_TAKE:
    case CARRIER_DRAW_BACK_TAKING_THEN_GIVE:
        if (!carrying_mount->play_forward())
            end_drawing_back(this, CARRIER_DRAW_BACK_TAKING);
        return 1;

    case CARRIER_TURN_TO_GIVE:
    case CARRIER_END_TURN_TO_GIVE:
        if (still_turns(this))
            return 1;
        if (action_state == CARRIER_TURN_TO_GIVE)
            set_action_state(CARRIER_WAIT_TO_GIVE);
        else {
            unreserve();
            end_action(this);
        }
        return 1;
    case CARRIER_WAIT_TO_GIVE:
        wait_for_room(this);
        return 1;
    case CARRIER_REACH_TO_GIVE:
        if (!carrying_mount->play_backward())
            set_action_state(CARRIER_GIVE);
        return 1;
    case CARRIER_GIVE:
        give_load(this);
        return 1;
    case CARRIER_DRAW_BACK_GIVING:
    case CARRIER_DRAW_BACK_GIVING_THEN_TAKE:
    case CARRIER_DRAW_BACK_GIVING_THEN_GIVE:
        if (!carrying_mount->play_backward())
            end_drawing_back(this, CARRIER_DRAW_BACK_GIVING);
        return 1;

    case CARRIER_END_WAIT:
        unreserve();
        end_action(this);
        return 1;
    }
    return 0;
}

void CarrierVehicle::own_take_up_action()
{
    int asked = asked_action.action;
    if (asked >= 0x10 && asked <= 0x12) {
        if (action_state == CARRIER_IDLE
            || (action_state > CARRIER_TURN_TO_TAKE - 1 && action_state <= CARRIER_END_WAIT)) {
            take_up_carrying();
            return;
        }
    } else if (action_state >= CARRIER_TURN_TO_TAKE && action_state <= CARRIER_END_WAIT) {
        give_up_action(0);
        return;
    }
    Vehicle::own_take_up_action();
}

// Back out of it, or with nothing under way, done
__forceinline void CarrierVehicle::turn_back()
{
    if (takes()) {
        carrying_mount->begin_drawing_load_back();
        set_gives_way(0);
        set_state(CARRIER_DRAW_BACK_TAKING);
    } else if (gives()) {
        carrying_mount->begin_drawing_back_empty();
        set_gives_way(0);
        set_state(CARRIER_DRAW_BACK_GIVING);
    } else {
        set_gives_way(1);
        set_state(CARRIER_IDLE);
    }
}

void CarrierVehicle::take_up_carrying()
{
    UnitAction action;
    action.action_object.object = 0;
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_carrier);
    switch (action.action) {
    case 0x12:
        unreserve();
        if (is_at_load(action.x, action.y, action.z, &standing_heading, &standing_height)) {
            source_kind = TAKES_FROM_GROUND;
            source_tile.x = action.x;
            source_tile.y = action.y;
            source_tile.z = action.z;
            if (takes()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_load_back();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_TAKE);
            } else if (gives()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_back_empty();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_TAKE);
            } else {
                if (!flies())
                    set_gives_way(0);
                turn_in_place(standing_heading, standing_height);
                set_state(CARRIER_TURN_TO_TAKE);
            }
        } else {
            turn_back();
        }
        break;
    case 0x11:
        unreserve();
        if (!is_there(receiving_building))
            clear(receiving_building, g_null_object_carrier);
        if (carrying_mount->carries_load()
            && is_at_dock(receiving_building, &standing_heading, &standing_height)) {
            if (takes()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_load_back();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_GIVE);
            } else if (gives()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_back_empty();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_GIVE);
            } else {
                if (!flies())
                    set_gives_way(0);
                turn_in_place(standing_heading, standing_height);
                set_state(CARRIER_TURN_TO_GIVE);
            }
        } else {
            turn_back();
        }
        break;
    case 0x10:
        unreserve();
        if (!is_there(source_building))
            clear(source_building, g_null_object_carrier);
        if (!carrying_mount->carries_load()
            && is_at_dock(source_building, &standing_heading, &standing_height)) {
            source_kind = TAKES_FROM_BUILDING;
            if (takes()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_load_back();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_TAKE);
            } else if (gives()) {
                set_gives_way(0);
                carrying_mount->begin_drawing_back_empty();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_TAKE);
            } else {
                if (!flies())
                    set_gives_way(0);
                turn_in_place(standing_heading, standing_height);
                set_state(CARRIER_TURN_TO_TAKE);
            }
        } else {
            turn_back();
        }
        break;
    }
    let_go(action.action_object.object);
}

void CarrierVehicle::give_up_action(int)
{
    unreserve();
    switch (action_state) {
    case CARRIER_TURN_TO_TAKE:
        set_state(CARRIER_END_TURN_TO_TAKE);
        break;
    case CARRIER_REACH_TO_TAKE:
    case CARRIER_TAKE:
        carrying_mount->begin_drawing_load_back();
    case CARRIER_DRAW_BACK_TAKING_THEN_TAKE:
    case CARRIER_DRAW_BACK_TAKING_THEN_GIVE:
        set_state(CARRIER_DRAW_BACK_TAKING);
        break;
    case CARRIER_TURN_TO_GIVE:
        set_state(CARRIER_END_TURN_TO_GIVE);
        break;
    case CARRIER_REACH_TO_GIVE:
    case CARRIER_GIVE:
        carrying_mount->begin_drawing_back_empty();
    case CARRIER_DRAW_BACK_GIVING_THEN_TAKE:
    case CARRIER_DRAW_BACK_GIVING_THEN_GIVE:
        set_state(CARRIER_DRAW_BACK_GIVING);
        break;
    case CARRIER_WAIT_TO_TAKE:
    case CARRIER_WAIT_TO_GIVE:
        set_state(CARRIER_END_WAIT);
        break;
    }
}

void CarrierVehicle::own_stop_action()
{
    Vehicle::own_stop_action();
    give_up_action(1);
    clear(source_building, g_null_object_carrier);
    clear(receiving_building, g_null_object_carrier);
    clear(reserved_building, g_null_object_carrier);
}

int CarrierVehicle::is_at_dock(Building *building, BYTE *angle, WORD *height)
{
    if (building) {
        Position point(0, 0, 0);
        int direction;
        if (flies()) {
            building->get_loading_point(&point, &direction, 2);
            if (same_tile(position, point)) {
                *height = point.z;
                *angle = (BYTE)direction;
                return 1;
            }
        } else {
            building->get_loading_point(&point, &direction, 0);
            if (same_tile(position, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
            building->get_loading_point(&point, &direction, 1);
            if (same_tile(position, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
        }
    }
    return 0;
}

int CarrierVehicle::is_at_load(int x, int y, int z, BYTE *angle, WORD *height)
{
    Held<CountedObject> found(0, 0);
    first_object_on(x, y, z, &found.object);
    if (found.object && ::is_load(found.object)) {
        int facing;
        int up;
        if (((Scenery *)found.object)->is_docking_place(&position, flies(), &facing, &up)) {
            *height = (WORD)up;
            *angle = (BYTE)facing;
            return 1;
        }
    }
    return 0;
}

int CarrierVehicle::set_source_building_called(Building *building)
{
    int direction;
    if (source_building != building) {
        if (IS_A(building, OBJECT_BUILDING)
            && (building->building_kind == BUILDING_MINE
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && has_dock(building)
            && building->player_part() && player_part()->is_friend(building->player_part())) {
            hold(source_building, building);
            source_building->next_exit_point(&source_place, &direction, flies() ? 2 : -1);
            if (action_state == CARRIER_TURN_TO_TAKE) {
                set_state(CARRIER_END_TURN_TO_TAKE);
            } else if (takes()) {
                carrying_mount->begin_drawing_load_back();
                set_state(CARRIER_DRAW_BACK_TAKING);
            }
            return 1;
        }
        return 0;
    }
    source_building->next_exit_point(&source_place, &direction, flies() ? 2 : -1);
    return 1;
}

int CarrierVehicle::set_receiving_building_called(Building *building)
{
    int direction;
    if (receiving_building != building) {
        if (IS_A(building, OBJECT_BUILDING)
            && (building->building_kind == BUILDING_REFINERY
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && has_dock(building)
            && building->player_part() && player_part()->is_friend(building->player_part())) {
            hold(receiving_building, building);
            receiving_building->next_exit_point(&receiving_place, &direction, flies() ? 2 : -1);
            if (action_state == CARRIER_TURN_TO_GIVE) {
                set_state(CARRIER_END_TURN_TO_GIVE);
            } else if (gives()) {
                carrying_mount->begin_drawing_load_back();
                set_state(CARRIER_DRAW_BACK_TAKING);
            }
            return 1;
        }
        return 0;
    }
    receiving_building->next_exit_point(&receiving_place, &direction, flies() ? 2 : -1);
    return 1;
}

// --- what a script asks of it -------------------------------------------------

int CarrierVehicle::own_has_source_building()
{
    return source_building != 0;
}

void CarrierVehicle::get_source_tile(Position *out)
{
    out->x = high_byte(source_place.x);
    out->y = high_byte(source_place.y);
    out->z = source_place.z >> 13;
}

int CarrierVehicle::has_target_tile()
{
    return receiving_building != 0;
}

void CarrierVehicle::get_target_tile(Position *out)
{
    out->x = high_byte(receiving_place.x);
    out->y = high_byte(receiving_place.y);
    out->z = receiving_place.z >> 13;
}

void CarrierVehicle::own_take_load()
{
    start_action(0x10);
}

void CarrierVehicle::own_deliver_load()
{
    start_action(0x11);
}

void CarrierVehicle::own_take_load_at_tile(int x, int y, int z)
{
    if (is_in_level(x, y, z))
        start_action_at_point(0x12, x, y, z);
}

int CarrierVehicle::own_is_taking_load()
{
    return action_state == CARRIER_DRAW_BACK_TAKING_THEN_TAKE
        || action_state == CARRIER_DRAW_BACK_GIVING_THEN_TAKE
        || action_state == CARRIER_TURN_TO_TAKE
        || action_state == CARRIER_END_TURN_TO_TAKE
        || action_state == CARRIER_WAIT_TO_TAKE
        || action_state == CARRIER_REACH_TO_TAKE
        || action_state == CARRIER_TAKE
        || action_state == CARRIER_DRAW_BACK_TAKING;
}

int CarrierVehicle::own_is_delivering_load()
{
    return action_state == CARRIER_DRAW_BACK_TAKING_THEN_GIVE
        || action_state == CARRIER_DRAW_BACK_GIVING_THEN_GIVE
        || action_state == CARRIER_TURN_TO_GIVE
        || action_state == CARRIER_END_TURN_TO_GIVE
        || action_state == CARRIER_WAIT_TO_GIVE
        || action_state == CARRIER_REACH_TO_GIVE
        || action_state == CARRIER_GIVE
        || action_state == CARRIER_DRAW_BACK_GIVING;
}

int CarrierVehicle::own_carries_load()
{
    return carrying_mount->carries_load();
}

int CarrierVehicle::own_set_source_building(Building *building)
{
    if (building)
        return set_source_building_called(building);
    clear(source_building, g_null_object_carrier);
    return 0;
}

Building *CarrierVehicle::own_get_source_building()
{
    if (source_building) {
        if (source_building->flags & FLAG_EXISTS)
            return source_building;
        clear(source_building, g_null_object_carrier);
    }
    return 0;
}

int CarrierVehicle::own_source_place_x()
{
    if (source_building)
        return high_byte(source_place.x);
    return 0;
}

int CarrierVehicle::own_source_place_y()
{
    if (source_building)
        return high_byte(source_place.y);
    return 0;
}

int CarrierVehicle::own_source_place_layer()
{
    if (source_building)
        return source_place.z >> 13;
    return 0;
}

int CarrierVehicle::own_set_receiving_building(Building *building)
{
    if (building)
        return set_receiving_building_called(building);
    clear(receiving_building, g_null_object_carrier);
    return 0;
}

Building *CarrierVehicle::own_get_receiving_building()
{
    if (receiving_building) {
        if (receiving_building->flags & FLAG_EXISTS)
            return receiving_building;
        clear(receiving_building, g_null_object_carrier);
    }
    return 0;
}

int CarrierVehicle::own_receiving_place_x()
{
    if (receiving_building)
        return high_byte(receiving_place.x);
    return 0;
}

int CarrierVehicle::own_receiving_place_y()
{
    if (receiving_building)
        return high_byte(receiving_place.y);
    return 0;
}

int CarrierVehicle::own_receiving_place_layer()
{
    if (receiving_building)
        return receiving_place.z >> 13;
    return 0;
}

int CarrierVehicle::own_load_place_x(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        Held<CountedObject> found(0, 0);
        first_object_on(x, y, z, &found.object);
        if (found.object && ::is_load(found.object)) {
            int facing;
            ((Scenery *)found.object)->docking_way_out(&g_place_to_go, flies(), &facing);
            return high_byte(g_place_to_go.x);
        }
    }
    return 0;
}

int CarrierVehicle::own_load_place_y(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return high_byte(g_place_to_go.y);
}

int CarrierVehicle::own_load_place_layer(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return g_place_to_go.z >> 13;
}

Building *CarrierVehicle::own_nearest_mine()
{
    Building *building = nearest_building_of_kind(9);
    return building && has_dock(building) ? building : 0;
}

Building *CarrierVehicle::own_nearest_refinery()
{
    Building *building = nearest_building_of_kind(10);
    return building && has_dock(building) ? building : 0;
}

Building *CarrierVehicle::own_nearest_transport_base()
{
    Building *building = nearest_building_of_kind(11);
    return building && has_dock(building) ? building : 0;
}

CountedObject *CarrierVehicle::own_find_nearest_load()
{
    return nearest_thing_to_take(sight_range());
}

// --- the mount it carries with -------------------------------------------------

Held<MapObject> WorkingMount::take_load_off()
{
    if (mounted_object(0)) {
        Held<MapObject> load(mounted_object(0));
        unmount_object(0);
        return load;
    }
    return Held<MapObject>(g_null_object_carrier, 0);
}

void WorkingMount::put_load_on(MapObject *load)
{
    load->heading = 0;
    mount_object(load, 0);
}

// An action copied, its object held
UnitAction &UnitAction::copy(const UnitAction &other)
{
    action = other.action;
    x = other.x;
    y = other.y;
    z = other.z;
    field_8 = other.field_8;
    field_a = other.field_a;
    field_c = other.field_c;
    value = other.value;
    hold(action_object.object, other.action_object.object);
    return *this;
}
