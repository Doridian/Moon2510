// The port's start: the original's data, what its C runtime calls before
// WinMain, then WinMain.
#include <execinfo.h>
#include <unistd.h>
#include <windows.h>
#include "runtime.h"

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR line, int show);

const char *moon_install;

// Address and function; the last has neither. A function that's 0 is one
// nobody has written (tools/port_link.py)
struct Start {
    void (*function)();
    uintptr_t address;
};
extern "C" const Start moon_starts[];

extern "C" [[noreturn]] void moon_missing(const char *name)
{
    fflush(stdout);
    fprintf(stderr, "moon2510: not there yet: %s\n", name);
    void *callers[16];
    int count = backtrace(callers, 16);
    backtrace_symbols_fd(callers + 1, count - 1, STDERR_FILENO);
    _exit(3);
}

void moon_start_fpu()
{
#if defined(__i386__) || defined(__x86_64__)
    unsigned short control = 0x027f;
    __asm__ __volatile__("fldcw %0" : : "m"(control));
#endif
}

void moon_run_starts()
{
    int skipped = 0;
    for (const Start *start = moon_starts; start->address; start++) {
        if (start->function)
            start->function();
        else
            skipped++;
    }
    if (skipped)
        fprintf(stderr, "moon2510: %d start-up functions aren't written\n", skipped);
}

// The arguments as WinMain gets them: one line
static char *command_line(int count, char **arguments)
{
    size_t size = 1;
    for (int i = 0; i < count; i++)
        size += strlen(arguments[i]) + 3;
    char *line = (char *)calloc(size, 1);
    for (int i = 0; i < count; i++) {
        int quoted = strchr(arguments[i], ' ') != 0;
        sprintf(line + strlen(line), quoted ? "%s\"%s\"" : "%s%s", i ? " " : "", arguments[i]);
    }
    return line;
}

int main(int count, char **arguments)
{
    const char *directory = getenv("MOON_INSTALL");
    if (count > 2 && !strcmp(arguments[1], "--install")) {
        directory = arguments[2];
        arguments += 2;
        count -= 2;
    }
    moon_install = directory ? directory : ".";
    if (!moon_load_data(moon_install))
        return 2;
    moon_start_fpu();
    moon_run_starts();
    return WinMain(0, 0, command_line(count - 1, arguments + 1), SW_SHOWNORMAL);
}
