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
static CountedObject *const DAT_007377e0 = 0;

// Where the unit it's going to is (0x54ed70 finds it, x returned)
extern "C" Position DAT_00789cec;

extern "C" void FUN_0054c4d0()
{
    DAT_00789cec.copy(Position(0, 0, 0));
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
    array_construct(&element->field_c);
    set_vftable(&element->field_c, &Class_007377e4::vftable);
}

static __forceinline void destruct(Class_007377e4 *array)
{
    set_vftable(array, &Class_0072cd80::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

static __forceinline void destruct(SupplyRequest *element)
{
    destruct(&element->field_c);
    let_go(element->supplied_unit);
}

static __forceinline void destruct_out_of_line(SupplyRequest *element)
{
    element->field_c.destruct();
    FUN_00497010((CountedObject **)&element->supplied_unit);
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

static __forceinline void assign(Class_007377e4 *array, const Class_007377e4 *from)
{
    array->FUN_004bd970(from->count, -1, 1);
    Type_0054f070 *to = array->elements;
    const Type_0054f070 *element = from->elements;
    for (int n = from->count; n; n--, to++, element++)
        *to = *element;
}

static __forceinline void assign(SupplyRequest *element, const SupplyRequest *from)
{
    hold(element->supplied_unit, from->supplied_unit);
    element->field_4 = from->field_4;
    element->field_8 = from->field_8;
    assign(&element->field_c, &from->field_c);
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

Class_007377e4 *Class_007377e4::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_007377e4::FUN_0054f070(Stream *stream)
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
        Type_0054f070 element;
        read_value(stream, element.field_0);
        read_entry_id(stream, &element.field_4);
        read_value(stream, element.field_8);
        int index = this->count;
        FUN_004bd970(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int Class_007377e4::FUN_0054f160(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Type_0054f070 *element = &elements[i];
        write_value(stream, element->field_0);
        write_entry_id(stream, element->field_4);
        write_value(stream, element->field_8);
    }
    return 1;
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int Class_00737dc0::FUN_0054f220(Stream *stream)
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
        read_value(stream, element.field_4);
        read_value(stream, element.field_8);
        STREAM_PART(element.field_c, FUN_0054f070);
        int index = this->count;
        FUN_0054f500(index + 1, -1, 1);
        assign(&elements[index], &element);
        destruct(&element);
    }
    return 1;
}

int Class_00737dc0::FUN_0054f430(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        SupplyRequest *element = &elements[i];
        stream->write_object(element->supplied_unit);
        write_value(stream, element->field_4);
        write_value(stream, element->field_8);
        STREAM_PART(element->field_c, FUN_0054f160);
    }
    return 1;
}

void Class_00737dc0::FUN_0054f500(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Class_00737dc0 *Class_00737dc0::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00737dd0::vftable);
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
    field_19c.copy(Position(0, 0, 0));
    field_1a6.copy(Position(0, 0, 0));
    start(field_1ac, 0);
    array_construct(&units_to_supply);
    set_vftable(&units_to_supply, &Class_00737dc0::vftable);
    set_vftable(this, &vftable);
    field_c2 |= 0x10;
    field_1cc = 0;
    next_unit = -1;
    FUN_004b6d80(0);
    return this;
}

SupplyVehicle *SupplyVehicle::FUN_0054c590(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&units_to_supply, &Class_00737dd0::vftable);
    if (units_to_supply.elements) {
        SupplyRequest *element = units_to_supply.elements;
        for (int n = units_to_supply.count; n; n--, element++)
            destruct_out_of_line(element);
        deallocate(units_to_supply.elements);
        units_to_supply.elements = 0;
    }
    set_vftable(&units_to_supply, &ArrayRoot::vftable);
    let_go(field_1ac);
    let_go(loading_building);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int SupplyVehicle::FUN_0054c760(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, loading_building);
    STREAM_PART(field_19c, read);
    read_value(stream, field_1a2);
    read_value(stream, field_1a4);
    STREAM_PART(field_1a6, read);
    read_object(stream, field_1ac);
    STREAM_PART(units_to_supply, FUN_0054f220);
    read_value(stream, next_unit);
    read_value(stream, field_1c8);
    read_value(stream, field_1cc);
    read_value(stream, field_1d0);
    read_value(stream, field_1d4);
    read_value(stream, field_1d8);
    read_value(stream, field_1da);
    return 1;
}

