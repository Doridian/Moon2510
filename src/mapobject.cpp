// The objects on the map (MapObject, src/unit.h): made and destroyed,
// their parameter entry, mesh and place, what they're a part of, and the
// base's own functions in their slots. The units, the buildings and their
// parts derive from it.
#include <windows.h>
#include "address.h"
#include "unit.h"
#include "mesh.h"
#include "params.h"
#include "player.h"
#include "stream.h"
#include "serial.h"
#include "mission.h"
#include "levels.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#endif

// The null object the game stores in a slot it clears: 0, in .rdata
static void *const g_null_object_map = 0;

// How many objects there are: the constructor counts them, the destructor
// uncounts them
extern "C" int g_map_object_count;

// Slots 14 and 18 set as the game has it inline: what was there let go of
static __forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}

static __forceinline void set_18(MessageSoundArray *&slot, MessageSoundArray *made)
{
    if (slot)
        slot->release_reference();
    slot = made;
}

MapObject *MapObject::construct()
{
    CountedObject::construct();
    mesh = 0;
    object_sounds = 0;
    position.clear();
    heading = 0;
    tilt = 0;
    roll = 0;
    set_vftable(this, &vftable);
    g_map_object_count++;
    entry_id = (unsigned)-1;
    position.clear();
    heading = 0;
    tilt = 0;
    roll = 0;
    set_mesh(mesh, (Mesh *)g_null_object_map);
    set_18(object_sounds, (MessageSoundArray *)g_null_object_map);
    sounds_made = 0;
    once_sounds_tick = 0;
    parent = 0;
    entry_values = 0;
    lights_on = 0xff;
#ifdef PORT
    moon_object_made(this);
#endif
    return this;
}

void MapObject::destruct()
{
    set_vftable(this, &vftable);
    g_map_object_count--;
    if (object_sounds)
        object_sounds->release_reference();
    if (mesh)
        mesh->release_reference();
    CountedObject::destruct();
}

// Slot 6
int MapObject::make_from_entry(unsigned id)
{
    CountedObject::set_first_flag();
    entry_id = id;
    position.clear();
    heading = 0;
    tilt = 0;
    roll = 0;
    parent = 0;
    field_34_all = 0;
    if (id < 0x80000000) {
        entry_values = (DWORD *)g_parameters.values_by_id(entry_id);
        if (!entry_values)
            return 0;
        Mesh *mesh = load_mesh(WORD_ADDRESS(const char *, entry_values[1]));
        if (!mesh)
            return 0;
        set_mesh(this->mesh, mesh);
        if (entry_values[7] != (DWORD)-1) {
            MessageSoundArray *made = load_message_sounds(entry_values[7]);
            if (!made)
                return 0;
            set_18(object_sounds, made);
        }
    }
    flags |= FLAG_LIVE | FLAG_EXISTS;
    return 1;
}

int MapObject::record_id()
{
    return -1;
}

// Slot 5: off what it's a part of, its mesh let go of
void MapObject::own_release_held()
{
    if (parent)
        parent->remove_child(this, -1);
    set_mesh(mesh, (Mesh *)g_null_object_map);
    CountedObject::release_held();
    flags &= ~(FLAG_LIVE | FLAG_EXISTS);
}

void MapObject::leave_map(int how)
{
    if (how != 1)
        release_all();
    if (how == 0)
        flags &= ~FLAG_EXISTS;
}

CActive *MapObject::vehicle()
{
    if (!parent)
        return 0;
    return parent->vehicle();
}

PlacedObject *MapObject::visit_once(int which)
{
    if (!parent)
        return 0;
    return parent->visit_once(which);
}

void MapObject::position_on_map(Position *position)
{
    if (!parent) {
        position->copy(this->position);
        return;
    }
    Position on(0, 0, 0);
    parent->position_on_map(position);
    parent->position_of_part(this, &on);
    position->add(on);
}

void MapObject::whole_heading(BYTE *angle)
{
    *angle = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        *angle += whole->heading;
}

DWORD MapObject::get_shadow_kind()
{
    return entry_values[2];
}

PlayerPart *MapObject::player_part()
{
    if (!parent)
        return 0;
    return parent->player_part();
}

int MapObject::set_player_part(PlayerPart *part)
{
    if (parent)
        parent->set_player_part(part);
    return 1;
}

