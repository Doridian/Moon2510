// What's on another object (Class_0072f50c, src/objects.h) that src/objects.cpp
// doesn't have: let go of, read, written, its place and angles, what it
// leaves when it's destroyed, and how it turns towards something
#include <windows.h>
#include <stdlib.h>
#include "objects.h"
#include "mesh.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_0072f508 = 0;

// An object on it off it, and let go of
static __forceinline void let_off(Class_00730aec *&slot)
{
    if (slot) {
        slot->field_30 = 0;
        clear(slot, DAT_0072f508);
    }
}

void Class_0072f50c::FUN_0045dd10()
{
    field_30->FUN_005e4480_s31(this, (Type_004127b0 *)&field_62);
    field_30->FUN_004c62b0(this, &field_56, &field_58);
    if (field_58 == 0x80)
        field_5c = 1;
    else
        field_5c = 0;
    if ((field_50->FUN_00404110() & 0x10101) != 0x10101 && abs((signed char)field_56) - field_58 <= 0)
        field_57 = 0;
    else
        field_57 = field_56;
}

void Class_0072f50c::FUN_0045dd90()
{
    let_off(field_3c);
    for (int i = 0; i < 4; i++)
        let_off(field_40[i]);
    FUN_004769e0();
}

void Class_0072f50c::FUN_0045de50()
{
    if (field_3c)
        field_3c->FUN_004a7da0_s14();
    for (int i = 0; i < 4; i++)
        if (field_40[i])
            field_40[i]->FUN_004a7da0_s14();
    Class_00730aec::FUN_004a7da0();
}

void Class_0072f50c::FUN_0045de90(Class_0073a940 *level)
{
    __try {
        if (field_3c)
            field_3c->FUN_00547ac0_s15(level);
    } __except (1) {
    }
}

int Class_0072f50c::FUN_0045df00(Class_0073d078 *stream)
{
    if (!FUN_00476a50(stream))
        return 0;
    read_object(stream, field_3c);
    for (int i = 0; i < 4; i++)
        read_object(stream, field_40[i]);
    Class_0073d078 *volatile result =
        (Class_0073d078 *)stream->FUN_006ef240((Class_0073d150 **)&field_50);
    read_value(stream, field_54);
    read_value(stream, field_55);
    read_value(stream, field_56);
    read_value(stream, field_57);
    read_value(stream, field_58);
    read_value(stream, field_5c);
    read_value(stream, field_60);
    read_value(stream, field_61);
    read_position(stream, *(Type_004127b0 *)&field_62);
    return 1;
}

int Class_0072f50c::FUN_0045e070(Class_0073d078 *stream)
{
    if (!FUN_00476c70(stream))
        return 0;
    stream->FUN_006ef0b0(field_3c);
    for (int i = 0; i < 4; i++)
        stream->FUN_006ef0b0(field_40[i]);
    stream->FUN_006ef0b0(field_50);
    write_value(stream, field_54);
    write_value(stream, field_55);
    write_value(stream, field_56);
    write_value(stream, field_57);
    write_value(stream, field_58);
    write_value(stream, field_5c);
    write_value(stream, field_60);
    write_value(stream, field_61);
    write_position(stream, *(Type_004127b0 *)&field_62);
    return 1;
}

int Class_0072f50c::FUN_0045e4c0(int a, int b)
{
    if (field_10[0x34 / 4] != -1) {
        Type_004127b0 position(0, 0, 0);
        Type_006ff9e0 facing;
        facing.field_0 = 0;
        facing.field_1 = 0;
        facing.field_2 = 0;
        FUN_004775d0(&position);
        FUN_00477650(&facing.field_0);
        Class_00730aec *left = FUN_00475550(field_10[0x34 / 4], FUN_0045e630(), 1);
        ((Class_007372b8 *)left)->FUN_0054b6f0(FUN_00477df0());
        if ((left->FUN_00404110() & 0x201) == 0x201) {
            left->FUN_0049bd80(position.field_0 >> 8, position.field_2 >> 8, position.field_4 >> 13,
                               field_2a, 1);
        } else if ((left->FUN_00404110() & 0x40401) == 0x40401) {
            Class_00730aec *on = field_30;
            if ((on->FUN_00404110() & 2) != 2 && on->FUN_005463a0(0) == this)
                ((Class_00730438 *)left)->FUN_00462650(&position, &facing);
            else
                ((Class_00730438 *)left)->FUN_00462650(&position, &facing);
        } else {
            left->FUN_00477700(&position, &facing.field_0, 1);
        }
        left->give_up();
    }
    if (field_3c)
        field_3c->FUN_00477b80(0, 0);
    return 0;
}

BYTE Class_0072f50c::FUN_0045e6b0()
{
    if ((field_30->FUN_00404110() & 0x101) == 0x101)
        return field_2a;
    return field_30->field_2a + field_2a;
}

void Class_0072f50c::FUN_0045e6e0(Class_00730aec *part, Type_004127b0 *position)
{
    Type_004127b0 place(0, 0, 0);
    field_14->FUN_005f0100(0, 0, position);
    field_30->FUN_005e4480_s31(this, &place);
    position->add(place);
}

void Class_0072f50c::FUN_0045e740(Class_00730aec *part, BYTE *a, BYTE *b)
{
    *b = field_14->field_1e0[0].field_7;
    *a = field_14->field_1e0[0].field_6;
}

// Turned a tick's worth from one heading towards another, no further from
// the middle of its turn than it goes: 1 if it's there
int Class_0072f50c::FUN_0045e810(Type_006ff9e0 *from, Type_006ff9e0 *to)
{
    if (field_5c) {
        signed char turn = from->field_0 - to->field_0;
        if ((BYTE)abs(turn) <= field_54) {
            field_2a += to->field_0 - from->field_0;
            return 1;
        }
        if (turn > 0)
            field_2a -= field_54;
        else
            field_2a += field_54;
        return 0;
    }
    signed char turn = from->field_0 - to->field_0;
    if ((BYTE)abs(turn) <= field_54) {
        BYTE heading = to->field_0 - from->field_0 + field_2a;
        signed char off = heading - field_56;
        if ((BYTE)abs(off) <= field_58)
            field_2a = heading;
        else if (off > 0)
            field_2a = field_56 + field_58;
        else
            field_2a = field_56 - field_58;
        return 1;
    }
    BYTE heading = field_2a;
    signed char off = heading - field_56;
    signed char after = off - from->field_0 + to->field_0;
    if (off >= 0) {
        if (after < 0 || turn > 0)
            heading -= field_54;
        else
            heading += field_54;
    } else {
        if (after < 0 && turn > 0)
            heading -= field_54;
        else
            heading += field_54;
    }
    off = heading - field_56;
    if ((BYTE)abs(off) > field_58) {
        if (off > 0) {
            field_2a = field_56 + field_58;
            return 0;
        }
        heading = field_56 - field_58;
    }
    field_2a = heading;
    return 0;
}