int SupplyVehicle::FUN_0054c900(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->write_object(loading_building);
    STREAM_PART(field_19c, write);
    write_value(stream, field_1a2);
    write_value(stream, field_1a4);
    STREAM_PART(field_1a6, write);
    stream->write_object(field_1ac);
    STREAM_PART(units_to_supply, FUN_0054f430);
    write_value(stream, next_unit);
    write_value(stream, field_1c8);
    write_value(stream, field_1cc);
    write_value(stream, field_1d0);
    write_value(stream, field_1d4);
    write_value(stream, field_1d8);
    write_value(stream, field_1da);
    return 1;
}

void SupplyVehicle::FUN_0054ca70()
{
    FUN_004a7810();
}

void SupplyVehicle::FUN_0054ca80()
{
    clear(loading_building, DAT_007377e0);
    clear(field_1ac, DAT_007377e0);
    if (units_to_supply.elements) {
        SupplyRequest *element = units_to_supply.elements;
        for (int n = units_to_supply.count; n; n--, element++)
            element->destruct();
        deallocate(units_to_supply.elements);
        units_to_supply.elements = 0;
    }
    units_to_supply.count = units_to_supply.room = 0;
    next_unit = -1;
    FUN_004a6ef0();
}

void SupplyVehicle::FUN_0054cb60(Level *level)
{
    FUN_004a6f70(level);
    if (loading_building && loading_building->player_part()->get_level() == level)
        clear(loading_building, DAT_007377e0);
    if (field_1ac && field_1ac->player_part()->get_level() == level)
        clear(field_1ac, DAT_007377e0);
    int count = units_to_supply.count;
    int i;
    for (i = 0; i < count; i++) {
        CActive *unit = units_to_supply.elements[i].supplied_unit;
        if (unit && unit->player_part()->get_level() == level)
            clear(units_to_supply.elements[i].supplied_unit, DAT_007377e0);
    }
    for (i = 0; i < count; i++)
        if (units_to_supply.elements[i].supplied_unit)
            break;
    if (i == count)
        next_unit = -1;
}

void SupplyVehicle::FUN_0054cce0()
{
    FUN_005358a0();
}

void SupplyVehicle::FUN_0054ccf0(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[52] = 0x2a;
    cursors[53] = 0x2a;
}

void SupplyVehicle::FUN_0054cd20(int a)
{
    if (a != 1) {
        FUN_0054d950();
        if (loading_building) {
            loading_building->FUN_00431220(this);
            clear(loading_building, DAT_007377e0);
        }
    }
    FUN_004a6000(a);
}

void SupplyVehicle::FUN_0054cd90(PlayerPart *part, int b)
{
    FUN_0054d950();
    if (loading_building) {
        loading_building->FUN_00431220(this);
        clear(loading_building, DAT_007377e0);
    }
    FUN_004a7e20(part, b);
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
        field_1d8 = 1;
        field_1d4 = frame - animation_frames[2];
    } else {
        field_1d8 = -1;
        field_1d4 = animation_frames[2] - frame;
    }
}

static __forceinline void show_frame(SupplyVehicle *unit, int frame)
{
    if (frame < unit->mesh->frames(2))
        unit->animation_frames[2] = (BYTE)frame;
}

