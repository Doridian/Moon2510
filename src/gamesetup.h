// What the menu's pages set up a game with, before it's started: the maps
// there are, who plays in each of the 15 places, and what the script of the
// game's kind says. One object, g_game_setup. Page 3 of the menu (skirmish_setup_procedure)
// uses it without a network; pages 6 and 7 (network_setup_procedure), a host's and a guest's,
// use the rest of it too, which sends and answers the machines' messages.
#ifndef E2150_GAMESETUP_H
#define E2150_GAMESETUP_H

#include <windows.h>
#include "string.h"
#include "part.h"
#include "mission.h"
#include "misheader.h"
#include "script.h"
#include "widgets.h"
#include "dialog.h"
#include "collection.h"
#include "gamestart.h"
#include "turnorders.h"

struct BlockLink;
struct SessionSettings;

// An array of ids let go of
static __forceinline void destruct_ids(IdArray *ids)
{
    set_vftable(ids, &HeldArrayBase::vftable);
    if (ids->elements) {
        deallocate(ids->elements);
        ids->elements = 0;
    }
    set_vftable(ids, &ArrayRoot::vftable);
}

// A map's header by its id, in the setup's map
struct MapHeaderEntry {
    void *deleting_destructor(unsigned flags);  // the deleting destructor
    void destruct();                    // the destructor
    FullMissionHeader &assign(const FullMissionHeader &other);  // assigned

    FullMissionHeader header;
};

// The maps' headers by their ids (MFC's CMap; vtable MapHeaderTable)
class MapHeaderTable {
public:
    struct Entry {                      // 0xd8 bytes
        Entry *next;                    // the next in its bucket, or free
        unsigned hash;                  // the key's hash
        GUID map_id;                    // the map's id
        MapHeaderEntry header;
    };

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        buckets = 0;
        bucket_count = 17;
        count = 0;
        free_entries = 0;
        blocks = 0;
        block_size = 10;
    }
    // A map's header, or 0 (MFC's Lookup)
    __forceinline MapHeaderEntry *find(const GUID *id)
    {
        unsigned hash = hash_guid(*id) % bucket_count;
        if (!buckets)
            return 0;
        for (Entry *entry = buckets[hash]; entry; entry = entry->next)
            if (!memcmp(&entry->map_id, id, sizeof *id))
                return &entry->header;
        return 0;
    }
    __forceinline void destruct_entries();      // MFC's DestructElements, of all of them
    __forceinline void remove_all();            // MFC's RemoveAll
    __forceinline void empty()          // MFC's RemoveAll, its elements destructed out of line
    {
        if (buckets)
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
                    entry->header.deleting_destructor(0);
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }
    __forceinline void make_buckets(unsigned count)     // MFC's InitHashTable
    {
        if (buckets) {
            deallocate(buckets);
            buckets = 0;
        }
        buckets = (Entry **)allocate_cleared(count * sizeof *buckets);
        memset(buckets, 0, count * sizeof *buckets);
        bucket_count = count;
    }
    __forceinline MapHeaderEntry *at(const GUID *id);   // the same, made if there's none
    void destruct();                    // the destructor
    MapHeaderTable *deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    Entry *new_entry();                 // an entry, from the free ones (MFC's NewAssoc)

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    Entry **buckets;                    // the buckets
    unsigned bucket_count;              // how many
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // how many a block has
};

// A file that's sent to another machine, or comes from it (0x28 bytes)
struct FileTransfer {
    GUID file_id;                       // the file's id
    int other_player;                   // the other machine's player
    int transfer_number;                // the transfer's number
    DWORD transfer_flags;               // bit 8: it's sent; bit 9: it comes
    int transfer_state;                 // how far it is: 0 asked for, 1 under way, 2 being stopped
    int times_stopped;
    int times_asked;
};

// Those there are (vtable FileTransferArray)
class FileTransferArray {
public:
    typedef FileTransfer Element;

