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

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const DAT_0072de04 = 0;

// Where slot 225 (0x45bc10) found it would go, which slots 226 and 227 give
extern "C" Position DAT_0075f368;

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
    return building && building->flags & 2;
}

// Whether a building loads or is loaded: its values' +0xf4
static __forceinline int has_dock(Building *building)
{
    return building->entry_values[0xf4 / 4] & 0x11;
}

__forceinline void CarrierVehicle::unreserve()
{
    if (field_1bc) {
        if (field_1c0)
            field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
        field_1bc = 0;
    }
}

__forceinline void CarrierVehicle::reserve(Building *const &building)
{
    unreserve();
    Building *old = field_1c0;
    field_1c0 = building;
    if (building)
        ++building->references;
    let_go(old);
    field_1c0->FUN_00423820();
    field_1bc = 1;
}

// --- made, let go of, saved ---------------------------------------------------

CarrierVehicle *CarrierVehicle::construct()
{
    Vehicle::construct();
    carrying_mount = 0;
    field_19e.copy(Position(0, 0, 0));
    field_1a4 = 0;
    field_1a8.copy(Position(0, 0, 0));
    field_1b0 = 0;
    field_1b4.copy(Position(0, 0, 0));
    field_1c0 = 0;
    set_vftable(this, &vftable);
    field_c2 |= 4;
    field_19c = 0;
    field_1bc = 0;
    return this;
}

CarrierVehicle *CarrierVehicle::FUN_00459410(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_1c0);
    let_go(field_1b0);
    let_go(field_1a4);
    let_go(carrying_mount);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int CarrierVehicle::FUN_004594f0(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, carrying_mount);
    read_value(stream, field_19c);
    read_position(stream, field_19e);
    read_object(stream, field_1a4);
    read_position(stream, field_1a8);
    read_object(stream, field_1b0);
    read_position(stream, field_1b4);
    read_value(stream, field_1bc);
    read_object(stream, field_1c0);
    read_value(stream, field_1c4);
    read_value(stream, field_1c6);
    return 1;
}

int CarrierVehicle::FUN_004596b0(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->write_object(carrying_mount);
    write_value(stream, field_19c);
    write_position(stream, field_19e);
    stream->write_object(field_1a4);
    write_position(stream, field_1a8);
    stream->write_object(field_1b0);
    write_position(stream, field_1b4);
    write_value(stream, field_1bc);
    stream->write_object(field_1c0);
    write_value(stream, field_1c4);
    write_value(stream, field_1c6);
    return 1;
}

void CarrierVehicle::FUN_004597c0()
{
    clear(field_1a4, DAT_0072de04);
    clear(field_1b0, DAT_0072de04);
    if (field_1c0) {
        field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
    }
    field_1bc = 0;
    FUN_004a6ef0();
}

void CarrierVehicle::FUN_004598a0(Level *level)
{
    FUN_004a6f70(level);
    if (field_1a4 && field_1a4->player_part()->get_level() == level) {
        clear(field_1a4, DAT_0072de04);
    }
    if (field_1b0 && field_1b0->player_part()->get_level() == level) {
        clear(field_1b0, DAT_0072de04);
    }
    if (field_1c0 && field_1c0->player_part()->get_level() == level) {
        field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
    }
}

void CarrierVehicle::FUN_004599d0(int a)
{
    if (field_1bc) {
        if (field_1c0) {
            field_1c0->FUN_00423840();
            clear(field_1c0, DAT_0072de04);
        }
        field_1bc = 0;
    }
    FUN_004a6000(a);
}

void CarrierVehicle::FUN_00459a50()
{
    FUN_00459a70();
    FUN_005358a0();
}

void CarrierVehicle::FUN_00459a70()
{
    for (int i = 0; i < 4; i++) {
        MapObject *mount = child(i);
        if (mount && (is_carrying(mount) || (mount = mount->child(i)) != 0 && is_carrying(mount))) {
            Class_0072e3d8 *old = carrying_mount;
            carrying_mount = (Class_0072e3d8 *)mount;
            ++mount->references;
            let_go(old);
            return;
        }
    }
}

