// A crash's report for Windows: what nothing else has handled, and the callers
#include "../system.h"
#include "../error.h"
#include "text.h"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

namespace platform::os {

static void (*report)(const char *what, uintptr_t stack);

__attribute__((noinline)) int find_callers(void **callers, int most)
{
    return RtlCaptureStackBackTrace(1, (DWORD)most, callers, nullptr);     // without this function
}

// A place as its module's name and how far it lies in it: where the module was in memory
// is another place each time (docs/PORT.md, "For Windows", tells how to find its line)
void write_callers(int file, void *const *callers, int count)
{
    for (int i = 0; i < count; i++) {
        HMODULE module = nullptr;
        char line[MAX_PATH + 60], path[MAX_PATH] = "?";
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (const char *)callers[i], &module);
        if (module)
            GetModuleFileNameA(module, path, sizeof path);
        const char *name = strrchr(path, '\\');
        snprintf(line, sizeof line, "%s+0x%llx [%p]\n", name ? name + 1 : path,
                 (unsigned long long)((uintptr_t)callers[i] - (uintptr_t)module), callers[i]);
        say(file, line);
    }
}

static uintptr_t in_stack[2048];

// The words on the stack that are behind a call of ours
void write_stack(int file, uintptr_t top)
{
    SIZE_T read = 0;
    for (SIZE_T size = sizeof in_stack; size >= 256 && !read; size /= 2)
        if (!ReadProcessMemory(GetCurrentProcess(), (const void *)top, in_stack, size, &read))
            read = 0;
    say(file, "calls found on the stack, the last first, some of them over already:\n");
    const MemoryRange program = program_in_memory();
    int count = 0;
    for (size_t i = 0; i < read / sizeof(uintptr_t) && count < 40; i++) {
        MEMORY_BASIC_INFORMATION place;
        if (in_stack[i] < program.start + 0x1008 || in_stack[i] >= program.end
            || !VirtualQuery((const void *)in_stack[i], &place, sizeof place)
            || !(place.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
            continue;
        const unsigned char *at = (const unsigned char *)in_stack[i];
        if (at[-5] != 0xe8 && at[-2] != 0xff && at[-3] != 0xff && at[-6] != 0xff)
            continue;
        void *one = (void *)at;
        write_callers(file, &one, 1);
        count++;
    }
}

static const struct { DWORD code; const char *name; } FAULTS[] = {
    {EXCEPTION_ACCESS_VIOLATION, "access violation"}, {EXCEPTION_IN_PAGE_ERROR, "page not read"},
    {EXCEPTION_STACK_OVERFLOW, "stack overflow"}, {EXCEPTION_ILLEGAL_INSTRUCTION, "illegal instruction"},
    {EXCEPTION_PRIV_INSTRUCTION, "privileged instruction"}, {EXCEPTION_INT_DIVIDE_BY_ZERO, "division by zero"},
    {EXCEPTION_INT_OVERFLOW, "overflow"}, {EXCEPTION_DATATYPE_MISALIGNMENT, "misalignment"},
    {EXCEPTION_BREAKPOINT, "breakpoint"},
};

static LONG WINAPI say_fault(EXCEPTION_POINTERS *fault)
{
    static volatile LONG begun;
    if (InterlockedExchange(&begun, 1))
        return EXCEPTION_EXECUTE_HANDLER;           // one of the report's own, or another thread's
    const EXCEPTION_RECORD &record = *fault->ExceptionRecord;
    const char *name = "?";
    for (const auto &one : FAULTS)
        if (one.code == record.ExceptionCode)
            name = one.name;
    const bool has_address = record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters > 1;
    char what[240];
    snprintf(what, sizeof what, "moon2510: exception %#lx (%s) at address %#llx, code at %p, thread %lu of %lu\n",
             record.ExceptionCode, name, has_address ? (unsigned long long)record.ExceptionInformation[1] : 0ull,
             record.ExceptionAddress, GetCurrentThreadId(), GetCurrentProcessId());
    report(what, fault->ContextRecord->Rsp);
    return EXCEPTION_EXECUTE_HANDLER;               // the program ends, with the exception's code
}

// Before a thread's outermost frame, which is the library's (mcfgthread's, __MCF_seh_thread_top)
static EXCEPTION_DISPOSITION fault_in_thread(EXCEPTION_RECORD *record, void *, CONTEXT *context, void *)
{
    if (record->ExceptionFlags & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND))
        return ExceptionContinueSearch;             // the thread ends as it's meant to
    EXCEPTION_POINTERS fault = {record, context};
    say_fault(&fault);
    end_at_once((int)record->ExceptionCode);
}

static void leave_room_for_report()
{
    ULONG room = 64 * 1024;                         // where the stack has run out
    SetThreadStackGuarantee(&room);
}

__attribute__((noinline)) void run_watched(const std::function<void()> &body)
{
    __asm__ __volatile__(".seh_handler %c0, @except" : : "i"(fault_in_thread));
    leave_room_for_report();
    body();
    // (a call that returns to a function's last instructions finds no handler there any more)
    __asm__ __volatile__("nop");
}

static void say_abort(int)
{
    report("moon2510: ended by abort\n", 0);
    end_at_once(3);
}

// (A program that stands still can't be told to end with a report here)
const char TOLD_TO_END[] = "";

void watch_crashes(void (*with)(const char *what, uintptr_t stack))
{
    report = with;
    leave_room_for_report();
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // no window of the system's own
    SetUnhandledExceptionFilter(say_fault);
    signal(SIGABRT, say_abort);
}

}
