// The setup of a game between machines (src/gamesetup.h), the game's side:
// what its pages do as their time comes and things are chosen, and the
// messages the machines send each other. What carries them is behind
// src/network.h.
#include <windows.h>
#include <string.h>
#include "gamesetup.h"
#include "sessiongame.h"
#include "network.h"
#include "names.h"
#include "looks.h"
#include "stream.h"
#include "views.h"
#include "game.h"
#include "turnflags.h"
#include "controlflags.h"
#include "windowmessages.h"
#ifdef PORT
#include "../port/runtime/received.h"
#include "../port/runtime/samegame.h"
#endif

#ifdef PORT
extern "C" int __stdcall end_session(int a);    // the session left (port/net/session.cpp)
void moon_left_because(const char *why);
void moon_host_has_left();              // the page for sessions says so (port/net/pages.cpp)
#endif
extern "C" int g_turn_flags;            // bits: 0-3 what the machine is, 4 the host, 5 a guest
extern "C" PlayersArray g_session_players;  // the session's players
extern "C" int g_times_state_told;      // how often the host told the others of the state
extern "C" ByteText g_shared_empty_text;  // the empty one
extern "C" ByteText g_player_name_bytes;  // the player's name, of bytes
extern "C" WideText g_player_name;            // and of UTF-16
extern "C" int g_names_blink;           // on and off each half second, for names that blink,
extern "C" DWORD g_names_blink_time;    // and when it last changed
extern "C" int g_blink_count;           // counts to 5 for the line that blinks
extern "C" GUID g_program_id;           // the host's program's id
extern "C" int g_ticks_a_second;        // the ticks a second,
extern "C" int g_ticks_between_messages;  // and what the commands 0xad
extern "C" int g_ticks_a_turn;          // and 0xac set
extern "C" void __stdcall set_ticks_a_turn(int ticks);  // the latter's
extern "C" void __stdcall set_tick_rate(int rate);
extern "C" int __stdcall start_network_game(GameStart *start, int host);   // the game started
extern "C" int __stdcall send_line_to_players(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" int __cdecl _wcsnicmp(const WCHAR *a, const WCHAR *b, size_t count);
extern "C" const WCHAR g_wide_integer_format[];  // a number as it's written
extern "C" const WCHAR LSDAT_00770ee4[];    // how a line of another colour begins,
extern "C" const WCHAR g_waiting_player_colour[];  // and one of that
extern "C" const WCHAR g_nameless_script_title[];  // a place's name when its script has none
extern "C" const char g_multiplayer_missing_files_key[];  // the texts' keys: a guest lacks nothing,
extern "C" const char g_multiplayer_recv_status_key[];  // a file comes,
extern "C" const char g_multiplayer_no_players_key[];  // there aren't players enough,
extern "C" const char g_multiplayer_start_session_key[];  // the game starts
extern "C" const char g_interface_player_none_key[];  // a place that's free,
extern "C" const char g_multiplayer_slot_closed_key[];  // one that's closed,
extern "C" const char g_interface_races_key[];  // the races,
extern "C" const char g_exit_question_key[];  // and whether to leave
extern "C" const char g_matchmaker_open_format[];  // what the matchmaker is told: a session open,
extern "C" const char g_matchmaker_joined_format[];  // one joined,
extern "C" const char g_matchmaker_join_format[];  // and left
extern "C" const char g_file_number_format[];  // what a file's name gets if there's one already
extern "C" GUID g_session_id;           // the session's id,
extern "C" ByteText g_session_player_name;  // its name
extern "C" ByteText g_session_room_name;  // and the room's
extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, int what);
                                        // a text as the matchmaker's lines have it
extern "C" int g_frame_count;           // the time
extern "C" SessionsArray g_sessions;    // the sessions found

class SessionsArrayBase { public: static const Vftable vftable; };
SessionsArray *SessionsArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &SessionsArrayBase::vftable);
    if (elements) {
        SessionEntry *session = elements;
        for (int count = this->count; count; count--, session++) {
            session->shown_text.release();
            session->shown_text.buffer = 0;
        }
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" const char g_chat_sound_name[];  // the sound of a line come
extern "C" void __stdcall find_sent_file_ids(IdArray *ids);     // the ids of the game's files
extern "C" void __stdcall take_other_lines(WideTextArray *out);  // the lines come from others
extern "C" int __stdcall add_chat_line(ListControl *list, const WCHAR *text, int colour);


enum {
    MAPS_ID = 0x511,                    // the page's: the maps' list,
    KINDS_ID = 0x524,                   // the kinds of game's box,
    BY_MAP_ID = 0x553,                  // whether the races are the map's,
    DOWNLOAD_ID = 0x56e,                // whether files that are missing may come,
    MISSING_ID = 0x599,                 // that one is,
    LINES_ID = 0x55c                    // and what the players say
};

// The messages, by what follows the sender and the message
enum {
    SETUP_CHOICE = 1,                   // two bytes: a place and a race
    SETUP_TRANSFER = 2,                 // a file's id and the transfer's bits
    SETUP_NUMBER = 4,                   // a number; 0x10 and 0x20 too
    SETUP_STOP = 8,                     // nothing: no file is to come
    SETUP_NUMBER_10 = 0x10,
    SETUP_ALIVE = 0x20,
    SETUP_FILES = 0x40                  // the ids of the files the player has
};

// The state the host sends: what its game's bits say, besides bit 0,
enum {
    STATE_STARTS = 2,
    STATE_CANCELLED = 4,
    STATE_WAITS = 8                     // for the guests, that nothing is missing
};

// and what it says to a player after it, by its number
enum {
    SAY_COMES = 1,                      // a file comes: the transfer, its bits and the name
    SAY_SEND = 2,                       // a file is asked for, by its id
    SAY_STOP = 3,                       // a transfer isn't wanted
    SAY_COMES_AGAIN = 4,                // 1 with the id before the name
    SAY_FILES = 5                       // its files are asked for
};

static __forceinline unsigned __int64 now()
{
    SYSTEMTIME system;
    union {
        FILETIME file;
        unsigned __int64 value;
    } time;
    GetSystemTime(&system);
    SystemTimeToFileTime(&system, &time.file);
    return time.value;
}

static __forceinline ComboBox *box(Dialog *page, int id)
{
    return (ComboBox *)page->control(id);
}

static __forceinline void construct_ids(IdArray *ids)
{
    set_vftable(ids, &IdArray::vftable);
    ids->elements = 0;
    ids->grow_by = 0;
    ids->room = 0;
    ids->count = 0;
}

// Whose the transfers' number is: the machine it comes to
static __forceinline int taker(const FileTransfer *transfer)
{
    return transfer->transfer_flags & 0x100 ? g_own_player : transfer->other_player;
}

BYTE GameSetup::make_session_page(Dialog *page)
{
    if (!fill_setup_page(page, 1)) {
        flags = 0x200;
        return 0;
    }
    ((ListControl *)page->control(MAPS_ID))->select_line(0);
    if (!host_map_changed(page, 0))
        return 0;
    // The host's own files, those with a name, are the first player's
    IdArray ids;
    construct_ids(&ids);
    find_sent_file_ids(&ids);
    {
        PlayerFiles own;
        own.player = g_own_player;
        own.has_all_files = 1;
        ByteText name;
        name.copy(&g_shared_empty_text);
        for (int i = ids.count - 1; i >= 0; i--) {
            ByteText its;
            g_index.name_of_id(&its, &ids.elements[i]);
            name.ref(&its);
            its.release();
            if (name.buffer->length) {
                int index = own.file_ids.count;
                own.file_ids.set_size(index + 1, -1, 1);
                own.file_ids.elements[index] = ids.elements[i];
            }
        }
        if (own.file_ids.count) {
            int index = player_files.count;
            player_files.set_size(index + 1, -1, 1);
            PlayerFiles *its = &player_files.elements[index];
            its->player = own.player;
            its->file_ids.set_size(own.file_ids.count, -1, 1);
            GUID *to = its->file_ids.elements;
            const GUID *from = own.file_ids.elements;
            for (int count = own.file_ids.count; count; count--)
                *to++ = *from++;
        }
        flags = 0;
        last_sent = now();
        g_times_state_told = 0;
        name.release();
    }
    destruct_ids(&ids);
    return 1;
}

BYTE GameSetup::show_received_lines(Dialog *page)
{
    if ((g_turn_flags & 0x400000) && end_reason == 6) {
        end_reason = -1;
    } else if ((flags & 0x200) || ((flags & 0x400) && answer != -1)) {
        end_reason = 6;
    } else {
        if (flags & 0x40)
            return 0;
        if (flags & 0x400)
            return 0;
        WideTextArray lines;
        set_vftable(&lines, &WideTextArrayBase::vftable);
        lines.elements = 0;
        lines.grow_by = 0;
        lines.room = 0;
        lines.count = 0;
        take_other_lines(&lines);
        if (lines.count) {
            ListControl *list = (ListControl *)page->control(LINES_ID);
            for (int i = 0; i < lines.count; i++)
                add_chat_line(list, lines.elements[i].buffer->text, 1);
            if (list->texts.count)
                list->scroll_to_line(list->texts.count - 1);
            if (flags & 0x100) {
                Sound *sound = load_sound(g_chat_sound_name);
                if (sound) {
                    play_sound(sound);
                    sound->release_reference();
                }
            }
        }
        lines.destruct();
        return 1;
    }
    page->message(TOLD_USED, 0x85, 0);
    return 0;
}

BYTE GameSetup::guest_tick(Dialog *page)
{
    if (now() - g_host_last_heard > 450000000) {    // 45 seconds
        now();
        now();
        now();
        lose(6);
        now();
        page->message(TOLD_USED, 0x85, 0);
        return 0;
    }
    if (now() - last_sent >= 30000000) {            // 3 seconds
        if (!send_to_others(SETUP_ALIVE, page, &missing_kind))
            return 0;
        last_sent = now();
    }
    return read_guest_messages(page) != 0;
}

BYTE GameSetup::host_tick(Dialog *page)
{
    WaitForSingleObject(g_turns_mutex, INFINITE);
    int changed = read_host_messages(page);
    if (flags & 0x40) {
        page->close(-1);
        return 1;
    }
    int told = 0;
    if (now() - last_sent >= 50000000 || changed || g_players_changed) {  // 5 seconds
        last_sent = now();
        send_state(page, (flags & 0x100 | 0xc0) >> 6, 0);
        g_times_state_told++;
        told = 1;
    }
    show_host_places(page, told);
    g_players_changed = 0;
    if (!(flags & 0x40))
        ReleaseSemaphore(g_turns_mutex, 1, 0);
    return 1;
}

// The transfers of a kind given up, and the bits that say one is sent
static __forceinline void give_up(GameSetup *setup, DWORD kinds)
{
    FileTransferArray &transfers = setup->transfers;
    for (int i = transfers.count - 1; i >= 0; i--) {
        FileTransfer *transfer = &transfers.elements[i];
        if (transfer->transfer_flags & kinds) {
            give_up_transfer(transfer->transfer_number, taker(transfer));
            transfers.remove_at(i);
        }
    }
    int sent = 0;
    while (sent < transfers.count && !(transfers.elements[sent].transfer_flags & 0x100))
        sent++;
    if (sent >= transfers.count)
        setup->flags = setup->flags & ~8 | 0x10;
}

#ifdef PORT
// Who was ready was so for another game: the original's host can start before they've looked at this one
static void ask_again_who_is_ready()
{
    for (int i = 1; i < g_session_players.count; i++)
        g_session_players.elements[i].player_flags &= ~2;
}
#endif

BYTE GameSetup::host_map_changed(Dialog *page, int line)
{
    int races[PLACES + 1];
    int i;
    for (i = 0; i < g_session_players.count; i++) {
        int place = 0;
        while (place < PLACES && place_numbers[place] != g_session_players.elements[i].number)
            place++;
        races[i] = place < PLACES && place_owners[place] == 0x100
                       ? box(page, RACES_ID + place)->list->selection() : 0;
    }
    choose_map(page, line);
    give_up(this, 6);
#ifdef PORT
    ask_again_who_is_ready();
#endif
    memset(place_numbers, 0, sizeof place_numbers);
    for (i = 0; i < g_session_players.count && place_owners[i] != -1; i++) {
        place_owners[i] = 0x100;
        place_numbers[i] = g_session_players.elements[i].number;
        box(page, RACES_ID + i)->select_line(races[i]);
    }
    last_sent = 0;
    return 1;
}

BYTE GameSetup::host_script_changed(Dialog *page, int line)
{
    choose_kind(page, line);
    give_up(this, 1);
#ifdef PORT
    ask_again_who_is_ready();
#endif
    return 1;
}

BYTE GameSetup::change_races(Dialog *page, int id, int line)
{
    int i;
    choose_option(page, id, line);
    if (call_script_event(game_script, 9)) {
        for (i = 0; i < PLACES; i++)
            if (place_owners[i] >= 0x100
                && g_session_players.elements[place_owners[i] - 0x100].number != g_own_player)
                box(page, RACES_ID + i)->enable(0);
    }
    int by_map = game_script && !call_script_event(game_script, 9);
    int show = ((Button *)page->control(BY_MAP_ID))->is_checked() && by_map ? 0 : 5;
    int start = 0;
    for (i = 0; i < PLACES && place_owners[i] >= 0; i++, start++) {
        if (by_map) {
            while (!(chosen_map.header.starting_points[start].start_flags & 1))
                start++;
            box(page, PLAYERS_ID + i)
                ->select_line(chosen_map.header.starting_points[start].start_flags >> 2 & 3);
        }
        if (show == 0 || place_owners[i] > 1 && place_owners[i] <= 0x100)
            box(page, RACES_ID + i)->set_shown(show);
    }
    return 1;
}

BYTE GameSetup::ask_for_place(Dialog *page, int place)
{
    if (place_owners[place] == 0) {
        int own = 0;
        while (own < g_session_players.count && g_session_players.elements[own].number != g_own_player)
            own++;
        int was = 0;
        while (was < PLACES && place_owners[was] != -1 && place_owners[was] != own + 0x100)
            was++;
        int race = 0;
        if (was < PLACES && place_owners[was] != -1 && was >= 0)
            race = box(page, RACES_ID + was)->list->selection();
        BYTE choice[2];
        choice[0] = place;
        choice[1] = race;
        if (!send_to_others(SETUP_CHOICE, page, choice))
            return 0;
        last_sent = now();
    }
    return 1;
}

BYTE GameSetup::switch_races_box(Dialog *page)
{
    if ((g_turn_flags & 0xf) == 4) {
        int show = ready(page) ? 0 : 5;
        for (int i = 0; i < PLACES && place_owners[i] != -1; i++)
            if (place_owners[i] > 1)
                box(page, RACES_ID + i)->set_shown(show);
        last_sent = 0;
    } else if ((g_turn_flags & 0xf) == 5) {
        // A guest can't: it's as it was
        int on = ((Button *)page->control(BY_MAP_ID))->is_checked();
        ((Button *)page->control(BY_MAP_ID))->set_checked(on == 0);
    }
    return 1;
}

BYTE GameSetup::stop_receiving_files(Dialog *page, int tell)
{
    for (int i = 0; i < transfers.count; i++) {
        if (transfers.elements[i].transfer_flags & 0x200) {
            give_up_transfer(transfers.elements[i].transfer_number, g_session_players.elements[0].number);
            ByteText name;
            delete_file_called(g_index.name_of_id(&name, &transfers.elements[i].file_id)
                             ->buffer->text);
            name.release();
            transfers.remove_at(i);
            i--;
        }
    }
    if (tell && !send_to_others(SETUP_STOP, page, 0))
        return 0;
    flags &= ~6;
    return 1;
}

void GameSetup::stop_sending_to(int player)
{
    for (int i = transfers.count - 1; i >= 0; i--) {
        FileTransfer *transfer = &transfers.elements[i];
        if ((transfer->transfer_flags & 0x100) && transfer->other_player == player) {
            give_up_transfer(transfer->transfer_number, g_own_player);
            transfers.remove_at(i);
        }
    }
    if (transfers.count == 0 && (flags & 8))
        flags &= ~8;
    flags = 0x10;
}

void GameSetup::file_coming(int player, int transfer)
{
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *its = &transfers.elements[i];
        if (its->other_player != player || !(its->transfer_flags & 0x200))
            continue;
        if (its->transfer_state == 0) {
            await_file(transfer, player, 0);
            transfers.elements[i].transfer_number = transfer;
            transfers.elements[i].transfer_state = 1;
        } else if (its->transfer_state == 1 || its->transfer_state == 2) {
            give_up_transfer(its->transfer_number, its->other_player);
            await_file(transfer, player, 0);
            transfers.elements[i].transfer_number = transfer;
            transfers.remove_at(i);
        }
        return;
    }
}

