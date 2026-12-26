// The replay harness in the native build (tools/port.py link --harness): the
// hook DLL's trace and orders (hook/), with what stands here for the rest of
// it. The world tick's caller is sent to the probe by the linker's --wrap.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "windows_more.h"
#include "../../hook/frames.h"
#include "../../hook/input.h"
#include "../../hook/orders.h"
#include "../../hook/recording.h"
#include "../../hook/trace.h"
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

// Into the file E2150_HOOK_LOG names, as the hook DLL's hook.log
static FILE *log_file()
{
    static FILE *log = getenv("E2150_HOOK_LOG") ? fopen(getenv("E2150_HOOK_LOG"), "wb") : 0;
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
} g_timer;                              // the only one: hook/saves.cpp's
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
void calls_tick() {}

extern "C" {

void InitializeCriticalSection(CRITICAL_SECTION *section)
{
    pthread_mutexattr_t kind;
    pthread_mutexattr_init(&kind);
    pthread_mutexattr_settype(&kind, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&section->mutex, &kind);
}
void EnterCriticalSection(CRITICAL_SECTION *section) { pthread_mutex_lock(&section->mutex); }
void LeaveCriticalSection(CRITICAL_SECTION *section) { pthread_mutex_unlock(&section->mutex); }

DWORD GetEnvironmentVariableA(const char *name, char *text, DWORD size)
{
    const char *value = getenv(name);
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
    const char *path = getenv("E2150_TRACE");
    if (path) {
        g_trace = fopen(path, "wb");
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
    frames_install();
    const char *input = input_install();
    if (input)
        say(input);
}

void net_game_frame();                  // netgame.cpp
bool net_game_draws();
void garbage_frame();                   // garbage.cpp
void files_frame();                     // files.cpp
extern "C" unsigned g_world_tick;
void same_game_frame();                 // samegame.cpp
void device_tick(unsigned tick);        // device.cpp
void pages_frame();                     // pages.cpp
void moon_try_natives(unsigned tick);   // natives.cpp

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
    __real_tick_view_controls(ticks);
}

void pictures_before_frame();           // pictures.cpp

// A frame drawn. In a recording played, only one a second is
extern "C" void probe_draw(int still);
extern "C" void __real_draw_screen(int still);
extern "C" void __wrap_draw_screen(int still)
{
    static __thread bool inside;        // the probe calls it by the same name
    if (inside)
        return __real_draw_screen(still);
    if (!net_game_draws())
        return;
    inside = true;
    pictures_before_frame();
    probe_draw(still);
    inside = false;
}

static double milliseconds()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1e3 + now.tv_nsec / 1e6;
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
    inside = false;
    return result;
}

// Before WinMain. E2150_SPEED: the game's time so many times as fast
// (hook/hook.cpp)
extern bool moon_mouse_counts;          // port/platform/game_input.cpp

extern "C" void moon_harness_start()
{
    install();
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
