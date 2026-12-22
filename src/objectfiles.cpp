// The objects on the map (Class_00730aec, src/unit.h) saved and loaded, what
// they leave behind, one made from the console's text, and the scripts'
// files that go with a unit.
#include <windows.h>
#include <stdio.h>
#include <string.h>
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

extern "C" void *__stdcall FUN_00460ff0(unsigned size);
extern "C" const GUID DAT_00730960;                 // the null one
extern "C" const char DAT_007455b4[];               // the pattern of the scripts' names

// --- entries by name -------------------------------------------------------

// An entry's id read as its name's length and name, -1 for none (0x476ea0's)
static __forceinline int read_entry(Class_0073d078 *stream)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(name, length)->good())
            FUN_0071e2bc(name);
        name[length] = 0;
        if (name) {
            int id = DAT_00767ac0.FUN_004ba660(name);
            FUN_0071e2bc(name);
            return id;
        }
    }
    return -1;
}

// An entry's name by its id: the group's first if there's no such entry
static __forceinline const char *entry_name(int id)
{
    if ((id >> 16) < DAT_00767ac0.field_4.field_8
        && (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c)
        return DAT_00767ac0.entry_by_id(id)->field_4;
    id &= 0xffff0000;
    if ((id >> 16) < DAT_00767ac0.field_4.field_8
        && (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c)
        return DAT_00767ac0.entry_by_id(id)->field_4;
    return 0;
}

static __forceinline void write_entry(Class_0073d078 *stream, int id)
{
    const char *name;
    if (id != -1 && (name = entry_name(id)) != 0) {
        int length = strlen(name);
        write_value(stream, length);
        if (length)
            stream->FUN_006f4990(name, length);
    } else
        write_value(stream, 0);
}

// The same into its place, before the name's given back
static __forceinline void read_entry(Class_0073d078 *stream, unsigned &to)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(name, length)->good())
            FUN_0071e2bc(name);
        name[length] = 0;
        if (name) {
            to = DAT_00767ac0.FUN_004ba660(name);
            FUN_0071e2bc(name);
            return;
        }
    }
    to = (unsigned)-1;
}

extern "C" void __stdcall FUN_00477030(Class_0073d078 *stream, Class_0072cd70 *ids)
{
    int count;
    read_value(stream, count);
    array_set_size(ids, count);
    for (int i = 0; i < count; i++)
        ids->field_4[i] = read_entry(stream);
}

extern "C" void __stdcall FUN_00477220(Class_0073d078 *stream, const Class_0072cd70 *ids)
{
    int count = ids->field_8;
    write_value(stream, count);
    for (int i = 0; i < count; i++)
        write_entry(stream, ids->field_4[i]);
}

// --- an object -------------------------------------------------------------

