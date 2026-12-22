// The units with a list of others (Class_00733594, src/unit.h): what's asked
// of all of them at once, their places, and what the script natives ask of
// the list through the base's slots.
#include <windows.h>
#include <string.h>
#include "vehicle.h"
#include "unitbase.h"
#include "array.h"
#include "player.h"
#include "part.h"
#include "ai.h"
#include "command.h"
#include "script.h"
#include "index.h"
#include "serial.h"
#include "building.h"
#include "lists.h"
#include "resize.h"

// The null object the lists store in a slot they clear: 0, in .rdata
static Class_0073d150 *const DAT_00733590 = 0;

// The ids of the lists' own two scripts
extern "C" const GUID DAT_00748dd8;
extern "C" const GUID DAT_00748e78;

// A script told (handler 0) and its block given back
static __forceinline void end_script(Type_006ce670 *script)
{
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
    }
}

// What 0x4c5400 gives, kept until the next
extern "C" int DAT_0076cee0[7];

// What's known of a command's type (src/command.cpp)
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);

// The list's elements: a unit, held, and its place

Type_004c25a0 *Type_004c25a0::FUN_004c71f0(const Type_004c25a0 *other)
{
    *this = *other;
    return this;
}

// MFC's DestructElements for them: each one's unit let go of
inline void destruct_elements(Type_004c25a0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->~Type_004c25a0();
}

// The same, where the game calls the holder's destructor (0x404820), which
// is the element's
static __forceinline void destroy(Type_004c25a0 *elements, int count)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}

// MFC's RemoveAt with a count of one
static __forceinline void remove_at(Class_00733b48 *array, int index)
{
    int move = array->field_8 - (index + 1);
    destruct_elements(&array->field_4[index], 1);
    if (move)
        memcpy((void *)&array->field_4[index], (void *)&array->field_4[index + 1],
               move * sizeof *array->field_4);
    array->field_8--;
}

__forceinline void Class_00733b48::add(const Type_004c25a0 &element)
{
    int index = field_8;
    FUN_004c6eb0(index + 1, -1, 1);
    field_4[index].FUN_004c71f0(&element);
}

void Class_00733b48::FUN_004c6eb0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Class_00733b48 *Class_00733b48::FUN_004c7160(unsigned flags)
{
    set_vftable(this, &Class_00733b58::vftable);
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

int Class_00733b48::FUN_004c6bf0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        destroy(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; ++i) {
        Type_004c25a0 element;
        stream->FUN_006ef240((Class_0073d150 **)&element.field_0);
        if (!element.field_4.FUN_006ff990(stream))
            stream->field_8 = 2;
        read_value(stream, element.field_c);
        read_value(stream, element.field_10);
        read_value(stream, element.field_14);
        int index = field_8;
        FUN_004c6eb0(index + 1, -1, 1);
        field_4[index] = element;
    }
    return 1;
}

int Class_00733b48::FUN_004c6dc0(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; ++i) {
        Type_004c25a0 *element = &field_4[i];
        stream->FUN_006ef0b0(element->field_0);
        if (!((Type_004127b0 *)&element->field_4)->FUN_006ff930(stream))
            stream->field_8 = 2;
        write_value(stream, element->field_c);
        write_value(stream, element->field_10);
        write_value(stream, element->field_14);
    }
    return 1;
}

// Made and let go of

Class_00733594 *Class_00733594::FUN_004c12d0()
{
    FUN_0040bb80();
    set_vftable(&field_114, &Class_00733b48::vftable);
    field_114.field_4 = 0;
    field_114.field_10 = 0;
    field_114.field_c = 0;
    field_114.field_8 = 0;
    field_150 = 0;
    field_130 = 0;
    field_138 = field_13c = field_140 = field_144 = field_148 = field_14c = 0;
    field_f4 = 0;
    set_vftable(this, &vftable);
    field_154 = 8;
    field_128 = -1;
    field_158 = -1;
    return this;
}

Class_00733594 *Class_00733594::FUN_004c1360(unsigned flags)
{
    FUN_004c1390();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00733594::FUN_004c1390()
{
    set_vftable(this, &vftable);
    while (field_114.size())
        FUN_004c25a0(field_114[0].field_0, 1, 0, 0);
    Class_0072b6fc::FUN_0040c3d0();
    if (field_f4) {
        FUN_006ce230(field_f4, 4);
        end_script(field_f4);
        field_f4 = 0;
    }
    let_go(field_150);
    set_vftable(&field_114, &Class_00733b58::vftable);
    if (field_114.field_4) {
        destruct_elements(field_114.field_4, field_114.size());
        FUN_0071e2bc(field_114.field_4);
        field_114.field_4 = 0;
    }
    set_vftable(&field_114, &Class_0072b394::vftable);
    FUN_0040beb0();
}

int Class_00733594::FUN_004c1c00(Class_0073d078 *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    Type_006ce670_0 owner;
    owner.unit = this;
    if (!FUN_006ce550(stream, &field_f4, owner))
        return 0;
    if (!field_114.FUN_004c6bf0(stream))
        stream->field_8 = 2;
    read_value(stream, field_128);
    read_value(stream, field_130);
    read_value(stream, field_138);
    read_value(stream, field_13c);
    read_value(stream, field_140);
    read_value(stream, field_144);
    read_value(stream, field_148);
    read_value(stream, field_14c);
    read_value(stream, field_154);
    let_go(field_150);
    field_150 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_150);
    read_value(stream, field_f8[0]);
    read_value(stream, field_f8[1]);
    read_value(stream, field_f8[2]);
    read_value(stream, field_f8[3]);
    read_value(stream, field_f8[4]);
    read_value(stream, field_f8[5]);
    read_value(stream, field_f8[6]);
    read_value(stream, field_158);
    return 1;
}

int Class_00733594::FUN_004c1e00(Class_0073d078 *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!FUN_006ce5e0(stream, field_f4))
        return 0;
    if (!field_114.FUN_004c6dc0(stream))
        stream->field_8 = 2;
    write_value(stream, field_128);
    write_value(stream, field_130);
    write_value(stream, field_138);
    write_value(stream, field_13c);
    write_value(stream, field_140);
    write_value(stream, field_144);
    write_value(stream, field_148);
    write_value(stream, field_14c);
    write_value(stream, field_154);
    stream->FUN_006ef0b0(field_150);
    write_value(stream, field_f8[0]);
    write_value(stream, field_f8[1]);
    write_value(stream, field_f8[2]);
    write_value(stream, field_f8[3]);
    write_value(stream, field_f8[4]);
    write_value(stream, field_f8[5]);
    write_value(stream, field_f8[6]);
    write_value(stream, field_158);
    return 1;
}

