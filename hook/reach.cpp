// Which of ours ran (docs/HOOK.md, "Counting calls"), whoever called them:
// ours call each other straight, past the counting stubs at the original's
// addresses. Each of ours starts with a breakpoint, once: the handler puts
// its first byte back, notes it, and goes on.
#include <windows.h>
#include "trace.h"

static BYTE *g_first;                   // by hook: its first byte,
static BYTE *g_reached;                 // and whether it ran

static LONG WINAPI reached(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_BREAKPOINT)
        return EXCEPTION_CONTINUE_SEARCH;
    DWORD at = (DWORD)e->ExceptionRecord->ExceptionAddress;
    bool one = false;
    for (DWORD i = 0; i < g_hookCount; i++)     // the linker may have made two of ours one
        if ((DWORD)g_hooks[i].ours == at) {
            // two threads may come at once: the second finds it put back
            *(volatile BYTE *)at = g_first[i];
            g_reached[i] = 1;
            one = true;
        }
    if (!one)
        return EXCEPTION_CONTINUE_SEARCH;
    FlushInstructionCache(GetCurrentProcess(), (void *)at, 1);
    e->ContextRecord->Eip = at;
    return EXCEPTION_CONTINUE_EXECUTION;
}

bool reach_install()
{
    typedef void *(WINAPI *AddHandler)(ULONG, LONG (WINAPI *)(EXCEPTION_POINTERS *));
    AddHandler add = (AddHandler)GetProcAddress(GetModuleHandleA("kernel32.dll"),
                                                "AddVectoredExceptionHandler");
    g_first = (BYTE *)VirtualAlloc(NULL, 2 * g_hookCount, MEM_COMMIT, PAGE_READWRITE);
    if (!add || !g_first || !add(1, reached)) {
        g_first = NULL;
        return false;
    }
    g_reached = g_first + g_hookCount;
    DWORD i, old;
    for (i = 0; i < g_hookCount; i++)
        g_first[i] = *(const BYTE *)g_hooks[i].ours;
    for (i = 0; i < g_hookCount; i++)
        if (VirtualProtect(g_hooks[i].ours, 1, PAGE_EXECUTE_READWRITE, &old))
            *(volatile BYTE *)g_hooks[i].ours = 0xCC;
    return true;
}

bool reach(DWORD hook)
{
    return g_first && g_reached[hook];
}
