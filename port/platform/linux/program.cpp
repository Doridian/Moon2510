// The libraries and the program itself for Linux
#include "../system.h"
#include <dlfcn.h>
#include <link.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

namespace platform::os {

const char VULKAN_LIBRARY[] = "libvulkan.so.1";
const char NET_LIBRARY[] = "libmoon2510-net.so";

void *open_library(const char *name) { return dlopen(name, RTLD_NOW | RTLD_LOCAL | RTLD_NODELETE); }
const char *library_error() { return dlerror(); }
void *find_function(void *library, const char *name) { return dlsym(library, name); }

BlockedSignals::BlockedSignals()
{
    static_assert(sizeof(sigset_t) <= sizeof kept && alignof(sigset_t) <= 8);
    pthread_sigmask(SIG_SETMASK, nullptr, (sigset_t *)kept);
}

void BlockedSignals::put_back() const { pthread_sigmask(SIG_SETMASK, (const sigset_t *)kept, nullptr); }

static struct {
    struct sigaction action;
    bool known;
} handlers[NSIG];

void keep_crash_handlers()
{
    for (int number = 1; number < NSIG; number++)
        handlers[number].known = sigaction(number, nullptr, &handlers[number].action) == 0;
}

// (SIGURG stays Go's: its threads nudge each other with it, and nobody else has it)
void put_back_crash_handlers()
{
    for (int number = 1; number < NSIG; number++) {
        const struct sigaction &before = handlers[number].action;
        struct sigaction now;
        if (handlers[number].known && number != SIGURG && sigaction(number, nullptr, &now) == 0
                && (now.sa_sigaction != before.sa_sigaction || now.sa_flags != before.sa_flags))
            sigaction(number, &before, nullptr);
    }
}

void take_arguments(int *, char ***) {}
const char *environment(const char *name) { return getenv(name); }
void set_environment(const char *name, const char *value) { value ? setenv(name, value, 1) : unsetenv(name); }

MemoryRange program_in_memory()
{
    MemoryRange found = {0, 0};
    dl_iterate_phdr([](dl_phdr_info *file, size_t, void *given) {
        MemoryRange *all = (MemoryRange *)given;
        for (int i = 0; i < file->dlpi_phnum; i++) {        // (the first file is the program itself)
            const auto &part = file->dlpi_phdr[i];
            if (part.p_type != PT_LOAD)
                continue;
            uintptr_t start = file->dlpi_addr + part.p_vaddr;
            if (!all->start)
                all->start = start;
            all->end = start + part.p_filesz;
        }
        return 1;
    }, &found);
    return found;
}

bool is_terminal(FILE *stream) { return isatty(fileno(stream)); }

bool says_to_somebody() { return true; }

void no_standard_input()
{
    if (!freopen("/dev/null", "r", stdin))
        fclose(stdin);
}

void sleep_milliseconds(int time)
{
    timespec wanted = {time / 1000, time % 1000 * 1000000L};
    nanosleep(&wanted, nullptr);
}

void end_at_once(int status) { _exit(status); }

void call_at_exit(void (*call)(int status))
{
    on_exit([](int status, void *given) { ((void (*)(int))given)(status); }, (void *)call);
}

}
