// The vehicles that bring a building of kind 8's ammunition to units that
// have run short (SupplyVehicle, src/building.h): sent to the building to
// load (action 0x17), then to one unit after another (0x18). The building
// lists the units with what each of their weapons takes, and the vehicle
// goes to the nearest first, urgency counted as distance. Its mesh's third
// animation runs down over the unit and back up.
#include <windows.h>
#include <string.h>
#include "vehicle.h"
#include "building.h"
#include "globals.h"
#include "level.h"
#include "mesh.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "weapon.h"
#include "buildingkind.h"
#include "objectkind.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_supply = 0;

// Where the unit it's going to is (SupplyVehicle::own_unit_to_supply_x finds it, x returned)
extern "C" Position g_supplied_unit_position;

extern "C" void make_supplied_unit_position()
{
    g_supplied_unit_position.copy(Position(0, 0, 0));
}

// The states: turning for the building or the unit, going there, going
// there with nothing to do after it; loading; the animation down, waiting
// over the unit, the animation up, and up before it sets out
enum {
    STATE_TURN = 0x36,
    STATE_GO = 0x37,
    STATE_GO_ONLY = 0x38,
    STATE_LOAD = 0x39,
    STATE_DOWN = 0x3a,
    STATE_DELIVER = 0x3b,
    STATE_UP = 0x3c,
    STATE_UP_FIRST = 0x3d,
    STATE_STOP = 0x3e
};

// --- the units and what they're brought ---------------------------------------

static __forceinline void construct(SupplyRequest *element)
{
    element->supplied_unit = 0;
    array_construct(&element->ammunition);
    set_vftable(&element->ammunition, &AmmunitionLoadArray::vftable);
}

static __forceinline void destruct(AmmunitionLoadArray *array)
{
    set_vftable(array, &AmmunitionLoadArrayBase::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

static __forceinline void destruct(SupplyRequest *element)
{
    destruct(&element->ammunition);
    let_go(element->supplied_unit);
}

static __forceinline void destruct_out_of_line(SupplyRequest *element)
{
    element->ammunition.destruct();
    FUN_004048d0((CountedObject **)&element->supplied_unit);
}

static __forceinline void construct_elements(SupplyRequest *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            construct(elements);
}

static __forceinline void destruct_elements(SupplyRequest *elements, int count)
{
    for (; count; count--, elements++)
        destruct(elements);
}

static __forceinline void assign(AmmunitionLoadArray *array, const AmmunitionLoadArray *from)
{
    array->set_size(from->count, -1, 1);
    AmmunitionLoad *to = array->elements;
    const AmmunitionLoad *element = from->elements;
    for (int n = from->count; n; n--, to++, element++)
        *to = *element;
}

static __forceinline void assign(SupplyRequest *element, const SupplyRequest *from)
{
    hold(element->supplied_unit, from->supplied_unit);
    element->urgency = from->urgency;
    element->asked_tick = from->asked_tick;
    assign(&element->ammunition, &from->ammunition);
}

SupplyRequest *SupplyRequest::construct()
{
    ::construct(this);
    return this;
}

void SupplyRequest::destruct()
{
    ::destruct(this);
}

SupplyRequest *SupplyRequest::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

AmmunitionLoadArray *AmmunitionLoadArray::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int AmmunitionLoadArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        AmmunitionLoad element;
        read_value(stream, element.weapon_number);
        read_entry_id(stream, &element.ammunition_entry);
        read_value(stream, element.amount);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int AmmunitionLoadArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const AmmunitionLoad *element = &elements[i];
        write_value(stream, element->weapon_number);
        write_entry_id(stream, element->ammunition_entry);
        write_value(stream, element->amount);
    }
    return 1;
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int SupplyRequestArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        SupplyRequest *element = elements;
        for (int n = this->count; n; n--, element++)
            element->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        DWORD room[sizeof(SupplyRequest) / 4];
        SupplyRequest &element = *(SupplyRequest *)room;
        construct(&element);
        read_object(stream, element.supplied_unit);
        read_value(stream, element.urgency);
        read_value(stream, element.asked_tick);
        STREAM_PART(element.ammunition, read);
        int index = this->count;
        set_size(index + 1, -1, 1);
        assign(&elements[index], &element);
        destruct(&element);
    }
    return 1;
}

int SupplyRequestArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        SupplyRequest *element = &elements[i];
        stream->write_object(element->supplied_unit);
        write_value(stream, element->urgency);
        write_value(stream, element->asked_tick);
        STREAM_PART(element->ammunition, write);
    }
    return 1;
}

void SupplyRequestArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

SupplyRequestArray *SupplyRequestArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &SupplyRequestArrayBase::vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- made, let go of, saved ---------------------------------------------------

SupplyVehicle *SupplyVehicle::construct()
{
    Vehicle::construct();
    start(loading_building, 0);
    loading_place.copy(Position(0, 0, 0));
    waiting_tile.copy(Position(0, 0, 0));
    start(last_loading_building, 0);
    array_construct(&units_to_supply);
    set_vftable(&units_to_supply, &SupplyRequestArray::vftable);
    set_vftable(this, &vftable);
    weapon_flags |= 0x10;
    journey = 0;
    next_unit = -1;
    own_set_followed(0);
    return this;
}

SupplyVehicle *SupplyVehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&units_to_supply, &SupplyRequestArrayBase::vftable);
    if (units_to_supply.elements) {
        SupplyRequest *element = units_to_supply.elements;
        for (int n = units_to_supply.count; n; n--, element++)
            destruct_out_of_line(element);
        deallocate(units_to_supply.elements);
        units_to_supply.elements = 0;
    }
    set_vftable(&units_to_supply, &ArrayRoot::vftable);
    let_go(last_loading_building);
    let_go(loading_building);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int SupplyVehicle::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_object(stream, loading_building);
    STREAM_PART(loading_place, read);
    read_value(stream, loading_angle);
    read_value(stream, field_1a4);
    STREAM_PART(waiting_tile, read);
    read_object(stream, last_loading_building);
    STREAM_PART(units_to_supply, read);
    read_value(stream, next_unit);
    read_value(stream, ammunition_count);
    read_value(stream, journey);
    read_value(stream, supply_wait_ticks);
    read_value(stream, animation_frames_left);
    read_value(stream, animation_step);
    read_value(stream, end_height);
    return 1;
}

int SupplyVehicle::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    stream->write_object(loading_building);
    STREAM_PART(loading_place, write);
    write_value(stream, loading_angle);
    write_value(stream, field_1a4);
    STREAM_PART(waiting_tile, write);
    stream->write_object(last_loading_building);
    STREAM_PART(units_to_supply, write);
    write_value(stream, next_unit);
    write_value(stream, ammunition_count);
    write_value(stream, journey);
    write_value(stream, supply_wait_ticks);
    write_value(stream, animation_frames_left);
    write_value(stream, animation_step);
    write_value(stream, end_height);
    return 1;
}

void SupplyVehicle::own_put_from_save()
{
    Vehicle::own_put_from_save();
}

void SupplyVehicle::own_release_all()
{
    clear(loading_building, g_null_object_supply);
    clear(last_loading_building, g_null_object_supply);
    if (units_to_supply.elements) {
        SupplyRequest *element = units_to_supply.elements;
        for (int n = units_to_supply.count; n; n--, element++)
            element->destruct();
        deallocate(units_to_supply.elements);
        units_to_supply.elements = 0;
    }
    units_to_supply.count = units_to_supply.room = 0;
    next_unit = -1;
    Vehicle::own_release_all();
}

void SupplyVehicle::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    if (loading_building && loading_building->player_part()->get_level() == level)
        clear(loading_building, g_null_object_supply);
    if (last_loading_building && last_loading_building->player_part()->get_level() == level)
        clear(last_loading_building, g_null_object_supply);
    int count = units_to_supply.count;
    int i;
    for (i = 0; i < count; i++) {
        CActive *unit = units_to_supply.elements[i].supplied_unit;
        if (unit && unit->player_part()->get_level() == level)
            clear(units_to_supply.elements[i].supplied_unit, g_null_object_supply);
    }
    for (i = 0; i < count; i++)
        if (units_to_supply.elements[i].supplied_unit)
            break;
    if (i == count)
        next_unit = -1;
}

