// The small map objects (src/objects.h): made, read, written and let go of,
// put on one another, turned, and timed.
#include <windows.h>
#include "objects.h"
#include "effects.h"
#include "building.h"
#include "levels.h"
#include "angles.h"
#include "mesh.h"
#include "params.h"
#include "stream.h"
#include "serial.h"
#include "objectkind.h"

// The null references, in .rdata: each class has its own
static CountedObject *const g_null_object_mounts = 0;
static CountedObject *const g_null_object_debris = 0;
static CountedObject *const g_null_object_ground_marks = 0;

// The frames of a mesh's third animation
static __forceinline BYTE frames(const Mesh *mesh)
{
    return ((const BYTE *)&mesh->animation_lengths)[1];
}

// The pools' operator delete (src/pool.cpp)
extern "C" void __stdcall free_ground_mark(void *object);
extern "C" void __stdcall free_held_ground_mark(void *object);
extern "C" void __stdcall free_debris(void *object);
extern "C" void __stdcall free_link_beam(void *object);

// A position's constructor, inline
static __forceinline void clear(Position &position)
{
    position.x = 0;
    position.y = 0;
    position.z = 0;
}

// --- Mount: on another object ------------------------------------------------

Mount *Mount::construct()
{
    MapObject::construct();
    object_on_it = 0;
    for (int i = 0; i < 4; i++)
        mounts[i] = 0;
    place_on_parent = 0;
    field_64 = 0;
    field_66 = 0;
    mounted_on = 0;
    set_vftable(this, &vftable);
    return this;
}

Mount *Mount::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(mounts, 4);
    let_go(object_on_it);
    MapObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Mount::destruct()
{
    set_vftable(this, &vftable);
    let_go_all(mounts, 4);
    let_go(object_on_it);
    MapObject::destruct();
}

int Mount::own_make_from_entry(int entry)
{
    if (!MapObject::make_from_entry(entry))
        return 0;
    for (int i = 0; i < 4; i++)
        clear(mounts[i], g_null_object_mounts);
    turn_speed = (BYTE)entry_values[17];
    barrel_speed = (BYTE)entry_values[18];
    barrel_speed = (BYTE)entry_values[18];
    return 1;
}

void Mount::own_set_up(int unused)
{
    for (MapObject *object = parent; object; object = object->parent)
        if (IS_A(object, OBJECT_ACTIVE)) {
            mounted_on = object;
            break;
        }
    if (!mounted_on)
        mounted_on = parent;
    update_place();
    highest_tilt = 0;
    heading = wanted_heading;
    lowest_tilt = 0;
}

MapObject *Mount::own_child(int unused)
{
    return object_on_it;
}

int Mount::own_put_child(MapObject *object, int unused, int unused_2)
{
    hold(object_on_it, object);
    if (!this || !object->parent)
        object->parent = this;
    return 1;
}

void Mount::own_remove_child(MapObject *part, int unused)
{
    remove_ammunition_object(-1);
}

int Mount::own_remove_ammunition_object(int unused)
{
    if (object_on_it) {
        object_on_it->parent = 0;
        clear(object_on_it, g_null_object_mounts);
        return 1;
    }
    return 0;
}

MapObject *Mount::own_mounted_object(int place)
{
    return mounts[place];
}

int Mount::own_mount_object(MapObject *object, int place)
{
    if (place == -1) {
        for (place = 0; place < 4; place++)
            if (!mounts[place])
                goto found;
        return 0;
    }
found:
    if (place >= 4 || mounts[place])
        return 0;
    hold(mounts[place], object);
    MapObject *put = mounts[place];
    if (!this || !put->parent)
        put->parent = this;
    return 1;
}

// With -1 it looks for the object's place, but doesn't use what it finds:
// the place stays -1, which is object_on_it's
int Mount::own_remove_mounted(MapObject *object, int place)
{
    if (place == -1) {
        for (int i = 0; i < 4; i++)
            if (mounts[i] == object)
                break;
    } else if (place >= 4) {
        goto none;
    }
    if (mounts[place] == object) {
        mounts[place]->parent = 0;
        clear(mounts[place], g_null_object_mounts);
        return 1;
    }
none:
    return 0;
}

