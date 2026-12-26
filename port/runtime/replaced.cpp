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

// The landscapes' look with the original's slips in it (src/port.h)
extern "C" int original_look()
{
    static const int asked = getenv("MOON_ORIGINAL_LOOK") != nullptr;
    return asked || original_pixels();
}

// Tells Windows what to call at a crash, which writes the original's
// addresses into a file. The system's own dump says more.
struct CrashHandler {
    CrashHandler *construct(int);
};
CrashHandler *CrashHandler::construct(int) { return this; }
extern "C" void keep_debug_output() {}  // where it finds OutputDebugStringA, kept as the program starts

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

// Windows is told not to put the machine to sleep, or that it may again:
// the platform's window sees to that
void set_execution_state(unsigned) {}

// --- pictures in JPEG, by a library of Intel's ------------------------------------
// None: no file of the game's has a picture in that format (docs/PORT.md)

int load_jpeg_library(const char *) { return 0; }  // the library loaded,
int load_image_library() { return 0; }          // whether it's there,
void free_jpeg_library() {}                     // and let go of

// --- the movies --------------------------------------------------------------------
// None yet: the game goes on as it does where they can't be shown

int can_show_films() { return 0; }              // whether they can,
int show_film(const char *) { return 0; }       // one shown,
int restore_window_after_film() { return 0; }   // and the window back

// --- the other renderers -------------------------------------------------------------
// Direct3D's finds no device. Glide's place is the port's own renderer's (port/render/)

// The screen's mode set: the monitor keeps its own, and the picture is drawn
// as large as fits (1: it's done)
int set_display_mode(int width, int height, int, int)
{
    platform::size_window(width, height);
    return 1;
}
int start_direct3d() { return 0; }              // Direct3D started,
void find_direct3d_devices() {}                 // its devices found,
void release_direct3d() {}                      // its objects let go of

}

// --- the network -----------------------------------------------------------------------
// DirectPlay's side isn't ported (docs/ROADMAP.md, "Multiplayer"): the object
// WinMain keeps for it has no DirectPlay, and leaves what session there is
// (port/net/session.cpp) as it's let go of. It sets what the turns go by, which a
// game of one has too

extern "C" {
extern __int64 g_new_order_wait_limit;  // these are src/turns.h's and src/turns.cpp's
extern __int64 g_missing_order_wait_limit;
extern int g_ticks_a_turn;
extern int g_seconds_asked_ahead;
extern int g_turns_ahead_divisor;
extern int g_ticks_left_in_turn;
extern int g_next_order_number;
extern int g_ticks_between_messages;
extern __int64 g_message_interval;
extern unsigned __int64 g_guaranteed_message_interval;
extern __int64 g_missing_turn_wait_limit;
extern int g_turns_asked_ahead;
extern int g_ticks_allowed_late;
extern int g_ticks_until_lobby_told;
extern unsigned __int64 g_wait_limit;
extern unsigned __int64 g_first_turn_wait_limit;
extern unsigned __int64 g_takeover_wait_limit;
extern DWORD g_turn_flags;
extern DWORD g_own_player;
extern WORD g_places_without_machine;
extern int g_ticks_to_next_message;
extern int g_file_part_size;            // these are src/transfers.cpp's
extern DWORD g_file_part_timeout;
extern unsigned __int64 g_stalled_transfer_limit;
extern int g_waiting_messages_limit;    // and src/turnthread.cpp's
extern DWORD g_unguaranteed_message_timeout;
int end_session(int);                   // the session left
}

struct NetworkService {
    NetworkService *construct();
    void destruct();
};
NetworkService *NetworkService::construct()
{
    g_new_order_wait_limit = 2000000;   // times are in tenths of microseconds
    g_missing_order_wait_limit = 2000000;
    g_ticks_a_turn = 5;
    g_seconds_asked_ahead = 5;
    g_turns_ahead_divisor = 5;
    g_ticks_left_in_turn = 5;
    g_next_order_number = 0;
    g_ticks_between_messages = 40;
    g_message_interval = 20000000;
    g_guaranteed_message_interval = 100000000;
    g_missing_turn_wait_limit = 1000000;
    g_turns_asked_ahead = 2;
    g_ticks_allowed_late = 10;
    g_ticks_until_lobby_told = 6000;
    g_wait_limit = 450000000;
    g_first_turn_wait_limit = 1800000000;
    g_takeover_wait_limit = 900000000;
    g_file_part_size = 0x2000;          // (the original's is what DirectPlay says a message has room for)
    g_file_part_timeout = 45000;
    g_unguaranteed_message_timeout = 45000;
    g_stalled_transfer_limit = 600000000;
    g_waiting_messages_limit = 5;
    g_turn_flags = 0;
    g_own_player = 0;
    g_places_without_machine = 0;
    g_ticks_to_next_message = 0x7fffffff;
    return this;
}
void NetworkService::destruct() { end_session(1); }
extern "C" int open_chosen_url() { return 0; }