int Class_00730aec::FUN_00476a50(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc00(stream))
        return 0;
    read_entry(stream, field_c);
    field_10 = (DWORD *)DAT_00767ac0.values_by_id(field_c);
    if (!field_10)
        return 0;
    Class_0073ae94 *mesh = FUN_005ef7a0((const char *)field_10[1]);
    if (!mesh)
        return 0;
    if (field_14)
        field_14->FUN_005efa20();
    field_14 = mesh;
    if (field_10[7] != 0xffffffff) {
        Type_00675a30 *voice = FUN_00675a30(field_10[7]);
        if (!voice)
            return 0;
        if (field_18)
            field_18->FUN_00675910();
        field_18 = voice;
    }
    read_value(stream, field_1c);
    read_value(stream, field_20);
    if (FUN_00468ec0()) {
        Class_0073a940 *level = DAT_00767aac[FUN_00468ed0()];
        read_position(stream, field_24);
        if (level) {
            field_24.field_0 += (WORD)level->field_8.left << 8;
            field_24.field_2 += (WORD)level->field_8.top << 8;
        }
    } else {
        read_position(stream, field_24);
    }
    if (!((Type_006ff9e0 *)&field_2a)->FUN_006ff9e0(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef240((Class_0073d150 **)&field_30);
    for (int i = 0; i < 4; i++)
        read_value(stream, field_34[i]);
    read_value(stream, field_38);
    return 1;
}

int Class_00730aec::FUN_00476c70(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc40(stream))
        return 0;
    write_entry(stream, field_c);
    write_value(stream, field_1c);
    write_value(stream, field_20);
    if (FUN_00468ec0()) {               // alone, its places count from the level's own corner
        Type_004127b0 position(field_24);
        Class_0073a940 *level = DAT_00767aac[FUN_00468ed0()];
        if (level) {
            position.field_0 -= (WORD)level->field_8.left << 8;
            position.field_2 -= (WORD)level->field_8.top << 8;
        }
        write_position(stream, position);
    } else {
        write_position(stream, field_24);
    }
    if (!((Type_006ff9e0 *)&field_2a)->FUN_006ffa30(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0(field_30);
    for (int i = 0; i < 4; i++)
        write_value(stream, field_34[i]);
    write_value(stream, field_38);
    return 1;
}

// --- what it leaves --------------------------------------------------------

// The entry its value 11 names (the one after its last) made where it is:
// a mark on the ground or steps
void Class_00730aec::FUN_00477960()
{
    if (field_10[0x2c / 4] == 0xffffffff)
        return;
    Type_004127b0 position(0, 0, 0);
    Type_004127b0 point(0, 0, 0);
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    if (!field_30) {
        position.FUN_00413220(&field_24);
    } else {
        Type_004127b0 on(0, 0, 0);
        field_30->FUN_004775d0(&position);
        field_30->FUN_005e4480_s31(this, &on);
        position.FUN_00418d30(&on);
    }
    angles[0] = field_2a;
    for (Class_00730aec *whole = field_30; whole; whole = whole->field_30)
        angles[0] += whole->field_2a;
    field_14->FUN_005f0030(0x2d, field_2a, &point);
    if ((short)point.field_0 != -0x8000) {
        position.field_0 += point.field_0;
        position.field_2 += point.field_2;
    }
    if ((DAT_00767ac0.values_by_id(field_10[0x2c / 4])->word & 0x20401) == 0x20401) {
        Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        mark = mark ? mark->FUN_0045eaf0() : 0;
        mark->FUN_004768f0(field_10[0x2c / 4]);
        mark->FUN_0054b6f0(FUN_00477df0());
        mark->FUN_00477700(&position, angles, 1);
        mark->FUN_0045ebd0();
        mark->give_up();
    } else {
        Class_00732c88 *steps = (Class_00732c88 *)FUN_00460ff0(sizeof(Class_00732c88));
        steps = steps ? steps->FUN_004b7cd0() : 0;
        Class_0073a940 *level = FUN_00477690() ? FUN_00477690()->FUN_004c82b0() : 0;
        DWORD *values = field_10;
        steps->FUN_004b7d30(values[0x2c / 4], level, &position, (Type_006ff9e0 *)angles,
                            FUN_00477df0());
        release(steps);
    }
}

extern "C" Class_00730aec *__stdcall FUN_00475690(unsigned id);

// 0x475550's with a set: an object made of an entry, held, its part given and
// slots 7 and 8 called; 0 if any refuses
static __forceinline Class_00730aec *make_for(unsigned id, Class_00733b90 *part)
{
    Class_00730aec *object = 0;
    Class_00730aec *made = FUN_00475690(id);
    if (!made) {
        release(object);
        return 0;
    }
    Class_00730aec *old = object;
    object = made;
    release(old);
    if (part && !object->FUN_004776b0(part)) {
        release(object);
        return 0;
    }
    object->FUN_00547ac0(-1);
    object->FUN_004a7da0();
    ++object->field_8;
    release(object);
    return object;
}

// The entry its value 13 names (a wreck, what's left of a building) made in
// its place, with the damage it went by; not if bit 27 of +4 is set
int Class_00730aec::FUN_00477b80(int amount, int kinds)
{
    if (field_10[0x34 / 4] == 0xffffffff || field_4 & 0x8000000)
        return 0;
    Type_004127b0 position(0, 0, 0);
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    if (!field_30) {
        position.copy(field_24);
    } else {
        Type_004127b0 on(0, 0, 0);
        field_30->FUN_004775d0(&position);
        field_30->FUN_005e4480_s31(this, &on);
        position.FUN_00418d30(&on);
    }
    angles[0] = field_2a;
    for (Class_00730aec *whole = field_30; whole; whole = whole->field_30)
        angles[0] += whole->field_2a;
    DWORD *values = field_10;
    Class_00730aec *made = make_for(values[0x34 / 4], FUN_00477690());
    ((Class_007372b8 *)made)->FUN_0054b6f0(FUN_00477df0());
    if ((made->FUN_00404110() & 0x201) == 0x201) {
        made->FUN_0049bd80(high_byte(position.field_0), high_byte(position.field_2),
                           position.field_4 >> 13, field_2a, 1);
        if (amount > 0)
            ((Class_007372b8 *)made)->FUN_0054a1c0(&position, 0, amount, kinds);
    } else if ((made->FUN_00404110() & 0x40401) == 0x40401) {
        ((Class_00730438 *)made)->FUN_00462650(&position, (Type_006ff9e0 *)angles);
    } else {
        made->FUN_00477700(&position, angles, 1);
    }
    release(made);
    return (int)made;
}

// --- a record's kind -------------------------------------------------------

// What 0x475870 says of a unit, of what a production record makes: the kind,
// whether it has a weapon, and whether it flies
extern "C" unsigned __stdcall FUN_00475710(const Class_00732cc0 *record, int *weapon, int *b)
{
    const Type_00550230 *values = DAT_00767ac0.values_by_id(record->field_8);
    *weapon = 0;
    *b = 0;
    unsigned kind = values->word;
    if (kind != 0xc00101)
        return kind;
    *b = DAT_00767ac0.field_4.field_4[record->field_8 >> 16].FUN_0047b1b0(record->field_8) == 3;
    for (int i = 0; i < 4; i++) {
        int id = record->field_2c[i].field_0;
        if (id == -1)
            continue;
        const Type_00550230 *item = DAT_00767ac0.values_by_id(id);
        if (item->word == 0x102 && item[0x1a].word != 2 && item[0x1a].word != 9)
            *weapon = 1;
        else if (item->word == 0x402)
            return 0x10c00101;
        else if (item->word == 0x202)
            return 0x20c00101;
        else if (item->word == 0x2002)
            return 0x40c00101;
        id = record->field_2c[i].field_4;
        if (id == -1)
            continue;
        item = DAT_00767ac0.values_by_id(id);
        if (item->word == 0x102)
            *weapon = 1;
        else if (item->word == 0x402)
            return 0x10c00101;
        else if (item->word == 0x202)
            return 0x20c00101;
        else if (item->word == 0x2002)
            return 0x40c00101;
    }
    return 0xc00101;
}

// --- the scripts' files ----------------------------------------------------

// What the index has for a file: its value and its id, 0 and the null one
// without it, and the title it goes by
static __forceinline int value_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return 0;
    }
    int value = entry.field_10;
    entry.FUN_00408670();
    return value;
}