int Mount::own_unmount_object(int place)
{
    if (place != -1) {
        mounts[place]->parent = 0;
        clear(mounts[place], g_null_object_mounts);
        return 1;
    }
    for (int i = 0; i < 4; i++)
        if (mounts[i]) {
            mounts[i]->parent = 0;
            clear(mounts[i], g_null_object_mounts);
        }
    return 1;
}

void Mount::own_be_destroyed()
{
    if (object_on_it)
        object_on_it->be_destroyed();
    MapObject::after_set_up();
}

void Mount::own_leave_track()
{
    MapObject::leave_track();
    if (object_on_it)
        object_on_it->leave_track();
}

PlayerPart *Mount::owner_part()
{
    return mounted_on->player_part();
}

BYTE Mount::heading_on_map()
{
    BYTE heading = this->heading;
    for (MapObject *object = parent; object; object = object->parent)
        heading += object->heading;
    return heading;
}

BYTE Mount::heading_of_mounted_on()
{
    BYTE heading = 0;
    for (MapObject *object = parent; object; object = object->parent)
        heading += object->heading;
    return heading;
}

BYTE Mount::heading_if_carrier_faces(BYTE last)
{
    BYTE heading = 0;
    for (MapObject *object = parent; object; object = object->parent)
        if (object->parent)
            heading += object->heading;
        else
            heading += last;
    return heading;
}

int Mount::own_sight_range()
{
    int own = entry_values[14];
    if (object_on_it) {
        int other = object_on_it->sight_range();
        if (other > own)
            return other;
    }
    return own;
}

BYTE Mount::own_answer_shot(CountedObject *object)
{
    if (object_on_it)
        return object_on_it->answer_shot(object);
    return 0;
}

void Mount::own_update_mounted_places()
{
    if (object_on_it)
        object_on_it->mounted_on_changed();
    update_place();
}

int Mount::own_tick(int bits)
{
    if (!MapObject::tick(bits))
        return 0;
    if (object_on_it)
        object_on_it->tick(bits);
    return 1;
}

static __forceinline int magnitude_of(int x)
{
    if (x < 0)
        x = -x;
    return x;
}
int Mount::is_at_rest()
{
    if (turns_all_round) {
        BYTE at = heading;
        char turn = at - wanted_heading;
        BYTE size = magnitude_of(turn);
        BYTE step = turn_speed;
        if (size < step) {
            heading = wanted_heading;
            return 1;
        }
        if (turn > 0) {
            heading = at - step;
            return 0;
        }
        heading = at + step;
        return 0;
    }
    BYTE at = heading;
    BYTE to = wanted_heading;
    char turn = at - to;
    BYTE size = magnitude_of(turn);
    BYTE step = turn_speed;
    if (size <= step) {
        heading = to;
        return 1;
    }
    BYTE middle = middle_heading;
    char left = to - middle;
    if ((char)(at - middle) >= 0) {
        if (left < 0) {
            heading = at - step;
            return 0;
        }
        if (turn > 0) {
            heading = at - step;
            return 0;
        }
    } else if (left < 0 && turn > 0) {
        heading = at - step;
        return 0;
    }
    heading = at + step;
    return 0;
}

void MapObject::set_heading(BYTE direction)
{
    heading = direction;
}

WORD Mount::own_get_ammo()
{
    if (object_on_it)
        return object_on_it->GetAmmo();
    return 0;
}

WORD Mount::own_max_ammo()
{
    if (object_on_it)
        return object_on_it->max_ammo();
    return 0;
}

void Mount::own_set_lights(int on)
{
    if (object_on_it)
        object_on_it->set_lights(on);
    lights_on = (BYTE)on;
}

WORD Mount::own_players_seeing()
{
    return mounted_on->players_seeing();
}

// --- WorkingMount: with an animation -----------------------------------------

WorkingMount *WorkingMount::construct()
{
    Mount::construct();
    set_vftable(this, &vftable);
    return this;
}

WorkingMount *WorkingMount::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int WorkingMount::own_read(Stream *stream)
{
    if (!Mount::own_read(stream))
        return 0;
    read_value(stream, work_ticks);
    return 1;
}

int WorkingMount::own_write(Stream *stream)
{
    if (!Mount::own_write(stream))
        return 0;
    write_value(stream, work_ticks);
    return 1;
}

