// The objects on the map (MapObject, src/unit.h) saved and loaded, what
// they leave behind, one made from the console's text, and the scripts'
// files that go with a unit.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "address.h"
#include "unit.h"
#include "mesh.h"
#include "params.h"
#include "part.h"
#include "player.h"
#include "production.h"
#include "stream.h"
#include "serial.h"
#include "levels.h"
#include "level.h"
#include "objects.h"
#include "index.h"
#include "names.h"
#include "game.h"
#include "view.h"
#include "terrain.h"
#include "collection.h"
#include "lists.h"
#include "found.h"
#include "mission.h"
#include "building.h"
#include "effects.h"
#include "script.h"
#include "buildingkind.h"
#include "objectkind.h"

extern "C" void *__stdcall FUN_00460ff0(unsigned size);
extern "C" const GUID DAT_00730960;                 // the null one
extern "C" const GUID g_no_guid;                    // and another copy of it
extern "C" const char DAT_007455b4[];               // the pattern of the scripts' names

// --- entries by name -------------------------------------------------------

// An entry's id read as its name's length and name, -1 for none (0x476ea0's)
static __forceinline int read_entry(Stream *stream)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good())
            deallocate(name);
        name[length] = 0;
        if (name) {
            int id = g_parameters.find_entry(name);
            deallocate(name);
            return id;
        }
    }
    return -1;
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

static __forceinline void write_entry(Stream *stream, int id)
{
    const char *name;
    if (id != -1 && (name = entry_name(id)) != 0) {
        int length = strlen(name);
        write_value(stream, length);
        if (length)
            stream->write(name, length);
    } else
        write_value(stream, 0);
}

// The same into its place, before the name's given back
static __forceinline void read_entry(Stream *stream, unsigned &to)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good())
            deallocate(name);
        name[length] = 0;
        if (name) {
            to = g_parameters.find_entry(name);
            deallocate(name);
            return;
        }
    }
    to = (unsigned)-1;
}

extern "C" void __stdcall FUN_00477030(Stream *stream, SortedNumberArray *ids)
{
    int count;
    read_value(stream, count);
    array_set_size(ids, count);
    for (int i = 0; i < count; i++)
        ids->elements[i] = read_entry(stream);
}

extern "C" void __stdcall FUN_00477220(Stream *stream, const SortedNumberArray *ids)
{
    int count = ids->count;
    write_value(stream, count);
    for (int i = 0; i < count; i++)
        write_entry(stream, ids->elements[i]);
}

// --- an object -------------------------------------------------------------

int MapObject::FUN_00476a50(Stream *stream)
{
    if (!CountedObject::read(stream))
        return 0;
    read_entry(stream, entry_id);
    entry_values = (DWORD *)g_parameters.values_by_id(entry_id);
    if (!entry_values)
        return 0;
    Mesh *mesh = load_mesh(WORD_ADDRESS(const char *, entry_values[1]));
    if (!mesh)
        return 0;
    if (this->mesh)
        this->mesh->release_reference();
    this->mesh = mesh;
    if (entry_values[7] != 0xffffffff) {
        MessageSoundArray *voice = FUN_00675a30(entry_values[7]);
        if (!voice)
            return 0;
        if (field_18)
            field_18->release_reference();
        field_18 = voice;
    }
    read_value(stream, timed_flags);
    read_value(stream, timed_flags_tick);
    if (FUN_00468ec0()) {
        Level *level = g_levels[FUN_00468ed0()];
        read_position(stream, position);
        if (level) {
            position.x += (WORD)level->edges.left << 8;
            position.y += (WORD)level->edges.top << 8;
        }
    } else {
        read_position(stream, position);
    }
    if (!((Angles *)&heading)->read(stream))
        stream->status = STATUS_MISUSE;
    stream->read_object((CountedObject **)&parent);
    for (int i = 0; i < 4; i++)
        read_value(stream, animation_frames[i]);
    read_value(stream, lights_on);
    return 1;
}