int SupplyVehicle::FUN_0054ce00()
{
    if (FUN_004a7ef0())
        return 1;
    SupplyRequest *to;
    BYTE angle;
    WORD height;
    switch (action_state) {
    case STATE_TURN:
        if (field_1cc == 1) {
            height = field_19c.z;
            angle = field_1a2;
        } else {
            if (flies() || next_unit == -1 || next_unit >= units_to_supply.count ||
                !units_to_supply.elements[next_unit].supplied_unit)
                angle = heading;
            else
                angle = units_to_supply.elements[next_unit].supplied_unit->FUN_0054b2a0(tile_x(), tile_y(), layer()) & 0xe0;
            to = current();
            if (to)
                to->supplied_unit->FUN_005463a0_s342(30);
            height = field_1da;
        }
        turn_in_place(angle, height);
        set_action_state(STATE_GO);
        return 1;
    case STATE_GO:
    case STATE_GO_ONLY:
        if (FUN_004a90d0())
            return 1;
        if (flies())
            FUN_004a9150();
        set_done(0);
        if (action_state == STATE_GO) {
            if (field_1cc == 1) {
                field_1d0 = 40;
                set_action_state(STATE_LOAD);
                return 1;
            }
            to = current();
            if (to)
                to->supplied_unit->FUN_005463a0_s342(mesh->frames(2) * 2 + 60);
            field_1d8 = 1;
            field_1d4 = entry_values[0xcc / 4] - animation_frames[2];
            set_action_state(STATE_DOWN);
            return 1;
        }
        break;
    case STATE_LOAD:
        if (field_1d0 > 0) {
            --field_1d0;
            set_action_state(STATE_LOAD);
            return 1;
        }
        if (loading_building && loading_building->is_on == 0) {
            field_1d0 = 40;
            set_action_state(STATE_LOAD);
            return 1;
        }
        if (!loading_building) {
            if (units_to_supply.count > 0) {
                SupplyRequest *element = units_to_supply.elements;
                for (int n = units_to_supply.count; n; n--, element++) {
                    element->field_c.destruct();
                    let_go(element->supplied_unit);
                }
                units_to_supply.count = 0;
            }
        } else {
            loading_building->FUN_00431d10(this);
            hold(field_1ac, loading_building);
        }
        field_1cc = 0;
        set_done(1);
        set_action_state(0);
        return 1;
    case STATE_DOWN:
        if (field_1d4 > 0) {
            --field_1d4;
            show_frame(this, field_1d8 + animation_frames[2]);
        } else {
            field_1d0 = 30;
            set_action_state(STATE_DELIVER);
        }
        return 1;
    case STATE_DELIVER:
        if (field_1d0-- <= 0) {
            FUN_0054e490();
            lower();
            set_action_state(STATE_UP);
        } else {
            if (FUN_0054da20(&field_1da)) {
                set_action_state(STATE_DELIVER);
                return 1;
            }
            lower();
            set_action_state(STATE_UP);
        }
        return 1;
    case STATE_UP:
    case STATE_UP_FIRST:
        if (field_1d4 > 0) {
            --field_1d4;
            show_frame(this, field_1d8 + animation_frames[2]);
        } else {
            if (action_state == STATE_UP) {
                set_done(1);
                set_action_state(0);
                return 1;
            }
            set_action_state(STATE_TURN);
        }
        return 1;
    case STATE_STOP:
        field_1cc = 0;
        break;
    default:
        return 0;
    }
    set_done(1);
    set_action_state(0);
    return 1;
}

void SupplyVehicle::FUN_0054d350()
{
    int action = asked_action.action;
    if (action >= 0x17 && action <= 0x18) {
        if (action_state == 0 || (action_state >= STATE_TURN && action_state <= STATE_STOP))
            FUN_0054d430();
        else
            FUN_004a8980();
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
            FUN_004a8980();
        }
    }
}

