// The game object WinMain makes on its stack (GameProgram::construct, GameProgram::destruct): what is
// set up before a game and let go of after the last, and the pieces around
// it: the saved games' version, saving under a name, and the static objects
// made before WinMain that are the game's own.
#include <stdlib.h>
#include <windows.h>
#include <stdio.h>
#include "player.h"
#include "levels.h"
#include "mapview.h"
#include "game.h"
#include "mission.h"
#include "params.h"
#include "string.h"
#include "stream.h"
#include "collection.h"
#include "console.h"
#include "state.h"
#include "daystats.h"
#include "saved.h"
#include "index.h"
#include "globals.h"
#include "gamestate.h"
#include "../port/runtime/filefaults.h"


// --- the static strings and arrays ------------------------------------------

// A static string's destructor: the count is read again after it's written,
// which volatile is for
#define STRING(string, destroyed)                                               \
    extern "C" ByteText string;                                                 \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        ByteText::Buffer *buffer = string.buffer;                               \
        if (buffer) {                                                           \
            buffer->references--;                                               \
            if (!*(volatile unsigned *)&buffer->references)                     \
                deallocate(buffer);                                             \
        }                                                                       \
        string.buffer = 0;                                                      \
    }

STRING(g_autosave_title_text, destruct_autosave_title_text)
STRING(g_autosave_name_text, destruct_autosave_name_text)
STRING(g_autosave_message_text, destruct_autosave_message_text)
STRING(g_end_mission_save_extension, destruct_end_mission_save_extension)
STRING(g_saved_game_extension, destruct_saved_game_extension)
STRING(g_quick_save_extension, destruct_quick_save_extension)

// An array of plain elements (the shape of MFC's CArray), known by its
// destructor's vtable: let go of, and its deleting destructor
#define ARRAY(Class, deleting)                                                  \
    class Class {                                                               \
    public:                                                                     \
        static const Vftable vftable;                                           \
                                                                                \
        inline void destruct()                                                  \
        {                                                                       \
            set_vftable(this, &vftable);                                        \
            if (elements) {                                                     \
                deallocate(elements);                                           \
                elements = 0;                                                   \
            }                                                                   \
            set_vftable(this, &ArrayRoot::vftable);                             \
        }                                                                       \
        Class *deleting(unsigned flags);                                        \
                                                                                \
        Vftable *field_0;               /* the vtable */                        \
        BYTE *elements;                 /* the elements */                      \
        int count;                      /* how many */                          \
        int room;                       /* room for how many */                 \
        int grow_by;                    /* the step it grows by */              \
    };                                                                          \
    Class *Class::deleting(unsigned flags)                                      \
    {                                                                           \
        destruct();                                                             \
        if (flags & 1)                                                          \
            deallocate(this);                                                   \
        return this;                                                            \
    }

ARRAY(WinMainArray, own_deleting_destructor)
ARRAY(MessageTimeArrayBase, own_deleting_destructor)
ARRAY(RectangleArray, own_deleting_destructor)
ARRAY(HeldArrayBase, own_deleting_destructor)

// The one WinMain has of its own, destroyed out of line
extern "C" void OBJECT_FIRST destruct_word_array_called(WinMainArray *array)
{
    array->destruct();
}

// A static one's destructor
#define ARRAY_GONE(array, Class, destroyed)                                     \
    extern "C" Class array;                                                     \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        array.destruct();                                                       \
    }

ARRAY_GONE(g_campaign_values, MessageTimeArrayBase, destruct_campaign_values)
ARRAY_GONE(g_loaded_level_edges, RectangleArray, destruct_loaded_level_edges)
ARRAY_GONE(g_saved_level_ids, HeldArrayBase, destruct_saved_level_ids)
ARRAY_GONE(g_checked_level_edges, RectangleArray, destruct_checked_level_edges)

// The files' ids' destructor, out of line (src/part.h)
void IdArray::destruct()
{
    ((HeldArrayBase *)this)->destruct();
}

ByteTextArrayBase *ByteTextArrayBase::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" ByteTextArrayBase g_saved_level_names;

extern "C" void destruct_saved_level_names()
{
    g_saved_level_names.destruct();
}

// A console record's destructor, out of line (src/console.h)
void ConsoleEntry::destruct_called()
{
    drop(help);
    drop(name);
}

// --- the static handles -----------------------------------------------------

// Bits of g_closed_tick_handles say which handles have closed already
extern "C" BYTE g_closed_tick_handles;

