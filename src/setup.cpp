// The game object WinMain makes on its stack (0x463280, 0x463300): what is
// set up before a game and let go of after the last, and the pieces around
// it: the saved games' version, saving under a name, and the static objects
// of 0x463000 to 0x468000.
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


// --- the static strings and arrays ------------------------------------------

// A static string's destructor: the count is read again after it's written,
// which volatile is for
#define STRING(string, destroyed)                                               \
    extern "C" Type_006fe590 string;                                            \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        Type_006fe590::Buffer *buffer = string.field_0;                         \
        if (buffer) {                                                           \
            buffer->field_0--;                                                  \
            if (!*(volatile unsigned *)&buffer->field_0)                        \
                FUN_0071e2bc(buffer);                                           \
        }                                                                       \
        string.field_0 = 0;                                                     \
    }

STRING(DAT_007679c8, FUN_00464d10)
STRING(DAT_007679cc, FUN_00464d40)
STRING(DAT_007679d0, FUN_00464d70)
STRING(DAT_007679a8, FUN_00465d00)
STRING(DAT_00767958, FUN_004679b0)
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
            if (field_4) {                                                      \
                FUN_0071e2bc(field_4);                                          \
                field_4 = 0;                                                    \
            }                                                                   \
            set_vftable(this, &Class_0072b394::vftable);                        \
        }                                                                       \
        Class *deleting(unsigned flags);                                        \
                                                                                \
        Vftable *field_0;               /* the vtable */                        \
        BYTE *field_4;                  /* the elements */                      \
        int field_8;                    /* how many */                          \
        int field_c;                    /* room for how many */                 \
        int field_10;                   /* the step it grows by */              \
    };                                                                          \
    Class *Class::deleting(unsigned flags)                                      \
    {                                                                           \
        destruct();                                                             \
        if (flags & 1)                                                          \
            FUN_0071e2bc(this);                                                 \
        return this;                                                            \
    }

ARRAY(Class_0072b6c4, FUN_0040a520)
ARRAY(Class_007309a0, FUN_004644f0)
ARRAY(Class_007309c0, FUN_00465590)
ARRAY(Class_007309f0, FUN_00466aa0)

// A static one's destructor
#define ARRAY_GONE(array, Class, destroyed)                                     \
    extern "C" Class array;                                                     \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        array.destruct();                                                       \
    }

ARRAY_GONE(DAT_007679d8, Class_007309a0, FUN_004644b0)
ARRAY_GONE(DAT_007679b0, Class_007309c0, FUN_00465550)
ARRAY_GONE(DAT_00767978, Class_007309f0, FUN_00466ae0)
ARRAY_GONE(DAT_00767960, Class_007309c0, FUN_00466cf0)

// The files' ids' destructor, out of line (src/part.h)
void Class_007309d0::FUN_00496260()
{
    ((Class_007309f0 *)this)->destruct();
}

