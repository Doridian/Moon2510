// The hook DLL (docs/HOOK.md). Loaded into LostSouls.exe before it runs,
// it points every function in the table at ours: the original's first five
// bytes become a jump. No CRT: the game's own is the one our functions use.
//
// E2150_HOOKS_OFF, a list of names (or *), leaves those functions the
// original's, to bisect a regression; a name after ! stays ours even so
// (*,!game_clock: all but that one the original's). @FILE: the list is in
// that file. A list too long to read turns nothing off and says so.
// E2150_HOOKS_ON says how many must stay ours: with another number the DLL
// refuses to load. E2150_TRACE, a file name, turns the
// probes on and writes their trace there. E2150_CALLS, a file name, counts
// the calls to each of ours that come through the original's address: the
// jump goes through a stub that counts (lock inc) first, and the counts are
// written there every 20 world ticks while tracing (calls_tick). Calls from
// one of ours to another in src/ go straight there and aren't counted, but one
// that ran only so is given 1 (reach.cpp).
// E2150_WIDE fits the interface to a wide screen (src/wide.h).
// hook.log, in the working directory, says what was done.

#include <windows.h>
#include "trace.h"
#include "saves.h"
#include "watch.h"
#include "orders.h"
#include "frames.h"
#include "input.h"
#include "recording.h"
#include "wide.h"
#include "../src/globals.h"

struct Probe {
    DWORD site;         // a call (E8 rel32) in the executable
    DWORD callee;       // what it calls
    void *ours;
    const char *name;
};

// build/lostsouls/hook/table.obj, written by tools/hook.py from config/hooks.tsv and
// config/probes.tsv
// VC6 marks code with floating point by a reference to _fltused, which a C
// runtime defines; the DLL has none. Our floating point is the FPU's own
// instructions, in the state the game's runtime set it up in.
extern "C" int _fltused = 0x9875;

extern "C" const Probe g_probes[];
extern "C" const DWORD g_probeCount;
extern "C" const DWORD g_exeTimeStamp;  // the executable's PE header, to refuse another

static HANDLE g_log = INVALID_HANDLE_VALUE;
static HANDLE g_trace = INVALID_HANDLE_VALUE;
static HANDLE g_calls = INVALID_HANDLE_VALUE;
static DWORD *g_counts;     // by hook
static BYTE *g_stubs;       // 16 bytes a hook: lock inc [count]; jmp ours
static DWORD g_ticks;

const DWORD STUB = 16;

// The jump target for hook i: a stub counting its calls, then ours
static void *counting(DWORD i, void *ours)
{
    BYTE *s = g_stubs + STUB * i;
    s[0] = 0xF0;    // lock
    s[1] = 0xFF;    // inc dword ptr [count]
    s[2] = 0x05;
    *(DWORD *)(s + 3) = (DWORD)&g_counts[i];
    s[7] = 0xE9;    // jmp rel32
    *(DWORD *)(s + 8) = (DWORD)ours - ((DWORD)s + 12);
    return s;
}

static void calls_write()
{
    char line[192];
    DWORD n;
    SetFilePointer(g_calls, 0, NULL, FILE_BEGIN);
    for (DWORD i = 0; i < g_hookCount; i++) {
        // one that only ours call isn't counted, but it ran
        wsprintfA(line, "%08lx\t%s\t%lu\r\n", g_hooks[i].original, g_hooks[i].name,
                  g_counts[i] ? g_counts[i] : reach(i) ? 1 : 0);
        WriteFile(g_calls, line, lstrlenA(line), &n, NULL);
    }
    SetEndOfFile(g_calls);
}

void calls_tick()
{
    if (g_calls != INVALID_HANDLE_VALUE && ++g_ticks % 20 == 0)
        calls_write();
}

void trace_write(const void *data, DWORD size)
{
    DWORD n;
    if (g_trace != INVALID_HANDLE_VALUE)
        WriteFile(g_trace, data, size, &n, NULL);
}

void say(const char *text)
{
    DWORD n;
    if (g_log != INVALID_HANDLE_VALUE)
        WriteFile(g_log, text, lstrlenA(text), &n, NULL);
}

// Is name in the list (names separated by commas or spaces; * is all)?
// Whether the list turns the function off: named or *, and not !named.
static bool listed(const char *list, const char *name)
{
    char word[128];
    bool off = false;
    while (*list) {
        int n = 0;
        while (*list == ',' || *list == ' ')
            list++;
        while (*list && *list != ',' && *list != ' ' && n < (int)sizeof word - 1)
            word[n++] = *list++;
        word[n] = 0;
        if (word[0] == '!' && lstrcmpiA(word + 1, name) == 0)
            return false;
        if (n && (lstrcmpA(word, "*") == 0 || lstrcmpiA(word, name) == 0))
            off = true;
    }
    return off;
}

bool patch(DWORD at, void *to, BYTE opcode)
{
    BYTE *p = (BYTE *)at;
    DWORD old;
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old))
        return false;
    p[0] = opcode;  // jmp rel32, or call rel32
    *(DWORD *)(p + 1) = (DWORD)to - (at + 5);
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    return true;
}

// E2150_SPEED=N: the game's time N times as fast. Every reader of the
// clock's rate (in kHz, g_clock_rate) measures it only while it's 0
// (measure_clock_rate), so a rate N times too low, set first, makes every
// interval the game times N times shorter: the tick thread's 20 ticks a
// second among them. A replay compares tick by tick, and a paused game runs
// none, so only how long it takes changes.
static void speed_install()
{
    char text[16];
    if (!GetEnvironmentVariableA("E2150_SPEED", text, sizeof text))
        return;
    DWORD n = 0;
    for (const char *p = text; *p >= '0' && *p <= '9'; p++)
        n = n * 10 + (*p - '0');
    if (n < 2)
        return;
    LARGE_INTEGER rate;
    QueryPerformanceFrequency(&rate);
    g_clock_rate = (int)(rate.LowPart / 1000 / n);
    char line[64];
    wsprintfA(line, "hook: time %lu times as fast\r\n", n);
    say(line);
}