int Class_00733594::FUN_004c1520(int entry, int a)
{
    if (!FUN_0040c020(entry))
        return 0;
    field_154 = 8;
    field_158 = a;
    FUN_0054c020();
    return 1;
}

void Class_00733594::FUN_004c1560(int entry, int a)
{
    if (entry != (int)field_c) {
        if (FUN_0040c020(entry))
            field_158 = a;
    } else {
        field_158 = a;
    }
}

void Class_00733594::FUN_004c1820(int which)
{
    Class_0073ceec *script;
    if (which)
        script = FUN_006cf5b0(DAT_00748e78);
    else
        script = FUN_006cf5b0(DAT_00748dd8);
    field_f4 = 0;
    if (script) {
        Type_006ce670_0 owner;
        owner.unit = this;
        field_f4 = FUN_006ce670(script, owner);
        FUN_006ce230(field_f4, 3);
        script->FUN_006cef40();
    }
}

// The script: another, by its file's id, if it's one for the list. The old
// one is told (handler 4) and let go of, the new one started (handler 3).

static __forceinline int same_id(const GUID &a, const GUID &b)
{
    return !memcmp(&a, &b, sizeof a);
}

static __forceinline GUID id_of(Type_006ce670 *script)
{
    return script->field_8.field_0->field_c8;
}

int Class_00733594::FUN_004c1880(GUID id)
{
    if (!same_id(id, DAT_0073ded8)) {
        if (field_f4 && same_id(id, id_of(field_f4)))
            return 1;
        if (FUN_00476460(this, id)) {
            if (field_f4) {
                FUN_006ce230(field_f4, 4);
                end_script(field_f4);
            }
            Class_0073ceec *script = FUN_006cf5b0(id);
            field_f4 = 0;
            if (script) {
                Type_006ce670_0 owner;
                owner.unit = this;
                field_f4 = FUN_006ce670(script, owner);
                FUN_006ce230(field_f4, 3);
            }
            FUN_004157b0();
            if (script)
                script->FUN_006cef40();
            return 1;
        }
    }
    return 0;
}

void Class_00733594::FUN_004c19a0(GUID *id)
{
    if (field_f4)
        *id = field_f4->field_8.field_0->field_c8;
    else
        *id = DAT_0073ded8;
}

void Class_00733594::FUN_004c1a00()
{
    Type_006ce670 *script = field_f4;
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
        field_f4 = 0;
    }
    FUN_0040c3d0();
}

// As a level goes: its units there, a command for something there, and the
// script's told
void Class_00733594::FUN_004c1a40(Class_0073a940 *level)
{
    FUN_0040c510(level);
    int count = field_114.field_8;
    for (int i = 0; i < count;) {
        if (field_114.field_4[i].field_0
            && field_114.field_4[i].field_0->FUN_00477690()->FUN_004c82b0() == level) {
            FUN_004c25a0(field_114.field_4[i].field_0, 1, 0, 0);
            --count;
        } else {
            ++i;
        }
    }
    if (field_150 && field_150->field_24
        && ((Class_00730aec *)field_150->field_24)->FUN_00477690()
        && ((Class_00730aec *)field_150->field_24)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_150, DAT_00733590);
    if (field_f4)
        FUN_006ce230(field_f4, 4);
}

// Given to another player, with its units: taken out of the one's lists and
// put in the other's
void Class_00733594::FUN_004c1b40(Class_00733b90 *part, int b)
{
    int i;
    FUN_00477690()->FUN_004cd620(this);
    for (i = 0; i < field_114.size(); ++i) {
        field_114[i].field_0->FUN_0040df50(0);
        field_114[i].field_0->ChangePlayer(part, b);
    }
    FUN_00410030(part, b);
    for (i = 0; i < field_114.size(); ++i)
        field_114[i].field_0->FUN_0040df50(this);
    FUN_00477690()->FUN_004cd3a0(this);
}

// The commands of types 5 to 0x8a are the script's, as a unit's are
// (0x5359e0): whether it has a handler for it
int Class_00733594::FUN_004c2020(Class_0072dd94 *command)
{
    field_154 &= 0x7fffffff;
    if (!command || command->field_c < 5 || command->field_c > 0x8a)
        return 0;
    Class_0073d150 *old = field_150;
    field_150 = command;
    if (field_150)
        ++field_150->field_8;
    release(old);
    Type_004589d0 *entry = FUN_00458a60(command->field_c);
    if (!entry)
        return 0;
    int taken = 0;
    if (field_f4) {
        switch (entry->field_6) {
        case 0:
            taken = FUN_006ce230(field_f4, command->field_c);
            break;
        case 1:
            taken = FUN_006ce280(field_f4, command->field_c, (signed char)command->field_10[0]);
            FUN_004157b0();
            break;
        case 2:
            taken = FUN_006ce280(field_f4, command->field_c, command->field_10[0]);
            FUN_004157b0();
            break;
        case 3:
            taken = FUN_006ce280(field_f4, command->field_c, (int)command->field_24);
            break;
        case 4:
            taken = FUN_006ce2c0(field_f4, command->field_c, command->field_10[0],
                                 command->field_10[1], command->field_10[2]);
            break;
        case 5:
            taken = FUN_006ce300(field_f4, command->field_c, command->field_10[0],
                                 command->field_10[1], command->field_10[2],
                                 command->field_10[3], command->field_1c);
            break;
        case 6:
            taken = FUN_006ce350(field_f4, command->field_c, command->field_10[0],
                                 command->field_10[1], command->field_10[2],
                                 command->field_10[3], command->field_10[4],
                                 command->field_10[5]);
            break;
        default:
            taken = 0;
        }
    }
    if (!taken) {
        Class_0072b6fc::FUN_0040e4b0(field_150, 0);
        clear(field_150, DAT_00733590);
    }
    return taken;
}

// Its messages, in the voice of its first unit, by that one's hit points: 0
// above two thirds, 1 above a third, 2

