// What's pinned of a played game, so that a tick's picture is the same in every
// run (docs/REPLAY.md, "Pictures"):
//
// E2150_FRAMES_PIN: what's pinned, of clock (the game's clock a function of the
// world tick) and pace (a frame for every tick, and the game's frame counter by it).
// The input by frame (input.cpp) wants the clock's alone, the pictures
// (port/harness/pictures.cpp) both.
// E2150_CAMERA=X,Y,Z,A,B: the camera put there at the first world tick, as
// the script natives put it (native_put_camera: tiles, and 128ths of pi).
#include <windows.h>
#include "pins.h"
#include "trace.h"
#include "../../../src/globals.h"
#include "../../../src/view.h"
#include "../../../src/terrain.h"

extern "C" DWORD g_ticks_a_second;      // ticks a second
extern "C" DWORD g_last_frame_start;    // when the main thread's frame started, the low half
extern "C" HANDLE g_not_paused_event;   // set while the game isn't paused
extern "C" DWORD g_longest_frame_interval;  // the longest the tick thread goes on without a
extern "C" DWORD DAT_0077acec;          // frame, 64 bits; 0: a frame for every tick (run_ticks)
extern "C" DWORD g_frame_count;         // the frames drawn since the program started (run_frames)
extern "C" void native_put_camera(int x, int y, int z, int a, int b, int c, int level);

// Where the pinned frame counter starts: past any the menus reach
const DWORD FRAME_COUNTER = 0x100000;

static bool g_pins_clock, g_pins_pace;
static bool g_cameraSet;
static int g_camera[5];
static DWORD g_ticks;
static volatile bool g_clockPinned;
static unsigned __int64 g_clock;
static DWORD g_pace;                    // the game's own time between frames (g_longest_frame_interval)

// The game's clock (src/clock.cpp; the linker sends its calls here, tools/port.py) while
// the frames are pinned: the performance counter
// until the first world tick, then a time that moves only with the ticks,
// from the same start in every run
extern "C" unsigned __int64 __wrap_game_clock()
{
    // A frame for every tick, but while the game is paused (its event
    // g_not_paused_event reset), no tick comes: the main loop, which reads the clock
    // between a frame and its wait for the tick, would draw no more, and never
    // see the key that closes a briefing. So its own pace while it's paused.
    if (g_ticks && g_pins_pace)
        g_longest_frame_interval = WaitForSingleObject(g_not_paused_event, 0) ? g_pace : 0;
    if (g_clockPinned && g_pins_clock)
        return g_clock;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

static bool number(const char *&p, int &n)
{
    bool minus = *p == '-';
    if (minus)
        p++;
    if (*p < '0' || *p > '9')
        return false;
    for (n = 0; *p >= '0' && *p <= '9'; p++)
        n = n * 10 + (*p - '0');
    if (minus)
        n = -n;
    if (*p == ',')
        p++;
    return true;
}

void pins_install()
{
    char text[64];
    const char *p;
    int i;
    if (GetEnvironmentVariableA("E2150_FRAMES_PIN", text, sizeof text))
        for (p = text; *p; p++) {
            if (*p == 'c')
                g_pins_clock = true;
            else if (*p == 'p')
                g_pins_pace = true;
            while (*p && p[1] && *p != ',')
                p++;
        }
    if (GetEnvironmentVariableA("E2150_CAMERA", text, sizeof text)) {
        p = text;
        for (i = 0; i < 5 && number(p, g_camera[i]); i++)
            ;
        g_cameraSet = i == 5;
    }
}

void clock_step()
{
    if (g_pins_clock) {
        // past anything the performance counter shows, and each run's the same
        bool first = !g_clockPinned;
        if (first)
            ((DWORD *)&g_clock)[1] = 0x10000;
        g_clock += (DWORD)(g_clock_rate * 1000) / g_ticks_a_second;  // a tick's time, as run_ticks has it
        g_clockPinned = true;
        // The main thread, done with a frame, sleeps for what's left of its
        // time: the low halves of the clock then and now, subtracted. Between
        // a frame started by the real clock and an end by this one that's any
        // number, minutes maybe. So the frame started now.
        if (first)
            g_last_frame_start = (DWORD)g_clock;
    }
}

void pins_before_tick()
{
    if (g_pins_pace) {
        if (!g_ticks)
            g_pace = g_longest_frame_interval;
        g_longest_frame_interval = DAT_0077acec = 0;
        // the cursor's and other animations go by the frame counter, which
        // the menus have run up by some number or other
        g_frame_count = FRAME_COUNTER + g_ticks;
        // draw_screen draws less far after frames that took over a twelfth of a
        // second, the menus' and the level's first among them: from here as
        // far as it may (prepare_seen_cells and find_cell_fog cut it to that)
        if (!g_ticks)
            g_draw_distance = 1000.0f;
    }
    clock_step();
}

void pins_after_tick()
{
    if (!g_ticks++ && g_cameraSet)
        native_put_camera(g_camera[0], g_camera[1], g_camera[2], g_camera[3], g_camera[4], 0, 0);
}