void SupplyVehicle::own_start_script()
{
    own_after_set_up();
}

void SupplyVehicle::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
    cursors->cursors.cursor_by_target[51] = 0x2a;
    cursors->cursors.cursor_by_target[52] = 0x2a;
}

void SupplyVehicle::own_leave_map(int a)
{
    if (a != 1) {
        give_back_units();
        if (loading_building) {
            loading_building->remove_supply_unit(this);
            clear(loading_building, g_null_object_supply);
        }
    }
    Vehicle::own_leave_map(a);
}

void SupplyVehicle::own_change_player(PlayerPart *part, int b)
{
    give_back_units();
    if (loading_building) {
        loading_building->remove_supply_unit(this);
        clear(loading_building, g_null_object_supply);
    }
    Vehicle::own_change_player(part, b);
}

// --- its action ---------------------------------------------------------------

// The unit it's going to, with what it brings it; 0 if there's none
__forceinline SupplyRequest *SupplyVehicle::current()
{
    if (next_unit >= 0 && next_unit < units_to_supply.count) {
        SupplyRequest *element = &units_to_supply.elements[next_unit];
        if (element->supplied_unit)
            return element;
    }
    return 0;
}

// The mesh's third animation back to where it's when it moves
__forceinline void SupplyVehicle::lower()
{
    DWORD frame = entry_values[0xd4 / 4];
    if (frame > entry_values[0xd0 / 4]) {
        animation_step = 1;
        animation_frames_left = frame - animation_frames[2];
    } else {
        animation_step = -1;
        animation_frames_left = animation_frames[2] - frame;
    }
}

static __forceinline void show_frame(SupplyVehicle *unit, int frame)
{
    if (frame < unit->mesh->frames(2))
        unit->animation_frames[2] = (BYTE)frame;
}

int SupplyVehicle::own_carry_out_action()
{
    if (Vehicle::own_carry_out_action())
        return 1;
    SupplyRequest *to;
    BYTE angle;
    WORD height;
    switch (action_state) {
    case STATE_TURN:
        if (journey == 1) {
            height = loading_place.z;
            angle = loading_angle;
        } else {
            if (flies() || next_unit == -1 || next_unit >= units_to_supply.count ||
                !units_to_supply.elements[next_unit].supplied_unit)
                angle = heading;
            else
                angle = units_to_supply.elements[next_unit].supplied_unit->direction_from(tile_x(), tile_y(), layer()) & 0xe0;
            to = current();
            if (to)
                to->supplied_unit->tell_served(30);
            height = end_height;
        }
        turn_in_place(angle, height);
        set_action_state(STATE_GO);
        return 1;
    case STATE_GO:
    case STATE_GO_ONLY:
        if (tick_move())
            return 1;
        if (flies())
            forget_height_to_keep();
        set_gives_way(0);
        if (action_state == STATE_GO) {
            if (journey == 1) {
                supply_wait_ticks = 40;
                set_action_state(STATE_LOAD);
                return 1;
            }
            to = current();
            if (to)
                to->supplied_unit->tell_served(mesh->frames(2) * 2 + 60);
            animation_step = 1;
            animation_frames_left = entry_values[0xcc / 4] - animation_frames[2];
            set_action_state(STATE_DOWN);
            return 1;
        }
        break;
    case STATE_LOAD:
        if (supply_wait_ticks > 0) {
            --supply_wait_ticks;
            set_action_state(STATE_LOAD);
            return 1;
        }
        if (loading_building && loading_building->is_on == 0) {
            supply_wait_ticks = 40;
            set_action_state(STATE_LOAD);
            return 1;
        }
        if (!loading_building) {
            if (units_to_supply.count > 0) {
                SupplyRequest *element = units_to_supply.elements;
                for (int n = units_to_supply.count; n; n--, element++) {
                    element->ammunition.destruct();
                    let_go(element->supplied_unit);
                }
                units_to_supply.count = 0;
            }
        } else {
            loading_building->load_supply_vehicle(this);
            hold(last_loading_building, loading_building);
        }
        journey = 0;
        set_gives_way(1);
        set_action_state(0);
        return 1;
    case STATE_DOWN:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            show_frame(this, animation_step + animation_frames[2]);
        } else {
            supply_wait_ticks = 30;
            set_action_state(STATE_DELIVER);
        }
        return 1;
    case STATE_DELIVER:
        if (supply_wait_ticks-- <= 0) {
            load_unit_weapons();
            lower();
            set_action_state(STATE_UP);
        } else {
            if (is_at_unit(&end_height)) {
                set_action_state(STATE_DELIVER);
                return 1;
            }
            lower();
            set_action_state(STATE_UP);
        }
        return 1;
    case STATE_UP:
    case STATE_UP_FIRST:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            show_frame(this, animation_step + animation_frames[2]);
        } else {
            if (action_state == STATE_UP) {
                set_gives_way(1);
                set_action_state(0);
                return 1;
            }
            set_action_state(STATE_TURN);
        }
        return 1;
    case STATE_STOP:
        journey = 0;
        break;
    default:
        return 0;
    }
    set_gives_way(1);
    set_action_state(0);
    return 1;
}

