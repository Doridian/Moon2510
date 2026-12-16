// The hook DLL (docs/HOOK.md). Loaded into Earth2150.exe before it runs,
// it points every function in the table at ours: the original's first five
// bytes become a jump. No CRT: the game's own is the one our functions use.
//
// E2150_HOOKS_OFF, a list of names (or *), leaves those functions the
// original's, to bisect a regression. E2150_TRACE, a file name, turns the
// probes on and writes their trace there. hook.log, in the working
// directory, says what was done.

#include <windows.h>
#include "trace.h"
#include "watch.h"
#include "orders.h"

struct Hook {
    DWORD original;     // the function's address in the executable
    void *ours;
    const char *name;
};

struct Probe {
    DWORD site;         // a call (E8 rel32) in the executable
    DWORD callee;       // what it calls
    void *ours;
    const char *name;
};

// build/hook/table.obj, written by tools/hook.py from config/hooks.tsv and
// config/probes.tsv
extern "C" const Hook g_hooks[];
extern "C" const DWORD g_hookCount;
extern "C" const Probe g_probes[];
extern "C" const DWORD g_probeCount;
extern "C" const DWORD g_exeTimeStamp;  // the executable's PE header, to refuse another

static HANDLE g_log = INVALID_HANDLE_VALUE;
static HANDLE g_trace = INVALID_HANDLE_VALUE;

void trace_write(const void *data, DWORD size)
{
    DWORD n;
    if (g_trace != INVALID_HANDLE_VALUE)
        WriteFile(g_trace, data, size, &n, NULL);
}

static void say(const char *text)
{
    DWORD n;
    if (g_log != INVALID_HANDLE_VALUE)
        WriteFile(g_log, text, lstrlenA(text), &n, NULL);
}

// Is name in the list (names separated by commas or spaces; * is all)?
static bool listed(const char *list, const char *name)
{
    char word[128];
    while (*list) {
        int n = 0;
        while (*list == ',' || *list == ' ')
            list++;
        while (*list && *list != ',' && *list != ' ' && n < (int)sizeof word - 1)
            word[n++] = *list++;
        word[n] = 0;
        if (n && (lstrcmpA(word, "*") == 0 || lstrcmpiA(word, name) == 0))
            return true;
    }
    return false;
}

static bool patch(DWORD at, void *to, BYTE opcode = 0xE9)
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

static void install()
{
    char line[256], off[1024];
    g_log = CreateFileA("hook.log", GENERIC_WRITE, FILE_SHARE_READ, NULL,
                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    BYTE *image = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != g_exeTimeStamp) {
        wsprintfA(line, "hook: not the executable the table is for (time stamp %08lx), nothing done\r\n",
                  nt->FileHeader.TimeDateStamp);
        say(line);
        return;
    }

    if (!GetEnvironmentVariableA("E2150_HOOKS_OFF", off, sizeof off))
        off[0] = 0;
    DWORD on = 0, i;
    for (i = 0; i < g_hookCount; i++) {
        const Hook &h = g_hooks[i];
        const char *what = "off";
        if (!listed(off, h.name))
            what = patch(h.original, h.ours) ? (on++, "on") : "FAILED";
        wsprintfA(line, "%08lx %s %s\r\n", h.original, what, h.name);
        say(line);
    }
    wsprintfA(line, "hook: %lu of %lu functions ours\r\n", on, g_hookCount);
    say(line);

    char trace[MAX_PATH];
    if (!GetEnvironmentVariableA("E2150_TRACE", trace, sizeof trace))
        return;
    g_trace = CreateFileA(trace, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_trace == INVALID_HANDLE_VALUE) {
        say("hook: can't write the trace, no probes\r\n");
        return;
    }
    trace_install();
    const char *o = orders_install();
    if (o)
        say(o);
    TraceHeader header = { { 'E', '2', 'T', 'R' }, TRACE_VERSION, sizeof(TickRecord) };
    trace_write(&header, sizeof header);
    for (i = 0; i < g_probeCount; i++) {
        const Probe &p = g_probes[i];
        const BYTE *site = (const BYTE *)p.site;
        const char *what = "on";
        if (site[0] != 0xE8 || p.site + 5 + *(const LONG *)(site + 1) != p.callee)
            what = "NOT A CALL";    // the table is checked; this is the executable
        else if (!patch(p.site, p.ours, 0xE8))
            what = "FAILED";
        wsprintfA(line, "%08lx probe %s %s\r\n", p.site, what, p.name);
        say(line);
    }
}

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        install();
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
    }
    return TRUE;
}