Class_00730a00 *Class_00730a00::FUN_00466b70(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" Class_00730a00 DAT_00767990;

extern "C" void FUN_00466b20()
{
    DAT_00767990.destruct();
}

// A console record's destructor, out of line (src/console.h)
void Type_006f0090::FUN_004630c0()
{
    drop(field_4);
    drop(field_0);
}

// --- the static handles -----------------------------------------------------

// Bits of DAT_00759f04 say which handles have closed already
extern "C" BYTE DAT_00759f04;

#define HANDLE_OF(handle, bit, made, destroyed)                                 \
    extern "C" Type_004639c0 handle;                                            \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        if (!(DAT_00759f04 & bit)) {                                            \
            DAT_00759f04 |= bit;                                                \
            handle.close();                                                     \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        handle.field_0 = 0;                                                     \
        atexit(destroyed);                                                \
    }

HANDLE_OF(DAT_00759f28, 1, FUN_0040a570, FUN_0040a590)
HANDLE_OF(DAT_00759f00, 2, FUN_0040a5d0, FUN_0040a5f0)
HANDLE_OF(DAT_00759f24, 4, FUN_0040a630, FUN_0040a650)

void Type_004639c0::FUN_004639c0(int set)
{
    if (set)
        SetEvent(field_0);
    else
        ResetEvent(field_0);
}

// --- the times --------------------------------------------------------------

extern "C" int DAT_00a66d74;            // the clock's rate in kHz, 0 until it's measured
extern "C" void FUN_006f3070();         // measures it (src/clock.cpp)

__forceinline unsigned __int64 counts(unsigned milliseconds)
{
    if (DAT_00a66d74 == 0)
        FUN_006f3070();
    return (unsigned)DAT_00a66d74 * milliseconds;
}

// An interval of the clock's, in its counts, from milliseconds
#define INTERVAL(interval, milliseconds, made)                                  \
    extern "C" volatile __int64 interval;                                       \
    extern "C" void made()                                                      \
    {                                                                           \
        interval = counts(milliseconds);                                        \
    }

INTERVAL(DAT_00759ef0, 50, FUN_0040a690)
INTERVAL(DAT_00759ee8, 200, FUN_0040a6c0)
INTERVAL(DAT_00759f10, 50, FUN_0040a6f0)

// --- what's made as the program starts --------------------------------------

// The ticks' thread (src/winmain.cpp), not started
extern "C" HANDLE DAT_00759f08;
extern "C" unsigned DAT_00759f0c;
extern "C" void FUN_0040a560()
{
    DAT_00759f08 = 0;
    DAT_00759f0c = 0;
}

// What the processor can do, found out
struct Type_006f2f30 {
    Type_006f2f30 *FUN_006f2f30();      // the constructor

    BYTE unknown_00[4];
};
extern "C" Type_006f2f30 DAT_00759edc;
extern "C" void FUN_00409910()
{
    DAT_00759edc.FUN_006f2f30();
}

// Windows' version, asked for
struct LSType_00719060 {
    LSType_00719060 *LS_00719060();     // the constructor
};
extern "C" LSType_00719060 LSDAT_0077ae26;
extern "C" void FUN_0040b560()
{
    LSDAT_0077ae26.LS_00719060();
}

// The game's own checks of the disc and the settings, twice
extern "C" const GUID DAT_00730960;          // no id
extern "C" const GUID LSDAT_00776344;       // the last of the files' id
struct Type_00700870 {
    Type_00700870 *FUN_00700870(int registry);
};

// Whether the files that must be there are, the last with its id; or, asked
// for the registry, whether the machine's key has its value. The program
// ends otherwise, with a message
Type_00700870 *Type_00700870::FUN_00700870(int registry)
{
    bool good = false;
    if (registry == 0) {
        char directory[260], path[260], name[260];
        LoadStringA(0, 0x2000, directory, sizeof directory);
        strcat(directory, "\\");
        good = true;
        for (int i = 0; i < 14; i++) {
            name[0] = 0;
            if (LoadStringA(0, 0x2001 + i, name, sizeof name) <= 0)
                continue;
            strcpy(path, directory);
            strcat(path, name);
            if (!DAT_00759f58.FUN_006f77c0(path) && !DAT_00759f58.FUN_006f77c0(name)) {
                good = false;
                break;
            }
            if (i != 13)
                continue;
            Type_006f67d0 entry;
            GUID id;
            entry.FUN_006f67d0();
            id = DAT_00759f58.FUN_006f7530(path, &entry) && entry.field_14 ? entry.field_14->field_8
                                                                       : DAT_00730960;
            entry.FUN_00408670();
            if (memcmp(&LSDAT_00776344, &id, sizeof id)) {
                entry.FUN_006f67d0();
                id = DAT_00759f58.FUN_006f7530(name, &entry) && entry.field_14 ? entry.field_14->field_8
                                                                           : DAT_00730960;
                entry.FUN_00408670();
                if (memcmp(&LSDAT_00776344, &id, sizeof id))
                    good = false;
            }
        }
    } else if (registry == 1) {
        char key[512], name[512], value[260];
        DWORD size = 260, type;
        HKEY handle;
        value[0] = 0;
        LoadStringA(0, 0x1f00, key, 512);
        LoadStringA(0, 0x1f03, name, 512);
        strcat(key, "\\");
        strcat(key, name);
        LoadStringA(0, 0x1f10, name, 512);
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &handle) == 0) {
            good = RegQueryValueExA(handle, name, 0, &type, (BYTE *)value, &size) == 0
                && type == REG_SZ && value[0];
            RegCloseKey(handle);
        }
    }
    if (good)
        return this;
    char title[260], text[260];
    LoadStringA(0, 0x1f40, title, sizeof title);
    LoadStringA(0, 0x1f41, text, sizeof text);
    MessageBoxA(0, text, title, MB_ICONHAND);
    exit(0);
    return this;
}
extern "C" Type_00700870 LSDAT_0077ae25;
extern "C" Type_00700870 DAT_0075a024;
extern "C" void LS_0040b860()
{
    LSDAT_0077ae25.FUN_00700870(0);
}