    FileTransferArray *deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - index - 1;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    __forceinline void add(const FileTransfer &transfer)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = transfer;
    }
    // Whether there's one of a kind (TRANSFER_*)
    __forceinline int any(DWORD kinds)
    {
        int i = 0;
        while (i < count && !(elements[i].transfer_flags & kinds))
            i++;
        return i < count;
    }

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    FileTransfer *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The files a player lacks, or has (0x1c bytes)
struct PlayerFiles {
    __forceinline PlayerFiles()
    {
        set_vftable(&file_ids, &HeldArrayBase::vftable);
        file_ids.elements = 0;
        file_ids.grow_by = 0;
        file_ids.room = 0;
        file_ids.count = 0;
    }
    __forceinline ~PlayerFiles() { destruct_ids(&file_ids); }
    PlayerFiles *deleting_destructor(unsigned flags);  // the deleting destructor, out of line

    int player;                         // the player
    int has_all_files;
    IdArray file_ids;                   // the files' ids
};

// Those of the players (vtable PlayerFilesArray)
class PlayerFilesArray {
public:
    typedef PlayerFiles Element;

    PlayerFilesArray *deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    PlayerFiles *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A player of the session (0x28 bytes): g_session_players has them
struct SessionPlayer {
    __forceinline SessionPlayer()
    {
        name.buffer = 0;
        name.init();
#ifdef PORT                                 // a guest has the host's players from here: not what the stack had
        player_flags = 0;
#endif
    }
    __forceinline ~SessionPlayer()
    {
        name.release();
        name.buffer = 0;
    }
    __forceinline SessionPlayer(const SessionPlayer &other) { copy_construct(other); }
    SessionPlayer *copy_construct(const SessionPlayer &other);  // the copy constructor
    SessionPlayer &assign(const SessionPlayer &other);          // assigned

    int number;                         // its number
    ByteText name;                      // its name
    int data_changed;
#ifdef PORT                                 // what VC6 leaves free for the __int64: the turns'
                                            // files know
    int field_c;                        // this as a SessionMachine, so g++ mustn't lay it out
                                        // otherwise
#endif
    __int64 last_heard;                 // when it was last heard of
    BYTE player_flags;                  // 7: it's ready
#ifdef PORT
    int field_1c;
#endif
    __int64 field_20;
};

// A session that can be joined (0x54 bytes): g_sessions has them. What the
// connector says of it, in the shape of DirectPlay's DPSESSIONDESC2, then its
// address
struct SessionEntry {
    struct Session {
        DWORD size;
        DWORD flags;
        GUID instance;
        GUID application;
        DWORD most_players;
        DWORD players;
        WCHAR *name;                    // what it says of itself (read_found_session_description)
        WCHAR *password;
        DWORD reserved[2];
        DWORD user[4];
    };

    __forceinline SessionEntry()
    {
        shown_text.buffer = 0;
        shown_text.init();
    }
    __forceinline ~SessionEntry()
    {
        shown_text.release();
        shown_text.buffer = 0;
    }
    __forceinline SessionEntry(const Session &session, const ByteText *name)
    {
        this->session = session;
        shown_text.copy(name);
    }
    __forceinline SessionEntry(const SessionEntry &other) { copy_construct(other); }
    SessionEntry *copy_construct(const SessionEntry &other);    // the copy constructor
    SessionEntry &assign(const SessionEntry &other);            // assigned

    Session session;
    ByteText shown_text;
};

// The two's arrays; each only resized here
struct PlayersArray {
    typedef SessionPlayer Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    const Vftable *field_0;             // its vtable
    SessionPlayer *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

struct SessionsArray {
    typedef SessionEntry Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    SessionsArray *deleting_destructor(unsigned flags);     // the deleting destructor

    const Vftable *field_0;             // its vtable
    SessionEntry *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A script held
struct HeldScript {
    __forceinline HeldScript() : script(0) {}
    __forceinline ~HeldScript()
    {
        if (script)
            script->release_reference();
    }
    __forceinline void take(LoadedScript *script)
    {
        if (this->script)
            this->script->release_reference();
        this->script = script;
    }
    HeldScript *deleting_destructor(unsigned flags);  // the deleting destructor, out of line