void Class_00733594::FUN_004c2250(int message)
{
    if (FUN_00477690()->FUN_004c8260() && field_114.size()) {
        WORD hp = field_114[0].field_0->GetHP();
        WORD most = field_114[0].field_0->FUN_005463b0_s49();
        FUN_00477690()->FUN_004cb390(
            field_114[0].field_0->field_94, message,
            hp > most * 2 / 3 ? 0 : (hp <= most / 3) + 1);
    }
}

void Class_00733594::FUN_004c2310(int message, const Type_004127b0 *position)
{
    if (FUN_00477690()->FUN_004c8260() && field_114.size()) {
        WORD hp = field_114[0].field_0->GetHP();
        WORD most = field_114[0].field_0->FUN_005463b0_s49();
        FUN_00477690()->FUN_004cb3d0(
            field_114[0].field_0->field_94, message, position,
            hp > most * 2 / 3 ? 0 : (hp <= most / 3) + 1);
    }
}

static __forceinline void swap(Type_004c25a0 &a, Type_004c25a0 &b)
{
    Type_004c25a0 old(a);
    a = b;
    b = old;
}

// Another made the first: the places from its own, and the two swapped
void Class_00733594::FUN_004c23d0(int index)
{
    if (index) {
        int x = field_114.field_4[index].field_4.field_0 - field_114.field_4[0].field_4.field_0;
        int y = field_114.field_4[index].field_4.field_2 - field_114.field_4[0].field_4.field_2;
        for (int i = 0; i < field_114.field_8; ++i) {
            field_114.field_4[i].field_4.field_0 -= x;
            field_114.field_4[i].field_4.field_2 -= y;
        }
        swap(field_114.field_4[0], field_114.field_4[index]);
    }
}

// A unit let go of. One that moves is only marked (if asked), unless it's
// forced; with none left in the mission's own level, the list isn't live any
// more, and its player told.
int Class_00733594::FUN_004c25a0(Class_0073d150 *unit, int force, int told, int mark)
{
    int i;
    if (!force && ((Class_0072b6fc *)unit)->IsMoving()) {
        if (mark) {
            for (i = 0; i < field_114.size(); ++i) {
                if (field_114[i].field_0 == unit) {
                    field_114[i].field_14 |= 0x40;
                    return 0;
                }
            }
        }
        return 0;
    }
    field_24.copy(field_114[0].field_0->field_24);
    for (i = 0; i < field_114.size(); ++i) {
        if (field_114[i].field_0 == unit) {
            unit->field_4 &= ~0x400000;
            ((Class_0072b6fc *)unit)->FUN_0040df00(0, 0);
            if (i == 0 && field_114.size() > 1) {
                FUN_004c23d0(1);
                remove_at(&field_114, 1);
            } else {
                remove_at(&field_114, i);
            }
            if (FUN_0049bd90_s295())
                ((Class_0072b6fc *)unit)->FUN_00410640(0, 1);
            break;
        }
    }
    if (!field_114.size() && FUN_00477690()
        && FUN_00477690()->field_8->field_4c == 1) {
        field_4 &= ~2;
        if (told)
            FUN_004107d0(12, &field_24, 0);
    }
    return 1;
}

// A unit joins, if it doesn't move and is of the list's kind: on the
// ground (0, 1), afloat (2), flying (3 to 5). The first sets the kind.
int Class_00733594::FUN_004c2a70(Class_0072b6fc *unit)
{
    if (unit->IsMoving())
        return 0;
    if (!field_114.field_8) {
        field_128 = 0;
        field_138 = unit->field_24.field_0;
        field_13c = unit->field_24.field_2;
        field_140 = unit->field_24.field_4 >> 13;
        field_144 = field_138;
        field_148 = field_13c;
        field_14c = field_140;
    }
    if (!(field_154 & 7)) {
        switch (unit->field_10[38] >> 3 & 7) {
        case 0:
        case 1:
            field_154 = field_154 & ~7 | 2;
            break;
        case 2:
            field_154 = field_154 & ~7 | 4;
            break;
        case 3:
        case 4:
        case 5:
            field_154 = field_154 & ~7 | 1;
            break;
        }
    }
    switch (unit->field_10[38] >> 3 & 7) {
    case 0:
    case 1:
        if (!(field_154 & 2))
            return 0;
        break;
    case 2:
        if (!(field_154 & 4))
            return 0;
        break;
    case 3:
    case 4:
    case 5:
        if (!(field_154 & 1))
            return 0;
        break;
    }
    {
        Type_004c25a0 added;
        added.field_0 = unit;
        if (unit)
            ++unit->field_8;
        added.field_14 = 0;
        field_114.add(added);
        Type_004c25a0 *first = field_114.field_4;
        Type_004c25a0 *last = &first[field_114.field_8 - 1];
        Class_0073d150 *old = last->field_0;
        last->field_0 = unit;
        if (unit)
            ++unit->field_8;
        release(old);
        last->field_4.field_0 =
            (last->field_0->field_24.field_0 - first->field_0->field_24.field_0) >> 8;
        last->field_4.field_2 =
            (last->field_0->field_24.field_2 - first->field_0->field_24.field_2) >> 8;
        last->field_4.field_4 = 0;
        last->field_c = 0;
        last->field_10 = 0;
        last->field_14 = 0;
        unit->field_4 |= 0x400000;
        ((Class_00732688 *)unit)->field_130 = 0;
        FUN_004c2860();
        if (FUN_0049bd90_s134() || FUN_0049bd90_s133() || FUN_0049bd90_s132()) {
            if (!unit->FUN_00477690()->FUN_004c8ff0()->FUN_0057a420()) {
                FUN_00410bf0(2);
                for (int i = 0; i < field_114.field_8; ++i)
                    field_114.field_4[i].field_0->FUN_00547ac0_s116(2);
            }
        }
    }
    return 1;
}

static __forceinline DWORD least(const DWORD &a, const DWORD &b)
{
    return a < b ? a : b;
}

