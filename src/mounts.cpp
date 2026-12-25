// What's on another object (Mount, src/objects.h) that src/objects.cpp
// doesn't have: let go of, read, written, its place and angles, what it
// leaves when it's destroyed, and how it turns towards something
#include <windows.h>
#include <stdlib.h>
#include "objects.h"
#include "mesh.h"
#include "serial.h"
#include "objectkind.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_mounts = 0;

// An object on it off it, and let go of
static __forceinline void let_off(MapObject *&slot)
{
    if (slot) {
        slot->parent = 0;
        clear(slot, g_null_object_mounts);
    }
}

void Mount::update_place()
{
    parent->position_of_part(this, (Position *)&place_on_parent);
    parent->place_of_part(this, &middle_heading, &turn_range);
    if (turn_range == 0x80)
        turns_all_round = 1;
    else
        turns_all_round = 0;
    if (!IS_A(mounted_on, OBJECT_BUILDING)
        && abs((signed char)middle_heading) - turn_range <= 0)
        wanted_heading = 0;
    else
        wanted_heading = middle_heading;
}

void Mount::own_release_held()
{
    let_off(object_on_it);
    for (int i = 0; i < 4; i++)
        let_off(mounts[i]);
    MapObject::own_release_held();
}

void Mount::own_release_all()
{
    if (object_on_it)
        object_on_it->release_all();
    for (int i = 0; i < 4; i++)
        if (mounts[i])
            mounts[i]->release_all();
    MapObject::after_set_up();
}

void Mount::own_leave_level(Level *level)
{
    __try {
        if (object_on_it)
            object_on_it->leave_level(level);
    } __except (1) {
    }
}

int Mount::own_read(Stream *stream)
{
    if (!MapObject::own_read(stream))
        return 0;
    read_object(stream, object_on_it);
    for (int i = 0; i < 4; i++)
        read_object(stream, mounts[i]);
    stream->read_object((CountedObject **)&mounted_on);
    read_value(stream, turn_speed);
    read_value(stream, barrel_speed);
    read_value(stream, middle_heading);
    read_value(stream, wanted_heading);
    read_value(stream, turn_range);
    read_value(stream, turns_all_round);
    read_value(stream, highest_tilt);
    read_value(stream, lowest_tilt);
    read_position(stream, *(Position *)&place_on_parent);
    return 1;
}

int Mount::own_write(Stream *stream)
{
    if (!MapObject::own_write(stream))
        return 0;
    stream->write_object(object_on_it);
    for (int i = 0; i < 4; i++)
        stream->write_object(mounts[i]);
    stream->write_object(mounted_on);
    write_value(stream, turn_speed);
    write_value(stream, barrel_speed);
    write_value(stream, middle_heading);
    write_value(stream, wanted_heading);
    write_value(stream, turn_range);
    write_value(stream, turns_all_round);
    write_value(stream, highest_tilt);
    write_value(stream, lowest_tilt);
    write_position(stream, *(Position *)&place_on_parent);
    return 1;
}

MapObject *Mount::own_leave_remains(int a, int b)
{
    if (entry_values[0x34 / 4] != -1) {
        Position position(0, 0, 0);
        Angles facing;
        facing.heading = 0;
        facing.tilt = 0;
        facing.roll = 0;
        position_on_map(&position);
        whole_heading(&facing.heading);
        const int *values = (const int *)entry_values;
        PlayerPart *part = owner_part();
        MapObject *left = make_map_object(values[0x34 / 4], part, 1);
        ((PlacedObject *)left)->set_seen_by(players_seeing());
        if (IS_A(left, OBJECT_SCENERY)) {
            left->put_at_tile(position.x >> 8, position.y >> 8, position.z >> 13,
                              heading, 1);
        } else if ((left->class_bits() & 0x40401) == 0x40401) {
            MapObject *on = parent;
            if ((on->class_bits() & 2) != 2 && on->child(0) == this)
                ((Debris *)left)->send_off(&position, &facing);
            else
                ((Debris *)left)->send_off(&position, &facing);
        } else {
            left->place_at(&position, &facing.heading, 1);
        }
        left->give_up();
    }
    if (object_on_it)
        object_on_it->leave_remains(0, 0);
    return 0;
}

BYTE Mount::heading_on_carrier()
{
    MapObject *on = parent;
    if (IS_A(on, OBJECT_ACTIVE))
        return heading;
    return on->heading + heading;
}

void Mount::own_position_of_part(MapObject *part, Position *position)
{
    Position place(0, 0, 0);
    mesh->point_of_slot(0, 0, position);
    parent->position_of_part(this, &place);
    position->add(place);
}

void Mount::own_place_of_part(MapObject *part, BYTE *direction, BYTE *angle)
{
    *angle = mesh->mesh_slots[0].angle;
    *direction = mesh->mesh_slots[0].direction;
}

// Turned a tick's worth from one heading towards another, no further from
// the middle of its turn than it goes: 1 if it's there
int Mount::turn_towards(Angles *from, Angles *to)
{
    if (turns_all_round) {
        signed char turn = from->heading - to->heading;
        if ((BYTE)abs(turn) <= turn_speed) {
            heading += to->heading - from->heading;
            return 1;
        }
        if (turn > 0)
            heading -= turn_speed;
        else
            heading += turn_speed;
        return 0;
    }
    signed char turn = from->heading - to->heading;
    if ((BYTE)abs(turn) <= turn_speed) {
        BYTE heading = to->heading - from->heading + this->heading;
        signed char off = heading - middle_heading;
        if ((BYTE)abs(off) <= turn_range)
            this->heading = heading;
        else if (off > 0)
            this->heading = middle_heading + turn_range;
        else
            this->heading = middle_heading - turn_range;
        return 1;
    }
    BYTE heading = this->heading;
    signed char off = heading - middle_heading;
    signed char after = off - from->heading + to->heading;
    if (off >= 0) {
        if (after < 0 || turn > 0)
            heading -= turn_speed;
        else
            heading += turn_speed;
    } else {
        if (after < 0 && turn > 0)
            heading -= turn_speed;
        else
            heading += turn_speed;
    }
    off = heading - middle_heading;
    if ((BYTE)abs(off) > turn_range) {
        if (off > 0) {
            this->heading = middle_heading + turn_range;
            return 0;
        }
        heading = middle_heading - turn_range;
    }
    this->heading = heading;
    return 0;
}