// How many frames a mesh has, at least 1
static __forceinline unsigned frame_count(Mesh *mesh)
{
    unsigned count = ((const BYTE *)&mesh->animation_lengths)[3];
    return count ? count : 1;
}

// Slot 40, its tick: the next frame of its mesh
int MapObject::tick(int bits)
{
    animation_frames[0]++;
    if (animation_frames[0] == frame_count(mesh))
        animation_frames[0] = 0;
    return 1;
}

int MapObject::place_at(const Position *position, const BYTE *angles, int how)
{
    this->position.copy(*position);
    heading = angles[0];
    tilt = angles[1];
    roll = angles[2];
    return 1;
}

int MapObject::move_by(WORD x, WORD y, BYTE turn)
{
    position.x += x;
    position.y += y;
    heading += turn;
    return 1;
}

void MapObject::get_position(int place, Position *position)
{
    position->copy(this->position);
}

void MapObject::get_target_point(Position *position)
{
    position->copy(this->position);
}

int MapObject::nearest_target_point(const Position *from, Position *out)
{
    out->copy(position);
    return 0;
}

int MapObject::nearest_exit_point(const Position *from, Position *position)
{
    position->copy(this->position);
    return 0;
}

void MapObject::begin_sounds(BYTE bits)
{
    sounds_made |= bits;
}

BYTE MapObject::take_sounds()
{
    BYTE bits = sounds_made;
    if ((sounds_made & 0xf) && g_world_tick > once_sounds_tick + 20)
        bits &= 0xf0;
    sounds_made &= 0xf0;
    return bits;
}

void MapObject::end_sounds(BYTE bits)
{
    sounds_made &= ~bits;
}

void MapObject::make_sounds_once(BYTE bits)
{
    once_sounds_tick = g_world_tick;
    sounds_made |= bits;
}

int MapObject::take_shot(Shot *shot, const Position *position, int part,
                         int amount, int kinds, int *held, int now)
{
    return 0;
}

void MapObject::tell_and_destroy(int amount, int kinds)
{
    be_destroyed();
    destroy(amount, kinds);
}

// Gone from the map: it leaves a track or remains if it's of a kind that does
void MapObject::destroy(int amount, int kinds)
{
    references++;
    leave_map(0);
    leave_track();
    leave_remains(amount, kinds);
    if (--references == 0) {
        if (flags & FLAG_LIVE)
            release_held();
        MapObject *self = this;
        if (self)
            self->deleting_destructor(1);
    }
}

void MapObject::set_lights(BYTE lights)
{
    lights_on = lights;
}

WORD MapObject::players_seeing()
{
    return 0xffff;
}

int MapObject::x_of_position()
{
    return position.x;
}

int MapObject::y_of_position()
{
    return position.y;
}

void MapObject::FUN_004786d0(int a, int b, int c, int d)
{
}

int MapObject::next_tile_x()
{
    return high_byte(position.x);
}

int MapObject::next_tile_y()
{
    return high_byte(position.y);
}

int MapObject::next_tile_layer()
{
    return position.z >> 13;
}

int MapObject::next_tile_angle()
{
    return heading;
}

int MapObject::check_shot_at_tile(int a, int b, int c, int d)
{
    return 0;
}