// The slowest speeds, by the kinds of ground
void Class_00733594::FUN_004c2860()
{
    field_f8[0] = 0;
    field_f8[1] = 0;
    field_f8[2] = 0;
    field_f8[3] = 0;
    field_f8[4] = 0;
    field_f8[5] = 0;
    field_f8[6] = 0;
    if (field_114.size()) {
        field_f8[0] = field_114[0].field_0->field_10[31];
        field_f8[1] = field_114[0].field_0->field_10[32];
        field_f8[2] = field_114[0].field_0->field_10[33];
        field_f8[3] = field_114[0].field_0->field_10[34];
        field_f8[4] = field_114[0].field_0->field_10[35];
        field_f8[5] = field_114[0].field_0->field_10[36];
        field_f8[6] = field_114[0].field_0->field_10[37];
    }
    for (int i = 1; i < field_114.size(); ++i) {
        field_f8[0] = least(field_f8[0], field_114[i].field_0->field_10[31]);
        field_f8[1] = least(field_f8[1], field_114[i].field_0->field_10[32]);
        field_f8[2] = least(field_f8[2], field_114[i].field_0->field_10[33]);
        field_f8[3] = least(field_f8[3], field_114[i].field_0->field_10[34]);
        field_f8[4] = least(field_f8[4], field_114[i].field_0->field_10[35]);
        field_f8[5] = least(field_f8[5], field_114[i].field_0->field_10[36]);
        field_f8[6] = least(field_f8[6], field_114[i].field_0->field_10[37]);
    }
}

// What a click on each kind of thing does (0x4a9160 is a vehicle's own)
void Class_00733594::FUN_004c2dd0(int *cursors)
{
    if (field_154 & 2) {
        cursors[1] = 8;
        cursors[3] = 8;
        cursors[6] = 8;
        cursors[29] = 9;
        cursors[31] = 9;
        cursors[33] = 9;
        cursors[63] = 8;
        cursors[34] = 9;
        cursors[35] = 9;
        cursors[36] = 10;
        cursors[37] = 10;
        cursors[56] = 9;
    }
    if (field_f8[4]) {
        cursors[4] = 8;
        cursors[5] = 8;
    }
    if (field_154 & 1) {
        cursors[1] = 8;
        cursors[2] = 8;
        cursors[3] = 8;
        cursors[4] = 8;
        cursors[5] = 8;
        cursors[6] = 8;
        cursors[63] = 8;
        cursors[36] = 10;
        cursors[37] = 10;
        cursors[56] = 9;
    }
    for (int i = 0; i < field_114.size(); ++i) {
        if (field_114[i].field_0->FUN_00546c40_s294() & 1) {
            cursors[17] = 16;
            cursors[18] = 16;
            cursors[19] = 16;
            cursors[20] = 16;
            cursors[21] = 16;
            cursors[22] = 16;
            cursors[27] = 16;
            cursors[28] = 16;
            cursors[60] = 16;
            break;
        }
    }
}

int Class_00733594::FUN_004c32c0(int slot, LSType_00715ff0 *out)
{
    const WCHAR *text;
    if (field_f4->field_8.field_0->field_84.field_4[slot].field_0)
        text = field_f4->field_8.field_0->FUN_006cfa00(slot, field_f4->variables());
    else
        text = LSDAT_0077ae2c;
    if (text && *text) {
        out->assign(text);
        return 1;
    }
    return 0;
}

// What stands on its units' tiles, cleared as a route is looked for, and put
// back

static __forceinline int way_out(Class_00730aec *unit)
{
    if (unit->field_4 & 0x1000 && unit->field_4 & 0x2000)
        return (int)((Class_00732688 *)unit)->field_128 & 7;
    return -1;
}

void Class_00733594::FUN_004c3370(int found)
{
    int i;
    if (found) {
        for (i = 0; i < field_114.size(); ++i) {
            if (!(field_114[i].field_0->field_4 & 2)) {
                int move = field_114.size() - (i + 1);
                destroy(&field_114[i], 1);
                if (move)
                    memcpy((void *)&field_114[i], (void *)&field_114.field_4[i + 1],
                           move * sizeof *field_114.field_4);
                field_114.field_8--;
                --i;
            } else {
                Class_00730aec *unit = field_114[i].field_0;
                int x = high_byte(unit->field_24.field_0);
                int y = high_byte(unit->field_24.field_2);
                int layer = unit->field_24.field_4 >> 13;
                field_114[i].field_c = occupant(x, y, layer);
                if (field_114[i].field_c != 4 && field_114[i].field_c)
                    set_occupant(x, y, layer, 0);
                field_114[i].field_10 = 0;
                if (field_114[i].field_0->field_4 & 0x2000) {
                    step(x, y, way_out(field_114[i].field_0));
                    field_114[i].field_10 =
                        occupant(x, y, field_114[i].field_0->field_24.field_4 >> 13);
                    if (field_114[i].field_10 != 4 && field_114[i].field_10)
                        set_occupant(x, y, layer, 0);
                }
            }
        }
    } else {
        for (i = 0; i < field_114.size(); ++i) {
            if (!(field_114[i].field_0->field_4 & 2)) {
                remove_at(&field_114, i);
                --i;
            } else {
                field_114[i].field_c = 0;
                field_114[i].field_10 = 0;
            }
        }
    }
}

void Class_00733594::FUN_004c3680()
{
    for (int i = 0; i < field_114.field_8; ++i) {
        int x = high_byte(field_114.field_4[i].field_0->field_24.field_0);
        int y = high_byte(field_114.field_4[i].field_0->field_24.field_2);
        int layer = field_114.field_4[i].field_0->field_24.field_4 >> 13;
        if (field_114.field_4[i].field_c != 4 && field_114.field_4[i].field_c)
            set_occupant(x, y, layer, field_114.field_4[i].field_c);
        if (field_114.field_4[i].field_0->field_4 & 0x2000) {
            step(x, y, way_out(field_114.field_4[i].field_0));
            if (field_114.field_4[i].field_10 != 4 && field_114.field_4[i].field_10)
                set_occupant(x, y, layer, field_114.field_4[i].field_10);
        }
    }
}

int Class_00733594::FUN_004c51b0(int index, unsigned __int64 route, int x, int y, int layer)
{
    for (int i = 0; i < route >> 59; ++i) {
        int way = (int)(route >> i * 3) & 7;
        int to_y = y;
        int to_x = x;
        if (way == 1 || way == 6)
            ++to_x;
        if (way == 7) {
            --to_x;
            ++to_y;
        } else if (way == 2 || way == 6) {
            ++to_y;
        }
        if (!(DAT_008dc8a0[to_y][to_x] & 1 << ((way / 4 + layer * 2 + 2) * 2 + way % 2)))
            return 0;
        step(x, y, way);
        DWORD kind = field_114[index].field_0->field_10[38] >> 3 & 7;
        if (kind == 1 && !field_f8[4])
            kind = 0;
        Class_0073a9c8 *region = region_at(x, y, layer, kind);
        if (!region)
            return 0;
        if ((region->field_10 >> 1 & 3) != kind)
            return 0;
        if (occupant(x, y, layer) == 4)
            return 0;
    }
    return 1;
}