#define HANDLE_OF(handle_, bit, made, destroyed)                                \
    extern "C" OwnedHandle handle_;                                             \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        if (!(g_closed_tick_handles & bit)) {                                   \
            g_closed_tick_handles |= bit;                                       \
            handle_.close();                                                    \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        handle_.handle = 0;                                                     \
        atexit(destroyed);                                                \
    }

HANDLE_OF(g_tick_mutex, 1, clear_tick_mutex, close_tick_mutex)
HANDLE_OF(g_tick_thread_end, 2, clear_tick_thread_end, close_tick_thread_end)
HANDLE_OF(g_not_paused_event, 4, clear_not_paused_event, close_not_paused_event)

void OwnedHandle::set_event(int set)
{
    if (set)
        SetEvent(handle);
    else
        ResetEvent(handle);
}

// --- the times --------------------------------------------------------------

extern "C" void measure_clock_rate();   // measures it (src/clock.cpp)

inline unsigned __int64 counts(unsigned milliseconds)
{
    if (g_clock_rate == 0)
        measure_clock_rate();
    return (unsigned)g_clock_rate * milliseconds;
}

// An interval of the clock's, in its counts, from milliseconds
#define INTERVAL(interval, milliseconds, made)                                  \
    extern "C" volatile __int64 interval;                                       \
    extern "C" void made()                                                      \
    {                                                                           \
        interval = counts(milliseconds);                                        \
    }

INTERVAL(g_shortest_frame_interval, 50, set_first_shortest_frame_interval)
INTERVAL(g_longest_frame_interval, 200, set_first_longest_frame_interval)
INTERVAL(g_tick_length, 50, set_first_tick_length)

// --- what's made as the program starts --------------------------------------

// The ticks' thread (src/winmain.cpp), not started
extern "C" HANDLE g_tick_thread;
extern "C" unsigned g_tick_thread_id;
extern "C" void clear_tick_thread()
{
    g_tick_thread = 0;
    g_tick_thread_id = 0;
}

// What the processor can do, found out
struct ProcessorCheck {
    ProcessorCheck *construct();        // the constructor

    BYTE unknown_00[4];
};
extern "C" ProcessorCheck g_processor_check;
extern "C" void construct_processor_check()
{
    g_processor_check.construct();
}

// Windows' version, asked for
struct WindowsVersion {
    WindowsVersion *construct();        // the constructor
};
extern "C" OSVERSIONINFO g_windows_version;
WindowsVersion *WindowsVersion::construct()
{
    g_windows_version.dwOSVersionInfoSize = sizeof g_windows_version;
    GetVersionEx(&g_windows_version);
    return this;
}

extern "C" WindowsVersion g_windows_version_check;
extern "C" void construct_windows_version_check()
{
    g_windows_version_check.construct();
}

// Whether the game's installed, and its last archive the right one
struct InstallCheck {
    InstallCheck *construct(int what);      // the constructor
};
extern "C" InstallCheck g_install_check;
extern "C" InstallCheck g_archive_check;
extern "C" void construct_install_check()
{
    g_install_check.construct(0);
}

extern "C" void construct_archive_check()
{
    g_archive_check.construct(1);
}

// What's written of a crash
struct CrashHandler {
    CrashHandler *construct(int a); // the constructor: Windows is to tell it
    void destruct();                    // the destructor: its file closed
};
extern "C" CrashHandler g_crash_handler;
extern "C" HANDLE g_crash_file;         // its file

#pragma inline_depth(0)
void CrashHandler::destruct()
{
    if (g_crash_file != INVALID_HANDLE_VALUE)
        CloseHandle(g_crash_file);
}

extern "C" void destruct_crash_handler()
{
    g_crash_handler.destruct();
}
#pragma inline_depth()

extern "C" void construct_crash_handler()
{
    g_crash_handler.construct(0);
    atexit(destruct_crash_handler);
}

// The game's keys of the registry, the player's and the machine's: their
// name from the resources
extern "C" HKEY g_kept_registry_root;   // set back to none only: the two roots stay open
extern "C" HKEY g_kept_registry_read_root;
extern "C" HINSTANCE g_instance;        // the texts' module

static inline void make_from(ByteText &string, unsigned id, char *text)
{
    unsigned length = LoadStringA(g_instance, id, text, 255);
    string.make(text, length);
}

extern "C" void close_registry_roots()
{
    if (g_registry_root == g_kept_registry_root)
        g_registry_root = 0;
    if (g_registry_read_root == g_kept_registry_read_root)
        g_registry_read_root = 0;
    if (g_kept_registry_root)
        RegCloseKey(g_kept_registry_root);
    g_kept_registry_root = 0;
    if (g_kept_registry_read_root)
        RegCloseKey(g_kept_registry_read_root);
    g_kept_registry_read_root = 0;
}