    LoadedScript *script;
};

// The setup (0x348 bytes)
class GameSetup {
public:
    enum { PLACES = 15 };
    enum { PLAYERS_ID = 0x52d, RACES_ID = 0x53e };      // the places' boxes

    GameSetup *construct();             // the constructor
    void destruct();                    // the destructor
    // A map chosen (choose_map), and who plays on it without a network: the
    // player in the first place, a script in the second
    BYTE choose_map_alone(Dialog *page, int line);
    // Who plays in a place, chosen: a player of the machine's is in one place
    void choose_place_owner(Dialog *page, int place, int who);
    BYTE start_alone(Dialog *page);          // the game started without a network
    // Between machines (src/setupnetwork.cpp). The host's page and a guest's:
    BYTE make_session_page(Dialog *page);       // a session's page made
    BYTE show_received_lines(Dialog *page);     // the lines that came shown; 0 once it's over
    BYTE guest_tick(Dialog *page);              // a guest's time: 0 once the host is lost
    BYTE host_tick(Dialog *page);               // the host's
    BYTE host_map_changed(Dialog *page, int a);         // the host's map changed: all places anew
    BYTE host_script_changed(Dialog *page, int a);      // its script changed
    BYTE change_races(Dialog *page, int a, int b);          // its players' races
    BYTE ask_for_place(Dialog *page, int place); // a free place asked for
    BYTE switch_races_box(Dialog *page);        // the races' box turned on or off
    BYTE stop_receiving_files(Dialog *page, int tell);  // the files that come given up
    void stop_sending_to(int player);           // what's sent to a player given up
    void file_coming(int player, int transfer);     // a file that was asked for comes
    void stop_sending_file(int player);         // one is sent no more
    // A message to the others (SETUP_*); 0 if the session's lost
    int send_to_others(int message, Dialog *page, const void *data);
    BYTE show_joined_session(Dialog *page);      // a session joined: its page's first look
    BYTE tell_session_opened(Dialog *page);      // that it's open, or joined, told
    BYTE choose_place_box(Dialog *page, int place, int choice);      // a place's box: the choice
    BYTE begin_countdown(Dialog *page);          // the seconds before the start begin
    BYTE leave_session(Dialog *page);            // the session left: 0 if not
    BYTE leave_page(Dialog *page);             // the page left: all of it emptied
    // The messages come read. A guest's: the state the host sends
    int read_guest_messages(Dialog *page);
    int begin_as_guest(const SessionSettings *game);  // the first: 0 if the programs differ
    int begin_session_game(Dialog *page, const SessionSettings *game, int a, int b, int rate);
                                                // the game starts
    void prepare_session_game(Dialog *page, const SessionSettings *game);   // it's about to
    int read_transfer_messages(Dialog *page, Stream *stream);           // what's said to each
    int take_session_settings(Dialog *page, const SessionSettings *game, int *missing,
                      unsigned *changed);       // what has changed
    int ask_for_missing_file(Dialog *page);     // a file that's missing asked for
    void show_file_coming(Dialog *page);        // that it comes, shown
    void show_places(Dialog *page, int missing);            // the places shown
    void show_host_game(Dialog *page, const SessionSettings *game, unsigned changed);
    int receive_file(Dialog *page, int transfer, DWORD bits, const ByteText *name);
                                                // a file comes: 0 if the session's lost
    // The host's: what the players sent
    int read_host_messages(Dialog *page);
    void choice_received(Dialog *page, int player, int place, int race);        // a choice
    void send_file(Dialog *page, int player, int index, GUID *id, DWORD bits);
                                                // a file sent to it
    int start_hosted_game(Dialog *page);       // the game started
    // The state sent by the host; what: SEND_*, more: more of its bits
    int send_state(Dialog *page, DWORD what, int more);
    void fill_session_game(SessionSettings *game, Dialog *page);    // it, made of the page
    void ask_for_host_missing_files();  // the files the host lacks asked for
    int show_host_places(Dialog *page, int now);       // the places shown
    int host_transfer_told(int transfer, int player, int over);  // a transfer's news: the host's,
    int guest_transfer_told(int transfer, int player, int over);  // and a guest's