int MapObject::FUN_00476c70(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_entry(stream, entry_id);
    write_value(stream, timed_flags);
    write_value(stream, timed_flags_tick);
    if (FUN_00468ec0()) {               // alone, its places count from the level's own corner
        Position position(this->position);
        Level *level = g_levels[FUN_00468ed0()];
        if (level) {
            position.x -= (WORD)level->edges.left << 8;
            position.y -= (WORD)level->edges.top << 8;
        }
        write_position(stream, position);
    } else {
        write_position(stream, position);
    }
    if (!((Angles *)&heading)->write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(parent);
    for (int i = 0; i < 4; i++)
        write_value(stream, animation_frames[i]);
    write_value(stream, lights_on);
    return 1;
}

// --- what it leaves --------------------------------------------------------

// The entry its value 11 names (the one after its last) made where it is:
// a mark on the ground or steps
void MapObject::FUN_00477960()
{
    if (entry_values[0x2c / 4] == 0xffffffff)
        return;
    Position position(0, 0, 0);
    Position point(0, 0, 0);
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    if (!parent) {
        position.assign(&this->position);
    } else {
        Position on(0, 0, 0);
        parent->FUN_004775d0(&position);
        parent->FUN_005e4480_s31(this, &on);
        position.FUN_00418d30(&on);
    }
    angles[0] = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        angles[0] += whole->heading;
    mesh->FUN_005f0030(0x2d, heading, &point);
    if ((short)point.x != -0x8000) {
        position.x += point.x;
        position.y += point.y;
    }
    if ((g_parameters.values_by_id(entry_values[0x2c / 4])->word & 0x20401) == 0x20401) {
        GroundMark *mark = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry_values[0x2c / 4]);
        mark->set_seen_by(FUN_00477df0());
        mark->place_at(&position, angles, 1);
        mark->FUN_0045ebd0();
        mark->give_up();
    } else {
        Class_00732c88 *steps = (Class_00732c88 *)FUN_00460ff0(sizeof(Class_00732c88));
        steps = steps ? steps->FUN_004b7cd0() : 0;
        Level *level = player_part() ? player_part()->get_level() : 0;
        DWORD *values = entry_values;
        steps->FUN_004b7d30(values[0x2c / 4], level, &position, (Angles *)angles,
                            FUN_00477df0());
        release(steps);
    }
}

extern "C" MapObject *__stdcall FUN_00475690(unsigned id);

// 0x475550's with a set: an object made of an entry, held, its part given and
// slots 7 and 8 called; 0 if any refuses
static __forceinline MapObject *make_for(unsigned id, PlayerPart *part)
{
    MapObject *object = 0;
    MapObject *made = FUN_00475690(id);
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
    object->FUN_00547ac0(-1);
    object->FUN_004a7da0();
    ++object->references;
    release(object);
    return object;
}

// The entry its value 13 names (a wreck, what's left of a building) made in
// its place, with the damage it went by; not if bit 27 of +4 is set
MapObject *MapObject::FUN_00477b80(int amount, int kinds)
{
    if (entry_values[0x34 / 4] == 0xffffffff || flags & 0x8000000)
        return 0;
    Position position(0, 0, 0);
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    if (!parent) {
        position.copy(this->position);
    } else {
        Position on;
        parent->FUN_004775d0(&position);
        parent->FUN_005e4480_s31(this, &on);
        position.FUN_00418d30(&on);
    }
    angles[0] = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        angles[0] += whole->heading;
    DWORD *values = entry_values;
    MapObject *made = make_for(values[0x34 / 4], player_part());
    ((PlacedObject *)made)->set_seen_by(FUN_00477df0());
    if ((made->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY) {
        made->FUN_0049bd80(high_byte(position.x), high_byte(position.y),
                           position.z >> 13, heading, 1);
        if (amount > 0)
            ((PlacedObject *)made)->FUN_0054a1c0(&position, 0, amount, kinds);
    } else if ((made->class_bits() & 0x40401) == 0x40401) {
        ((Class_00730438 *)made)->FUN_00462650(&position, (Angles *)angles);
    } else {
        made->place_at(&position, angles, 1);
    }
    release(made);
    return made;
}

// --- a record's kind -------------------------------------------------------

// What 0x475870 says of a unit, of what a production record makes: the kind,
// whether it has a weapon, and whether it flies
extern "C" unsigned __stdcall FUN_00475710(const ProductionRecord *record, int *weapon, int *b)
{
    const ParameterValue *values = g_parameters.values_by_id(record->product);
    *weapon = 0;
    *b = 0;
    unsigned kind = values->word;
    if (kind != 0xc00101)
        return kind;
    *b = g_parameters.groups.elements[record->product >> 16].FUN_0047b1b0(record->product) == 3;
    for (int i = 0; i < 4; i++) {
        int id = record->places[i].equipment;
        if (id == -1)
            continue;
        const ParameterValue *item = g_parameters.values_by_id(id);
        if (item->word == OBJECT_WEAPON && item[0x1a].word != 2 && item[0x1a].word != 9)
            *weapon = 1;
        else if (item->word == 0x402)
            return OBJECT_CARRIER;
        else if (item->word == 0x202)
            return OBJECT_REPAIR_VEHICLE;
        else if (item->word == 0x2002)
            return OBJECT_TRANSPORTER;
        id = record->places[i].record_id;
        if (id == -1)
            continue;
        item = g_parameters.values_by_id(id);
        if (item->word == OBJECT_WEAPON)
            *weapon = 1;
        else if (item->word == 0x402)
            return OBJECT_CARRIER;
        else if (item->word == 0x202)
            return OBJECT_REPAIR_VEHICLE;
        else if (item->word == 0x2002)
            return OBJECT_TRANSPORTER;
    }
    return OBJECT_VEHICLE;
}

// --- the scripts' files ----------------------------------------------------

// What the index has for a file: its value and its id, 0 and the null one
// without it, and the title it goes by
static __forceinline int value_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return 0;
    }
    int value = entry.field_10;
    entry.destruct();
    return value;
}