void SupplyVehicle::FUN_0054d430()
{
    UnitAction action;
    action.action_object.object = 0;
    action.FUN_0043bc50(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_007377e0);
    switch (action.action) {
    case 0x18:
        if (next_unit == -1)
            break;
        if (next_unit < units_to_supply.count && units_to_supply.elements[next_unit].supplied_unit &&
            FUN_0054da20(&field_1da)) {
            if (field_1cc == 2 && action_state == STATE_TURN)
                break;
            if (action_state == STATE_GO || action_state == STATE_DOWN || action_state == STATE_DELIVER ||
                action_state == STATE_UP)
                break;
            if (action_state != STATE_UP_FIRST) {
                set_state(STATE_TURN);
                field_1cc = 2;
            } else {
                lower();
                set_state(STATE_UP_FIRST);
                field_1cc = 2;
            }
        } else if (action_state != STATE_DOWN && action_state != STATE_DELIVER &&
                   action_state != STATE_UP && action_state != STATE_UP_FIRST) {
            set_done(1);
            set_state(0);
            field_1cc = 0;
        } else {
            lower();
            set_done(0);
            set_state(STATE_UP);
            field_1cc = 0;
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
        if (loading_building && (BYTE)tile_x() == (BYTE)high_byte(field_19c.x) &&
            (BYTE)tile_y() == (BYTE)high_byte(field_19c.y) &&
            !((field_19c.z ^ position.z) & 0xe000)) {
            if (field_1cc == 1 && action_state == STATE_TURN)
                break;
            if (action_state == STATE_GO || action_state == STATE_LOAD)
                break;
            if (action_state != STATE_DOWN && action_state != STATE_DELIVER && action_state != STATE_UP &&
                action_state != STATE_UP_FIRST) {
                set_state(STATE_TURN);
                field_1cc = 1;
            } else {
                lower();
                set_state(STATE_UP_FIRST);
                field_1cc = 1;
            }
        } else if (action_state != STATE_DOWN && action_state != STATE_DELIVER &&
                   action_state != STATE_UP && action_state != STATE_UP_FIRST) {
            set_done(1);
            set_state(0);
            field_1cc = 0;
        } else {
            lower();
            set_done(0);
            set_state(STATE_UP);
            field_1cc = 0;
        }
        break;
    }
    release(action.action_object.object);
}

void SupplyVehicle::FUN_0054d830()
{
    FUN_004a8f40();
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
    field_1cc = 0;
    clear(field_1ac, DAT_007377e0);
    if (loading_building) {
        loading_building->FUN_00431220(this);
        clear(loading_building, DAT_007377e0);
    }
}

// The units it still has given back to the building that gave them, or to its
// part once that's gone
__forceinline void SupplyVehicle::give_back()
{
    int count = units_to_supply.count;
    for (int i = 0; i < count; i++) {
        if (field_1ac && field_1ac->flags & 2) {
            if (units_to_supply.elements[i].supplied_unit)
                field_1ac->FUN_00431740(this, units_to_supply.elements[i].supplied_unit,
                                        units_to_supply.elements[i].field_8);
        } else {
            CActive *unit = units_to_supply.elements[i].supplied_unit;
            if (unit)
                player_part()->FUN_004ceff0((Building *)this, unit,
                                            units_to_supply.elements[i].field_8);
        }
    }
}

void SupplyVehicle::FUN_0054d950()
{
    give_back();
    units_to_supply.FUN_0054f500(0, -1, 1);
    clear(field_1ac, DAT_007377e0);
    next_unit = -1;
}

int SupplyVehicle::FUN_0054da20(WORD *height)
{
    SupplyRequest *to = current();
    if (to && to->supplied_unit->flags & 2 && to->supplied_unit->flags & 4) {
        if (flies()) {
            Position point(0, 0, 0);
            int facing;
            to->supplied_unit->FUN_00414f00(&point, &facing);
            if (tile_x() != point.x >> 8 || tile_y() != high_byte(point.y) ||
                (position.z ^ point.z) & 0xe000)
                return 0;
            *height = point.z + 0x30;
            return 1;
        }
        return to->supplied_unit->FUN_0054a3e0(tile_x(), tile_y(), layer());
    }
    return 0;
}

int SupplyVehicle::FUN_0054db40(Building *building)
{
    if (loading_building != building) {
        if (!building || (building->class_bits() & OBJECT_BUILDING) != OBJECT_BUILDING ||
            building->building_kind != BUILDING_SUPPLY_CENTER || !building->player_part())
            return 0;
        WORD players = player_part()->player->player_bit;
        if (players != building->player_part()->player->player_bit)
            return 0;
        if (loading_building)
            loading_building->FUN_00431220(this);
        hold(loading_building, building);
        loading_building->FUN_00431170(this);
        if (flies()) {
            int facing;
            loading_building->FUN_004310b0(&field_19c, &facing);
            field_1a2 = (BYTE)facing;
        } else {
            loading_building->FUN_0054a5c0(&position, entry_values[38] >> 3 & 7, &field_19c);
            field_19c.z = field_19c.z == 0
                                    ? g_ground_height[field_19c.y][field_19c.x]
                                    : 0x800;
            field_19c.y = field_19c.y * 0x100 + 0x80;
            field_19c.x = field_19c.x * 0x100 + 0x80;
            field_1a2 = loading_building->FUN_0054b2a0(high_byte(field_19c.x), high_byte(field_19c.y),
                                     field_19c.z >> 13) &
                        0xe0;
        }
        loading_building->FUN_004346e0(&field_1a6);
        if (action_state == STATE_TURN || action_state == STATE_GO)
            set_state(STATE_GO_ONLY);
        else if (action_state == STATE_LOAD)
            set_state(STATE_STOP);
    }
    return 1;
}

void SupplyVehicle::FUN_0054dd60(Building *building)
{
    clear(loading_building, DAT_007377e0);
    FUN_00535960(8);
}

void SupplyVehicle::FUN_0054ddb0(int *room)
{
    give_back();
    int count = units_to_supply.count;
    int i;
    for (i = 0; i < count; i++) {
        if (loading_building) {
            int items = units_to_supply.elements[i].field_c.count;
            for (int k = 0; k < items; k++)
                loading_building->FUN_004318f0(units_to_supply.elements[i].field_c.elements[k].field_4,
                                               units_to_supply.elements[i].field_c.elements[k].field_8);
        }
    }
    if (units_to_supply.count > 0) {
        destruct_elements(units_to_supply.elements, units_to_supply.count);
        units_to_supply.count = 0;
    }
    next_unit = -1;
    field_1c8 = 0;
    *room = entry_values[0xc4 / 4];
}

int SupplyVehicle::FUN_0054df50(const SupplyRequest *what, int count, int *room)
{
    if (field_1c8 + count > (int)entry_values[0xc4 / 4]) {
        *room = entry_values[0xc4 / 4] - field_1c8;
        return 0;
    }
    int index = units_to_supply.count;
    units_to_supply.FUN_0054f500(index + 1, -1, 1);
    assign(&units_to_supply.elements[index], what);
    field_1c8 += count;
    *room = entry_values[0xc4 / 4] - field_1c8;
    return 1;
}

void SupplyVehicle::FUN_0054e070()
{
    FUN_0054e0c0();
    if (units_to_supply.count > 0) {
        next_unit = 0;
        FUN_00547ac0_s137(units_to_supply.elements[0].supplied_unit);
    } else {
        next_unit = -1;
        FUN_00547ac0_s137(0);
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
void SupplyVehicle::FUN_0054e0c0()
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
            int urgency = units_to_supply.elements[k].field_4;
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
            element.field_c.destruct();
            let_go(element.supplied_unit);
        }
        from[0] = units_to_supply.elements[i].supplied_unit->position.x;
        from[1] = units_to_supply.elements[i].supplied_unit->position.y;
    }
}

