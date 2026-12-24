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

// The null object the game stores in a slot it clears: 0, in .rdata
static void *const DAT_00730ae8 = 0;

// How many objects there are: the constructor counts them, the destructor
// uncounts them
extern "C" int DAT_0076bf90;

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
    field_18 = 0;
    position.clear();
    heading = 0;
    field_2b = 0;
    field_2c = 0;
    set_vftable(this, &vftable);
    DAT_0076bf90++;
    entry_id = (unsigned)-1;
    position.clear();
    heading = 0;
    field_2b = 0;
    field_2c = 0;
    set_mesh(mesh, (Mesh *)DAT_00730ae8);
    set_18(field_18, (MessageSoundArray *)DAT_00730ae8);
    timed_flags = 0;
    timed_flags_tick = 0;
    parent = 0;
    entry_values = 0;
    lights_on = 0xff;
    return this;
}

void MapObject::destruct()
{
    set_vftable(this, &vftable);
    DAT_0076bf90--;
    if (field_18)
        field_18->release_reference();
    if (mesh)
        mesh->release_reference();
    CountedObject::destruct();
}

// Slot 6
int MapObject::make_from_entry(unsigned id)
{
    CountedObject::FUN_006ffb70();
    entry_id = id;
    position.clear();
    heading = 0;
    field_2b = 0;
    field_2c = 0;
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
            MessageSoundArray *made = FUN_00675a30(entry_values[7]);
            if (!made)
                return 0;
            set_18(field_18, made);
        }
    }
    flags |= 3;
    return 1;
}

int MapObject::FUN_004769d0()
{
    return -1;
}

// Slot 5: off what it's a part of, its mesh let go of
void MapObject::FUN_004769e0()
{
    if (parent)
        parent->FUN_00630160(this, -1);
    set_mesh(mesh, (Mesh *)DAT_00730ae8);
    CountedObject::FUN_006ffb80();
    flags &= ~3;
}

void MapObject::FUN_00476a20(int a)
{
    if (a != 1)
        FUN_004a7da0_s14();
    if (a == 0)
        flags &= ~2;
}

CActive *MapObject::vehicle()
{
    if (!parent)
        return 0;
    return parent->vehicle();
}

PlacedObject *MapObject::FUN_004775b0(int a)
{
    if (!parent)
        return 0;
    return parent->FUN_004775b0(a);
}

void MapObject::FUN_004775d0(Position *position)
{
    if (!parent) {
        position->copy(this->position);
        return;
    }
    Position on(0, 0, 0);
    parent->FUN_004775d0(position);
    parent->FUN_005e4480_s31(this, &on);
    position->add(on);
}

void MapObject::FUN_00477650(BYTE *a)
{
    *a = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        *a += whole->heading;
}

DWORD MapObject::FUN_00477680()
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
    unsigned count = ((const BYTE *)&mesh->field_14)[3];
    return count ? count : 1;
}

// Slot 40, its tick: the next frame of its mesh
int MapObject::FUN_004776d0(int a)
{
    animation_frames[0]++;
    if (animation_frames[0] == frame_count(mesh))
        animation_frames[0] = 0;
    return 1;
}

int MapObject::place_at(const Position *position, const BYTE *a, int b)
{
    this->position.copy(*position);
    heading = a[0];
    field_2b = a[1];
    field_2c = a[2];
    return 1;
}

int MapObject::FUN_00477740(WORD x, WORD y, BYTE a)
{
    position.x += x;
    position.y += y;
    heading += a;
    return 1;
}

void MapObject::FUN_00477770(int a, Position *position)
{
    position->copy(this->position);
}

void MapObject::FUN_004777a0(Position *position)
{
    position->copy(this->position);
}

int MapObject::FUN_004777d0(const Position *from, Position *out)
{
    out->copy(position);
    return 0;
}

int MapObject::FUN_00477800(const Position *from, Position *position)
{
    position->copy(this->position);
    return 0;
}

void MapObject::set_flags(BYTE bits)
{
    timed_flags |= bits;
}

BYTE MapObject::FUN_00477850()
{
    BYTE bits = timed_flags;
    if ((timed_flags & 0xf) && g_world_tick > timed_flags_tick + 20)
        bits &= 0xf0;
    timed_flags &= 0xf0;
    return bits;
}

void MapObject::clear_flags(BYTE bits)
{
    timed_flags &= ~bits;
}

void MapObject::set_timed_flags(BYTE bits)
{
    timed_flags_tick = g_world_tick;
    timed_flags |= bits;
}

int MapObject::FUN_004778c0(Shot *shot, const Position *position, int part,
                            int amount, int kinds, int *held, int now)
{
    return 0;
}

void MapObject::FUN_004778d0(int a, int b)
{
    FUN_004a7da0_s61();
    FUN_00477900(a, b);
}

// Slot 62: gone from the map, slots 63 and 64 told
void MapObject::FUN_00477900(int a, int b)
{
    references++;
    FUN_00476a20(0);
    FUN_00477960();
    FUN_00477b80(a, b);
    if (--references == 0) {
        if (flags & 1)
            FUN_006ffb80();
        MapObject *self = this;
        if (self)
            self->deleting_destructor(1);
    }
}

void MapObject::FUN_00477de0(BYTE a)
{
    lights_on = a;
}

WORD MapObject::FUN_00477df0()
{
    return 0xffff;
}

int MapObject::FUN_004786b0()
{
    return position.x;
}

int MapObject::FUN_004786c0()
{
    return position.y;
}

void MapObject::FUN_004786d0(int a, int b, int c, int d)
{
}