// A frame, unless the mesh hasn't that many
static __forceinline void show_frame(WorkingMount *object, int frame)
{
    int count = frames(object->mesh);
    if (count == 0)
        count = 1;
    if (frame < count)
        object->animation_frames[2] = (BYTE)frame;
}

void WorkingMount::begin_reaching_out()
{
    int first = entry_values[19];
    show_frame(this, first);
    work_ticks = entry_values[20] - entry_values[19];
    make_sounds_once(1);
}

void WorkingMount::begin_drawing_load_back()
{
    work_ticks = entry_values[22] - entry_values[21];
    show_frame(this, entry_values[21]);
}

int WorkingMount::play_forward()
{
    if (work_ticks > 0) {
        work_ticks--;
        show_frame(this, animation_frames[2] + 1);
        return 1;
    }
    return 0;
}

void WorkingMount::begin_reaching_out_with_load()
{
    work_ticks = entry_values[22] - entry_values[21];
    show_frame(this, entry_values[22]);
    make_sounds_once(1);
}

void WorkingMount::begin_drawing_back_empty()
{
    work_ticks = entry_values[20] - entry_values[19];
    show_frame(this, entry_values[20]);
}

int WorkingMount::play_backward()
{
    if (work_ticks > 0) {
        work_ticks--;
        show_frame(this, animation_frames[2] - 1);
        return 1;
    }
    return 0;
}

int WorkingMount::own_carries_load()
{
    return mounted_object(0) != 0;
}

// --- CursorTable: the cursors over each kind of target ------------------------

extern "C" const CursorTable::Values g_no_cursors;
extern "C" const int g_cursor_ranks[48];

CursorTable *CursorTable::construct()
{
    set_vftable(this, &vftable);
    cursors = g_no_cursors;
    return this;
}

int CursorTable::read(Stream *stream)
{
    for (int i = 0; i < 63; i++)
        read_value(stream, cursors.cursor_by_target[i]);
    return 1;
}

int CursorTable::write(Stream *stream)
{
    for (int i = 0; i < 63; i++) {
        write_value(stream, cursors.cursor_by_target[i]);
    }
    return 1;
}

void CursorTable::take_higher_ranked(const CursorTable *other)
{
    for (int i = 0; i < 63; i++)
        if (g_cursor_ranks[cursors.cursor_by_target[i]] < g_cursor_ranks[other->cursors.cursor_by_target[i]])
            cursors.cursor_by_target[i] = other->cursors.cursor_by_target[i];
}

void CursorTable::set_all(int value)
{
    for (int i = 0; i < 63; i++)
        cursors.cursor_by_target[i] = value;
}

// --- TimedEffect: for a number of ticks ---------------------------------------

TimedEffect *TimedEffect::construct()
{
    PlacedObject::construct();
    set_vftable(this, &vftable);
    ticks_left = 0;
    all_ticks = 0;
    return this;
}

TimedEffect *TimedEffect::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    PlacedObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void TimedEffect::destruct()
{
    set_vftable(this, &vftable);
    PlacedObject::destruct();
}

int TimedEffect::own_make_from_entry(unsigned entry)
{
    return PlacedObject::own_make_from_entry(entry) != 0;
}

int TimedEffect::own_read(Stream *stream)
{
    if (!PlacedObject::own_read(stream))
        return 0;
    read_field(stream, &ticks_left);
    read_field(stream, &all_ticks);
    return 1;
}

int TimedEffect::own_write(Stream *stream)
{
    if (!PlacedObject::own_write(stream))
        return 0;
    write_word(stream, ticks_left);
    write_word(stream, all_ticks);
    return 1;
}

int TimedEffect::own_tick(int bits)
{
    if (ticks_left > 0 && --ticks_left == 0) {
        leave_map(0);
        return 0;
    }
    return 1;
}

int TimedEffect::set_ticks(int ticks)
{
    ticks_left = ticks;
    all_ticks = ticks;
    return 1;
}

// --- PlacedEffect: with a position more ---------------------------------------

PlacedEffect *PlacedEffect::construct()
{
    TimedEffect::construct();
    clear(other_end);
    set_vftable(this, &vftable);
    all_ticks = 2;
    return this;
}

PlacedEffect *PlacedEffect::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    TimedEffect::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void PlacedEffect::destruct()
{
    set_vftable(this, &vftable);
    TimedEffect::destruct();
}