// A call site pointed at its probe, and what came of it
static void probe_install(const Probe &p)
{
    char line[256];
    const BYTE *site = (const BYTE *)p.site;
    const char *what = "on";
    if (site[0] != 0xE8 || p.site + 5 + *(const LONG *)(site + 1) != p.callee)
        what = "NOT A CALL";    // the table is checked; this is the executable
    else if (!patch(p.site, p.ours, 0xE8))
        what = "FAILED";
    wsprintfA(line, "%08lx probe %s %s\r\n", p.site, what, p.name);
    say(line);
}

static bool install()
{
    static char off[1 << 20];
    char line[256];
    g_log = CreateFileA("hook.log", GENERIC_WRITE, FILE_SHARE_READ, NULL,
                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    BYTE *image = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != g_exeTimeStamp) {
        wsprintfA(line, "hook: not the executable the table is for (time stamp %08lx), nothing done\r\n",
                  nt->FileHeader.TimeDateStamp);
        say(line);
        return true;
    }

    DWORD length = GetEnvironmentVariableA("E2150_HOOKS_OFF", off, sizeof off);
    if (length >= sizeof off) {
        off[0] = 0;
        say("hook: E2150_HOOKS_OFF too long, nothing turned off (use * and !NAME)\r\n");
    } else if (!length) {
        off[0] = 0;
    }
    if (off[0] == '@') {
        HANDLE list = CreateFileA(off + 1, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD n = 0;
        if (list == INVALID_HANDLE_VALUE || !ReadFile(list, off, sizeof off - 1, &n, NULL))
            say("hook: E2150_HOOKS_OFF names a file that can't be read, nothing turned off\r\n");
        off[n] = 0;
        if (list != INVALID_HANDLE_VALUE)
            CloseHandle(list);
    }
    DWORD on = 0, i, asked = 0;
    char number[16];
    for (i = 0; i < g_hookCount; i++)
        on += !listed(off, g_hooks[i].name);
    if (GetEnvironmentVariableA("E2150_HOOKS_ON", number, sizeof number)) {
        for (const char *c = number; *c; c++)
            asked = asked * 10 + (*c - '0');
        wsprintfA(line, "hook: asked for %lu of %lu functions ours, %lu are\r\n", asked, g_hookCount, on);
        say(line);
        if (asked != on)
            return false;       // the loader stops the game
    }
    on = 0;
    char calls[MAX_PATH];
    if (GetEnvironmentVariableA("E2150_CALLS", calls, sizeof calls)) {
        g_counts = (DWORD *)VirtualAlloc(NULL, g_hookCount * sizeof(DWORD), MEM_COMMIT, PAGE_READWRITE);
        g_stubs = (BYTE *)VirtualAlloc(NULL, g_hookCount * STUB, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (g_counts && g_stubs)
            g_calls = CreateFileA(calls, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, NULL);
        say(g_calls != INVALID_HANDLE_VALUE ? "hook: counting calls\r\n"
                                            : "hook: can't count calls\r\n");
        if (g_calls != INVALID_HANDLE_VALUE && !reach_install())
            say("hook: can't tell which of ours only ours call\r\n");
    }
    for (i = 0; i < g_hookCount; i++) {
        const Hook &h = g_hooks[i];
        const char *what = "off";
        if (!listed(off, h.name))
            what = patch(h.original, g_calls != INVALID_HANDLE_VALUE ? counting(i, h.ours) : h.ours)
                   ? (on++, "on") : "FAILED";
        wsprintfA(line, "%08lx %s %s\r\n", h.original, what, h.name);
        say(line);
    }
    wsprintfA(line, "hook: %lu of %lu functions ours\r\n", on, g_hookCount);
    say(line);
    speed_install();
    const char *wide = wide_install();
    if (wide) {
        say(wide);
        for (i = 0; i < g_probeCount; i++)
            if (wide_probe(g_probes[i].name))
                probe_install(g_probes[i]);
    }

    char trace[MAX_PATH];
    if (!GetEnvironmentVariableA("E2150_TRACE", trace, sizeof trace))
        return true;
    g_trace = CreateFileA(trace, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_trace == INVALID_HANDLE_VALUE) {
        say("hook: can't write the trace, no probes\r\n");
        return true;
    }
    trace_install();
    frames_install();
    const char *o = orders_install();
    if (o)
        say(o);
    if ((o = input_install()) != NULL)
        say(o);
    if ((o = recording_install()) != NULL)
        say(o);
    TraceHeader header = { { 'E', '2', 'T', 'R' }, TRACE_VERSION, sizeof(TickRecord),
                           trace_short() ? 0 : sizeof(PlayerRecord),
                           trace_short() ? 0 : sizeof(ObjectRecord) };
    trace_write(&header, sizeof header);
    for (i = 0; i < g_probeCount; i++) {
        if (!wide_probe(g_probes[i].name))      // on already
            probe_install(g_probes[i]);
    }
    return true;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        if (!install())
            return FALSE;
        const char *w = watch_install();
        if (w)
            say(w);
    } else if (reason == DLL_THREAD_ATTACH)
        watch_thread();
    else if (reason == DLL_PROCESS_DETACH) {
        if (g_log != INVALID_HANDLE_VALUE)
            CloseHandle(g_log);
        if (g_trace != INVALID_HANDLE_VALUE)
            CloseHandle(g_trace);
        orders_close();
        recording_close();
    }
    return TRUE;
}