extern "C" void open_registry_roots()
{
    g_kept_registry_root = 0;
    g_kept_registry_read_root = 0;
    DWORD disposition;
    char text[256];
    ByteText name;
    make_from(name, 0x1f00, text);
    RegCreateKeyExA(HKEY_CURRENT_USER, name.chars(), 0, 0, 0, KEY_ALL_ACCESS, 0, &g_registry_root,
                    &disposition);
    name.release();
    make_from(name, 0x1f00, text);
    RegCreateKeyExA(HKEY_LOCAL_MACHINE, name.chars(), 0, 0, 0, KEY_READ, 0, &g_registry_read_root,
                    &disposition);
    name.release();
    atexit(close_registry_roots);
}

// The empty strings that every other one starts from
extern "C" BYTE g_empty_strings_made;

extern "C" void destruct_empty_byte_text()
{
    if (!(g_empty_strings_made & 1)) {
        g_empty_strings_made |= 1;
        g_empty_byte_text.destroy();
    }
}

extern "C" void construct_empty_byte_text()
{
    g_empty_byte_text.make(g_empty_text);
    atexit(destruct_empty_byte_text);
}

extern "C" void destruct_empty_wide_text_kept()
{
    if (!(g_empty_strings_made & 2)) {
        g_empty_strings_made |= 2;
        g_empty_wide_text_kept.destroy();
    }
}

extern "C" void construct_empty_wide_text_kept()
{
    g_empty_wide_text_kept.make(g_empty_wide_text);
    atexit(destruct_empty_wide_text_kept);
}

// The index of the files
extern "C" const char g_lost_souls_exe_name[]; // the program's name,
extern "C" const char g_game_name[]; // its title
extern "C" const char DAT_0075eda8[]; // and its id
extern "C" void destruct_index()
{
    g_index.destruct();
}

extern "C" void construct_index()
{
    char data_text[256];
    char search_text[256];
    char key_text[256];
    ByteText data;
    make_from(data, 0x1f11, data_text);
    ByteText search;
    make_from(search, 0x1f10, search_text);
    ByteText key;
    make_from(key, 0x1f03, key_text);
    g_index.construct(g_lost_souls_exe_name, g_game_name, DAT_0075eda8, 0x4745, key.chars(),
                      search.chars(), data.chars());
    key.destroy();
    search.destroy();
    data.release();
    atexit(destruct_index);
}

// The console
extern "C" void destruct_console()
{
    g_console.destruct_called();
}

extern "C" void construct_console()
{
    g_console.construct();
    atexit(destruct_console);
}

// --- the parameters and the rest --------------------------------------------

extern "C" BYTE g_ended_records;        // bit 0: the parameters gone, bit 1: g_mission_records

extern "C" void destruct_parameters()
{
    if (!(g_ended_records & 1)) {
        g_ended_records |= 1;
        g_parameters.destruct_called();
    }
}

extern "C" void construct_parameters()
{
    g_parameters.construct();
    atexit(destruct_parameters);
}

// The records of a mission's players (src/results.cpp)
extern "C" void destruct_mission_records()
{
    if (!(g_ended_records & 2)) {
        g_ended_records |= 2;
        set_vftable(&g_mission_records, &PartStatisticsArrayBase::vftable);
        PartStatistics *element = g_mission_records.elements;
        if (element) {
            for (int count = g_mission_records.count; count; count--, element++)
                element->player_name.destroy();
            deallocate(g_mission_records.elements);
            g_mission_records.elements = 0;
        }
        set_vftable(&g_mission_records, &ArrayRoot::vftable);
    }
}

extern "C" void construct_mission_records()
{
    g_mission_records.elements = 0;
    g_mission_records.grow_by = 0;
    g_mission_records.room = 0;
    g_mission_records.count = 0;
    set_vftable(&g_mission_records, &PartStatisticsArray::vftable);
    atexit(destruct_mission_records);
}

// The progress window (src/saved.cpp), let go of as the program ends
extern "C" Counted *g_progress_window;
extern "C" BYTE g_ended_progress_window;

// An object of that root, given up by its own function: the last reference
// deletes it, after a test of `this`
struct Released : public Counted {
    inline void give_up()
    {
        if (--references == 0) {
            if (this)
                deleting_destructor(1);
        }
    }
};

extern "C" void release_progress_window()
{
    if (!(g_ended_progress_window & 1)) {
        g_ended_progress_window |= 1;
        if (g_progress_window)
            ((Released *)g_progress_window)->give_up();
    }
}

extern "C" void clear_progress_window()
{
    g_progress_window = 0;
    atexit(release_progress_window);
}