extern "C" void FUN_0040ba60()
{
    DAT_0075a024.FUN_00700870(1);
}

// What's written of a crash
struct Type_006f3310 {
    Type_006f3310 *FUN_006f3310(int a); // the constructor: Windows is to tell it
    void LS_0070acf0();                 // the destructor: its file closed
};
extern "C" Type_006f3310 DAT_0075a018;
extern "C" HANDLE DAT_00756c04;         // its file

#pragma inline_depth(0)
void Type_006f3310::LS_0070acf0()
{
    if (DAT_00756c04 != INVALID_HANDLE_VALUE)
        CloseHandle(DAT_00756c04);
}

extern "C" void FUN_0040b650()
{
    DAT_0075a018.LS_0070acf0();
}
#pragma inline_depth()

extern "C" void FUN_0040b630()
{
    DAT_0075a018.FUN_006f3310(0);
    atexit(FUN_0040b650);
}

// The game's keys of the registry, the player's and the machine's: their
// name from the resources
extern "C" HKEY DAT_00759fd0;           // set back to none only: the two roots stay open
extern "C" HKEY DAT_00759fd4;
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module

static __forceinline void make_from(Type_006fe590 &string, unsigned id, char *text)
{
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    string.make(text, length);
}

extern "C" void FUN_0040b7b0()
{
    if (DAT_00a6a250 == DAT_00759fd0)
        DAT_00a6a250 = 0;
    if (DAT_00a6a254 == DAT_00759fd4)
        DAT_00a6a254 = 0;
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
    Type_006fe590 name;
    make_from(name, 0x1f00, text);
    RegCreateKeyExA(HKEY_CURRENT_USER, name.chars(), 0, 0, 0, KEY_ALL_ACCESS, 0, &DAT_00a6a250,
                    &disposition);
    name.release();
    make_from(name, 0x1f00, text);
    RegCreateKeyExA(HKEY_LOCAL_MACHINE, name.chars(), 0, 0, 0, KEY_READ, 0, &DAT_00a6a254,
                    &disposition);
    name.release();
    atexit(FUN_0040b7b0);
}

// The empty strings that every other one starts from
extern "C" BYTE DAT_00759fd8;
extern "C" const WCHAR LSDAT_0077ae2c[];

extern "C" void FUN_0040b870()
{
    if (!(DAT_00759fd8 & 1)) {
        DAT_00759fd8 |= 1;
        LSDAT_0077add0.destroy();
    }
}

extern "C" void FUN_0040b810()
{
    LSDAT_0077add0.make(DAT_00759e7c);
    atexit(FUN_0040b870);
}

extern "C" void LS_0040bb50()
{
    if (!(DAT_00759fd8 & 2)) {
        DAT_00759fd8 |= 2;
        LSDAT_0077ade0.destroy();
    }
}

extern "C" void LS_0040baf0()
{
    LSDAT_0077ade0.make(LSDAT_0077ae2c);
    atexit(LS_0040bb50);
}

