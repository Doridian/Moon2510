// The game object WinMain makes on its stack (Type_00463280::construct, Type_00463280::destruct): what is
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

STRING(g_autosave_title_text, FUN_00464d10)
STRING(DAT_007679cc, FUN_00464d40)
STRING(DAT_007679d0, FUN_00464d70)
STRING(DAT_007679a8, FUN_00465d00)
STRING(g_saved_game_extension, FUN_004679b0)
STRING(DAT_00767950, FUN_00468030)

// An array of plain elements (the shape of MFC's CArray), known by its
// destructor's vtable: let go of, and its deleting destructor
#define ARRAY(Class, deleting)                                                  \
    class Class {                                                               \
    public:                                                                     \
        static const Vftable vftable;                                           \
                                                                                \
        __forceinline void destruct()                                           \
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

ARRAY(Class_0072b6c4, FUN_0040a520)
ARRAY(Class_007309a0, FUN_004644f0)
ARRAY(RectangleArray, own_deleting_destructor)
ARRAY(HeldArrayBase, FUN_00466aa0)

// The one WinMain has of its own, destroyed out of line
extern "C" void __fastcall FUN_0040a4f0(Class_0072b6c4 *array)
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

ARRAY_GONE(g_campaign_values, Class_007309a0, FUN_004644b0)
ARRAY_GONE(DAT_007679b0, RectangleArray, FUN_00465550)
ARRAY_GONE(DAT_00767978, HeldArrayBase, FUN_00466ae0)
ARRAY_GONE(DAT_00767960, RectangleArray, FUN_00466cf0)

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

extern "C" ByteTextArrayBase DAT_00767990;

extern "C" void FUN_00466b20()
{
    DAT_00767990.destruct();
}

// A console record's destructor, out of line (src/console.h)
void ConsoleEntry::destruct_called()
{
    drop(help);
    drop(name);
}

// --- the static handles -----------------------------------------------------

// Bits of DAT_00759f04 say which handles have closed already
extern "C" BYTE DAT_00759f04;

#define HANDLE_OF(handle_, bit, made, destroyed)                                \
    extern "C" OwnedHandle handle_;                                             \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        if (!(DAT_00759f04 & bit)) {                                            \
            DAT_00759f04 |= bit;                                                \
            handle_.close();                                                    \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        handle_.handle = 0;                                                     \
        atexit(destroyed);                                                \
    }

HANDLE_OF(g_tick_mutex, 1, FUN_0040a570, FUN_0040a590)
HANDLE_OF(g_tick_thread_end, 2, FUN_0040a5d0, FUN_0040a5f0)
HANDLE_OF(g_not_paused_event, 4, FUN_0040a630, FUN_0040a650)

void OwnedHandle::FUN_004639c0(int set)
{
    if (set)
        SetEvent(handle);
    else
        ResetEvent(handle);
}

// --- the times --------------------------------------------------------------

extern "C" int g_clock_rate;            // the clock's rate in kHz, 0 until it's measured
extern "C" void measure_clock_rate();   // measures it (src/clock.cpp)

__forceinline unsigned __int64 counts(unsigned milliseconds)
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

INTERVAL(g_shortest_frame_interval, 50, FUN_0040a690)
INTERVAL(g_longest_frame_interval, 200, FUN_0040a6c0)
INTERVAL(g_tick_length, 50, FUN_0040a6f0)

// --- what's made as the program starts --------------------------------------

// The ticks' thread (src/winmain.cpp), not started
extern "C" HANDLE g_tick_thread;
extern "C" unsigned DAT_00759f0c;
extern "C" void FUN_0040a560()
{
    g_tick_thread = 0;
    DAT_00759f0c = 0;
}

// What the processor can do, found out
struct ProcessorCheck {
    ProcessorCheck *construct();        // the constructor

    BYTE unknown_00[4];
};
extern "C" ProcessorCheck DAT_00759edc;
extern "C" void FUN_00409910()
{
    DAT_00759edc.construct();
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

extern "C" WindowsVersion LSDAT_0077ae26;
extern "C" void FUN_0040b560()
{
    LSDAT_0077ae26.construct();
}

// Whether the game's installed, and its last archive the right one
struct InstallCheck {
    InstallCheck *construct(int what);      // the constructor
};
extern "C" InstallCheck LSDAT_0077ae25;
extern "C" InstallCheck DAT_0075a024;
extern "C" void LS_0040b860()
{
    LSDAT_0077ae25.construct(0);
}

extern "C" void FUN_0040ba60()
{
    DAT_0075a024.construct(1);
}

// What's written of a crash
struct CrashHandler {
    CrashHandler *construct(int a); // the constructor: Windows is to tell it
    void destruct();                    // the destructor: its file closed
};
extern "C" CrashHandler DAT_0075a018;
extern "C" HANDLE g_crash_file;         // its file

#pragma inline_depth(0)
void CrashHandler::destruct()
{
    if (g_crash_file != INVALID_HANDLE_VALUE)
        CloseHandle(g_crash_file);
}

extern "C" void FUN_0040b650()
{
    DAT_0075a018.destruct();
}
#pragma inline_depth()

extern "C" void FUN_0040b630()
{
    DAT_0075a018.construct(0);
    atexit(FUN_0040b650);
}

// The game's keys of the registry, the player's and the machine's: their
// name from the resources
extern "C" HKEY DAT_00759fd0;           // set back to none only: the two roots stay open
extern "C" HKEY DAT_00759fd4;
extern "C" HINSTANCE g_instance;        // the texts' module

static __forceinline void make_from(ByteText &string, unsigned id, char *text)
{
    unsigned length = LoadStringA(g_instance, id, text, 255);
    string.make(text, length);
}

extern "C" void FUN_0040b7b0()
{
    if (g_registry_root == DAT_00759fd0)
        g_registry_root = 0;
    if (g_registry_read_root == DAT_00759fd4)
        g_registry_read_root = 0;
    if (DAT_00759fd0)
        RegCloseKey(DAT_00759fd0);
    DAT_00759fd0 = 0;
    if (DAT_00759fd4)
        RegCloseKey(DAT_00759fd4);
    DAT_00759fd4 = 0;
}

extern "C" void FUN_0040b660()
{
    DAT_00759fd0 = 0;
    DAT_00759fd4 = 0;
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
    atexit(FUN_0040b7b0);
}

// The empty strings that every other one starts from
extern "C" BYTE g_empty_strings_made;
extern "C" const WCHAR g_empty_wide_text[];

extern "C" void FUN_0040b870()
{
    if (!(g_empty_strings_made & 1)) {
        g_empty_strings_made |= 1;
        g_empty_byte_text.destroy();
    }
}

extern "C" void FUN_0040b810()
{
    g_empty_byte_text.make(g_empty_text);
    atexit(FUN_0040b870);
}

extern "C" void LS_0040bb50()
{
    if (!(g_empty_strings_made & 2)) {
        g_empty_strings_made |= 2;
        g_empty_wide_text_kept.destroy();
    }
}

extern "C" void LS_0040baf0()
{
    g_empty_wide_text_kept.make(g_empty_wide_text);
    atexit(LS_0040bb50);
}

// The index of the files
extern "C" const char g_lost_souls_exe_name[]; // the program's name,
extern "C" const char g_game_name[]; // its title
extern "C" const char LSDAT_0075eda8[]; // and its id
extern "C" void FUN_0040ba50()
{
    g_index.destruct();
}

extern "C" void FUN_0040b8b0()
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
    g_index.construct(g_lost_souls_exe_name, g_game_name, LSDAT_0075eda8, 0x4745, key.chars(),
                      search.chars(), data.chars());
    key.destroy();
    search.destroy();
    data.release();
    atexit(FUN_0040ba50);
}

// The console
extern "C" void FUN_0040ba90()
{
    g_console.destruct_called();
}

extern "C" void FUN_0040ba70()
{
    g_console.construct();
    atexit(FUN_0040ba90);
}

// --- the parameters and the rest --------------------------------------------

extern "C" BYTE DAT_00767a30;           // bit 0: the parameters gone, bit 1: g_mission_records

extern "C" void FUN_00463120()
{
    if (!(DAT_00767a30 & 1)) {
        DAT_00767a30 |= 1;
        g_parameters.destruct_called();
    }
}

extern "C" void FUN_00463100()
{
    g_parameters.construct();
    atexit(FUN_00463120);
}

// The records of a mission's players (src/results.cpp)
extern "C" void FUN_00463170()
{
    if (!(DAT_00767a30 & 2)) {
        DAT_00767a30 |= 2;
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

extern "C" void FUN_00463140()
{
    g_mission_records.elements = 0;
    g_mission_records.grow_by = 0;
    g_mission_records.room = 0;
    g_mission_records.count = 0;
    set_vftable(&g_mission_records, &PartStatisticsArray::vftable);
    atexit(FUN_00463170);
}

// The progress window (src/saved.cpp), let go of as the program ends
extern "C" Counted *g_progress_window;
extern "C" BYTE DAT_00767a24;

// An object of that root, given up by its own function: the last reference
// deletes it, after a test of `this`
struct Released : public Counted {
    __forceinline void give_up()
    {
        if (--references == 0) {
            if (this)
                deleting_destructor(1);
        }
    }
};

extern "C" void FUN_00463240()
{
    if (!(DAT_00767a24 & 1)) {
        DAT_00767a24 |= 1;
        if (g_progress_window)
            ((Released *)g_progress_window)->give_up();
    }
}

extern "C" void FUN_00463220()
{
    g_progress_window = 0;
    atexit(FUN_00463240);
}


extern "C" void FUN_00463200()
{
    g_all_level_edges.left = 0;
    g_all_level_edges.top = 0;
    g_all_level_edges.right = 0;
    g_all_level_edges.bottom = 0;
}

// Whether the version a game was saved by (the high word of g_loaded_game_version: the
// major in its low byte, the minor in its high) is this one or later
extern "C" DWORD g_loaded_game_version;

extern "C" int __stdcall save_is_at_least(int major, int minor)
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


extern "C" const char DAT_00740e1c[];

extern "C" int __stdcall FUN_00462da0(const char *text)
{
    char file[256];
    char title[256];
    if (sscanf(text, DAT_00740e1c, file, title) != 2)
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

extern "C" void __stdcall EnableEndMissionButton_873(Mission *mission, int enable);

extern "C" void __stdcall FUN_00462df0(int enable)
{
    if (g_current_level && g_current_level->mission)
        EnableEndMissionButton_873(g_current_level->mission, enable);
}

extern "C" int __stdcall FUN_00462e20(const char *file)
{
    return load_game_called(file, 1);
}

extern "C" int g_saves_itself;          // whether the game saves itself, and
extern "C" int g_minutes_between_saves;  // after how many minutes
extern "C" int DAT_00767a34;            // whether the commands were registered

struct Registered : public ConsoleEntry {
    __forceinline ~Registered() { destruct_called(); }
};

extern "C" void FUN_00462e40()
{
    DAT_00767a34 = Registered().set_int_text_function("Game.SaveGame", FUN_00462da0)->add()
        && Command().set_int_text_function("Game.LoadGame", FUN_00462e20)->add()
        && Command().set_int_function("Game.SetTime", FUN_00469930)->limits(0, 0xff)
               ->add()
        && Command().add_int("Game.UseAutoSave", g_saves_itself)->add()
        && Command().add_int("Game.AutoSaveTime", g_minutes_between_saves)->add()
        && Command().set_int_function("World.EndMission", FUN_00462df0)->add();
}

// --- the last saved game ----------------------------------------------------

extern "C" int FUN_00465870()
{
    return save_last();
}

extern "C" int is_paused();
extern "C" void __stdcall pause_game(int pause);

extern "C" int FUN_00465910()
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

extern "C" int FUN_00617070();
extern "C" int FUN_00546500();
extern "C" void FUN_004b5430();
extern "C" void ScriptNatives_RegisterAll();
extern "C" void FUN_00456050();         // the commands' types (src/command.cpp)
extern "C" void FUN_0040cf20();
extern "C" void FUN_0040d030();

extern "C" void write_player_file();
extern "C" void FUN_0054bf50();
extern "C" int FUN_00571090();
extern "C" void FUN_00414210();
extern "C" int FUN_006171b0();
extern "C" void FUN_006ed750();

class Type_00463280 {
public:
    Type_00463280 *construct();         // the constructor
    void destruct();                    // the destructor
};

Type_00463280 *Type_00463280::construct()
{
    g_world_tick = 0;
    g_current_level = 0;
    g_interface = 0;
    memset(g_levels, 0, 3 * sizeof *g_levels);
    memset(g_players, 0, 16 * sizeof *g_players);
    g_game_state = GAME_NOT_YET;
    g_levels[3] = 0;
    FUN_00617070();
    load_map_colours(0x1604, 0x1605);
    FUN_00546500();
    g_parameters.FUN_004b9d40();
    FUN_004b5430();
    ScriptNatives_RegisterAll();
    FUN_00456050();
    FUN_0040cf20();
    FUN_0040d030();
    return this;
}

void Type_00463280::destruct()
{
    write_player_file();
    FUN_0054bf50();
    close_map();
    FUN_004691d0(0, 1);
    destroy_player(0);
    if (g_interface) {
        g_interface->deleting_destructor(1);
        g_interface = 0;
    }
    FUN_00571090();
    FUN_00414210();
    FUN_006171b0();
    Type_00570bc0().FUN_00570bc0();
    Type_00570bc0().FUN_00570c50();
    FUN_006ed750();
}