void SupplyVehicle::own_take_up_action()
{
    int action = asked_action.action;
    if (action >= 0x17 && action <= 0x18) {
        if (action_state == 0 || (action_state >= STATE_TURN && action_state <= STATE_STOP))
            take_up_supply_action();
        else
            Vehicle::own_take_up_action();
    } else {
        if (action_state >= STATE_TURN && action_state <= STATE_STOP) {
            switch (action_state) {
            case STATE_TURN:
            case STATE_LOAD:
                set_state(STATE_STOP);
                break;
            case STATE_GO:
                set_state(STATE_GO_ONLY);
                break;
            case STATE_DOWN:
            case STATE_DELIVER:
                lower();
            case STATE_UP_FIRST:
                set_state(STATE_UP);
                break;
            }
        } else {
            Vehicle::own_take_up_action();
        }
    }
}

void SupplyVehicle::take_up_supply_action()
{
    UnitAction action;
    action.action_object.object = 0;
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_supply);
    switch (action.action) {
    case 0x18:
        if (next_unit == -1)
            break;
        if (next_unit < units_to_supply.count && units_to_supply.elements[next_unit].supplied_unit &&
            is_at_unit(&end_height)) {
            if (journey == 2 && action_state == STATE_TURN)
                break;
            if (action_state == STATE_GO || action_state == STATE_DOWN || action_state == STATE_DELIVER ||
                action_state == STATE_UP)
                break;
            if (action_state != STATE_UP_FIRST) {
                set_state(STATE_TURN);
                journey = 2;
            } else {
                lower();
                set_state(STATE_UP_FIRST);
                journey = 2;
            }
        } else if (action_state != STATE_DOWN && action_state != STATE_DELIVER &&
                   action_state != STATE_UP && action_state != STATE_UP_FIRST) {
            set_gives_way(1);
            set_state(0);
            journey = 0;
        } else {
            lower();
            set_gives_way(0);
            set_state(STATE_UP);
            journey = 0;
        }
        break;
    case 0x17:
        if (next_unit != -1) {
            int count = units_to_supply.count;
            if (next_unit < count) {
                int i;
                for (i = 0; i < count; i++) {
                    CActive *unit = units_to_supply.elements[i].supplied_unit;
                    if (unit && unit->flags & 2 && unit->flags & 4 &&
                        unit->player_part() == player_part())
                        break;
                }
                if (i == count)
                    next_unit = -1;
            } else {
                next_unit = -1;
            }
        }
        if (next_unit != -1)
            break;
        if (loading_building && (BYTE)tile_x() == (BYTE)high_byte(loading_place.x) &&
            (BYTE)tile_y() == (BYTE)high_byte(loading_place.y) &&
            !((loading_place.z ^ position.z) & 0xe000)) {
            if (journey == 1 && action_state == STATE_TURN)
                break;
            if (action_state == STATE_GO || action_state == STATE_LOAD)
                break;
            if (action_state != STATE_DOWN && action_state != STATE_DELIVER && action_state != STATE_UP &&
                action_state != STATE_UP_FIRST) {
                set_state(STATE_TURN);
                journey = 1;
            } else {
                lower();
                set_state(STATE_UP_FIRST);
                journey = 1;
            }
        } else if (action_state != STATE_DOWN && action_state != STATE_DELIVER &&
                   action_state != STATE_UP && action_state != STATE_UP_FIRST) {
            set_gives_way(1);
            set_state(0);
            journey = 0;
        } else {
            lower();
            set_gives_way(0);
            set_state(STATE_UP);
            journey = 0;
        }
        break;
    }
    release(action.action_object.object);
}