static __forceinline const GUID *id_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return &DAT_00730960;
    }
    const GUID *id = entry.field_14 ? &entry.field_14->field_8 : &DAT_00730960;
    entry.FUN_00408670();
    return id;
}

static __forceinline const char *title_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    entry.FUN_00408670();
    return title;
}

static __forceinline void add_id(Class_007309d0 *ids, const GUID *from)
{
    int index = ids->field_8;
    GUID id = *from;
    ids->FUN_004741c0(index + 1, -1, 1);
    ids->field_4[index] = id;
}

// The scripts there are: their ids, titles and the sorts of units they're for
extern "C" void __stdcall FUN_00475ac0(Class_007309d0 *ids, LSClass_00751158 *titles,
                                       Class_0072b6a0 *sorts)
{
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 title;
    title.init();
    if (ids->field_8 > 0)
        ids->field_8 = 0;
    if (titles->field_8 > 0) {
        FUN_006ffd10(titles->field_4, titles->field_8);
        titles->field_8 = 0;
    }
    if (sorts->field_8 > 0)
        sorts->field_8 = 0;
    Type_006fe590 pattern;
    int search = DAT_00759f58.FUN_006fcd00(
        FUN_00462c40(&pattern, 0x1802, DAT_00759e7c, DAT_007455b4)->field_0->field_c, &file);
    pattern.release();
    if (search >= 0) {
        do {
            const char *known = title_of(file.field_0->field_c);
            if (known) {
                look_up_text(&title, known);
            } else {
                LSType_00715ff0 wide;
                file.LS_00717dd0(&wide);
                title.ref(&wide);
                wide.release();
            }
            int sort = value_of(file.field_0->field_c);
            add_id(ids, id_of(file.field_0->field_c));
            int index = titles->field_8;
            titles->FUN_004095a0(index + 1, -1, 1);
            titles->field_4[index].ref(&title);
            index = sorts->field_8;
            ((Class_00732674 *)sorts)->FUN_00496090(index + 1, -1, 1);
            sorts->field_4[index] = sort;
        } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
        DAT_00759f58.FUN_006fd2d0(search);
    }
    title.release();
    file.release();
}

