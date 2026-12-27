// The replay harness (tools/port.py link --harness): it gives the orders and
// writes the trace (play/), with its start, its log and its timer here. The
// world tick's caller is sent to the probe by the linker's --wrap.
#include <chrono>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../platform/clock.h"
#include "../platform/system.h"
#include "../render/options.h"
#include "states.h"
#include "windows_more.h"
#include "play/pins.h"
#include "play/input.h"
#include "play/orders.h"
#include "play/recording.h"
#include "play/trace.h"
#include "../runtime/worldsum.h"
#include "../../src/unit.h"

struct Table {
    const void *ours;
    uintptr_t original;
};
extern "C" const Table moon_vtables[];
extern "C" int g_clock_rate;            // the clock's rate, in kHz

static FILE *g_trace;

// The original's address of an object's vtable, which is what its trace has
DWORD original_vtable(const void *table)
{
    static struct {
        const void *ours;
        DWORD original;
    } known[1024];
    size_t at = ((uintptr_t)table >> 3) % 1024;
    for (; known[at].ours; at = (at + 1) % 1024)
        if (known[at].ours == table)
            return known[at].original;
    DWORD original = 0;
    for (const Table *t = moon_vtables; t->ours; t++)
        if (t->ours == table)
            original = (DWORD)t->original;
    known[at].ours = table;
    known[at].original = original;
    return original;
}

void trace_write(const void *data, DWORD size)
{
    if (g_trace) {
        fwrite(data, 1, size, g_trace);
        fflush(g_trace);
    }
}

// Into the file E2150_HOOK_LOG names (hook.log, by tools/port_replay.py)
static FILE *log_file()
{
    static const char *const name = platform::os::environment("E2150_HOOK_LOG");
    static FILE *log = name ? platform::os::open_stream(name, "wb") : 0;
    return log;
}

void say(const char *text)
{
    FILE *log = log_file();
    fprintf(stderr, "harness: %s", text);
    if (log) {
        fputs(text, log);
        fflush(log);
    }
}

static struct {
    HWND window;
    UINT id;
    TIMERPROC call;
} g_timer;                              // the only one: port/harness/play/saves.cpp's
static volatile bool g_timed;

UINT SetTimer(HWND window, UINT id, UINT, TIMERPROC call)
{
    g_timer.window = window;
    g_timer.id = id;
    g_timer.call = call;
    __sync_synchronize();
    g_timed = true;
    return id;
}

BOOL KillTimer(HWND, UINT)
{
    g_timed = false;
    return TRUE;
}

extern "C" {

void InitializeCriticalSection(CRITICAL_SECTION *) {}      // (it's made with its variable)
void EnterCriticalSection(CRITICAL_SECTION *section) { section->mutex.lock(); }
void LeaveCriticalSection(CRITICAL_SECTION *section) { section->mutex.unlock(); }

DWORD GetEnvironmentVariableA(const char *name, char *text, DWORD size)
{
    const char *value = platform::os::environment(name);
    if (!value)
        return 0;
    if (strlen(value) >= size)
        return (DWORD)strlen(value) + 1;
    strcpy(text, value);
    return (DWORD)strlen(value);
}

}

static void install()
{
    const char *path = platform::os::environment("E2150_TRACE");
    if (path) {
        g_trace = platform::os::open_stream(path, "wb");
        if (!g_trace)
            say("can't write the trace\n");
        trace_install();
        TraceHeader header = {{'E', '2', 'T', 'R'}, TRACE_VERSION, sizeof(TickRecord),
                              trace_short() ? 0 : sizeof(PlayerRecord),
                              trace_short() ? 0 : sizeof(ObjectRecord)};
        trace_write(&header, sizeof header);
    }
    const char *orders = orders_install();
    if (orders)
        say(orders);
    const char *recording = recording_install();
    if (recording)
        say(recording);
    pins_install();
    const char *input = input_install();
    if (input)
        say(input);
}

void net_game_frame();                  // netgame.cpp
bool net_game_draws();
void garbage_frame();                   // garbage.cpp
void files_frame();                     // files.cpp
extern "C" unsigned g_world_tick;
extern "C" int g_view_layout;           // 4 and more: the menus
void same_game_frame();                 // samegame.cpp
void device_tick(unsigned tick);        // device.cpp
void pages_frame();                     // pages.cpp
void moon_try_natives(unsigned tick);   // natives.cpp
void start_frame();                     // start.cpp

