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
#include "turnflags.h"

extern "C" int g_turn_flags;            // bits: 2 it's one of several machines, 20 another kind of
                                        // session, whose names are of bytes
extern "C" ByteText DAT_00789da8;       // the player's name, of bytes
extern "C" WideText DAT_00789db4;           // and of UTF-16
extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" const char DAT_00752024[];   // how an id is written
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);

// --- the records and their arrays ---------------------------------------------

static __forceinline void destruct_elements(PlayerFiles *elements, int count)
{
    for (; count; count--, elements++)
        elements->~PlayerFiles();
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
        deallocate(this);
    return this;
}

static __forceinline void destruct_transfers(Class_0073c704 *array)
{
    set_vftable(array, &Class_0073c704::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

Class_0073c704 *Class_0073c704::FUN_0064c890(unsigned flags)
{
    destruct_transfers(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

PlayerFiles *PlayerFiles::deleting_destructor(unsigned flags)
{
    destruct_ids(&field_8);
    if (flags & 1)
        deallocate(this);
    return this;
}

Type_0064c990 *Type_0064c990::LS_0065caf0(const Type_0064c990 &other)
{
    field_0 = other.field_0;
    field_4.buffer = 0;
    field_4.buffer = other.field_4.buffer;
    field_4.buffer->references++;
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

HeldScript *HeldScript::deleting_destructor(unsigned flags)
{
    if (field_0)
        field_0->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the maps' headers ----------------------------------------------------------

static __forceinline void destruct_header(Type_00568f70 &header)
{
    header.field_b8.release();
    header.field_b8.buffer = 0;
    header.field_a4.release();
    header.field_a4.buffer = 0;
    header.header.field_0.release();
    header.header.field_0.buffer = 0;
}

void Type_0064db00::destruct()
{
    destruct_header(field_0);
}

void *Type_0064db00::deleting_destructor(unsigned flags)
{
    destruct_header(field_0);
    if (flags & 1)
        deallocate(this);
    return this;
}

Type_00568f70 &Type_0064db00::FUN_0064c730(const Type_00568f70 &other)
{
    MissionHeader &to = field_0.header;
    const MissionHeader &from = other.header;
    to.field_0.ref(&from.field_0);
    to.field_4 = from.field_4;
    to.field_14 = from.field_14;
    to.field_18 = from.field_18;
    to.field_1c = from.field_1c;
    to.field_1e = from.field_1e;
    to.field_20 = from.field_20;
    for (int i = 0; i < 16; i++)
        to.starting_points[i] = from.starting_points[i];
    field_0.field_a4.ref(&other.field_a4);
    field_0.field_a8 = other.field_a8;
    field_0.field_b8.ref(&other.field_b8);
    field_0.field_bc = other.field_bc;
    return field_0;
}

__forceinline void Class_0073c724::destruct_entries()
{
    if (buckets)
        for (unsigned i = 0; i < field_8; i++)
            for (Entry *entry = buckets[i]; entry; entry = entry->field_0)
                destruct_header(entry->field_18.field_0);
}

void Class_0073c724::destruct()
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
}

Class_0073c724 *Class_0073c724::FUN_0064c610(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073c724::Entry *Class_0073c724::LS_0065da80()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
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
        entry->field_18.field_0.construct();
    return entry;
}

// --- the setup --------------------------------------------------------------------

static __forceinline void construct_ids(IdArray *ids)
{
    set_vftable(ids, &Class_007309f0::vftable);
    ids->elements = 0;
    ids->grow_by = 0;
    ids->room = 0;
    ids->count = 0;
}

GameSetup *GameSetup::construct()
{
    field_4.construct();
    chosen_map.construct();
    field_e0.field_0 = 0;
    construct_ids(&field_e8);
    construct_ids(&field_fc);
    construct_ids(&field_110);
    construct_ids(&field_124);
    construct_ids(&field_138);
    for (int i = 0; i < 16; i++) {
        field_14c.field_80[i].buffer = 0;
        field_14c.field_80[i].init();
    }
    field_224.LS_00718670();
    set_vftable(&transfers, &Class_0073c714::vftable);
    transfers.elements = 0;
    transfers.grow_by = 0;
    transfers.room = 0;
    transfers.count = 0;
    set_vftable(&player_files, &Class_0073c704::vftable);
    player_files.elements = 0;
    player_files.grow_by = 0;
    player_files.room = 0;
    player_files.count = 0;
    field_31c = 0;
    flags = 1;
    return this;
}

void GameSetup::destruct()
{
    if (field_4.buckets)
        for (unsigned i = 0; i < field_4.field_8; i++)
            for (Class_0073c724::Entry *entry = field_4.buckets[i]; entry; entry = entry->field_0)
                entry->field_18.deleting_destructor(0);
    field_4.remove_all();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.set_size(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    transfers.FUN_0064d4c0(0, -1, 1);
    player_files.FUN_0064d630(0, -1, 1);
    if (field_31c)
        field_31c->release_reference();
    set_vftable(&player_files, &Class_0073c704::vftable);
    if (player_files.elements) {
        PlayerFiles *element = player_files.elements;
        for (int count = player_files.count; count; count--, element++)
            element->deleting_destructor(0);
        deallocate(player_files.elements);
        player_files.elements = 0;
    }
    set_vftable(&player_files, &ArrayRoot::vftable);
    array_destruct(&transfers);
    ((LSClass_0074fc38 *)&field_224)->destruct();
    for (int i = 15; i >= 0; i--) {
        field_14c.field_80[i].release();
        field_14c.field_80[i].buffer = 0;
    }
    destruct_ids(&field_138);
    destruct_ids(&field_124);
    destruct_ids(&field_110);
    destruct_ids(&field_fc);
    destruct_ids(&field_e8);
    if (field_e0.field_0)
        field_e0.field_0->release_reference();
    destruct_header(chosen_map);
    field_4.destruct();
}

static __forceinline ComboBox *box(Dialog *page, int id)
{
    return (ComboBox *)page->control(id);
}

BYTE GameSetup::FUN_00645350(Dialog *page, int a)
{
    FUN_0063f480(page, a);
    int show = ready(page) ? 0 : 5;
    place_owners[0] = field_308 + 1;
    box(page, PLAYERS_ID)->select_line(field_308 + 1);
    box(page, RACES_ID)->set_shown(show);
    if (place_owners[1] >= 0) {
        place_owners[1] = 1;
        box(page, PLAYERS_ID + 1)->select_line(1);
        box(page, RACES_ID + 1)->set_shown(show);
    }
    return 1;
}

void GameSetup::FUN_00645440(Dialog *page, int place, int who)
{
    int show = ready(page) ? 0 : 5;
    if (who > field_308) {
        // A player of the machine's: the place it had takes what this one had
        for (int i = 0; i < PLACES; i++) {
            if (i != place && box(page, PLAYERS_ID + i)->list->selection() == who) {
                box(page, PLAYERS_ID + i)->select_line(place_owners[place]);
                place_owners[i] = place_owners[place];
                if (place_owners[place] == 0)
                    box(page, RACES_ID + i)->set_shown(0);
                break;
            }
        }
    } else if (place_owners[place] > field_308) {
        // One is needed: it stays
        who = place_owners[place];
        box(page, PLAYERS_ID + place)->select_line(who);
    } else if (who == 0 && place_owners[place] > 0) {
        // And so is a script
        int i;
        for (i = 0; i < PLACES; i++)
            if (i != place && place_owners[i] > 0 && place_owners[i] <= field_308)
                break;
        if (i == PLACES) {
            who = place_owners[place];
            box(page, PLAYERS_ID + place)->select_line(who);
        }
    }
    place_owners[place] = who;
    box(page, RACES_ID + place)->set_shown(who ? show : 0);
}

BYTE GameSetup::LS_00655e30(Dialog *page)
{
    LSClass_0074facc names;
    names.construct();
    ByteText bytes;
    WideText wide;
    WideText name;
    int its_kind = g_turn_flags & TURNS_LOBBY;
    if (its_kind) {
        bytes.buffer = DAT_00789da8.buffer;
        bytes.buffer->references++;
        bytes.to_wide(&wide);
        name.copy(&wide);
    } else
        name.copy(&DAT_00789db4);
    int index = names.count;
    names.FUN_004095a0(index + 1, -1, 1);
    names.elements[index].ref(&name);
    name.release();
    if (its_kind) {
        wide.release();
        bytes.release();
    }
    GUID map;
    flags = FUN_006405d0(page, 0, 0, 1, &map, &names);
    page->close(-1);
    names.destruct();
    return 1;
}

// The place's race, 1 to 3: the one chosen, or one of those a line of the
// box leaves to chance
static __forceinline int race(Class_0073c3d4 *list)
{
    if (list->control_flags & 0x300000)
        return 1;
    switch (list->selected_line) {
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
static __forceinline LoadedScript *script_of(HeldScript *scripts, const GUID *ids, int index)
{
    if (!scripts[index].field_0) {
        ByteText path;
        g_index.name_of_id(&path, &ids[index]);
        scripts[index].take(load_script_by_path(path.buffer->text));
        path.release();
    }
    return scripts[index].field_0;
}

int GameSetup::FUN_006405d0(Dialog *page, int own, BYTE network, BYTE chosen,
                            const GUID *map, LSClass_0074faa4 *names)
{
    WideText name;
    name.buffer = 0;
    name.init();
    Type_0064db00 header;
    header.field_0.construct();
    if (!chosen) {
        FUN_005602e0(map, &header.field_0, 0);
    } else {
        ListControl *list = (ListControl *)page->control(0x511);
        int index;
        if (list->control_flags & 0x300000 || (index = list->selected_line) < 0 || index > field_e8.count) {
            destruct_header(header.field_0);
            name.release();
            return 0;
        }
        Type_0064db00 *known = field_4.find(&field_e8.elements[index]);
        if (known)
            header.FUN_0064c730(known->field_0);
        else
            FUN_005602e0(&field_e8.elements[index], &header.field_0, 0);
        map = &field_e8.elements[index];
    }
    int e = ((Button *)page->control(0x553))->is_checked();
    int c = call_script_event(game_script, 9);
    int b = call_script_event(game_script, 8) ? 0 : 15;
    field_14c.FUN_0046a3a0(map, game_script, b, c, (BYTE)network, e);

    int script_count = field_138.count;
    HeldScript *scripts = 0;
    if (script_count) {
        scripts = (HeldScript *)allocate_cleared(script_count * sizeof(HeldScript));
        construct_elements(scripts, script_count);
    }
    if (chosen) {
        srand(GetTickCount());
        if (((Button *)page->control(0x553))->is_checked()) {
            // The places mixed
            int places;
            for (places = 0; places < PLACES; places++)
                if (place_owners[places] < 0)
                    break;
            for (int left = places / 2; left > 0; left--) {
                int one = rand() % places;
                int other;
                do {
                    other = rand() % places;
                } while (one == other);
                int who = place_owners[one];
                place_owners[one] = place_owners[other];
                place_owners[other] = who;
                int race = box(page, RACES_ID + one)->list->selection();
                int other_race = box(page, RACES_ID + other)->list->selection();
                box(page, RACES_ID + one)->select_line(other_race);
                box(page, RACES_ID + other)->select_line(race);
            }
        }
    }
    int by_map = !call_script_event(game_script, 9)
                 && ((Button *)page->control(0x553))->is_checked();
    Type_006ce670_0 nobody;
    nobody.player = 0;
    RunningScript *copy = 0;
    // The page's places go to the starting points that are set, in order
    int place = 0;
    int i;
    for (i = 0; i < PLACES; i++) {
        const MissionHeader::Start &start = header.field_0.header.starting_points[i];
        if (!(start.field_4 & 1)) {
            field_14c.FUN_0046a2b0(i, 0x11, 1, 0, 0, 0);
            continue;
        }
        WideText none;
        none.buffer = 0;
        none.init();
        name.ref(&none);
        none.release();
        int who = place_owners[place];
        int kind;
        int is_own = 0;
        if (!network) {
            if (who == 0) {
                kind = 0x11;
                copy = 0;
            } else if (who <= field_308) {
                LoadedScript *script = script_of(scripts, field_138.elements, who - 1);
                if (script)
                    copy = start_script_copy(script, nobody);
                kind = 0x10;
            } else {
                name.ref(&names->elements[0]);
                is_own = 1;
                kind = 0;
                copy = 0;
            }
        } else if (who < 2) {
            kind = 0x11;
            copy = 0;
        } else if (who < 0x100) {
            LoadedScript *script = script_of(scripts, field_138.elements, who - 2);
            if (script)
                copy = start_script_copy(script, nobody);
            kind = 0x10;
        } else {
            kind = who - 0x100;
            name.ref(&names->elements[kind]);
            if (who == own)
                is_own = 1;
            copy = 0;
        }
        int its_race = by_map ? start.field_4 >> 2 & 3 : race(box(page, RACES_ID + place)->list);
        box(page, RACES_ID + place)->select_line(its_race);
        place++;
        field_14c.FUN_0046a2b0(i, kind, its_race, is_own, kind == 0x10 ? 0 : name.buffer->text,
                               copy);
        if (kind != 0x10) {
            // What was made of these is gone
            ByteText bytes;
            name.to_bytes(&bytes);
            ByteText copy;
            copy.buffer = bytes.buffer;
            copy.buffer->references++;
            copy.release();
            bytes.release();
        }
    }
    field_14c.FUN_0046a2b0(i, 0x11, 1, 0, 0, 0);
    if (field_e0.field_0)
        field_e0.field_0->release_reference();
    field_e0.field_0 = 0;
    if (scripts) {
        for (HeldScript *held = scripts; script_count; script_count--, held++)
            held->deleting_destructor(0);
        deallocate(scripts);
    }
    destruct_header(header.field_0);
    name.release();
    return 1;
}

// The ids' array with its elements' type
struct GuidArray : public IdArray {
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

void GameSetup::read_ids(unsigned resource)
{
    char text[256];
    ByteText format;
    unsigned size = LoadStringA(g_instance, resource & ~0xff, text, 255);
    format.make_buffer(size);
    memcpy(format.buffer->text, text, size);
    format.buffer->length = size;
    format.buffer->text[size] = 0;
    char own[256];
    ByteText name;
    size = LoadStringA(g_instance, resource, own, 255);
    name.make_buffer(size);
    memcpy(name.buffer->text, own, size);
    name.buffer->length = size;
    name.buffer->text[size] = 0;
    ByteText path;
    FUN_0051b160(&path, format.buffer->text, name.buffer->text);
    name.release();
    format.release();
    IndexedFile file;
    file.FUN_006f5730(path.buffer->text, MODE_READ | 0x40);
    path.release();
    GUID id;
    field_110.FUN_004741c0(0, -1, 1);
    while (file.mode & (MODE_READ | MODE_WRITE) && !file.status) {
        char line[260];
        line[0] = 0;
        do {
            file.read_source_line(line, sizeof line, 4, 0);
            trim(line);
        } while (!line[0] && file.mode & (MODE_READ | MODE_WRITE) && !file.status);
        DWORD data1;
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
        int index = field_110.count;
        array_set_size((GuidArray *)&field_110, index + 1);
        field_110.elements[index] = id;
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
    field_50.buffer = 0;
    field_50.copy(&other.field_50);
    return this;
}

IdArray *IdArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}