// An item it has brought no longer to bring
static __forceinline void remove_at(Class_007377e4 *array, int index)
{
    int move = array->count - (index + 1);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void SupplyVehicle::FUN_0054e490()
{
    SupplyRequest *to = current();
    if (!to)
        return;
    int count = to->field_c.count;
    int part = 0;                       // whether some of it had no room
    int i = 0;
    while (i < count) {
        Type_0054f070 *item = &to->field_c.elements[i];
        if (item->field_0 == -1) {
            if ((to->supplied_unit->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING &&
                ((Building *)to->supplied_unit)->building_kind == BUILDING_SILO) {
                ((Building *)to->supplied_unit)->FUN_0042f5b0(item->field_4);
                remove_at(&to->field_c, i);
                count--;
                continue;
            }
            if ((to->supplied_unit->class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER) {
                MineLayer *layer = (MineLayer *)to->supplied_unit;
                int room = layer->entry_values[0xd0 / 4] - layer->field_198;
                if (item->field_8 <= room) {
                    layer->FUN_00533de0(item->field_4, item->field_8);
                    remove_at(&to->field_c, i);
                    count--;
                    continue;
                }
                layer->FUN_00533de0(item->field_4, room);
                item->field_8 -= room;
                i++;
                part = 1;
                continue;
            }
        } else {
            MapObject *object = to->supplied_unit->child(item->field_0 / 2);
            if (object && item->field_0 % 2 != 0)
                object = object->child(0);
            if (object && (object->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                Weapon *weapon = (Weapon *)object;
                int room = weapon->entry_values[0x88 / 4] - weapon->ammunition;
                if (item->field_8 <= room) {
                    weapon->FUN_0044ccf0(item->field_4, item->field_8);
                    remove_at(&to->field_c, i);
                    count--;
                    continue;
                }
                weapon->FUN_0044ccf0(item->field_4, room);
                item->field_8 -= room;
                i++;
                part = 1;
                continue;
            }
        }
        i++;
        part = 1;
    }
    if (field_1ac && field_1ac->flags & 2)
        field_1ac->FUN_00431650(this, to->supplied_unit);
    if (!part && to->field_c.count > 0)
        to->field_c.count = 0;
    clear(units_to_supply.elements[next_unit].supplied_unit, DAT_007377e0);
}

// --- what its script asks -----------------------------------------------------

void SupplyVehicle::FUN_0054e730()
{
    FUN_00535e10(0x17);
}

void SupplyVehicle::FUN_0054e760()
{
    FUN_00535e10(0x18);
}

int SupplyVehicle::FUN_0054e790()
{
    if (field_1cc == 1 && (action_state == STATE_UP_FIRST || action_state == STATE_TURN ||
                           action_state == STATE_GO || action_state == STATE_LOAD))
        return 1;
    return 0;
}

int SupplyVehicle::FUN_0054e7e0()
{
    if (field_1cc == 2 && (action_state == STATE_UP_FIRST || action_state == STATE_TURN ||
                           action_state == STATE_GO || action_state == STATE_DOWN ||
                           action_state == STATE_DELIVER || action_state == STATE_UP))
        return 1;
    return 0;
}

int SupplyVehicle::FUN_0054e840()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count)
        return 0;
    for (int i = 0; i < units_to_supply.count; i++)
        if (units_to_supply.elements[i].supplied_unit)
            return 1;
    return 0;
}

int SupplyVehicle::FUN_0054e8a0(Building *building)
{
    if (building)
        return FUN_0054db40(building);
    return 0;
}

int SupplyVehicle::FUN_0054e900()
{
    if (!loading_building)
        field_19c.copy(position);
    return high_byte(field_19c.x);
}

int SupplyVehicle::FUN_0054e960()
{
    return high_byte(field_19c.y);
}

int SupplyVehicle::FUN_0054e990()
{
    return field_19c.z >> 13;
}

int SupplyVehicle::FUN_0054e9c0()
{
    if (loading_building) {
        loading_building->FUN_004346e0(&field_1a6);
    } else {
        field_1a6.x = tile_x();
        field_1a6.y = tile_y();
        field_1a6.z = layer();
    }
    return field_1a6.x;
}

int SupplyVehicle::FUN_0054ea30()
{
    return field_1a6.y;
}

int SupplyVehicle::FUN_0054ea60()
{
    return field_1a6.z;
}

CActive *SupplyVehicle::FUN_0054ea90()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count ||
        !units_to_supply.elements[next_unit].supplied_unit)
        return 0;
    return units_to_supply.elements[next_unit].supplied_unit;
}

