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

extern "C" int g_turn_flags;            // bits: 0-3 what the machine is, 4 the host, 5 a guest
extern "C" PlayersArray g_session_players;  // the session's players
extern "C" int DAT_00a3d158;            // how often the host told the others of the state
extern "C" ByteText DAT_0075a028;       // the empty one
extern "C" Look **g_looks;                  // the looks
extern "C" ByteText DAT_00789da8;       // the player's name, of bytes
extern "C" WideText DAT_00789db4;           // and of UTF-16
extern "C" int DAT_00a3d170;            // on and off each half second, for names that blink,
extern "C" DWORD DAT_00a3d174;          // and when it last changed
extern "C" int DAT_00a3d178;            // counts to 5 for the line that blinks
extern "C" GUID DAT_00a3d160;           // the host's program's id
extern "C" int g_ticks_a_second;        // the ticks a second,
extern "C" int DAT_00a3e9d0;            // and what the commands 0xad
extern "C" int DAT_00a3e9d4;            // and 0xac set
extern "C" void __stdcall FUN_0069ed10(int a);      // the latter's
extern "C" void __stdcall set_tick_rate(int rate);
extern "C" int __stdcall FUN_0063cc90(Type_0046a2b0 *start, int host);     // the game started
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" int __cdecl _wcsnicmp(const WCHAR *a, const WCHAR *b, size_t count);
extern "C" const WCHAR g_empty_wide_text[];  // empty
extern "C" const WCHAR LSDAT_00764114[];    // a number as it's written
extern "C" const WCHAR LSDAT_00770ee4[];    // how a line of another colour begins,
extern "C" const WCHAR DAT_00751f04[];  // and one of that
extern "C" const WCHAR DAT_00751fb4[];  // a place's name when its script has none
extern "C" const char DAT_00751f90[];   // the texts' keys: a guest lacks nothing,
extern "C" const char DAT_00751fb8[];   // a file comes,
extern "C" const char DAT_00751fd8[];   // there aren't players enough,
extern "C" const char DAT_00751ff8[];   // the game starts
extern "C" const char DAT_00751e50[];   // a place that's free,
extern "C" const char DAT_00751e30[];   // one that's closed,
extern "C" const char DAT_00751e04[];   // the races,
extern "C" const char DAT_00751f24[];   // and whether to leave
extern "C" const char DAT_00751f54[];   // what the matchmaker is told: a session open,
extern "C" const char DAT_00751f3c[];   // one joined,
extern "C" const char DAT_00751f84[];   // and left
extern "C" const char DAT_0075201c[];   // what a file's name gets if there's one already
extern "C" GUID DAT_00a3e938;           // the session's id,
extern "C" ByteText DAT_00a3e690;       // its name
extern "C" ByteText DAT_00a3e694;       // and the room's
extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, int a);
                                        // a text as the matchmaker's lines have it
extern "C" int g_frame_count;           // the time
extern "C" SessionsArray DAT_00a3e988;  // the sessions found

class Class_0073ccc0 { public: static const Vftable vftable; };
SessionsArray *SessionsArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0073ccc0::vftable);
    if (elements) {
        Type_0064cee0 *session = elements;
        for (int count = this->count; count; count--, session++) {
            session->field_50.release();
            session->field_50.buffer = 0;
        }
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" const char DAT_00751f6c[];   // the sound of a line come
extern "C" void __stdcall FUN_00494620(IdArray *ids);           // the ids of the game's files
extern "C" void __stdcall FUN_0069ec00(WideTextArray *out);     // the lines come from others
extern "C" int __stdcall FUN_0068e270(ListControl *list, const WCHAR *text, int colour);

extern "C" Sound *__stdcall FUN_006762a0(const char *name);     // a reference held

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
    return transfer->transfer_flags & 0x100 ? g_own_player : transfer->field_10;
}

BYTE GameSetup::FUN_006456c0(Dialog *page)
{
    if (!FUN_0063d070(page, 1)) {
        flags = 0x200;
        return 0;
    }
    ((ListControl *)page->control(MAPS_ID))->select_line(0);
    if (!FUN_00646570(page, 0))
        return 0;
    // The host's own files, those with a name, are the first player's
    IdArray ids;
    construct_ids(&ids);
    FUN_00494620(&ids);
    {
        PlayerFiles own;
        own.field_0 = g_own_player;
        own.field_4 = 1;
        ByteText name;
        name.copy(&DAT_0075a028);
        for (int i = ids.count - 1; i >= 0; i--) {
            ByteText its;
            g_index.name_of_id(&its, &ids.elements[i]);
            name.ref(&its);
            its.release();
            if (name.buffer->length) {
                int index = own.field_8.count;
                own.field_8.FUN_004741c0(index + 1, -1, 1);
                own.field_8.elements[index] = ids.elements[i];
            }
        }
        if (own.field_8.count) {
            int index = player_files.count;
            player_files.FUN_0064d630(index + 1, -1, 1);
            PlayerFiles *its = &player_files.elements[index];
            its->field_0 = own.field_0;
            its->field_8.FUN_004741c0(own.field_8.count, -1, 1);
            GUID *to = its->field_8.elements;
            const GUID *from = own.field_8.elements;
            for (int count = own.field_8.count; count; count--)
                *to++ = *from++;
        }
        flags = 0;
        field_320 = now();
        DAT_00a3d158 = 0;
        name.release();
    }
    destruct_ids(&ids);
    return 1;
}

BYTE GameSetup::FUN_006461c0(Dialog *page)
{
    if ((g_turn_flags & 0x400000) && field_330 == 6) {
        field_330 = -1;
    } else if ((flags & 0x200) || ((flags & 0x400) && field_318 != -1)) {
        field_330 = 6;
    } else {
        if (flags & 0x40)
            return 0;
        if (flags & 0x400)
            return 0;
        WideTextArray lines;
        set_vftable(&lines, &LSClass_0074fc38::vftable);
        lines.elements = 0;
        lines.grow_by = 0;
        lines.room = 0;
        lines.count = 0;
        FUN_0069ec00(&lines);
        if (lines.count) {
            ListControl *list = (ListControl *)page->control(LINES_ID);
            for (int i = 0; i < lines.count; i++)
                FUN_0068e270(list, lines.elements[i].buffer->text, 1);
            if (list->texts.count)
                list->scroll_to_line(list->texts.count - 1);
            if (flags & 0x100) {
                Sound *sound = FUN_006762a0(DAT_00751f6c);
                if (sound) {
                    FUN_006756a0(sound);
                    sound->release_reference();
                }
            }
        }
        lines.destruct();
        return 1;
    }
    page->message(0, 0x85, 0);
    return 0;
}

BYTE GameSetup::FUN_00646310(Dialog *page)
{
    if (now() - DAT_00a3e9e0 > 450000000) {         // 45 seconds
        now();
        now();
        now();
        lose(6);
        now();
        page->message(0, 0x85, 0);
        return 0;
    }
    if (now() - field_320 >= 30000000) {            // 3 seconds
        if (!send_to_others(SETUP_ALIVE, page, &field_340))
            return 0;
        field_320 = now();
    }
    return FUN_006431d0(page) != 0;
}

BYTE GameSetup::FUN_00646460(Dialog *page)
{
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    int changed = FUN_00643920(page);
    if (flags & 0x40) {
        page->close(-1);
        return 1;
    }
    int told = 0;
    if (now() - field_320 >= 50000000 || changed || DAT_00a3e9dc) {     // 5 seconds
        field_320 = now();
        send_state(page, (flags & 0x100 | 0xc0) >> 6, 0);
        DAT_00a3d158++;
        told = 1;
    }
    FUN_00641d90(page, told);
    DAT_00a3e9dc = 0;
    if (!(flags & 0x40))
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    return 1;
}

// The transfers of a kind given up, and the bits that say one is sent
static __forceinline void give_up(GameSetup *setup, DWORD kinds)
{
    Class_0073c714 &transfers = setup->transfers;
    for (int i = transfers.count - 1; i >= 0; i--) {
        FileTransfer *transfer = &transfers.elements[i];
        if (transfer->transfer_flags & kinds) {
            FUN_00697ce0(transfer->transfer_number, taker(transfer));
            transfers.remove_at(i);
        }
    }
    int sent = 0;
    while (sent < transfers.count && !(transfers.elements[sent].transfer_flags & 0x100))
        sent++;
    if (sent >= transfers.count)
        setup->flags = setup->flags & ~8 | 0x10;
}

