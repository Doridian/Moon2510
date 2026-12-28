// The page of the menu a game is set up on (src/gamesetup.h): the maps and
// the game's kinds it lists, what's shown of the ones chosen, and what the
// page does without a network. The kind's script says which choices it has
// (docs/SCRIPTS.md, "Game type"): its slots 4 to 9, in the page's boxes from
// CHOICES_ID on.
#include <windows.h>
#include <stdlib.h>
#include "gamesetup.h"
#include "setuppage.h"
#include "sessiongame.h"
#include "names.h"
#include "progress.h"
#include "turnflags.h"
#include "controlflags.h"
#include "windowmessages.h"
#include "../port/runtime/savedplay.h"

extern "C" int g_resource_load;         // the resources are shown in steps of the first,
extern "C" int g_money_per_load;        // as the second each
extern "C" const WCHAR g_guest_number_format[];  // and written like this
extern "C" int read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);
extern "C" int start_game(const GameStart *settings);

// Whether the players' races are given by the map: the box is on and the
// script of the game's kind lets it
static inline int by_map(GameSetup &setup, Dialog *page)
{
    return ((Button *)page->control(BY_MAP_ID))->is_checked() && setup.game_script
           && !call_script_event(setup.game_script, EVENT_RACES);
}

static inline void drop_header(FullMissionHeader &header)
{
    header.tile_set_file.release();
    header.tile_set_file.buffer = 0;
    header.land_name.release();
    header.land_name.buffer = 0;
    header.header.mission_name.release();
    header.header.mission_name.buffer = 0;
}

// A map's header by its id, made if there's none (MFC's operator [])
inline MapHeaderEntry *MapHeaderTable::at(const GUID *id)
{
    unsigned hash = hash_guid(*id) % bucket_count;
    if (buckets)
        for (Entry *entry = buckets[hash]; entry; entry = entry->next)
            if (!memcmp(&entry->map_id, id, sizeof *id))
                return &entry->header;
    if (!buckets) {
        unsigned buckets = bucket_count;
        this->buckets = (Entry **)allocate_cleared(buckets * sizeof *this->buckets);
        memset(this->buckets, 0, buckets * sizeof *this->buckets);
        bucket_count = buckets;
    }
    Entry *entry = new_entry();
    entry->hash = hash;
    entry->map_id = *id;
    entry->next = buckets[hash];
    buckets[hash] = entry;
    return &entry->header;
}

// Whether a map has a player's starting point
static inline int has_start(const MissionHeader &map, int player)
{
    return (map.starting_points[player].start_flags & 1 ? map.starting_points[player].x : -1) >= 0;
}

// The boxes of the races: the map's own in them, where they aren't the
// players' to choose
inline void GameSetup::show_races(Dialog *page)
{
    if (call_script_event(game_script, EVENT_RACES)) {
        for (int i = 0; i < PLACES; i++)
            box(page, RACES_ID + i)->enable(1);
    } else {
        int id = RACES_ID;
        for (int i = 0; i < PLACES; i++) {
            if (has_start(chosen_map.header, i)) {
                box(page, id)->select_line((int)chosen_map.header.starting_points[i].start_flags >> 2 & 3);
                box(page, id)->enable(0);
                id++;
            }
        }
    }
}

// What the map has to mine
inline void GameSetup::show_resources(Dialog *page, WideText *text)
{
    int steps = chosen_map.header.resources_left / g_resource_load;
    if (chosen_map.header.resources_left % g_resource_load)
        steps++;
    format_wide(text, g_guest_number_format, steps * g_money_per_load);
    page->set_wide_text(RESOURCES_ID, text);
}

inline void GameSetup::drop_script()
{
    if (game_script) {
        game_script->end();
        deallocate(game_script);
    }
    kind_script.take(0);
}

