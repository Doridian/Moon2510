// What's on another object (Class_0072f50c, src/objects.h) that src/objects.cpp
// doesn't have: let go of, read, written, its place and angles, what it
// leaves when it's destroyed, and how it turns towards something
#include <windows.h>
#include <stdlib.h>
#include "objects.h"
#include "mesh.h"
#include "serial.h"
#include "objectkind.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const DAT_0072f508 = 0;

// An object on it off it, and let go of
static __forceinline void let_off(MapObject *&slot)
{
    if (slot) {
        slot->parent = 0;
        clear(slot, DAT_0072f508);
    }
}

void Class_0072f50c::FUN_0045dd10()
{
    parent->FUN_005e4480_s31(this, (Position *)&field_62);
    parent->FUN_004c62b0(this, &field_56, &field_58);
    if (field_58 == 0x80)
        field_5c = 1;
    else
        field_5c = 0;
    if (!IS_A(mounted_on, OBJECT_BUILDING)
        && abs((signed char)field_56) - field_58 <= 0)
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
    MapObject::FUN_004a7da0();
}

void Class_0072f50c::FUN_0045de90(Level *level)
{
    __try {
        if (field_3c)
            field_3c->FUN_00547ac0_s15(level);
    } __except (1) {
    }
}

int Class_0072f50c::FUN_0045df00(Stream *stream)
{
    if (!FUN_00476a50(stream))
        return 0;
    read_object(stream, field_3c);
    for (int i = 0; i < 4; i++)
        read_object(stream, field_40[i]);
    stream->read_object((CountedObject **)&mounted_on);
    read_value(stream, field_54);
    read_value(stream, field_55);
    read_value(stream, field_56);
    read_value(stream, field_57);
    read_value(stream, field_58);
    read_value(stream, field_5c);
    read_value(stream, field_60);
    read_value(stream, field_61);
    read_position(stream, *(Position *)&field_62);
    return 1;
}

int Class_0072f50c::FUN_0045e070(Stream *stream)
{
    if (!FUN_00476c70(stream))
        return 0;
    stream->write_object(field_3c);
    for (int i = 0; i < 4; i++)
        stream->write_object(field_40[i]);
    stream->write_object(mounted_on);
    write_value(stream, field_54);
    write_value(stream, field_55);
    write_value(stream, field_56);
    write_value(stream, field_57);
    write_value(stream, field_58);
    write_value(stream, field_5c);
    write_value(stream, field_60);
    write_value(stream, field_61);
    write_position(stream, *(Position *)&field_62);
    return 1;
}

MapObject *Class_0072f50c::FUN_0045e4c0(int a, int b)
{
    if (entry_values[0x34 / 4] != -1) {
        Position position(0, 0, 0);
        Angles facing;
        facing.heading = 0;
        facing.field_1 = 0;
        facing.field_2 = 0;
        FUN_004775d0(&position);
        FUN_00477650(&facing.heading);
        const int *values = (const int *)entry_values;
        PlayerPart *part = FUN_0045e630();
        MapObject *left = make_map_object(values[0x34 / 4], part, 1);
        ((PlacedObject *)left)->set_seen_by(FUN_00477df0());
        if (IS_A(left, OBJECT_SCENERY)) {
            left->FUN_0049bd80(position.x >> 8, position.y >> 8, position.z >> 13,
                               heading, 1);
        } else if ((left->class_bits() & 0x40401) == 0x40401) {
            MapObject *on = parent;
            if ((on->class_bits() & 2) != 2 && on->child(0) == this)
                ((Class_00730438 *)left)->FUN_00462650(&position, &facing);
            else
                ((Class_00730438 *)left)->FUN_00462650(&position, &facing);
        } else {
            left->place_at(&position, &facing.heading, 1);
        }
        left->give_up();
    }
    if (field_3c)
        field_3c->FUN_00477b80(0, 0);
    return 0;
}

BYTE Class_0072f50c::FUN_0045e6b0()
{
    MapObject *on = parent;
    if (IS_A(on, OBJECT_ACTIVE))
        return heading;
    return on->heading + heading;
}

void Class_0072f50c::FUN_0045e6e0(MapObject *part, Position *position)
{
    Position place(0, 0, 0);
    mesh->point_of_slot(0, 0, position);
    parent->FUN_005e4480_s31(this, &place);
    position->add(place);
}

void Class_0072f50c::FUN_0045e740(MapObject *part, BYTE *a, BYTE *b)
{
    *b = mesh->mesh_slots[0].field_7;
    *a = mesh->mesh_slots[0].field_6;
}

// Turned a tick's worth from one heading towards another, no further from
// the middle of its turn than it goes: 1 if it's there
int Class_0072f50c::FUN_0045e810(Angles *from, Angles *to)
{
    if (field_5c) {
        signed char turn = from->heading - to->heading;
        if ((BYTE)abs(turn) <= field_54) {
            heading += to->heading - from->heading;
            return 1;
        }
        if (turn > 0)
            heading -= field_54;
        else
            heading += field_54;
        return 0;
    }
    signed char turn = from->heading - to->heading;
    if ((BYTE)abs(turn) <= field_54) {
        BYTE heading = to->heading - from->heading + this->heading;
        signed char off = heading - field_56;
        if ((BYTE)abs(off) <= field_58)
            this->heading = heading;
        else if (off > 0)
            this->heading = field_56 + field_58;
        else
            this->heading = field_56 - field_58;
        return 1;
    }
    BYTE heading = this->heading;
    signed char off = heading - field_56;
    signed char after = off - from->heading + to->heading;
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
            this->heading = field_56 + field_58;
            return 0;
        }
        heading = field_56 - field_58;
    }
    this->heading = heading;
    return 0;
}