// --- its action ---------------------------------------------------------------

void CarrierVehicle::FUN_00459b40(Class_0072eaac *cursors)
{
    FUN_004a9160(cursors);
    cursors->field_4.field_0[0x94 / 4] = 5;
    cursors->field_4.field_0[0x98 / 4] = 5;
    cursors->field_4.field_0[0xf0 / 4] = 6;
    cursors->field_4.field_0[0xa4 / 4] = 7;
    cursors->field_4.field_0[0xa8 / 4] = 7;
    cursors->field_4.field_0[0xbc / 4] = 7;
    cursors->field_4.field_0[0xc0 / 4] = 7;
}

void CarrierVehicle::FUN_00459b80(PlayerPart *part, int b)
{
    if (!player_part()->is_friend(part)) {
        FUN_0045ada0(1);
        clear(field_1a4, DAT_0072de04);
        clear(field_1b0, DAT_0072de04);
    }
    FUN_004a7e20(part, b);
}

// Nothing under way any more, and the action done
static __forceinline void end_action(CarrierVehicle *carrier)
{
    carrier->set_done(1);
    carrier->set_action_state(CARRIER_IDLE);
}

// A tick of the turn it began in place: whether it still turns
static __forceinline int still_turns(CarrierVehicle *carrier)
{
    if (carrier->FUN_004a90d0())
        return 1;
    if (carrier->flies()) {
        carrier->FUN_004a9150();
        carrier->set_done(0);
    }
    return 0;
}

// It stands right: at a building it waits for a load, on the ground it reaches
// for what lies there, if that's still there
static __forceinline void begin_taking(CarrierVehicle *carrier)
{
    if (carrier->field_19c == TAKES_FROM_BUILDING) {
        carrier->set_action_state(CARRIER_WAIT_TO_TAKE);
        return;
    }
    Held<CountedObject> found(0, 0);
    FUN_00549010(carrier->field_19e.x, carrier->field_19e.y, carrier->field_19e.z, &found.object);
    if (found.object && is_load(found.object)) {
        carrier->carrying_mount->FUN_0045bfc0();
        carrier->set_action_state(CARRIER_REACH_TO_TAKE);
    } else {
        end_action(carrier);
    }
}

static __forceinline void wait_for_load(CarrierVehicle *carrier)
{
    if (!is_there(carrier->field_1a4)) {
        clear(carrier->field_1a4, DAT_0072de04);
        end_action(carrier);
    } else if (carrier->field_1a4->FUN_004236e0()) {
        carrier->reserve(carrier->field_1a4);
        carrier->carrying_mount->FUN_0045bfc0();
        carrier->set_action_state(CARRIER_REACH_TO_TAKE);
    } else {
        carrier->set_action_state(CARRIER_WAIT_TO_TAKE);
    }
}

// The load into its mount, from the building or off the ground
static __forceinline void take_load(CarrierVehicle *carrier)
{
    if (carrier->field_19c == TAKES_FROM_BUILDING) {
        carrier->unreserve();
        if (is_there(carrier->field_1a4)) {
            Held<MapObject> load(carrier->field_1a4->FUN_00423670().object);
            if (load.object)
                carrier->carrying_mount->FUN_0045c1c0(load.object);
        }
        carrier->field_19c = 0;
    } else {
        Held<CountedObject> found(0, 0);
        FUN_00549010(carrier->field_19e.x, carrier->field_19e.y, carrier->field_19e.z, &found.object);
        if (found.object && is_load(found.object)) {
            ((MapObject *)found.object)->FUN_00476a20(0);
            carrier->carrying_mount->FUN_0045c1c0((MapObject *)found.object);
        }
        carrier->field_19c = 0;
    }
    carrier->carrying_mount->FUN_0045c000();
    carrier->set_action_state(CARRIER_DRAW_BACK_TAKING);
}