BYTE GameSetup::FUN_00646570(Dialog *page, int a)
{
    int races[PLACES + 1];
    int i;
    for (i = 0; i < g_session_players.count; i++) {
        int place = 0;
        while (place < PLACES && place_numbers[place] != g_session_players.elements[i].field_0)
            place++;
        races[i] = place < PLACES && place_owners[place] == 0x100
                       ? box(page, RACES_ID + place)->list->selection() : 0;
    }
    FUN_0063f480(page, a);
    give_up(this, 6);
    memset(place_numbers, 0, sizeof place_numbers);
    for (i = 0; i < g_session_players.count && place_owners[i] != -1; i++) {
        place_owners[i] = 0x100;
        place_numbers[i] = g_session_players.elements[i].field_0;
        box(page, RACES_ID + i)->select_line(races[i]);
    }
    field_320 = 0;
    return 1;
}

BYTE GameSetup::FUN_00646770(Dialog *page, int a)
{
    FUN_0063f8d0(page, a);
    give_up(this, 1);
    return 1;
}

BYTE GameSetup::FUN_00646850(Dialog *page, int a, int b)
{
    int i;
    FUN_0063fd60(page, a, b);
    if (call_script_event(game_script, 9)) {
        for (i = 0; i < PLACES; i++)
            if (place_owners[i] >= 0x100
                && g_session_players.elements[place_owners[i] - 0x100].field_0 != g_own_player)
                box(page, RACES_ID + i)->enable(0);
    }
    int by_map = game_script && !call_script_event(game_script, 9);
    int show = ((Button *)page->control(BY_MAP_ID))->is_checked() && by_map ? 0 : 5;
    int start = 0;
    for (i = 0; i < PLACES && place_owners[i] >= 0; i++, start++) {
        if (by_map) {
            while (!(chosen_map.header.starting_points[start].field_4 & 1))
                start++;
            box(page, PLAYERS_ID + i)
                ->select_line(chosen_map.header.starting_points[start].field_4 >> 2 & 3);
        }
        if (show == 0 || place_owners[i] > 1 && place_owners[i] <= 0x100)
            box(page, RACES_ID + i)->set_shown(show);
    }
    return 1;
}

BYTE GameSetup::FUN_00646eb0(Dialog *page, int place)
{
    if (place_owners[place] == 0) {
        int own = 0;
        while (own < g_session_players.count && g_session_players.elements[own].field_0 != g_own_player)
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
        field_320 = now();
    }
    return 1;
}

BYTE GameSetup::FUN_00647800(Dialog *page)
{
    if ((g_turn_flags & 0xf) == 4) {
        int show = ready(page) ? 0 : 5;
        for (int i = 0; i < PLACES && place_owners[i] != -1; i++)
            if (place_owners[i] > 1)
                box(page, RACES_ID + i)->set_shown(show);
        field_320 = 0;
    } else if ((g_turn_flags & 0xf) == 5) {
        // A guest can't: it's as it was
        int on = ((Button *)page->control(BY_MAP_ID))->is_checked();
        ((Button *)page->control(BY_MAP_ID))->set_checked(on == 0);
    }
    return 1;
}

BYTE GameSetup::FUN_00647900(Dialog *page, int tell)
{
    for (int i = 0; i < transfers.count; i++) {
        if (transfers.elements[i].transfer_flags & 0x200) {
            FUN_00697ce0(transfers.elements[i].transfer_number, g_session_players.elements[0].field_0);
            ByteText name;
            FUN_006f6150(g_index.name_of_id(&name, &transfers.elements[i].field_0)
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

void GameSetup::FUN_00649c70(int player)
{
    for (int i = transfers.count - 1; i >= 0; i--) {
        FileTransfer *transfer = &transfers.elements[i];
        if ((transfer->transfer_flags & 0x100) && transfer->field_10 == player) {
            FUN_00697ce0(transfer->transfer_number, g_own_player);
            transfers.remove_at(i);
        }
    }
    if (transfers.count == 0 && (flags & 8))
        flags &= ~8;
    flags = 0x10;
}

void GameSetup::FUN_0064a1c0(int player, int transfer)
{
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *its = &transfers.elements[i];
        if (its->field_10 != player || !(its->transfer_flags & 0x200))
            continue;
        if (its->field_1c == 0) {
            FUN_006974e0(transfer, player, 0);
            transfers.elements[i].transfer_number = transfer;
            transfers.elements[i].field_1c = 1;
        } else if (its->field_1c == 1 || its->field_1c == 2) {
            FUN_00697ce0(its->transfer_number, its->field_10);
            FUN_006974e0(transfer, player, 0);
            transfers.elements[i].transfer_number = transfer;
            transfers.remove_at(i);
        }
        return;
    }
}

void GameSetup::FUN_0064a2b0(int player)
{
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *transfer = &transfers.elements[i];
        if (transfer->field_10 == player && (transfer->transfer_flags & 0x100)
            && (transfer->field_1c == 1 || transfer->field_1c == 3)) {
            transfer->field_1c = 2;
            FUN_006972a0(transfers.elements[i].transfer_number);
            return;
        }
    }
}

int GameSetup::send_to_others(int message, Dialog *page, const void *data)
{
    unsigned char *bytes = 0;
    int size = 0;
    Class_0073d0a0 *memory = (Class_0073d0a0 *)allocate_cleared(sizeof(Class_0073d0a0));
    if (memory) {
        size = 0;
        bytes = 0;
        memory = memory->FUN_006f5250(&bytes, &size, 0x6002, -1, 0);
    }
    ObjectStream stream;
    stream.FUN_006eee00(memory);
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
        name.copy(&DAT_0075a028);
        IdArray ids;
        construct_ids(&ids);
        FUN_00494620(&ids);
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
    stream.FUN_006eef90();
    if (bytes) {
        if (!FUN_00696a20(bytes, size)) {
            deallocate(bytes);
            lose(6);
            page->message(0, 0x85, 0);
            if (field_334) {
                field_334->close(-1);
                field_334 = 0;
            }
            stream.FUN_006eeed0();
            return 0;
        }
        deallocate(bytes);
    }
    stream.FUN_006eeed0();
    return 1;
}

// What the connection says of a transfer (called back by it): the host's
// page or a guest's is told
extern "C" int __stdcall FUN_00640f10(int transfer, int player, int over)
{
    switch (g_turn_flags & 0xf) {
    case 4:
        DAT_00a3ce10.FUN_006486f0(transfer, player, over);
        break;
    case 5:
        DAT_00a3ce10.FUN_00648950(transfer, player, over);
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
    FUN_006f6150(g_index.name_of_id(&path, id)->buffer->text);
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

int GameSetup::FUN_006486f0(int number, int player, int over)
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
                       && g_session_players.elements[index].field_0 != transfer->field_10)
                    index++;
                if (index < g_session_players.count) {
                    transfer->transfer_number = FUN_00697020(&transfer->field_0, index);
                    transfers.elements[i].field_1c = 3;
                }
            } else {
                transfers.remove_at(i);
                if (!transfers.any(TRANSFER_SENT))
                    flags &= ~8;
            }
        }
    } else {
        while (i < transfers.count && (transfers.elements[i].transfer_number != number
                                       || transfers.elements[i].field_10 != player))
            i++;
        if (i < transfers.count) {
            if ((transfers.elements[i].transfer_flags & TRANSFER_COMES) && !over)
                remove_file(&transfers.elements[i].field_0);
            transfers.remove_at(i);
            if (!transfers.any(TRANSFER_COMES))
                flags &= ~4;
        }
    }
    flags |= 0x10;
    return 1;
}