void SupplyVehicle::own_stop_action()
{
    Vehicle::own_stop_action();
    switch (action_state) {
    case STATE_TURN:
    case STATE_LOAD:
        set_state(STATE_STOP);
        break;
    case STATE_GO:
        set_state(STATE_GO_ONLY);
        break;
    case STATE_DOWN:
    case STATE_DELIVER:
        lower();
    case STATE_UP_FIRST:
        set_state(STATE_UP);
        break;
    }
    journey = 0;
    clear(last_loading_building, g_null_object_supply);
    if (loading_building) {
        loading_building->remove_supply_unit(this);
        clear(loading_building, g_null_object_supply);
    }
}

// The units it still has given back to the building that gave them, or to its
// part once that's gone
__forceinline void SupplyVehicle::give_back()
{
    int count = units_to_supply.count;
    for (int i = 0; i < count; i++) {
        if (last_loading_building && last_loading_building->flags & 2) {
            if (units_to_supply.elements[i].supplied_unit)
                last_loading_building->put_back_to_waiting(this, units_to_supply.elements[i].supplied_unit,
                                                           units_to_supply.elements[i].asked_tick);
        } else {
            CActive *unit = units_to_supply.elements[i].supplied_unit;
            if (unit)
                player_part()->supply_unit((Building *)this, unit,
                                           units_to_supply.elements[i].asked_tick);
        }
    }
}

void SupplyVehicle::give_back_units()
{
    give_back();
    units_to_supply.set_size(0, -1, 1);
    clear(last_loading_building, g_null_object_supply);
    next_unit = -1;
}

int SupplyVehicle::is_at_unit(WORD *height)
{
    SupplyRequest *to = current();
    if (to && to->supplied_unit->flags & 2 && to->supplied_unit->flags & 4) {
        if (flies()) {
            Position point(0, 0, 0);
            int facing;
            to->supplied_unit->supply_point(&point, &facing);
            if (tile_x() != point.x >> 8 || tile_y() != high_byte(point.y) ||
                (position.z ^ point.z) & 0xe000)
                return 0;
            *height = point.z + 0x30;
            return 1;
        }
        return to->supplied_unit->distance_to_footprint(tile_x(), tile_y(), layer());
    }
    return 0;
}

int SupplyVehicle::choose_loading_building(Building *building)
{
    if (loading_building != building) {
        if (!building || !IS_A(building, OBJECT_BUILDING) ||
            building->building_kind != BUILDING_SUPPLY_CENTER || !building->player_part())
            return 0;
        WORD players = player_part()->player->player_bit;
        if (players != building->player_part()->player->player_bit)
            return 0;
        if (loading_building)
            loading_building->remove_supply_unit(this);
        hold(loading_building, building);
        loading_building->add_supply_unit(this);
        if (flies()) {
            int facing;
            loading_building->get_landing_tile(&loading_place, &facing);
            loading_angle = (BYTE)facing;
        } else {
            loading_building->find_tile_beside(&position, entry_values[38] >> 3 & 7, &loading_place);
            loading_place.z = loading_place.z == 0
                                    ? g_ground_height[loading_place.y][loading_place.x]
                                    : 0x800;
            loading_place.y = loading_place.y * 0x100 + 0x80;
            loading_place.x = loading_place.x * 0x100 + 0x80;
            loading_angle = loading_building->direction_from(high_byte(loading_place.x),
                                                             high_byte(loading_place.y),
                                     loading_place.z >> 13) &
                        0xe0;
        }
        loading_building->get_exit_target(&waiting_tile);
        if (action_state == STATE_TURN || action_state == STATE_GO)
            set_state(STATE_GO_ONLY);
        else if (action_state == STATE_LOAD)
            set_state(STATE_STOP);
    }
    return 1;
}