void GameSetup::stop_sending_file(int player)
{
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *transfer = &transfers.elements[i];
        if (transfer->other_player == player && (transfer->transfer_flags & 0x100)
            && (transfer->transfer_state == 1 || transfer->transfer_state == 3)) {
            transfer->transfer_state = 2;
            begin_transfer(transfers.elements[i].transfer_number);
            return;
        }
    }
}

int GameSetup::send_to_others(int message, Dialog *page, const void *data)
{
    unsigned char *bytes = 0;
    int size = 0;
    BufferStream *memory = (BufferStream *)allocate_cleared(sizeof(BufferStream));
    if (memory) {
        size = 0;
        bytes = 0;
        memory = memory->construct_opened(&bytes, &size, 0x6002, -1, 0);
    }
    ObjectStream stream;
    stream.construct_on(memory);
    int sender = g_own_player;
    stream.write(&sender, 4);
    int kind = message;
    stream.write(&kind, 4);
    DWORD value;
    switch (message) {
    case SETUP_CHOICE: {
        BYTE one = ((const BYTE *)data)[0];
        stream.write(&one, 1);
        one = ((const BYTE *)data)[1];
        stream.write(&one, 1);
        break;
    }
    case SETUP_TRANSFER:
        stream.write(data, sizeof(GUID));
        value = ((const FileTransfer *)data)->transfer_flags & 0x9f;
        stream.write(&value, 4);
        break;
    case SETUP_NUMBER:
    case SETUP_NUMBER_10:
    case SETUP_ALIVE:
        value = *(const DWORD *)data;
        stream.write(&value, 4);
        break;
    case SETUP_FILES: {
        ByteText name;
        name.copy(&g_shared_empty_text);
        IdArray ids;
        construct_ids(&ids);
        find_sent_file_ids(&ids);
        for (int i = ids.count - 1; i >= 0; i--) {
            ByteText its;
            g_index.name_of_id(&its, &ids.elements[i]);
            name.ref(&its);
            its.release();
            if (!name.buffer->length) {
                int move = ids.count - i - 1;
                if (move)
                    memcpy(&ids.elements[i], &ids.elements[i + 1], move * sizeof(GUID));
                ids.count--;
            }
        }
        value = ids.count;
        stream.write(&value, 4);
        for (int j = 0; j < ids.count; j++)
            stream.write(&ids.elements[j], sizeof(GUID));
        destruct_ids(&ids);
        name.release();
        break;
    }
    }
    stream.own_finish();
    if (bytes) {
        if (!::send_to_others(bytes, size)) {
            deallocate(bytes);
            lose(6);
            page->message(TOLD_USED, 0x85, 0);
            if (transfer_window) {
                transfer_window->close(-1);
                transfer_window = 0;
            }
            stream.destruct_called();
            return 0;
        }
        deallocate(bytes);
    }
    stream.destruct_called();
    return 1;
}

// What the connection says of a transfer (called back by it): the host's
// page or a guest's is told
extern "C" int __stdcall tell_transfer_progress(int transfer, int player, int over)
{
    switch (g_turn_flags & 0xf) {
    case 4:
        g_game_setup.host_transfer_told(transfer, player, over);
        break;
    case 5:
        g_game_setup.guest_transfer_told(transfer, player, over);
        break;
    }
    return 0;
}

// --- the transfers ------------------------------------------------------------

enum {
    TRANSFER_KIND = 0x9f,               // 1 the game's kind, 2 the map, 4 its .lnd, 8 a computer
                                        // player's script, 0x10 what a guest has and the host lacks
    TRANSFER_SENT = 0x100,
    TRANSFER_COMES = 0x200
};

// A file's id is the index's name for it
static __forceinline void remove_file(const GUID *id)
{
    ByteText path;
    delete_file_called(g_index.name_of_id(&path, id)->buffer->text);
    path.release();
}

// The title the index has for a file, or 0. The index holds it too
static __forceinline const char *title_of(const GUID *id)
{
    ByteText path;
    const char *file = g_index.name_of_id(&path, id)->buffer->text;
    IndexRecord entry;
    entry.construct();
    const char *title;
    if (!g_index.find_file(file, &entry)) {
        title = 0;
        entry.destruct();
    } else {
        title = entry.entry_name.buffer->text;
        entry.destruct();
    }
    path.release();
    return title;
}

// A file as it's shown: its title in the player's language, or its name
static __forceinline void show_name(WideText *out, ByteText *key, const GUID *id,
                                    const ByteText *path)
{
    key->assign(title_of(id));
    if (key->buffer->length == 0) {
        WideText wide;
        path->to_wide(&wide);
        out->ref(&wide);
        wide.release();
    } else {
        look_up_text(out, key->buffer->text);
    }
}

int GameSetup::host_transfer_told(int number, int player, int over)
{
    int i = 0;
    if (player == g_own_player) {
        while (i < transfers.count && (transfers.elements[i].transfer_number != number
                                       || !(transfers.elements[i].transfer_flags & TRANSFER_SENT)))
            i++;
        if (i < transfers.count) {
            if (!over) {
                // It can be sent: it's asked for by the player's index
                FileTransfer *transfer = &transfers.elements[i];
                int index = 0;
                while (index < g_session_players.count
                       && g_session_players.elements[index].number != transfer->other_player)
                    index++;
                if (index < g_session_players.count) {
                    transfer->transfer_number = send_file_to_player(&transfer->file_id, index);
                    transfers.elements[i].transfer_state = 3;
                }
            } else {
                transfers.remove_at(i);
                if (!transfers.any(TRANSFER_SENT))
                    flags &= ~8;
            }
        }
    } else {
        while (i < transfers.count && (transfers.elements[i].transfer_number != number
                                       || transfers.elements[i].other_player != player))
            i++;
        if (i < transfers.count) {
            if ((transfers.elements[i].transfer_flags & TRANSFER_COMES) && !over)
                remove_file(&transfers.elements[i].file_id);
            transfers.remove_at(i);
            if (!transfers.any(TRANSFER_COMES))
                flags &= ~4;
        }
    }
    flags |= 0x10;
    return 1;
}