static __forceinline void wait_for_room(CarrierVehicle *carrier)
{
    if (!is_there(carrier->field_1b0)) {
        clear(carrier->field_1b0, DAT_0072de04);
        end_action(carrier);
    } else if (carrier->field_1b0->FUN_004237e0()) {
        carrier->reserve(carrier->field_1b0);
        carrier->carrying_mount->FUN_0045c070();
        carrier->set_action_state(CARRIER_REACH_TO_GIVE);
    } else {
        carrier->set_action_state(CARRIER_WAIT_TO_GIVE);
    }
}

static __forceinline void give_load(CarrierVehicle *carrier)
{
    carrier->unreserve();
    if (is_there(carrier->field_1b0)) {
        Held<MapObject> load(carrier->carrying_mount->FUN_0045c140().object);
        carrier->field_1b0->FUN_004237b0(load.object);
    }
    carrier->carrying_mount->FUN_0045c0b0();
    carrier->set_action_state(CARRIER_DRAW_BACK_GIVING);
}

// Its mount is back: done, or the turn for the action that came meanwhile
static __forceinline void end_drawing_back(CarrierVehicle *carrier)
{
    carrier->unreserve();
    switch (carrier->action_state) {
    case CARRIER_DRAW_BACK_TAKING:
    case CARRIER_DRAW_BACK_GIVING:
        end_action(carrier);
        break;
    case CARRIER_DRAW_BACK_TAKING_THEN_TAKE:
    case CARRIER_DRAW_BACK_GIVING_THEN_TAKE:
        carrier->turn_in_place(carrier->field_1c4, carrier->field_1c6);
        carrier->set_action_state(CARRIER_TURN_TO_TAKE);
        break;
    default:
        carrier->turn_in_place(carrier->field_1c4, carrier->field_1c6);
        carrier->set_action_state(CARRIER_TURN_TO_GIVE);
        break;
    }
}

int CarrierVehicle::tick_action()
{
    if (FUN_004a7ef0())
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
        if (!carrying_mount->FUN_0045c030())
            set_action_state(CARRIER_TAKE);
        return 1;
    case CARRIER_TAKE:
        take_load(this);
        return 1;
    case CARRIER_DRAW_BACK_TAKING:
    case CARRIER_DRAW_BACK_TAKING_THEN_TAKE:
    case CARRIER_DRAW_BACK_TAKING_THEN_GIVE:
        if (!carrying_mount->FUN_0045c030())
            end_drawing_back(this);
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
        if (!carrying_mount->FUN_0045c0e0())
            set_action_state(CARRIER_GIVE);
        return 1;
    case CARRIER_GIVE:
        give_load(this);
        return 1;
    case CARRIER_DRAW_BACK_GIVING:
    case CARRIER_DRAW_BACK_GIVING_THEN_TAKE:
    case CARRIER_DRAW_BACK_GIVING_THEN_GIVE:
        if (!carrying_mount->FUN_0045c0e0())
            end_drawing_back(this);
        return 1;

    case CARRIER_END_WAIT:
        unreserve();
        end_action(this);
        return 1;
    }
    return 0;
}

void CarrierVehicle::FUN_0045a720()
{
    int asked = asked_action.action;
    if (asked >= 0x10 && asked <= 0x12) {
        if (action_state == CARRIER_IDLE
            || (action_state > CARRIER_TURN_TO_TAKE - 1 && action_state <= CARRIER_END_WAIT)) {
            FUN_0045a770();
            return;
        }
    } else if (action_state >= CARRIER_TURN_TO_TAKE && action_state <= CARRIER_END_WAIT) {
        FUN_0045ada0(0);
        return;
    }
    FUN_004a8980();
}

// Back out of it, or with nothing under way, done
__forceinline void CarrierVehicle::turn_back()
{
    if (takes()) {
        carrying_mount->FUN_0045c000();
        set_done(0);
        set_state(CARRIER_DRAW_BACK_TAKING);
    } else if (gives()) {
        carrying_mount->FUN_0045c0b0();
        set_done(0);
        set_state(CARRIER_DRAW_BACK_GIVING);
    } else {
        set_done(1);
        set_state(CARRIER_IDLE);
    }
}