int MapObject::lay_in_rows(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

// An object of the entry's kind made and given the entry, or 0
extern "C" MapObject *__stdcall make_from_entry_id(unsigned id)
{
    MapObject *object = (MapObject *)make_by_kind(
        g_parameters.values_by_id(id)->word);
    if (!object)
        return 0;
    if (!object->make_from_entry(id)) {
        release(object);
        return 0;
    }
    return object;
}

// An object of what an entry makes
static __forceinline MapObject *make_object(unsigned id)
{
    MapObject *object =
        (MapObject *)make_by_kind(g_parameters.values_by_id(id)->word);
    if (!object)
        return 0;
    if (!object->make_from_entry(id)) {
        release(object);
        return 0;
    }
    return object;
}

static __forceinline void hold_again(MapObject *object)
{
    if (object)
        ++object->references;
}

// The same, in a reference of its own; its player's part given, set up if a
// is set, and told that it is made. 0 if any refuses.
extern "C" MapObject *__stdcall make_map_object(int id, PlayerPart *part, int sets_up)
{
    MapObject *object = (MapObject *)g_null_object_map;
    MapObject *made = make_object(id);
    if (!made) {
        release(object);
        return 0;
    }
    MapObject *old = object;
    object = made;
    release(old);
    if (part && !object->set_player_part(part)) {
        release(object);
        return 0;
    }
    if (sets_up)
        object->set_up(-1);
    object->after_set_up();
    hold_again(object);
    release(object);
    return object;
}

// Whether it's a weapon of another kind than 2 and 9
static __forceinline bool is_weapon(MapObject *part)
{
    return IS_A(part, OBJECT_WEAPON)
        && part->entry_values[26] != 2 && part->entry_values[26] != 9;
}

// Whether the parts of a vehicle include a weapon other than kinds 2 and
// 9 (*weapon), and whether its value 38 (bits 3 to 5) is 3 to 5 (*b): its
// kind returned
extern "C" unsigned __stdcall sort_out_vehicle(MapObject *object, int *weapon, int *flies)
{
    *weapon = 0;
    *flies = 0;
    unsigned kind = object->class_bits();
    if (kind == 0xc00101) {
        DWORD chassis = object->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
        *flies = chassis == 3 || chassis == 4 || chassis == 5;
        for (int i = 0; i < 4; i++) {
            MapObject *part = object->child(i);
            if (part) {
                if (is_weapon(part)) {
                    *weapon = 1;
                    return kind;
                }
                part = part->child(0);
                if (part && is_weapon(part)) {
                    *weapon = 1;
                    return kind;
                }
            }
        }
        return kind;
    }
    return kind;
}

// Ids by the kind of vehicle, whether it has a weapon and its *b above:
// two sets of ten, alike but for their 14th byte
extern "C" const GUID g_vehicle_script_ids[2][11];

extern "C" void __stdcall vehicle_script_id(unsigned kind, int weapon, int flies, GUID *id, int first)
{
    switch (kind) {
    case 0x4c00101:
        *id = first ? g_vehicle_script_ids[0][4] : g_vehicle_script_ids[1][4];
        break;
    case OBJECT_TRANSPORTER:
        *id = first ? g_vehicle_script_ids[0][10] : g_vehicle_script_ids[1][10];
        break;
    case OBJECT_REPAIR_VEHICLE:
        *id = first ? g_vehicle_script_ids[0][5] : g_vehicle_script_ids[1][5];
        break;
    case OBJECT_CARRIER:
        *id = first ? g_vehicle_script_ids[0][2] : g_vehicle_script_ids[1][2];
        break;
    case OBJECT_MINELAYER:
        *id = first ? g_vehicle_script_ids[0][6] : g_vehicle_script_ids[1][6];
        break;
    case OBJECT_SUPPLY_VEHICLE:
        *id = first ? g_vehicle_script_ids[0][7] : g_vehicle_script_ids[1][7];
        break;
    case OBJECT_BUILDER:
        *id = first ? g_vehicle_script_ids[0][3] : g_vehicle_script_ids[1][3];
        break;
    case OBJECT_VEHICLE:
        if (weapon) {
            if (flies)
                *id = first ? g_vehicle_script_ids[0][8] : g_vehicle_script_ids[1][8];
            else
                *id = first ? g_vehicle_script_ids[0][0] : g_vehicle_script_ids[1][0];
        } else
            *id = first ? g_vehicle_script_ids[0][1] : g_vehicle_script_ids[1][1];
        break;
    default:
        if (weapon) {
            if (flies)
                *id = first ? g_vehicle_script_ids[0][8] : g_vehicle_script_ids[1][8];
            else
                *id = first ? g_vehicle_script_ids[0][0] : g_vehicle_script_ids[1][0];
        } else
            *id = first ? g_vehicle_script_ids[0][1] : g_vehicle_script_ids[1][1];
        break;
    }
}

// Whether an object is of a sort, by number: 2 armed, 9 armed with *b
// above, 10 unarmed; the others kinds of vehicle, and 11 kind 0x20101
extern "C" int __stdcall is_of_sort(unsigned kind, int sort, int weapon, int b);

extern "C" int __stdcall is_object_of_sort(MapObject *object, int sort)
{
    if (!object)
        return 0;
    int weapon, b;
    unsigned kind = sort_out_vehicle(object, &weapon, &b);
    return is_of_sort(kind, sort, weapon, b);
}

// The same by the object's kind, and whether it has a weapon
extern "C" int __stdcall is_of_sort(unsigned kind, int sort, int weapon, int flies)
{
    switch (kind) {
    case OBJECT_VEHICLE:
        if (weapon) {
            if (flies)
                return sort == 9;
            return sort == 2;
        }
        return sort == 10;
    case OBJECT_UNIT_LIST:
        return sort == 11;
    case OBJECT_SUPPLY_VEHICLE:
        return sort == 7;
    case OBJECT_BUILDER:
        return sort == 8;
    case 0x4c00101:
        return sort == 4;
    case OBJECT_REPAIR_VEHICLE:
        return sort == 6;
    case OBJECT_CARRIER:
        return sort == 5;
    case OBJECT_MINELAYER:
        return sort == 3;
    case OBJECT_TRANSPORTER:
        return sort == 16;
    }
    return 0;
}

// --- saved and loaded -------------------------------------------------------

// An entry's id read as its name's length and name, -1 for none
extern "C" void __stdcall read_entry_id(Stream *stream, int *id)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good())
            deallocate(name);
        name[length] = 0;
        if (name) {
            *id = g_parameters.find_entry(name);
            deallocate(name);
            return;
        }
    }
    *id = -1;
}