int GameSetup::guest_transfer_told(int number, int player, int over)
{
    int i = 0;
    while (i < transfers.count && transfers.elements[i].transfer_number != number)
        i++;
    if (i >= transfers.count)
        return 1;
    if (player == g_own_player) {
        if (over) {
            transfers.remove_at(i);
            flags &= ~8;
        }
        return 1;
    }
    FileTransfer *transfer = &transfers.elements[i];
    if (!over) {
        remove_file(&transfer->file_id);
    } else if ((transfer->transfer_flags & TRANSFER_KIND) == 8) {
        // A computer player's script: it has a title now
        for (int j = 0; j < computer_scripts.count; j++) {
            if (memcmp(&computer_scripts.elements[j], &transfer->file_id, sizeof(GUID)))
                continue;
            ByteText path;
            path.copy(&g_shared_empty_text);
            ByteText key;
            key.copy(&g_shared_empty_text);
            WideText name;
            name.buffer = 0;
            name.init();
            ByteText its;
            g_index.name_of_id(&its, &computer_scripts.elements[j]);
            path.ref(&its);
            its.release();
            if (path.buffer->length) {
                show_name(&name, &key, &computer_scripts.elements[j], &path);
                player_box_lines.elements[j + 3].ref(&name);
            }
            name.release();
            key.release();
            path.release();
            break;
        }
    }
    flags = flags & ~4 | 0x1010;
    transfers.remove_at(i);
    return 1;
}

void GameSetup::send_file(Dialog *page, int player, int index, GUID *id, DWORD bits)
{
    int i = 0;
    while (i < transfers.count && (transfers.elements[i].other_player != player
                                   || !(transfers.elements[i].transfer_flags & TRANSFER_SENT)))
        i++;
    if (i < transfers.count)
        return;
    FileTransfer transfer;
    transfer.other_player = player;
    transfer.transfer_state = 1;
    transfer.file_id = *id;
    transfer.times_stopped = 0;
    transfer.times_asked = 0;
    transfer.transfer_flags = bits | TRANSFER_SENT;
    ByteText path;
    g_index.name_of_id(&path, id);
    // One held in an archive: the archive goes
    ByteText other;
    g_index.name_of_file(&other, path.buffer->text);
    const GUID *its = &file_id(other.buffer->text, false);
    other.release();
    path.release();
    GUID found = *its;
    if (memcmp(&found, &g_no_guid, sizeof found)) {
        *id = found;
        transfer.transfer_flags |= 0x80;
    }
    transfer.transfer_number = send_file_to_player(id, index);
    transfers.add(transfer);
    flags |= 8;
}

void GameSetup::ask_for_host_missing_files()
{
    if (flags & 4)
        return;
    ByteText name;
    name.copy(&g_shared_empty_text);
    for (int i = 0; i < player_files.count; i++) {
        PlayerFiles *its = &player_files.elements[i];
        if (its->has_all_files)
            continue;
        int j = 0;
        while (j < transfers.count && transfers.elements[j].other_player != its->player)
            j++;
        if (j < transfers.count)
            break;
        j = 0;
        while (j < g_session_players.count && g_session_players.elements[j].number != its->player)
            j++;
        if (j >= g_session_players.count)
            break;
        for (j = 0; j < player_files.elements[i].file_ids.count; j++) {
            ByteText path;
            g_index.name_of_id(&path, &player_files.elements[i].file_ids.elements[j]);
            name.ref(&path);
            path.release();
            if (name.buffer->length == 0) {
                FileTransfer transfer;
                transfer.other_player = player_files.elements[i].player;
                transfer.file_id = player_files.elements[i].file_ids.elements[j];
                transfer.transfer_number = 0;
                transfer.times_stopped = 0;
                transfer.times_asked = 0;
                transfer.transfer_state = 0;
                transfer.transfer_flags = TRANSFER_COMES | 0x10;
                transfers.add(transfer);
                flags |= 4;
                break;
            }
        }
        if (j >= player_files.elements[i].file_ids.count)
            player_files.elements[i].has_all_files = 1;
    }
    name.release();
}

void GameSetup::show_file_coming(Dialog *page)
{
    WideText text;
    text.buffer = 0;
    text.init();
    look_up_text(&text, g_multiplayer_recv_status_key);
    for (int i = 0; i < transfers.count; i++) {
        DWORD bits = transfers.elements[i].transfer_flags;
        if (!(bits & TRANSFER_COMES))
            continue;
        switch (bits & TRANSFER_KIND) {
        case 1:
            page->set_wide_text(KINDS_ID, &text);
            break;
        case 2:
        case 4:
            page->set_wide_text(MAPS_ID, &text);
            break;
        }
        g_blink_count++;
        if (g_blink_count % 5 == 0) {
            g_blink_count = 0;
            Control *line = (Control *)page->control(MISSING_ID);
            box(page, MISSING_ID)->set_shown(~line->control_flags & CONTROL_HIDDEN ? 0 : 5);
        }
    }
    text.release();
}

// A control's text that doesn't fit gets a tip that shows all of it
extern "C" void __stdcall add_tip_for_cut_text(TextControl *control, const WideText *text)
{
    RECT rect = { 0, 0, 0, 0 };
    if (control->tip)
        control->tip->close_tip();
    if (text->buffer->length == 0)
        return;
    rect = control->screen_place;
    SIZE size = measure_text(text->buffer->text, 0, g_looks[2]->found_font_let_go(0), -1,
                             0);
    if (rect.right - rect.left < size.cx) {
        ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
        if (tip)
            tip = tip->construct();
        tip->make_tip(text->buffer->text, &rect, 1, 0, 0, 0);
        control->set_tip(tip);
    }
}

// --- the players' places --------------------------------------------------------

void GameSetup::choice_received(Dialog *page, int player, int place, int race)
{
    int i;
    for (i = 0; i < PLACES; i++) {
        if (place_numbers[i] == player) {
            place_numbers[i] = 0;
            place_owners[i] = 0;
        }
    }
    if (place < 0)
        return;
    if (place_owners[place] != 0) {
        place = 0;
        while (place_owners[place] != 0)
            if (++place >= PLACES)
                return;
    }
    if (place >= PLACES)
        return;
    i = 0;
    while (i < g_session_players.count && g_session_players.elements[i].number != player)
        i++;
    if (i >= g_session_players.count || place_numbers[place])
        return;
    place_numbers[place] = player;
    place_owners[place] = 0x100;
    int show = 5;
    if (!game_script || call_script_event(game_script, 9))
        box(page, RACES_ID + place)->select_line(race);
    else if (((Button *)page->control(BY_MAP_ID))->is_checked())
        show = 0;
    box(page, RACES_ID + place)->set_shown(show);
}

void GameSetup::show_places(Dialog *page, int missing)
{
    int i;
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if ((missing & 7) || !game_script) {
#ifdef PORT                                 // all of them, not the first 15 bytes
        memset(place_owners, -1, sizeof place_owners);
#else
        memset(place_owners, -1, PLACES);   // (of its 60 bytes)
#endif
        for (i = 0; i < PLACES; i++) {
            box(page, RACES_ID + i)->set_shown(0);
            box(page, PLAYERS_ID + i)->set_shown(0);
        }
        return;
    }
    for (i = 0; i < PLACES; i++) {
        ComboBox *race = box(page, RACES_ID + i);
        int who = place_owners[i];
        if (who == 0) {
            page->set_wide_text(PLAYERS_ID + i, &player_box_lines.elements[0]);
            race->set_shown(0);
        } else if (who == 1) {
            page->set_wide_text(PLAYERS_ID + i, &player_box_lines.elements[1]);
            race->set_shown(0);
        } else if (who == -1) {
            box(page, PLAYERS_ID + i)->set_shown(0);
            race->set_shown(0);
        } else if (who < 0x100) {
            if (player_box_lines.elements[who + 1].buffer->length) {
                page->set_wide_text(PLAYERS_ID + i, &player_box_lines.elements[who + 1]);
            } else {
                WideText name;
                name.buffer = 0;
                name.make(g_nameless_script_title);
                page->set_wide_text(PLAYERS_ID + i, &name);
                name.release();
            }
            race->set_shown(show);
            race->enable(0);
        } else if (who - 0x100 >= g_session_players.count) {
            place_owners[i] = 0;
            page->set_wide_text(PLAYERS_ID + i, &player_box_lines.elements[0]);
            race->set_shown(0);
        } else {
            page->set_byte_text(PLAYERS_ID + i, &g_session_players.elements[who - 0x100].name);
            race->set_shown(show);
            if (g_session_players.elements[place_owners[i] - 0x100].number == g_own_player) {
                race->enable(open);
                guest_race = race->list->selection();
            } else {
                race->enable(0);
            }
        }
    }
}

// The first line but the two of a place's box: the player's own name. The line
// is put in out of line, or not (called)
static __forceinline void show_own(ComboBox *who, int called)
{
    ByteText bytes;
    ByteText made;
    WideText text;
    const ByteText *its;
    bytes.buffer = 0;
    made.buffer = 0;
    text.buffer = 0;
    if (g_turn_flags & TURNS_LOBBY) {
        bytes.copy(&g_player_name_bytes);
        its = &bytes;
    } else {
        text.copy(&g_player_name);
        its = text.to_bytes(&made);
    }
    ByteText name;
    name.buffer = 0;
    name.make(its->buffer->text);
    WideText wide;
    name.to_wide(&wide);
    WideText held;
    held.copy(&wide);
    if (called)
        who->list->insert_called(2, held.buffer->text, 0);
    else
        who->list->add_line(2, held.buffer->text, 0);
    held.release();
    wide.release();
    name.release();
    made.release();
    text.release();
    bytes.release();
}

int GameSetup::show_host_places(Dialog *page, int now)
{
    if (GetTickCount() - g_names_blink_time <= 500) {
        if (!now)
            return 1;
    } else {
        g_names_blink = g_names_blink == 0;
        g_names_blink_time = GetTickCount();
    }
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if (((ListControl *)page->control(MAPS_ID))->selection() < 0)
        return 1;
    for (int i = 0; i < PLACES; i++) {
        ComboBox *who = box(page, PLAYERS_ID + i);
        ComboBox *race = box(page, RACES_ID + i);
        if (~who->list->control_flags & CONTROL_HIDDEN)
            continue;
        if (place_owners[i] == -1) {
            who->set_shown(0);
            race->set_shown(0);
        } else if (place_owners[i] == 0 || place_owners[i] == 1) {
            who->list->remove_line(2);
            show_own(who, 1);
            who->select_line(place_owners[i]);
            race->set_shown(0);
        } else if (place_owners[i] == 0x100) {
            int player = 0;
            while (player < g_session_players.count
                   && g_session_players.elements[player].number != place_numbers[i])
                player++;
            // Its name blinks until it's ready, or as a file goes to it
            int waits = g_session_players.elements[player].player_flags != 7;
            if (flags & 0xc) {
                for (int j = 0; j < transfers.count; j++) {
                    if (transfers.elements[j].other_player == place_numbers[i]) {
                        waits = g_names_blink;
                        break;
                    }
                }
            }
            WideText shown;
            shown.copy(&who->list->texts.elements[2]);
            const WCHAR *said = shown.buffer->text;         // the window has it still
            shown.release();
            int plain = _wcsnicmp(said, LSDAT_00770ee4, 3) == 0;
            who->list->remove_line(2);
            WideText its;
            g_session_players.elements[player].name.to_wide(&its);
            WideText name;
            name.copy(&its);
            if (plain ? waits || g_names_blink : waits && g_names_blink) {
                WideText colour;
                colour.buffer = 0;
                colour.make(g_waiting_player_colour);
                WideText both;
                who->list->add_line(
                    2, join_wide_texts(&both, &colour, &name)->buffer->text, 0);
                both.release();
                colour.release();
            } else {
                who->list->add_line(2, name.buffer->text, 0);
            }
            name.release();
            its.release();
            who->select_line(2);
            race->set_shown(show);
            race->enable(place_numbers[i] == g_own_player ? open : 0);
        } else {
            who->list->remove_line(2);
            show_own(who, 0);
            who->select_line(place_owners[i] + 1);
            race->set_shown(show);
            race->enable(open);
        }
    }
    return 1;
}