static __forceinline const GUID *id_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return &DAT_00730960;
    }
    const GUID *id = entry.archive_id ? &entry.archive_id->field_8 : &DAT_00730960;
    entry.destruct();
    return id;
}

static __forceinline const char *title_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    entry.destruct();
    return title;
}

static __forceinline void add_id(IdArray *ids, const GUID *from)
{
    int index = ids->count;
    GUID id = *from;
    ids->FUN_004741c0(index + 1, -1, 1);
    ids->elements[index] = id;
}

// The scripts there are: their ids, titles and the sorts of units they're for
extern "C" void __stdcall FUN_00475ac0(IdArray *ids, WideTextArray *titles,
                                       NumberArray *sorts)
{
    ByteText file;
    file.init();
    WideText title;
    title.init();
    if (ids->count > 0)
        ids->count = 0;
    if (titles->count > 0) {
        destruct_strings(titles->elements, titles->count);
        titles->count = 0;
    }
    if (sorts->count > 0)
        sorts->count = 0;
    ByteText pattern;
    int search = g_index.find_first(
        resource_name(&pattern, 0x1802, g_empty_text, DAT_007455b4)->buffer->text, &file);
    pattern.release();
    if (search >= 0) {
        do {
            const char *known = title_of(file.buffer->text);
            if (known) {
                look_up_text(&title, known);
            } else {
                WideText wide;
                file.to_wide(&wide);
                title.ref(&wide);
                wide.release();
            }
            int sort = value_of(file.buffer->text);
            add_id(ids, id_of(file.buffer->text));
            int index = titles->count;
            titles->set_size(index + 1, -1, 1);
            titles->elements[index].ref(&title);
            index = sorts->count;
            ((Class_00732674 *)sorts)->FUN_00496090(index + 1, -1, 1);
            sorts->elements[index] = sort;
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    title.release();
    file.release();
}

// Their ids alone
extern "C" void __stdcall list_object_ids(IdArray *ids)
{
    ByteText file;
    file.init();
    if (ids->count > 0)
        ids->count = 0;
    ByteText pattern;
    int search = g_index.find_first(
        resource_name(&pattern, 0x1802, g_empty_text, DAT_007455b4)->buffer->text, &file);
    pattern.release();
    if (search >= 0) {
        do {
            add_id(ids, id_of(file.buffer->text));
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    file.release();
}

extern "C" unsigned __stdcall FUN_00475870(MapObject *object, int *weapon, int *b);
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b);

extern "C" int __stdcall FUN_00476460(CActive *unit, GUID id)
{
    ByteText name;
    __int64 found = g_index.stamp_of(
        g_index.name_of_id(&name, &id)->buffer->text);
    name.release();
    if (!found)
        return 0;
    int sort = value_of(g_index.name_of_id(&name, &id)->buffer->text);
    name.release();
    if (!unit)
        return 0;
    int weapon, b;
    unsigned kind = FUN_00475870(unit, &weapon, &b);
    return LS_004780f0(kind, sort, weapon, b);
}

// --- the console's ---------------------------------------------------------

extern "C" CountedObject *__stdcall make_from_record(const ProductionRecord *record,
                                                     PlayerPart *part);
extern "C" const char DAT_00740ba0[];       // two numbers, a third, and up to five names,
extern "C" const char DAT_007455b8[];       // or without the third

// Whether a building's entry has something of its own in one of its places
static __forceinline int place_taken(int entry, int place)
{
    const ParameterValue *values = g_parameters.values_by_id(entry);
    if ((values->word & OBJECT_BUILDING) != OBJECT_BUILDING)
        return 0;
    int own;
    switch (place) {
    case 0:
        own = values[0x23].word;
        break;
    case 1:
        own = values[0x25].word;
        break;
    case 2:
        own = values[0x27].word;
        break;
    case 3:
        own = values[0x29].word;
        break;
    default:
        return 1;
    }
    return own != -1;
}

// Whether the current view is of the ground
static __forceinline int on_ground()
{
    View *view = current_view();
    return view && g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
}

// A unit or a building made and put at a tile: x, y, its angle, its entry's
// name and those of what's in its places ("@" before what's on that)
extern "C" int __stdcall FUN_00478740(const char *text)
{
    int angle = 0;
    ProductionRecord record;
    record.construct();
    char names[5][256];
    int i;
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    int x, y;
    if (sscanf(text, DAT_00740ba0, &x, &y, &angle, names[0], names[1], names[2], names[3],
               names[4]) < 4
        && sscanf(text, DAT_007455b8, &x, &y, names[0], names[1], names[2], names[3],
                  names[4]) < 3
        || !names[0][0] || (record.product = g_parameters.find_entry(names[0])) == -1) {
        record.FUN_004b9460();
        return 0;
    }
    int owned = g_parameters.groups.elements[record.product >> 16].field_4;
    record.shield = g_parameters.values_by_id(record.product)[0x68 / 4].word;
    for (i = 0; i < 4; i++) {
        char *name = names[i + 1];
        if (!*name)
            continue;
        char *second = strchr(name, '@');
        if (second) {
            *second = 0;
            int id = g_parameters.find_entry(name);
            if (id == -1 || place_taken(record.product, i))
                break;
            record.places[i].equipment = id;
            id = g_parameters.find_entry(second + 1);
            if (id == -1)
                break;
            record.places[i].record_id = id;
        } else {
            int id = g_parameters.find_entry(name);
            if (id == -1)
                break;
            if (!place_taken(record.product, i))
                record.places[i].equipment = id;
        }
    }
    PlayerPart *part = g_interface->get_part();
    MapObject *made = (MapObject *)make_from_record(&record, owned ? part : 0);
    ((PlacedObject *)made)->set_seen_by(0xffff);
    made->FUN_0049bd80(x, y, !on_ground(), angle, 1);
    release(made);
    record.FUN_004b9460();
    return 1;
}

// --- a unit's scripts ------------------------------------------------------

extern "C" NumberArray DAT_0076bf78;        // the sorts of the scripts there are
extern "C" BYTE DAT_0076bf8c;
extern "C" void __cdecl FUN_00476420();

extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first);

// The scripts a kind of unit can have, the one it's given first ahead of the
// others
extern "C" void __stdcall sort_scripts(unsigned kind, int weapon, int b, IdArray *ids,
                                       WideTextArray *titles)
{
    WideText title;
    title.init();
    if (!(DAT_0076bf8c & 1)) {
        DAT_0076bf8c |= 1;
        construct_array(&DAT_0076bf78);
        atexit(FUN_00476420);
    }
    if (DAT_0076bf78.count > 0)
        DAT_0076bf78.count = 0;
    FUN_00475ac0(ids, titles, &DAT_0076bf78);
    int count = ids->count;
    for (int i = 0; i < count; ) {
        if (LS_004780f0(kind, DAT_0076bf78.elements[i], weapon, b)) {
            i++;
            continue;
        }
        int after = ids->count - i - 1;
        if (after)
            memcpy(&ids->elements[i], &ids->elements[i + 1], after * sizeof(GUID));
        ids->count--;
        after = titles->count - i - 1;
        destruct_strings(&titles->elements[i], 1);
        if (after)
            memcpy(&titles->elements[i], &titles->elements[i + 1], after * sizeof *titles->elements);
        titles->count--;
        after = DAT_0076bf78.count - i - 1;
        if (after)
            memcpy(&DAT_0076bf78.elements[i], &DAT_0076bf78.elements[i + 1], after * sizeof(int));
        DAT_0076bf78.count--;
        count--;
    }

    GUID first;
    FUN_00475970(kind, weapon, b, &first, 1);
    for (int j = 0; j < ids->count; j++) {
        if (memcmp(&ids->elements[j], &first, sizeof(GUID)))
            continue;
        title.ref(&titles->elements[j]);
        int after = ids->count - j - 1;
        if (after)
            memcpy(&ids->elements[j], &ids->elements[j + 1], after * sizeof(GUID));
        ids->count--;
        after = titles->count - j - 1;
        destruct_strings(&titles->elements[j], 1);
        if (after)
            memcpy(&titles->elements[j], &titles->elements[j + 1], after * sizeof *titles->elements);
        titles->count--;

        int size = ids->count;
        if (size <= 0)
            ids->FUN_004741c0(1, -1, 1);
        else {
            ids->FUN_004741c0(size + 1, -1, 1);
            FUN_0071eb10(&ids->elements[1], &ids->elements[0], size * sizeof(GUID));
            memset(&ids->elements[0], 0, sizeof(GUID));
        }
        ids->elements[0] = first;
        size = titles->count;
        if (size <= 0)
            titles->set_size(1, -1, 1);
        else {
            titles->set_size(size + 1, -1, 1);
            destruct_strings(&titles->elements[size], 1);
            FUN_0071eb10(&titles->elements[1], &titles->elements[0], size * sizeof(int));
            construct_strings(&titles->elements[0], 1);
        }
        titles->elements[0].ref(&title);
        break;
    }
    if (DAT_0076bf78.count > 0)
        DAT_0076bf78.count = 0;
    title.release();
}

// --- an object made --------------------------------------------------------

// Of an entry, for a player's part of a level (0 for nobody's), or 0
static __forceinline MapObject *make_of(unsigned id, PlayerPart *part)
{
    MapObject *kept = 0;
    MapObject *made
        = (MapObject *)make_by_kind(g_parameters.values_by_id(id)->word);
    if (!made || !made->make_from_entry(id)) {
        release(made);
        release(kept);
        return 0;
    }
    release(kept);
    kept = made;
    if (part && !made->set_player_part(part)) {
        FUN_00497010((CountedObject **)&kept);
        return 0;
    }
    made->FUN_00547ac0(-1);
    made->FUN_004a7da0();
    kept->references++;
    made = kept;
    FUN_00497010((CountedObject **)&kept);
    return made;
}

#define FAILED                                                                  \
    {                                                                           \
        release(second);                                                        \
        release(item);                                                          \
        release(made);                                                          \
        return 0;                                                               \
    }

static __forceinline int is_first(PlayerPart *part)
{
    return part ? part->player->field_4c == 1 : 1;
}

// What a production record makes, for a player's part of a level: with what's
// in its places, its script and its name. 0 if any of it can't be.
extern "C" CountedObject *__stdcall make_from_record(const ProductionRecord *record,
                                                     PlayerPart *part)
{
    MapObject *item = 0;
    MapObject *second = 0;
    int weapon, b;
    unsigned kind = FUN_00475710(record, &weapon, &b);
    int entry = record->product;
    CActive *made = (CActive *)make_by_kind(kind);
    if (!made)
        return 0;
    if (!made->make_from_entry(entry) || part && !made->set_player_part(part)) {
        release(made);
        return 0;
    }
    made->FUN_00547ac0(-1);
    made->FUN_00547ac0_s11(record->record_id);
    if (record->shield != -1)
        made->FUN_00547ac0_s10(record->shield);
    for (int i = 0; i < 4; i++) {
        int id = record->places[i].equipment;
        if (id == -1)
            continue;
        MapObject *next
            = (MapObject *)make_by_kind(g_parameters.values_by_id(id)->word);
        if (!next || !next->make_from_entry(id)) {
            release(next);
            FAILED
        }
        release(item);
        item = next;
        if (!made->FUN_00667c90(item, i, 0))
            FAILED
        item->FUN_00547ac0(-1);
        id = record->places[i].record_id;
        if (id == -1)
            continue;
        next = (MapObject *)make_by_kind(g_parameters.values_by_id(id)->word);
        if (!next || !next->make_from_entry(id)) {
            release(next);
            FAILED
        }
        release(second);
        second = next;
        if (!made->FUN_00667c90(second, i, 1))
            FAILED
        second->FUN_00547ac0(-1);
    }
    if ((made->class_bits() & 0x400101) == 0x400101) {
        GUID id;
        LoadedScript *script;
        if (!memcmp(&record->script_id, &g_no_guid, sizeof(GUID))) {
            FUN_00475970(kind, weapon, b, &id, is_first(part));
            script = load_script_by_id(id);
        } else {
            script = load_script_by_id(record->script_id);
            if (!script) {
                FUN_00475970(kind, weapon, b, &id, is_first(part));
                script = load_script_by_id(id);
            }
        }
        if (!script)
            FAILED
        made->FUN_00547ac0_s9(script);
        if (record->record_name.buffer->length)
            ((ScriptedUnit *)made)->field_118.ref(&record->record_name);
        else if (record->record_id == -1) {
            WideText name;
            ((ScriptedUnit *)made)->field_118.ref(FUN_0052b650(&name, record));
            name.release();
        }
        script->release_reference();
    }
    made->FUN_004a7da0();
    made->references++;
    release(second);
    release(item);
    release(made);
    return made;
}

// --- and of the console's text ---------------------------------------------

// What's in a record's places, from their names, up to the first that can't be
static __forceinline void read_places(ProductionRecord &record, char names[5][256], int &i)
{
    for (i = 1; i < 5; i++) {
        char *name = names[i];
        if (!*name)
            continue;
        char *second = strchr(name, '@');
        if (second) {
            *second = 0;
            int id = g_parameters.find_entry(name);
            if (id == -1 || place_taken(record.product, i - 1))
                break;
            record.places[i - 1].equipment = id;
            id = g_parameters.find_entry(second + 1);
            if (id == -1)
                break;
            record.places[i - 1].record_id = id;
        } else {
            int id = g_parameters.find_entry(name);
            if (id == -1)
                break;
            if (!place_taken(record.product, i - 1))
                record.places[i - 1].equipment = id;
        }
    }
}

template <class T>
static __forceinline void keep_within(T &value, int least, int most)
{
    if (value < least)
        value = least;
    else if (value > most)
        value = most;
}

// A level's index among those open, or -1
static __forceinline int level_index(Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// What an object has left of its strength: in percent, and what it has destroyed
static __forceinline void set_strength(CActive *object, int strength, int destroyed,
                                       int electronics)
{
    if ((object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        object->hit_points = object->hit_points * strength / 100;
        object->field_b8 = destroyed;
        object->electronics = (electronics << 10) / 100;
        if (object->entry_values[0x48 / 4] < object->electronics)
            object->FUN_00411e50();
    } else if ((object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY) {
        object->hit_points = object->hit_points * strength / 100;
    }
}

static __forceinline Scenery *make_bridge()
{
    Scenery *bridge = (Scenery *)allocate_cleared(sizeof(Scenery));
    return bridge ? bridge->construct() : 0;
}

#define MADE_NONE                                                               \
    {                                                                           \
        record.FUN_004b9460();                                                  \
        return 0;                                                               \
    }

// Of its tile, angle, player, strength, what it destroyed, its electronics,
// its shield and its names, or a bridge of its entry's id, on the current level
extern "C" CountedObject *__stdcall FUN_00478ae0(const char *text)
{
    ProductionRecord record;
    record.construct();
    char names[5][256];
    int kind;
    for (kind = 0; kind < 5; kind++)
        names[kind][0] = 0;
    int id, x, y, angle, height;
    if (sscanf(text, "bridge %d, %d, %d, %d, %d, %d", &id, &x, &y, &angle, &height, &kind) == 6) {
        Scenery *bridge = make_bridge();
        bridge->make_from_entry(id);
        bridge->FUN_004be510(x, y, angle, height, kind);
        release(bridge);
        record.FUN_004b9460();
        return bridge;
    }
    int number, strength, destroyed, electronics, shield;
    if (sscanf(text, "%d, %d, %d, %d, %d, %d, %d, %d %s # %s %s %s %s", &x, &y, &angle, &number,
               &strength, &destroyed, &electronics, &shield, names[0], names[1], names[2],
               names[3], names[4]) < 9)
        MADE_NONE
    keep_within(strength, 0, 100);
    keep_within(destroyed, 0, 1020);
    keep_within(electronics, 0, 100);
    keep_within(shield, -1, 2);
    if (!names[0][0] || (id = g_parameters.find_entry(names[0])) == -1 || number < 0
        || number > 15)
        MADE_NONE
    const ParameterValue *values = g_parameters.values_by_id(id);
    if ((values->word & OBJECT_BUILDING) == OBJECT_BUILDING && values[0x7c / 4].word == 0x19)
        id = FUN_0042ff60(id, !on_ground());
    record.product = id;
    if ((values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE && (int)values[0x68 / 4].word >= 0)
        record.shield = shield;
    read_places(record, names, kind);

    PlayerPart *part = 0;
    if ((values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        Player *player = g_players[number];
        if (!player)
            player = FUN_00469510(number, number, number % 3 + 1, 0x10, 0, 0, 0);
        if (player)
            part = player->part_in(level_index(g_current_level));
    }
    CActive *made = (CActive *)make_from_record(
        &record, (values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE ? part : 0);
    if ((made->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        Building *building = (Building *)made;
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x19) {
            // a way between two levels: its other end on the other one
            int layer = on_ground();
            Building *other = (Building *)make_of(
                FUN_0042ff60(building->entry_id, layer), building->player_part());
            building->FUN_0042ff80(other);
            other->FUN_0042ff80(building);
            other->FUN_0049bd80(x, y, layer, angle, 1);
            release(other);
        } else if (sort == 0x16 || sort == 0x17 || sort == 0x14 || sort == 0x15) {
            Building *carrier = find_carrier_beside(building, x, y, !on_ground());
            if (carrier) {
                Building *old = building->carrier;
                building->carrier = carrier;
                carrier->references++;
                release(old);
            }
        }
        if (building->building_kind == BUILDING_ENERGY_BATTERY)
            building->FUN_00420420(100);
    }
    made->set_seen_by(0xffff);
    made->FUN_0049bd80(x, y, !on_ground(), angle, 1);
    if (!(made->flags & 4)) {
        release(made);
        MADE_NONE
    }
    set_strength(made, strength, destroyed, electronics);
    release(made);
    record.FUN_004b9460();
    return made;
}

// The building of a kind on a tile told to another
#define AT_TILE(x, y, layer, kind, use)                                         \
    {                                                                           \
        CountedObject *found = 0;                                               \
        FUN_00549010(x, y, layer, &found);                                      \
        if (found) {                                                            \
            Building *other = (Building *)found;                                \
            if ((other->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING                      \
                && other->entry_values[0x7c / 4] == kind) {                     \
                use;                                                            \
            }                                                                   \
        }                                                                       \
        release(found);                                                         \
    }

// The same from what 0x479d50 writes: tiles counted from the level's corner,
// the layer with them, and the tiles of what it's linked to. The link of one
// that can't be made yet is given back, linked 0 then; without units and
// what's of kind 0x801 if that's asked.
extern "C" CountedObject *__stdcall FUN_00479420(const char *text, int scenery, int *link_x,
                                                 int *link_y, int *linked)
{
    ProductionRecord record;
    record.construct();
    *linked = -1;
    *link_y = -1;
    *link_x = -1;
    int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
    char names[5][256];
    int kind;
    for (kind = 0; kind < 5; kind++)
        names[kind][0] = 0;
    int x, y, angle, layer;
    if (sscanf(text, "bridge %s %d, %d, %d, %d, %d", names[0], &x, &y, &angle, &layer, &kind)
        == 6) {
        int id = g_parameters.find_entry(names[0]);
        if (id == -1)
            MADE_NONE
        x += g_current_level->edges.left;
        y += g_current_level->edges.top;
        Scenery *bridge = make_bridge();
        bridge->make_from_entry(id);
        bridge->FUN_004be510(x, y, angle, layer, kind);
        release(bridge);
        record.FUN_004b9460();
        return bridge;
    }
    int number, strength, destroyed, electronics, shield;
    if (sscanf(text, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d %s # %s %s %s %s", &x,
               &y, &layer, &angle, &number, &strength, &destroyed, &electronics, &shield, &x1,
               &y1, &x2, &y2, names[0], names[1], names[2], names[3], names[4]) < 14) {
        x1 = -1, y1 = -1, x2 = -1, y2 = -1;
        if (sscanf(text, "%d, %d, %d, %d, %d, %d, %d, %d, %d %s # %s %s %s %s", &x, &y, &layer,
                   &angle, &number, &strength, &destroyed, &electronics, &shield, names[0],
                   names[1], names[2], names[3], names[4]) < 10)
            MADE_NONE
    }
    if (x1 != -1) {
        x1 += g_current_level->edges.left;
        y1 += g_current_level->edges.top;
    }
    if (x2 != -1) {
        x2 += g_current_level->edges.left;
        y2 += g_current_level->edges.top;
    }
    x += g_current_level->edges.left;
    y += g_current_level->edges.top;
    if (layer > 1)
        layer = 1;
    keep_within(strength, 0, 100);
    keep_within(destroyed, 0, 1020);
    keep_within(electronics, 0, 100);
    keep_within(shield, -1, 2);
    int id;
    if (!names[0][0] || (id = g_parameters.find_entry(names[0])) == -1 || number < 0
        || number > 15)
        MADE_NONE
    record.product = id;
    const ParameterValue *values = g_parameters.values_by_id(id);
    if (scenery && ((values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE
        || (values->word & OBJECT_MINE) == OBJECT_MINE))
        MADE_NONE
    if ((values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE && (int)values[0x68 / 4].word >= 0)
        record.shield = shield;
    read_places(record, names, kind);

    PlayerPart *part = 0;
    if ((values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        if (!g_players[number])
            MADE_NONE
        part = g_players[number]->part_in(level_index(g_current_level));
        if (!part)
            MADE_NONE
    }
    CActive *made = (CActive *)make_from_record(
        &record, (values->word & OBJECT_ACTIVE) == OBJECT_ACTIVE ? part : 0);
    Building *building = (Building *)made;
    if ((made->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        if (building->entry_values[0x7c / 4] == 0x19)
            AT_TILE(x, y, layer == 0, 0x19,
                    building->FUN_0042ff80(other); other->FUN_0042ff80(building))
        if (building->building_kind == BUILDING_ENERGY_BATTERY)
            building->FUN_00420420(100);
    }
    made->FUN_0049bd80(x, y, layer, angle, 1);
    if (!(made->flags & 4)) {
        release(made);
        MADE_NONE
    }
    set_strength(made, strength, destroyed, electronics);
    if ((made->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x1b) {
            if (x1 != -1 && y1 != -1)
                AT_TILE(x1, y1, 0, 0x1b, building->FUN_0042d6a0(other))
            if (x2 != -1 && y2 != -1)
                AT_TILE(x2, y2, 0, 0x1b, building->FUN_0042d6a0(other))
        } else if (x1 != -1 && y1 != -1
                   && (sort == 0x10 || sort == 0x16 || sort == 0x17 || sort == 0x14
                       || sort == 0x15)) {
            *link_x = x1;
            *link_y = y1;
            *linked = 0;
        }
    }
    release(made);
    record.FUN_004b9460();
    return made;
}

// --- an object as text -----------------------------------------------------

extern "C" const char DAT_00745534[];       // what's between two names

static __forceinline const char *name_of(int id)
{
    return g_parameters.entry_by_id(id)->field_4;
}

// Whether an object is there, and on the map
static __forceinline int is_there(const MapObject *object)
{
    return object && object->flags & 2 && object->flags & 4;
}

// What 0x479420 makes the same object of. Shots and what's of kind 0x80101
// have none, and aren't.
extern "C" int __stdcall FUN_00479d50(CActive *object, int x, int y, ByteText *out)
{
    if ((object->class_bits() & 0x401) == 0x401
        || (object->class_bits() & OBJECT_STARTING_POINT) == OBJECT_STARTING_POINT) {
        ByteText empty;
        empty.init();
        share(*out, empty);
        empty.release();
        return 0;
    }
    if ((object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY
        && object->entry_values[0x54 / 4] & 0x100) {
        ((Scenery *)object)->FUN_004c0eb0(out);
        return 1;
    }
    int number, destroyed;
    if ((object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        number = object->player_part() ? object->player_part()->player_number : 0;
        destroyed = object->player_part() ? (WORD)object->FUN_005463b0_s52() : -1;
    } else {
        destroyed = 0;
        number = 0;
    }
    int shield = (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE ? object->shield_entry
        : -1;
    int electronics = (WORD)object->FUN_005463b0_s57()
        ? object->GetElectronics() * 100 / (WORD)object->FUN_005463b0_s57()
        : 0;
    int strength = object->max_hp()
        ? object->GetHP() * 100 / object->max_hp()
        : 0;
    format_bytes(out, "%i, %i, %i, %i, %i, %i, %i, %i, %i", high_byte(object->position.x) - x,
                high_byte(object->position.y) - y, object->position.z >> 13,
                (object->heading + 0x20) & 0xc0, number, strength, destroyed,
                electronics, shield);
    if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        Building *building = (Building *)object;
        ByteText links;
        links.init();
        int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x1b) {
            MapObject *linked = building->field_270[0];
            if (is_there(linked)) {
                x1 = high_byte(linked->position.x);
                y1 = high_byte(linked->position.y);
            }
            linked = building->field_270[1];
            if (is_there(linked)) {
                x2 = high_byte(linked->position.x);
                y2 = high_byte(linked->position.y);
            }
        } else if (sort == 0x10) {
            MapObject *linked = building->FUN_00430d00();
            if (is_there(linked)) {
                x1 = high_byte(linked->position.x);
                y1 = high_byte(linked->position.y);
            }
        } else if (sort == 0x16 || sort == 0x17 || sort == 0x14 || sort == 0x15) {
            MapObject *linked = building->carrier;
            if (is_there(linked)) {
                x1 = high_byte(linked->position.x);
                y1 = high_byte(linked->position.y);
            }
        }
        format_bytes(&links, ", %i, %i, %i, %i", x1, y1, x2, y2);
        out->append(links.buffer->text);
        links.release();
    }
    out->append(DAT_00745534);
    out->append(name_of(object->entry_id));
    if ((object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE) {
        int written = 0;
        for (int i = 0; i < 4; i++) {
            MapObject *item = object->child(i);
            if (!item)
                continue;
            if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
                // what its entry gives it isn't named
                const ParameterValue *values = g_parameters.values_by_id(object->entry_id);
                int id = item->entry_id;
                if (values[0x23].word == id || values[0x25].word == id || values[0x27].word == id
                    || values[0x29].word == id)
                    continue;
            }
            if (written++ == 0)
                out->append(" # ");
            else
                out->append(DAT_00745534);
            out->append(name_of(item->entry_id));
            if ((item->class_bits() & 2) == 2 && item->child(-1)) {
                out->append("@");
                out->append(name_of(item->child(-1)->entry_id));
            }
        }
    }
    return 1;
}

void Scenery::FUN_004c0eb0(ByteText *out)
{
    format_bytes(out, "bridge %s %d, %d, %d, %d, %d", name_of(entry_id),
                high_byte(position.x), high_byte(position.y),
                heading, position.z, (char)field_68);
}
