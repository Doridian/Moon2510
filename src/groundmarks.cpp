// The marks left on the ground (GroundMark and HeldGroundMark,
// src/objects.h) that src/objects.cpp doesn't have: their ticks, and the one
// that stays with an object
#include <windows.h>
#include "objects.h"
#include "angles.h"
#include "effects.h"
#include "mesh.h"
#include "params.h"
#include "serial.h"
#include "objectkind.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_ground_marks = 0;

// The marks, by cell: a bit for each layer (0 to 1), and bit 2
extern "C" BYTE g_tiles_with_mines[256][256];

// The random numbers of the simulation's second generator
extern "C" int g_second_random_state;

// Whether a cell has a mark (src/objects.cpp)
extern "C" int __stdcall FUN_0045f550(const Position *position);

// Sines and cosines, by 256ths of a turn
extern "C" const float g_cosines[256];
extern "C" const float g_sines[256];

static __forceinline BYTE &cell(const Position &position)
{
    return g_tiles_with_mines[high_byte(position.y)][high_byte(position.x)];
}

static __forceinline void mark(MapObject *object)
{
    DWORD flags = object->entry_values[22];
    if (flags & 0x10)
        cell(object->position) |= (BYTE)(1 << (object->position.z >> 13));
    else if (flags & 0x20)
        cell(object->position) |= 4;
}

static __forceinline void unmark(MapObject *object)
{
    DWORD flags = object->entry_values[22];
    if (flags & 0x10)
        cell(object->position) &= ~(BYTE)(1 << (object->position.z >> 13));
    else if (flags & 0x20)
        cell(object->position) &= ~4;
}

// An entry, or by chance another of its group if its flags have bit 4, which
// is returned: a cell has one of those at most
static __forceinline int choose(int &entry)
{
    ParameterGroup *group = &g_parameters.groups.elements[entry >> 16];
    int once = group->entries[entry & 0xffff].values[22].word & 0x10;
    if (once) {
        g_second_random_state = g_second_random_state * 0x343fd + 0x269ec3;
        entry = ((g_second_random_state >> 16) & 0x7fff) % group->entry_count + (entry & 0xffff0000);
    }
    return once;
}

// A mark made where another object is, seen by the same players
static __forceinline void leave(GroundMark *from, int entry)
{
    GroundMark *made = (GroundMark *)allocate_flash(sizeof(GroundMark));
    if (made) {
        made->TimedEffect::construct();
        set_vftable(made, &GroundMark::vftable);
        made->field_70 = 0;
    } else {
        made = 0;
    }
    made->make_from_entry(entry);
    made->set_seen_by(from->players_seeing());
    made->place_at(&from->position, &from->heading, 1);
    mark(made);
    made->give_up();
}

// Its time up: the next mark in its place, if there's one, and it's gone
__forceinline int GroundMark::end()
{
    unmark(this);
    int entry = entry_values[0x2c / 4];
    if (entry != -1 && entry_values[0x58 / 4] & 0x10) {
        int once = choose(entry);
        if (!(cell(position) & (BYTE)(1 << (position.z >> 13))) || !once)
            leave(this, entry);
    }
    leave_map(0);
    return 0;
}

int GroundMark::own_tick(int a)
{
    if (ticks_left > 0) {
        if (ticks_left == all_ticks) {
            set_timed_flags(1);
            if (entry_values[0x24 / 4] != -1) {
                PuffSource *effect = (PuffSource *)allocate_effect(sizeof(PuffSource));
                effect = effect ? effect->construct() : 0;
                effect->make_from_entry(entry_values[0x24 / 4]);
                effect->set_seen_by(players_seeing());
                effect->place_at(&position, &heading, 1);
                effect->give_up();
            }
            if (entry_values[0x34 / 4] != -1) {
                MapObject *left = make_map_object(entry_values[0x34 / 4], player_part(), 1);
                ((PlacedObject *)left)->set_seen_by(players_seeing());
                if ((left->class_bits() & 0x40401) == 0x40401)
                    ((Debris *)left)->send_off(&position, (Angles *)&heading);
                else if (IS_A(left, OBJECT_SCENERY))
                    left->put_at_tile(high_byte(position.x), high_byte(position.y),
                                      position.z >> 13, heading, 1);
                else
                    left->place_at(&position, &heading, 1);
                left->give_up();
            }
            int entry = entry_values[0x2c / 4];
            if (entry != -1 && !(entry_values[0x58 / 4] & 0x10)) {
                int once = choose(entry);
                if (!FUN_0045f550(&position) || !once)
                    leave(this, entry);
            }
        }
        if (--ticks_left) {
            if (field_70 >= 0 && ticks_left <= all_ticks) {
                if (field_70 >= mesh->frames(2)) {
                    field_70 = -1;
                    return 1;
                }
                if (field_70 < mesh->frames(2))
                    animation_frames[2] = (BYTE)field_70;
                ++field_70;
            }
            return 1;
        }
        return end();
    }
    return end();
}

// --- on an object -------------------------------------------------------------

int HeldGroundMark::own_read(Stream *stream)
{
    if (!GroundMark::own_read(stream))
        return 0;
    read_object(stream, marked_object);
    read_position(stream, last_position);
    read_value(stream, field_80);
    read_value(stream, field_84);
    read_value(stream, field_85);
    read_value(stream, field_86);
    read_value(stream, field_88);
    return 1;
}

int HeldGroundMark::own_write(Stream *stream)
{
    if (!GroundMark::own_write(stream))
        return 0;
    stream->write_object(marked_object);
    write_position(stream, last_position);
    write_value(stream, field_80);
    write_value(stream, field_84);
    write_value(stream, field_85);
    write_value(stream, field_86);
    write_value(stream, field_88);
    return 1;
}

void HeldGroundMark::FUN_0045f830(MapObject *object, int a)
{
    hold(marked_object, object);
    last_position.copy(marked_object->position);
    field_80 = a;
    if (a) {
        field_84 = marked_object->heading;
        field_85 = angle_of(position.x - last_position.x, position.y - last_position.y)
                   - field_84;
        int y = abs(last_position.y - position.y);
        int x = abs(last_position.x - position.x);
        field_86 = x >= y ? y / 2 + x : x / 2 + y;
        field_88 = position.z - last_position.z;
    }
}

int HeldGroundMark::own_tick(int a)
{
    if (!GroundMark::own_tick(a))
        return 0;
    if (!(marked_object->flags & 2)) {
        leave_map(0);
        return 0;
    }
    Position now(&marked_object->position);
    if (field_80) {
        BYTE heading = marked_object->heading;
        if (now.x != last_position.x || now.y != last_position.y
            || now.z != last_position.z || heading != field_84) {
            BYTE angle = heading + field_85;
            int x;
            int y;
            part_of(g_sines[angle], field_86, &x);
            part_of(g_cosines[angle], field_86, &y);
            Position position(now.x + x, now.y - y, now.z + field_88);
            Angles facing;
            facing.heading = heading;
            facing.tilt = tilt;
            facing.roll = 0;
            place_at(&position, &facing.heading, 3);
            field_84 = heading;
            last_position.copy(now);
        }
    } else if (now.x != last_position.x || now.y != last_position.y
               || now.z != last_position.z) {
        Position position(this->position.x - last_position.x + now.x,
                          this->position.y - last_position.y + now.y,
                          this->position.z - last_position.z + now.z);
        place_at(&position, &heading, 3);
        last_position.copy(now);
    }
    return 1;
}
