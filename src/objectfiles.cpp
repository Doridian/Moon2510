// The objects on the map (Class_00730aec, src/unit.h) saved and loaded, what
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

extern "C" void *__stdcall FUN_00460ff0(unsigned size);
extern "C" const GUID DAT_00730960;                 // the null one
extern "C" const GUID DAT_0073ded8;                 // and another copy of it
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
    Class_0073ae94 *mesh = FUN_005ef7a0(WORD_ADDRESS(const char *, field_10[1]));
    if (!mesh)
        return 0;
    if (field_14)
        field_14->FUN_005efa20();
    field_14 = mesh;
    if (field_10[7] != 0xffffffff) {
        Class_0073cc3c *voice = FUN_00675a30(field_10[7]);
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
Class_00730aec *Class_00730aec::FUN_00477b80(int amount, int kinds)
{
    if (field_10[0x34 / 4] == 0xffffffff || field_4 & 0x8000000)
        return 0;
    Type_004127b0 position(0, 0, 0);
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    if (!field_30) {
        position.copy(field_24);
    } else {
        Type_004127b0 on;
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
    return made;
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

// --- a unit's scripts ------------------------------------------------------

extern "C" Class_0072b6a0 DAT_0076bf78;     // the sorts of the scripts there are
extern "C" BYTE DAT_0076bf8c;
extern "C" void __cdecl FUN_00476420();

extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first);

// The scripts a kind of unit can have, the one it's given first ahead of the
// others
extern "C" void __stdcall FUN_00475ff0(unsigned kind, int weapon, int b, Class_007309d0 *ids,
                                       LSClass_00751158 *titles)
{
    LSType_00715ff0 title;
    title.init();
    if (!(DAT_0076bf8c & 1)) {
        DAT_0076bf8c |= 1;
        construct_array(&DAT_0076bf78);
        atexit(FUN_00476420);
    }
    if (DAT_0076bf78.field_8 > 0)
        DAT_0076bf78.field_8 = 0;
    FUN_00475ac0(ids, titles, &DAT_0076bf78);
    int count = ids->field_8;
    for (int i = 0; i < count; ) {
        if (LS_004780f0(kind, DAT_0076bf78.field_4[i], weapon, b)) {
            i++;
            continue;
        }
        int after = ids->field_8 - i - 1;
        if (after)
            memcpy(&ids->field_4[i], &ids->field_4[i + 1], after * sizeof(GUID));
        ids->field_8--;
        after = titles->field_8 - i - 1;
        FUN_006ffd10(&titles->field_4[i], 1);
        if (after)
            memcpy(&titles->field_4[i], &titles->field_4[i + 1], after * sizeof *titles->field_4);
        titles->field_8--;
        after = DAT_0076bf78.field_8 - i - 1;
        if (after)
            memcpy(&DAT_0076bf78.field_4[i], &DAT_0076bf78.field_4[i + 1], after * sizeof(int));
        DAT_0076bf78.field_8--;
        count--;
    }

    GUID first;
    FUN_00475970(kind, weapon, b, &first, 1);
    for (int j = 0; j < ids->field_8; j++) {
        if (memcmp(&ids->field_4[j], &first, sizeof(GUID)))
            continue;
        title.ref(&titles->field_4[j]);
        int after = ids->field_8 - j - 1;
        if (after)
            memcpy(&ids->field_4[j], &ids->field_4[j + 1], after * sizeof(GUID));
        ids->field_8--;
        after = titles->field_8 - j - 1;
        FUN_006ffd10(&titles->field_4[j], 1);
        if (after)
            memcpy(&titles->field_4[j], &titles->field_4[j + 1], after * sizeof *titles->field_4);
        titles->field_8--;

        int size = ids->field_8;
        if (size <= 0)
            ids->FUN_004741c0(1, -1, 1);
        else {
            ids->FUN_004741c0(size + 1, -1, 1);
            FUN_0071eb10(&ids->field_4[1], &ids->field_4[0], size * sizeof(GUID));
            memset(&ids->field_4[0], 0, sizeof(GUID));
        }
        ids->field_4[0] = first;
        size = titles->field_8;
        if (size <= 0)
            titles->FUN_004095a0(1, -1, 1);
        else {
            titles->FUN_004095a0(size + 1, -1, 1);
            FUN_006ffd10(&titles->field_4[size], 1);
            FUN_0071eb10(&titles->field_4[1], &titles->field_4[0], size * sizeof(int));
            FUN_006ffcf0(&titles->field_4[0], 1);
        }
        titles->field_4[0].ref(&title);
        break;
    }
    if (DAT_0076bf78.field_8 > 0)
        DAT_0076bf78.field_8 = 0;
    title.release();
}

// --- an object made --------------------------------------------------------

// Of an entry, for a player's part of a level (0 for nobody's), or 0
static __forceinline Class_00730aec *make_of(unsigned id, Class_00733b90 *part)
{
    Class_00730aec *kept = 0;
    Class_00730aec *made
        = (Class_00730aec *)FUN_006fff30(DAT_00767ac0.values_by_id(id)->word);
    if (!made || !made->FUN_004768f0(id)) {
        release(made);
        release(kept);
        return 0;
    }
    release(kept);
    kept = made;
    if (part && !made->FUN_004776b0(part)) {
        FUN_00497010((Class_0073d150 **)&kept);
        return 0;
    }
    made->FUN_00547ac0(-1);
    made->FUN_004a7da0();
    kept->field_8++;
    made = kept;
    FUN_00497010((Class_0073d150 **)&kept);
    return made;
}

#define FAILED                                                                  \
    {                                                                           \
        release(second);                                                        \
        release(item);                                                          \
        release(made);                                                          \
        return 0;                                                               \
    }

static __forceinline int is_first(Class_00733b90 *part)
{
    return part ? part->field_8->field_4c == 1 : 1;
}

// What a production record makes, for a player's part of a level: with what's
// in its places, its script and its name. 0 if any of it can't be.
extern "C" Class_0073d150 *__stdcall FUN_00474d90(const Class_00732cc0 *record,
                                                  Class_00733b90 *part)
{
    Class_00730aec *item = 0;
    Class_00730aec *second = 0;
    int weapon, b;
    unsigned kind = FUN_00475710(record, &weapon, &b);
    int entry = record->field_8;
    Class_0072b6fc *made = (Class_0072b6fc *)FUN_006fff30(kind);
    if (!made)
        return 0;
    if (!made->FUN_004768f0(entry) || part && !made->FUN_004776b0(part)) {
        release(made);
        return 0;
    }
    made->FUN_00547ac0(-1);
    made->FUN_00547ac0_s11(record->field_4);
    if (record->field_18 != -1)
        made->FUN_00547ac0_s10(record->field_18);
    for (int i = 0; i < 4; i++) {
        int id = record->field_2c[i].field_0;
        if (id == -1)
            continue;
        Class_00730aec *next
            = (Class_00730aec *)FUN_006fff30(DAT_00767ac0.values_by_id(id)->word);
        if (!next || !next->FUN_004768f0(id)) {
            release(next);
            FAILED
        }
        release(item);
        item = next;
        if (!made->FUN_00667c90(item, i, 0))
            FAILED
        item->FUN_00547ac0(-1);
        id = record->field_2c[i].field_4;
        if (id == -1)
            continue;
        next = (Class_00730aec *)FUN_006fff30(DAT_00767ac0.values_by_id(id)->word);
        if (!next || !next->FUN_004768f0(id)) {
            release(next);
            FAILED
        }
        release(second);
        second = next;
        if (!made->FUN_00667c90(second, i, 1))
            FAILED
        second->FUN_00547ac0(-1);
    }
    if ((made->FUN_00404110() & 0x400101) == 0x400101) {
        GUID id;
        Class_0073ceec *script;
        if (!memcmp(&record->field_1c, &DAT_0073ded8, sizeof(GUID))) {
            FUN_00475970(kind, weapon, b, &id, is_first(part));
            script = FUN_006cf5b0(id);
        } else {
            script = FUN_006cf5b0(record->field_1c);
            if (!script) {
                FUN_00475970(kind, weapon, b, &id, is_first(part));
                script = FUN_006cf5b0(id);
            }
        }
        if (!script)
            FAILED
        made->FUN_00547ac0_s9(script);
        if (record->field_4c.field_0->field_8)
            ((Class_0073619c *)made)->field_118.ref(&record->field_4c);
        else if (record->field_4 == -1) {
            LSType_00715ff0 name;
            ((Class_0073619c *)made)->field_118.ref(FUN_0052b650(&name, record));
            name.release();
        }
        script->FUN_006cef40();
    }
    made->FUN_004a7da0();
    made->field_8++;
    release(second);
    release(item);
    release(made);
    return made;
}

// --- and of the console's text ---------------------------------------------

// What's in a record's places, from their names, up to the first that can't be
static __forceinline void read_places(Class_00732cc0 &record, char names[5][256], int &i)
{
    for (i = 1; i < 5; i++) {
        char *name = names[i];
        if (!*name)
            continue;
        char *second = strchr(name, '@');
        if (second) {
            *second = 0;
            int id = DAT_00767ac0.FUN_004ba660(name);
            if (id == -1 || place_taken(record.field_8, i - 1))
                break;
            record.field_2c[i - 1].field_0 = id;
            id = DAT_00767ac0.FUN_004ba660(second + 1);
            if (id == -1)
                break;
            record.field_2c[i - 1].field_4 = id;
        } else {
            int id = DAT_00767ac0.FUN_004ba660(name);
            if (id == -1)
                break;
            if (!place_taken(record.field_8, i - 1))
                record.field_2c[i - 1].field_0 = id;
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
static __forceinline int level_index(Class_0073a940 *level)
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == level)
            return i;
    return -1;
}

// What an object has left of its strength: in percent, and what it has destroyed
static __forceinline void set_strength(Class_0072b6fc *object, int strength, int destroyed,
                                       int electronics)
{
    if ((object->FUN_00404110() & 0x101) == 0x101) {
        object->field_3c = object->field_3c * strength / 100;
        object->field_b8 = destroyed;
        object->field_9a = (electronics << 10) / 100;
        if (object->field_10[0x48 / 4] < object->field_9a)
            object->FUN_00411e50();
    } else if ((object->FUN_00404110() & 0x201) == 0x201) {
        object->field_3c = object->field_3c * strength / 100;
    }
}

static __forceinline Class_00733060 *make_bridge()
{
    Class_00733060 *bridge = (Class_00733060 *)FUN_006f32e0(sizeof(Class_00733060));
    return bridge ? bridge->FUN_004bdae0() : 0;
}

#define MADE_NONE                                                               \
    {                                                                           \
        record.FUN_004b9460();                                                  \
        return 0;                                                               \
    }

// Of its tile, angle, player, strength, what it destroyed, its electronics,
// its shield and its names, or a bridge of its entry's id, on the current level
extern "C" Class_0073d150 *__stdcall FUN_00478ae0(const char *text)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    char names[5][256];
    int kind;
    for (kind = 0; kind < 5; kind++)
        names[kind][0] = 0;
    int id, x, y, angle, height;
    if (sscanf(text, "bridge %d, %d, %d, %d, %d, %d", &id, &x, &y, &angle, &height, &kind) == 6) {
        Class_00733060 *bridge = make_bridge();
        bridge->FUN_004768f0(id);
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
    if (!names[0][0] || (id = DAT_00767ac0.FUN_004ba660(names[0])) == -1 || number < 0
        || number > 15)
        MADE_NONE
    const Type_00550230 *values = DAT_00767ac0.values_by_id(id);
    if ((values->word & 0x10101) == 0x10101 && values[0x7c / 4].word == 0x19)
        id = FUN_0042ff60(id, !on_ground());
    record.field_8 = id;
    if ((values->word & 0x101) == 0x101 && (int)values[0x68 / 4].word >= 0)
        record.field_18 = shield;
    read_places(record, names, kind);

    Class_00733b90 *part = 0;
    if ((values->word & 0x101) == 0x101) {
        Class_00730a1c *player = DAT_00767a6c[number];
        if (!player)
            player = FUN_00469510(number, number, number % 3 + 1, 0x10, 0, 0, 0);
        if (player)
            part = player->FUN_0046ded0(level_index(DAT_00767abc));
    }
    Class_0072b6fc *made = (Class_0072b6fc *)FUN_00474d90(
        &record, (values->word & 0x101) == 0x101 ? part : 0);
    if ((made->FUN_00404110() & 0x10101) == 0x10101) {
        Class_0072c744 *building = (Class_0072c744 *)made;
        int sort = building->field_10[0x7c / 4];
        if (sort == 0x19) {
            // a way between two levels: its other end on the other one
            int layer = on_ground();
            Class_0072c744 *other = (Class_0072c744 *)make_of(
                FUN_0042ff60(building->field_c, layer), building->FUN_00477690());
            building->FUN_0042ff80(other);
            other->FUN_0042ff80(building);
            other->FUN_0049bd80(x, y, layer, angle, 1);
            release(other);
        } else if (sort == 0x16 || sort == 0x17 || sort == 0x14 || sort == 0x15) {
            Class_0072c744 *carrier = FUN_00429ca0(building, x, y, !on_ground());
            if (carrier) {
                Class_0072c744 *old = building->field_154;
                building->field_154 = carrier;
                carrier->field_8++;
                release(old);
            }
        }
        if (building->field_fc == 4)
            building->FUN_00420420(100);
    }
    made->FUN_0054b6f0(0xffff);
    made->FUN_0049bd80(x, y, !on_ground(), angle, 1);
    if (!(made->field_4 & 4)) {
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
        Class_0073d150 *found = 0;                                              \
        FUN_00549010(x, y, layer, &found);                                      \
        if (found) {                                                            \
            Class_0072c744 *other = (Class_0072c744 *)found;                    \
            if ((other->FUN_00404110() & 0x10101) == 0x10101                    \
                && other->field_10[0x7c / 4] == kind) {                         \
                use;                                                            \
            }                                                                   \
        }                                                                       \
        release(found);                                                         \
    }

// The same from what 0x479d50 writes: tiles counted from the level's corner,
// the layer with them, and the tiles of what it's linked to. The link of one
// that can't be made yet is given back, linked 0 then; without units and
// what's of kind 0x801 if that's asked.
extern "C" Class_0073d150 *__stdcall FUN_00479420(const char *text, int scenery, int *link_x,
                                                  int *link_y, int *linked)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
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
        int id = DAT_00767ac0.FUN_004ba660(names[0]);
        if (id == -1)
            MADE_NONE
        x += DAT_00767abc->field_8.left;
        y += DAT_00767abc->field_8.top;
        Class_00733060 *bridge = make_bridge();
        bridge->FUN_004768f0(id);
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
        x1 += DAT_00767abc->field_8.left;
        y1 += DAT_00767abc->field_8.top;
    }
    if (x2 != -1) {
        x2 += DAT_00767abc->field_8.left;
        y2 += DAT_00767abc->field_8.top;
    }
    x += DAT_00767abc->field_8.left;
    y += DAT_00767abc->field_8.top;
    if (layer > 1)
        layer = 1;
    keep_within(strength, 0, 100);
    keep_within(destroyed, 0, 1020);
    keep_within(electronics, 0, 100);
    keep_within(shield, -1, 2);
    int id;
    if (!names[0][0] || (id = DAT_00767ac0.FUN_004ba660(names[0])) == -1 || number < 0
        || number > 15)
        MADE_NONE
    record.field_8 = id;
    const Type_00550230 *values = DAT_00767ac0.values_by_id(id);
    if (scenery && ((values->word & 0x101) == 0x101 || (values->word & 0x801) == 0x801))
        MADE_NONE
    if ((values->word & 0x101) == 0x101 && (int)values[0x68 / 4].word >= 0)
        record.field_18 = shield;
    read_places(record, names, kind);

    Class_00733b90 *part = 0;
    if ((values->word & 0x101) == 0x101) {
        if (!DAT_00767a6c[number])
            MADE_NONE
        part = DAT_00767a6c[number]->FUN_0046ded0(level_index(DAT_00767abc));
        if (!part)
            MADE_NONE
    }
    Class_0072b6fc *made = (Class_0072b6fc *)FUN_00474d90(
        &record, (values->word & 0x101) == 0x101 ? part : 0);
    Class_0072c744 *building = (Class_0072c744 *)made;
    if ((made->FUN_00404110() & 0x10101) == 0x10101) {
        if (building->field_10[0x7c / 4] == 0x19)
            AT_TILE(x, y, layer == 0, 0x19,
                    building->FUN_0042ff80(other); other->FUN_0042ff80(building))
        if (building->field_fc == 4)
            building->FUN_00420420(100);
    }
    made->FUN_0049bd80(x, y, layer, angle, 1);
    if (!(made->field_4 & 4)) {
        release(made);
        MADE_NONE
    }
    set_strength(made, strength, destroyed, electronics);
    if ((made->FUN_00404110() & 0x10101) == 0x10101) {
        int sort = building->field_10[0x7c / 4];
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
    return DAT_00767ac0.entry_by_id(id)->field_4;
}

// Whether an object is there, and on the map
static __forceinline int is_there(const Class_00730aec *object)
{
    return object && object->field_4 & 2 && object->field_4 & 4;
}

// What 0x479420 makes the same object of. Shots and what's of kind 0x80101
// have none, and aren't.
extern "C" int __stdcall FUN_00479d50(Class_0072b6fc *object, int x, int y, Type_006fe590 *out)
{
    if ((object->FUN_00404110() & 0x401) == 0x401
        || (object->FUN_00404110() & 0x80101) == 0x80101) {
        Type_006fe590 empty;
        empty.init();
        share(*out, empty);
        empty.release();
        return 0;
    }
    if ((object->FUN_00404110() & 0x201) == 0x201 && object->field_10[0x54 / 4] & 0x100) {
        ((Class_00733060 *)object)->FUN_004c0eb0(out);
        return 1;
    }
    int number, destroyed;
    if ((object->FUN_00404110() & 0x101) == 0x101) {
        number = object->FUN_00477690() ? object->FUN_00477690()->field_1c : 0;
        destroyed = object->FUN_00477690() ? (WORD)object->FUN_005463b0_s52() : -1;
    } else {
        destroyed = 0;
        number = 0;
    }
    int shield = (object->FUN_00404110() & 0x101) == 0x101 ? object->field_a8 : -1;
    int electronics = (WORD)object->FUN_005463b0_s57()
        ? object->GetElectronics() * 100 / (WORD)object->FUN_005463b0_s57()
        : 0;
    int strength = object->FUN_005463b0_s49()
        ? object->GetHP() * 100 / object->FUN_005463b0_s49()
        : 0;
    FUN_00408c50(out, "%i, %i, %i, %i, %i, %i, %i, %i, %i", high_byte(object->field_24.field_0) - x,
                high_byte(object->field_24.field_2) - y, object->field_24.field_4 >> 13,
                (object->field_2a + 0x20) & 0xc0, number, strength, destroyed,
                electronics, shield);
    if ((object->FUN_00404110() & 0x10101) == 0x10101) {
        Class_0072c744 *building = (Class_0072c744 *)object;
        Type_006fe590 links;
        links.init();
        int x1 = -1, y1 = -1, x2 = -1, y2 = -1;
        int sort = building->field_10[0x7c / 4];
        if (sort == 0x1b) {
            Class_00730aec *linked = building->field_270[0];
            if (is_there(linked)) {
                x1 = high_byte(linked->field_24.field_0);
                y1 = high_byte(linked->field_24.field_2);
            }
            linked = building->field_270[1];
            if (is_there(linked)) {
                x2 = high_byte(linked->field_24.field_0);
                y2 = high_byte(linked->field_24.field_2);
            }
        } else if (sort == 0x10) {
            Class_00730aec *linked = building->FUN_00430d00();
            if (is_there(linked)) {
                x1 = high_byte(linked->field_24.field_0);
                y1 = high_byte(linked->field_24.field_2);
            }
        } else if (sort == 0x16 || sort == 0x17 || sort == 0x14 || sort == 0x15) {
            Class_00730aec *linked = building->field_154;
            if (is_there(linked)) {
                x1 = high_byte(linked->field_24.field_0);
                y1 = high_byte(linked->field_24.field_2);
            }
        }
        FUN_00408c50(&links, ", %i, %i, %i, %i", x1, y1, x2, y2);
        out->append(links.field_0->field_c);
        links.release();
    }
    out->append(DAT_00745534);
    out->append(name_of(object->field_c));
    if ((object->FUN_00404110() & 0x101) == 0x101) {
        int written = 0;
        for (int i = 0; i < 4; i++) {
            Class_00730aec *item = object->FUN_005463a0(i);
            if (!item)
                continue;
            if ((object->FUN_00404110() & 0x10101) == 0x10101) {
                // what its entry gives it isn't named
                const Type_00550230 *values = DAT_00767ac0.values_by_id(object->field_c);
                int id = item->field_c;
                if (values[0x23].word == id || values[0x25].word == id || values[0x27].word == id
                    || values[0x29].word == id)
                    continue;
            }
            if (written++ == 0)
                out->append(" # ");
            else
                out->append(DAT_00745534);
            out->append(name_of(item->field_c));
            if ((item->FUN_00404110() & 2) == 2 && item->FUN_005463a0(-1)) {
                out->append("@");
                out->append(name_of(item->FUN_005463a0(-1)->field_c));
            }
        }
    }
    return 1;
}

void Class_00733060::FUN_004c0eb0(Type_006fe590 *out)
{
    FUN_00408c50(out, "bridge %s %d, %d, %d, %d, %d", name_of(field_c),
                high_byte(field_24.field_0), high_byte(field_24.field_2),
                field_2a, field_24.field_4, (char)field_68);
}
