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
#include "objectkindmore.h"

extern "C" void *allocate_timed_steps(unsigned size);
extern "C" const GUID g_null_id;                    // the null one
extern "C" const GUID g_no_guid;                    // and another copy of it
extern "C" const char g_script_name_pattern[];      // the pattern of the scripts' names

// --- entries by name -------------------------------------------------------

// An entry's id read as its name's length and name, -1 for none (read_entry_id's)
static inline int read_entry(Stream *stream)
{
    int length = 0;
    read_value(stream, length);
    if (length && !stream->holds((unsigned)length, 1)) {
        stream->status = STATUS_FAILED;
    } else if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good()) {
            deallocate(name);
        } else {
            name[length] = 0;
            int id = g_parameters.find_entry(name);
            deallocate(name);
            return id;
        }
    }
    return -1;
}

// An entry's name by its id: the group's first if there's no such entry
static inline const char *entry_name(int id)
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

static inline void write_entry(Stream *stream, int id)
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
static inline void read_entry(Stream *stream, unsigned &to)
{
    int length = 0;
    read_value(stream, length);
    if (length && !stream->holds((unsigned)length, 1)) {
        stream->status = STATUS_FAILED;
    } else if (length) {
        char *name = (char *)allocate_cleared(length + 1);
        if (!stream->read(name, length)->good()) {
            deallocate(name);
        } else {
            name[length] = 0;
            to = g_parameters.find_entry(name);
            deallocate(name);
            return;
        }
    }
    to = (unsigned)-1;
}

extern "C" void read_sorted_ids(Stream *stream, SortedNumberArray *ids)
{
    int count;
    read_value(stream, count);
    array_set_size(ids, count);
    for (int i = 0; i < count; i++)
        ids->elements[i] = read_entry(stream);
}

extern "C" void write_sorted_ids(Stream *stream, const SortedNumberArray *ids)
{
    int count = ids->count;
    write_value(stream, count);
    for (int i = 0; i < count; i++)
        write_entry(stream, ids->elements[i]);
}

// --- an object -------------------------------------------------------------

int MapObject::own_read(Stream *stream)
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
        MessageSoundArray *voice = load_message_sounds(entry_values[7]);
        if (!voice)
            return 0;
        if (object_sounds)
            object_sounds->release_reference();
        object_sounds = voice;
    }
    read_value(stream, sounds_made);
    read_value(stream, once_sounds_tick);
    if (is_one_level_file()) {
        Level *level = g_levels[one_level_index()];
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

int MapObject::own_write(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_entry(stream, entry_id);
    write_value(stream, sounds_made);
    write_value(stream, once_sounds_tick);
    if (is_one_level_file()) {          // alone, its places count from the level's own corner
        Position position(this->position);
        Level *level = g_levels[one_level_index()];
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
void MapObject::leave_track()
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
        parent->position_on_map(&position);
        parent->position_of_part(this, &on);
        position.add_called(&on);
    }
    angles[0] = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        angles[0] += whole->heading;
    mesh->position_of_slot(0x2d, heading, &point);
    if ((short)point.x != -0x8000) {
        position.x += point.x;
        position.y += point.y;
    }
    if (MAKES_A(g_parameters.values_by_id(entry_values[0x2c / 4]), OBJECT_GROUND_MARK)) {
        GroundMark *mark = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry_values[0x2c / 4]);
        mark->set_seen_by(players_seeing());
        mark->place_at(&position, angles, 1);
        mark->mark_cell();
        mark->give_up();
    } else {
        TimedSteps *steps = (TimedSteps *)allocate_timed_steps(sizeof(TimedSteps));
        steps = steps ? steps->construct_called() : 0;
        Level *level = player_part() ? player_part()->get_level() : 0;
        DWORD *values = entry_values;
        steps->begin(values[0x2c / 4], level, &position, (Angles *)angles,
                     players_seeing());
        release(steps);
    }
}