int MapObject::FUN_004786e0()
{
    return high_byte(position.x);
}

int MapObject::FUN_004786f0()
{
    return high_byte(position.y);
}

int MapObject::FUN_00478700()
{
    return position.z >> 13;
}

int MapObject::FUN_00478710()
{
    return heading;
}

int MapObject::FUN_00478720(int a, int b, int c, int d)
{
    return 0;
}

int MapObject::FUN_00478730(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

// An object of the entry's kind made and given the entry, or 0
extern "C" MapObject *__stdcall FUN_00475690(unsigned id)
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

// 0x475690, inline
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

// The same, in a reference of its own; the player's part it's of given
// (slot 38), slot 7 called if asked for, then slot 8. 0 if any refuses.
extern "C" MapObject *__stdcall make_map_object(int id, PlayerPart *part, int a)
{
    MapObject *object = (MapObject *)DAT_00730ae8;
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
    if (a)
        object->FUN_00547ac0(-1);
    object->FUN_004a7da0();
    hold_again(object);
    release(object);
    return object;
}

// Whether it's a weapon of another kind than 2 and 9
static __forceinline bool is_weapon(MapObject *part)
{
    return (part->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
        && part->entry_values[26] != 2 && part->entry_values[26] != 9;
}

// Whether the parts of a vehicle include a weapon other than kinds 2 and
// 9 (*weapon), and whether its value 38 (bits 3 to 5) is 3 to 5 (*b): its
// kind returned
extern "C" unsigned __stdcall FUN_00475870(MapObject *object, int *weapon, int *b)
{
    *weapon = 0;
    *b = 0;
    unsigned kind = object->class_bits();
    if (kind == 0xc00101) {
        DWORD chassis = object->entry_values[38] >> 3 & 7;
        *b = chassis == 3 || chassis == 4 || chassis == 5;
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
extern "C" const GUID DAT_00748d48[2][11];

extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first)
{
    switch (kind) {
    case 0x4c00101:
        *id = first ? DAT_00748d48[0][4] : DAT_00748d48[1][4];
        break;
    case OBJECT_TRANSPORTER:
        *id = first ? DAT_00748d48[0][10] : DAT_00748d48[1][10];
        break;
    case OBJECT_REPAIR_VEHICLE:
        *id = first ? DAT_00748d48[0][5] : DAT_00748d48[1][5];
        break;
    case OBJECT_CARRIER:
        *id = first ? DAT_00748d48[0][2] : DAT_00748d48[1][2];
        break;
    case OBJECT_MINELAYER:
        *id = first ? DAT_00748d48[0][6] : DAT_00748d48[1][6];
        break;
    case OBJECT_SUPPLY_VEHICLE:
        *id = first ? DAT_00748d48[0][7] : DAT_00748d48[1][7];
        break;
    case OBJECT_BUILDER:
        *id = first ? DAT_00748d48[0][3] : DAT_00748d48[1][3];
        break;
    case OBJECT_VEHICLE:
        if (weapon) {
            if (b)
                *id = first ? DAT_00748d48[0][8] : DAT_00748d48[1][8];
            else
                *id = first ? DAT_00748d48[0][0] : DAT_00748d48[1][0];
        } else
            *id = first ? DAT_00748d48[0][1] : DAT_00748d48[1][1];
        break;
    default:
        if (weapon) {
            if (b)
                *id = first ? DAT_00748d48[0][8] : DAT_00748d48[1][8];
            else
                *id = first ? DAT_00748d48[0][0] : DAT_00748d48[1][0];
        } else
            *id = first ? DAT_00748d48[0][1] : DAT_00748d48[1][1];
        break;
    }
}

// Whether an object is of a sort, by number: 2 armed, 9 armed with *b
// above, 10 unarmed; the others kinds of vehicle, and 11 kind 0x20101
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b);

extern "C" int __stdcall FUN_00476690(MapObject *object, int sort)
{
    if (!object)
        return 0;
    int weapon, b;
    unsigned kind = FUN_00475870(object, &weapon, &b);
    return LS_004780f0(kind, sort, weapon, b);
}

// The same by the object's kind, and whether it has a weapon
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b)
{
    switch (kind) {
    case OBJECT_VEHICLE:
        if (weapon) {
            if (b)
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
        return g_parameters.entry_by_id(id)->field_4;
    id &= 0xffff0000;
    if ((id >> 16) < g_parameters.groups.count
        && (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count)
        return g_parameters.entry_by_id(id)->field_4;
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
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part)
{
    if (FUN_00468ec0()) {
        int number;
        read_value(stream, number);
        if (number != -1) {
            Player *player = g_players[number];
            if (player && player->part_in(FUN_00468ed0())) {
                player = g_players[number];
                *part = player->part_in(FUN_00468ed0());
            }
        }
        return 1;
    }
    stream->read_object((CountedObject **)part);
    return 1;
}

// And written
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part)
{
    if (FUN_00468ec0()) {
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
extern "C" int __stdcall FUN_00477450(Stream *stream, Position *position)
{
    if (FUN_00468ec0()) {
        Level *level = g_levels[FUN_00468ed0()];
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
extern "C" int __stdcall FUN_004774e0(Stream *stream, const Position *position)
{
    if (FUN_00468ec0()) {
        Position from(position->x, position->y, position->z);
        Level *level = g_levels[FUN_00468ed0()];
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

MapObject *MapObject::FUN_00476860(unsigned flags)
{
    set_vftable(this, &vftable);
    DAT_0076bf90--;
    if (field_18)
        field_18->release_reference();
    if (mesh)
        mesh->release_reference();
    CountedObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