int SupplyVehicle::FUN_0054eae0()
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
        units_to_supply.elements[next_unit].supplied_unit->FUN_00414f00(&point, &facing);
        return !(point.z & 0xe000);
    }
    return 1;
}

int SupplyVehicle::FUN_0054ebe0()
{
    if (next_unit == -1 || next_unit >= units_to_supply.count)
        return 0;
    CActive *unit = units_to_supply.elements[next_unit].supplied_unit;
    if (unit && unit->flags & 2 && unit->flags & 4)
        return 0;
    return 1;
}

int SupplyVehicle::FUN_0054ec40()
{
    if (next_unit < 0 || next_unit >= units_to_supply.count) {
        next_unit = -1;
        FUN_00547ac0_s137(0);
        return 0;
    }
    SupplyRequest *element = &units_to_supply.elements[next_unit];
    if (element->supplied_unit) {
        if (field_1ac && field_1ac->flags & 2)
            field_1ac->FUN_00431740(this, element->supplied_unit, element->field_8);
        else
            player_part()->FUN_004ceff0((Building *)this, element->supplied_unit,
                                        element->field_8);
        clear(units_to_supply.elements[next_unit].supplied_unit, DAT_007377e0);
    }
    next_unit++;
    if (next_unit >= units_to_supply.count) {
        next_unit = -1;
        FUN_00547ac0_s137(0);
        return 0;
    }
    FUN_00547ac0_s137(units_to_supply.elements[next_unit].supplied_unit);
    return 1;
}