    __forceinline int races_open()      // whether the kind of game lets the races be chosen
    {
        return game_script && call_script_event(game_script, 9);
    }
    __forceinline void close_transfer()     // its window
    {
        if (transfer_window) {
            transfer_window->close(-1);
            transfer_window = 0;
        }
    }
    __forceinline int receive();        // a message come put in message_buffer: its size, or 0

    // The session's over, and why: 6 it was lost
    __forceinline void lose(int why)
    {
        flags = 0x200;
        end_reason = why;
    }
    // The game started with the map, the script and the places; the names are
    // the players'
    int start_game(Dialog *page, int own, BYTE network, BYTE chosen, const GUID *map,
                   WideTextList *names);
    void read_ids(unsigned resource);       // the ids a text file lists put in listed_ids

    // The game's kinds, the maps and the players' lists read and shown, for a
    // session or without a network: 0 if there's nothing to choose
    int fill_setup_page(Dialog *page, int session);
    void choose_map(Dialog *page, int index);               // a map chosen,
    void choose_kind(Dialog *page, int kind);               // a kind,
    void choose_option(Dialog *page, int which, int state);         // one of its choices

    int find_missing_file(const struct SessionSettings *game, unsigned *found, GUID *missing);
                                        // whether a file the session's game needs isn't here

    __forceinline int ready(Dialog *page);
    __forceinline void show_races(Dialog *page);
    __forceinline void show_resources(Dialog *page, WideText *text);
    __forceinline void drop_script();
    __forceinline void leave_script();
    __forceinline void empty();

    DWORD flags;                        // bits: 0 at first; 2 and 3 files are awaited, 4 none
                                        // is, 6 it's closed, 9 the session is lost
    MapHeaderTable map_headers;         // the maps seen so far
    FullMissionHeader chosen_map;       // the map chosen
    HeldScript kind_script;             // the script of the game's kind,
    RunningScript *game_script;         // and its running copy
    IdArray map_ids;                    // the maps' ids, by the list's lines
    IdArray kind_ids;
    IdArray listed_ids;                 // the ids a file lists
    IdArray field_124;
    IdArray computer_scripts;           // the computer players' scripts
    GameStart game_start;               // what the game's started with
    WideTextArray player_box_lines;
    GUID host_kind_id;                  // at a guest's, what the host's game is made of: its
    GUID host_map_id;                   // kind, its map
    GUID host_land_id;                  // and the map's .lnd
    FileTransferArray transfers;        // the files under way
    PlayerFilesArray player_files;      // the files each player lacks
    int place_owners[PLACES];           // who's in a place: -1 closed, 0 nobody, 1 to script_count
                                        // a script, then the machine's own; 0x100 and more a
                                        // player
    int place_numbers[PLACES];          // that player's number
    int script_count;                   // how many scripts there are
    int guest_race;                     // the race a guest has chosen
    BYTE *message_buffer;               // where a message that came is put,
    int message_size;                   // and its size
    int answer;                         // the answer to the message shown, -1 before
    Dialog *message_window;             // a window held
    __int64 last_sent;                  // when it was last sent to the others
    __int64 start_asked;                // when the game's start was asked for
    int end_reason;                     // what's shown once the session is over
    Dialog *transfer_window;            // the window that shows a transfer, or 0
    int field_338;
    int field_33c;
    int missing_kind;                   // what a guest lacks, which it tells the host: 0 nothing
    Dialog *session_page;               // the session's page
};

// Whether the players' races are given by the map: the box is on and the
// script of the game's kind lets it
__forceinline int GameSetup::ready(Dialog *page)
{
    return ((Button *)page->control(0x553))->is_checked() && game_script
           && !call_script_event(game_script, 9);
}

extern "C" GameSetup g_game_setup;

__forceinline void MapHeaderTable::remove_all()
{
    if (buckets)
        deallocate(buckets);
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks->free_chain();
    blocks = 0;
}

#endif
