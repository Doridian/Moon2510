// A crash's report for Linux: the signals, and the callers
#include "../system.h"
#include "../error.h"
#include <dirent.h>
#include <execinfo.h>
#include <fcntl.h>
#include <initializer_list>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <ucontext.h>
#include <unistd.h>

extern "C" const char __executable_start[], etext[];

namespace platform::os {

static void (*report)(const char *what, uintptr_t stack);

static void say(int file, const char *text) { write_file(file, text, strlen(text)); }

__attribute__((noinline)) int find_callers(void **callers, int most)
{
    void *all[64];                      // with this function
    int count = backtrace(all, most < 64 ? most + 1 : 64) - 1;
    for (int i = 0; i < count; i++)
        callers[i] = all[i + 1];
    return count;
}

void write_callers(int file, void *const *callers, int count) { backtrace_symbols_fd(callers, count, file); }

static uintptr_t in_stack[2048];

// The words on the stack that are behind a call of ours: also there where the way
// back ends early, as behind some libraries' functions
void write_stack(int file, uintptr_t top)
{
    iovec to = {in_stack, sizeof in_stack}, from = {(void *)top, sizeof in_stack};
    ssize_t read = 0;
    for (; from.iov_len >= 256 && read <= 0; from.iov_len /= 2)
        read = process_vm_readv(getpid(), &to, 1, &from, 1, 0);
    say(file, "calls found on the stack, the last first, some of them over already:\n");
    int count = 0;
    for (ssize_t i = 0; i < read / (ssize_t)sizeof(uintptr_t) && count < 40; i++) {
        const unsigned char *at = (const unsigned char *)in_stack[i];
        if ((const char *)at < __executable_start + 8 || (const char *)at >= etext)
            continue;
        if (at[-5] != 0xe8 && at[-2] != 0xff && at[-3] != 0xff && at[-6] != 0xff)
            continue;
        void *one = (void *)at;
        backtrace_symbols_fd(&one, 1, file);
        count++;
    }
}

// The faults that are watched for
static const struct { int number; const char *name; } FAULTS[] = {
    {SIGSEGV, "SEGV"}, {SIGBUS, "BUS"}, {SIGILL, "ILL"}, {SIGFPE, "FPE"}, {SIGABRT, "ABRT"},
};

static const char *name_of(int number)
{
    for (const auto &fault : FAULTS)
        if (fault.number == number)
            return fault.name;
    return "?";
}

static void say_fault(int number, siginfo_t *about, void *state)
{
    const mcontext_t &at = ((ucontext_t *)state)->uc_mcontext;
#if defined(__x86_64__)
    uintptr_t place = at.gregs[REG_RIP], stack = at.gregs[REG_RSP];
#else
    uintptr_t place = 0, stack = 0;
#endif
    char what[200];
    snprintf(what, sizeof what, "moon2510: signal %d (%s) at address %p, code at %#lx, thread %ld of %d\n",
             number, name_of(number), about->si_addr, (unsigned long)place, (long)syscall(SYS_gettid),
             (int)getpid());
    report(what, stack);
    raise(number);
}

// For a game that stands still: SIGQUIT (control and \\ in the terminal, or
// kill -QUIT) writes where each of its threads is, and ends it
static volatile sig_atomic_t written;

static void say_thread(int, siginfo_t *, void *)
{
    void *callers[48];
    int count = backtrace(callers, 48);
    char what[80];
    snprintf(what, sizeof what, "thread %ld:\n", (long)syscall(SYS_gettid));
    for (int file : {STDERR_FILENO, log_file()})
        if (file >= 0) {
            say(file, what);
            backtrace_symbols_fd(callers + 2, count - 2, file);
        }
    written = 1;
}

static void say_all(int, siginfo_t *, void *)
{
    static char entries[16384];
    report("moon2510: told to end (SIGQUIT); its threads:\n", 0);
    int tasks = open("/proc/self/task", O_RDONLY | O_DIRECTORY);
    long own = syscall(SYS_gettid), size;
    while (tasks >= 0 && (size = syscall(SYS_getdents64, tasks, entries, sizeof entries)) > 0)
        for (long at = 0; at < size; at += ((dirent64 *)(entries + at))->d_reclen) {
            long thread = atol(((dirent64 *)(entries + at))->d_name);
            if (thread <= 0 || thread == own)
                continue;
            written = 0;
            syscall(SYS_tgkill, getpid(), thread, SIGUSR2);
            // (a driver's own threads don't answer)
            for (int i = 0; i < 20 && !written; i++)
                usleep(5000);
        }
    _exit(3);
}

void watch_crashes(void (*with)(const char *what, uintptr_t stack))
{
    report = with;
    void *once[1];
    backtrace(once, 1);                 // loads what it needs, which a handler shouldn't
    // (a stack of its own, for when the program's has run out)
    static char room[64 * 1024];
    stack_t own = {};
    own.ss_sp = room;
    own.ss_size = sizeof room;
    sigaltstack(&own, 0);
    struct sigaction action = {};
    action.sa_sigaction = say_fault;
    action.sa_flags = SA_SIGINFO | SA_RESETHAND | SA_ONSTACK;
    for (const auto &fault : FAULTS)
        sigaction(fault.number, &action, 0);
    action.sa_sigaction = say_all;
    sigaction(SIGQUIT, &action, 0);
    action.sa_sigaction = say_thread;
    // (Go's threads have small stacks: a network game's, port/net/hublink.cpp)
    action.sa_flags = SA_SIGINFO | SA_RESTART | SA_ONSTACK;
    sigaction(SIGUSR2, &action, 0);
}

}