void GameSetup::choose_map(Dialog *page, int index)
{
    Text text;
    MapHeaderEntry *known = map_headers.find(&map_ids.elements[index]);
    MapHeaderEntry *map = (MapHeaderEntry *)&chosen_map;
    if (known) {
        map->assign(known->header);
    } else {
        read_map_header(&map_ids.elements[index], &chosen_map, 0);
        FullMissionHeader copy;
        copy.header.copy_construct(&chosen_map.header);
        copy.land_name.copy(&chosen_map.land_name);
        copy.tile_set_id = chosen_map.tile_set_id;
        copy.tile_set_file.copy(&chosen_map.tile_set_file);
        copy.tile_set_first_byte = chosen_map.tile_set_first_byte;
        map_headers.at(map_ids.at(index))->assign(copy);
        drop_header(copy);
    }
    look_up_text(&text, chosen_map.tile_set_file.buffer->text);
    page->set_wide_text(TILES_ID, &text);
    const char *size;
    if (chosen_map.header.land_width <= 0x60)
        size = "translateEditorNewSmall";
    else if (chosen_map.header.land_width <= 0xa0)
        size = "translateEditorNewMedium";
    else if (chosen_map.header.land_width <= 0xc0)
        size = "translateEditorNewLarge";
    else
        size = "translateEditorNewExtraLarge";
    look_up_text(&text, size);
    page->set_wide_text(SIZE_ID, &text);
    show_resources(page, &text);
    int places = chosen_map.header.count_starts();
    int i;
    for (i = 0; i < places; i++) {
        box(page, RACES_ID + i)->select_line(0);
        box(page, PLAYERS_ID + i)->select_line(0);
        box(page, PLAYERS_ID + i)->set_shown(5);
        box(page, RACES_ID + i)->set_shown(0);
        place_owners[i] = 0;
    }
    for (; i < PLACES; i++) {
        box(page, PLAYERS_ID + i)->set_shown(0);
        box(page, RACES_ID + i)->set_shown(0);
        place_owners[i] = -1;
    }
    show_races(page);
}

void GameSetup::choose_kind(Dialog *page, int kind)
{
    Text text;
    drop_script();
    {
        ByteText path;
        g_index.name_of_id(&path, &kind_ids.elements[kind]);
        kind_script.take(load_script_by_path(path.buffer->text));
        path.release();
    }
    if (kind_script.script) {
        ScriptOwner nobody;
        nobody.player = 0;
        game_script = start_script_copy(kind_script.script, nobody);
    }
    call_script_handler(game_script, 2);
    int shown = 0;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (!has_choice(game_script, slot))
            continue;
        text.assign(choice_text(game_script, slot));
        box(page, CHOICE_TITLES_ID + shown)->set_shown(5);
        box(page, CHOICES_ID + shown)->set_shown(5);
        ComboBox *choices = box(page, CHOICES_ID + shown);
        choices->list->clear();
        choices->edit->set_text_called(g_empty_wide_text);
        show_choice(page, game_script, slot, shown);
        shown++;
    }
    for (; shown < CHOICES; shown++) {
        box(page, CHOICES_ID + shown)->set_shown(0);
        box(page, CHOICE_TITLES_ID + shown)->set_shown(0);
    }
    ComboList *maps = (ComboList *)page->control(MAPS_ID);
    if (!(maps->control_flags & LIST_SELECTION) && maps->selected_line >= 0)
        show_races(page);
}

void GameSetup::choose_option(Dialog *page, int which, int state)
{
    call_script_handler_with(game_script, which + FIRST_CHOICE, state);
    ComboList *maps = (ComboList *)page->control(MAPS_ID);
    if (!(maps->control_flags & LIST_SELECTION) && maps->selected_line >= 0) {
        show_races(page);
        Text text;
        show_resources(page, &text);
    }
    int id = CHOICES_ID;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (has_choice(game_script, slot)) {
            int value = choice(game_script, slot);
            box(page, id)->select_line(value);
            id++;
        }
    }
}

inline void GameSetup::leave_script()
{
    if (kind_script.script)
        kind_script.script->release_reference();
    RunningScript *copy = game_script;
    kind_script.script = 0;
    flags = 0;
    if (copy) {
        copy->end();
        deallocate(copy);
        game_script = 0;
    }
}

// Everything that was listed for the page let go of
inline void GameSetup::empty()
{
    map_headers.empty();
    kind_ids.set_size(0, -1, 1);
    listed_ids.set_size(0, -1, 1);
    map_ids.set_size(0, -1, 1);
    player_box_lines.set_size(0, -1, 1);
    computer_scripts.set_size(0, -1, 1);
    transfers.set_size(0, -1, 1);
    player_files.set_size(0, -1, 1);
}

extern "C" int show_menu_page(int page);