// Their ids alone
extern "C" void __stdcall FUN_00475e30(Class_007309d0 *ids)
{
    Type_006fe590 file;
    file.init();
    if (ids->field_8 > 0)
        ids->field_8 = 0;
    Type_006fe590 pattern;
    int search = DAT_00759f58.FUN_006fcd00(
        FUN_00462c40(&pattern, 0x1802, DAT_00759e7c, DAT_007455b4)->field_0->field_c, &file);
    pattern.release();
    if (search >= 0) {
        do {
            add_id(ids, id_of(file.field_0->field_c));
        } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
        DAT_00759f58.FUN_006fd2d0(search);
    }
    file.release();
}

extern "C" unsigned __stdcall FUN_00475870(Class_00730aec *object, int *weapon, int *b);
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b);

extern "C" int __stdcall FUN_00476460(Class_0072b6fc *unit, GUID id)
{
    Type_006fe590 name;
    __int64 found = DAT_00759f58.FUN_006f77c0(
        DAT_00759f58.FUN_006f7a70(&name, &id)->field_0->field_c);
    name.release();
    if (!found)
        return 0;
    int sort = value_of(DAT_00759f58.FUN_006f7a70(&name, &id)->field_0->field_c);
    name.release();
    if (!unit)
        return 0;
    int weapon, b;
    unsigned kind = FUN_00475870(unit, &weapon, &b);
    return LS_004780f0(kind, sort, weapon, b);
}

// --- the console's ---------------------------------------------------------

extern "C" Class_0073d150 *__stdcall FUN_00474d90(const Class_00732cc0 *record,
                                                  Class_00733b90 *part);
extern "C" const char DAT_00740ba0[];       // two numbers, a third, and up to five names,
extern "C" const char DAT_007455b8[];       // or without the third

// Whether a building's entry has something of its own in one of its places
static __forceinline int place_taken(int entry, int place)
{
    const Type_00550230 *values = DAT_00767ac0.values_by_id(entry);
    if ((values->word & 0x10101) != 0x10101)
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
    Class_0073c828 *view = current_view();
    return view && DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
}

// A unit or a building made and put at a tile: x, y, its angle, its entry's
// name and those of what's in its places ("@" before what's on that)
extern "C" int __stdcall FUN_00478740(const char *text)
{
    int angle = 0;
    Class_00732cc0 record;
    record.FUN_004b9140();
    char names[5][256];
    int i;
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    int x, y;
    if (sscanf(text, DAT_00740ba0, &x, &y, &angle, names[0], names[1], names[2], names[3],
               names[4]) < 4
        && sscanf(text, DAT_007455b8, &x, &y, names[0], names[1], names[2], names[3],
                  names[4]) < 3
        || !names[0][0] || (record.field_8 = DAT_00767ac0.FUN_004ba660(names[0])) == -1) {
        record.FUN_004b9460();
        return 0;
    }
    int owned = DAT_00767ac0.field_4.field_4[record.field_8 >> 16].field_4;
    record.field_18 = DAT_00767ac0.values_by_id(record.field_8)[0x68 / 4].word;
    for (i = 0; i < 4; i++) {
        char *name = names[i + 1];
        if (!*name)
            continue;
        char *second = strchr(name, '@');
        if (second) {
            *second = 0;
            int id = DAT_00767ac0.FUN_004ba660(name);
            if (id == -1 || place_taken(record.field_8, i))
                break;
            record.field_2c[i].field_0 = id;
            id = DAT_00767ac0.FUN_004ba660(second + 1);
            if (id == -1)
                break;
            record.field_2c[i].field_4 = id;
        } else {
            int id = DAT_00767ac0.FUN_004ba660(name);
            if (id == -1)
                break;
            if (!place_taken(record.field_8, i))
                record.field_2c[i].field_0 = id;
        }
    }
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    Class_00730aec *made = (Class_00730aec *)FUN_00474d90(&record, owned ? part : 0);
    ((Class_007372b8 *)made)->FUN_0054b6f0(0xffff);
    made->FUN_0049bd80(x, y, !on_ground(), angle, 1);
    release(made);
    record.FUN_004b9460();
    return 1;
}