void ListControl::insert_called(int index, const WCHAR *text, int colour)
{
    insert(index, text, colour);
}

// --- the state the host sends -----------------------------------------------------

// What's sent, as a record on the stack
struct SessionGame : public SessionSettings {
    __forceinline SessionGame()
    {
        construct_ids(&file_ids);
        choices = 0;
        choices_size = 0;
        session_state = 0;
        memset(players_values, 0, sizeof players_values);
        memset(chosen_races, 0, sizeof chosen_races);
        file_ids.set_size(0, -1, 1);
    }
    __forceinline ~SessionGame()
    {
        if (choices) {
            deallocate(choices);
            choices = 0;
        }
        file_ids.set_size(0, -1, 1);
        destruct_ids(&file_ids);
    }
};

// A stream over bytes in memory: read from them, or written to bytes of its own
struct __declspec(novtable) MemoryStream : public ObjectStream {
    __forceinline MemoryStream(unsigned char **bytes, int *size, unsigned mode)
    {
        BufferStream *memory = (BufferStream *)allocate_cleared(sizeof(BufferStream));
        if (memory)
            memory = memory->construct_opened(bytes, size, mode, -1, 0);
        construct_on(memory);
    }
    __forceinline ~MemoryStream() { destruct_called(); }
};

enum { READ_BYTES = 0x6001, WRITE_BYTES = 0x6002 };

// A name, empty at first and let go of at the end
struct EmptyName : public ByteText {
    __forceinline EmptyName() { copy(&g_shared_empty_text); }
    __forceinline ~EmptyName() { release(); }
};

static __forceinline void add_text(WideTextArrayInUse *texts, const WideText *text)
{
    WideText held;
    held.copy(text);
    int index = texts->count;
    texts->set_size(index + 1, -1, 1);
    texts->elements[index].ref(&held);
    held.release();
}

static __forceinline void add_id(IdArray *ids, const GUID &id)
{
    int index = ids->count;
    ids->set_size(index + 1, -1, 1);
    ids->elements[index] = id;
}

static __forceinline void write_number(ObjectStream *stream, int value)
{
    stream->write(&value, 4);
}

static __forceinline void write_text(ObjectStream *stream, const char *text)
{
    int length = text ? strlen(text) : 0;
    write_number(stream, length);
    if (length)
        stream->write(text, length);
}

// A file's name, without its directory and what follows a point
static __forceinline void write_name(ObjectStream *stream, ByteText *name, const GUID *id)
{
    ByteText path;
    g_index.name_of_id(&path, id);
    name->ref(&path);
    path.release();
    ByteText part;
    name->ref(name->right(&part, name->buffer->length - name->find_last('\\', -1) - 1));
    part.release();
    ByteText first;
    name->ref(name->left(&first, name->find('.', -1)));
    first.release();
    write_text(stream, name->buffer->text);
}

__forceinline int GameSetup::receive()
{
    int size;
    while ((size = next_setup_message(message_buffer, message_size)) != 0) {
        if (size <= message_size)
            break;
        deallocate(message_buffer);
        if (size < message_size + 0x104)
            size = message_size + 0x104;
        message_size = size;
        message_buffer = (BYTE *)allocate_cleared(size);
    }
#ifdef PORT                                 // (as if the session were lost)
    if (size && !moon_host_state_is_good(message_buffer, size, flags & 1 ? -1 : computer_scripts.count))
        return 0;
#endif
    return size;
}

// Where a player is among them, or how many there are
static __forceinline int player_index(int player)
{
    int i = 0;
    while (i < g_session_players.count && g_session_players.elements[i].number != player)
        i++;
    return i;
}

void GameSetup::fill_session_game(SessionSettings *game, Dialog *page)
{
    int i;
    if (game_script && (int)game_script->script.loaded->variables_size > 0) {
        int size = game_script->script.loaded->variables_size;
        game->choices_size = size;
        game->choices = (BYTE *)allocate_cleared(size);
        memcpy(game->choices, game_script->variables(), game_script->script.loaded->variables_size);
    } else {
        game->choices = 0;
        game->choices_size = 0;
    }
    game->session_state = 0;
    if (((Button *)page->control(BY_MAP_ID))->is_checked())
        game->session_state |= 1;
    for (i = 0; i < PLACES; i++)
        game->chosen_races[i] = box(page, RACES_ID + i)->list->chosen_line();
    GUID kind = g_no_guid;
    GUID map = g_no_guid;
    GUID land = g_no_guid;
    game->file_ids.set_size(0, -1, 1);
    int line = box(page, KINDS_ID)->list->selection();
    if (line >= 0) {
        kind = kind_ids.elements[line];
        ListControl *maps = (ListControl *)page->control(MAPS_ID);
        if (maps->selection() >= 0) {
            map = map_ids.elements[maps->selected_line];
            land = chosen_map.header.land_id;
        }
    }
    add_id(&game->file_ids, kind);
    add_id(&game->file_ids, map);
    add_id(&game->file_ids, land);
    game->computer_script_count = computer_scripts.count;
    for (i = 0; i < computer_scripts.count; i++)
        add_id(&game->file_ids, computer_scripts.elements[i]);
    // And the files the players have that the host has now too
#ifdef PORT                                 // (nobody gets them, so nobody lacks them)
    if (!moon_sends_files)
        return;
#endif
    for (i = 0; i < player_files.count; i++) {
        if (!player_files.elements[i].has_all_files)
            continue;
        // looked for among those there were before this player's: two of its
        // own that are the same are both added
        int before = game->file_ids.count;
        for (int j = 0; j < player_files.elements[i].file_ids.count; j++) {
            const GUID *id = &player_files.elements[i].file_ids.elements[j];
            int k = 0;
            while (k < before && memcmp(&game->file_ids.elements[k], id, sizeof *id))
                k++;
            if (k >= before)
                add_id(&game->file_ids, *id);
        }
    }
}

// The bits of what's sent
enum {
    SEND_NOW = 2,                       // or only made
    SEND_NO_NEW = 4                     // a player without a place is put out
};

// What's said of each transfer: a file that comes, one that's to be sent or stopped
static __forceinline void say_transfers(GameSetup *setup, MemoryStream &stream, ByteText &name)
{
    int i;
    for (i = 0; i < setup->transfers.count; i++) {
        FileTransfer *transfer = &setup->transfers.elements[i];
        if (transfer->transfer_state == 2)
            continue;
        if (transfer->transfer_flags & TRANSFER_SENT) {
            if (transfer->transfer_state == 1) {
                write_number(&stream, transfer->other_player);
                write_number(&stream, SAY_COMES);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                write_number(&stream,
                    (int)(setup->transfers.elements[i].transfer_flags & TRANSFER_KIND));
                write_name(&stream, &name, &setup->transfers.elements[i].file_id);
            } else if (transfer->transfer_state == 3) {
                write_number(&stream, transfer->other_player);
                write_number(&stream, SAY_COMES_AGAIN);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                write_number(&stream,
                    (int)(setup->transfers.elements[i].transfer_flags & TRANSFER_KIND));
                stream.write(&setup->transfers.elements[i].file_id, sizeof(GUID));
                write_name(&stream, &name, &setup->transfers.elements[i].file_id);
            }
        } else if (transfer->transfer_flags & TRANSFER_COMES) {
            write_number(&stream, transfer->other_player);
            if (setup->transfers.elements[i].transfer_state == 0) {
                write_number(&stream, SAY_SEND);
                stream.write(&setup->transfers.elements[i].file_id, sizeof(GUID));
            } else if (setup->transfers.elements[i].transfer_state == 1) {
                write_number(&stream, SAY_STOP);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                setup->transfers.elements[i].transfer_state = 2;
            }
        }
    }
}

// The transfers with those that left given up
static __forceinline void give_up_transfers(GameSetup *setup)
{
    int i;
    for (i = setup->transfers.count - 1; i >= 0; i--) {
        if (player_index(setup->transfers.elements[i].other_player) >= g_session_players.count) {
            give_up_transfer(setup->transfers.elements[i].transfer_number,
                taker(&setup->transfers.elements[i]));
            setup->transfers.remove_at(i);
        }
    }
}

// The files of those that left dropped
static __forceinline void drop_files_of_gone(GameSetup *setup)
{
    int i;
    for (i = setup->player_files.count - 1; i >= 0; i--) {
        if (player_index(setup->player_files.elements[i].player) >= g_session_players.count) {
            int move = setup->player_files.count - i - 1;
            setup->player_files.elements[i].file_ids.destruct();
            if (move)
                memcpy(&setup->player_files.elements[i], &setup->player_files.elements[i + 1],
                       move * sizeof *setup->player_files.elements);
            setup->player_files.count--;
        }
    }
}

// Those not heard of for 45 seconds
static __forceinline void drop_silent(GameSetup *setup)
{
    int i, j;
    for (i = 1; i < g_session_players.count; i++) {
        if (now() - g_session_players.elements[i].last_heard > 450000000) {
            for (j = 0; j < GameSetup::PLACES; j++) {
                if (setup->place_numbers[j] == g_session_players.elements[i].number) {
                    setup->place_numbers[j] = 0;
                    setup->place_owners[j] = 0;
                }
            }
            put_player_out(i);
            i--;
        }
    }
}

// Each player is in one place, and none but those there are
static __forceinline void match_places(GameSetup *setup, Dialog *page, DWORD what)
{
    int i, j;
    for (i = 0; i < g_session_players.count; i++) {
        int found = 0;
        for (j = 0; j < GameSetup::PLACES; j++) {
            if (setup->place_numbers[j] == g_session_players.elements[i].number) {
                if (found) {
                    setup->place_owners[j] = 0;
                    setup->place_numbers[j] = 0;
                } else {
                    found = 1;
                }
            }
        }
        if (found)
            continue;
        if (what & SEND_NO_NEW) {
            put_player_out(i);
            i--;
            continue;
        }
        for (j = 0; j < GameSetup::PLACES; j++) {
            if (setup->place_owners[j] == 0) {
                setup->place_owners[j] = 0x100;
                setup->place_numbers[j] = g_session_players.elements[i].number;
                if (!setup->game_script || call_script_event(setup->game_script, 9))
                    box(page, setup->RACES_ID + j)->select_line(0);
                break;
            }
        }
    }
    for (j = 0; j < GameSetup::PLACES; j++) {
        if (setup->place_numbers[j] == 0) {
            if (setup->place_owners[j] == 0x100)
                setup->place_owners[j] = 0;
        } else if (player_index(setup->place_numbers[j]) >= g_session_players.count) {
            setup->place_numbers[j] = 0;
            setup->place_owners[j] = 0;
        } else if (setup->place_owners[j] != 0x100) {
            setup->place_owners[j] = 0x100;
        }
    }
}

// The places as the others are told them: a player's by where its name comes in the list
// that follows, what else there is by its number
static __forceinline void number_places(GameSetup *setup, SessionGame &game)
{
    int i, j;
    int order[GameSetup::PLACES + 1];
    int count = 0;
    for (i = 0; i < g_session_players.count; i++) {
        for (j = 0; j < GameSetup::PLACES; j++) {
            if (setup->place_owners[j] == 0x100
                && setup->place_numbers[j] == g_session_players.elements[i].number) {
                order[count++] = setup->place_numbers[j];
                break;
            }
        }
    }
    order[count] = 0;
    for (j = 0; j < GameSetup::PLACES; j++) {
        int who = setup->place_owners[j];
        if (who == 0x100) {
            i = 0;
            while (i < count && order[i] != setup->place_numbers[j])
                i++;
            if (i < count) {
                game.players_values[j] = i + 0x100;
            } else {
                setup->place_owners[j] = 0;
                setup->place_numbers[j] = 0;
                game.players_values[j] = 0;
            }
        } else if (who > 0xff) {
            game.players_values[j] = 0;
        } else {
            game.players_values[j] = who;
        }
    }
}