extern "C" int skirmish_setup_procedure(Dialog *page, unsigned message, unsigned id, int param)
{
    GameSetup &setup = g_game_setup;
    switch (message) {
    case TOLD_USED:
        switch (id) {
        case 0xa1:
            setup.leave_script();
            break;
        case 0x109:
            setup.start_alone(page);
            return 0;
        case BY_MAP_ID: {
            int show = by_map(setup, page) ? 0 : 5;
            for (int i = 0; i < GameSetup::PLACES; i++) {
                if (setup.place_owners[i] < 0)
                    break;
                if (setup.place_owners[i])
                    box(page, GameSetup::RACES_ID + i)->set_shown(show);
            }
            break;
        }
        }
        break;
    case TOLD_OPENED:
        setup.flags = 0;
        if (!setup.fill_setup_page(page, 0)) {
            setup.flags = 0x200;
        } else {
            ((ComboList *)page->control(MAPS_ID))->select_line(0);
            setup.choose_map_alone(page, 0);
        }
        break;
    case TOLD_CLOSED:
        if (setup.flags) {
            setup.flags = 0;
            setup.game_script = 0;
            if (!start_game(&setup.game_start)) {
                setup.empty();
                show_menu_page(0);      // its map can't be read: the log says why
                break;
            }
        }
        setup.empty();
        break;
    case TOLD_COMBO_CHOSEN: {
        int line = box(page, id)->list->selection();
        if (id >= GameSetup::PLAYERS_ID
            && id < GameSetup::PLAYERS_ID + GameSetup::PLACES)
            setup.choose_place_owner(page, id - GameSetup::PLAYERS_ID, line);
        else if (id >= CHOICES_ID && id < CHOICES_ID + CHOICES)
            setup.choose_option(page, id - CHOICES_ID, line);
        else if (id == KINDS_ID)
            setup.choose_kind(page, line);
        break;
    }
    case TOLD_LINE_CHOSEN:
        if (id == MAPS_ID)
            setup.choose_map_alone(page, param);
        break;
    case WM_TIMER:
        if (setup.flags & 0x200) {
            page->message(TOLD_USED, 0xa1, 0);
            setup.flags = 0;
        }
        break;
    }
    return 1;
}

// --- the page between machines ----------------------------------------------------

extern "C" int g_turn_flags;            // bits: 0-3 the machine is 4 the host or 5 a guest;
                                        // 20 the player's name is of bytes