extern "C" MapObject *make_from_entry_id(unsigned id);

// make_map_object's with a set: an object made of an entry, held, its part given and
// set_up and after_set_up called; 0 if any refuses
static inline MapObject *make_for(unsigned id, PlayerPart *part)
{
    MapObject *object = 0;
    MapObject *made = make_from_entry_id(id);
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
    object->set_up(-1);
    object->after_set_up();
    ++object->references;
    release(object);
    return object;
}

// The entry its value 13 names (a wreck, what's left of a building) made in
// its place, with the damage it went by; not if bit 27 of +4 is set
MapObject *MapObject::leave_remains(int amount, int kinds)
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
        parent->position_on_map(&position);
        parent->position_of_part(this, &on);
        position.add_called(&on);
    }
    angles[0] = heading;
    for (MapObject *whole = parent; whole; whole = whole->parent)
        angles[0] += whole->heading;
    DWORD *values = entry_values;
    MapObject *made = make_for(values[0x34 / 4], player_part());
    ((PlacedObject *)made)->set_seen_by(players_seeing());
    if (IS_A(made, OBJECT_SCENERY)) {
        made->put_at_tile(high_byte(position.x), high_byte(position.y),
                          position.z >> 13, heading, 1);
        if (amount > 0)
            ((PlacedObject *)made)->take_hit(&position, 0, amount, kinds);
    } else if ((made->class_bits() & 0x40401) == 0x40401) {
        ((Debris *)made)->send_off(&position, (Angles *)angles);
    } else {
        made->place_at(&position, angles, 1);
    }
    release(made);
    return made;
}

// --- a record's kind -------------------------------------------------------

// What sort_out_vehicle says of a unit, of what a production record makes: the kind,
// whether it has a weapon, and whether it flies
extern "C" unsigned kind_of_record(const ProductionRecord *record, int *weapon, int *flies)
{
    const ParameterValue *values = g_parameters.values_by_id(record->product);
    *weapon = 0;
    *flies = 0;
    unsigned kind = values->word;
    if (kind != OBJECT_VEHICLE)
        return kind;
    *flies = g_parameters.groups.elements[record->product >> 16].record_kind(record->product) == 3;
    for (int i = 0; i < 4; i++) {
        int id = record->places[i].equipment;
        if (id == -1)
            continue;
        const ParameterValue *item = g_parameters.values_by_id(id);
        if (item->word == OBJECT_WEAPON && item[0x1a].word != 2 && item[0x1a].word != 9)
            *weapon = 1;
        else if (item->word == OBJECT_WORKING_MOUNT)
            return OBJECT_CARRIER;
        else if (item->word == OBJECT_REPAIR_PART)
            return OBJECT_REPAIR_VEHICLE;
        else if (item->word == OBJECT_TRANSPORTER_MOUNT)
            return OBJECT_TRANSPORTER;
        id = record->places[i].entry_in_equipment;
        if (id == -1)
            continue;
        item = g_parameters.values_by_id(id);
        if (item->word == OBJECT_WEAPON)
            *weapon = 1;
        else if (item->word == OBJECT_WORKING_MOUNT)
            return OBJECT_CARRIER;
        else if (item->word == OBJECT_REPAIR_PART)
            return OBJECT_REPAIR_VEHICLE;
        else if (item->word == OBJECT_TRANSPORTER_MOUNT)
            return OBJECT_TRANSPORTER;
    }
    return OBJECT_VEHICLE;
}

// --- the scripts' files ----------------------------------------------------

// What the index has for a file: its value and its id, 0 and the null one
// without it, and the title it goes by
static inline int value_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return 0;
    }
    int value = entry.value;
    entry.destruct();
    return value;
}

static inline const GUID *id_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return &g_null_id;
    }
    const GUID *id = entry.archive_id ? &entry.archive_id->id : &g_null_id;
    entry.destruct();
    return id;
}

static inline const char *title_of(const char *name)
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

