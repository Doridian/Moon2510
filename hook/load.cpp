// The loader (docs/HOOK.md): e2150load.exe [ARGS...] starts the game
// from its own directory, suspended, with ARGS; loads e2150hook.dll into it;
// resumes it, waits for it, and returns its exit code. No CRT.

#include <windows.h>

#ifdef LOSTSOULS
#define GAME "LostSouls.exe"
#else
#define GAME "Earth2150.exe"
#endif

static void fail(const char *what)
{
    char text[300];
    DWORD n;
    wsprintfA(text, "e2150load: %s (error %lu)\r\n", what, GetLastError());
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, lstrlenA(text), &n, NULL);
    ExitProcess(1);
}

// The command line after our own name.
static const char *arguments()
{
    const char *p = GetCommandLineA();
    if (*p == '"') {
        for (p++; *p && *p != '"'; p++)
            ;
        if (*p)
            p++;
    } else {
        while (*p && *p != ' ' && *p != '\t')
            p++;
    }
    while (*p == ' ' || *p == '\t')
        p++;
    return p;
}

extern "C" void start()
{
    char dir[MAX_PATH], exe[MAX_PATH], dll[MAX_PATH], command[1024];
    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    while (n && dir[n - 1] != '\\' && dir[n - 1] != '/')
        n--;
    dir[n] = 0;
    wsprintfA(exe, "%s" GAME, dir);
    wsprintfA(dll, "%se2150hook.dll", dir);
    wsprintfA(command, "\"%s\" %s", exe, arguments());

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    GetStartupInfoA(&si);   // ours, filled in: no memset without a CRT
    if (!CreateProcessA(exe, command, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, dir, &si, &pi))
        fail("can't start Earth2150.exe");

    // LoadLibraryA(dll) in the game, by a thread of its own
    DWORD size = lstrlenA(dll) + 1;
    void *remote = VirtualAllocEx(pi.hProcess, NULL, size, MEM_COMMIT, PAGE_READWRITE);
    if (!remote || !WriteProcessMemory(pi.hProcess, remote, dll, size, NULL)) {
        TerminateProcess(pi.hProcess, 1);
        fail("can't write into the game");
    }
    FARPROC load = GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
    HANDLE thread = CreateRemoteThread(pi.hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)load,
                                       remote, 0, NULL);
    DWORD module = 0;
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        GetExitCodeThread(thread, &module);
        CloseHandle(thread);
    }
    if (!module) {
        TerminateProcess(pi.hProcess, 1);
        fail("can't load e2150hook.dll into the game");
    }
    VirtualFreeEx(pi.hProcess, remote, 0, MEM_RELEASE);

    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    ExitProcess(code);
}