void SupplyVehicle::loading_building_gone(Building *building)
{
    clear(loading_building, g_null_object_supply);
    call_script_event(8);
}

void SupplyVehicle::unload_supplies(int *room)
{
    int count = units_to_supply.count;
    give_back();
    int i;
    for (i = 0; i < count; i++) {
        if (loading_building) {
            int items = units_to_supply.elements[i].ammunition.count;
            for (int k = 0; k < items; k++)
                loading_building->refund_ammunition(units_to_supply.elements[i].ammunition.elements[k].ammunition_entry,
                                                    units_to_supply.elements[i].ammunition.elements[k].amount);
        }
    }
    if (units_to_supply.count > 0) {
        destruct_elements(units_to_supply.elements, units_to_supply.count);
        units_to_supply.count = 0;
    }
    next_unit = -1;
    ammunition_count = 0;
    *room = entry_values[0xc4 / 4];
}

int SupplyVehicle::add_unit_to_supply(const SupplyRequest *what, int count, int *room)
{
    if (ammunition_count + count > (int)entry_values[0xc4 / 4]) {
        *room = entry_values[0xc4 / 4] - ammunition_count;
        return 0;
    }
    int index = units_to_supply.count;
    units_to_supply.set_size(index + 1, -1, 1);
    assign(&units_to_supply.elements[index], what);
    ammunition_count += count;
    *room = entry_values[0xc4 / 4] - ammunition_count;
    return 1;
}

void SupplyVehicle::begin_supplying()
{
    sort_units_to_supply();
    if (units_to_supply.count > 0) {
        next_unit = 0;
        set_followed(units_to_supply.elements[0].supplied_unit);
    } else {
        next_unit = -1;
        set_followed(0);
    }
}

