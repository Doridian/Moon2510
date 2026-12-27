#include "../around.h"
#include <signal.h>
#include <stdio.h>
#include <windows.h>
#include <tlhelp32.h>

void around_start() { SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX); }

void block_a_signal() {}                // there are none that could be

std::string handlers_now()
{
    // (each can only be read by setting it)
    LPTOP_LEVEL_EXCEPTION_FILTER fault = SetUnhandledExceptionFilter(nullptr);
    SetUnhandledExceptionFilter(fault);
    std::string all = "faults: ";
    char line[60];
    snprintf(line, sizeof line, "%p", (void *)fault);
    all += line;
    for (int number : {SIGABRT, SIGFPE, SIGILL, SIGINT, SIGSEGV, SIGTERM}) {
        void (*one)(int) = signal(number, SIG_DFL);
        signal(number, one);
        snprintf(line, sizeof line, ", %d: %p", number, (void *)one);
        all += line;
    }
    return all;
}

int threads_now()
{
    int count = 0;
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 one = {};
    one.dwSize = sizeof one;
    for (BOOL there = Thread32First(all, &one); there; there = Thread32Next(all, &one))
        count += one.th32OwnerProcessID == GetCurrentProcessId();
    CloseHandle(all);
    return count;
}

bool has_the_library() { return GetModuleHandleW(L"moon2510-net.dll") != nullptr; }

void tell_to_end() {}                   // nobody can here