// The base's own read and write (PlacedObject::own_read), not TimedEffect's: the ticks
// aren't kept
int PlacedEffect::own_read(Stream *stream)
{
    if (!PlacedObject::own_read(stream))
        return 0;
    if (!other_end.read(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

int PlacedEffect::own_write(Stream *stream)
{
    if (!PlacedObject::own_write(stream))
        return 0;
    if (!other_end.write(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

void PlacedEffect::own_other_end(Position *position)
{
    position->x = other_end.x;
    position->y = other_end.y;
    position->z = other_end.z;
}

// --- BuildingBeam: from what builds to what's built ---------------------------

static CountedObject *const g_null_object_beam = 0;

// The pool's operator delete (src/pool.cpp)
extern "C" void __stdcall free_building_beam(void *object);

BuildingBeam *BuildingBeam::construct()
{
    PlacedEffect::construct();
    from_object = 0;
    clear(from_place);
    to_object = 0;
    clear(to_place);
    set_vftable(this, &vftable);
    return this;
}

BuildingBeam *BuildingBeam::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(to_object);
    let_go(from_object);
    destruct();
    if (flags & 1)
        free_building_beam(this);
    return this;
}

void BuildingBeam::own_release_all()
{
    clear(from_object, g_null_object_beam);
    clear(to_object, g_null_object_beam);
    MapObject::after_set_up();          // its slot 14's: the same empty function
}

int BuildingBeam::own_read(Stream *stream)
{
    int result = PlacedEffect::own_read(stream);
    if (!result)
        return result;
    read_object(stream, from_object);
    if (!from_place.read_out_of_line(stream))
        stream->status = STATUS_MISUSE;
    read_object(stream, to_object);
    if (!to_place.read_out_of_line(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

int BuildingBeam::own_write(Stream *stream)
{
    int result = PlacedEffect::own_write(stream);
    if (!result)
        return result;
    stream->write_object(from_object);
    if (!from_place.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(to_object);
    if (!to_place.write(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

int BuildingBeam::own_is_seen_by(WORD players)
{
    return ((PlacedObject *)from_object)->is_seen_by(players)
        && ((PlacedObject *)to_object)->is_seen_by(players);
}

// The angles whose tangent is 0 to 256 256ths
extern "C" const int g_arc_tangents[257];

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

// From one object to another: where on each its mesh's slot 0x2d is, turned
// as the object is, or its own place if the mesh has none; and turned from
// the one to the other
void BuildingBeam::link_objects(MapObject *from, MapObject *to)
{
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    Position position(0, 0, 0);
    hold(from_object, from);
    hold(to_object, to);
    angles[0] = from_object->heading;
    angles[1] = from_object->tilt;
    angles[2] = from_object->roll;
    from_object->mesh->position_of_slot(0x2d, angles[0], &from_place);
    if (from_place.x == 0x8000)
        from_place.x = from_place.y = from_place.z = 0;
    angles[0] = to_object->heading;
    angles[1] = to_object->tilt;
    angles[2] = to_object->roll;
    to_object->mesh->position_of_slot(0x2d, angles[0], &to_place);
    if (to_place.x == 0x8000)
        to_place.x = to_place.y = to_place.z = 0;
    position.copy(from_object->position);
    position.add(from_place);
    other_end.copy(to_object->position);
    other_end.add(to_place);
    angles[0] = (BYTE)angle_to(position.x, position.y,
                               other_end.x, other_end.y);
    angles[2] = 0;
    angles[1] = 0;
    place_at(&position, angles, 1);
}

void BuildingBeam::follow_objects()
{
    Position position(0, 0, 0);
    position.copy(from_object->position);
    position.add(from_place);
    other_end.copy(to_object->position);
    other_end.add(to_place);
    place_at(&position, &heading, 3);
}

void BuildingBeam::end_beam()
{
    clear(from_object, g_null_object_beam);
    clear(to_object, g_null_object_beam);
    leave_map(0);
}

// --- GroundMark --------------------------------------------------------------

// The marks, by cell: a bit for each layer (0 to 1), and bit 2
extern "C" BYTE g_tiles_with_mines[256][256];

// The random numbers of the simulation's second generator
extern "C" int g_second_random_state;

GroundMark *GroundMark::construct()
{
    TimedEffect::construct();
    set_vftable(this, &vftable);
    animation_frame = 0;
    return this;
}

GroundMark *GroundMark::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    TimedEffect::destruct();
    if (flags & 1)
        free_ground_mark(this);
    return this;
}

void GroundMark::destruct()
{
    set_vftable(this, &vftable);
    TimedEffect::destruct();
}

// An entry past its group's last is the group's first
int GroundMark::own_make_from_entry(unsigned entry)
{
    if ((entry & 0xffff) >= (unsigned)g_parameters.groups.elements[(int)entry >> 16].entry_count)
        entry &= 0xffff0000;
    if (!TimedEffect::own_make_from_entry(entry))
        return 0;
    set_ticks(entry_values[21]);
    int count = frames(mesh);
    if (count == 0 || count == 1)
        animation_frame = -1;
    return 1;
}

static __forceinline void put(unsigned x, unsigned y, BYTE bits) { g_tiles_with_mines[y][x] |= bits; }
static __forceinline void mark(MapObject *object)
{
    DWORD flags = object->entry_values[22];
    if (flags & 0x10)
        put(high_byte(object->position.x), high_byte(object->position.y), (BYTE)(1 << (object->position.z >> 13)));
    else if (flags & 0x20)
        put(high_byte(object->position.x), high_byte(object->position.y), 4);
}

void GroundMark::mark_cell()
{
    mark(this);
}

void GroundMark::own_put_from_save()
{
    TimedEffect::put_from_save();
    mark(this);
}

int GroundMark::own_read(Stream *stream)
{
    if (!TimedEffect::own_read(stream))
        return 0;
    read_value(stream, animation_frame);
    return 1;
}

int GroundMark::own_write(Stream *stream)
{
    if (!TimedEffect::own_write(stream))
        return 0;
    write_value(stream, animation_frame);
    return 1;
}

unsigned GroundMark::FUN_0045f590()
{
    return entry_values[22] & 0xf;
}

// An entry for a mark at a point, one of its group's by chance if its flags
// say so (bit 4): 0 if the cell already has one of those
extern "C" int __stdcall mark_entry_at(unsigned entry, const Position *position,
                                       unsigned *chosen)
{
    ParameterGroup *group = &g_parameters.groups.elements[(int)entry >> 16];
    int once = group->entries[entry & 0xffff].values[22].word & 0x10;
    if (once) {
        g_second_random_state = g_second_random_state * 0x343fd + 0x269ec3;
        *chosen = ((g_second_random_state >> 16) & 0x7fff) % group->entry_count + (entry & 0xffff0000);
    } else {
        *chosen = entry;
    }
    if ((g_tiles_with_mines[high_byte(position->y)][high_byte(position->x)]
         & (1 << (position->z >> 13)))
        && once)
        return 0;
    return 1;
}

extern "C" int __stdcall has_ground_mark(const Position *position)
{
    return g_tiles_with_mines[high_byte(position->y)][high_byte(position->x)]
           & (1 << (position->z >> 13));
}

// --- HeldGroundMark: on another object ----------------------------------------

HeldGroundMark *HeldGroundMark::construct()
{
    GroundMark::construct();
    marked_object = 0;
    clear(last_position);
    set_vftable(this, &vftable);
    return this;
}

HeldGroundMark *HeldGroundMark::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(marked_object);
    destruct();
    if (flags & 1)
        free_held_ground_mark(this);
    return this;
}

void HeldGroundMark::own_release_all()
{
    clear(marked_object, g_null_object_ground_marks);
    MapObject::after_set_up();
}

// --- Debris -------------------------------------------------------------------

__forceinline Debris *Debris::construct()
{
    TimedEffect::construct();
    puffs = 0;
    set_vftable(this, &vftable);
    return this;
}

Debris *Debris::construct_called()
{
    return construct();
}

Debris *Debris::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(puffs);
    destruct();
    if (flags & 1)
        free_debris(this);
    return this;
}

int Debris::own_make_from_entry(unsigned entry)
{
    if (!TimedEffect::own_make_from_entry(entry))
        return 0;
    set_ticks(entry_values[34]);
    return 1;
}

int Debris::own_read(Stream *stream)
{
    if (!TimedEffect::own_read(stream))
        return 0;
    read_field(stream, &speed_x);
    read_field(stream, &speed_y);
    read_field(stream, &speed);
    read_field(stream, &slope);
    read_field(stream, &slope_change);
    read_field(stream, &ticks_to_ground);
    let_go(puffs);
    puffs = 0;
    stream->read_object((CountedObject **)&puffs);
    return 1;
}

int Debris::own_write(Stream *stream)
{
    if (!TimedEffect::own_write(stream))
        return 0;
    write_word(stream, speed_x);
    write_word(stream, speed_y);
    write_word(stream, speed);
    write_word(stream, slope);
    write_word(stream, slope_change);
    write_word(stream, ticks_to_ground);
    stream->write_object(puffs);
    return 1;
}

// Taken away: what it leaves behind it is over with its last puff
void Debris::own_leave_map(int keeps_number)
{
    if (puffs) {
        puffs->end_with_last_puff();
        clear(puffs, g_null_object_debris);
    }
    PlacedObject::own_leave_map(keeps_number);
}

void Debris::own_release_all()
{
    clear(puffs, g_null_object_debris);
    MapObject::after_set_up();
}

// The sines, the cosines and the tangents of 256ths of a turn
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" float g_tangents[256];

extern "C" WORD g_ground_height[256][256];      // the ground's height, and
extern "C" WORD g_heights_reached[2][256][256];  // by layer that of what's on it

// Room for what it leaves, from their pools
extern "C" void *__stdcall allocate_debris(unsigned size);

// Moved by a tick: down in a curve, until it's over, out of its level or in
// the ground. For its first ticks (ticks_to_ground) what's on the ground doesn't
// stop it.
int Debris::own_tick(int bits)
{
    if (!MapObject::tick(bits))
        return 0;
    if (--ticks_left <= 0) {
        leave_mark();
        break_up();
        leave_map(0);
        return 0;
    }
    Position position(0, 0, 0);
    BYTE facing[3];
    facing[0] = heading;
    facing[2] = 0;
    slope -= slope_change;
    facing[1] = (BYTE)(slope >> 16);
    if ((signed char)tilt >= 0 && (signed char)facing[1] < 0)
        slope_change += slope_change / 2;
    if ((signed char)facing[1] < -0x3c) {
        facing[1] = 0xc4;
        slope_change = 0;
    }
    position.x = this->position.x + (WORD)speed_x;
    position.y = this->position.y + (WORD)speed_y;
    int up;
    part_of(g_tangents[facing[1]], speed, &up);
    position.z = this->position.z + (WORD)up;
    if ((short)position.z < 0)
        position.z = 0;
    int height = position.z;
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = height >> 13;
    if (x != this->position.tile_x() || y != this->position.tile_y()) {
        RECT edges = g_current_level->edges;
        if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom) {
            leave_map(0);
            return 0;
        }
    }
    if (ticks_to_ground > 0) {
        ticks_to_ground--;
        if ((height & 0x1fff) < (layer == 0 ? g_ground_height[y][x] : 0x800)) {
            leave_mark();
            break_up();
            leave_map(0);
            return 0;
        }
    } else if ((height & 0x1fff) < g_heights_reached[layer][y][x]) {
        leave_mark();
        break_up();
        leave_map(0);
        return 0;
    }
    place_at(&position, facing, 3);
    if (puffs)
        puffs->move_to(&position, 0);
    return 1;
}

// Three quarters of a value and up to half of it more, by chance
static __forceinline int about(int value, int chance)
{
    return chance % value / 2 + value * 3 / 4;
}

// Put on the map and sent off: its entry's values 35, 36 and 37 are how fast
// it goes, how far and how steeply up, and 9 what it leaves behind it
void Debris::send_off(const Position *position, const Angles *facing)
{
    place_at(position, &facing->heading, 1);
    g_second_random_state = g_second_random_state * 0x343fd + 0x269ec3;
    int chance = g_second_random_state >> 16 & 0x7fff;
    int speed = entry_values[35];
    int distance = (entry_values[36] & 0xffffff) << 6;
    int slope = entry_values[37];
    if (speed == 0)
        speed = 1;
    if (distance == 0)
        distance = 1;
    if (slope == 0)
        slope = 1;
    else if (slope >= 0x3f)
        slope = 0x3e;
    speed = about(speed, chance);
    distance = about(distance, chance);
    slope = about(slope, chance);
    if (slope > 0x3f)
        tilt = 0x3f;
    else
        tilt = (BYTE)slope;
    heading += (chance & 0x20) - 0x10;
    if (speed <= 0)
        speed = 1;
    int ticks = distance / speed;
    if (ticks == 0)
        ticks = 1;
    this->slope = tilt << 16;
    slope_change = this->slope * 2 / ticks;
    this->speed = distance / ticks;
    part_of(g_sines[heading], this->speed, &speed_x);
    part_of(g_cosines[heading], this->speed, &speed_y);
    speed_y = -speed_y;
    if (entry_values[9] != 0xffffffff) {
        PuffSource *trail = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        clear(puffs, trail ? trail->construct() : 0);
        puffs->make_from_entry(entry_values[9]);
        trail = puffs;
        trail->set_seen_by(players_seeing());
        puffs->place_at(&this->position, &heading, 1);
        puffs->keep_puffs_in_place();
    }
    ticks_to_ground = 0x180 / speed + 1;
}

// The mark its entry names left where it came down
void Debris::leave_mark()
{
    unsigned entry = entry_values[11];
    if (entry != 0xffffffff && mark_entry_at(entry, &position, &entry)) {
        BYTE facing[3];
        facing[1] = 0;
        facing[2] = 0;
        facing[0] = heading;
        GroundMark *mark = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry);
        mark->set_seen_by(players_seeing());
        mark->place_at(&position, facing, 1);
        mark->mark_cell();
        release(mark);
    }
}

// Up to four pieces more, each with its own direction
void Debris::break_up()
{
    WORD players = players_seeing();
    Angles facing;
    facing.heading = 0;
    facing.tilt = 0;
    facing.roll = 0;
#define PIECE(index)                                                            \
    if (entry_values[index] != 0xffffffff) {                                    \
        Debris *piece = (Debris *)allocate_debris(sizeof(Debris));                      \
        piece = piece ? piece->construct() : 0;                                 \
        piece->make_from_entry(entry_values[index]);                            \
        piece->set_seen_by(players);                                            \
        facing.heading = (BYTE)entry_values[index + 1] + heading;                    \
        piece->send_off(&position, &facing);                                    \
        release(piece);                                                         \
    }
    PIECE(23)
    PIECE(26)
    PIECE(29)
    PIECE(32)
#undef PIECE
}

// --- LinkBeam: between two joined buildings -----------------------------------

LinkBeam *LinkBeam::construct()
{
    PlacedEffect::construct();
    first_object = 0;
    second_object = 0;
    ticks_left = all_ticks = 10;
    set_vftable(this, &vftable);
    return this;
}

LinkBeam *LinkBeam::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(second_object);
    let_go(first_object);
    destruct();
    if (flags & 1)
        free_link_beam(this);
    return this;
}

int LinkBeam::own_read(Stream *stream)
{
    if (!PlacedEffect::own_read(stream))
        return 0;
    clear(first_object, 0);
    stream->read_object((CountedObject **)&first_object);
    clear(second_object, 0);
    stream->read_object((CountedObject **)&second_object);
    return 1;
}

int LinkBeam::own_write(Stream *stream)
{
    if (!PlacedEffect::own_write(stream))
        return 0;
    stream->write_object(first_object);
    stream->write_object(second_object);
    return 1;
}

int LinkBeam::own_tick(int)
{
    if (ticks_left-- <= 0)
        ticks_left = all_ticks;
    return 1;
}

void LinkBeam::end_if_live()
{
    if (flags & 2)
        leave_map(0);
}

int LinkBeam::own_is_seen_by(WORD bits)
{
    return first_object->is_seen_by(bits) && second_object->is_seen_by(bits);
}

void LinkBeam::link_buildings(Building *to, Building *from, int slot)
{
    hold(first_object, (PlacedObject *)to);
    hold(second_object, (PlacedObject *)from);
    to->get_beam_point(&position, slot);
    to->keep_join_beam(this, from);
    from->get_beam_point(&other_end, slot);
    from->keep_join_beam(this, to);
    heading = angle_of(other_end.x - position.x, other_end.y - position.y);
    place_at(&position, &heading, 1);
}