// About how far: the longer way and half the other
static __forceinline int distance_between(WORD x, WORD y, const Position &to)
{
    int down = to.y - y;
    if (down < 0)
        down = -down;
    int across = to.x - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

// The next each time the nearest to the one before, a step of urgency worth
// 0x300 of distance
void SupplyVehicle::sort_units_to_supply()
{
    int count = units_to_supply.count;
    WORD from[2];
    from[0] = position.x;
    from[1] = position.y;
    Position to(0, 0, 0);
    for (int i = 0; i < count - 1; i++) {
        int urgent = 0;
        int nearest = 0x7fffffff;
        int best = -1;
        for (int k = i; k < count; k++) {
            to.assign(&units_to_supply.elements[k].supplied_unit->position);
            int distance = distance_between(from[0], from[1], to);
            int urgency = units_to_supply.elements[k].urgency;
            if (distance < nearest) {
                if (urgency >= urgent || distance <= (urgent - urgency) * 0x300 + nearest) {
                    best = k;
                    nearest = distance;
                    urgent = urgency;
                }
            } else if (urgency > urgent && (urgency - urgent) * 0x300 + distance < nearest) {
                best = k;
                nearest = distance;
                urgent = urgency;
            }
        }
        if (best != i) {
            DWORD room[sizeof(SupplyRequest) / 4];
            SupplyRequest &element = *(SupplyRequest *)room;
            ::construct(&element);
            assign(&element, &units_to_supply.elements[best]);
            assign(&units_to_supply.elements[best], &units_to_supply.elements[i]);
            assign(&units_to_supply.elements[i], &element);
            element.ammunition.destruct();
            let_go(element.supplied_unit);
        }
        from[0] = units_to_supply.elements[i].supplied_unit->position.x;
        from[1] = units_to_supply.elements[i].supplied_unit->position.y;
    }
}

// An item it has brought no longer to bring
static __forceinline void remove_at(AmmunitionLoadArray *array, int index)
{
    int move = array->count - (index + 1);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void SupplyVehicle::load_unit_weapons()
{
    SupplyRequest *to = current();
    if (!to)
        return;
    int count = to->ammunition.count;
    int part = 0;                       // whether some of it had no room
    int i = 0;
    while (i < count) {
        AmmunitionLoad *item = &to->ammunition.elements[i];
        if (item->weapon_number == -1) {
            if (IS_A(to->supplied_unit, OBJECT_BUILDING) &&
                ((Building *)to->supplied_unit)->building_kind == BUILDING_SILO) {
                ((Building *)to->supplied_unit)->load_silo(item->ammunition_entry);
                remove_at(&to->ammunition, i);
                count--;
                continue;
            }
            if (IS_A(to->supplied_unit, OBJECT_MINELAYER)) {
                MineLayer *layer = (MineLayer *)to->supplied_unit;
                int room = layer->entry_values[0xd0 / 4] - layer->ammunition;
                if (item->amount <= room) {
                    layer->add_ammunition(item->ammunition_entry, item->amount);
                    remove_at(&to->ammunition, i);
                    count--;
                    continue;
                }
                layer->add_ammunition(item->ammunition_entry, room);
                item->amount -= room;
                i++;
                part = 1;
                continue;
            }
        } else {
            MapObject *object = to->supplied_unit->child(item->weapon_number / 2);
            if (object && item->weapon_number % 2 != 0)
                object = object->child(0);
            if (object && IS_A(object, OBJECT_WEAPON)) {
                Weapon *weapon = (Weapon *)object;
                int room = weapon->entry_values[0x88 / 4] - weapon->ammunition;
                if (item->amount <= room) {
                    weapon->load_ammunition(item->ammunition_entry, item->amount);
                    remove_at(&to->ammunition, i);
                    count--;
                    continue;
                }
                weapon->load_ammunition(item->ammunition_entry, room);
                item->amount -= room;
                i++;
                part = 1;
                continue;
            }
        }
        i++;
        part = 1;
    }
    if (last_loading_building && last_loading_building->flags & 2)
        last_loading_building->remove_supplied_pair(this, to->supplied_unit);
    if (!part && to->ammunition.count > 0)
        to->ammunition.count = 0;
    clear(units_to_supply.elements[next_unit].supplied_unit, g_null_object_supply);
}

// --- what its script asks -----------------------------------------------------

void SupplyVehicle::own_load_supplies()
{
    start_action(0x17);
}

void SupplyVehicle::own_bring_supplies()
{
    start_action(0x18);
}

int SupplyVehicle::own_is_loading_supplies()
{
    if (journey == 1 && (action_state == STATE_UP_FIRST || action_state == STATE_TURN ||
                         action_state == STATE_GO || action_state == STATE_LOAD))
        return 1;
    return 0;
}

int SupplyVehicle::own_is_bringing_supplies()
{
    if (journey == 2 && (action_state == STATE_UP_FIRST || action_state == STATE_TURN ||
                         action_state == STATE_GO || action_state == STATE_DOWN ||
                         action_state == STATE_DELIVER || action_state == STATE_UP))
        return 1;
    return 0;
}

int SupplyVehicle::own_has_units_to_supply()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count)
        return 0;
    for (int i = 0; i < units_to_supply.count; i++)
        if (units_to_supply.elements[i].supplied_unit)
            return 1;
    return 0;
}

int SupplyVehicle::own_set_loading_building(Building *building)
{
    if (building)
        return choose_loading_building(building);
    return 0;
}

int SupplyVehicle::own_loading_place_x()
{
    if (!loading_building)
        loading_place.copy(position);
    return high_byte(loading_place.x);
}

int SupplyVehicle::own_loading_place_y()
{
    return high_byte(loading_place.y);
}

int SupplyVehicle::own_loading_place_layer()
{
    return loading_place.z >> 13;
}

int SupplyVehicle::own_waiting_place_x()
{
    if (loading_building) {
        loading_building->get_exit_target(&waiting_tile);
    } else {
        waiting_tile.x = tile_x();
        waiting_tile.y = tile_y();
        waiting_tile.z = layer();
    }
    return waiting_tile.x;
}

int SupplyVehicle::own_waiting_place_y()
{
    return waiting_tile.y;
}

int SupplyVehicle::own_waiting_place_layer()
{
    return waiting_tile.z;
}