static inline void add_id(IdArray *ids, const GUID *from)
{
    int index = ids->count;
    GUID id = *from;
    ids->set_size(index + 1, -1, 1);
    ids->elements[index] = id;
}

// The scripts there are: their ids, titles and the sorts of units they're for
extern "C" void list_scripts(IdArray *ids, WideTextArray *titles,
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
        resource_name(&pattern, 0x1802, g_empty_text, g_script_name_pattern)->buffer->text, &file);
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
            ((SavedIntArray *)sorts)->set_size(index + 1, -1, 1);
            sorts->elements[index] = sort;
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    title.release();
    file.release();
}

// Their ids alone
extern "C" void list_script_ids(IdArray *ids)
{
    ByteText file;
    file.init();
    if (ids->count > 0)
        ids->count = 0;
    ByteText pattern;
    int search = g_index.find_first(
        resource_name(&pattern, 0x1802, g_empty_text, g_script_name_pattern)->buffer->text, &file);
    pattern.release();
    if (search >= 0) {
        do {
            add_id(ids, id_of(file.buffer->text));
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    file.release();
}

extern "C" unsigned sort_out_vehicle(MapObject *object, int *weapon, int *b);
extern "C" int is_of_sort(unsigned kind, int sort, int weapon, int b);

extern "C" int is_script_for_unit(CActive *unit, GUID id)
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
    unsigned kind = sort_out_vehicle(unit, &weapon, &b);
    return is_of_sort(kind, sort, weapon, b);
}

// --- the console's ---------------------------------------------------------

extern "C" CountedObject *make_from_record(const ProductionRecord *record,
                                           PlayerPart *part);
extern "C" const char g_object_with_angle_format[];  // two numbers, a third, and up to five names,
extern "C" const char g_object_format[];    // or without the third

// Whether a building's entry has something of its own in one of its places
static inline int place_taken(int entry, int place)
{
    const ParameterValue *values = g_parameters.values_by_id(entry);
    if (!MAKES_A(values, OBJECT_BUILDING))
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
static inline int on_ground()
{
    View *view = current_view();
    return view && g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
}

// A unit or a building made and put at a tile: x, y, its angle, its entry's
// name and those of what's in its places ("@" before what's on that)
extern "C" int make_object_command(const char *text)
{
    int angle = 0;
    ProductionRecord record;
    record.construct();
    char names[5][256];
    int i;
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    int x, y;
    if (sscanf(text, g_object_with_angle_format, &x, &y, &angle, names[0], names[1], names[2], names[3],
               names[4]) < 4
        && sscanf(text, g_object_format, &x, &y, names[0], names[1], names[2], names[3],
                  names[4]) < 3
        || !names[0][0] || (record.product = g_parameters.find_entry(names[0])) == -1) {
        record.destruct_called();
        return 0;
    }
    int owned = g_parameters.groups.elements[record.product >> 16].side;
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
            record.places[i].entry_in_equipment = id;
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
    made->put_at_tile(x, y, !on_ground(), angle, 1);
    release(made);
    record.destruct_called();
    return 1;
}

// --- a unit's scripts ------------------------------------------------------

extern "C" NumberArray g_script_sorts;      // the sorts of the scripts there are
extern "C" BYTE g_script_sorts_statics;
extern "C" void destruct_script_sorts();

extern "C" void vehicle_script_id(unsigned kind, int weapon, int b, GUID *id, int first);

// The scripts a kind of unit can have, the one it's given first ahead of the
// others
extern "C" void sort_scripts(unsigned kind, int weapon, int flies, IdArray *ids,
                             WideTextArray *titles)
{
    WideText title;
    title.init();
    if (!(g_script_sorts_statics & 1)) {
        g_script_sorts_statics |= 1;
        construct_array(&g_script_sorts);
        atexit(destruct_script_sorts);
    }
    if (g_script_sorts.count > 0)
        g_script_sorts.count = 0;
    list_scripts(ids, titles, &g_script_sorts);
    int count = ids->count;
    for (int i = 0; i < count; ) {
        if (is_of_sort(kind, g_script_sorts.elements[i], weapon, flies)) {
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
        after = g_script_sorts.count - i - 1;
        if (after)
            memcpy(&g_script_sorts.elements[i], &g_script_sorts.elements[i + 1], after * sizeof(int));
        g_script_sorts.count--;
        count--;
    }

    GUID first;
    vehicle_script_id(kind, weapon, flies, &first, 1);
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
            ids->set_size(1, -1, 1);
        else {
            ids->set_size(size + 1, -1, 1);
            move_bytes(&ids->elements[1], &ids->elements[0], size * sizeof(GUID));
            memset(&ids->elements[0], 0, sizeof(GUID));
        }
        ids->elements[0] = first;
        size = titles->count;
        if (size <= 0)
            titles->set_size(1, -1, 1);
        else {
            titles->set_size(size + 1, -1, 1);
            destruct_strings(&titles->elements[size], 1);
            move_bytes(&titles->elements[1], &titles->elements[0], size * sizeof *titles->elements);
            construct_strings(&titles->elements[0], 1);
        }
        titles->elements[0].ref(&title);
        break;
    }
    if (g_script_sorts.count > 0)
        g_script_sorts.count = 0;
    title.release();
}

// --- an object made --------------------------------------------------------

// Of an entry, for a player's part of a level (0 for nobody's), or 0
static inline MapObject *make_of(unsigned id, PlayerPart *part)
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
        FUN_004048d0((CountedObject **)&kept);
        return 0;
    }
    made->set_up(-1);
    made->after_set_up();
    kept->references++;
    made = kept;
    FUN_004048d0((CountedObject **)&kept);
    return made;
}