extern "C" ByteText g_player_name_bytes;  // that name, of bytes
extern "C" WideText g_player_name;            // and of UTF-16
extern "C" const WCHAR g_colon_text[];  // between who says it and what's said
// A line said to the players given by their bits, or to one
extern "C" int send_line_to_players(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" void send_lobby_line(const char *command);            // a line with a / before it
extern "C" void take_connection_messages();  // the connection's messages taken

enum {
    MACHINE = 0xf, MACHINE_HOST = 4, MACHINE_GUEST = 5,
    LINES_ID = 0x55c,                   // what the players say,
    LINE_ID = 0x55d,                    // and what this one is saying
    TRANSFER_ID = 0x56e,                // whether files may come,
    TRANSFER_TEXT_ID = 0x599            // and what's said of them
};

// A line the player has typed: to the others, or a command
static inline void say(Dialog *page)
{
    Text line;
    Text typed;
    page->get_wide_text(LINE_ID, &typed);
    page->set_byte_characters(LINE_ID, g_empty_text);
    if (!typed.buffer->length)
        return;
    if (g_turn_flags & TURNS_LOBBY && typed.own_char(0) == '/' && g_turn_flags & TURNS_NETWORK) {
        ByteText bytes;
        typed.to_bytes(&bytes);
        ByteText command;
        command.copy(&bytes);
        send_lobby_line(command.buffer->text);
        command.release();
        bytes.release();
        bytes.buffer = 0;
        return;
    }
    {
        ByteText bytes;
        WideText own;
        own.buffer = 0;
        if (g_turn_flags & TURNS_LOBBY) {
            bytes.copy(&g_player_name_bytes);
        } else {
            own.copy(&g_player_name);
            own.to_bytes(&bytes);
        }
        WideText name;
        bytes.to_wide(&name);
        WideText both;
        WideText whole;
        line.ref(join_wide_texts(&whole, join_wide_text_and_characters(&both, &name, g_colon_text), &typed));
        whole.release();
        whole.buffer = 0;
        both.release();
        both.buffer = 0;
        name.release();
        name.buffer = 0;
        bytes.release();
        bytes.buffer = 0;
        own.release();
    }
    send_line_to_players(line.buffer->text, 0, 0xffff);
}

int moon_host_page_chosen(int id);      // a button of the port's on the host's page (port/net/pages.cpp)

extern "C" int network_setup_procedure(Dialog *page, unsigned message, unsigned id, int param)
{
    GameSetup &setup = g_game_setup;
    if (message == TOLD_USED && moon_host_page_chosen(id))
        return 0;
    if (message == WM_KEYUP && (BYTE)param == VK_ESCAPE) {
        page->message(TOLD_USED, 0x85, 0);  // back, as its button does
        return 0;
    }
    switch (message) {
    case TOLD_USED:
        switch (id) {
        case 0x85:
            if (!setup.leave_session(page))
                return 0;
            return ~g_turn_flags >> 20 & 1;
        case 0x108:
            if (!(setup.flags & 0x100) && !(setup.flags & 0x40))
                setup.begin_countdown(page);
            return 0;
        case BY_MAP_ID:
            if (!moon_is_saves_choice(id))
                setup.switch_races_box(page);
            break;
        case TRANSFER_ID:
            if (setup.flags & 6
                && !((Button *)page->control(TRANSFER_ID))->is_checked()) {
                ((Control *)page->control(TRANSFER_TEXT_ID))->set_shown(0);
                if (!setup.stop_receiving_files(page, 1))
                    return 0;
            }
            break;
        }
        break;
    case TOLD_OPENED:
        setup.end_reason = 7;
        setup.message_buffer = (BYTE *)allocate_cleared(0x104);
        if (!setup.message_buffer) {
            setup.flags = 0x200;
            break;
        }
        setup.message_size = 0x104;
        if (page->control(LINE_ID))
            ((EditControl *)page->control(LINE_ID))->set_wrapped(1);
        if (page->control(LINES_ID))
            ((ListControl *)page->control(LINES_ID))->clear();
        setup.session_page = page;
        if ((g_turn_flags & MACHINE) == MACHINE_HOST)
            setup.make_session_page(page);
        else if ((g_turn_flags & MACHINE) == MACHINE_GUEST)
            setup.show_joined_session(page);
        break;
    case TOLD_CLOSED:
        setup.leave_page(page);
        break;
    case TOLD_COMBO_CHOSEN: {
        if (setup.flags & 0x100)
            break;
        int line = box(page, id)->list->selection();
        if ((g_turn_flags & MACHINE) == MACHINE_HOST) {
            if (moon_is_saves_choice(id))
                break;
            if (id == KINDS_ID)
                setup.host_script_changed(page, line);
            else if (id >= CHOICES_ID && id <= CHOICES_ID + CHOICES)
                setup.change_races(page, id - CHOICES_ID, line);
            else if (id >= GameSetup::PLAYERS_ID
                     && id < GameSetup::PLAYERS_ID + GameSetup::PLACES)
                setup.choose_place_box(page, id - GameSetup::PLAYERS_ID, line);
            setup.last_sent = 0;
        } else if ((g_turn_flags & MACHINE) == MACHINE_GUEST) {
            if (id < GameSetup::RACES_ID
                || id >= GameSetup::RACES_ID + GameSetup::PLACES)
                break;
            BYTE chosen[2];
            chosen[0] = (BYTE)(id - GameSetup::RACES_ID);
            chosen[1] = (BYTE)line;
            if (!setup.send_to_others(1, page, chosen))
                return 0;
            box(page, id)->select_line(setup.guest_race);
            SYSTEMTIME system;
            union {
                FILETIME file;
                __int64 value;
            } time;
            GetSystemTime(&system);
            SystemTimeToFileTime(&system, &time.file);
            setup.last_sent = time.value;
        }
        break;
    }
    case TOLD_LINE_CHOSEN:
        if (id == MAPS_ID && !moon_is_saves_choice(id))
            setup.host_map_changed(page, param);
        break;
    case TOLD_SLID:
        take_connection_messages();
        setup.tell_session_opened(page);
        break;
    case WM_TIMER:
        if (!setup.show_received_lines(page))
            break;
        if ((g_turn_flags & MACHINE) == MACHINE_GUEST) {
            if (!setup.guest_tick(page))
                return 0;
        } else if ((g_turn_flags & MACHINE) == MACHINE_HOST) {
            setup.host_tick(page);
        }
        break;
    case TOLD_PRESSED_ANYWHERE:
        if (setup.flags & 0x100)
            break;
        if ((g_turn_flags & MACHINE) != MACHINE_GUEST)
            break;
        if (id < GameSetup::PLAYERS_ID
            || id >= GameSetup::PLAYERS_ID + GameSetup::PLACES)
            break;
        if (!setup.ask_for_place(page, id - GameSetup::PLAYERS_ID))
            return 0;
        break;
    case EN_MAXTEXT:
        if (!(setup.flags & 0x100) && id == LINE_ID && param == 1)
            say(page);
        break;
    }
    return 1;
}

// --- the setup, made at the start ---------------------------------------------------

extern "C" void destruct_game_setup()
{
    g_game_setup.destruct();
}

extern "C" void construct_game_setup()
{
    g_game_setup.construct();
    atexit(destruct_game_setup);
}