void CarrierVehicle::FUN_0045a770()
{
    UnitAction action;
    action.action_object.object = 0;
    action.FUN_0043bc50(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_0072de04);
    switch (action.action) {
    case 0x12:
        unreserve();
        if (FUN_0045b130(action.field_2, action.field_4, action.field_6, &field_1c4, &field_1c6)) {
            field_19c = TAKES_FROM_GROUND;
            field_19e.x = action.field_2;
            field_19e.y = action.field_4;
            field_19e.z = action.field_6;
            if (takes()) {
                set_done(0);
                carrying_mount->FUN_0045c000();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_TAKE);
            } else if (gives()) {
                set_done(0);
                carrying_mount->FUN_0045c0b0();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_TAKE);
            } else {
                if (!flies())
                    set_done(0);
                turn_in_place(field_1c4, field_1c6);
                set_state(CARRIER_TURN_TO_TAKE);
            }
        } else {
            turn_back();
        }
        break;
    case 0x11:
        unreserve();
        if (!is_there(field_1b0))
            clear(field_1b0, DAT_0072de04);
        if (carrying_mount->FUN_0049bd90_s202() && FUN_0045af80(field_1b0, &field_1c4, &field_1c6)) {
            if (takes()) {
                set_done(0);
                carrying_mount->FUN_0045c000();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_GIVE);
            } else if (gives()) {
                set_done(0);
                carrying_mount->FUN_0045c0b0();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_GIVE);
            } else {
                if (!flies())
                    set_done(0);
                turn_in_place(field_1c4, field_1c6);
                set_state(CARRIER_TURN_TO_GIVE);
            }
        } else {
            turn_back();
        }
        break;
    case 0x10:
        unreserve();
        if (!is_there(field_1a4))
            clear(field_1a4, DAT_0072de04);
        if (!carrying_mount->FUN_0049bd90_s202() && FUN_0045af80(field_1a4, &field_1c4, &field_1c6)) {
            field_19c = TAKES_FROM_BUILDING;
            if (takes()) {
                set_done(0);
                carrying_mount->FUN_0045c000();
                set_state(CARRIER_DRAW_BACK_TAKING_THEN_TAKE);
            } else if (gives()) {
                set_done(0);
                carrying_mount->FUN_0045c0b0();
                set_state(CARRIER_DRAW_BACK_GIVING_THEN_TAKE);
            } else {
                if (!flies())
                    set_done(0);
                turn_in_place(field_1c4, field_1c6);
                set_state(CARRIER_TURN_TO_TAKE);
            }
        } else {
            turn_back();
        }
        break;
    }
    let_go(action.action_object.object);
}