#define FAILED                                                                  \
    {                                                                           \
        release(second);                                                        \
        release(item);                                                          \
        release(made);                                                          \
        return 0;                                                               \
    }

static inline int is_first(PlayerPart *part)
{
    return part ? part->player->control == 1 : 1;
}

// What a production record makes, for a player's part of a level: with what's
// in its places, its script and its name. 0 if any of it can't be.
extern "C" CountedObject *make_from_record(const ProductionRecord *record,
                                           PlayerPart *part)
{
    MapObject *item = 0;
    MapObject *second = 0;
    int weapon, b;
    unsigned kind = kind_of_record(record, &weapon, &b);
    int entry = record->product;
    CActive *made = (CActive *)make_by_kind(kind);
    if (!made)
        return 0;
    if (!made->make_from_entry(entry) || part && !made->set_player_part(part)) {
        release(made);
        return 0;
    }
    made->set_up(-1);
    made->set_record_id(record->record_id);
    if (record->shield != -1)
        made->fit_shield(record->shield);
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
        if (!made->put_child(item, i, 0))
            FAILED
        item->set_up(-1);
        id = record->places[i].entry_in_equipment;
        if (id == -1)
            continue;
        next = (MapObject *)make_by_kind(g_parameters.values_by_id(id)->word);
        if (!next || !next->make_from_entry(id)) {
            release(next);
            FAILED
        }
        release(second);
        second = next;
        if (!made->put_child(second, i, 1))
            FAILED
        second->set_up(-1);
    }
    if ((made->class_bits() & 0x400101) == 0x400101) {
        GUID id;
        LoadedScript *script;
        if (!memcmp(&record->script_id, &g_no_guid, sizeof(GUID))) {
            vehicle_script_id(kind, weapon, b, &id, is_first(part));
            script = load_script_by_id(id);
        } else {
            script = load_script_by_id(record->script_id);
            if (!script) {
                vehicle_script_id(kind, weapon, b, &id, is_first(part));
                script = load_script_by_id(id);
            }
        }
        if (!script)
            FAILED
        made->set_script(script);
        if (record->record_name.buffer->length)
            ((ScriptedUnit *)made)->unit_name.ref(&record->record_name);
        else if (record->record_id == -1) {
            WideText name;
            ((ScriptedUnit *)made)->unit_name.ref(name_of_record(&name, record));
            name.release();
        }
        script->release_reference();
    }
    made->after_set_up();
    made->references++;
    release(second);
    release(item);
    release(made);
    return made;
}