// An entry's name by its id: the group's first if there's no such entry
static __forceinline const char *entry_name(int id)
{
    if ((id >> 16) < g_parameters.groups.count
        && (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count)
        return g_parameters.entry_by_id(id)->name;
    id &= 0xffff0000;
    if ((id >> 16) < g_parameters.groups.count
        && (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count)
        return g_parameters.entry_by_id(id)->name;
    return 0;
}

// And written
extern "C" void __stdcall write_entry_id(Stream *stream, int id)
{
    const char *name;
    if (id != -1 && (name = entry_name(id)) != 0) {
        int length = strlen(name);
        write_value(stream, length);
        if (length)
            Stream *volatile result = stream->write(name, length);
    } else
        write_value(stream, 0);
}

// A player's part read: by the player's number while a level goes alone,
// else as an object
extern "C" int __stdcall read_player_part(Stream *stream, PlayerPart **part)
{
    if (is_one_level_file()) {
        int number;
        read_value(stream, number);
        if (number != -1) {
            Player *player = g_players[number];
            if (player && player->part_in(one_level_index())) {
                player = g_players[number];
                *part = player->part_in(one_level_index());
            }
        }
        return 1;
    }
    stream->read_object((CountedObject **)part);
    return 1;
}

// And written
extern "C" int __stdcall write_player_part(Stream *stream, PlayerPart *part)
{
    if (is_one_level_file()) {
        if (part) {
            write_value(stream, part->player_number);
            return 1;
        }
        write_value(stream, -1);
        return 0;
    }
    stream->write_object((CountedObject *)part);
    return 1;
}

// A position read: from the level's edges while a level goes alone
extern "C" int __stdcall read_position_in_level(Stream *stream, Position *position)
{
    if (is_one_level_file()) {
        Level *level = g_levels[one_level_index()];
        if (!position->read(stream))
            stream->status = STATUS_MISUSE;
        if (!level)
            return 0;
        int x = level->edges.left << 8;
        position->x += x;
        int y = level->edges.top << 8;
        position->y += y;
        return 1;
    }
    if (!position->read(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

// And written
extern "C" int __stdcall write_position_in_level(Stream *stream, const Position *position)
{
    if (is_one_level_file()) {
        Position from(position->x, position->y, position->z);
        Level *level = g_levels[one_level_index()];
        if (!level) {
            if (!from.write(stream))
                stream->status = STATUS_MISUSE;
            return 0;
        }
        from.x -= (WORD)((BYTE)level->edges.left << 8);
        from.y -= (WORD)((BYTE)level->edges.top << 8);
        if (!from.write(stream))
            stream->status = STATUS_MISUSE;
        return 1;
    }
    if (!((Position *)position)->write(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

MapObject *MapObject::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    g_map_object_count--;
    if (object_sounds)
        object_sounds->release_reference();
    if (mesh)
        mesh->release_reference();
    CountedObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