void CarrierVehicle::FUN_0045ada0(int)
{
    unreserve();
    switch (action_state) {
    case CARRIER_TURN_TO_TAKE:
        set_state(CARRIER_END_TURN_TO_TAKE);
        break;
    case CARRIER_REACH_TO_TAKE:
    case CARRIER_TAKE:
        carrying_mount->FUN_0045c000();
    case CARRIER_DRAW_BACK_TAKING_THEN_TAKE:
    case CARRIER_DRAW_BACK_TAKING_THEN_GIVE:
        set_state(CARRIER_DRAW_BACK_TAKING);
        break;
    case CARRIER_TURN_TO_GIVE:
        set_state(CARRIER_END_TURN_TO_GIVE);
        break;
    case CARRIER_REACH_TO_GIVE:
    case CARRIER_GIVE:
        carrying_mount->FUN_0045c0b0();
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

void CarrierVehicle::FUN_0045aeb0()
{
    FUN_004a8f40();
    FUN_0045ada0(1);
    clear(field_1a4, DAT_0072de04);
    clear(field_1b0, DAT_0072de04);
    clear(field_1c0, DAT_0072de04);
}

int CarrierVehicle::FUN_0045af80(Building *building, BYTE *angle, WORD *height)
{
    if (building) {
        Position point(0, 0, 0);
        int direction;
        if (flies()) {
            building->FUN_0042e7a0(&point, &direction, 2);
            if (same_tile(position, point)) {
                *height = point.z;
                *angle = (BYTE)direction;
                return 1;
            }
        } else {
            building->FUN_0042e7a0(&point, &direction, 0);
            if (same_tile(position, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
            building->FUN_0042e7a0(&point, &direction, 1);
            if (same_tile(position, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
        }
    }
    return 0;
}

int CarrierVehicle::FUN_0045b130(int x, int y, int z, BYTE *angle, WORD *height)
{
    Held<CountedObject> found(0, 0);
    FUN_00549010(x, y, z, &found.object);
    if (found.object && is_load(found.object)) {
        int facing;
        int up;
        if (((Scenery *)found.object)->FUN_004bfe60(&position, flies(), &facing, &up)) {
            *height = (WORD)up;
            *angle = (BYTE)facing;
            return 1;
        }
    }
    return 0;
}

int CarrierVehicle::FUN_0045b280(Building *building)
{
    int direction;
    if (field_1a4 != building) {
        if (IS_A(building, OBJECT_BUILDING)
            && (building->building_kind == BUILDING_MINE
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && has_dock(building)
            && building->player_part() && player_part()->is_friend(building->player_part())) {
            hold(field_1a4, building);
            field_1a4->FUN_0042e850(&field_1a8, &direction, flies() ? 2 : -1);
            if (action_state == CARRIER_TURN_TO_TAKE) {
                set_state(CARRIER_END_TURN_TO_TAKE);
            } else if (takes()) {
                carrying_mount->FUN_0045c000();
                set_state(CARRIER_DRAW_BACK_TAKING);
            }
            return 1;
        }
        return 0;
    }
    field_1a4->FUN_0042e850(&field_1a8, &direction, flies() ? 2 : -1);
    return 1;
}

int CarrierVehicle::FUN_0045b450(Building *building)
{
    int direction;
    if (field_1b0 != building) {
        if (IS_A(building, OBJECT_BUILDING)
            && (building->building_kind == BUILDING_REFINERY
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && has_dock(building)
            && building->player_part() && player_part()->is_friend(building->player_part())) {
            hold(field_1b0, building);
            field_1b0->FUN_0042e850(&field_1b4, &direction, flies() ? 2 : -1);
            if (action_state == CARRIER_TURN_TO_GIVE) {
                set_state(CARRIER_END_TURN_TO_GIVE);
            } else if (gives()) {
                carrying_mount->FUN_0045c000();
                set_state(CARRIER_DRAW_BACK_TAKING);
            }
            return 1;
        }
        return 0;
    }
    field_1b0->FUN_0042e850(&field_1b4, &direction, flies() ? 2 : -1);
    return 1;
}

// --- what a script asks of it -------------------------------------------------

int CarrierVehicle::FUN_0045b620()
{
    return field_1a4 != 0;
}

void CarrierVehicle::FUN_0045b630(Position *out)
{
    out->x = high_byte(field_1a8.x);
    out->y = high_byte(field_1a8.y);
    out->z = field_1a8.z >> 13;
}

int CarrierVehicle::FUN_0045b660()
{
    return field_1b0 != 0;
}

void CarrierVehicle::FUN_0045b670(Position *out)
{
    out->x = high_byte(field_1b4.x);
    out->y = high_byte(field_1b4.y);
    out->z = field_1b4.z >> 13;
}

void CarrierVehicle::FUN_0045b6c0()
{
    FUN_00535e10(0x10);
}

void CarrierVehicle::FUN_0045b6f0()
{
    FUN_00535e10(0x11);
}

void CarrierVehicle::FUN_0045b730(int x, int y, int z)
{
    if (is_in_level(x, y, z))
        FUN_00535ef0(0x12, x, y, z);
}

int CarrierVehicle::FUN_0045b790()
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

int CarrierVehicle::FUN_0045b7f0()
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

int CarrierVehicle::FUN_0045b850()
{
    return carrying_mount->FUN_0049bd90_s202();
}

int CarrierVehicle::FUN_0045b880(Building *building)
{
    if (building)
        return FUN_0045b280(building);
    clear(field_1a4, DAT_0072de04);
    return 0;
}

Building *CarrierVehicle::FUN_0045b900()
{
    if (field_1a4) {
        if (field_1a4->flags & 2)
            return field_1a4;
        clear(field_1a4, DAT_0072de04);
    }
    return 0;
}

int CarrierVehicle::FUN_0045b980()
{
    if (field_1a4)
        return high_byte(field_1a8.x);
    return 0;
}

int CarrierVehicle::FUN_0045b9c0()
{
    if (field_1a4)
        return high_byte(field_1a8.y);
    return 0;
}

int CarrierVehicle::FUN_0045ba00()
{
    if (field_1a4)
        return field_1a8.z >> 13;
    return 0;
}

int CarrierVehicle::FUN_0045ba40(Building *building)
{
    if (building)
        return FUN_0045b450(building);
    clear(field_1b0, DAT_0072de04);
    return 0;
}

Building *CarrierVehicle::FUN_0045bac0()
{
    if (field_1b0) {
        if (field_1b0->flags & 2)
            return field_1b0;
        clear(field_1b0, DAT_0072de04);
    }
    return 0;
}

int CarrierVehicle::FUN_0045bb40()
{
    if (field_1b0)
        return high_byte(field_1b4.x);
    return 0;
}

int CarrierVehicle::FUN_0045bb80()
{
    if (field_1b0)
        return high_byte(field_1b4.y);
    return 0;
}

int CarrierVehicle::FUN_0045bbc0()
{
    if (field_1b0)
        return field_1b4.z >> 13;
    return 0;
}

int CarrierVehicle::FUN_0045bc10(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        Held<CountedObject> found(0, 0);
        FUN_00549010(x, y, z, &found.object);
        if (found.object && is_load(found.object)) {
            int facing;
            ((Scenery *)found.object)->FUN_004bfb40(&DAT_0075f368, flies(), &facing);
            return high_byte(DAT_0075f368.x);
        }
    }
    return 0;
}

int CarrierVehicle::FUN_0045bd60(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return high_byte(DAT_0075f368.y);
}

int CarrierVehicle::FUN_0045bdc0(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return DAT_0075f368.z >> 13;
}

Building *CarrierVehicle::FUN_0045be10()
{
    Building *building = FUN_00412f80(9);
    return building && has_dock(building) ? building : 0;
}

Building *CarrierVehicle::FUN_0045be50()
{
    Building *building = FUN_00412f80(10);
    return building && has_dock(building) ? building : 0;
}

Building *CarrierVehicle::FUN_0045be90()
{
    Building *building = FUN_00412f80(11);
    return building && has_dock(building) ? building : 0;
}

CountedObject *CarrierVehicle::FUN_0045bed0()
{
    return FUN_00414990(FUN_0049bd90());
}

// --- the mount it carries with -------------------------------------------------

Held<MapObject> Class_0072e3d8::FUN_0045c140()
{
    if (FUN_005463a0_s33(0)) {
        Held<MapObject> load(FUN_005463a0_s33(0));
        FUN_005463a0_s35(0);
        return load;
    }
    return Held<MapObject>(DAT_0072de04, 0);
}

void Class_0072e3d8::FUN_0045c1c0(MapObject *load)
{
    load->heading = 0;
    FUN_00630160_s34(load, 0);
}

// An action copied, its object held
UnitAction &UnitAction::FUN_0043bc50(const UnitAction &other)
{
    action = other.action;
    field_2 = other.field_2;
    field_4 = other.field_4;
    field_6 = other.field_6;
    field_8 = other.field_8;
    field_a = other.field_a;
    field_c = other.field_c;
    field_e = other.field_e;
    hold(action_object.object, other.action_object.object);
    return *this;
}