int SupplyVehicle::FUN_0054ed70()
{
    if (next_unit >= 0 && next_unit < units_to_supply.count &&
        units_to_supply.elements[next_unit].supplied_unit) {
        DWORD kind = entry_values[38] >> 3 & 7;
        if (kind == 3 || kind == 4 || kind == 5) {
            int facing;
            units_to_supply.elements[next_unit].supplied_unit
                ->FUN_00414f00(&DAT_00789cec, &facing);
        } else {
            units_to_supply.elements[next_unit].supplied_unit->FUN_0054a5c0(&position, kind, &DAT_00789cec);
            DAT_00789cec.z = DAT_00789cec.z == 0
                                       ? g_ground_height[DAT_00789cec.y][DAT_00789cec.x]
                                       : 0x800;
            DAT_00789cec.y = DAT_00789cec.y * 0x100 + 0x80;
            DAT_00789cec.x = DAT_00789cec.x * 0x100 + 0x80;
        }
        return high_byte(DAT_00789cec.x);
    }
    DAT_00789cec.copy(position);
    return high_byte(DAT_00789cec.x);
}

int SupplyVehicle::LS_0054ed50()
{
    return high_byte(DAT_00789cec.y);
}

int SupplyVehicle::FUN_0054ef00()
{
    return DAT_00789cec.z >> 13;
}

int SupplyVehicle::FUN_0054ef30()
{
    WORD height;
    return FUN_0054da20(&height);
}

void SupplyVehicle::FUN_0054ef70()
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
            to->supplied_unit->FUN_005463a0_s342(60);
    }
}

CountedObject *SupplyVehicle::FUN_0054f060()
{
    return FUN_00412f80(8);
}