// The players' numbers and names, by the places
static __forceinline void write_names(GameSetup *setup, MemoryStream &stream)
{
    int i, j;
    for (i = 0; i < g_session_players.count; i++) {
        for (j = 0; j < GameSetup::PLACES; j++) {
            if (setup->place_owners[j] == 0x100
                && g_session_players.elements[i].number == setup->place_numbers[j]) {
                write_number(&stream, g_session_players.elements[i].number);
                write_text(&stream, g_session_players.elements[i].name.buffer->text);
                break;
            }
        }
    }
}

int GameSetup::send_state(Dialog *page, DWORD what, int more)
{
    unsigned char *bytes = 0;
    int result = 0;
    int i;
    SessionGame game;
    int size = 0;
    MemoryStream stream(&bytes, &size, WRITE_BYTES);

    match_places(this, page, what);
    drop_silent(this);
    drop_files_of_gone(this);

    // The state, its places by the order the players' names follow in
    fill_session_game(&game, page);
    game.session_state |= more;
    number_places(this, game);
    game.write_settings(&stream);
    write_names(this, stream);
    write_number(&stream, 0);

    // What's said to each: first the transfers with those that left given up
    give_up_transfers(this);
    int any = transfers.any(TRANSFER_SENT);
    if ((flags & 8) && !any)
        flags = flags & ~8 | 0x10;
    any = transfers.any(TRANSFER_COMES);
    if ((flags & 6) && !any)
        flags = flags & ~4 | 0x10;
    if (!(flags & 0x100))
        ask_for_host_missing_files();
    ByteText name;
    name.copy(&g_shared_empty_text);
    say_transfers(this, stream, name);
    for (i = 0; i < g_session_players.count; i++) {
#ifdef PORT
        if (!moon_sends_files)
            g_session_players.elements[i].player_flags |= 1;    // as if it had told
#endif
        if (!(g_session_players.elements[i].player_flags & 1)) {
            write_number(&stream, g_session_players.elements[i].number);
            write_number(&stream, SAY_FILES);
        }
    }
    write_number(&stream, 0);
    stream.own_finish();
    if (bytes) {
        if (what & SEND_NOW) {
            result = ::send_to_others(bytes, size);
            deallocate(bytes);
        } else {
            deallocate(bytes);
            result = 1;
        }
    }
    name.release();
    return result;
}

// --- what the host reads --------------------------------------------------------

// A player marked as ready or not: it lacks nothing, nor does the host of what it has
static __forceinline void mark_ready(GameSetup *setup, int i, int missing)
{
    int player = g_session_players.elements[i].number;
    int ready = missing == 0;
    if (ready) {
        for (int j = 0; j < setup->player_files.count; j++) {
            if (setup->player_files.elements[j].player == player) {
                ready = setup->player_files.elements[j].has_all_files;
                break;
            }
        }
    }
    g_session_players.elements[i].player_flags &= ~2;
    if (ready)
        g_session_players.elements[i].player_flags |= 2;
}

int GameSetup::read_host_messages(Dialog *page)
{
    BYTE message[260];
    unsigned char *bytes = 0;
    int size = 0;
    int changed = 0;
    ByteText unused;
    unused.copy(&g_shared_empty_text);
    if (flags & 0x40) {
        unused.release();
        return 0;
    }
    for (int i = 0; i < g_session_players.count; i++) {
        if (!g_session_players.elements[i].data_changed)
            continue;
        size = next_setup_message_of(i, message, sizeof message);
#ifdef PORT
        if (size && !moon_guest_message_is_good(message, size, g_session_players.elements[i].number))
            size = 0;
#endif
        if (!size) {
            changed = 1;
            g_session_players.elements[i].data_changed = 0;
            continue;
        }
        bytes = message;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        int sender, kind;
        stream.read(&sender, 4);
        stream.read(&kind, 4);
        switch (kind) {
        case SETUP_CHOICE: {
            char place, race;
            stream.read(&place, 1);
            stream.read(&race, 1);
            choice_received(page, sender, place, race);
            changed = 1;
            break;
        }
        case SETUP_TRANSFER: {
            GUID id;
            DWORD bits;
            stream.read(&id, sizeof id);
            stream.read(&bits, 4);
#ifdef PORT
            if (!moon_sends_files) {
                moon_refused("player %d asks for a file: none is sent", sender);
                break;
            }
#endif
            if (!(flags & 0x100) && memcmp(&id, &g_no_guid, sizeof id)) {
                send_file(page, sender, i, &id, bits);
                changed = 1;
            }
            break;
        }
        case SETUP_NUMBER:
            if (flags != 0x100) {
                stop_sending_file(sender);
                changed = 1;
            }
            break;
        case SETUP_STOP:
            stop_sending_to(sender);
            break;
        case SETUP_NUMBER_10: {
            int transfer;
            stream.read(&transfer, 4);
#ifdef PORT
            if (!moon_sends_files) {
                moon_refused("player %d sends a file: none is taken", sender);
                break;
            }
#endif
            file_coming(sender, transfer);
            changed = 1;
            break;
        }
        case SETUP_ALIVE: {
            int missing;
            stream.read(&missing, 4);
            g_session_players.elements[i].player_flags |= 4;
            if (!missing)
                for (int j = 0; j < transfers.count; j++)
                    if (transfers.elements[j].other_player == sender
                        && (transfers.elements[j].transfer_flags & TRANSFER_SENT))
                        stop_sending_to(sender);
            mark_ready(this, i, missing);
            break;
        }
        case SETUP_FILES: {
            g_session_players.elements[i].player_flags |= 1;
            int count;
            stream.read(&count, 4);
            if (count) {
                int j = 0;
                while (j < player_files.count && player_files.elements[j].player != sender)
                    j++;
                if (j >= player_files.count) {
                    PlayerFiles its;
                    its.has_all_files = 0;
                    its.player = sender;
                    its.file_ids.elements = (GUID *)allocate_cleared(count * sizeof(GUID));
                    memset(its.file_ids.elements, 0, count * sizeof(GUID));
                    its.file_ids.room = count;
                    its.file_ids.count = count;
                    for (j = 0; j < count; j++)
                        stream.read(&its.file_ids.elements[j], sizeof(GUID));
                    int index = player_files.count;
                    player_files.set_size(index + 1, -1, 1);
                    PlayerFiles *to = &player_files.elements[index];
                    to->player = its.player;
                    to->file_ids.set_size(its.file_ids.count, -1, 1);
                    for (j = 0; j < its.file_ids.count; j++)
                        to->file_ids.elements[j] = its.file_ids.elements[j];
                }
            }
            changed = 1;
            break;
        }
        }
        g_session_players.elements[i].data_changed = 0;
    }
    if (flags & 0x100) {
        // The seconds before the start, in the top byte
        int seconds = (char)(flags >> 24);
        DWORD start = GetTickCount();
        WideText text;
        text.buffer = 0;
        text.init();
        if (seconds == 0) {
            int started = start_hosted_game(page);
            text.release();
            unused.release();
            return started;
        }
        format_wide(&text, g_wide_integer_format, seconds);
        send_line_to_players(text.buffer->text, 0, 0xffff);
        while (GetTickCount() - start < 1500)
            ;
        GetTickCount();
        flags = flags & 0xffff | (seconds - 1) << 24;
        text.release();
    }
    if ((flags & 0x18) && (flags & 0x10))
        flags &= ~0x10;
    unused.release();
    return changed;
}

int GameSetup::start_hosted_game(Dialog *page)
{
    int i, j;
    unsigned __int64 since = now() - start_asked;
    for (i = 1; i < g_session_players.count; i++)
        if (since < (unsigned __int64)(g_session_players.elements[i].last_heard - start_asked))
            g_session_players.elements[i].last_heard = 0;
#ifdef PORT                                 // one that has found out since that it lacks something is put out, too
    for (i = g_session_players.count - 1; i > 0; i--)
        if (!(g_session_players.elements[i].player_flags & 2))
            put_player_out(i);
#endif
    send_state(page, SEND_NO_NEW | 1, 0);
    int players = 0;
    for (i = 0; i < PLACES; i++)
        if (place_owners[i] == 0x100)
            players++;
    WideText text;
    if (g_session_players.count < 2 || players < 2) {
        answer = -1;
        Look *look = g_looks[72];
        text.buffer = 0;
        look_up_text(&text, g_multiplayer_no_players_key);
        show_message_box(text.buffer->text, 0, 0, &answer, look, 0, 0);
        text.release();
        flags = 0x400;
        return 0;
    }
    text.buffer = 0;
    look_up_text(&text, g_multiplayer_start_session_key);
    send_line_to_players(text.buffer->text, 0, 0xffff);
    text.release();
    int state = STATE_CANCELLED;
    flags = 0;
    for (i = 0; i < PLACES && place_owners[i] >= 0; i++) {
        if (place_owners[i] == 0x100) {
            j = player_index(place_numbers[i]);
            if (j < g_session_players.count) {
                place_owners[i] = j + 0x100;
                continue;
            }
            place_owners[i] = 0;
            place_numbers[i] = 0;
        } else if (place_numbers[i]) {
            place_numbers[i] = 0;
        }
    }
    WideTextArrayInUse names;
    names.construct();
    for (i = 0; i < g_session_players.count; i++) {
        WideText name;
        g_session_players.elements[i].name.to_wide(&name);
        add_text(&names, &name);
        name.release();
    }
    GUID map;
    if (start_game(page, 0x100, 1, 1, &map, &names)) {
        state = STATE_STARTS;
        flags = 0x40;
    }
    unsigned char *bytes = 0;
    int size = 0;
    {
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        SessionGame game;
        fill_session_game(&game, page);
        game.session_state |= state;
        memcpy(game.players_values, place_owners, sizeof place_owners);
        game.write_settings(&stream);
        for (i = 0; i < g_session_players.count; i++) {
            for (j = 0; j < PLACES; j++) {
                if (place_numbers[j] == g_session_players.elements[i].number) {
                    write_number(&stream, g_session_players.elements[i].number);
                    write_text(&stream, g_session_players.elements[i].name.buffer->text);
                    break;
                }
            }
        }
        write_number(&stream, 0);
        write_number(&stream, g_ticks_between_messages);
        write_number(&stream, g_ticks_a_turn);
        write_number(&stream, g_ticks_a_second);
        stream.own_finish();
        if (bytes) {
            ::send_to_others(bytes, size);
            deallocate(bytes);
        }
        game_script = 0;
    }
    names.destruct();
    return 1;
}

// --- what a guest reads -----------------------------------------------------------

