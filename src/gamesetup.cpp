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
#include "turns.h"

extern "C" int g_turn_flags;            // bits: 2 it's one of several machines, 20 another kind of
                                        // session, whose names are of bytes
extern "C" ByteText g_player_name_bytes;  // the player's name, of bytes
extern "C" WideText g_player_name;            // and of UTF-16
extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" const char g_id_format[];    // how an id is written
extern "C" int __stdcall read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);

// --- the records and their arrays ---------------------------------------------

static __forceinline void destruct_elements(PlayerFiles *elements, int count)
{
    for (; count; count--, elements++)
        elements->~PlayerFiles();
}

static __forceinline void destruct_elements(SessionPlayer *elements, int count)
{
    for (; count; count--, elements++)
        elements->~SessionPlayer();
}

static __forceinline void destruct_elements(SessionEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->~SessionEntry();
}

void FileTransferArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void PlayerFilesArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void PlayersArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void SessionsArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void TurnOrdersArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

FileTransferArray *FileTransferArray::deleting_destructor(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

static __forceinline void destruct_transfers(PlayerFilesArray *array)
{
    set_vftable(array, &PlayerFilesArray::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

PlayerFilesArray *PlayerFilesArray::deleting_destructor(unsigned flags)
{
    destruct_transfers(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

PlayerFiles *PlayerFiles::deleting_destructor(unsigned flags)
{
    destruct_ids(&file_ids);
    if (flags & 1)
        deallocate(this);
    return this;
}

SessionPlayer *SessionPlayer::copy_construct(const SessionPlayer &other)
{
    number = other.number;
    name.buffer = 0;
    name.buffer = other.name.buffer;
    name.buffer->references++;
    data_changed = other.data_changed;
    last_heard = other.last_heard;
    player_flags = other.player_flags;
    field_20 = other.field_20;
    return this;
}

SessionPlayer &SessionPlayer::assign(const SessionPlayer &other)
{
    number = other.number;
    name.ref(&other.name);
    data_changed = other.data_changed;
    last_heard = other.last_heard;
    player_flags = other.player_flags;
    field_20 = other.field_20;
    return *this;
}

SessionEntry &SessionEntry::assign(const SessionEntry &other)
{
    session = other.session;
    shown_text.ref(&other.shown_text);
    return *this;
}

HeldScript *HeldScript::deleting_destructor(unsigned flags)
{
    if (script)
        script->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the maps' headers ----------------------------------------------------------

static __forceinline void destruct_header(FullMissionHeader &header)
{
    header.tile_set_file.release();
    header.tile_set_file.buffer = 0;
    header.land_name.release();
    header.land_name.buffer = 0;
    header.header.mission_name.release();
    header.header.mission_name.buffer = 0;
}

void MapHeaderEntry::destruct()
{
    destruct_header(header);
}

void *MapHeaderEntry::deleting_destructor(unsigned flags)
{
    destruct_header(header);
    if (flags & 1)
        deallocate(this);
    return this;
}

FullMissionHeader &MapHeaderEntry::assign(const FullMissionHeader &other)
{
    MissionHeader &to = header.header;
    const MissionHeader &from = other.header;
    to.mission_name.ref(&from.mission_name);
    to.land_id = from.land_id;
    to.liquid = from.liquid;
    to.resources_left = from.resources_left;
    to.land_width = from.land_width;
    to.land_height = from.land_height;
    to.header_flags = from.header_flags;
    for (int i = 0; i < 16; i++)
        to.starting_points[i] = from.starting_points[i];
    header.land_name.ref(&other.land_name);
    header.tile_set_id = other.tile_set_id;
    header.tile_set_file.ref(&other.tile_set_file);
    header.tile_set_first_byte = other.tile_set_first_byte;
    return header;
}

__forceinline void MapHeaderTable::destruct_entries()
{
    if (buckets)
        for (unsigned i = 0; i < bucket_count; i++)
            for (Entry *entry = buckets[i]; entry; entry = entry->next)
                destruct_header(entry->header.header);
}

void MapHeaderTable::destruct()
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
}

MapHeaderTable *MapHeaderTable::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_entries();
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

MapHeaderTable::Entry *MapHeaderTable::new_entry()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_size, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1) + block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    memset(&entry->map_id, 0, sizeof entry->map_id);
    memset(&entry->header, 0, sizeof entry->header);
    if (&entry->header)
        entry->header.header.construct();
    return entry;
}

// --- the setup --------------------------------------------------------------------

static __forceinline void construct_ids(IdArray *ids)
{
    set_vftable(ids, &HeldArrayBase::vftable);
    ids->elements = 0;
    ids->grow_by = 0;
    ids->room = 0;
    ids->count = 0;
}

GameSetup *GameSetup::construct()
{
    map_headers.construct();
    chosen_map.construct();
    kind_script.script = 0;
    construct_ids(&map_ids);
    construct_ids(&kind_ids);
    construct_ids(&listed_ids);
    construct_ids(&field_124);
    construct_ids(&computer_scripts);
    for (int i = 0; i < 16; i++) {
        game_start.player_names[i].buffer = 0;
        game_start.player_names[i].init();
    }
    player_box_lines.construct_empty();
    set_vftable(&transfers, &FileTransferArray::vftable);
    transfers.elements = 0;
    transfers.grow_by = 0;
    transfers.room = 0;
    transfers.count = 0;
    set_vftable(&player_files, &PlayerFilesArray::vftable);
    player_files.elements = 0;
    player_files.grow_by = 0;
    player_files.room = 0;
    player_files.count = 0;
    message_window = 0;
    flags = 1;
    return this;
}

void GameSetup::destruct()
{
    if (map_headers.buckets)
        for (unsigned i = 0; i < map_headers.bucket_count; i++)
            for (MapHeaderTable::Entry *entry = map_headers.buckets[i]; entry; entry = entry->next)
                entry->header.deleting_destructor(0);
    map_headers.remove_all();
    kind_ids.set_size(0, -1, 1);
    listed_ids.set_size(0, -1, 1);
    map_ids.set_size(0, -1, 1);
    player_box_lines.set_size(0, -1, 1);
    computer_scripts.set_size(0, -1, 1);
    transfers.set_size(0, -1, 1);
    player_files.set_size(0, -1, 1);
    if (message_window)
        message_window->release_reference();
    set_vftable(&player_files, &PlayerFilesArray::vftable);
    if (player_files.elements) {
        PlayerFiles *element = player_files.elements;
        for (int count = player_files.count; count; count--, element++)
            element->deleting_destructor(0);
        deallocate(player_files.elements);
        player_files.elements = 0;
    }
    set_vftable(&player_files, &ArrayRoot::vftable);
    array_destruct(&transfers);
    ((WideTextArrayBase *)&player_box_lines)->destruct();
    for (int i = 15; i >= 0; i--) {
        game_start.player_names[i].release();
        game_start.player_names[i].buffer = 0;
    }
    destruct_ids(&computer_scripts);
    destruct_ids(&field_124);
    destruct_ids(&listed_ids);
    destruct_ids(&kind_ids);
    destruct_ids(&map_ids);
    if (kind_script.script)
        kind_script.script->release_reference();
    destruct_header(chosen_map);
    map_headers.destruct();
}

static __forceinline ComboBox *box(Dialog *page, int id)
{
    return (ComboBox *)page->control(id);
}

BYTE GameSetup::choose_map_alone(Dialog *page, int line)
{
    choose_map(page, line);
    int show = ready(page) ? 0 : 5;
    place_owners[0] = script_count + 1;
    box(page, PLAYERS_ID)->select_line(script_count + 1);
    box(page, RACES_ID)->set_shown(show);
    if (place_owners[1] >= 0) {
        place_owners[1] = 1;
        box(page, PLAYERS_ID + 1)->select_line(1);
        box(page, RACES_ID + 1)->set_shown(show);
    }
    return 1;
}

void GameSetup::choose_place_owner(Dialog *page, int place, int who)
{
    int show = ready(page) ? 0 : 5;
    if (who > script_count) {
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
    } else if (place_owners[place] > script_count) {
        // One is needed: it stays
        who = place_owners[place];
        box(page, PLAYERS_ID + place)->select_line(who);
    } else if (who == 0 && place_owners[place] > 0) {
        // And so is a script
        int i;
        for (i = 0; i < PLACES; i++)
            if (i != place && place_owners[i] > 0 && place_owners[i] <= script_count)
                break;
        if (i == PLACES) {
            who = place_owners[place];
            box(page, PLAYERS_ID + place)->select_line(who);
        }
    }
    place_owners[place] = who;
    box(page, RACES_ID + place)->set_shown(who ? show : 0);
}

BYTE GameSetup::start_alone(Dialog *page)
{
    WideTextArrayInUse names;
    names.construct();
    ByteText bytes;
    WideText wide;
    WideText name;
    int its_kind = g_turn_flags & TURNS_LOBBY;
    if (its_kind) {
        bytes.buffer = g_player_name_bytes.buffer;
        bytes.buffer->references++;
        bytes.to_wide(&wide);
        name.copy(&wide);
    } else
        name.copy(&g_player_name);
    int index = names.count;
    names.set_size(index + 1, -1, 1);
    names.elements[index].ref(&name);
    name.release();
    if (its_kind) {
        wide.release();
        bytes.release();
    }
    GUID map;
    flags = start_game(page, 0, 0, 1, &map, &names);
    page->close(-1);
    names.destruct();
    return 1;
}

// The place's race, 1 to 3: the one chosen, or one of those a line of the
// box leaves to chance
static __forceinline int race(ComboList *list)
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
    if (!scripts[index].script) {
        ByteText path;
        g_index.name_of_id(&path, &ids[index]);
        scripts[index].take(load_script_by_path(path.buffer->text));
        path.release();
    }
    return scripts[index].script;
}

int GameSetup::start_game(Dialog *page, int own, BYTE network, BYTE chosen,
                          const GUID *map, WideTextList *names)
{
    WideText name;
    name.buffer = 0;
    name.init();
    MapHeaderEntry header;
    header.header.construct();
    if (!chosen) {
        read_map_header(map, &header.header, 0);
    } else {
        ListControl *list = (ListControl *)page->control(0x511);
        int index;
        if (list->control_flags & 0x300000 || (index = list->selected_line) < 0 || index > map_ids.count) {
            destruct_header(header.header);
            name.release();
            return 0;
        }
        MapHeaderEntry *known = map_headers.find(&map_ids.elements[index]);
        if (known)
            header.assign(known->header);
        else
            read_map_header(&map_ids.elements[index], &header.header, 0);
        map = &map_ids.elements[index];
    }
    int e = ((Button *)page->control(0x553))->is_checked();
    int c = call_script_event(game_script, 9);
    int b = call_script_event(game_script, 8) ? 0 : 15;
    game_start.set_game(map, game_script, b, c, (BYTE)network, e);

    int script_count = computer_scripts.count;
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
    ScriptOwner nobody;
    nobody.player = 0;
    RunningScript *copy = 0;
    // The page's places go to the starting points that are set, in order
    int place = 0;
    int i;
    for (i = 0; i < PLACES; i++) {
        const MissionHeader::Start &start = header.header.header.starting_points[i];
        if (!(start.start_flags & 1)) {
            game_start.set_place(i, PLACE_NOBODY, 1, 0, 0, 0);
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
                kind = PLACE_NOBODY;
                copy = 0;
            } else if (who <= this->script_count) {
                LoadedScript *script = script_of(scripts, computer_scripts.elements, who - 1);
                if (script)
                    copy = start_script_copy(script, nobody);
                kind = PLACE_COMPUTER;
            } else {
                name.ref(&names->elements[0]);
                is_own = 1;
                kind = 0;
                copy = 0;
            }
        } else if (who < 2) {
            kind = PLACE_NOBODY;
            copy = 0;
        } else if (who < 0x100) {
            LoadedScript *script = script_of(scripts, computer_scripts.elements, who - 2);
            if (script)
                copy = start_script_copy(script, nobody);
            kind = PLACE_COMPUTER;
        } else {
            kind = who - 0x100;
            name.ref(&names->elements[kind]);
            if (who == own)
                is_own = 1;
            copy = 0;
        }
        int its_race = by_map ? start.start_flags >> 2 & 3 : race(box(page, RACES_ID + place)->list);
        box(page, RACES_ID + place)->select_line(its_race);
        place++;
        game_start.set_place(i, kind, its_race, is_own, kind == PLACE_COMPUTER ? 0 : name.buffer->text,
                             copy);
        if (kind != PLACE_COMPUTER) {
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
    game_start.set_place(i, PLACE_NOBODY, 1, 0, 0, 0);
    if (kind_script.script)
        kind_script.script->release_reference();
    kind_script.script = 0;
    if (scripts) {
        for (HeldScript *held = scripts; script_count; script_count--, held++)
            held->deleting_destructor(0);
        deallocate(scripts);
    }
    destruct_header(header.header);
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
    join_path_called(&path, format.buffer->text, name.buffer->text);
    name.release();
    format.release();
    IndexedFile file;
    file.construct_opened(path.buffer->text, MODE_READ | 0x40);
    path.release();
    GUID id;
    listed_ids.set_size(0, -1, 1);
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
        if (sscanf(line, g_id_format, &data1, &data2, &data3, &bytes[0], &bytes[1], &bytes[2],
                   &bytes[3], &bytes[4], &bytes[5], &bytes[6], &bytes[7])
            != 11)
            continue;
        id.Data1 = data1;
        id.Data2 = (WORD)data2;
        id.Data3 = (WORD)data3;
        for (int i = 0; i < 8; i++)
            id.Data4[i] = (BYTE)bytes[i];
        int index = listed_ids.count;
        array_set_size((GuidArray *)&listed_ids, index + 1);
        listed_ids.elements[index] = id;
    }
    file.destruct_called();
}

void ByteTextArrayBase::destruct_called()
{
    destruct();
}

void WideTextList::destruct_called()
{
    destruct();
}

SessionEntry *SessionEntry::copy_construct(const SessionEntry &other)
{
    session = other.session;
    shown_text.buffer = 0;
    shown_text.copy(&other.shown_text);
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