// The index of the files
extern "C" const char LSDAT_0075ed90[]; // the program's name,
extern "C" const char LSDAT_0075eda0[]; // its title
extern "C" const char LSDAT_0075eda8[]; // and its id
extern "C" void FUN_0040ba50()
{
    DAT_00759f58.FUN_006f7300();
}

extern "C" void FUN_0040b8b0()
{
    char data_text[256];
    char search_text[256];
    char key_text[256];
    Type_006fe590 data;
    make_from(data, 0x1f11, data_text);
    Type_006fe590 search;
    make_from(search, 0x1f10, search_text);
    Type_006fe590 key;
    make_from(key, 0x1f03, key_text);
    DAT_00759f58.FUN_006f6940(LSDAT_0075ed90, LSDAT_0075eda0, LSDAT_0075eda8, 0x4745, key.chars(),
                              search.chars(), data.chars());
    key.destroy();
    search.destroy();
    data.release();
    atexit(FUN_0040ba50);
}

// The console
extern "C" void FUN_0040ba90()
{
    DAT_00759fe0.FUN_006f1db0();
}

extern "C" void FUN_0040ba70()
{
    DAT_00759fe0.FUN_006f1d70();
    atexit(FUN_0040ba90);
}

// --- the parameters and the rest --------------------------------------------

extern "C" BYTE DAT_00767a30;           // bit 0: the parameters gone, bit 1: DAT_00767a38

extern "C" void FUN_00463120()
{
    if (!(DAT_00767a30 & 1)) {
        DAT_00767a30 |= 1;
        DAT_00767ac0.FUN_004b9c00();
    }
}

extern "C" void FUN_00463100()
{
    DAT_00767ac0.FUN_004b9930();
    atexit(FUN_00463120);
}

// The records of a mission's players (src/results.cpp)
extern "C" void FUN_00463170()
{
    if (!(DAT_00767a30 & 2)) {
        DAT_00767a30 |= 2;
        set_vftable(&DAT_00767a38, &Class_00730980::vftable);
        Type_004c93a0 *element = DAT_00767a38.field_4;
        if (element) {
            for (int count = DAT_00767a38.field_8; count; count--, element++)
                element->field_11c.destroy();
            FUN_0071e2bc(DAT_00767a38.field_4);
            DAT_00767a38.field_4 = 0;
        }
        set_vftable(&DAT_00767a38, &Class_0072b394::vftable);
    }
}

extern "C" void FUN_00463140()
{
    DAT_00767a38.field_4 = 0;
    DAT_00767a38.field_10 = 0;
    DAT_00767a38.field_c = 0;
    DAT_00767a38.field_8 = 0;
    set_vftable(&DAT_00767a38, &Class_00730970::vftable);
    atexit(FUN_00463170);
}

// The progress window (src/saved.cpp), let go of as the program ends
extern "C" Class_0073d168 *DAT_00767a28;
extern "C" BYTE DAT_00767a24;

// An object of that root, given up by its own function: the last reference
// deletes it, after a test of `this`
struct Released : public Class_0073d168 {
    __forceinline void give_up()
    {
        if (--field_4 == 0) {
            if (this)
                FUN_006ffca0(1);
        }
    }
};

extern "C" void FUN_00463240()
{
    if (!(DAT_00767a24 & 1)) {
        DAT_00767a24 |= 1;
        if (DAT_00767a28)
            ((Released *)DAT_00767a28)->give_up();
    }
}

extern "C" void FUN_00463220()
{
    DAT_00767a28 = 0;
    atexit(FUN_00463240);
}


extern "C" void FUN_00463200()
{
    DAT_00767a58.left = 0;
    DAT_00767a58.top = 0;
    DAT_00767a58.right = 0;
    DAT_00767a58.bottom = 0;
}

// Whether the version a game was saved by (the high word of DAT_00767a4c: the
// major in its low byte, the minor in its high) is this one or later
extern "C" DWORD DAT_00767a4c;