int GameSetup::read_guest_messages(Dialog *page)
{
    unsigned char *bytes = 0;
    int size = 0;
    SessionGame game;
    EmptyName name;
    if (g_players_changed || (flags & 0x10)) {
        size = receive();
        if (!size) {
            lose(6);
            page->message(TOLD_USED, 0x85, 0);
            return 0;
        }
        bytes = message_buffer;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.read_settings(&stream);
        if (flags & 1) {
            int same = begin_as_guest(&game);
            return same;
        }
        g_session_players.set_size(0, -1, 1);
        int player;
        stream.read(&player, 4);
        while (player) {
            read_string(&stream, &name);
            {
                SessionPlayer none;
                int index = g_session_players.count;
                SessionPlayer copy(none);
                if (index >= g_session_players.count)
                    g_session_players.set_size(index + 1, -1, 1);
                g_session_players.elements[index].assign(copy);
            }
            g_session_players.elements[g_session_players.count - 1].data_changed = 0;
            g_session_players.elements[g_session_players.count - 1].number = player;
            g_session_players.elements[g_session_players.count - 1].name.ref(&name);
            stream.read(&player, 4);
        }
        switch (game.session_state & ~1) {
        case STATE_STARTS: {
            int a, b, rate;
            stream.read(&a, 4);
            stream.read(&b, 4);
            stream.read(&rate, 4);
            return begin_session_game(page, &game, a, b, rate);
        }
        case STATE_CANCELLED:
            flags = 0;
            g_players_changed = 0;
            end_reason = 6;
#ifdef PORT
            moon_host_has_left();
#endif
            page->message(TOLD_USED, 0x85, 0);
            close_transfer();
            return 0;
        case STATE_WAITS:
            prepare_session_game(page, &game);
            break;
        }
        g_players_changed = 0;
        int missing;
        unsigned changed;
        if (!read_transfer_messages(page, &stream) || !take_session_settings(page, &game, &missing, &changed))
            return 0;
        if (flags & 0x2000) {
            flags &= ~0x2000;
        } else {
            show_host_game(page, &game, changed);
            if ((changed & 0x20) && (changed & 0x40) && game_script)
                show_places(page, missing);
        }
    }
    if (flags & 6) {
        show_file_coming(page);
    } else if ((flags & 0x1000)
               && ((Button *)page->control(DOWNLOAD_ID))->is_checked()) {
        return ask_for_missing_file(page);
    }
    return 1;
}

int GameSetup::begin_as_guest(const SessionSettings *game)
{
    host_kind_id = g_no_guid;
    host_map_id = g_no_guid;
    host_land_id = g_no_guid;
    answer = -1;
    transfer_window = 0;
    field_338 = 1;
    field_33c = 1;
    flags &= ~1;
    transfers.set_size(0, -1, 1);
    missing_kind = 0;
#ifdef PORT                                 // the original has nothing to miss, and is ready, before it has looked
    missing_kind = NOT_KNOWN_YET;
#endif
    GUID own = file_id("LostSouls.exe", false);
    if (memcmp(&g_program_id, &own, sizeof own))
        return 0;
    ByteText path;
    path.copy(&g_shared_empty_text);
    ByteText key;
    key.copy(&g_shared_empty_text);
    WideText name;
    name.buffer = 0;
    name.init();
    for (int i = 0; i < game->computer_script_count; i++) {
        GUID id = game->file_ids.elements[i + 3];
        ByteText its;
        g_index.name_of_id(&its, &id);
        path.ref(&its);
        its.release();
        if (path.buffer->length == 0)
            name.assign(g_empty_wide_text);
        else
            show_name(&name, &key, &id, &path);
        add_id(&computer_scripts, id);
        int index = player_box_lines.count;
        const WCHAR *text = name.buffer->text;
        player_box_lines.set_size(index + 1, -1, 1);
        player_box_lines.elements[index].assign(text);
    }
    name.release();
    key.release();
    path.release();
    return 1;
}

int GameSetup::take_session_settings(Dialog *page, const SessionSettings *game, int *missing,
                                 unsigned *changed)
{
    int i;
    *changed = 0;
    for (i = 0; i < PLACES; i++)
        place_owners[i] = game->players_values[i];
    GUID id;
    *missing = missing_kind = find_missing_file(game, changed, &id);
#ifdef PORT                                 // the original looks at the ids alone, not at what the files have in them
    *missing = missing_kind = moon_what_is_missing(game, missing_kind);
    if (missing_kind & LEAVES) {
        lose(6);
        page->message(TOLD_USED, 0x85, 0);
        return 0;
    }
#endif
    id = game->file_ids.elements[0];
    if (memcmp(&host_kind_id, &id, sizeof id)) {
        *changed |= 1;
        host_kind_id = game->file_ids.elements[0];
    }
    id = game->file_ids.elements[1];
    if (memcmp(&host_map_id, &id, sizeof id)) {
        *changed |= 2;
        host_map_id = game->file_ids.elements[1];
    }
    id = game->file_ids.elements[2];
    if (memcmp(&host_land_id, &id, sizeof id)) {
        *changed |= 2;
        host_land_id = game->file_ids.elements[2];
    }
#ifdef PORT                                 // the host waits for it
    if (*changed & 3 && !send_to_others(SETUP_ALIVE, page, &missing_kind))
        return 0;
#endif
    if (*changed & 3) {
        // A file that comes isn't of the game any more
        for (i = 0; i < transfers.count; i++) {
            DWORD bits = transfers.elements[i].transfer_flags;
            if ((bits & TRANSFER_COMES)
                && ((bits & 2) && (*changed & 2) || (bits & 1) && (*changed & 1)
                    || (bits & 4) && (*changed & 2))) {
                if (bits & 1) {
                    host_kind_id = g_no_guid;
                } else {
                    host_land_id = g_no_guid;
                    host_map_id = host_land_id;
                }
                stop_receiving_files(page, 0);
                flags |= 0x2000;
                break;
            }
        }
    }
    if (!(*changed & 0x20) || !(*changed & 0x40))
#ifdef PORT                                 // all of them, not the first 15 bytes
        memset(place_owners, -1, sizeof place_owners);
#else
        memset(place_owners, -1, PLACES);   // (of its 60 bytes)
#endif
    if (*missing == 0)
        box(page, MISSING_ID)->set_shown(0);
    else if (((Button *)page->control(DOWNLOAD_ID))->is_checked())
        return ask_for_missing_file(page);
    return 1;
}

int GameSetup::ask_for_missing_file(Dialog *page)
{
    SessionGame game;
    unsigned found = 0;
    int size = 0;
    unsigned char *bytes = 0;
    if (transfers.count == 0) {
        size = receive();
        if (!size) {
            flags = 0x200;
            close_transfer();
            end_reason = 6;
            page->message(TOLD_USED, 0x85, 0);
            return 0;
        }
        bytes = message_buffer;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.read_settings(&stream);
        GUID id;
        int kind = find_missing_file(&game, &found, &id);
        if (!kind) {
            if (flags & 0x1000)
                flags &= ~0x1000;
            flags |= 0x10;
        } else {
            FileTransfer transfer;
            transfer.transfer_flags = kind | TRANSFER_COMES;
            transfer.other_player = g_session_players.elements[0].number;
            transfer.file_id = id;
            transfer.transfer_state = 0;
            transfer.transfer_number = 0;
            transfer.times_stopped = 0;
            transfer.times_asked = 0;
            if (!send_to_others(SETUP_TRANSFER, page, &transfer))
                return 0;
            transfers.add(transfer);
            flags = flags & ~0x1000 | 2;
        }
    }
    return 1;
}

