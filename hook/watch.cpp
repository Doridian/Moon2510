// Watchpoints (docs/HOOK.md): E2150_WATCH, up to four addresses (hex,
// comma-separated), each watched for 4-byte writes in every thread with the
// debug registers. Each write is a line in watch.log: the thread, the
// address, the instruction after the writing one, the value written. An
// address ending in x is watched for being run instead (a function's
// start): its line has the address twice, then where the call returns to.
#include <windows.h>
#include <tlhelp32.h>
#include "watch.h"

static DWORD g_watch[4];
static bool g_run[4];           // watched for being run, not written
static DWORD g_watchCount;
static HANDLE g_watchLog = INVALID_HANDLE_VALUE;

typedef HANDLE (WINAPI *OpenThreadFn)(DWORD, BOOL, DWORD);
typedef PVOID (WINAPI *AddHandlerFn)(ULONG, LONG (CALLBACK *)(EXCEPTION_POINTERS *));

static LONG CALLBACK on_exception(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP)
        return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = e->ContextRecord;
    DWORD hits = c->Dr6 & 0xF;
    if (!hits)
        return EXCEPTION_CONTINUE_SEARCH;
    for (DWORD i = 0; i < g_watchCount; i++) {
        if (!(hits & (1 << i)))
            continue;
        char line[64];
        DWORD n;
        // run: at the function's start, the return address is on top of the stack
        DWORD value = g_run[i] ? *(const DWORD *)c->Esp : *(const DWORD *)g_watch[i];
        wsprintfA(line, "%lu %08lx %08lx %08lx\r\n", GetCurrentThreadId(), g_watch[i], c->Eip,
                  value);
        WriteFile(g_watchLog, line, lstrlenA(line), &n, NULL);
        if (g_run[i])
            c->EFlags |= 0x10000;   // RF: run the instruction without breaking again
    }
    c->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

static void arm(HANDLE thread)
{
    CONTEXT c;
    c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    c.Dr0 = g_watch[0];
    c.Dr1 = g_watch[1];
    c.Dr2 = g_watch[2];
    c.Dr3 = g_watch[3];
    c.Dr6 = 0;
    c.Dr7 = 0;
    for (DWORD i = 0; i < g_watchCount; i++)
        // local enable; write, 4 bytes (or run: both fields zero)
        c.Dr7 |= (1 << (2 * i)) | ((g_run[i] ? 0 : 0xD) << (16 + 4 * i));
    SetThreadContext(thread, &c);
}

void watch_thread()
{
    if (g_watchCount)
        arm(GetCurrentThread());
}

// Returns a line for hook.log.
const char *watch_install()
{
    char list[128];
    if (!GetEnvironmentVariableA("E2150_WATCH", list, sizeof list))
        return NULL;
    const char *p = list;
    while (*p && g_watchCount < 4) {
        DWORD a = 0;
        bool run = false;
        for (; *p && *p != ','; p++) {
            char ch = *p;
            if ((ch | 0x20) == 'x') {
                run = true;
                continue;
            }
            a = a * 16 + (ch <= '9' ? ch - '0' : (ch | 0x20) - 'a' + 10);
        }
        g_run[g_watchCount] = run;
        g_watch[g_watchCount++] = a;
        if (*p)
            p++;
    }
    HMODULE k = GetModuleHandleA("kernel32.dll");
    AddHandlerFn add = (AddHandlerFn)GetProcAddress(k, "AddVectoredExceptionHandler");
    OpenThreadFn open = (OpenThreadFn)GetProcAddress(k, "OpenThread");
    if (!add || !open)
        return "watch: no vectored handlers here\r\n";
    g_watchLog = CreateFileA("watch.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    add(1, on_exception);
    // the threads there are (the game's, suspended); later ones arm themselves
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 t;
    t.dwSize = sizeof t;
    for (BOOL ok = Thread32First(snap, &t); ok; ok = Thread32Next(snap, &t)) {
        if (t.th32OwnerProcessID != GetCurrentProcessId() || t.th32ThreadID == GetCurrentThreadId())
            continue;
        HANDLE h = open(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME, FALSE,
                        t.th32ThreadID);
        if (h) {
            arm(h);
            CloseHandle(h);
        }
    }
    CloseHandle(snap);
    return "watch: armed\r\n";
}