// --- and of the console's text ---------------------------------------------

// What's in a record's places, from their names, up to the first that can't be
static inline void read_places(ProductionRecord &record, char names[5][256], int &i)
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
            record.places[i - 1].entry_in_equipment = id;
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
static inline void keep_within(T &value, int least, int most)
{
    if (value < least)
        value = least;
    else if (value > most)
        value = most;
}

// A level's index among those open, or -1
static inline int level_index(Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// What an object has left of its strength: in percent, and what it has destroyed
static inline void set_strength(CActive *object, int strength, int destroyed,
                                int electronics)
{
    if (IS_A(object, OBJECT_ACTIVE)) {
        object->hit_points = object->hit_points * strength / 100;
        object->destroyed_count = destroyed;
        object->electronics = (electronics << 10) / 100;
        if (object->entry_values[0x48 / 4] < object->electronics)
            object->disable();
    } else if (IS_A(object, OBJECT_SCENERY)) {
        object->hit_points = object->hit_points * strength / 100;
    }
}

static inline Scenery *make_bridge()
{
    Scenery *bridge = (Scenery *)allocate_cleared(sizeof(Scenery));
    return bridge ? bridge->construct() : 0;
}

#define MADE_NONE                                                               \
    {                                                                           \
        record.destruct_called();                                               \
        return 0;                                                               \
    }

// Of its tile, angle, player, strength, what it destroyed, its electronics,
// its shield and its names, or a bridge of its entry's id, on the current level
extern "C" CountedObject *make_object_from_text(const char *text)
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
        bridge->put_bridge_part(x, y, angle, height, kind);
        release(bridge);
        record.destruct_called();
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
    if (MAKES_A(values, OBJECT_BUILDING) && values[0x7c / 4].word == 0x19)
        id = entry_for_layer(id, !on_ground());
    record.product = id;
    if (MAKES_A(values, OBJECT_ACTIVE) && (int)values[0x68 / 4].word >= 0)
        record.shield = shield;
    read_places(record, names, kind);

    PlayerPart *part = 0;
    if (MAKES_A(values, OBJECT_ACTIVE)) {
        Player *player = g_players[number];
        if (!player)
            player = make_game_player(number, number, number % 3 + 1, 0x10, 0, 0, 0);
        if (player)
            part = player->part_in(level_index(g_current_level));
    }
    CActive *made = (CActive *)make_from_record(
        &record, MAKES_A(values, OBJECT_ACTIVE) ? part : 0);
    if (IS_A(made, OBJECT_BUILDING)) {
        Building *building = (Building *)made;
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x19) {
            // a way between two levels: its other end on the other one
            int layer = on_ground();
            Building *other = (Building *)make_of(
                entry_for_layer(building->entry_id, layer), building->player_part());
            building->link_to(other);
            other->link_to(building);
            other->put_at_tile(x, y, layer, angle, 1);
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
            building->set_energy_percent(100);
    }
    made->set_seen_by(0xffff);
    made->put_at_tile(x, y, !on_ground(), angle, 1);
    if (!(made->flags & 4)) {
        release(made);
        MADE_NONE
    }
    set_strength(made, strength, destroyed, electronics);
    release(made);
    record.destruct_called();
    return made;
}

// The building of a kind on a tile told to another
#define AT_TILE(x, y, layer, kind, use)                                         \
    {                                                                           \
        CountedObject *found = 0;                                               \
        first_object_on(x, y, layer, &found);                                   \
        if (found) {                                                            \
            Building *other = (Building *)found;                                \
            if (IS_A(other, OBJECT_BUILDING)                      \
                && other->entry_values[0x7c / 4] == kind) {                     \
                use;                                                            \
            }                                                                   \
        }                                                                       \
        release(found);                                                         \
    }