extern "C" int __stdcall FUN_00464ae0(int major, int minor)
{
    DWORD version = DAT_00767a4c;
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
    Type_006fe590 bytes;
    LSType_00715ff0 wide;
    bytes.make(title);
    bytes.LS_00717dd0(&wide);
    int saved;
    {
        LSType_00715ff0 held;
        held.copy(&wide);
        saved = FUN_004655d0(file, held.field_0->field_c, 1);
        held.release();
    }
    wide.destroy();
    bytes.release();
    return saved;
}

extern "C" void __stdcall EnableEndMissionButton_873(Class_0073ac24 *mission, int enable);

extern "C" void __stdcall FUN_00462df0(int enable)
{
    if (DAT_00767abc && DAT_00767abc->field_20)
        EnableEndMissionButton_873(DAT_00767abc->field_20, enable);
}

extern "C" int __stdcall FUN_00462e20(const char *file)
{
    return FUN_00464da0(file, 1);
}

extern "C" int DAT_00745424;            // whether the game saves itself, and
extern "C" int DAT_00745428;            // after how many minutes
extern "C" int DAT_00767a34;            // whether the commands were registered

struct Registered : public Type_006f0090 {
    __forceinline ~Registered() { FUN_004630c0(); }
};

extern "C" void FUN_00462e40()
{
    DAT_00767a34 = Registered().FUN_006f1080("Game.SaveGame", FUN_00462da0)->FUN_006f1480()
        && Command().FUN_006f1080("Game.LoadGame", FUN_00462e20)->FUN_006f1480()
        && Command().FUN_006f07c0("Game.SetTime", FUN_00469930)->FUN_006f1410(0, 0xff)
               ->FUN_006f1480()
        && Command().FUN_006f0090("Game.UseAutoSave", DAT_00745424)->FUN_006f1480()
        && Command().FUN_006f0090("Game.AutoSaveTime", DAT_00745428)->FUN_006f1480()
        && Command().FUN_006f07c0("World.EndMission", FUN_00462df0)->FUN_006f1480();
}

// --- the last saved game ----------------------------------------------------

extern "C" int FUN_00465870()
{
    return save_last();
}

extern "C" int FUN_0040b030();
extern "C" void __stdcall FUN_00652db0(int a);

extern "C" int FUN_00465910()
{
    Type_006fe590 file;
    file.init();
    FUN_00467760(&file, 999999);
    int loaded = FUN_00464da0(file.field_0->field_c, 0);
    if (FUN_0040b030())
        FUN_00652db0(0);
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

extern "C" void FUN_00553750();
extern "C" void FUN_0054bf50();
extern "C" int FUN_00571090();
extern "C" void FUN_00414210();
extern "C" int FUN_006171b0();
extern "C" void FUN_006ed750();

class Type_00463280 {
public:
    Type_00463280 *FUN_00463280();      // the constructor
    void FUN_00463300();                // the destructor
};

Type_00463280 *Type_00463280::FUN_00463280()
{
    DAT_00767a50 = 0;
    DAT_00767abc = 0;
    DAT_00767a68 = 0;
    memset(DAT_00767aac, 0, 3 * sizeof *DAT_00767aac);
    memset(DAT_00767a6c, 0, 16 * sizeof *DAT_00767a6c);
    DAT_00745420 = 5;
    DAT_00767aac[3] = 0;
    FUN_00617070();
    FUN_00569070(0x1604, 0x1605);
    FUN_00546500();
    DAT_00767ac0.FUN_004b9d40();
    FUN_004b5430();
    ScriptNatives_RegisterAll();
    FUN_00456050();
    FUN_0040cf20();
    FUN_0040d030();
    return this;
}

void Type_00463280::FUN_00463300()
{
    FUN_00553750();
    FUN_0054bf50();
    FUN_00569460();
    FUN_004691d0(0, 1);
    FUN_00468ee0(0);
    if (DAT_00767a68) {
        DAT_00767a68->FUN_006ef080(1);
        DAT_00767a68 = 0;
    }
    FUN_00571090();
    FUN_00414210();
    FUN_006171b0();
    Type_00570bc0().FUN_00570bc0();
    Type_00570bc0().FUN_00570c50();
    FUN_006ed750();
}