void GameSetup::prepare_session_game(Dialog *page, const SessionSettings *game)
{
    for (int i = transfers.count - 1; i >= 0; i--) {
        if (transfers.elements[i].transfer_flags & TRANSFER_SENT)
            give_up_transfer(transfers.elements[i].transfer_number, g_own_player);
        transfers.remove_at(i);
    }
    flags &= ~0xc;
    unsigned found;                     // (not cleared: only its bits set are looked at)
    GUID id;
#ifdef PORT                                 // told to the host too, or it would wait for this player in the game
    missing_kind = moon_what_is_missing(game, find_missing_file(game, &found, &id));
    if (missing_kind) {
        send_to_others(SETUP_ALIVE, page, &missing_kind);
        if (!(missing_kind & LEAVES))
            moon_left_because(moon_what_was_missing());
    }
    if (!missing_kind) {
#else
    if (!find_missing_file(game, &found, &id)) {
#endif
        flags = 0x100;
        send_to_others(SETUP_ALIVE, page, &missing_kind);
        return;
    }
    answer = -1;
    Look *look = g_looks[72];
    WideText text;
    text.buffer = 0;
    look_up_text(&text, g_multiplayer_missing_files_key);
    show_message_box(text.buffer->text, 0, 0, &answer, look, 0, 0);
    text.release();
    close_transfer();
    flags = 0x400;
    ((ListControl *)page->control(LINES_ID))->clear();
}

int GameSetup::begin_session_game(Dialog *page, const SessionSettings *game, int ticks_between_messages,
                                  int ticks_a_turn,
                                 int rate)
{
    int i;
    for (i = 0; i < PLACES; i++) {
        place_owners[i] = game->players_values[i];
        if ((char)game->chosen_races[i] >= 0)
            box(page, RACES_ID + i)->select_line((char)game->chosen_races[i]);
    }
    int own = player_index(g_own_player) + 0x100;
    i = 0;
    while (i < PLACES && place_owners[i] >= 0 && place_owners[i] != own)
        i++;
    if (i < PLACES && place_owners[i] > 1) {
        WaitForSingleObject(g_turns_mutex, INFINITE);
        ((Button *)page->control(BY_MAP_ID))->set_checked(game->session_state & 1);
        for (i = 0; i < PLACES && place_owners[i] != -1; i++)
            if (place_owners[i] > 0xff)
                page->set_byte_text(PLAYERS_ID + i,
                                    &g_session_players.elements[place_owners[i] - 0x100].name);
        WideTextArrayInUse names;
        names.construct();
        for (i = 0; i < g_session_players.count; i++) {
            WideText name;
            g_session_players.elements[i].name.to_wide(&name);
            add_text(&names, &name);
            name.release();
        }
        GUID map = game->file_ids.elements[1];
        if (!start_game(page, own, 1, 0, &map, &names)) {
            ReleaseSemaphore(g_turns_mutex, 1, 0);
            flags = 0x200;
        } else {
            flags = 0x40;
            g_ticks_between_messages = ticks_between_messages;
            set_ticks_a_turn(ticks_a_turn);
            set_tick_rate(rate);
        }
        names.destruct();
        if (flags == 0x40) {
            page->close(-1);
            game_script = 0;
            g_players_changed = 0;
            flags = 0x40;
            return 1;
        }
    } else {
        flags = 0x200;
    }
    end_reason = 6;
    page->message(TOLD_USED, 0x85, 0);
    close_transfer();
    return 0;
}

int GameSetup::read_transfer_messages(Dialog *page, Stream *stream)
{
    int i, number;
    DWORD bits;
    ByteText name;
    name.copy(&g_shared_empty_text);
    field_33c = 1;
    int player;
    stream->read(&player, 4);
    while (player) {
        int said;
        stream->read(&said, 4);
        int good = 1;
        switch (said) {
        case SAY_COMES:
            if (transfers.count == 0) {
                name.release();
                return 1;
            }
            stream->read(&number, 4);
            stream->read(&bits, 4);
            read_string(stream, &name);
            if (player == g_own_player)
                good = receive_file(page, number, bits, &name);
            break;
        case SAY_SEND: {
            FileTransfer asked;
            stream->read(&asked.file_id, sizeof(GUID));
            if (player != g_own_player)
                break;
#ifdef PORT
            if (!moon_sends_files) {
                moon_refused("the host asks for a file: none is sent");
                break;
            }
#endif
            if (transfers.count == 0) {
                asked.transfer_flags = TRANSFER_SENT | 0x10;
                asked.transfer_number = send_file_to_player(&asked.file_id, 0);
                asked.transfer_state = 1;
                asked.times_stopped = 0;
                asked.times_asked = 0;
                good = send_to_others(SETUP_NUMBER_10, page, &asked.transfer_number);
                if (!good)
                    break;
                transfers.add(asked);
                flags |= 8;
            } else {
                for (i = 0; i < transfers.count && good; i++) {
                    FileTransfer *transfer = &transfers.elements[i];
                    if ((transfer->transfer_flags & TRANSFER_SENT) && transfer->transfer_state == 1
                        && !memcmp(&transfer->file_id, &asked.file_id, sizeof(GUID))
                        && ++transfer->times_asked > 3) {
                        good = send_to_others(SETUP_NUMBER_10, page,
                                              &transfers.elements[i].transfer_number);
                        if (good)
                            transfers.elements[i].times_asked = 0;
                    }
                }
            }
            break;
        }
        case SAY_STOP:
            stream->read(&number, 4);
            if (player != g_own_player)
                break;
            for (i = 0; i < transfers.count; i++) {
                FileTransfer *transfer = &transfers.elements[i];
                if ((transfer->transfer_flags & TRANSFER_SENT) && transfer->transfer_number == number) {
                    if (transfer->transfer_state == 1) {
                        transfer->transfer_state = 2;
                        begin_transfer(number);
                    } else if (transfer->transfer_state == 2) {
                        transfer->times_stopped++;
                    }
                }
            }
            break;
        case SAY_COMES_AGAIN: {
            FileTransfer again;
            stream->read(&number, 4);
            stream->read(&bits, 4);
            stream->read(&again.file_id, sizeof(GUID));
            read_string(stream, &name);
            if (player != g_own_player)
                break;
#ifdef PORT
            if (!moon_sends_files) {
                moon_refused("the host sends a file: none is taken");
                break;
            }
#endif
            if (transfers.count == 0) {
                again.transfer_number = 0;
                again.times_stopped = 0;
                again.times_asked = 0;
                again.transfer_state = 0;
                again.transfer_flags = bits | TRANSFER_COMES;
                transfers.add(again);
                good = receive_file(page, number, bits, &name);
                break;
            }
            for (i = 0; i < transfers.count; i++) {
                FileTransfer *transfer = &transfers.elements[i];
                if (!memcmp(&transfer->file_id, &again.file_id, sizeof(GUID))
                    && (transfer->transfer_flags & TRANSFER_COMES)
                    && (transfer->transfer_state == 1 || transfer->transfer_state == 2)) {
                    give_up_transfer(transfer->transfer_number, transfer->other_player);
                    transfers.elements[i].transfer_state = 0;
                    transfers.elements[i].transfer_number = 0;
                    transfers.elements[i].times_stopped = 0;
                    transfers.elements[i].times_asked = 0;
                    good = receive_file(page, number, bits, &name);
                    break;
                }
            }
            break;
        }
        case SAY_FILES:
#ifdef PORT
            if (!moon_sends_files)
                break;                  // (nobody needs to know what there is)
#endif
            if (player == g_own_player)
                good = send_to_others(SETUP_FILES, page, 0);
            break;
        }
        if (!good) {
            name.release();
            return 0;
        }
        stream->read(&player, 4);
    }
    // What isn't answered is said again after three times
    for (i = 0; i < transfers.count; i++) {
        FileTransfer *transfer = &transfers.elements[i];
        int good = 1;
        if ((transfer->transfer_flags & TRANSFER_COMES) && transfer->transfer_state == 0) {
            if (++transfer->times_asked > 3) {
                good = send_to_others(SETUP_TRANSFER, page, transfer);
                if (good)
                    transfers.elements[i].times_asked = 0;
            }
        } else if ((transfer->transfer_flags & TRANSFER_SENT) && transfer->transfer_state == 1
                   && ++transfer->times_asked > 3) {
            good = send_to_others(SETUP_NUMBER_10, page, &transfers.elements[i].transfer_number);
            if (good)
                transfers.elements[i].times_asked = 0;
        }
        if (!good) {
            name.release();
            return 0;
        }
    }
    name.release();
    return 1;
}

BYTE GameSetup::leave_page(Dialog *page)
{
    unsigned i;
    if (message_window && message_window->is_window_open())
        message_window->close(-1);
    if (message_window && --message_window->references == 0)
        message_window->deleting_destructor(1);
    message_window = 0;
    if (flags & 0x40) {
        flags = 0;
        start_network_game(&game_start, (g_turn_flags & 0xf) == 4);
        ReleaseSemaphore(g_turns_mutex, 1, 0);
    }
    if (message_buffer) {
        deallocate(message_buffer);
        message_buffer = 0;
        message_size = 0;
    }
    if (map_headers.buckets)
        for (i = 0; i < map_headers.bucket_count; i++)
            for (MapHeaderTable::Entry *entry = map_headers.buckets[i]; entry; entry = entry->next)
                entry->header.destruct();
    map_headers.remove_all();
    kind_ids.set_size(0, -1, 1);
    listed_ids.set_size(0, -1, 1);
    map_ids.set_size(0, -1, 1);
    player_box_lines.set_size(0, -1, 1);
    computer_scripts.set_size(0, -1, 1);
    transfers.set_size(0, -1, 1);
    if (player_files.elements) {
        for (int count = player_files.count, j = 0; count; count--, j++)
            player_files.elements[j].file_ids.destruct();
        deallocate(player_files.elements);
        player_files.elements = 0;
    }
    player_files.room = 0;
    player_files.count = 0;
    return 1;
}

// --- the session -----------------------------------------------------------------

BYTE GameSetup::show_joined_session(Dialog *page)
{
    WideTextArray lines;
    lines.construct_empty();
    WideText text;
    text.buffer = 0;
    text.init();
    WideText unused;
    unused.buffer = 0;
    unused.init();
    read_session_description(message_buffer, message_size);
    if (message_buffer[0] != '1' && message_buffer[0] != 'B' && message_buffer[0] != 'b') {
        flags = 0x200;
        unused.release();
        text.release();
        ((WideTextArrayBase *)&lines)->destruct();
        return 0;
    }
    script_count = 0;
    guest_race = 0;
    // The first lines of the places' names: free, closed and one's own
    look_up_text(&text, g_interface_player_none_key);
    int index = player_box_lines.count;
    const WCHAR *line = text.buffer->text;
    player_box_lines.set_size(index + 1, -1, 1);
    player_box_lines.elements[index].assign(line);
    look_up_text(&text, g_multiplayer_slot_closed_key);
    index = player_box_lines.count;
    line = text.buffer->text;
    player_box_lines.set_size(index + 1, -1, 1);
    player_box_lines.elements[index].assign(line);
    ByteText name;
    name.buffer = 0;
    WideText wide, own;
    wide.buffer = 0;
    if (g_turn_flags & TURNS_LOBBY) {
        name.copy(&g_player_name_bytes);
        own.copy(name.to_wide(&wide));
    } else {
        own.copy(&g_player_name);
    }
    index = player_box_lines.count;
    line = own.buffer->text;
    player_box_lines.set_size(index + 1, -1, 1);
    player_box_lines.elements[index].assign(line);
    own.release();
    wide.destroy();
    name.destroy();
    {
        WideText races;
        races.buffer = 0;
        look_up_text(&races, g_interface_races_key);
        line = races.buffer->text;
        lines.set_size(0, -1, 1);
        lines.insert_split(0, line, ';');
        races.release();
    }
    for (int i = 0; i < PLACES; i++) {
        box(page, RACES_ID + i)->list->add_lines((ListTextArray *)&lines);
        box(page, PLAYERS_ID + i)->set_shown(0);
        box(page, RACES_ID + i)->set_shown(0);
    }
    memset(place_owners, -1, sizeof place_owners);
    flags = 1;
#ifdef PORT
    missing_kind = NOT_KNOWN_YET;
#endif
    read_ids(0x1406);
    ((Button *)page->control(DOWNLOAD_ID))->set_checked(1);
#ifdef PORT
    if (!moon_sends_files) {
        ((Button *)page->control(DOWNLOAD_ID))->set_checked(0);
        ((Control *)page->control(DOWNLOAD_ID))->set_shown(0);
        ((Control *)page->control(MISSING_ID))->set_shown(0);
    }
#endif
    g_host_last_heard = now();
    unused.release();
    text.release();
    lines.destruct();
    return 1;
}

// The matchmaker told of the session: its program, its name and its id
static __forceinline void tell_session(const char *format)
{
    ByteText line;
    line.copy(&g_shared_empty_text);
    ByteText session;
    session.copy(&g_shared_empty_text);
    ByteText id;
    session.ref(guid_to_text(&id, &g_session_id));
    ByteText name;
    ByteText *its = coded_text(&name, g_session_player_name.buffer->text, 4);
    ByteText program;
    ByteText *own = guid_to_text(&program, &file_id("LostSouls.exe", false));
    format_bytes(&line, format, own->buffer->text, its->buffer->text, session.buffer->text);
    program.release();
    name.release();
    id.release();
    send_lobby_line(line.buffer->text);
    session.release();
    line.release();
}

BYTE GameSetup::tell_session_opened(Dialog *page)
{
    if ((g_turn_flags & 0xf) == 4) {
        int size = read_session_description(message_buffer, message_size);
        if (g_turn_flags & TURNS_LOBBY) {
            message_buffer[0] = 'B';
            tell_session(g_matchmaker_open_format);
        } else if (g_turn_flags & 0x400000) {
            message_buffer[0] = 'b';
        } else {
            message_buffer[0] = '1';
        }
        set_session_description(message_buffer, size);
        last_sent = 0;
    } else if ((g_turn_flags & 0xf) == 5) {
        flags |= 0x10;
        if (g_turn_flags & TURNS_LOBBY)
            tell_session(g_matchmaker_joined_format);
#ifdef PORT                                 // what this machine lacks is there by now, and the page was cleared before
        return 1;
#endif
    }
    ((ListControl *)page->control(LINES_ID))->clear();
    return 1;
}

BYTE GameSetup::choose_place_box(Dialog *page, int place, int choice)
{
    int i;
    ComboBox *who = box(page, PLAYERS_ID + place);
    int fixed = game_script && !call_script_event(game_script, 9);
    int show = 5;
    if (((Button *)page->control(BY_MAP_ID))->is_checked() && fixed)
        show = 0;
    if (choice == 2) {
        // The host takes the place, and leaves the one it has
        i = 0;
        while (i < PLACES && place_owners[i] != -1
               && (place_owners[i] != 0x100 || place_numbers[i] != g_own_player))
            i++;
        int race = 0;
        if (i < PLACES && place_owners[i] != -1) {
            place_owners[i] = 0;
            place_numbers[i] = 0;
            race = box(page, RACES_ID + i)->list->selection();
            if (race < 0)
                race = -1;
            box(page, PLAYERS_ID + i)->select_line(0);
            box(page, RACES_ID + i)->set_shown(0);
        }
        place_owners[place] = 0x100;
        place_numbers[place] = g_own_player;
        if (!fixed)
            box(page, RACES_ID + place)->select_line(race);
        box(page, RACES_ID + place)->set_shown(show);
        int open = races_open();
        box(page, RACES_ID + place)->enable(open);
        return 1;
    }
    if (place_owners[place] == 0x100) {
        if (place_numbers[place] == g_own_player) {
            who->select_line(2);
            return 1;
        }
        // The player that has it goes to the first that's free
        who->list->remove_line(2);
        show_own(who, 0);
        who->select_line(choice);
        for (i = 0; i < PLACES; i++) {
            if (place_owners[i] == 0) {
                place_owners[i] = 0x100;
                place_numbers[i] = place_numbers[place];
                if (!fixed) {
                    int race = box(page, RACES_ID + place)->list->selection();
                    if (race < 0)
                        race = -1;
                    box(page, RACES_ID + i)->select_line(race);
                }
                break;
            }
        }
        if (choice > 1)
            choice--;
        place_owners[place] = choice;
        place_numbers[place] = 0;
        if (!fixed)
            box(page, RACES_ID + place)->select_line(0);
        if (place_owners[place] >= 2) {
            box(page, RACES_ID + place)->enable(1);
            box(page, RACES_ID + place)->set_shown(show);
            return 1;
        }
    } else {
        if (choice > 1)
            choice--;
        place_owners[place] = choice;
        place_numbers[place] = 0;
        if (!fixed)
            box(page, RACES_ID + place)->select_line(0);
        if (place_owners[place] >= 2) {
            int open = races_open();
            box(page, RACES_ID + place)->enable(open);
            box(page, RACES_ID + place)->set_shown(show);
            return 1;
        }
    }
    box(page, RACES_ID + place)->enable(0);
    box(page, RACES_ID + place)->set_shown(0);
    return 1;
}

BYTE GameSetup::begin_countdown(Dialog *page)
{
    int i;
    int size = 0;
    unsigned char *bytes = 0;
    SessionGame game;                   // (neither it nor the stream below is used)
    int players = 0;
    for (i = 0; i < PLACES; i++)
        if (place_owners[i] == 0x100 && place_numbers[i])
            players++;
    if (players < 2)
        return 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    for (i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].player_flags != 7)
            players--;
    if (players < 2) {
        ReleaseSemaphore(g_turns_mutex, 1, 0);
        return 0;
    }
    for (i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].player_flags != 7) {
            put_player_out(i);
            i--;
        }
    }
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    for (i = transfers.count - 1; i >= 0; i--) {
        give_up_transfer(transfers.elements[i].transfer_number, taker(&transfers.elements[i]));
        transfers.remove_at(i);
    }
    send_state(page, SEND_NO_NEW | SEND_NOW | 1, STATE_WAITS);
    ((ListControl *)page->control(LINES_ID))->clear();
    flags = 5 << 24 | 0x100;
    MemoryStream stream(&bytes, &size, WRITE_BYTES);
    int length = read_session_description(message_buffer, message_size);
    if (g_turn_flags & TURNS_LOBBY)
        message_buffer[0] = 'C';
    else if (g_turn_flags & 0x400000)
        message_buffer[0] = 'c';
    else
        message_buffer[0] = '2';
    tell_lobby_of_game(0);
    set_session_description(message_buffer, length);
    start_asked = now();
    last_sent = start_asked;
    return 1;
}