// Whether a tile is on the map there's room for, off its edge
static inline bool is_on_map(int x, int y)
{
    return x > 0 && x < 255 && y > 0 && y < 255;
}

// The same from what write_object_line writes: tiles counted from the level's corner,
// the layer with them, and the tiles of what it's linked to. The link of one
// that can't be made yet is given back, linked 0 then; without units and
// mines if that's asked.
extern "C" CountedObject *read_object_line(const char *text, int scenery, int *link_x,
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
    if (sscanf(text, "bridge %255s %d, %d, %d, %d, %d", names[0], &x, &y, &angle, &layer, &kind)
        == 6) {
        int id = g_parameters.find_entry(names[0]);
        if (id == -1)
            MADE_NONE
        const ParameterValue *values = g_parameters.values_by_id(id);
        x += g_current_level->edges.left;
        y += g_current_level->edges.top;
        if (!MAKES_A(values, OBJECT_SCENERY) || !(values[0x54 / 4].word & 0x100)
            || !is_on_map(x, y) || layer & ~0x1fff)     // (its height, here: above that are the layer's bits)
            MADE_NONE
        Scenery *bridge = make_bridge();
        bridge->make_from_entry(id);
        bridge->put_bridge_part(x, y, angle, layer, kind);
        release(bridge);
        record.destruct_called();
        return bridge;
    }
    int number, strength, destroyed, electronics, shield;
    if (sscanf(text, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d %255s # %255s %255s %255s %255s", &x,
               &y, &layer, &angle, &number, &strength, &destroyed, &electronics, &shield, &x1,
               &y1, &x2, &y2, names[0], names[1], names[2], names[3], names[4]) < 14) {
        x1 = -1, y1 = -1, x2 = -1, y2 = -1;
        if (sscanf(text, "%d, %d, %d, %d, %d, %d, %d, %d, %d %255s # %255s %255s %255s %255s", &x, &y, &layer,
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
    if (layer < 0 || !is_on_map(x, y) || x1 != -1 && !is_on_map(x1, y1)
        || x2 != -1 && !is_on_map(x2, y2))
        MADE_NONE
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
    if (scenery && (MAKES_A(values, OBJECT_ACTIVE)
        || MAKES_A(values, OBJECT_MINE)))
        MADE_NONE
    if (MAKES_A(values, OBJECT_ACTIVE) && (int)values[0x68 / 4].word >= 0)
        record.shield = shield;
    read_places(record, names, kind);

    PlayerPart *part = 0;
    if (MAKES_A(values, OBJECT_ACTIVE)) {
        if (!g_players[number])
            MADE_NONE
        part = g_players[number]->part_in(level_index(g_current_level));
        if (!part)
            MADE_NONE
    }
    CActive *made = (CActive *)make_from_record(
        &record, MAKES_A(values, OBJECT_ACTIVE) ? part : 0);
    if (!made)
        MADE_NONE
    Building *building = (Building *)made;
    if (IS_A(made, OBJECT_BUILDING)) {
        if (building->entry_values[0x7c / 4] == 0x19)
            AT_TILE(x, y, layer == 0, 0x19,
                    building->link_to(other); other->link_to(building))
        if (building->building_kind == BUILDING_ENERGY_BATTERY)
            building->set_energy_percent(100);
    }
    made->put_at_tile(x, y, layer, angle, 1);
    if (!(made->flags & 4)) {
        release(made);
        MADE_NONE
    }
    set_strength(made, strength, destroyed, electronics);
    if (IS_A(made, OBJECT_BUILDING)) {
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x1b) {
            if (x1 != -1 && y1 != -1)
                AT_TILE(x1, y1, 0, 0x1b, building->toggle_join(other))
            if (x2 != -1 && y2 != -1)
                AT_TILE(x2, y2, 0, 0x1b, building->toggle_join(other))
        } else if (x1 != -1 && y1 != -1
                   && (sort == 0x10 || sort == 0x16 || sort == 0x17 || sort == 0x14
                       || sort == 0x15)) {
            *link_x = x1;
            *link_y = y1;
            *linked = 0;
        }
    }
    release(made);
    record.destruct_called();
    return made;
}

// --- an object as text -----------------------------------------------------

extern "C" const char g_space_text[];       // what's between two names

static inline const char *name_of(int id)
{
    return g_parameters.entry_by_id(id)->name;
}

// Whether an object is there, and on the map
static inline int is_there(const MapObject *object)
{
    return object && object->flags & 2 && object->flags & 4;
}

// What read_object_line makes the same object of. Shots and what's of kind 0x80101
// have none, and aren't.
extern "C" int write_object_line(CActive *object, int x, int y, ByteText *out)
{
    if (IS_A(object, OBJECT_TIMED_EFFECT)
        || IS_A(object, OBJECT_STARTING_POINT)) {
        ByteText empty;
        empty.init();
        share(*out, empty);
        empty.release();
        return 0;
    }
    if (IS_A(object, OBJECT_SCENERY)
        && object->entry_values[0x54 / 4] & 0x100) {
        ((Scenery *)object)->write_as_text(out);
        return 1;
    }
    int number, destroyed;
    if (IS_A(object, OBJECT_ACTIVE)) {
        number = object->player_part() ? object->player_part()->player_number : 0;
        destroyed = object->player_part() ? (WORD)object->get_rank() : -1;
    } else {
        destroyed = 0;
        number = 0;
    }
    int shield = IS_A(object, OBJECT_ACTIVE) ? object->shield_entry
        : -1;
    int electronics = (WORD)object->max_electronics()
        ? object->GetElectronics() * 100 / (WORD)object->max_electronics()
        : 0;
    int strength = object->max_hp()
        ? object->GetHP() * 100 / object->max_hp()
        : 0;
    format_bytes(out, "%i, %i, %i, %i, %i, %i, %i, %i, %i", high_byte(object->position.x) - x,
                high_byte(object->position.y) - y, object->position.z >> 13,
                (object->heading + 0x20) & 0xc0, number, strength, destroyed,
                electronics, shield);
    if (IS_A(object, OBJECT_BUILDING)) {
        Building *building = (Building *)object;
        ByteText links;
        links.init();
        int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
        int sort = building->entry_values[0x7c / 4];
        if (sort == 0x1b) {
            MapObject *linked = building->joined_buildings[0];
            if (is_there(linked)) {
                x1 = high_byte(linked->position.x);
                y1 = high_byte(linked->position.y);
            }
            linked = building->joined_buildings[1];
            if (is_there(linked)) {
                x2 = high_byte(linked->position.x);
                y2 = high_byte(linked->position.y);
            }
        } else if (sort == 0x10) {
            MapObject *linked = building->get_linked_building();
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
    out->append(g_space_text);
    out->append(name_of(object->entry_id));
    if (IS_A(object, OBJECT_ACTIVE)) {
        int written = 0;
        for (int i = 0; i < 4; i++) {
            MapObject *item = object->child(i);
            if (!item)
                continue;
            if (IS_A(object, OBJECT_BUILDING)) {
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
                out->append(g_space_text);
            out->append(name_of(item->entry_id));
            if ((item->class_bits() & 2) == 2 && item->child(-1)) {
                out->append("@");
                out->append(name_of(item->child(-1)->entry_id));
            }
        }
    }
    return 1;
}

void Scenery::write_as_text(ByteText *out)
{
    format_bytes(out, "bridge %s %d, %d, %d, %d, %d", name_of(entry_id),
                high_byte(position.x), high_byte(position.y),
                heading, position.z, (char)way);
}