int Class_00733594::FUN_004c5560(Class_00732c54 *regions, unsigned __int64 route,
                                 Class_0072b6fc *unit)
{
    int x = high_byte(unit->field_24.field_0);
    int y = high_byte(unit->field_24.field_2);
    int layer = unit->field_24.field_4 >> 13;
    DWORD kind = unit->field_10[38] >> 3 & 7;
    if (!unit->FUN_0040def0())
        return 0;
    Class_0073a9c8 *region = region_at(x, y, layer, kind);
    if (!region || (region->field_10 >> 1 & 3) != kind)
        region = 0;
    regions->add(region);
    for (int i = 0; i < (int)(route >> 59); ++i) {
        step(x, y, (int)(route >> i * 3) & 7);
        Class_0073a9c8 *next = region_at(x, y, layer, kind);
        if (!next)
            return 0;
        if ((next->field_10 >> 1 & 3) != kind)
            return 0;
        if (region != next) {
            regions->add_inline(next);
            region = next;
        }
    }
    return 1;
}

// The first one's route for another, once it has been sent (bit 3): the
// regions it goes through are added to the array
__int64 Class_00733594::FUN_004c59f0(Class_0072b6fc *unit, Class_00732c54 *regions)
{
    for (int i = 0; i < field_114.field_8; ++i) {
        if (field_114.field_4[i].field_0 == unit) {
            if (field_114.field_4[i].field_14 & 8) {
                field_114.field_4[i].field_14 &= ~8;
                if (FUN_004c5560(regions, field_130, unit))
                    return field_130 | (__int64)0x400000000000000;
                FUN_004c3370(field_114.field_4[i].field_14 & 0x20);
                field_114.field_4[i].field_14 &= ~0x20;
                return 0;
            }
            FUN_004c3370(field_114.field_4[i].field_14 & 0x20);
            field_114.field_4[i].field_14 &= ~0x20;
            return 0;
        }
    }
    return 0;
}

// Stopped where its first unit is, or steps to; the others by it
static __forceinline int within(const int &value, const int &low, const int &high)
{
    return value < low ? low : value > high ? high : value;
}

// One of the units sent to its place around a point, inside its level's edges
__forceinline void Class_00733594::send(int i, const int &x, const int &y, const int &layer)
{
    int high = field_114.field_4[i].field_0->FUN_0049bd90_s94();
    int low = field_114.field_4[i].field_0->FUN_0049bd90_s92();
    int to_y = field_114.field_4[i].field_4.field_2 + y;
    int right = field_114.field_4[i].field_0->FUN_0049bd90_s93();
    int left = field_114.field_4[i].field_0->FUN_0049bd90_s91();
    int to_x = field_114.field_4[i].field_4.field_0 + x;
    if (to_y < low)
        to_y = low;
    else if (to_y > high)
        to_y = high;
    field_114.field_4[i].field_0->MoveToPoint(within(to_x, left, right), to_y, layer);
}

void Class_00733594::FUN_004c65e0()
{
    int x, y, z;
    BYTE angle;
    ((Class_00732688 *)field_114[0].field_0)->FUN_004b29a0(&x, &y, &z, &angle);
    field_138 = x;
    field_144 = x;
    field_13c = y;
    field_148 = y;
    field_140 = z;
    field_14c = z;
    for (int i = 1; i < field_114.size(); ++i) {
        field_114[i].field_14 &= ~0x20;
        field_114[i].field_0->MoveToPoint(
            within(field_114[i].field_4.field_0 + x,
                   field_114[i].field_0->FUN_0049bd90_s91(),
                   field_114[i].field_0->FUN_0049bd90_s93()),
            within(field_114[i].field_4.field_2 + y,
                   field_114[i].field_0->FUN_0049bd90_s92(),
                   field_114[i].field_0->FUN_0049bd90_s94()),
            z);
    }
}

// What's asked of all of them

int Class_00733594::FUN_004c14c0(int a)
{
    int all = 0;
    for (int i = 0; i < field_114.field_8; ++i) {
        Class_0072b6fc *unit = field_114.field_4[i].field_0;
        if (unit->field_4 & 2)
            all |= unit->FUN_0054b6c0(a);
    }
    return all;
}

void Class_00733594::FUN_004c2230(Class_0072dd94 *command, int b)
{
    Class_0072b6fc::FUN_0040e4b0(command, b);
}

void Class_00733594::FUN_004c2820(Class_0072dd94 *command)
{
    for (int i = 0; i < field_114.field_8; ++i)
        field_114.field_4[i].field_0->FUN_005463a0_s346(command);
}

void Class_00733594::FUN_004c2d70(int on, int told)
{
    Class_0072b6fc::FUN_00410640(on, told);
    for (int i = 0; i < field_114.field_8; ++i)
        field_114.field_4[i].field_0->FUN_00410640(on, 0);
}

// Its units' hit points, the most they can have, how many they are, and
// what slot 351 says of them, -1 if it says so of all

void Class_00733594::FUN_004c2eb0(int *hp, int *max_hp, int *count, int *ammo)
{
    *hp = 0;
    *max_hp = 0;
    *ammo = -1;
    *count = field_114.field_8;
    for (int i = 0; i < field_114.field_8; ++i) {
        *hp += field_114.field_4[i].field_0->GetHP();
        *max_hp += field_114.field_4[i].field_0->FUN_005463b0_s49();
        int left = field_114.field_4[i].field_0->FUN_00415120();
        if (left != -1) {
            if (*ammo == -1)
                *ammo = 0;
            *ammo += left;
        }
    }
}

Class_0072b6fc *Class_00733594::FUN_004c2f70()
{
    if (field_114.field_8)
        return field_114.field_4[field_128].field_0;
    return 0;
}

// Whether a unit is in its place: +4 and +6 from the first, in its layer

