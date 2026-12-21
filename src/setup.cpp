// The game object WinMain makes on its stack (0x463280, 0x463300): what is
// set up before a game and let go of after the last, and the pieces around
// it: the saved games' version, saving under a name, and the static objects
// of 0x463000 to 0x468000.
#include <windows.h>
#include <stdio.h>
#include "player.h"
#include "game.h"
#include "mission.h"
#include "params.h"
#include "string.h"
#include "collection.h"
#include "console.h"

// The C runtime's atexit
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());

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

STRING(DAT_00759e80, FUN_00408c70)
STRING(DAT_007679c8, FUN_00464d10)
STRING(DAT_007679cc, FUN_00464d40)
STRING(DAT_007679d0, FUN_00464d70)
STRING(DAT_007679a8, FUN_00465d00)
STRING(DAT_00767958, FUN_004679b0)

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

// An array of strings
class Class_00730a00 {
public:
    static const Vftable vftable;

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_006ffd10(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    Class_00730a00 *FUN_00466b70(unsigned flags);   // the deleting destructor

    Vftable *field_0;                   // the vtable
    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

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

// A string let go of and cleared
inline void drop(Type_006fe590 *string)
{
    string->release();
    string->field_0 = 0;
}

// A console record's destructor, out of line (src/console.h)
void Type_006f0090::FUN_004630c0()
{
    drop(&field_4);
    drop(&field_0);
}

// --- the static handles -----------------------------------------------------

// A handle that closes itself; bits of DAT_00759f04 say which already have
struct Type_004639c0 {
    __forceinline void close()
    {
        HANDLE handle = field_0;
        if (handle) {
            field_0 = 0;
            CloseHandle(handle);
        }
    }
    void FUN_004639c0(int set);         // an event set or reset

    HANDLE field_0;
};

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
        FUN_0071e4c5(destroyed);                                                \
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
    extern "C" __int64 interval;                                                \
    extern "C" void made()                                                      \
    {                                                                           \
        interval = counts(milliseconds);                                        \
    }

INTERVAL(DAT_00759ef0, 50, FUN_0040a690)
INTERVAL(DAT_00759ee8, 200, FUN_0040a6c0)
INTERVAL(DAT_00759f10, 50, FUN_0040a6f0)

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
    FUN_0071e4c5(FUN_00463120);
}

// The object whose references are at +4, let go of as the program ends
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
    FUN_0071e4c5(FUN_00463240);
}

extern "C" GUID DAT_00767a58;           // the campaign's or the map's id in the index

extern "C" void FUN_00463200()
{
    DWORD *words = (DWORD *)&DAT_00767a58;
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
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

extern "C" Class_0073a940 *DAT_00767abc;    // the current level

// A game loaded, and saved under a file name and a title
extern "C" int __stdcall FUN_00464da0(const char *file, int a);
extern "C" int __stdcall FUN_004655d0(const char *file, const char *title, int a);

extern "C" const char DAT_00740e1c[];

extern "C" int __stdcall FUN_00462da0(const char *text)
{
    char file[256];
    char title[256];
    if (sscanf(text, DAT_00740e1c, file, title) != 2)
        return 0;
    return FUN_004655d0(file, title, 1);
}

extern "C" void __stdcall EnableEndMissionButton_873(Class_0073ac24 *mission, int enable);

extern "C" void __stdcall FUN_00462df0(int enable)
{
    if (DAT_00767abc && DAT_00767abc->field_1c)
        EnableEndMissionButton_873(DAT_00767abc->field_1c, enable);
}

extern "C" void __stdcall FUN_00462e20(const char *file)
{
    FUN_00464da0(file, 1);
}

// --- the last saved game ----------------------------------------------------

// The file name of a saved game by its number (999999: the last), and the
// title for one, from the level and the time in it
extern "C" void __stdcall FUN_00467760(Type_006fe590 *out, int number);
extern "C" void __stdcall FUN_00467360(Type_006fe590 *out, int *time);

extern "C" int FUN_00465870()
{
    int time;
    Type_006fe590 title;
    Type_006fe590 file;
    title.init();
    file.init();
    FUN_00467760(&file, 999999);
    FUN_00467360(&title, &time);
    int saved = FUN_004655d0(file.field_0->field_c, title.field_0->field_c, 0);
    file.release();
    file.field_0 = 0;
    title.release();
    return saved;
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

extern "C" int DAT_00745420;            // the game's state

extern "C" void FUN_00617070();
extern "C" void __stdcall FUN_00569070(int a, int b);
extern "C" void FUN_00546500();
extern "C" void FUN_004b5430();
extern "C" void ScriptNatives_RegisterAll();
extern "C" void FUN_00456050();         // the commands' types (src/command.cpp)
extern "C" void FUN_0040cf20();
extern "C" void FUN_0040d030();

extern "C" void FUN_00553750();
extern "C" void FUN_0054bf50();
extern "C" void FUN_00569460();
extern "C" void __stdcall FUN_004691d0(int a, int b);
extern "C" void __stdcall FUN_00468ee0(int a);
extern "C" void FUN_00571090();
extern "C" void FUN_00414210();
extern "C" void FUN_006171b0();
extern "C" void FUN_006ed750();

// An object without fields: WinMain's object calls these on temporaries
struct Type_00570bc0 {
    void FUN_00570bc0();
    void FUN_00570c50();
};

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
