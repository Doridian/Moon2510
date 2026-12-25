// Functions of the game's that the port does without or in another way, by
// their names in src/.
#include "../platform/error.h"
#include "../platform/window.h"
#include <stdlib.h>
#include <windows.h>

// The pictures as the original's OpenGL has them (src/port.h)
extern "C" int original_pixels()
{
    static const int asked = getenv("MOON_ORIGINAL_PIXELS") != nullptr;
    return asked;
}

// Tells Windows what to call at a crash, which writes the original's
// addresses into a file. The system's own dump says more.
struct Type_006f3310 {
    Type_006f3310 *construct(int);
};
Type_006f3310 *Type_006f3310::construct(int) { return this; }
extern "C" void FUN_006f32d0() {}       // where it finds OutputDebugStringA, kept as the program starts

// What the processor can do, for the routines in assembler: there are none
// here, so nothing is said to be there
struct Type_006f2f30 {
    Type_006f2f30 *construct();
};
Type_006f2f30 *Type_006f2f30::construct() { return this; }

// The films on a texture, by DirectShow: the menus' and the credits'
// (src/widgets.h) and the console's (src/film.h). None yet: no file opens,
// which the game takes as it does a film that isn't there
class Texture;
struct Type_00677620 {
    void destruct();
    int FUN_006776f0(Texture *);
    int FUN_00677800(const char *);
    int FUN_00678720(int);
    float FUN_00678770();
    int FUN_006787b0(float);
    void FUN_00678800();
};
static int no_film(const char *file)
{
    platform::log_line("skipped, films aren't played yet: %s", file ? file : "");
    return 0;
}

void Type_00677620::destruct() {}                           // the destructor
int Type_00677620::FUN_006776f0(Texture *) { return 0; }            // its next picture: it's over
int Type_00677620::FUN_00677800(const char *file) { return no_film(file); } // a file opened
int Type_00677620::FUN_00678720(int) { return 0; }          // run, or stopped
float Type_00677620::FUN_00678770() { return 0; }           // where in it it is
int Type_00677620::FUN_006787b0(float) { return 0; }        // and put there
void Type_00677620::FUN_00678800() {}                       // closed

struct Type_006790b0 {
    void show_frame();
    int FUN_00678890(const char *);
    int FUN_00678df0(float);
    int FUN_00678e40(int);
};
void Type_006790b0::show_frame() {}                         // its next picture drawn
int Type_006790b0::FUN_00678890(const char *file) { return no_film(file); } // one shown
int Type_006790b0::FUN_00678df0(float) { return 0; }        // at a part of it
int Type_006790b0::FUN_00678e40(int) { return 0; }          // going on, or held still

extern "C" {

// The main menu's choices without anything behind them yet (src/panels.cpp).
// With MOON_ORIGINAL_MENUS they open as the original's do: a game recorded
// there goes through the network's players and back
const WCHAR *moon_not_there(int choice)
{
    if (getenv("MOON_ORIGINAL_MENUS"))
        return 0;
    platform::note("the menu's %#x", choice);
    switch (choice) {
    case 0x81:
        return L"Playing over a network isn't in Moon2510 yet.";
    }
    return 0;
}

// Windows is told not to put the machine to sleep, or that it may again:
// the platform's window sees to that
void FUN_00700ef0(unsigned) {}

// --- pictures in JPEG, by a library of Intel's ------------------------------------
// None: no file of the game's has a picture in that format (docs/PORT.md)

int FUN_005c2860(const char *) { return 0; }    // the library loaded,
int FUN_005c2850() { return 0; }                // whether it's there,
void FUN_005c2830() {}                          // and let go of

// --- the movies --------------------------------------------------------------------
// None yet: the game goes on as it does where they can't be shown

int FUN_005c24c0() { return 0; }                // whether they can,
int FUN_005c25a0(const char *) { return 0; }    // one shown,
int FUN_005c2570() { return 0; }                // and the window back

// --- the other renderers -------------------------------------------------------------
// Direct3D's and Glide's find no device: OpenGL's is the only one

// The screen's mode set: the monitor keeps its own, and the picture is drawn
// as large as fits (1: it's done)
int FUN_005c21a0(int width, int height, int, int)
{
    platform::size_window(width, height);
    return 1;
}
int FUN_005c14b0() { return 0; }                // Direct3D started,
void FUN_005c1bf0() {}                          // its devices found,
void FUN_005c1540() {}                          // its objects let go of
void FUN_005e4490() {}                          // Glide's found

}

// --- the network -----------------------------------------------------------------------
// DirectPlay's side isn't ported (docs/ROADMAP.md, "Multiplayer"): the object
// WinMain keeps for it has no DirectPlay, and there's no session to end. It
// does set what the turns go by, which a game of one has too

extern "C" {
extern __int64 DAT_00a3e770;            // these are src/turns.h's and src/turns.cpp's
extern __int64 DAT_00a3e768;
extern int DAT_00a3e9d4;
extern int DAT_00a3e9c0;
extern int DAT_00a3e75c;
extern int DAT_00a3e844;
extern int DAT_00a3e848;
extern int DAT_00a3e9d0;
extern __int64 DAT_00a3e9c8;
extern unsigned __int64 DAT_00a3e778;
extern __int64 DAT_00a3e760;
extern int DAT_00a3e758;
extern int DAT_00a3e7d8;
extern int DAT_00a3e7cc;
extern unsigned __int64 DAT_00a3e818;
extern unsigned __int64 DAT_00a3e810;
extern unsigned __int64 DAT_00a3e808;
extern DWORD g_turn_flags;
extern DWORD g_own_player;
extern WORD DAT_00a3ea1c;
extern int DAT_00a3e840;
}

struct Type_0067d410 {
    Type_0067d410 *construct();
    void destruct();
};
Type_0067d410 *Type_0067d410::construct()
{
    DAT_00a3e770 = 2000000;             // times are in tenths of microseconds
    DAT_00a3e768 = 2000000;
    DAT_00a3e9d4 = 5;
    DAT_00a3e9c0 = 5;
    DAT_00a3e75c = 5;
    DAT_00a3e844 = 5;
    DAT_00a3e848 = 0;
    DAT_00a3e9d0 = 40;
    DAT_00a3e9c8 = 20000000;
    DAT_00a3e778 = 100000000;
    DAT_00a3e760 = 1000000;
    DAT_00a3e758 = 2;
    DAT_00a3e7d8 = 10;
    DAT_00a3e7cc = 6000;
    DAT_00a3e818 = 450000000;
    DAT_00a3e810 = 1800000000;
    DAT_00a3e808 = 900000000;
    g_turn_flags = 0;
    g_own_player = 0;
    DAT_00a3ea1c = 0;
    DAT_00a3e840 = 0x7fffffff;
    return this;
}
void Type_0067d410::destruct() {}
extern "C" int FUN_00695d70() { return 0; }
