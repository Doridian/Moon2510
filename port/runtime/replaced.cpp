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
struct CrashHandler {
    CrashHandler *construct(int);
};
CrashHandler *CrashHandler::construct(int) { return this; }
extern "C" void FUN_006f32d0() {}       // where it finds OutputDebugStringA, kept as the program starts

// What the processor can do, for the routines in assembler: there are none
// here, so nothing is said to be there
struct ProcessorCheck {
    ProcessorCheck *construct();
};
ProcessorCheck *ProcessorCheck::construct() { return this; }

// The films on a texture, by DirectShow: the menus' and the credits'
// (src/widgets.h) and the console's (src/film.h). None yet: no file opens,
// which the game takes as it does a film that isn't there
class Texture;
struct MoviePlayer {
    void destruct();
    int show_picture(Texture *);
    int open(const char *);
    int set_running(int);
    float get_place();
    int set_place(float);
    void close();
};
static int no_film(const char *file)
{
    platform::log_line("skipped, films aren't played yet: %s", file ? file : "");
    return 0;
}

void MoviePlayer::destruct() {}                             // the destructor
int MoviePlayer::show_picture(Texture *) { return 0; }              // its next picture: it's over
int MoviePlayer::open(const char *file) { return no_film(file); } // a file opened
int MoviePlayer::set_running(int) { return 0; }             // run, or stopped
float MoviePlayer::get_place() { return 0; }                // where in it it is
int MoviePlayer::set_place(float) { return 0; }             // and put there
void MoviePlayer::close() {}                                // closed

struct ShownFilm {
    void show_frame();
    int open(const char *);
    int set_place(float);
    int set_running(int);
};
void ShownFilm::show_frame() {}                             // its next picture drawn
int ShownFilm::open(const char *file) { return no_film(file); } // one shown
int ShownFilm::set_place(float) { return 0; }               // at a part of it
int ShownFilm::set_running(int) { return 0; }               // going on, or held still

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

int can_show_films() { return 0; }              // whether they can,
int show_film(const char *) { return 0; }       // one shown,
int restore_window_after_film() { return 0; }   // and the window back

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
void release_direct3d() {}                      // its objects let go of
void FUN_005e4490() {}                          // Glide's found

}

// --- the network -----------------------------------------------------------------------
// DirectPlay's side isn't ported (docs/ROADMAP.md, "Multiplayer"): the object
// WinMain keeps for it has no DirectPlay, and leaves what session there is
// (port/net/session.cpp) as it's let go of. It sets what the turns go by, which a
// game of one has too

extern "C" {
extern __int64 DAT_00a3e770;            // these are src/turns.h's and src/turns.cpp's
extern __int64 DAT_00a3e768;
extern int g_ticks_a_turn;
extern int DAT_00a3e9c0;
extern int DAT_00a3e75c;
extern int g_ticks_left_in_turn;
extern int g_next_order_number;
extern int g_ticks_between_messages;
extern __int64 DAT_00a3e9c8;
extern unsigned __int64 DAT_00a3e778;
extern __int64 DAT_00a3e760;
extern int DAT_00a3e758;
extern int g_ticks_allowed_late;
extern int DAT_00a3e7cc;
extern unsigned __int64 DAT_00a3e818;
extern unsigned __int64 DAT_00a3e810;
extern unsigned __int64 DAT_00a3e808;
extern DWORD g_turn_flags;
extern DWORD g_own_player;
extern WORD g_places_without_machine;
extern int g_ticks_to_next_message;
extern int DAT_00a3e780;                // these are src/transfers.cpp's
extern DWORD DAT_00a3e7a8;
extern unsigned __int64 DAT_00a3e7a0;
extern int DAT_00a3e79c;                // and src/turnthread.cpp's
extern DWORD DAT_00a3e7ac;
int FUN_0067d650(int);                  // the session left
}

struct Type_0067d410 {
    Type_0067d410 *construct();
    void destruct();
};
Type_0067d410 *Type_0067d410::construct()
{
    DAT_00a3e770 = 2000000;             // times are in tenths of microseconds
    DAT_00a3e768 = 2000000;
    g_ticks_a_turn = 5;
    DAT_00a3e9c0 = 5;
    DAT_00a3e75c = 5;
    g_ticks_left_in_turn = 5;
    g_next_order_number = 0;
    g_ticks_between_messages = 40;
    DAT_00a3e9c8 = 20000000;
    DAT_00a3e778 = 100000000;
    DAT_00a3e760 = 1000000;
    DAT_00a3e758 = 2;
    g_ticks_allowed_late = 10;
    DAT_00a3e7cc = 6000;
    DAT_00a3e818 = 450000000;
    DAT_00a3e810 = 1800000000;
    DAT_00a3e808 = 900000000;
    DAT_00a3e780 = 0x2000;              // (the original's is what DirectPlay says a message has room for)
    DAT_00a3e7a8 = 45000;
    DAT_00a3e7ac = 45000;
    DAT_00a3e7a0 = 600000000;
    DAT_00a3e79c = 5;
    g_turn_flags = 0;
    g_own_player = 0;
    g_places_without_machine = 0;
    g_ticks_to_next_message = 0x7fffffff;
    return this;
}
void Type_0067d410::destruct() { FUN_0067d650(1); }
extern "C" int FUN_00695d70() { return 0; }