// The interface, for a frame, on the main thread
extern "C" void __real_tick_view_controls(int ticks);
extern "C" void __wrap_tick_view_controls(int ticks)
{
    if (g_timed)
        g_timer.call(g_timer.window, 0x113, g_timer.id, 0);
    net_game_frame();
    garbage_frame();
    files_frame();
    same_game_frame();
    pages_frame();
    start_frame();
    __real_tick_view_controls(ticks);
}

void pictures_before_frame();           // pictures.cpp
void underground_install();             // underground.cpp

static double milliseconds()
{
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

// MOON_DRAWN=MS: a level's picture is drawn once in so many milliseconds only. For the
// games that aren't played by input, whose traces have nothing of what the drawing finds
// (what's under the mouse); without a graphics card it's what takes the time
static bool is_drawn()
{
    static const char *const between = getenv("MOON_DRAWN");
    static double drawn;
    if (!between || g_view_layout >= 4)
        return true;
    double now = milliseconds();
    if (now - drawn < atoi(between))
        return false;
    drawn = now;
    return true;
}

// A frame drawn. In a recording played, only one a second is
extern "C" void probe_draw(int still);
extern "C" void __real_draw_screen(int still);
extern "C" void __wrap_draw_screen(int still)
{
    static __thread bool inside;        // the probe calls it by the same name
    if (inside)
        return __real_draw_screen(still);
    if (!net_game_draws() || !is_drawn())
        return;
    inside = true;
    pictures_before_frame();
    probe_draw(still);
    inside = false;
}

// MOON_TIME_SUMS=1: the world summed after each tick, as a network game does it
// every 8th turn (port/runtime/worldsum.h), and what both took, told every 500 ticks
static void time_sums(double tick)
{
    static double ticks, sums, longest;
    static int count;
    WorldSums made;
    double start = milliseconds();
    moon_sum_world(&made);
    double took = milliseconds() - start;
    ticks += tick;
    sums += took;
    longest = longest > took ? longest : took;
    if (++count % 500)
        return;
    int objects = 0;
    for (int y = 0; y < GRID_WIDTH; y++)
        for (int x = 0; x < GRID_WIDTH; x++)
            objects += g_cells[y * GRID_WIDTH + x] ? g_cells[y * GRID_WIDTH + x]->count : 0;
    char line[200];
    snprintf(line, sizeof line, "sums: %d ticks, the last 500 each %.3f ms, a sum %.3f ms, at most %.3f ms; %d objects now\n",
             count, ticks / 500, sums / 500, longest, objects);
    say(line);
    ticks = sums = longest = 0;
}

extern "C" int probe_world_tick(unsigned flags);
extern "C" int __real_tick_world(unsigned flags);
extern "C" int __wrap_tick_world(unsigned flags)
{
    static __thread bool inside;        // the probe calls it by the same name
    if (inside)
        return __real_tick_world(flags);
    inside = true;
    device_tick(g_world_tick);
    moon_try_natives(g_world_tick);
    static const bool is_timed = getenv("MOON_TIME_SUMS");
    double start = is_timed ? milliseconds() : 0;
    int result = probe_world_tick(flags);
    if (is_timed)
        time_sums(milliseconds() - start);
    moon_say_states();
    inside = false;
    return result;
}

// Before WinMain. E2150_SPEED: the game's time so many times as fast
// (port/harness/play/), but not what it sleeps, which holds it to some 25 ticks a second;
// MOON_CLOCK: the clock and the sleeps, too. MOON_DRAW_NOTHING=1: no pictures at all
// (port/render/nothing.cpp)
extern bool moon_mouse_counts;          // port/platform/game_input.cpp

extern "C" void moon_harness_start()
{
    if (const char *times = getenv("MOON_CLOCK"))
        platform::clock_speed(atoi(times));
    if (getenv("MOON_DRAW_NOTHING"))
        render::draw_nothing();
    install();
    underground_install();
    moon_mouse_counts = true;           // tools/replay.py's motions are the original's
    log_file();                         // there from the start: tools/replay.py reads it
    const char *text = getenv("E2150_SPEED");
    int times = text ? atoi(text) : 1;
    if (times < 2)
        return;
    LARGE_INTEGER rate;
    QueryPerformanceFrequency(&rate);
    g_clock_rate = (int)(rate.QuadPart / 1000 / times);
}
