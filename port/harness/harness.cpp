// The replay harness in the native build (tools/port.py link --harness): the
// hook DLL's trace and orders (hook/), with what stands here for the rest of
// it. The world tick's caller is sent to the probe by the linker's --wrap.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "windows_more.h"
#include "../../hook/frames.h"
#include "../../hook/input.h"
#include "../../hook/orders.h"
#include "../../hook/recording.h"
#include "../../hook/saves.h"
#include "../../hook/trace.h"

struct Table {
    const void *ours;
    uintptr_t original;
};
extern "C" const Table moon_vtables[];
extern "C" int DAT_00a66d74;            // the clock's rate, in kHz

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

// A game saved and loaded by an order needs the game's window's timer: not here
void save_game(int) { say("no saves by order\n"); }
void load_game() { say("no loads by order\n"); }

void say(const char *text) { fprintf(stderr, "harness: %s", text); }
void calls_tick() {}
void frames_before_tick() {}
void frames_after_tick() {}
void input_after_tick() {}
void recording_before_tick() {}
void recording_after_tick() {}
DWORD recording_hash() { return orders_hash(); }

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
}

extern "C" int probe_world_tick(unsigned flags);
extern "C" int __real_FUN_00469610(unsigned flags);
extern "C" int __wrap_FUN_00469610(unsigned flags)
{
    static __thread bool inside;        // the probe calls it by the same name
    if (inside)
        return __real_FUN_00469610(flags);
    static bool installed;
    if (!installed) {
        installed = true;
        install();
    }
    inside = true;
    int result = probe_world_tick(flags);
    inside = false;
    return result;
}

// Before WinMain. E2150_SPEED: the game's time so many times as fast
// (hook/hook.cpp)
extern "C" void moon_harness_start()
{
    const char *text = getenv("E2150_SPEED");
    int times = text ? atoi(text) : 1;
    if (times < 2)
        return;
    LARGE_INTEGER rate;
    QueryPerformanceFrequency(&rate);
    DAT_00a66d74 = (int)(rate.QuadPart / 1000 / times);
}