CActive *SupplyVehicle::own_get_unit_to_supply()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count ||
        !units_to_supply.elements[next_unit].supplied_unit)
        return 0;
    return units_to_supply.elements[next_unit].supplied_unit;
}

int SupplyVehicle::own_can_reach_unit_to_supply()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count)
        return 0;
    CActive *unit = units_to_supply.elements[next_unit].supplied_unit;
    if (!unit || !(unit->flags & 2) || !(unit->flags & 4) ||
        unit->player_part() != player_part())
        return 0;
    if (flies()) {
        Position point(0, 0, 0);
        int facing;
        units_to_supply.elements[next_unit].supplied_unit->supply_point(&point, &facing);
        return !(point.z & 0xe000);
    }
    return 1;
}

int SupplyVehicle::own_is_unit_to_supply_gone()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count)
        return 0;
    CActive *unit = units_to_supply.elements[next_unit].supplied_unit;
    if (unit && unit->flags & 2 && unit->flags & 4)
        return 0;
    return 1;
}

int SupplyVehicle::own_end_unit_to_supply()
{
    if (next_unit < 0 || next_unit >= units_to_supply.count) {
        next_unit = -1;
        set_followed(0);
        return 0;
    }
    SupplyRequest *element = &units_to_supply.elements[next_unit];
    if (element->supplied_unit) {
        if (last_loading_building && last_loading_building->flags & 2)
            last_loading_building->put_back_to_waiting(this, element->supplied_unit, element->asked_tick);
        else
            player_part()->supply_unit((Building *)this, element->supplied_unit,
                                       element->asked_tick);
        clear(units_to_supply.elements[next_unit].supplied_unit, g_null_object_supply);
    }
    next_unit++;
    if (next_unit >= units_to_supply.count) {
        next_unit = -1;
        set_followed(0);
        return 0;
    }
    set_followed(units_to_supply.elements[next_unit].supplied_unit);
    return 1;
}

int SupplyVehicle::own_unit_to_supply_x()
{
    if (next_unit >= 0 && next_unit < units_to_supply.count &&
        units_to_supply.elements[next_unit].supplied_unit) {
        DWORD kind = entry_values[38] >> 3 & 7;
        if (kind == 3 || kind == 4 || kind == 5) {
            int facing;
            units_to_supply.elements[next_unit].supplied_unit
                ->supply_point(&g_supplied_unit_position, &facing);
        } else {
            units_to_supply.elements[next_unit].supplied_unit->find_tile_beside(&position, kind,
                                                                                &g_supplied_unit_position);
            g_supplied_unit_position.z = g_supplied_unit_position.z == 0
                                       ? g_ground_height[g_supplied_unit_position.y][g_supplied_unit_position.x]
                                       : 0x800;
            g_supplied_unit_position.y = g_supplied_unit_position.y * 0x100 + 0x80;
            g_supplied_unit_position.x = g_supplied_unit_position.x * 0x100 + 0x80;
        }
        return high_byte(g_supplied_unit_position.x);
    }
    g_supplied_unit_position.copy(position);
    return high_byte(g_supplied_unit_position.x);
}

int SupplyVehicle::own_unit_to_supply_y()
{
    return high_byte(g_supplied_unit_position.y);
}

int SupplyVehicle::own_unit_to_supply_layer()
{
    return g_supplied_unit_position.z >> 13;
}

int SupplyVehicle::own_is_at_unit_to_supply()
{
    WORD height;
    return is_at_unit(&height);
}

void SupplyVehicle::own_hold_unit_to_supply()
{
    SupplyRequest *to = current();
    if (to && !((position.z ^ to->supplied_unit->position.z) & 0xe000)) {
        int y = position.y - to->supplied_unit->position.y;
        if (y < 0)
            y = -y;
        int x = position.x - to->supplied_unit->position.x;
        if (x < 0)
            x = -x;
        if ((x < y ? x / 2 + y : y / 2 + x) < 0x300)
            to->supplied_unit->tell_served(60);
    }
}

CountedObject *SupplyVehicle::own_find_supply_building()
{
    return nearest_building_of_kind(8);
}