extern "C" void clear_all_level_edges()
{
    g_all_level_edges.left = 0;
    g_all_level_edges.top = 0;
    g_all_level_edges.right = 0;
    g_all_level_edges.bottom = 0;
}

// Whether the version a game was saved by (the high word of g_loaded_game_version: the
// major in its low byte, the minor in its high) is this one or later
extern "C" int save_is_at_least(int major, int minor)
{
    DWORD version = g_loaded_game_version;
    int saved = LOBYTE(HIWORD(version));
    if (saved < major)
        return 0;
    if (saved > major)
        return 1;
    return (int)(version >> 24) >= minor;
}

// --- the console's ----------------------------------------------------------


extern "C" const char g_two_words_format[];

extern "C" int save_game_command(const char *text)
{
    char file[256];
    char title[256];
    if (sscanf(text, g_two_words_format, file, title) != 2)
        return 0;
    ByteText bytes;
    WideText wide;
    bytes.make(title);
    bytes.to_wide(&wide);
    int saved;
    {
        WideText held;
        held.copy(&wide);
        saved = save_game_called(file, held.buffer->text, 1);
        held.release();
    }
    wide.destroy();
    bytes.release();
    return saved;
}

extern "C" void EnableEndMissionButton_1088(Mission *mission, int enable);

extern "C" void end_mission_command(int enable)
{
    if (g_current_level && g_current_level->mission)
        EnableEndMissionButton_1088(g_current_level->mission, enable);
}

extern "C" int load_game_command(const char *file)
{
    return load_game_called(file, 1);
}

extern "C" int g_saves_itself;          // whether the game saves itself, and
extern "C" int g_minutes_between_saves;  // after how many minutes
extern "C" int g_saving_commands_added;  // whether the commands were registered

struct Registered : public ConsoleEntry {
    inline ~Registered() { destruct_called(); }
};

extern "C" void add_saving_commands()
{
    g_saving_commands_added = Registered().set_int_text_function("Game.SaveGame", save_game_command)->add()
        && Command().set_int_text_function("Game.LoadGame", load_game_command)->add()
        && Command().set_int_function("Game.SetTime", set_time_of_day)->limits(0, 0xff)
               ->add()
        && Command().add_int("Game.UseAutoSave", g_saves_itself)->add()
        && Command().add_int("Game.AutoSaveTime", g_minutes_between_saves)->add()
        && Command().set_int_function("World.EndMission", end_mission_command)->add();
}

// --- the last saved game ----------------------------------------------------

extern "C" int save_restart_game()
{
    return save_last();
}

extern "C" int is_paused();
extern "C" void pause_game(int pause);

extern "C" int load_restart_game()
{
    ByteText file;
    file.init();
    saved_game_path(&file, 999999);
    int loaded = load_game_called(file.buffer->text, 0);
    if (is_paused())
        pause_game(0);
    file.release();
    return loaded;
}

// --- WinMain's object -------------------------------------------------------

extern "C" int start_terrain();
extern "C" int set_visit_counters();
extern "C" void set_up_search_budgets();
extern "C" void ScriptNatives_RegisterAll();
extern "C" void fill_command_types();   // the commands' types (src/command.cpp)
extern "C" void fill_circle_rows();
extern "C" void fill_rank_values();

extern "C" int end_terrain();
extern "C" void let_go_of_script_types();

class GameProgram {
public:
    GameProgram *construct();           // the constructor
    void destruct();                    // the destructor
};

GameProgram *GameProgram::construct()
{
    g_world_tick = 0;
    g_current_level = 0;
    g_interface = 0;
    memset(g_levels, 0, 3 * sizeof *g_levels);
    memset(g_players, 0, 16 * sizeof *g_players);
    g_game_state = GAME_NOT_YET;
    g_levels[3] = 0;
    start_terrain();
    load_map_colours(0x1604, 0x1605);
    set_visit_counters();
    if (!g_parameters.load_file())
        moon_end_without("The game's parameters (units, weapons, research)");
    set_up_search_budgets();
    ScriptNatives_RegisterAll();
    fill_command_types();
    fill_circle_rows();
    fill_rank_values();
    return this;
}

void GameProgram::destruct()
{
    write_player_file();
    forget_objects_by_number();
    close_map();
    destroy_level(0, 1);
    destroy_player(0);
    if (g_interface) {
        g_interface->deleting_destructor(1);
        g_interface = 0;
    }
    forget_campaign();
    FUN_004142a0();
    end_terrain();
    CampaignState().clear();
    CampaignState().clear_choices();
    let_go_of_script_types();
}