int Class_00733594::FUN_004c37c0(int index)
{
    Type_004c25a0 *element = &field_114.field_4[index];
    Class_00730aec *unit = element->field_0;
    Class_00730aec *first = field_114.field_4->field_0;
    if ((high_byte(unit->field_24.field_0)) - (high_byte(first->field_24.field_0)) == element->field_4.field_0
        && (high_byte(unit->field_24.field_2)) - (high_byte(first->field_24.field_2)) == element->field_4.field_2
        && !((first->field_24.field_4 ^ unit->field_24.field_4) & 0xe000))
        return 1;
    return 0;
}

void Class_00733594::FUN_004c4150(Class_0072b6fc *unit)
{
    FUN_004c25a0(unit, 1, 1, 0);
}

// Its units into another list, those that move aside

int Class_00733594::FUN_004c4170(Class_00733594 *list, int b)
{
    if (!list || list == this)
        return 0;
    int count = field_114.field_8;
    for (int i = 0; i < count;) {
        if (!field_114.field_4[i].field_0->IsMoving()) {
            Class_0072b6fc *unit = field_114.field_4[i].field_0;
            if (unit)
                ++unit->field_8;
            FUN_004c25a0(unit, 0, 0, 0);
            unit->FUN_0040df00(list, 1);
            --count;
            release(unit);
        } else {
            ++i;
        }
    }
    if (!field_114.field_8)
        FUN_00476a20(0);
    field_4 &= ~2;
    return 1;
}

int Class_00733594::FUN_004c4260()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < field_114.field_8; ++i) {
        sum += field_114.field_4[i].field_0->field_24.field_0;
        ++count;
    }
    return sum / count;
}

int Class_00733594::FUN_004c4290()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < field_114.field_8; ++i) {
        sum += field_114.field_4[i].field_0->field_24.field_2;
        ++count;
    }
    return sum / count;
}

void Class_00733594::FUN_004c48f0(int a)
{
    Class_0072b6fc::FUN_0040e4b0(field_150, a);
    clear(field_150, DAT_00733590);
}

// Whose side an object is on, whether its player sees it

int Class_00733594::FUN_004c49c0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_enemy(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4a40(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_neutral(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4ac0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_friend(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4b40(Class_007372b8 *object)
{
    if (object) {
        WORD side = FUN_00477690()->field_8->field_30;
        return object->FUN_0054b6c0(side);
    }
    return 0;
}

// Its level's edges, inside the border: left, top, right and bottom

int Class_00733594::FUN_004c4ba0()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.left;
    return edge + FUN_00477690()->FUN_004c82b0()->field_34 + 1;
}

int Class_00733594::FUN_004c4c00()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.top;
    return edge + FUN_00477690()->FUN_004c82b0()->field_34 + 1;
}

int Class_00733594::FUN_004c4c60()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.right;
    return edge - FUN_00477690()->FUN_004c82b0()->field_34 - 1;
}

int Class_00733594::FUN_004c4cc0()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.bottom;
    return edge - FUN_00477690()->FUN_004c82b0()->field_34 - 1;
}

static inline int apart(int a, int b)
{
    int d = a - b;
    return d < 0 ? -d : d;
}

int Class_00733594::FUN_004c4d30(int x, int y)
{
    Class_00730aec *first = field_114.field_4->field_0;
    int down = apart(high_byte(first->field_24.field_2), y);
    int along = apart(high_byte(first->field_24.field_0), x);
    if (along < down)
        return along / 2 + down;
    return down / 2 + along;
}

