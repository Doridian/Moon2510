// What the menu's pages set up a game with (src/gamesetup.h): the parts a
// game without a network uses.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gamesetup.h"
#include "names.h"
#include "progress.h"
#include "stream.h"

extern "C" int DAT_00a3ea10;            // bits: 2 it's one of several machines, 20 another kind of
                                        // session, whose names are of bytes
extern "C" Type_006fe590 DAT_00789da8;  // the player's name, of bytes
extern "C" LSType_00715ff0 DAT_00789db4;    // and of UTF-16
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module
extern "C" const char DAT_00752024[];   // how an id is written
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);

// --- the records and their arrays ---------------------------------------------

static __forceinline void destruct_elements(Type_0064db90 *elements, int count)
{
    for (; count; count--, elements++)
        elements->~Type_0064db90();
}

static __forceinline void destruct_elements(Type_0064c990 *elements, int count)
{
    for (; count; count--, elements++)
        elements->~Type_0064c990();
}

static __forceinline void destruct_elements(Type_0064cee0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->~Type_0064cee0();
}

void Class_0073c714::FUN_0064d4c0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void Class_0073c704::FUN_0064d630(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void PlayersArray::FUN_0064c990(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void SessionsArray::FUN_0064cee0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void Type_0064d910::FUN_0064d910(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Class_0073c714 *Class_0073c714::FUN_0064c850(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

static __forceinline void destruct_transfers(Class_0073c704 *array)
{
    set_vftable(array, &Class_0073c704::vftable);
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_0073c704 *Class_0073c704::FUN_0064c890(unsigned flags)
{
    destruct_transfers(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_0064db90 *Type_0064db90::FUN_0064db90(unsigned flags)
{
    destruct_ids(&field_8);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_0064c990 *Type_0064c990::LS_0065caf0(const Type_0064c990 &other)
{
    field_0 = other.field_0;
    field_4.field_0 = 0;
    field_4.field_0 = other.field_4.field_0;
    field_4.field_0->field_0++;
    field_8 = other.field_8;
    field_10 = other.field_10;
    field_18 = other.field_18;
    field_20 = other.field_20;
    return this;
}

Type_0064c990 &Type_0064c990::LS_0065d8c0(const Type_0064c990 &other)
{
    field_0 = other.field_0;
    field_4.ref(&other.field_4);
    field_8 = other.field_8;
    field_10 = other.field_10;
    field_18 = other.field_18;
    field_20 = other.field_20;
    return *this;
}

Type_0064cee0 &Type_0064cee0::LS_0065d920(const Type_0064cee0 &other)
{
    field_0 = other.field_0;
    field_50.ref(&other.field_50);
    return *this;
}

HeldScript *HeldScript::LS_0065da50(unsigned flags)
{
    if (field_0)
        field_0->FUN_006cef40();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- the maps' headers ----------------------------------------------------------

static __forceinline void destruct_header(Type_00568f70 &header)
{
    header.field_b8.release();
    header.field_b8.field_0 = 0;
    header.field_a4.release();
    header.field_a4.field_0 = 0;
    header.field_0.field_0.release();
    header.field_0.field_0.field_0 = 0;
}

void Type_0064db00::FUN_00645650()
{
    destruct_header(field_0);
}

void *Type_0064db00::FUN_0064db00(unsigned flags)
{
    destruct_header(field_0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_00568f70 &Type_0064db00::FUN_0064c730(const Type_00568f70 &other)
{
    Type_00568a30 &to = field_0.field_0;
    const Type_00568a30 &from = other.field_0;
    to.field_0.ref(&from.field_0);
    to.field_4 = from.field_4;
    to.field_14 = from.field_14;
    to.field_18 = from.field_18;
    to.field_1c = from.field_1c;
    to.field_1e = from.field_1e;
    to.field_20 = from.field_20;
    for (int i = 0; i < 16; i++)
        to.field_24[i] = from.field_24[i];
    field_0.field_a4.ref(&other.field_a4);
    field_0.field_a8 = other.field_a8;
    field_0.field_b8.ref(&other.field_b8);
    field_0.field_bc = other.field_bc;
    return field_0;
}

__forceinline void Class_0073c724::destruct_entries()
{
    if (field_4)
        for (unsigned i = 0; i < field_8; i++)
            for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                destruct_header(entry->field_18.field_0);
}

void Class_0073c724::FUN_0064c320()
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &Class_0072b394::vftable);
}

Class_0073c724 *Class_0073c724::FUN_0064c610(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073c724::Entry *Class_0073c724::LS_0065da80()
{
    if (!field_10) {
        Type_006ffe20 *block = FUN_006ffe20(&field_14, field_18, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1) + field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    memset(&entry->field_8, 0, sizeof entry->field_8);
    memset(&entry->field_18, 0, sizeof entry->field_18);
    if (&entry->field_18)
        entry->field_18.field_0.FUN_00568f70();
    return entry;
}

// --- the setup --------------------------------------------------------------------

static __forceinline void construct_ids(Class_007309d0 *ids)
{
    set_vftable(ids, &Class_007309f0::vftable);
    ids->field_4 = 0;
    ids->field_10 = 0;
    ids->field_c = 0;
    ids->field_8 = 0;
}

Type_00644e90 *Type_00644e90::FUN_00644e90()
{
    field_4.construct();
    field_20.FUN_00568f70();
    field_e0.field_0 = 0;
    construct_ids(&field_e8);
    construct_ids(&field_fc);
    construct_ids(&field_110);
    construct_ids(&field_124);
    construct_ids(&field_138);
    for (int i = 0; i < 16; i++) {
        field_14c.field_80[i].field_0 = 0;
        field_14c.field_80[i].init();
    }
    field_224.LS_00718670();
    set_vftable(&field_268, &Class_0073c714::vftable);
    field_268.field_4 = 0;
    field_268.field_10 = 0;
    field_268.field_c = 0;
    field_268.field_8 = 0;
    set_vftable(&field_27c, &Class_0073c704::vftable);
    field_27c.field_4 = 0;
    field_27c.field_10 = 0;
    field_27c.field_c = 0;
    field_27c.field_8 = 0;
    field_31c = 0;
    field_0 = 1;
    return this;
}

void Type_00644e90::FUN_00644ff0()
{
    if (field_4.field_4)
        for (unsigned i = 0; i < field_4.field_8; i++)
            for (Class_0073c724::Entry *entry = field_4.field_4[i]; entry; entry = entry->field_0)
                entry->field_18.FUN_0064db00(0);
    field_4.remove_all();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.FUN_004095a0(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    field_268.FUN_0064d4c0(0, -1, 1);
    field_27c.FUN_0064d630(0, -1, 1);
    if (field_31c)
        field_31c->FUN_00462c20();
    set_vftable(&field_27c, &Class_0073c704::vftable);
    if (field_27c.field_4) {
        Type_0064db90 *element = field_27c.field_4;
        for (int count = field_27c.field_8; count; count--, element++)
            element->FUN_0064db90(0);
        FUN_0071e2bc(field_27c.field_4);
        field_27c.field_4 = 0;
    }
    set_vftable(&field_27c, &Class_0072b394::vftable);
    array_destruct(&field_268);
    ((LSClass_0074fc38 *)&field_224)->LS_005265f0();
    for (int i = 15; i >= 0; i--) {
        field_14c.field_80[i].release();
        field_14c.field_80[i].field_0 = 0;
    }
    destruct_ids(&field_138);
    destruct_ids(&field_124);
    destruct_ids(&field_110);
    destruct_ids(&field_fc);
    destruct_ids(&field_e8);
    if (field_e0.field_0)
        field_e0.field_0->FUN_006cef40();
    destruct_header(field_20);
    field_4.FUN_0064c320();
}

static __forceinline Class_0073b744 *box(Class_0073b1bc *page, int id)
{
    return (Class_0073b744 *)page->FUN_0062a140(id);
}

BYTE Type_00644e90::FUN_00645350(Class_0073b1bc *page, int a)
{
    FUN_0063f480(page, a);
    int show = ready(page) ? 0 : 5;
    field_290[0] = field_308 + 1;
    box(page, PLAYERS_ID)->FUN_006391b0(field_308 + 1);
    box(page, RACES_ID)->FUN_0062b3e0(show);
    if (field_290[1] >= 0) {
        field_290[1] = 1;
        box(page, PLAYERS_ID + 1)->FUN_006391b0(1);
        box(page, RACES_ID + 1)->FUN_0062b3e0(show);
    }
    return 1;
}

void Type_00644e90::FUN_00645440(Class_0073b1bc *page, int place, int who)
{
    int show = ready(page) ? 0 : 5;
    if (who > field_308) {
        // A player of the machine's: the place it had takes what this one had
        for (int i = 0; i < PLACES; i++) {
            if (i != place && box(page, PLAYERS_ID + i)->field_6c->selection() == who) {
                box(page, PLAYERS_ID + i)->FUN_006391b0(field_290[place]);
                field_290[i] = field_290[place];
                if (field_290[place] == 0)
                    box(page, RACES_ID + i)->FUN_0062b3e0(0);
                break;
            }
        }
    } else if (field_290[place] > field_308) {
        // One is needed: it stays
        who = field_290[place];
        box(page, PLAYERS_ID + place)->FUN_006391b0(who);
    } else if (who == 0 && field_290[place] > 0) {
        // And so is a script
        int i;
        for (i = 0; i < PLACES; i++)
            if (i != place && field_290[i] > 0 && field_290[i] <= field_308)
                break;
        if (i == PLACES) {
            who = field_290[place];
            box(page, PLAYERS_ID + place)->FUN_006391b0(who);
        }
    }
    field_290[place] = who;
    box(page, RACES_ID + place)->FUN_0062b3e0(who ? show : 0);
}

BYTE Type_00644e90::LS_00655e30(Class_0073b1bc *page)
{
    LSClass_0074facc names;
    names.construct();
    Type_006fe590 bytes;
    LSType_00715ff0 wide;
    LSType_00715ff0 name;
    int its_kind = DAT_00a3ea10 & 0x100000;
    if (its_kind) {
        bytes.field_0 = DAT_00789da8.field_0;
        bytes.field_0->field_0++;
        bytes.LS_00717dd0(&wide);
        name.copy(&wide);
    } else
        name.copy(&DAT_00789db4);
    int index = names.field_8;
    names.FUN_004095a0(index + 1, -1, 1);
    names.field_4[index].ref(&name);
    name.release();
    if (its_kind) {
        wide.release();
        bytes.release();
    }
    GUID map;
    field_0 = FUN_006405d0(page, 0, 0, 1, &map, &names);
    page->FUN_006278e0(-1);
    names.destruct();
    return 1;
}

// The place's race, 1 to 3: the one chosen, or one of those a line of the
// box leaves to chance
static __forceinline int race(Class_0073c3d4 *list)
{
    if (list->field_64 & 0x300000)
        return 1;
    switch (list->field_c8) {
    case 0:
        if (rand() < 0x2aaa)
            return 1;
        return (rand() < 0x4000) + 2;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return (rand() < 0x4000) + 2;
    case 5:
        return (rand() < 0x4000) * 2 + 1;
    case 6:
        return (rand() > 0x3fff) + 1;
    }
    return 1;
}

// A computer player's script, loaded once
static __forceinline Class_0073ceec *script_of(HeldScript *scripts, const GUID *ids, int index)
{
    if (!scripts[index].field_0) {
        Type_006fe590 path;
        DAT_00759f58.FUN_006f7a70(&path, &ids[index]);
        scripts[index].take(FUN_006cf060(path.field_0->field_c));
        path.release();
    }
    return scripts[index].field_0;
}

int Type_00644e90::FUN_006405d0(Class_0073b1bc *page, int own, int network, int chosen,
                                const GUID *map, LSClass_0074faa4 *names)
{
    LSType_00715ff0 name;
    name.field_0 = 0;
    name.init();
    Type_0064db00 header;
    header.field_0.FUN_00568f70();
    if (!chosen) {
        FUN_005602e0(map, &header.field_0, 0);
    } else {
        Class_0073b8b0 *list = (Class_0073b8b0 *)page->FUN_0062a140(0x511);
        int index;
        if (list->field_64 & 0x300000 || (index = list->field_c8) < 0 || index > field_e8.field_8) {
            destruct_header(header.field_0);
            name.release();
            return 0;
        }
        Type_0064db00 *known = field_4.find(&field_e8.field_4[index]);
        if (known)
            header.FUN_0064c730(known->field_0);
        else
            FUN_005602e0(&field_e8.field_4[index], &header.field_0, 0);
        map = &field_e8.field_4[index];
    }
    int e = ((Class_0073b264 *)page->FUN_0062a140(0x553))->FUN_0062d460();
    int c = FUN_006ce3a0(field_e4, 9);
    int b = FUN_006ce3a0(field_e4, 8) ? 0 : 15;
    field_14c.FUN_0046a3a0(map, field_e4, b, c, (BYTE)network, e);

    int script_count = field_138.field_8;
    HeldScript *scripts = 0;
    if (script_count) {
        scripts = (HeldScript *)FUN_006f32e0(script_count * sizeof(HeldScript));
        construct_elements(scripts, script_count);
    }
    if (chosen) {
        srand(GetTickCount());
        if (((Class_0073b264 *)page->FUN_0062a140(0x553))->FUN_0062d460()) {
            // The places mixed
            int places;
            for (places = 0; places < PLACES; places++)
                if (field_290[places] < 0)
                    break;
            for (int left = places / 2; left > 0; left--) {
                int one = rand() % places;
                int other;
                do {
                    other = rand() % places;
                } while (one == other);
                int who = field_290[one];
                field_290[one] = field_290[other];
                field_290[other] = who;
                int race = box(page, RACES_ID + one)->field_6c->selection();
                int other_race = box(page, RACES_ID + other)->field_6c->selection();
                box(page, RACES_ID + one)->FUN_006391b0(other_race);
                box(page, RACES_ID + other)->FUN_006391b0(race);
            }
        }
    }
    int by_map = !FUN_006ce3a0(field_e4, 9)
                 && ((Class_0073b264 *)page->FUN_0062a140(0x553))->FUN_0062d460();
    Type_006ce670_0 nobody;
    nobody.player = 0;
    Type_006ce670 *copy = 0;
    // The page's places go to the starting points that are set, in order
    int place = 0;
    int i;
    for (i = 0; i < PLACES; i++) {
        const Type_00568a30::Start &start = header.field_0.field_0.field_24[i];
        if (!(start.field_4 & 1)) {
            field_14c.FUN_0046a2b0(i, 0x11, 1, 0, 0, 0);
            continue;
        }
        LSType_00715ff0 none;
        none.field_0 = 0;
        none.init();
        name.ref(&none);
        none.release();
        int who = field_290[place];
        int kind;
        int is_own = 0;
        if (!network) {
            if (who == 0) {
                kind = 0x11;
                copy = 0;
            } else if (who <= field_308) {
                Class_0073ceec *script = script_of(scripts, field_138.field_4, who - 1);
                if (script)
                    copy = FUN_006ce670(script, nobody);
                kind = 0x10;
            } else {
                name.ref(&names->field_4[0]);
                is_own = 1;
                kind = 0;
                copy = 0;
            }
        } else if (who < 2) {
            kind = 0x11;
            copy = 0;
        } else if (who < 0x100) {
            Class_0073ceec *script = script_of(scripts, field_138.field_4, who - 2);
            if (script)
                copy = FUN_006ce670(script, nobody);
            kind = 0x10;
        } else {
            kind = who - 0x100;
            name.ref(&names->field_4[kind]);
            if (who == own)
                is_own = 1;
            copy = 0;
        }
        int its_race = by_map ? start.field_4 >> 2 & 3 : race(box(page, RACES_ID + place)->field_6c);
        box(page, RACES_ID + place)->FUN_006391b0(its_race);
        place++;
        field_14c.FUN_0046a2b0(i, kind, its_race, is_own, kind == 0x10 ? 0 : name.field_0->field_c,
                               copy);
        if (kind != 0x10) {
            // What was made of these is gone
            Type_006fe590 bytes;
            name.LS_00717cd0(&bytes);
            Type_006fe590 copy;
            copy.field_0 = bytes.field_0;
            copy.field_0->field_0++;
            copy.release();
            bytes.release();
        }
    }
    field_14c.FUN_0046a2b0(i, 0x11, 1, 0, 0, 0);
    if (field_e0.field_0)
        field_e0.field_0->FUN_006cef40();
    field_e0.field_0 = 0;
    if (scripts) {
        for (HeldScript *held = scripts; script_count; script_count--, held++)
            held->LS_0065da50(0);
        FUN_0071e2bc(scripts);
    }
    destruct_header(header.field_0);
    name.release();
    return 1;
}

// The ids' array with its elements' type
struct GuidArray : public Class_007309d0 {
    typedef GUID Element;
};

// A line without the spaces around it
static __forceinline void trim(char *line)
{
    int i;
    for (i = (int)strlen(line) - 1; i >= 0 && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n');
         i--)
        ;
    line[i + 1] = 0;
    i = 0;
    while (line[i] && (line[i] == ' ' || line[i] == '\t' || line[i] == '\n'))
        i++;
    strcpy(line, line + i);
}

void Type_00644e90::FUN_0064bb60(unsigned resource)
{
    char text[256];
    Type_006fe590 format;
    unsigned size = LoadStringA(DAT_00a6a104, resource & ~0xff, text, 255);
    format.FUN_006fe590(size);
    memcpy(format.field_0->field_c, text, size);
    format.field_0->field_8 = size;
    format.field_0->field_c[size] = 0;
    char own[256];
    Type_006fe590 name;
    size = LoadStringA(DAT_00a6a104, resource, own, 255);
    name.FUN_006fe590(size);
    memcpy(name.field_0->field_c, own, size);
    name.field_0->field_8 = size;
    name.field_0->field_c[size] = 0;
    Type_006fe590 path;
    FUN_0051b160(&path, format.field_0->field_c, name.field_0->field_c);
    name.release();
    format.release();
    Class_0073d0b4 file;
    file.FUN_006f5730(path.field_0->field_c, MODE_READ | 0x40);
    path.release();
    GUID id;
    field_110.FUN_004741c0(0, -1, 1);
    while (file.field_4 & (MODE_READ | MODE_WRITE) && !file.field_8) {
        char line[260];
        line[0] = 0;
        do {
            file.FUN_006f4370(line, sizeof line, 4, 0);
            trim(line);
        } while (!line[0] && file.field_4 & (MODE_READ | MODE_WRITE) && !file.field_8);
        unsigned long data1;
        int data2, data3;
        int bytes[8];
        if (sscanf(line, DAT_00752024, &data1, &data2, &data3, &bytes[0], &bytes[1], &bytes[2],
                   &bytes[3], &bytes[4], &bytes[5], &bytes[6], &bytes[7])
            != 11)
            continue;
        id.Data1 = data1;
        id.Data2 = (WORD)data2;
        id.Data3 = (WORD)data3;
        for (int i = 0; i < 8; i++)
            id.Data4[i] = (BYTE)bytes[i];
        int index = field_110.field_8;
        array_set_size((GuidArray *)&field_110, index + 1);
        field_110.field_4[index] = id;
    }
    file.FUN_006f5910();
}

void Class_00730a00::FUN_0064c030()
{
    destruct();
}

void LSClass_0074faa4::LS_0065cab0()
{
    destruct();
}

Type_0064cee0 *Type_0064cee0::LS_00652030(const Type_0064cee0 &other)
{
    field_0 = other.field_0;
    field_50.field_0 = 0;
    field_50.copy(&other.field_50);
    return this;
}

Class_007309d0 *Class_007309d0::FUN_006431b0()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}
