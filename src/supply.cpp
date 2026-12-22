// The vehicles that bring a building of kind 8's ammunition to units that
// have run short (Class_007377f4, src/building.h): sent to the building to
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

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_007377e0 = 0;

// Where the unit it's going to is (0x54ed70 finds it, x returned)
extern "C" Type_004127b0 DAT_00789cec;

extern "C" void FUN_0054c4d0()
{
    DAT_00789cec.copy(Type_004127b0(0, 0, 0));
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

static __forceinline void construct(Type_0054c470 *element)
{
    element->field_0 = 0;
    array_construct(&element->field_c);
    set_vftable(&element->field_c, &Class_007377e4::vftable);
}

static __forceinline void destruct(Class_007377e4 *array)
{
    set_vftable(array, &Class_0072cd80::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

static __forceinline void destruct(Type_0054c470 *element)
{
    destruct(&element->field_c);
    let_go(element->field_0);
}

static __forceinline void destruct_out_of_line(Type_0054c470 *element)
{
    element->field_c.FUN_00438a80();
    FUN_00497010((Class_0073d150 **)&element->field_0);
}

static __forceinline void construct_elements(Type_0054c470 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            construct(elements);
}

static __forceinline void destruct_elements(Type_0054c470 *elements, int count)
{
    for (; count; count--, elements++)
        destruct(elements);
}

static __forceinline void assign(Class_007377e4 *array, const Class_007377e4 *from)
{
    array->FUN_004bd970(from->field_8, -1, 1);
    Type_0054f070 *to = array->field_4;
    const Type_0054f070 *element = from->field_4;
    for (int n = from->field_8; n; n--, to++, element++)
        *to = *element;
}

static __forceinline void assign(Type_0054c470 *element, const Type_0054c470 *from)
{
    hold(element->field_0, from->field_0);
    element->field_4 = from->field_4;
    element->field_8 = from->field_8;
    assign(&element->field_c, &from->field_c);
}

Type_0054c470 *Type_0054c470::FUN_0054c470()
{
    construct(this);
    return this;
}

void Type_0054c470::FUN_0054e430()
{
    destruct(this);
}

Type_0054c470 *Type_0054c470::FUN_0054f810(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_007377e4 *Class_007377e4::FUN_0054c490(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007377e4::FUN_0054f070(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Type_0054f070 element;
        read_value(stream, element.field_0);
        FUN_00476ea0(stream, &element.field_4);
        read_value(stream, element.field_8);
        int index = field_8;
        FUN_004bd970(index + 1, -1, 1);
        field_4[index] = element;
    }
    return 1;
}

int Class_007377e4::FUN_0054f160(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Type_0054f070 *element = &field_4[i];
        write_value(stream, element->field_0);
        FUN_00476f40(stream, element->field_4);
        write_value(stream, element->field_8);
    }
    return 1;
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->field_8 = STATUS_MISUSE

int Class_00737dc0::FUN_0054f220(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Type_0054c470 *element = field_4;
        for (int n = field_8; n; n--, element++)
            element->FUN_0054f810(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        DWORD room[sizeof(Type_0054c470) / 4];
        Type_0054c470 &element = *(Type_0054c470 *)room;
        construct(&element);
        read_object(stream, element.field_0);
        read_value(stream, element.field_4);
        read_value(stream, element.field_8);
        STREAM_PART(element.field_c, FUN_0054f070);
        int index = field_8;
        FUN_0054f500(index + 1, -1, 1);
        assign(&field_4[index], &element);
        destruct(&element);
    }
    return 1;
}

int Class_00737dc0::FUN_0054f430(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Type_0054c470 *element = &field_4[i];
        stream->FUN_006ef0b0(element->field_0);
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

Class_00737dc0 *Class_00737dc0::FUN_0054c690(unsigned flags)
{
    set_vftable(this, &Class_00737dd0::vftable);
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- made, let go of, saved ---------------------------------------------------

Class_007377f4 *Class_007377f4::FUN_0054c4f0()
{
    FUN_004a59b0();
    start(field_198, 0);
    field_19c.copy(Type_004127b0(0, 0, 0));
    field_1a6.copy(Type_004127b0(0, 0, 0));
    start(field_1ac, 0);
    array_construct(&field_1b0);
    set_vftable(&field_1b0, &Class_00737dc0::vftable);
    set_vftable(this, &vftable);
    field_c2 |= 0x10;
    field_1cc = 0;
    field_1c4 = -1;
    FUN_004b6d80(0);
    return this;
}

Class_007377f4 *Class_007377f4::FUN_0054c590(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&field_1b0, &Class_00737dd0::vftable);
    if (field_1b0.field_4) {
        Type_0054c470 *element = field_1b0.field_4;
        for (int n = field_1b0.field_8; n; n--, element++)
            destruct_out_of_line(element);
        FUN_0071e2bc(field_1b0.field_4);
        field_1b0.field_4 = 0;
    }
    set_vftable(&field_1b0, &Class_0072b394::vftable);
    let_go(field_1ac);
    let_go(field_198);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007377f4::FUN_0054c760(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, field_198);
    STREAM_PART(field_19c, FUN_006ff8e0);
    read_value(stream, field_1a2);
    read_value(stream, field_1a4);
    STREAM_PART(field_1a6, FUN_006ff8e0);
    read_object(stream, field_1ac);
    STREAM_PART(field_1b0, FUN_0054f220);
    read_value(stream, field_1c4);
    read_value(stream, field_1c8);
    read_value(stream, field_1cc);
    read_value(stream, field_1d0);
    read_value(stream, field_1d4);
    read_value(stream, field_1d8);
    read_value(stream, field_1da);
    return 1;
}

int Class_007377f4::FUN_0054c900(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->FUN_006ef0b0(field_198);
    STREAM_PART(field_19c, FUN_006ff930);
    write_value(stream, field_1a2);
    write_value(stream, field_1a4);
    STREAM_PART(field_1a6, FUN_006ff930);
    stream->FUN_006ef0b0(field_1ac);
    STREAM_PART(field_1b0, FUN_0054f430);
    write_value(stream, field_1c4);
    write_value(stream, field_1c8);
    write_value(stream, field_1cc);
    write_value(stream, field_1d0);
    write_value(stream, field_1d4);
    write_value(stream, field_1d8);
    write_value(stream, field_1da);
    return 1;
}

void Class_007377f4::FUN_0054ca70()
{
    FUN_004a7810();
}

void Class_007377f4::FUN_0054ca80()
{
    clear(field_198, DAT_007377e0);
    clear(field_1ac, DAT_007377e0);
    if (field_1b0.field_4) {
        Type_0054c470 *element = field_1b0.field_4;
        for (int n = field_1b0.field_8; n; n--, element++)
            element->FUN_0054e430();
        FUN_0071e2bc(field_1b0.field_4);
        field_1b0.field_4 = 0;
    }
    field_1b0.field_8 = field_1b0.field_c = 0;
    field_1c4 = -1;
    FUN_004a6ef0();
}

void Class_007377f4::FUN_0054cb60(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    if (field_198 && field_198->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_198, DAT_007377e0);
    if (field_1ac && field_1ac->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_1ac, DAT_007377e0);
    int count = field_1b0.field_8;
    int i;
    for (i = 0; i < count; i++) {
        Class_0072b6fc *unit = field_1b0.field_4[i].field_0;
        if (unit && unit->FUN_00477690()->FUN_004c82b0() == level)
            clear(field_1b0.field_4[i].field_0, DAT_007377e0);
    }
    for (i = 0; i < count; i++)
        if (field_1b0.field_4[i].field_0)
            break;
    if (i == count)
        field_1c4 = -1;
}

void Class_007377f4::FUN_0054cce0()
{
    FUN_005358a0();
}

void Class_007377f4::FUN_0054ccf0(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[52] = 0x2a;
    cursors[53] = 0x2a;
}

int Class_007377f4::FUN_0054cd20(int a)
{
    if (a != 1) {
        FUN_0054d950();
        if (field_198) {
            field_198->FUN_00431220(this);
            clear(field_198, DAT_007377e0);
        }
    }
    return FUN_004a6000(a);
}

void Class_007377f4::FUN_0054cd90(Class_00733b90 *part, int b)
{
    FUN_0054d950();
    if (field_198) {
        field_198->FUN_00431220(this);
        clear(field_198, DAT_007377e0);
    }
    FUN_004a7e20(part, b);
}

// --- its action ---------------------------------------------------------------

// The unit it's going to, with what it brings it; 0 if there's none
__forceinline Type_0054c470 *Class_007377f4::current()
{
    if (field_1c4 >= 0 && field_1c4 < field_1b0.field_8) {
        Type_0054c470 *element = &field_1b0.field_4[field_1c4];
        if (element->field_0)
            return element;
    }
    return 0;
}

// The mesh's third animation back to where it's when it moves
__forceinline void Class_007377f4::lower()
{
    DWORD frame = field_10[0xd4 / 4];
    if (frame > field_10[0xd0 / 4]) {
        field_1d8 = 1;
        field_1d4 = frame - field_34[2];
    } else {
        field_1d8 = -1;
        field_1d4 = field_34[2] - frame;
    }
}

static __forceinline void show_frame(Class_007377f4 *unit, int frame)
{
    if (frame < unit->field_14->frames(2))
        unit->field_34[2] = (BYTE)frame;
}

int Class_007377f4::FUN_0054ce00()
{
    if (FUN_004a7ef0())
        return 1;
    Type_0054c470 *to;
    BYTE angle;
    WORD height;
    switch (field_f8) {
    case STATE_TURN:
        if (field_1cc == 1) {
            height = field_19c.field_4;
            angle = field_1a2;
        } else {
            if (flies() || field_1c4 == -1 || field_1c4 >= field_1b0.field_8 ||
                !field_1b0.field_4[field_1c4].field_0)
                angle = field_2a;
            else
                angle = field_1b0.field_4[field_1c4].field_0->FUN_0054b2a0(tile_x(), tile_y(), layer()) & 0xe0;
            to = current();
            if (to)
                to->field_0->FUN_005463a0_s342(30);
            height = field_1da;
        }
        FUN_004a8fc0(angle, height);
        FUN_00535bb0(STATE_GO);
        return 1;
    case STATE_GO:
    case STATE_GO_ONLY:
        if (FUN_004a90d0())
            return 1;
        if (flies())
            FUN_004a9150();
        FUN_00536610(0);
        if (field_f8 == STATE_GO) {
            if (field_1cc == 1) {
                field_1d0 = 40;
                FUN_00535bb0(STATE_LOAD);
                return 1;
            }
            to = current();
            if (to)
                to->field_0->FUN_005463a0_s342(field_14->frames(2) * 2 + 60);
            field_1d8 = 1;
            field_1d4 = field_10[0xcc / 4] - field_34[2];
            FUN_00535bb0(STATE_DOWN);
            return 1;
        }
        break;
    case STATE_LOAD:
        if (field_1d0 > 0) {
            --field_1d0;
            FUN_00535bb0(STATE_LOAD);
            return 1;
        }
        if (field_198 && field_198->field_114 == 0) {
            field_1d0 = 40;
            FUN_00535bb0(STATE_LOAD);
            return 1;
        }
        if (!field_198) {
            if (field_1b0.field_8 > 0) {
                Type_0054c470 *element = field_1b0.field_4;
                for (int n = field_1b0.field_8; n; n--, element++) {
                    element->field_c.FUN_00438a80();
                    let_go(element->field_0);
                }
                field_1b0.field_8 = 0;
            }
        } else {
            field_198->FUN_00431d10(this);
            hold(field_1ac, field_198);
        }
        field_1cc = 0;
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case STATE_DOWN:
        if (field_1d4 > 0) {
            --field_1d4;
            show_frame(this, field_1d8 + field_34[2]);
        } else {
            field_1d0 = 30;
            FUN_00535bb0(STATE_DELIVER);
        }
        return 1;
    case STATE_DELIVER:
        if (field_1d0-- <= 0) {
            FUN_0054e490();
            lower();
            FUN_00535bb0(STATE_UP);
        } else {
            if (FUN_0054da20(&field_1da)) {
                FUN_00535bb0(STATE_DELIVER);
                return 1;
            }
            lower();
            FUN_00535bb0(STATE_UP);
        }
        return 1;
    case STATE_UP:
    case STATE_UP_FIRST:
        if (field_1d4 > 0) {
            --field_1d4;
            show_frame(this, field_1d8 + field_34[2]);
        } else {
            if (field_f8 == STATE_UP) {
                FUN_00536610(1);
                FUN_00535bb0(0);
                return 1;
            }
            FUN_00535bb0(STATE_TURN);
        }
        return 1;
    case STATE_STOP:
        field_1cc = 0;
        break;
    default:
        return 0;
    }
    FUN_00536610(1);
    FUN_00535bb0(0);
    return 1;
}

void Class_007377f4::FUN_0054d350()
{
    int action = field_100.field_0;
    if (action >= 0x17 && action <= 0x18) {
        if (field_f8 == 0 || (field_f8 >= STATE_TURN && field_f8 <= STATE_STOP))
            FUN_0054d430();
        else
            FUN_004a8980();
    } else {
        if (field_f8 >= STATE_TURN && field_f8 <= STATE_STOP) {
            switch (field_f8) {
            case STATE_TURN:
            case STATE_LOAD:
                FUN_00535bf0(STATE_STOP);
                break;
            case STATE_GO:
                FUN_00535bf0(STATE_GO_ONLY);
                break;
            case STATE_DOWN:
            case STATE_DELIVER:
                lower();
            case STATE_UP_FIRST:
                FUN_00535bf0(STATE_UP);
                break;
            }
        } else {
            FUN_004a8980();
        }
    }
}

void Class_007377f4::FUN_0054d430()
{
    Type_00535210 action;
    action.field_10.field_0 = 0;
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_007377e0);
    switch (action.field_0) {
    case 0x18:
        if (field_1c4 == -1)
            break;
        if (field_1c4 < field_1b0.field_8 && field_1b0.field_4[field_1c4].field_0 &&
            FUN_0054da20(&field_1da)) {
            if (field_1cc == 2 && field_f8 == STATE_TURN)
                break;
            if (field_f8 == STATE_GO || field_f8 == STATE_DOWN || field_f8 == STATE_DELIVER ||
                field_f8 == STATE_UP)
                break;
            if (field_f8 != STATE_UP_FIRST) {
                FUN_00535bf0(STATE_TURN);
                field_1cc = 2;
            } else {
                lower();
                FUN_00535bf0(STATE_UP_FIRST);
                field_1cc = 2;
            }
        } else if (field_f8 != STATE_DOWN && field_f8 != STATE_DELIVER &&
                   field_f8 != STATE_UP && field_f8 != STATE_UP_FIRST) {
            FUN_00536610(1);
            FUN_00535bf0(0);
            field_1cc = 0;
        } else {
            lower();
            FUN_00536610(0);
            FUN_00535bf0(STATE_UP);
            field_1cc = 0;
        }
        break;
    case 0x17:
        if (field_1c4 != -1) {
            int count = field_1b0.field_8;
            if (field_1c4 < count) {
                int i;
                for (i = 0; i < count; i++) {
                    Class_0072b6fc *unit = field_1b0.field_4[i].field_0;
                    if (unit && unit->field_4 & 2 && unit->field_4 & 4 &&
                        unit->FUN_00477690() == FUN_00477690())
                        break;
                }
                if (i == count)
                    field_1c4 = -1;
            } else {
                field_1c4 = -1;
            }
        }
        if (field_1c4 != -1)
            break;
        if (field_198 && (BYTE)tile_x() == (BYTE)high_byte(field_19c.field_0) &&
            (BYTE)tile_y() == (BYTE)high_byte(field_19c.field_2) &&
            !((field_19c.field_4 ^ field_24.field_4) & 0xe000)) {
            if (field_1cc == 1 && field_f8 == STATE_TURN)
                break;
            if (field_f8 == STATE_GO || field_f8 == STATE_LOAD)
                break;
            if (field_f8 != STATE_DOWN && field_f8 != STATE_DELIVER && field_f8 != STATE_UP &&
                field_f8 != STATE_UP_FIRST) {
                FUN_00535bf0(STATE_TURN);
                field_1cc = 1;
            } else {
                lower();
                FUN_00535bf0(STATE_UP_FIRST);
                field_1cc = 1;
            }
        } else if (field_f8 != STATE_DOWN && field_f8 != STATE_DELIVER &&
                   field_f8 != STATE_UP && field_f8 != STATE_UP_FIRST) {
            FUN_00536610(1);
            FUN_00535bf0(0);
            field_1cc = 0;
        } else {
            lower();
            FUN_00536610(0);
            FUN_00535bf0(STATE_UP);
            field_1cc = 0;
        }
        break;
    }
    release(action.field_10.field_0);
}

void Class_007377f4::FUN_0054d830()
{
    FUN_004a8f40();
    switch (field_f8) {
    case STATE_TURN:
    case STATE_LOAD:
        FUN_00535bf0(STATE_STOP);
        break;
    case STATE_GO:
        FUN_00535bf0(STATE_GO_ONLY);
        break;
    case STATE_DOWN:
    case STATE_DELIVER:
        lower();
    case STATE_UP_FIRST:
        FUN_00535bf0(STATE_UP);
        break;
    }
    field_1cc = 0;
    clear(field_1ac, DAT_007377e0);
    if (field_198) {
        field_198->FUN_00431220(this);
        clear(field_198, DAT_007377e0);
    }
}

// The units it still has given back to the building that gave them, or to its
// part once that's gone
__forceinline void Class_007377f4::give_back()
{
    int count = field_1b0.field_8;
    for (int i = 0; i < count; i++) {
        if (field_1ac && field_1ac->field_4 & 2) {
            if (field_1b0.field_4[i].field_0)
                field_1ac->FUN_00431740(this, field_1b0.field_4[i].field_0,
                                        field_1b0.field_4[i].field_8);
        } else {
            Class_0072b6fc *unit = field_1b0.field_4[i].field_0;
            if (unit)
                FUN_00477690()->FUN_004ceff0((Class_0072c744 *)this, unit,
                                             field_1b0.field_4[i].field_8);
        }
    }
}

void Class_007377f4::FUN_0054d950()
{
    give_back();
    field_1b0.FUN_0054f500(0, -1, 1);
    clear(field_1ac, DAT_007377e0);
    field_1c4 = -1;
}

int Class_007377f4::FUN_0054da20(WORD *height)
{
    Type_0054c470 *to = current();
    if (to && to->field_0->field_4 & 2 && to->field_0->field_4 & 4) {
        if (flies()) {
            Type_004127b0 point(0, 0, 0);
            int facing;
            to->field_0->FUN_00414f00(&point, &facing);
            if (tile_x() != point.field_0 >> 8 || tile_y() != high_byte(point.field_2) ||
                (field_24.field_4 ^ point.field_4) & 0xe000)
                return 0;
            *height = point.field_4 + 0x30;
            return 1;
        }
        return to->field_0->FUN_0054a3e0(tile_x(), tile_y(), layer());
    }
    return 0;
}

int Class_007377f4::FUN_0054db40(Class_0072c744 *building)
{
    if (field_198 != building) {
        if (!building || (building->FUN_00404110() & 0x10101) != 0x10101 ||
            building->field_fc != 8 || !building->FUN_00477690())
            return 0;
        WORD players = FUN_00477690()->field_8->field_30;
        if (players != building->FUN_00477690()->field_8->field_30)
            return 0;
        if (field_198)
            field_198->FUN_00431220(this);
        hold(field_198, building);
        field_198->FUN_00431170(this);
        if (flies()) {
            int facing;
            field_198->FUN_004310b0(&field_19c, &facing);
            field_1a2 = (BYTE)facing;
        } else {
            field_198->FUN_0054a5c0(&field_24, field_10[38] >> 3 & 7, &field_19c);
            field_19c.field_4 = field_19c.field_4 == 0
                                    ? DAT_0099c8b8[field_19c.field_2][field_19c.field_0]
                                    : 0x800;
            field_19c.field_2 = field_19c.field_2 * 0x100 + 0x80;
            field_19c.field_0 = field_19c.field_0 * 0x100 + 0x80;
            field_1a2 = field_198->FUN_0054b2a0(high_byte(field_19c.field_0), high_byte(field_19c.field_2),
                                     field_19c.field_4 >> 13) &
                        0xe0;
        }
        field_198->FUN_004346e0(&field_1a6);
        if (field_f8 == STATE_TURN || field_f8 == STATE_GO)
            FUN_00535bf0(STATE_GO_ONLY);
        else if (field_f8 == STATE_LOAD)
            FUN_00535bf0(STATE_STOP);
    }
    return 1;
}

void Class_007377f4::FUN_0054dd60(Class_0072c744 *building)
{
    clear(field_198, DAT_007377e0);
    FUN_00535960(8);
}

void Class_007377f4::FUN_0054ddb0(int *room)
{
    give_back();
    int count = field_1b0.field_8;
    int i;
    for (i = 0; i < count; i++) {
        if (field_198) {
            int items = field_1b0.field_4[i].field_c.field_8;
            for (int k = 0; k < items; k++)
                field_198->FUN_004318f0(field_1b0.field_4[i].field_c.field_4[k].field_4,
                                        field_1b0.field_4[i].field_c.field_4[k].field_8);
        }
    }
    if (field_1b0.field_8 > 0) {
        destruct_elements(field_1b0.field_4, field_1b0.field_8);
        field_1b0.field_8 = 0;
    }
    field_1c4 = -1;
    field_1c8 = 0;
    *room = field_10[0xc4 / 4];
}

int Class_007377f4::FUN_0054df50(const Type_0054c470 *what, int count, int *room)
{
    if (field_1c8 + count > (int)field_10[0xc4 / 4]) {
        *room = field_10[0xc4 / 4] - field_1c8;
        return 0;
    }
    int index = field_1b0.field_8;
    field_1b0.FUN_0054f500(index + 1, -1, 1);
    assign(&field_1b0.field_4[index], what);
    field_1c8 += count;
    *room = field_10[0xc4 / 4] - field_1c8;
    return 1;
}

void Class_007377f4::FUN_0054e070()
{
    FUN_0054e0c0();
    if (field_1b0.field_8 > 0) {
        field_1c4 = 0;
        FUN_00547ac0_s137(field_1b0.field_4[0].field_0);
    } else {
        field_1c4 = -1;
        FUN_00547ac0_s137(0);
    }
}

// About how far: the longer way and half the other
static __forceinline int distance_between(WORD x, WORD y, const Type_004127b0 &to)
{
    int down = to.field_2 - y;
    if (down < 0)
        down = -down;
    int across = to.field_0 - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

// The next each time the nearest to the one before, a step of urgency worth
// 0x300 of distance
void Class_007377f4::FUN_0054e0c0()
{
    int count = field_1b0.field_8;
    WORD from[2];
    from[0] = field_24.field_0;
    from[1] = field_24.field_2;
    Type_004127b0 to(0, 0, 0);
    for (int i = 0; i < count - 1; i++) {
        int urgent = 0;
        int nearest = 0x7fffffff;
        int best = -1;
        for (int k = i; k < count; k++) {
            to.FUN_00413220(&field_1b0.field_4[k].field_0->field_24);
            int distance = distance_between(from[0], from[1], to);
            int urgency = field_1b0.field_4[k].field_4;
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
            DWORD room[sizeof(Type_0054c470) / 4];
            Type_0054c470 &element = *(Type_0054c470 *)room;
            construct(&element);
            assign(&element, &field_1b0.field_4[best]);
            assign(&field_1b0.field_4[best], &field_1b0.field_4[i]);
            assign(&field_1b0.field_4[i], &element);
            element.field_c.FUN_00438a80();
            let_go(element.field_0);
        }
        from[0] = field_1b0.field_4[i].field_0->field_24.field_0;
        from[1] = field_1b0.field_4[i].field_0->field_24.field_2;
    }
}

// An item it has brought no longer to bring
static __forceinline void remove_at(Class_007377e4 *array, int index)
{
    int move = array->field_8 - (index + 1);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

void Class_007377f4::FUN_0054e490()
{
    Type_0054c470 *to = current();
    if (!to)
        return;
    int count = to->field_c.field_8;
    int part = 0;                       // whether some of it had no room
    int i = 0;
    while (i < count) {
        Type_0054f070 *item = &to->field_c.field_4[i];
        if (item->field_0 == -1) {
            if ((to->field_0->FUN_00404110() & 0x10101) == 0x10101 &&
                ((Class_0072c744 *)to->field_0)->field_fc == 0x14) {
                ((Class_0072c744 *)to->field_0)->FUN_0042f5b0(item->field_4);
                remove_at(&to->field_c, i);
                count--;
                continue;
            }
            if ((to->field_0->FUN_00404110() & 0x8c00101) == 0x8c00101) {
                Class_00735bc4 *layer = (Class_00735bc4 *)to->field_0;
                int room = layer->field_10[0xd0 / 4] - layer->field_198;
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
            Class_00730aec *object = to->field_0->FUN_005463a0(item->field_0 / 2);
            if (object && item->field_0 % 2 != 0)
                object = object->FUN_005463a0(0);
            if (object && (object->FUN_00404110() & 0x102) == 0x102) {
                Class_0072d8d4 *weapon = (Class_0072d8d4 *)object;
                int room = weapon->field_10[0x88 / 4] - weapon->field_80;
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
    if (field_1ac && field_1ac->field_4 & 2)
        field_1ac->FUN_00431650(this, to->field_0);
    if (!part && to->field_c.field_8 > 0) {
        FUN_0071e2bc(to->field_c.field_4);
        to->field_c.field_8 = 0;
    }
    clear(field_1b0.field_4[field_1c4].field_0, DAT_007377e0);
}

// --- what its script asks -----------------------------------------------------

void Class_007377f4::FUN_0054e730()
{
    FUN_00535e10(0x17);
}

void Class_007377f4::FUN_0054e760()
{
    FUN_00535e10(0x18);
}

int Class_007377f4::FUN_0054e790()
{
    if (field_1cc == 1 && (field_f8 == STATE_UP_FIRST || field_f8 == STATE_TURN ||
                           field_f8 == STATE_GO || field_f8 == STATE_LOAD))
        return 1;
    return 0;
}

int Class_007377f4::FUN_0054e7e0()
{
    if (field_1cc == 2 && (field_f8 == STATE_UP_FIRST || field_f8 == STATE_TURN ||
                           field_f8 == STATE_GO || field_f8 == STATE_DOWN ||
                           field_f8 == STATE_DELIVER || field_f8 == STATE_UP))
        return 1;
    return 0;
}

int Class_007377f4::FUN_0054e840()
{
    if (field_1c4 == -1 || field_1c4 >= field_1b0.field_8)
        return 0;
    for (int i = 0; i < field_1b0.field_8; i++)
        if (field_1b0.field_4[i].field_0)
            return 1;
    return 0;
}

int Class_007377f4::FUN_0054e8a0(Class_0072c744 *building)
{
    if (building)
        return FUN_0054db40(building);
    return 0;
}

int Class_007377f4::FUN_0054e900()
{
    if (!field_198)
        field_19c.copy(field_24);
    return high_byte(field_19c.field_0);
}

int Class_007377f4::FUN_0054e960()
{
    return high_byte(field_19c.field_2);
}

int Class_007377f4::FUN_0054e990()
{
    return field_19c.field_4 >> 13;
}

int Class_007377f4::FUN_0054e9c0()
{
    if (field_198) {
        field_198->FUN_004346e0(&field_1a6);
    } else {
        field_1a6.field_0 = tile_x();
        field_1a6.field_2 = tile_y();
        field_1a6.field_4 = layer();
    }
    return field_1a6.field_0;
}

int Class_007377f4::FUN_0054ea30()
{
    return field_1a6.field_2;
}

int Class_007377f4::FUN_0054ea60()
{
    return field_1a6.field_4;
}

Class_0072b6fc *Class_007377f4::FUN_0054ea90()
{
    if (field_1c4 == -1 || field_1c4 >= field_1b0.field_8 ||
        !field_1b0.field_4[field_1c4].field_0)
        return 0;
    return field_1b0.field_4[field_1c4].field_0;
}

int Class_007377f4::FUN_0054eae0()
{
    if (field_1c4 == -1 || field_1c4 >= field_1b0.field_8)
        return 0;
    Class_0072b6fc *unit = field_1b0.field_4[field_1c4].field_0;
    if (!unit || !(unit->field_4 & 2) || !(unit->field_4 & 4) ||
        unit->FUN_00477690() != FUN_00477690())
        return 0;
    if (flies()) {
        Type_004127b0 point(0, 0, 0);
        int facing;
        field_1b0.field_4[field_1c4].field_0->FUN_00414f00(&point, &facing);
        return !(point.field_4 & 0xe000);
    }
    return 1;
}

int Class_007377f4::FUN_0054ebe0()
{
    if (field_1c4 == -1 || field_1c4 >= field_1b0.field_8)
        return 0;
    Class_0072b6fc *unit = field_1b0.field_4[field_1c4].field_0;
    if (unit && unit->field_4 & 2 && unit->field_4 & 4)
        return 0;
    return 1;
}

int Class_007377f4::FUN_0054ec40()
{
    if (field_1c4 < 0 || field_1c4 >= field_1b0.field_8) {
        field_1c4 = -1;
        FUN_00547ac0_s137(0);
        return 0;
    }
    Type_0054c470 *element = &field_1b0.field_4[field_1c4];
    if (element->field_0) {
        if (field_1ac && field_1ac->field_4 & 2)
            field_1ac->FUN_00431740(this, element->field_0, element->field_8);
        else
            FUN_00477690()->FUN_004ceff0((Class_0072c744 *)this, element->field_0,
                                         element->field_8);
        clear(field_1b0.field_4[field_1c4].field_0, DAT_007377e0);
    }
    field_1c4++;
    if (field_1c4 >= field_1b0.field_8) {
        field_1c4 = -1;
        FUN_00547ac0_s137(0);
        return 0;
    }
    FUN_00547ac0_s137(field_1b0.field_4[field_1c4].field_0);
    return 1;
}

int Class_007377f4::FUN_0054ed70()
{
    if (field_1c4 >= 0 && field_1c4 < field_1b0.field_8 &&
        field_1b0.field_4[field_1c4].field_0) {
        DWORD kind = field_10[38] >> 3 & 7;
        if (kind == 3 || kind == 4 || kind == 5) {
            int facing;
            field_1b0.field_4[field_1c4].field_0
                ->FUN_00414f00(&DAT_00789cec, &facing);
        } else {
            field_1b0.field_4[field_1c4].field_0->FUN_0054a5c0(&field_24, kind, &DAT_00789cec);
            DAT_00789cec.field_4 = DAT_00789cec.field_4 == 0
                                       ? DAT_0099c8b8[DAT_00789cec.field_2][DAT_00789cec.field_0]
                                       : 0x800;
            DAT_00789cec.field_2 = DAT_00789cec.field_2 * 0x100 + 0x80;
            DAT_00789cec.field_0 = DAT_00789cec.field_0 * 0x100 + 0x80;
        }
        return high_byte(DAT_00789cec.field_0);
    }
    DAT_00789cec.copy(field_24);
    return high_byte(DAT_00789cec.field_0);
}

int Class_007377f4::LS_0054ed50()
{
    return high_byte(DAT_00789cec.field_2);
}

int Class_007377f4::FUN_0054ef00()
{
    return DAT_00789cec.field_4 >> 13;
}

int Class_007377f4::FUN_0054ef30()
{
    WORD height;
    return FUN_0054da20(&height);
}

void Class_007377f4::FUN_0054ef70()
{
    Type_0054c470 *to = current();
    if (to && !((field_24.field_4 ^ to->field_0->field_24.field_4) & 0xe000)) {
        int y = field_24.field_2 - to->field_0->field_24.field_2;
        if (y < 0)
            y = -y;
        int x = field_24.field_0 - to->field_0->field_24.field_0;
        if (x < 0)
            x = -x;
        if ((x < y ? x / 2 + y : y / 2 + x) < 0x300)
            to->field_0->FUN_005463a0_s342(60);
    }
}

void Class_007377f4::FUN_0054f060()
{
    FUN_00412f80(8);
}