int Class_00733594::FUN_004c4d90()
{
    for (int i = 0; i < field_114.field_8; ++i)
        if (field_114.field_4[i].field_0->FUN_0049bd90_s131())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4de0()
{
    for (int i = 0; i < field_114.field_8; ++i)
        if (field_114.field_4[i].field_0->FUN_0049bd90_s132())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4e30()
{
    for (int i = 0; i < field_114.field_8; ++i)
        if (field_114.field_4[i].field_0->FUN_0049bd90_s133())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4e80()
{
    for (int i = 0; i < field_114.field_8; ++i)
        if (field_114.field_4[i].field_0->FUN_0049bd90_s134())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c6590()
{
    for (int i = 0; i < field_114.field_8; ++i)
        if (field_114.field_4[i].field_0->IsMoving())
            return 1;
    return 0;
}

void Class_00733594::FUN_004c5160()
{
    for (int i = 0; i < field_114.field_8; ++i) {
        field_114.field_4[i].field_4.field_0 = i % 4;
        field_114.field_4[i].field_4.field_2 = i / 4;
    }
}

// Its speeds, by the kinds of ground; the last three are a unit's own where
// the list has 0

const int *Class_00733594::FUN_004c5400(Class_0072b6fc *unit)
{
    DAT_0076cee0[0] = field_f8[0];
    DAT_0076cee0[1] = field_f8[1];
    DAT_0076cee0[2] = field_f8[2];
    DAT_0076cee0[3] = field_f8[3];
    DAT_0076cee0[4] = field_f8[4];
    if (!field_f8[4])
        DAT_0076cee0[4] = unit->field_10[35];
    DAT_0076cee0[5] = field_f8[5];
    if (!field_f8[5])
        DAT_0076cee0[5] = unit->field_10[36];
    DAT_0076cee0[6] = field_f8[6];
    return DAT_0076cee0;
}

void Class_00733594::FUN_004c54b0(int on)
{
    for (int i = 0; i < field_114.size(); ++i) {
        if (on) {
            field_114[i].field_14 |= 1;
            // The game takes the unit's place from itself, so always 0
            field_114[i].field_4.field_0 = (field_114[i].field_0->field_24.field_0
                                            - field_114[i].field_0->field_24.field_0) >> 8;
            field_114[i].field_4.field_2 = (field_114[i].field_0->field_24.field_2
                                            - field_114[i].field_0->field_24.field_2) >> 8;
        } else {
            field_114[i].field_14 &= ~1;
        }
    }
}

void Class_00733594::FUN_004c5ae0(int)
{
    FUN_004c3680();
}

void Class_00733594::FUN_004c5af0(Class_0073d150 *unit)
{
    for (int i = 0; i < field_114.field_8; ++i) {
        if (field_114.field_4[i].field_0 == unit) {
            field_114.field_4[i].field_14 |= 4;
            field_114.field_4[i].field_14 &= ~0x10;
        }
    }
}

int Class_00733594::FUN_004c5b40(Class_0072b6fc *unit, Class_0072b6fc *other)
{
    if (unit->FUN_0040def0() != other->FUN_0040def0())
        return 0;
    int found = -1;
    for (int i = 0; i < field_114.field_8; ++i) {
        if (field_114.field_4[i].field_0 == other && field_114.field_4[i].field_14 & 4)
            return 0;
        if (field_114.field_4[i].field_0 == unit)
            found = i;
    }
    if (found >= 0)
        field_114.field_4[found].field_14 |= 0x10;
    return 1;
}

int Class_00733594::FUN_004c6730()
{
    return high_byte(field_114.field_4->field_0->field_24.field_0);
}

int Class_00733594::FUN_004c6750()
{
    return high_byte(field_114.field_4->field_0->field_24.field_2);
}

int Class_00733594::FUN_004c6770()
{
    return field_114.field_4->field_0->field_24.field_4 >> 13;
}

// The places turned, by the angle: a quarter, a half, three quarters

void Class_00733594::FUN_004c6b00(int angle)
{
    int i;
    switch (angle) {
    case 0x40:
        for (i = 0; i < field_114.field_8; ++i) {
            short x = field_114.field_4[i].field_4.field_0;
            field_114.field_4[i].field_4.field_0 = field_114.field_4[i].field_4.field_2;
            field_114.field_4[i].field_4.field_2 = -x;
        }
        break;
    case 0x80:
        for (i = 0; i < field_114.field_8; ++i)
            field_114.field_4[i].field_4.field_0 = -field_114.field_4[i].field_4.field_0;
        break;
    case 0xc0:
        for (i = 0; i < field_114.field_8; ++i) {
            short x = field_114.field_4[i].field_4.field_0;
            field_114.field_4[i].field_4.field_0 = -field_114.field_4[i].field_4.field_2;
            field_114.field_4[i].field_4.field_2 = x;
        }
        break;
    }
}

// Set of a speed and its third in what the search is given
static __forceinline void fill_speeds(Type_00564e10 &speeds, const DWORD *by_kind)
{
    speeds.field_0 = (WORD)by_kind[0];
    speeds.field_2 = (WORD)by_kind[2];
    speeds.field_4 = speeds.field_0 * 3;
    speeds.field_6 = speeds.field_2 * 3;
    speeds.field_8 = (WORD)by_kind[1];
    speeds.field_a = speeds.field_0;
    speeds.field_c = (WORD)by_kind[3];
    speeds.field_e = speeds.field_2;
    speeds.field_10 = (WORD)by_kind[4];
    speeds.field_12 = (WORD)by_kind[5];
    speeds.field_14 = speeds.field_10 * 3;
    speeds.field_16 = 0;
    speeds.field_18 = 0;
    speeds.field_1e = 0;
    speeds.field_1c = 0;
}

// Its units sent to a point, each to its place. All of them follow the first
// one's route, if there's one for the first few steps (bit 3): it's found
// here, the units' own tiles taken as free, and where it leads (+0x144) is
// where the others' places are counted from. At a building's way in, the
// search goes on from the building's point behind it, three steps at most.
void Class_00733594::FUN_004c3840(int x, int y, int layer)
{
    if (field_114.field_8 == 0) {
        field_138 = x;
        field_144 = x;
        field_13c = y;
        field_148 = y;
        field_140 = layer;
        field_14c = layer;
        return;
    }
    if (!(field_154 & 1) && !(field_154 & 0x10000000)) {
        FUN_004c3370(1);
        WORD limits[8];
        limits[0] = 0;
        limits[1] = 0x40;
        limits[2] = 0x100;
        limits[3] = 0x1000;
        limits[4] = 0xffff;
        limits[5] = 0xffff;
        limits[6] = 0xffff;
        limits[7] = 0;
        Type_00564e10 speeds;
        fill_speeds(speeds, field_f8);
        Class_00732c54 regions;
        regions.start();
        __try {
            Class_00730aec *first = field_114.field_4->field_0;
            field_130 = FUN_00564e10(high_byte(first->field_24.field_0), high_byte(first->field_24.field_2),
                                     first->field_24.field_4 >> 13, x, y, layer,
                                     field_154 & 4 ? 2 : field_f8[4] != 0, &speeds, limits, &regions);
        } __except (1) {
            field_130 = 0;
        }
        regions.FUN_0063b4f0(0, -1, 1);
        field_144 = high_byte(field_114.field_4->field_0->field_24.field_0);
        field_148 = high_byte(field_114.field_4->field_0->field_24.field_2);
        field_14c = field_114.field_4->field_0->field_24.field_4 >> 13;
        field_138 = x;
        field_13c = y;
        field_140 = layer;
        unsigned __int64 route = field_130;
        int i;
        for (i = 0; i < route >> 59; ++i)
            step(field_144, field_148, (int)(route >> i * 3) & 7);
        if (occupant(field_144, field_148, field_14c) == 4) {
            Class_0073d150 *object = 0;
            FUN_005488c0(field_144, field_148, field_14c, &object);
            if ((object->FUN_00404110() & 0x10101) == 0x10101) {
                Class_0072c744 *building = ((Class_0072c744 *)object)->FUN_00430d00();
                if (building)
                    ++building->field_8;
                if (building) {
                    Type_004127b0 point(0, 0, 0);
                    int direction;
                    building->FUN_005e4480_s331(&point, &direction);
                    field_144 = point.field_0 >> 8;
                    field_148 = point.field_2 >> 8;
                    field_14c = building->field_24.field_4 >> 13;
                    unsigned __int64 on = 0;
                    __try {
                        on = FUN_00564e10(point.field_0 >> 8, point.field_2 >> 8,
                                          building->field_24.field_4 >> 13, x, y, layer,
                                          field_154 & 4 ? 2 : field_f8[4] != 0, &speeds, limits,
                                          &regions);
                    } __except (1) {
                    }
                    for (int n = 0; n < ((int)(on >> 59) < 3 ? (int)(on >> 59) : 3); ++n)
                        step(field_144, field_148, (int)(on >> n * 3) & 7);
                    release(building);
                }
            }
            release(object);
        }
        for (i = 0; i < field_114.field_8; ++i) {
            field_114.field_4[i].field_14 |= 0x20;
            send(i, field_144, field_148, field_14c);
        }
        FUN_004c3680();
        for (i = 0; i < field_114.field_8; ++i) {
            if (!field_114.field_4[i].field_0->IsMoving() && FUN_004c37c0(i)
                && FUN_004c51b0(i, field_130, high_byte(field_114.field_4[i].field_0->field_24.field_0),
                                high_byte(field_114.field_4[i].field_0->field_24.field_2),
                                field_114.field_4[i].field_0->field_24.field_4 >> 13)
                && !(field_114.field_4[i].field_14 & 0x10))
                field_114.field_4[i].field_14 |= 8;
            else
                field_114.field_4[i].field_14 &= ~8;
        }
        for (i = 0; i < field_114.field_8; ++i)
            field_114.field_4[i].field_14 &= ~0x14;
        destruct_array(&regions, &Class_00732c54::vftable, (Class_0073d168 **)0);
    } else {
        field_138 = x;
        field_144 = x;
        field_13c = y;
        field_148 = y;
        field_140 = layer;
        field_14c = layer;
        for (int i = 0; i < field_114.field_8; ++i)
            send(i, x, y, layer);
    }
}

// A command waiting (+0xd4) is given; units marked to leave (bit 6) leave as
// they stop. Once all have arrived (bit 2), the first one's route leads on;
// with nowhere left to go, those not in their places are sent to them. If any
// of this faults, the list is taken as empty.
int Class_00733594::FUN_004c42c0(int)
{
    __try {
        Class_0072dd94 *command = field_d4;
        if (command) {
            ++command->field_8;
            clear(field_d4, DAT_00733590);
            FUN_005463a0_s346(command);
            release(command);
        }
        int i;
        if (field_114.field_8) {
            FUN_006ce4f0(field_f4);
            int arrived = 1;
            for (i = 0; i < field_114.field_8; ++i) {
                if (field_114.field_4[i].field_0->IsMoving()) {
                    field_114.field_4[i].field_14 &= ~0x10;
                } else if (field_114.field_4[i].field_14 & 0x40) {
                    field_114.field_4[i].field_14 &= ~0x40;
                    if (FUN_004c25a0(field_114.field_4[i].field_0, 0, 0, 0)) {
                        --i;
                        continue;
                    }
                }
                if (!(field_114.field_4[i].field_14 & 4))
                    arrived = 0;
            }
            if (arrived) {
                if (field_144 == field_138 && field_148 == field_13c && field_14c == field_140) {
                    if (field_154 & 0x20000000 && !(field_154 & 1) && !(field_154 & 0x10000000)) {
                        for (int n = 0; n < field_114.field_8; ++n) {
                            int x = within(field_114.field_4[n].field_4.field_0 + field_138,
                                           field_114.field_4[n].field_0->FUN_0049bd90_s91(),
                                           field_114.field_4[n].field_0->FUN_0049bd90_s93());
                            int y = within(field_114.field_4[n].field_4.field_2 + field_13c,
                                           field_114.field_4[n].field_0->FUN_0049bd90_s92(),
                                           field_114.field_4[n].field_0->FUN_0049bd90_s94());
                            DWORD kind = field_114.field_4[n].field_0->field_10[38] >> 3 & 7;
                            Class_0073a9c8 *region = region_at(x, y, field_140, kind);
                            if (region && (region->field_10 >> 1 & 3) == kind && !FUN_004c37c0(n)) {
                                field_114.field_4[n].field_14 &= ~4;
                                field_114.field_4[n].field_14 &= ~0x20;
                                field_114.field_4[n].field_0->MoveToPoint(x, y, field_14c);
                            }
                        }
                    }
                } else {
                    FUN_004c3840(field_138, field_13c, field_140);
                }
            }
            for (i = 0; i < field_114.field_8; ++i) {
                if (field_114.field_4[i].field_14 & 0x10) {
                    field_114.field_4[i].field_14 &= ~0x10;
                    field_114.field_4[i].field_14 |= 0x20;
                    Class_0072b6fc *unit = field_114.field_4[i].field_0;
                    unit->MoveToPoint(high_byte(unit->field_24.field_0), high_byte(unit->field_24.field_2),
                                      unit->field_24.field_4 >> 13);
                }
            }
        } else {
            field_154 &= ~0x10;
        }
        if (field_4 & 2)
            return 1;
        int count = field_114.field_8;
        for (i = 0; i < count;) {
            if (!field_114.field_4[i].field_0->IsMoving()) {
                FUN_004c25a0(field_114.field_4[i].field_0, 0, 0, 0);
                --count;
            } else {
                ++i;
            }
        }
        if (!field_114.field_8)
            FUN_00476a20(0);
        if (field_114.field_8)
            return 1;
    } __except (1) {
    }
    return 0;
}

void Class_00733594::LS_004c36d0()
{
    int count = field_114.field_8;
    for (int i = 0; i < count; )
        if (!field_114.field_4[i].field_0->IsMoving()) {
            FUN_004c25a0(field_114.field_4[i].field_0, 0, 0, 0);
            count--;
        } else {
            i++;
        }
    if (field_114.field_8 == 0)
        FUN_00476a20(0);
}

extern "C" const WCHAR LSDAT_0077ae2c[];     // no text

int Class_00733594::LS_004c3b50(int slot)
{
    if (field_f4 && slot >= 5 && slot < 0x8b) {
        const WCHAR *text;
        if (field_f4->field_8.field_0->field_84.field_4[slot].field_0)
            text = (const WCHAR *)field_f4->field_8.field_0->FUN_006cfa00(slot, field_f4->variables());
        else
            text = LSDAT_0077ae2c;
        if (text && *text)
            return 1;
    }
    return 0;
}

int Class_00733594::LS_004c4970()
{
    return field_154 & 4;
}

int Class_00733594::LS_004c50f0()
{
    return field_154 & 1;
}

int Class_00733594::LS_004c56a0()
{
    for (int i = 0; i < field_114.field_8; i++)
        if ((field_114.field_4[i].field_0->FUN_00404110() & 0x20c00101) == 0x20c00101)
            return 1;
    return 0;
}

// A number kept within two others
extern "C" int __stdcall LS_004c7730(const int &value, const int &least, const int &most)
{
    if (value < least)
        return least;
    if (value > most)
        return most;
    return value;
}