int GameSetup::FUN_00648950(int number, int player, int over)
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
        remove_file(&transfer->field_0);
    } else if ((transfer->transfer_flags & TRANSFER_KIND) == 8) {
        // A computer player's script: it has a title now
        for (int j = 0; j < field_138.count; j++) {
            if (memcmp(&field_138.elements[j], &transfer->field_0, sizeof(GUID)))
                continue;
            ByteText path;
            path.copy(&DAT_0075a028);
            ByteText key;
            key.copy(&DAT_0075a028);
            WideText name;
            name.buffer = 0;
            name.init();
            ByteText its;
            g_index.name_of_id(&its, &field_138.elements[j]);
            path.ref(&its);
            its.release();
            if (path.buffer->length) {
                show_name(&name, &key, &field_138.elements[j], &path);
                field_224.elements[j + 3].ref(&name);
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

void GameSetup::FUN_00649e60(Dialog *page, int player, int index, GUID *id, DWORD bits)
{
    int i = 0;
    while (i < transfers.count && (transfers.elements[i].field_10 != player
                                   || !(transfers.elements[i].transfer_flags & TRANSFER_SENT)))
        i++;
    if (i < transfers.count)
        return;
    FileTransfer transfer;
    transfer.field_10 = player;
    transfer.field_1c = 1;
    transfer.field_0 = *id;
    transfer.field_20 = 0;
    transfer.field_24 = 0;
    transfer.transfer_flags = bits | TRANSFER_SENT;
    ByteText path;
    g_index.name_of_id(&path, id);
    // One held in an archive: the archive goes
    ByteText other;
    g_index.FUN_006f7ba0(&other, path.buffer->text);
    const GUID *its = &file_id(other.buffer->text, false);
    other.release();
    path.release();
    GUID found = *its;
    if (memcmp(&found, &g_no_guid, sizeof found)) {
        *id = found;
        transfer.transfer_flags |= 0x80;
    }
    transfer.transfer_number = FUN_00697020(id, index);
    transfers.add(transfer);
    flags |= 8;
}

void GameSetup::FUN_0064ae60()
{
    if (flags & 4)
        return;
    ByteText name;
    name.copy(&DAT_0075a028);
    for (int i = 0; i < player_files.count; i++) {
        PlayerFiles *its = &player_files.elements[i];
        if (its->field_4)
            continue;
        int j = 0;
        while (j < transfers.count && transfers.elements[j].field_10 != its->field_0)
            j++;
        if (j < transfers.count)
            break;
        j = 0;
        while (j < g_session_players.count && g_session_players.elements[j].field_0 != its->field_0)
            j++;
        if (j >= g_session_players.count)
            break;
        for (j = 0; j < player_files.elements[i].field_8.count; j++) {
            ByteText path;
            g_index.name_of_id(&path, &player_files.elements[i].field_8.elements[j]);
            name.ref(&path);
            path.release();
            if (name.buffer->length == 0) {
                FileTransfer transfer;
                transfer.field_10 = player_files.elements[i].field_0;
                transfer.field_0 = player_files.elements[i].field_8.elements[j];
                transfer.transfer_number = 0;
                transfer.field_20 = 0;
                transfer.field_24 = 0;
                transfer.field_1c = 0;
                transfer.transfer_flags = TRANSFER_COMES | 0x10;
                transfers.add(transfer);
                flags |= 4;
                break;
            }
        }
        if (j >= player_files.elements[i].field_8.count)
            player_files.elements[i].field_4 = 1;
    }
    name.release();
}

void GameSetup::FUN_00649b40(Dialog *page)
{
    WideText text;
    text.buffer = 0;
    text.init();
    look_up_text(&text, DAT_00751fb8);
    for (int i = 0; i < transfers.count; i++) {
        DWORD bits = transfers.elements[i].transfer_flags;
        if (!(bits & TRANSFER_COMES))
            continue;
        switch (bits & TRANSFER_KIND) {
        case 1:
            page->FUN_0062afc0(KINDS_ID, &text);
            break;
        case 2:
        case 4:
            page->FUN_0062afc0(MAPS_ID, &text);
            break;
        }
        DAT_00a3d178++;
        if (DAT_00a3d178 % 5 == 0) {
            DAT_00a3d178 = 0;
            Control *line = (Control *)page->control(MISSING_ID);
            box(page, MISSING_ID)->set_shown(~line->control_flags & 0x4000 ? 0 : 5);
        }
    }
    text.release();
}

// A control's text that doesn't fit gets a tip that shows all of it
extern "C" void __stdcall FUN_00643fb0(TextControl *control, const WideText *text)
{
    RECT rect = { 0, 0, 0, 0 };
    if (control->field_5c)
        control->field_5c->FUN_0063aa60();
    if (text->buffer->length == 0)
        return;
    rect = control->screen_place;
    SIZE size = measure_text(text->buffer->text, 0, g_looks[2]->found_font_let_go(0), -1,
                             0);
    if (rect.right - rect.left < size.cx) {
        ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
        if (tip)
            tip = tip->construct();
        tip->FUN_0063a850(text->buffer->text, &rect, 1, 0, 0, 0);
        control->FUN_0062b4b0(tip);
    }
}

// --- the players' places --------------------------------------------------------

void GameSetup::FUN_00649d30(Dialog *page, int player, int place, int race)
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
    while (i < g_session_players.count && g_session_players.elements[i].field_0 != player)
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

void GameSetup::FUN_00648d80(Dialog *page, int missing)
{
    int i;
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if ((missing & 7) || !game_script) {
        memset(place_owners, -1, PLACES);   // (of its 60 bytes)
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
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.elements[0]);
            race->set_shown(0);
        } else if (who == 1) {
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.elements[1]);
            race->set_shown(0);
        } else if (who == -1) {
            box(page, PLAYERS_ID + i)->set_shown(0);
            race->set_shown(0);
        } else if (who < 0x100) {
            if (field_224.elements[who + 1].buffer->length) {
                page->FUN_0062afc0(PLAYERS_ID + i, &field_224.elements[who + 1]);
            } else {
                WideText name;
                name.buffer = 0;
                name.make(DAT_00751fb4);
                page->FUN_0062afc0(PLAYERS_ID + i, &name);
                name.release();
            }
            race->set_shown(show);
            race->enable(0);
        } else if (who - 0x100 >= g_session_players.count) {
            place_owners[i] = 0;
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.elements[0]);
            race->set_shown(0);
        } else {
            page->LS_00637670(PLAYERS_ID + i, &g_session_players.elements[who - 0x100].field_4);
            race->set_shown(show);
            if (g_session_players.elements[place_owners[i] - 0x100].field_0 == g_own_player) {
                race->enable(open);
                field_30c = race->list->selection();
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
        bytes.copy(&DAT_00789da8);
        its = &bytes;
    } else {
        text.copy(&DAT_00789db4);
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
        who->list->FUN_004090b0(2, held.buffer->text, 0);
    else
        who->list->FUN_006326d0(2, held.buffer->text, 0);
    held.release();
    wide.release();
    name.release();
    made.release();
    text.release();
    bytes.release();
}

int GameSetup::FUN_00641d90(Dialog *page, int now)
{
    if (GetTickCount() - DAT_00a3d174 <= 500) {
        if (!now)
            return 1;
    } else {
        DAT_00a3d170 = DAT_00a3d170 == 0;
        DAT_00a3d174 = GetTickCount();
    }
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if (((ListControl *)page->control(MAPS_ID))->selection() < 0)
        return 1;
    for (int i = 0; i < PLACES; i++) {
        ComboBox *who = box(page, PLAYERS_ID + i);
        ComboBox *race = box(page, RACES_ID + i);
        if (~who->list->control_flags & 0x4000)
            continue;
        if (place_owners[i] == -1) {
            who->set_shown(0);
            race->set_shown(0);
        } else if (place_owners[i] == 0 || place_owners[i] == 1) {
            who->list->FUN_006331e0(2);
            show_own(who, 1);
            who->select_line(place_owners[i]);
            race->set_shown(0);
        } else if (place_owners[i] == 0x100) {
            int player = 0;
            while (player < g_session_players.count
                   && g_session_players.elements[player].field_0 != place_numbers[i])
                player++;
            // Its name blinks until it's ready, or as a file goes to it
            int waits = g_session_players.elements[player].field_18 != 7;
            if (flags & 0xc) {
                for (int j = 0; j < transfers.count; j++) {
                    if (transfers.elements[j].field_10 == place_numbers[i]) {
                        waits = DAT_00a3d170;
                        break;
                    }
                }
            }
            WideText shown;
            shown.copy(&who->list->texts.elements[2]);
            const WCHAR *said = shown.buffer->text;         // the window has it still
            shown.release();
            int plain = _wcsnicmp(said, LSDAT_00770ee4, 3) == 0;
            who->list->FUN_006331e0(2);
            WideText its;
            g_session_players.elements[player].field_4.to_wide(&its);
            WideText name;
            name.copy(&its);
            if (plain ? waits || DAT_00a3d170 : waits && DAT_00a3d170) {
                WideText colour;
                colour.buffer = 0;
                colour.make(DAT_00751f04);
                WideText both;
                who->list->FUN_006326d0(
                    2, LS_00716de0(&both, &colour, &name)->buffer->text, 0);
                both.release();
                colour.release();
            } else {
                who->list->FUN_006326d0(2, name.buffer->text, 0);
            }
            name.release();
            its.release();
            who->select_line(2);
            race->set_shown(show);
            race->enable(place_numbers[i] == g_own_player ? open : 0);
        } else {
            who->list->FUN_006331e0(2);
            show_own(who, 0);
            who->select_line(place_owners[i] + 1);
            race->set_shown(show);
            race->enable(open);
        }
    }
    return 1;
}

void ListControl::FUN_004090b0(int index, const WCHAR *text, int colour)
{
    insert(index, text, colour);
}

// --- the state the host sends -----------------------------------------------------

// What's sent, as a record on the stack
struct SessionGame : public Type_0063b7f0 {
    __forceinline SessionGame()
    {
        construct_ids(&file_ids);
        field_c = 0;
        field_8 = 0;
        field_0 = 0;
        memset(field_24, 0, sizeof field_24);
        memset(field_60, 0, sizeof field_60);
        file_ids.FUN_004741c0(0, -1, 1);
    }
    __forceinline ~SessionGame()
    {
        if (field_c) {
            deallocate(field_c);
            field_c = 0;
        }
        file_ids.FUN_004741c0(0, -1, 1);
        destruct_ids(&file_ids);
    }
};

// A stream over bytes in memory: read from them, or written to bytes of its own
struct __declspec(novtable) MemoryStream : public ObjectStream {
    __forceinline MemoryStream(unsigned char **bytes, int *size, unsigned mode)
    {
        Class_0073d0a0 *memory = (Class_0073d0a0 *)allocate_cleared(sizeof(Class_0073d0a0));
        if (memory)
            memory = memory->FUN_006f5250(bytes, size, mode, -1, 0);
        FUN_006eee00(memory);
    }
    __forceinline ~MemoryStream() { FUN_006eeed0(); }
};

enum { READ_BYTES = 0x6001, WRITE_BYTES = 0x6002 };

// A name, empty at first and let go of at the end
struct EmptyName : public ByteText {
    __forceinline EmptyName() { copy(&DAT_0075a028); }
    __forceinline ~EmptyName() { release(); }
};

static __forceinline void add_text(LSClass_0074facc *texts, const WideText *text)
{
    WideText held;
    held.copy(text);
    int index = texts->count;
    texts->FUN_004095a0(index + 1, -1, 1);
    texts->elements[index].ref(&held);
    held.release();
}

static __forceinline void add_id(IdArray *ids, const GUID &id)
{
    int index = ids->count;
    ids->FUN_004741c0(index + 1, -1, 1);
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
    while ((size = FUN_00696a70(field_310, field_314)) != 0) {
        if (size <= field_314)
            break;
        deallocate(field_310);
        if (size < field_314 + 0x104)
            size = field_314 + 0x104;
        field_314 = size;
        field_310 = (BYTE *)allocate_cleared(size);
    }
    return size;
}

// Where a player is among them, or how many there are
static __forceinline int player_index(int player)
{
    int i = 0;
    while (i < g_session_players.count && g_session_players.elements[i].field_0 != player)
        i++;
    return i;
}

void GameSetup::fill_session_game(Type_0063b7f0 *game, Dialog *page)
{
    int i;
    if (game_script && (int)game_script->script.loaded->field_c0 > 0) {
        int size = game_script->script.loaded->field_c0;
        game->field_8 = size;
        game->field_c = (BYTE *)allocate_cleared(size);
        memcpy(game->field_c, game_script->variables(), game_script->script.loaded->field_c0);
    } else {
        game->field_c = 0;
        game->field_8 = 0;
    }
    game->field_0 = 0;
    if (((Button *)page->control(BY_MAP_ID))->is_checked())
        game->field_0 |= 1;
    for (i = 0; i < PLACES; i++)
        game->field_60[i] = box(page, RACES_ID + i)->list->FUN_00409090();
    GUID kind = g_no_guid;
    GUID map = g_no_guid;
    GUID land = g_no_guid;
    game->file_ids.FUN_004741c0(0, -1, 1);
    int line = box(page, KINDS_ID)->list->selection();
    if (line >= 0) {
        kind = field_fc.elements[line];
        ListControl *maps = (ListControl *)page->control(MAPS_ID);
        if (maps->selection() >= 0) {
            map = field_e8.elements[maps->selected_line];
            land = chosen_map.header.field_4;
        }
    }
    add_id(&game->file_ids, kind);
    add_id(&game->file_ids, map);
    add_id(&game->file_ids, land);
    game->field_4 = field_138.count;
    for (i = 0; i < field_138.count; i++)
        add_id(&game->file_ids, field_138.elements[i]);
    // And the files the players have that the host has now too
    for (i = 0; i < player_files.count; i++) {
        if (!player_files.elements[i].field_4)
            continue;
        // looked for among those there were before this player's: two of its
        // own that are the same are both added
        int before = game->file_ids.count;
        for (int j = 0; j < player_files.elements[i].field_8.count; j++) {
            const GUID *id = &player_files.elements[i].field_8.elements[j];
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
        if (transfer->field_1c == 2)
            continue;
        if (transfer->transfer_flags & TRANSFER_SENT) {
            if (transfer->field_1c == 1) {
                write_number(&stream, transfer->field_10);
                write_number(&stream, SAY_COMES);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                write_number(&stream,
                    (int)(setup->transfers.elements[i].transfer_flags & TRANSFER_KIND));
                write_name(&stream, &name, &setup->transfers.elements[i].field_0);
            } else if (transfer->field_1c == 3) {
                write_number(&stream, transfer->field_10);
                write_number(&stream, SAY_COMES_AGAIN);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                write_number(&stream,
                    (int)(setup->transfers.elements[i].transfer_flags & TRANSFER_KIND));
                stream.write(&setup->transfers.elements[i].field_0, sizeof(GUID));
                write_name(&stream, &name, &setup->transfers.elements[i].field_0);
            }
        } else if (transfer->transfer_flags & TRANSFER_COMES) {
            write_number(&stream, transfer->field_10);
            if (setup->transfers.elements[i].field_1c == 0) {
                write_number(&stream, SAY_SEND);
                stream.write(&setup->transfers.elements[i].field_0, sizeof(GUID));
            } else if (setup->transfers.elements[i].field_1c == 1) {
                write_number(&stream, SAY_STOP);
                write_number(&stream, setup->transfers.elements[i].transfer_number);
                setup->transfers.elements[i].field_1c = 2;
            }
        }
    }
}

// The transfers with those that left given up
static __forceinline void give_up_transfers(GameSetup *setup)
{
    int i;
    for (i = setup->transfers.count - 1; i >= 0; i--) {
        if (player_index(setup->transfers.elements[i].field_10) >= g_session_players.count) {
            FUN_00697ce0(setup->transfers.elements[i].transfer_number,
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
        if (player_index(setup->player_files.elements[i].field_0) >= g_session_players.count) {
            int move = setup->player_files.count - i - 1;
            setup->player_files.elements[i].field_8.destruct();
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
        if (now() - g_session_players.elements[i].field_10 > 450000000) {
            for (j = 0; j < GameSetup::PLACES; j++) {
                if (setup->place_numbers[j] == g_session_players.elements[i].field_0) {
                    setup->place_numbers[j] = 0;
                    setup->place_owners[j] = 0;
                }
            }
            FUN_00696f40(i);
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
            if (setup->place_numbers[j] == g_session_players.elements[i].field_0) {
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
            FUN_00696f40(i);
            i--;
            continue;
        }
        for (j = 0; j < GameSetup::PLACES; j++) {
            if (setup->place_owners[j] == 0) {
                setup->place_owners[j] = 0x100;
                setup->place_numbers[j] = g_session_players.elements[i].field_0;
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
                && setup->place_numbers[j] == g_session_players.elements[i].field_0) {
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
                game.field_24[j] = i + 0x100;
            } else {
                setup->place_owners[j] = 0;
                setup->place_numbers[j] = 0;
                game.field_24[j] = 0;
            }
        } else if (who > 0xff) {
            game.field_24[j] = 0;
        } else {
            game.field_24[j] = who;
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
                && g_session_players.elements[i].field_0 == setup->place_numbers[j]) {
                write_number(&stream, g_session_players.elements[i].field_0);
                write_text(&stream, g_session_players.elements[i].field_4.buffer->text);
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
    game.field_0 |= more;
    number_places(this, game);
    game.FUN_0063b7f0(&stream);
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
        FUN_0064ae60();
    ByteText name;
    name.copy(&DAT_0075a028);
    say_transfers(this, stream, name);
    for (i = 0; i < g_session_players.count; i++) {
        if (!(g_session_players.elements[i].field_18 & 1)) {
            write_number(&stream, g_session_players.elements[i].field_0);
            write_number(&stream, SAY_FILES);
        }
    }
    write_number(&stream, 0);
    stream.FUN_006eef90();
    if (bytes) {
        if (what & SEND_NOW) {
            result = FUN_00696a20(bytes, size);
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

int GameSetup::FUN_00643920(Dialog *page)
{
    BYTE message[260];
    unsigned char *bytes = 0;
    int size = 0;
    int changed = 0;
    ByteText unused;
    unused.copy(&DAT_0075a028);
    if (flags & 0x40) {
        unused.release();
        return 0;
    }
    for (int i = 0; i < g_session_players.count; i++) {
        if (!g_session_players.elements[i].field_8)
            continue;
        size = FUN_006969b0(i, message, sizeof message);
        if (!size) {
            changed = 1;
            g_session_players.elements[i].field_8 = 0;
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
            FUN_00649d30(page, sender, place, race);
            changed = 1;
            break;
        }
        case SETUP_TRANSFER: {
            GUID id;
            DWORD bits;
            stream.read(&id, sizeof id);
            stream.read(&bits, 4);
            if (!(flags & 0x100) && memcmp(&id, &g_no_guid, sizeof id)) {
                FUN_00649e60(page, sender, i, &id, bits);
                changed = 1;
            }
            break;
        }
        case SETUP_NUMBER:
            if (flags != 0x100) {
                FUN_0064a2b0(sender);
                changed = 1;
            }
            break;
        case SETUP_STOP:
            FUN_00649c70(sender);
            break;
        case SETUP_NUMBER_10: {
            int transfer;
            stream.read(&transfer, 4);
            FUN_0064a1c0(sender, transfer);
            changed = 1;
            break;
        }
        case SETUP_ALIVE: {
            int missing;
            stream.read(&missing, 4);
            g_session_players.elements[i].field_18 |= 4;
            if (!missing)
                for (int j = 0; j < transfers.count; j++)
                    if (transfers.elements[j].field_10 == sender
                        && (transfers.elements[j].transfer_flags & TRANSFER_SENT))
                        FUN_00649c70(sender);
            // Ready: it lacks nothing, nor does the host of what it has
            int player = g_session_players.elements[i].field_0;
            int ready = missing == 0;
            if (ready) {
                for (int j = 0; j < player_files.count; j++) {
                    if (player_files.elements[j].field_0 == player) {
                        ready = player_files.elements[j].field_4;
                        break;
                    }
                }
            }
            g_session_players.elements[i].field_18 &= ~2;
            if (ready)
                g_session_players.elements[i].field_18 |= 2;
            break;
        }
        case SETUP_FILES: {
            g_session_players.elements[i].field_18 |= 1;
            int count;
            stream.read(&count, 4);
            if (count) {
                int j = 0;
                while (j < player_files.count && player_files.elements[j].field_0 != sender)
                    j++;
                if (j >= player_files.count) {
                    PlayerFiles its;
                    its.field_4 = 0;
                    its.field_0 = sender;
                    its.field_8.elements = (GUID *)allocate_cleared(count * sizeof(GUID));
                    memset(its.field_8.elements, 0, count * sizeof(GUID));
                    its.field_8.room = count;
                    its.field_8.count = count;
                    for (j = 0; j < count; j++)
                        stream.read(&its.field_8.elements[j], sizeof(GUID));
                    int index = player_files.count;
                    player_files.FUN_0064d630(index + 1, -1, 1);
                    PlayerFiles *to = &player_files.elements[index];
                    to->field_0 = its.field_0;
                    to->field_8.FUN_004741c0(its.field_8.count, -1, 1);
                    for (j = 0; j < its.field_8.count; j++)
                        to->field_8.elements[j] = its.field_8.elements[j];
                }
            }
            changed = 1;
            break;
        }
        }
        g_session_players.elements[i].field_8 = 0;
    }
    if (flags & 0x100) {
        // The seconds before the start, in the top byte
        int seconds = (char)(flags >> 24);
        DWORD start = GetTickCount();
        WideText text;
        text.buffer = 0;
        text.init();
        if (seconds == 0) {
            int started = FUN_0064a320(page);
            text.release();
            unused.release();
            return started;
        }
        format_wide(&text, LSDAT_00764114, seconds);
        FUN_00698450(text.buffer->text, 0, 0xffff);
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

int GameSetup::FUN_0064a320(Dialog *page)
{
    int i, j;
    unsigned __int64 since = now() - field_328;
    for (i = 1; i < g_session_players.count; i++)
        if (since < (unsigned __int64)(g_session_players.elements[i].field_10 - field_328))
            g_session_players.elements[i].field_10 = 0;
    send_state(page, SEND_NO_NEW | 1, 0);
    int players = 0;
    for (i = 0; i < PLACES; i++)
        if (place_owners[i] == 0x100)
            players++;
    WideText text;
    if (g_session_players.count < 2 || players < 2) {
        field_318 = -1;
        Look *look = g_looks[72];
        text.buffer = 0;
        look_up_text(&text, DAT_00751fd8);
        show_message_box(text.buffer->text, 0, 0, &field_318, look, 0, 0);
        text.release();
        flags = 0x400;
        return 0;
    }
    text.buffer = 0;
    look_up_text(&text, DAT_00751ff8);
    FUN_00698450(text.buffer->text, 0, 0xffff);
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
    LSClass_0074facc names;
    names.construct();
    for (i = 0; i < g_session_players.count; i++) {
        WideText name;
        g_session_players.elements[i].field_4.to_wide(&name);
        add_text(&names, &name);
        name.release();
    }
    GUID map;
    if (FUN_006405d0(page, 0x100, 1, 1, &map, &names)) {
        state = STATE_STARTS;
        flags = 0x40;
    }
    unsigned char *bytes = 0;
    int size = 0;
    {
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        SessionGame game;
        fill_session_game(&game, page);
        game.field_0 |= state;
        memcpy(game.field_24, place_owners, sizeof place_owners);
        game.FUN_0063b7f0(&stream);
        for (i = 0; i < g_session_players.count; i++) {
            for (j = 0; j < PLACES; j++) {
                if (place_numbers[j] == g_session_players.elements[i].field_0) {
                    write_number(&stream, g_session_players.elements[i].field_0);
                    write_text(&stream, g_session_players.elements[i].field_4.buffer->text);
                    break;
                }
            }
        }
        write_number(&stream, 0);
        write_number(&stream, DAT_00a3e9d0);
        write_number(&stream, DAT_00a3e9d4);
        write_number(&stream, g_ticks_a_second);
        stream.FUN_006eef90();
        if (bytes) {
            FUN_00696a20(bytes, size);
            deallocate(bytes);
        }
        game_script = 0;
    }
    names.destruct();
    return 1;
}

// --- what a guest reads -----------------------------------------------------------

int GameSetup::FUN_006431d0(Dialog *page)
{
    unsigned char *bytes = 0;
    int size = 0;
    SessionGame game;
    EmptyName name;
    if (DAT_00a3e9dc || (flags & 0x10)) {
        size = receive();
        if (!size) {
            lose(6);
            page->message(0, 0x85, 0);
            return 0;
        }
        bytes = field_310;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.FUN_0063b960(&stream);
        if (flags & 1) {
            int same = FUN_00649080(&game);
            return same;
        }
        g_session_players.FUN_0064c990(0, -1, 1);
        int player;
        stream.read(&player, 4);
        while (player) {
            read_string(&stream, &name);
            {
                Type_0064c990 none;
                int index = g_session_players.count;
                Type_0064c990 copy(none);
                if (index >= g_session_players.count)
                    g_session_players.FUN_0064c990(index + 1, -1, 1);
                g_session_players.elements[index].LS_0065d8c0(copy);
            }
            g_session_players.elements[g_session_players.count - 1].field_8 = 0;
            g_session_players.elements[g_session_players.count - 1].field_0 = player;
            g_session_players.elements[g_session_players.count - 1].field_4.ref(&name);
            stream.read(&player, 4);
        }
        switch (game.field_0 & ~1) {
        case STATE_STARTS: {
            int a, b, rate;
            stream.read(&a, 4);
            stream.read(&b, 4);
            stream.read(&rate, 4);
            return FUN_00647d70(page, &game, a, b, rate);
        }
        case STATE_CANCELLED:
            flags = 0;
            DAT_00a3e9dc = 0;
            field_330 = 6;
            page->message(0, 0x85, 0);
            close_transfer();
            return 0;
        case STATE_WAITS:
            FUN_00647c00(page, &game);
            break;
        }
        DAT_00a3e9dc = 0;
        int missing;
        unsigned changed;
        if (!FUN_00648050(page, &stream) || !FUN_00649500(page, &game, &missing, &changed))
            return 0;
        if (flags & 0x2000) {
            flags &= ~0x2000;
        } else {
            FUN_0063e7f0(page, &game, changed);
            if ((changed & 0x20) && (changed & 0x40) && game_script)
                FUN_00648d80(page, missing);
        }
    }
    if (flags & 6) {
        FUN_00649b40(page);
    } else if ((flags & 0x1000)
               && ((Button *)page->control(DOWNLOAD_ID))->is_checked()) {
        return FUN_00649800(page);
    }
    return 1;
}

int GameSetup::FUN_00649080(const Type_0063b7f0 *game)
{
    field_238 = g_no_guid;
    field_248 = g_no_guid;
    field_258 = g_no_guid;
    field_318 = -1;
    field_334 = 0;
    field_338 = 1;
    field_33c = 1;
    flags &= ~1;
    transfers.FUN_0064d4c0(0, -1, 1);
    field_340 = 0;
    GUID own = file_id("LostSouls.exe", false);
    if (memcmp(&DAT_00a3d160, &own, sizeof own))
        return 0;
    ByteText path;
    path.copy(&DAT_0075a028);
    ByteText key;
    key.copy(&DAT_0075a028);
    WideText name;
    name.buffer = 0;
    name.init();
    for (int i = 0; i < game->field_4; i++) {
        GUID id = game->file_ids.elements[i + 3];
        ByteText its;
        g_index.name_of_id(&its, &id);
        path.ref(&its);
        its.release();
        if (path.buffer->length == 0)
            name.assign(g_empty_wide_text);
        else
            show_name(&name, &key, &id, &path);
        add_id(&field_138, id);
        int index = field_224.count;
        const WCHAR *text = name.buffer->text;
        field_224.set_size(index + 1, -1, 1);
        field_224.elements[index].assign(text);
    }
    name.release();
    key.release();
    path.release();
    return 1;
}

int GameSetup::FUN_00649500(Dialog *page, const Type_0063b7f0 *game, int *missing,
                                 unsigned *changed)
{
    int i;
    *changed = 0;
    for (i = 0; i < PLACES; i++)
        place_owners[i] = game->field_24[i];
    GUID id;
    *missing = field_340 = FUN_0063ff70(game, changed, &id);
    id = game->file_ids.elements[0];
    if (memcmp(&field_238, &id, sizeof id)) {
        *changed |= 1;
        field_238 = game->file_ids.elements[0];
    }
    id = game->file_ids.elements[1];
    if (memcmp(&field_248, &id, sizeof id)) {
        *changed |= 2;
        field_248 = game->file_ids.elements[1];
    }
    id = game->file_ids.elements[2];
    if (memcmp(&field_258, &id, sizeof id)) {
        *changed |= 2;
        field_258 = game->file_ids.elements[2];
    }
    if (*changed & 3) {
        // A file that comes isn't of the game any more
        for (i = 0; i < transfers.count; i++) {
            DWORD bits = transfers.elements[i].transfer_flags;
            if ((bits & TRANSFER_COMES)
                && ((bits & 2) && (*changed & 2) || (bits & 1) && (*changed & 1)
                    || (bits & 4) && (*changed & 2))) {
                if (bits & 1) {
                    field_238 = g_no_guid;
                } else {
                    field_258 = g_no_guid;
                    field_248 = field_258;
                }
                FUN_00647900(page, 0);
                flags |= 0x2000;
                break;
            }
        }
    }
    if (!(*changed & 0x20) || !(*changed & 0x40))
        memset(place_owners, -1, PLACES);   // (of its 60 bytes)
    if (*missing == 0)
        box(page, MISSING_ID)->set_shown(0);
    else if (((Button *)page->control(DOWNLOAD_ID))->is_checked())
        return FUN_00649800(page);
    return 1;
}

int GameSetup::FUN_00649800(Dialog *page)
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
            field_330 = 6;
            page->message(0, 0x85, 0);
            return 0;
        }
        bytes = field_310;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.FUN_0063b960(&stream);
        GUID id;
        int kind = FUN_0063ff70(&game, &found, &id);
        if (!kind) {
            if (flags & 0x1000)
                flags &= ~0x1000;
            flags |= 0x10;
        } else {
            FileTransfer transfer;
            transfer.transfer_flags = kind | TRANSFER_COMES;
            transfer.field_10 = g_session_players.elements[0].field_0;
            transfer.field_0 = id;
            transfer.field_1c = 0;
            transfer.transfer_number = 0;
            transfer.field_20 = 0;
            transfer.field_24 = 0;
            if (!send_to_others(SETUP_TRANSFER, page, &transfer))
                return 0;
            transfers.add(transfer);
            flags = flags & ~0x1000 | 2;
        }
    }
    return 1;
}

void GameSetup::FUN_00647c00(Dialog *page, const Type_0063b7f0 *game)
{
    for (int i = transfers.count - 1; i >= 0; i--) {
        if (transfers.elements[i].transfer_flags & TRANSFER_SENT)
            FUN_00697ce0(transfers.elements[i].transfer_number, g_own_player);
        transfers.remove_at(i);
    }
    flags &= ~0xc;
    unsigned found;                     // (not cleared: only its bits set are looked at)
    GUID id;
    if (!FUN_0063ff70(game, &found, &id)) {
        flags = 0x100;
        send_to_others(SETUP_ALIVE, page, &field_340);
        return;
    }
    field_318 = -1;
    Look *look = g_looks[72];
    WideText text;
    text.buffer = 0;
    look_up_text(&text, DAT_00751f90);
    show_message_box(text.buffer->text, 0, 0, &field_318, look, 0, 0);
    text.release();
    close_transfer();
    flags = 0x400;
    ((ListControl *)page->control(LINES_ID))->clear();
}

int GameSetup::FUN_00647d70(Dialog *page, const Type_0063b7f0 *game, int a, int b,
                                 int rate)
{
    int i;
    for (i = 0; i < PLACES; i++) {
        place_owners[i] = game->field_24[i];
        if ((char)game->field_60[i] >= 0)
            box(page, RACES_ID + i)->select_line((char)game->field_60[i]);
    }
    int own = player_index(g_own_player) + 0x100;
    i = 0;
    while (i < PLACES && place_owners[i] >= 0 && place_owners[i] != own)
        i++;
    if (i < PLACES && place_owners[i] > 1) {
        WaitForSingleObject(DAT_00a3e9b4, INFINITE);
        ((Button *)page->control(BY_MAP_ID))->set_checked(game->field_0 & 1);
        for (i = 0; i < PLACES && place_owners[i] != -1; i++)
            if (place_owners[i] > 0xff)
                page->LS_00637670(PLAYERS_ID + i,
                                  &g_session_players.elements[place_owners[i] - 0x100].field_4);
        LSClass_0074facc names;
        names.construct();
        for (i = 0; i < g_session_players.count; i++) {
            WideText name;
            g_session_players.elements[i].field_4.to_wide(&name);
            add_text(&names, &name);
            name.release();
        }
        GUID map = game->file_ids.elements[1];
        if (!FUN_006405d0(page, own, 1, 0, &map, &names)) {
            ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
            flags = 0x200;
        } else {
            flags = 0x40;
            DAT_00a3e9d0 = a;
            FUN_0069ed10(b);
            set_tick_rate(rate);
        }
        names.destruct();
        if (flags == 0x40) {
            page->close(-1);
            game_script = 0;
            DAT_00a3e9dc = 0;
            flags = 0x40;
            return 1;
        }
    } else {
        flags = 0x200;
    }
    field_330 = 6;
    page->message(0, 0x85, 0);
    close_transfer();
    return 0;
}

int GameSetup::FUN_00648050(Dialog *page, Stream *stream)
{
    int i, number;
    DWORD bits;
    ByteText name;
    name.copy(&DAT_0075a028);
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
                good = FUN_0064b780(page, number, bits, &name);
            break;
        case SAY_SEND: {
            FileTransfer asked;
            stream->read(&asked.field_0, sizeof(GUID));
            if (player != g_own_player)
                break;
            if (transfers.count == 0) {
                asked.transfer_flags = TRANSFER_SENT | 0x10;
                asked.transfer_number = FUN_00697020(&asked.field_0, 0);
                asked.field_1c = 1;
                asked.field_20 = 0;
                asked.field_24 = 0;
                good = send_to_others(SETUP_NUMBER_10, page, &asked.transfer_number);
                if (!good)
                    break;
                transfers.add(asked);
                flags |= 8;
            } else {
                for (i = 0; i < transfers.count && good; i++) {
                    FileTransfer *transfer = &transfers.elements[i];
                    if ((transfer->transfer_flags & TRANSFER_SENT) && transfer->field_1c == 1
                        && !memcmp(&transfer->field_0, &asked.field_0, sizeof(GUID))
                        && ++transfer->field_24 > 3) {
                        good = send_to_others(SETUP_NUMBER_10, page,
                                              &transfers.elements[i].transfer_number);
                        if (good)
                            transfers.elements[i].field_24 = 0;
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
                    if (transfer->field_1c == 1) {
                        transfer->field_1c = 2;
                        FUN_006972a0(number);
                    } else if (transfer->field_1c == 2) {
                        transfer->field_20++;
                    }
                }
            }
            break;
        case SAY_COMES_AGAIN: {
            FileTransfer again;
            stream->read(&number, 4);
            stream->read(&bits, 4);
            stream->read(&again.field_0, sizeof(GUID));
            read_string(stream, &name);
            if (player != g_own_player)
                break;
            if (transfers.count == 0) {
                again.transfer_number = 0;
                again.field_20 = 0;
                again.field_24 = 0;
                again.field_1c = 0;
                again.transfer_flags = bits | TRANSFER_COMES;
                transfers.add(again);
                good = FUN_0064b780(page, number, bits, &name);
                break;
            }
            for (i = 0; i < transfers.count; i++) {
                FileTransfer *transfer = &transfers.elements[i];
                if (!memcmp(&transfer->field_0, &again.field_0, sizeof(GUID))
                    && (transfer->transfer_flags & TRANSFER_COMES)
                    && (transfer->field_1c == 1 || transfer->field_1c == 2)) {
                    FUN_00697ce0(transfer->transfer_number, transfer->field_10);
                    transfers.elements[i].field_1c = 0;
                    transfers.elements[i].transfer_number = 0;
                    transfers.elements[i].field_20 = 0;
                    transfers.elements[i].field_24 = 0;
                    good = FUN_0064b780(page, number, bits, &name);
                    break;
                }
            }
            break;
        }
        case SAY_FILES:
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
        if ((transfer->transfer_flags & TRANSFER_COMES) && transfer->field_1c == 0) {
            if (++transfer->field_24 > 3) {
                good = send_to_others(SETUP_TRANSFER, page, transfer);
                if (good)
                    transfers.elements[i].field_24 = 0;
            }
        } else if ((transfer->transfer_flags & TRANSFER_SENT) && transfer->field_1c == 1
                   && ++transfer->field_24 > 3) {
            good = send_to_others(SETUP_NUMBER_10, page, &transfers.elements[i].transfer_number);
            if (good)
                transfers.elements[i].field_24 = 0;
        }
        if (!good) {
            name.release();
            return 0;
        }
    }
    name.release();
    return 1;
}

BYTE GameSetup::FUN_00647a20(Dialog *page)
{
    unsigned i;
    if (field_31c && field_31c->FUN_00546c50_s3())
        field_31c->close(-1);
    if (field_31c && --field_31c->references == 0)
        field_31c->deleting_destructor(1);
    field_31c = 0;
    if (flags & 0x40) {
        flags = 0;
        FUN_0063cc90(&field_14c, (g_turn_flags & 0xf) == 4);
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    }
    if (field_310) {
        deallocate(field_310);
        field_310 = 0;
        field_314 = 0;
    }
    if (field_4.buckets)
        for (i = 0; i < field_4.field_8; i++)
            for (Class_0073c724::Entry *entry = field_4.buckets[i]; entry; entry = entry->field_0)
                entry->field_18.destruct();
    field_4.remove_all();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.set_size(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    transfers.FUN_0064d4c0(0, -1, 1);
    if (player_files.elements) {
        for (int count = player_files.count, j = 0; count; count--, j++)
            player_files.elements[j].field_8.destruct();
        deallocate(player_files.elements);
        player_files.elements = 0;
    }
    player_files.room = 0;
    player_files.count = 0;
    return 1;
}

// --- the session -----------------------------------------------------------------

BYTE GameSetup::FUN_00645940(Dialog *page)
{
    WideTextArray lines;
    lines.LS_00718670();
    WideText text;
    text.buffer = 0;
    text.init();
    WideText unused;
    unused.buffer = 0;
    unused.init();
    FUN_00696c90(field_310, field_314);
    if (field_310[0] != '1' && field_310[0] != 'B' && field_310[0] != 'b') {
        flags = 0x200;
        unused.release();
        text.release();
        ((LSClass_0074fc38 *)&lines)->destruct();
        return 0;
    }
    field_308 = 0;
    field_30c = 0;
    // The first lines of the places' names: free, closed and one's own
    look_up_text(&text, DAT_00751e50);
    int index = field_224.count;
    const WCHAR *line = text.buffer->text;
    field_224.set_size(index + 1, -1, 1);
    field_224.elements[index].assign(line);
    look_up_text(&text, DAT_00751e30);
    index = field_224.count;
    line = text.buffer->text;
    field_224.set_size(index + 1, -1, 1);
    field_224.elements[index].assign(line);
    ByteText name;
    name.buffer = 0;
    WideText wide, own;
    wide.buffer = 0;
    if (g_turn_flags & TURNS_LOBBY) {
        name.copy(&DAT_00789da8);
        own.copy(name.to_wide(&wide));
    } else {
        own.copy(&DAT_00789db4);
    }
    index = field_224.count;
    line = own.buffer->text;
    field_224.set_size(index + 1, -1, 1);
    field_224.elements[index].assign(line);
    own.release();
    wide.destroy();
    name.destroy();
    {
        WideText races;
        races.buffer = 0;
        look_up_text(&races, DAT_00751e04);
        line = races.buffer->text;
        lines.set_size(0, -1, 1);
        lines.LS_00718370(0, line, ';');
        races.release();
    }
    for (int i = 0; i < PLACES; i++) {
        box(page, RACES_ID + i)->list->FUN_00635070((LSClass_00759cf0 *)&lines);
        box(page, PLAYERS_ID + i)->set_shown(0);
        box(page, RACES_ID + i)->set_shown(0);
    }
    memset(place_owners, -1, sizeof place_owners);
    flags = 1;
    read_ids(0x1406);
    ((Button *)page->control(DOWNLOAD_ID))->set_checked(1);
    DAT_00a3e9e0 = now();
    unused.release();
    text.release();
    lines.destruct();
    return 1;
}

// The matchmaker told of the session: its program, its name and its id
static __forceinline void tell_session(const char *format)
{
    ByteText line;
    line.copy(&DAT_0075a028);
    ByteText session;
    session.copy(&DAT_0075a028);
    ByteText id;
    session.ref(FUN_006fcb80(&id, &DAT_00a3e938));
    ByteText name;
    const char *its = coded_text(&name, DAT_00a3e690.buffer->text, 4)->buffer->text;
    ByteText program;
    format_bytes(&line, format,
                 FUN_006fcb80(&program, &file_id("LostSouls.exe", false))->buffer->text, its,
                 session.buffer->text);
    program.release();
    name.release();
    id.release();
    FUN_00685330(line.buffer->text);
    session.release();
    line.release();
}

BYTE GameSetup::FUN_00645dc0(Dialog *page)
{
    if ((g_turn_flags & 0xf) == 4) {
        int size = FUN_00696c90(field_310, field_314);
        if (g_turn_flags & TURNS_LOBBY) {
            field_310[0] = 'B';
            tell_session(DAT_00751f54);
        } else if (g_turn_flags & 0x400000) {
            field_310[0] = 'b';
        } else {
            field_310[0] = '1';
        }
        FUN_00696ad0(field_310, size);
        field_320 = 0;
    } else if ((g_turn_flags & 0xf) == 5) {
        flags |= 0x10;
        if (g_turn_flags & TURNS_LOBBY)
            tell_session(DAT_00751f3c);
    }
    ((ListControl *)page->control(LINES_ID))->clear();
    return 1;
}

BYTE GameSetup::FUN_006469f0(Dialog *page, int place, int choice)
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
        who->list->FUN_006331e0(2);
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

BYTE GameSetup::FUN_00646fb0(Dialog *page)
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
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    for (i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].field_18 != 7)
            players--;
    if (players < 2) {
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
        return 0;
    }
    for (i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].field_18 != 7) {
            FUN_00696f40(i);
            i--;
        }
    }
    ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    for (i = transfers.count - 1; i >= 0; i--) {
        FUN_00697ce0(transfers.elements[i].transfer_number, taker(&transfers.elements[i]));
        transfers.remove_at(i);
    }
    send_state(page, SEND_NO_NEW | SEND_NOW | 1, STATE_WAITS);
    ((ListControl *)page->control(LINES_ID))->clear();
    flags = 5 << 24 | 0x100;
    MemoryStream stream(&bytes, &size, WRITE_BYTES);
    int length = FUN_00696c90(field_310, field_314);
    if (g_turn_flags & TURNS_LOBBY)
        field_310[0] = 'C';
    else if (g_turn_flags & 0x400000)
        field_310[0] = 'c';
    else
        field_310[0] = '2';
    FUN_006954b0(0);
    FUN_00696ad0(field_310, length);
    field_328 = now();
    field_320 = field_328;
    return 1;
}

BYTE GameSetup::FUN_006473b0(Dialog *page)
{
    int i;
    int size = 0;
    unsigned char *bytes = 0;
    SessionGame game;
    if ((g_turn_flags & 0x400000) && field_330 == 7) {
        Look *look = g_looks[58];
        WideText text;
        text.buffer = 0;
        look_up_text(&text, DAT_00751f24);
        Dialog *window = show_message_box(text.buffer->text, 4, 0, &field_330, look, 0, 0);
        Dialog *old = field_31c;
        field_31c = window;
        if (window)
            window->references++;
        if (old)
            old->release_reference();
        text.release();
        return 0;
    }
    if ((g_turn_flags & 0xf) == 4) {
        for (i = transfers.count - 1; i >= 0; i--) {
            FUN_00697ce0(transfers.elements[i].transfer_number, taker(&transfers.elements[i]));
            transfers.remove_at(i);
        }
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        game.field_0 = STATE_CANCELLED;
        game.FUN_0063b7f0(&stream);
        write_number(&stream, 0);
        write_number(&stream, 0);
        stream.FUN_006eef90();
        if (bytes) {
            FUN_00696a20(bytes, size);
            deallocate(bytes);
        }
        int length = FUN_00696c90(field_310, field_314);
        field_310[0] = '3';
        FUN_00696ad0(field_310, length);
        while (g_session_players.count > 1)
            FUN_00696f40(g_session_players.count - 1);
    } else if ((g_turn_flags & 0xf) == 5) {
        if ((flags & 0x100) || flags == 0x40)
            return 0;
        for (i = 0; i < g_session_players.count; i++) {
            if (g_session_players.elements[i].field_0 == g_own_player) {
                FUN_00696f40(i);
                break;
            }
        }
    }
    if (g_turn_flags & TURNS_LOBBY) {
        ByteText line;
        line.copy(&DAT_0075a028);
        ByteText room;
        format_bytes(&line, DAT_00751f84,
                     coded_text(&room, DAT_00a3e694.buffer->text, 4)->buffer->text);
        room.release();
        FUN_00685330(line.buffer->text);
        page->message(0, 0xc, 0);
        line.release();
    }
    if (g_turn_flags & 0x400000)
        FUN_00695d60();
    RunningScript *copy = game_script;
    if (copy) {
        copy->FUN_006ce200();
        deallocate(copy);
        game_script = 0;
    }
    if (field_e0.field_0)
        field_e0.field_0->release_reference();
    field_e0.field_0 = 0;
    flags = 0;
    return 1;
}

// What a session says of itself, in bytes
struct SessionText {
    __forceinline SessionText(const Type_0064cee0::Session *its)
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
    list->FUN_006326d0(list->texts.count, held.buffer->text, 0);
    held.release();
    wide.release();
    name.release();
}

// Whether that's what the one in the list says
static __forceinline int renamed(int i, const Type_0064cee0::Session *its)
{
    SessionText said(its);
    return !same(DAT_00a3e988.elements[i].field_50, said.text.buffer->text);
}

// A session the connection found, put in the list, or what it says of itself
// now. Its description's first character: '1' it's open, '3' or 8 it's over
extern "C" int __stdcall FUN_00641970(const Type_0064cee0::Session *its, DWORD *timeout,
                                      DWORD flags, ListControl *list)
{
    BYTE shown[0x104];
    ByteText text;
    text.copy(&DAT_0075a028);
    if (!its) {
        text.release();
        return 0;
    }
    int i = DAT_00a3e988.count - 1;
    while (i >= 0 && memcmp(&DAT_00a3e988.elements[i].field_0.instance, &its->instance, sizeof(GUID)))
        i--;
    if (i >= 0) {
        if (renamed(i, its) || DAT_00a3e988.elements[i].field_0.players != its->players
            || DAT_00a3e988.elements[i].field_0.most_players != its->most_players) {
            if (renamed(i, its)) {
                {
                    SessionText said(its);
                    shown[FUN_00696ea0(said.text.buffer->text, shown, 0x104)] = 0;
                }
                if (shown[0] == '1') {
                    add_session(list, (const char *)shown + 1);
                } else if (shown[0] == '3' || shown[0] == 8) {
                    int line = list->texts.count - 1;
                    for (int j = DAT_00a3e988.count - 1; j > i; j--) {
                        shown[FUN_00696ea0(DAT_00a3e988.elements[j].field_50.buffer->text,
                                           shown, 0x104)] = 0;
                        if (shown[0] == '1')
                            line--;
                    }
                    if (line >= 0)
                        list->FUN_006331e0(line);
                }
            }
            DAT_00a3e988.elements[i].field_0 = *its;
            SessionText said(its);
            DAT_00a3e988.elements[i].field_50.ref(&said.text);
        }
    } else {
        Type_0064cee0::Session session = *its;
        {
            SessionText said(its);
            text.ref(&said.text);
        }
        {
            SessionText said(its);
            shown[FUN_00696ea0(said.text.buffer->text, shown, 0x104)] = 0;
        }
        {
            Type_0064cee0 found(session, &text);
            i = DAT_00a3e988.count;
            Type_0064cee0 copy(found);
            if (i >= DAT_00a3e988.count)
                DAT_00a3e988.FUN_0064cee0(i + 1, -1, 1);
            DAT_00a3e988.elements[i].LS_0065d920(copy);
        }
        if (shown[0] == '1')
            add_session(list, (const char *)shown + 1);
    }
    DAT_00a3e988.elements[i].field_0.reserved[0] = g_frame_count;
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
            format_bytes(&number, DAT_0075201c, i++);
            set_made(numbered, join_strings(Made().to(), name, &number));
            set_made(path, resource_name(Made().to(), 0x1301, g_empty_text, numbered.buffer->text));
        }
    } else {
        set_made(path, resource_name(Made().to(), 0x1302, g_empty_text, name->buffer->text));
        while (g_index.stamp_of(path.buffer->text)) {
            format_bytes(&number, DAT_0075201c, i++);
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

int GameSetup::FUN_0064b780(Dialog *page, int number, DWORD bits,
                            const ByteText *name)
{
    ByteText path;
    path.copy(&DAT_0075a028);
    for (int i = 0; i < transfers.count; i++) {
        FileTransfer *transfer = &transfers.elements[i];
        if (!(transfer->transfer_flags & TRANSFER_COMES))
            continue;
        if (transfer->field_1c == 0 && transfer->transfer_number == 0) {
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
            FUN_006974e0(number, g_session_players.elements[0].field_0, path.buffer->text);
            if (!send_to_others(SETUP_NUMBER, page, &number)) {
                path.release();
                return 0;
            }
            transfers.elements[i].field_1c = 1;
            transfers.elements[i].field_20 = 0;
            flags = flags & ~2 | 4;
        } else if (transfer->field_1c == 1 && transfer->transfer_number == number
                   && ++transfer->field_20 > 3) {
            if (!send_to_others(SETUP_NUMBER, page, &transfers.elements[i].transfer_number)) {
                path.release();
                return 0;
            }
            transfers.elements[i].field_20 = 0;
        }
    }
    path.release();
    return 1;
}