BYTE GameSetup::leave_session(Dialog *page)
{
    int i;
    int size = 0;
    unsigned char *bytes = 0;
    SessionGame game;
    if ((g_turn_flags & 0x400000) && end_reason == 7) {
        Look *look = g_looks[58];
        WideText text;
        text.buffer = 0;
        look_up_text(&text, g_exit_question_key);
        Dialog *window = show_message_box(text.buffer->text, 4, 0, &end_reason, look, 0, 0);
        Dialog *old = message_window;
        message_window = window;
        if (window)
            window->references++;
        if (old)
            old->release_reference();
        text.release();
        return 0;
    }
    if ((g_turn_flags & 0xf) == 4) {
        for (i = transfers.count - 1; i >= 0; i--) {
            give_up_transfer(transfers.elements[i].transfer_number, taker(&transfers.elements[i]));
            transfers.remove_at(i);
        }
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        game.session_state = STATE_CANCELLED;
        game.write_settings(&stream);
        write_number(&stream, 0);
        write_number(&stream, 0);
        stream.own_finish();
        if (bytes) {
            ::send_to_others(bytes, size);
            deallocate(bytes);
        }
        int length = read_session_description(message_buffer, message_size);
        message_buffer[0] = '3';
        set_session_description(message_buffer, length);
        while (g_session_players.count > 1)
            put_player_out(g_session_players.count - 1);
    } else if ((g_turn_flags & 0xf) == 5) {
        if ((flags & 0x100) || flags == 0x40)
            return 0;
#ifdef PORT
        // The original looks for itself among the players that the host has named. One that leaves
        // before it has read them, or that has no place on the map and so isn't named, would stay
        // connected without a page, until the host puts it out for its silence
        end_session(0);
#else
        for (i = 0; i < g_session_players.count; i++) {
            if (g_session_players.elements[i].number == g_own_player) {
                put_player_out(i);
                break;
            }
        }
#endif
    }
    if (g_turn_flags & TURNS_LOBBY) {
        ByteText line;
        line.copy(&g_shared_empty_text);
        ByteText room;
        format_bytes(&line, g_matchmaker_join_format,
                     coded_text(&room, g_session_room_name.buffer->text, 4)->buffer->text);
        room.release();
        send_lobby_line(line.buffer->text);
        page->message(TOLD_USED, 0xc, 0);
        line.release();
    }
    if (g_turn_flags & 0x400000)
        tell_matchmaker_left();
    RunningScript *copy = game_script;
    if (copy) {
        copy->end();
        deallocate(copy);
        game_script = 0;
    }
    if (kind_script.script)
        kind_script.script->release_reference();
    kind_script.script = 0;
    flags = 0;
    return 1;
}

// What a session says of itself, in bytes
struct SessionText {
    __forceinline SessionText(const SessionEntry::Session *its)
    {
        wide.buffer = 0;
        wide.make(its->name);
        wide.to_bytes(&made);
        text.copy(&made);
    }
    __forceinline ~SessionText()
    {
        text.release();
        made.release();
        wide.release();
    }

    WideText wide;
    ByteText made;
    ByteText text;
};

static __forceinline void add_session(ListControl *list, const char *text)
{
    ByteText name;
    name.buffer = 0;
    name.make(text);
    WideText wide;
    name.to_wide(&wide);
    WideText held;
    held.copy(&wide);
    list->add_line(list->texts.count, held.buffer->text, 0);
    held.release();
    wide.release();
    name.release();
}

// Whether that's what the one in the list says
static __forceinline int renamed(int index, const SessionEntry::Session *its)
{
    SessionText said(its);
    return !same(g_sessions.elements[index].shown_text, said.text.buffer->text);
}

// A session the connection found, put in the list, or what it says of itself
// now. Its description's first character: '1' it's open, '3' or 8 it's over
extern "C" int __stdcall list_found_session(const SessionEntry::Session *its, DWORD *timeout,
                                            DWORD flags, ListControl *list)
{
    BYTE shown[0x104];
    ByteText text;
    text.copy(&g_shared_empty_text);
    if (!its) {
        text.release();
        return 0;
    }
    int i = g_sessions.count - 1;
    while (i >= 0 && memcmp(&g_sessions.elements[i].session.instance, &its->instance, sizeof(GUID)))
        i--;
    if (i >= 0) {
        if (renamed(i, its) || g_sessions.elements[i].session.players != its->players
            || g_sessions.elements[i].session.most_players != its->most_players) {
            if (renamed(i, its)) {
                {
                    SessionText said(its);
                    shown[read_found_session_description(said.text.buffer->text, shown, 0x104)] = 0;
                }
                if (shown[0] == '1') {
                    add_session(list, (const char *)shown + 1);
                } else if (shown[0] == '3' || shown[0] == 8) {
                    int line = list->texts.count - 1;
                    for (int j = g_sessions.count - 1; j > i; j--) {
                        shown[read_found_session_description(g_sessions.elements[j].shown_text.buffer->text,
                                                             shown, 0x104)] = 0;
                        if (shown[0] == '1')
                            line--;
                    }
                    if (line >= 0)
                        list->remove_line(line);
                }
            }
            g_sessions.elements[i].session = *its;
            SessionText said(its);
            g_sessions.elements[i].shown_text.ref(&said.text);
        }
    } else {
        SessionEntry::Session session = *its;
        {
            SessionText said(its);
            text.ref(&said.text);
        }
        {
            SessionText said(its);
            shown[read_found_session_description(said.text.buffer->text, shown, 0x104)] = 0;
        }
        {
            SessionEntry found(session, &text);
            i = g_sessions.count;
            SessionEntry copy(found);
            if (i >= g_sessions.count)
                g_sessions.set_size(i + 1, -1, 1);
            g_sessions.elements[i].assign(copy);
        }
        if (shown[0] == '1')
            add_session(list, (const char *)shown + 1);
    }
    g_sessions.elements[i].session.reserved[0] = g_frame_count;
    text.release();
    return 1;
}

// --- a file that comes ---------------------------------------------------------

// A new string is never 0, so letting go of it asks nothing
static __forceinline void let_go(ByteText &text)
{
    ByteText::Buffer *buffer = text.buffer;
    if (--buffer->references == 0)
        deallocate(buffer);
}

static __forceinline void set_made(ByteText &to, const ByteText *made)
{
    let_go(to);
    to.copy(made);
}

// A string a function has made, let go of once it's been handed on
struct Made : public ByteText {
    __forceinline ~Made() { destroy(); }
    __forceinline ByteText *to() { return this; }
};

// A path no file has yet: a map's or its .lnd's name, with a number if there's
// one already
extern "C" ByteText *__stdcall unused_map_path(ByteText *out, const ByteText *name,
                                               int land)
{
    int i = 1;
    ByteText path;
    path.init();
    ByteText numbered;
    numbered.init();
    ByteText number;
    number.init();
    if (land) {
        set_made(path, resource_name(Made().to(), 0x1301, g_empty_text, name->buffer->text));
        while (g_index.stamp_of(path.buffer->text)) {
            format_bytes(&number, g_file_number_format, i++);
            set_made(numbered, join_strings(Made().to(), name, &number));
            set_made(path, resource_name(Made().to(), 0x1301, g_empty_text, numbered.buffer->text));
        }
    } else {
        set_made(path, resource_name(Made().to(), 0x1302, g_empty_text, name->buffer->text));
        while (g_index.stamp_of(path.buffer->text)) {
            format_bytes(&number, g_file_number_format, i++);
            set_made(numbered, join_strings(Made().to(), name, &number));
            set_made(path, resource_name(Made().to(), 0x1302, g_empty_text, numbered.buffer->text));
        }
    }
    out->copy(&path);
    number.destroy();
    let_go(numbered);
    let_go(path);
    return out;
}

int GameSetup::receive_file(Dialog *page, int number, DWORD bits,
                            const ByteText *name)
{
    ByteText path;
    path.copy(&g_shared_empty_text);
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *transfer = &transfers.elements[i];
        if (!(transfer->transfer_flags & TRANSFER_COMES))
            continue;
        if (transfer->transfer_state == 0 && transfer->transfer_number == 0) {
            transfer->transfer_number = number;
            ByteText made;
            if ((char)bits < 0) {
                path.assign(g_empty_text);      // an archive keeps its name
            } else {
                switch (transfers.elements[i].transfer_flags & TRANSFER_KIND) {
                case 1:
                    path.ref(resource_name(&made, 0x1803, g_empty_text, name->buffer->text));
                    made.release();
                    break;
                case 2:
                    path.ref(unused_map_path(&made, name, 0));
                    made.release();
                    break;
                case 4:
                    path.ref(unused_map_path(&made, name, 1));
                    made.release();
                    break;
                case 8:
                    path.ref(resource_name(&made, 0x1805, g_empty_text, name->buffer->text));
                    made.release();
                    break;
                default:
                    path.assign(g_empty_text);
                    break;
                }
            }
            await_file(number, g_session_players.elements[0].number, path.buffer->text);
            if (!send_to_others(SETUP_NUMBER, page, &number)) {
                path.release();
                return 0;
            }
            transfers.elements[i].transfer_state = 1;
            transfers.elements[i].times_stopped = 0;
            flags = flags & ~2 | 4;
        } else if (transfer->transfer_state == 1 && transfer->transfer_number == number
                   && ++transfer->times_stopped > 3) {
            if (!send_to_others(SETUP_NUMBER, page, &transfers.elements[i].transfer_number)) {
                path.release();
                return 0;
            }
            transfers.elements[i].times_stopped = 0;
        }
    }
    path.release();
    return 1;
}
