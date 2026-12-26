// What the log says of the program's end where that's a mistake: a fault, a
// function nobody has written, or a game that stands still and is told to end.
#include "../platform/error.h"
#include <dirent.h>
#include <execinfo.h>
#include <fcntl.h>
#include <initializer_list>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <pthread.h>
#include <sys/ucontext.h>
#else
#include <sys/syscall.h>
#include <sys/uio.h>
#include <ucontext.h>
#endif
#include <unistd.h>
#include "runtime.h"

static long thread_number()
{
#ifdef __APPLE__
    uint64_t number = 0;
    pthread_threadid_np(nullptr, &number);
    return (long)number;
#else
    return syscall(SYS_gettid);
#endif
}

static void say(int file, const char *text)
{
    if (write(file, text, strlen(text)) < 0) {
        // nobody left to tell
    }
}

#ifndef __APPLE__                       // (it needs a read that may fail, and the program's own bounds)
extern "C" const char __executable_start[], etext[];

static uintptr_t in_stack[2048];

// Whether the instruction before a place can be a call
static bool is_after_call(const unsigned char *at)
{
#if defined(__aarch64__)
    unsigned before;
    if ((uintptr_t)at % 4)
        return false;
    memcpy(&before, at - 4, 4);
    return (before & 0xfc000000) == 0x94000000 || (before & 0xfffffc1f) == 0xd63f0000;     // bl, blr
#else
    return at[-5] == 0xe8 || at[-2] == 0xff || at[-3] == 0xff || at[-6] == 0xff;
#endif
}

// The words on the stack that are behind a call of ours: more than the way back
// has, but also there where that ends early, as behind some libraries' functions
static void write_stack(int file, uintptr_t top)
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
        if (!is_after_call(at))
            continue;
        void *one = (void *)at;
        backtrace_symbols_fd(&one, 1, file);
        count++;
    }
}
#endif

static void report(const char *what, [[maybe_unused]] uintptr_t stack)
{
    // The way back last: where the stack is spoilt, looking for it is a fault
    // of its own, and the rest is written by then
    for (int file : {STDERR_FILENO, platform::log_file()}) {
        if (file < 0)
            continue;
        say(file, what);
        if (file != STDERR_FILENO) {
            say(file, "what came before it (seconds since the start):\n");
            platform::write_notes(file);
        }
#ifndef __APPLE__
        if (stack)
            write_stack(file, stack);
#endif
    }
    void *callers[48];
    int count = backtrace(callers, 48);
    for (int file : {STDERR_FILENO, platform::log_file()})
        if (file >= 0) {
            say(file, "the way back:\n");
            backtrace_symbols_fd(callers + 1, count - 1, file);
        }
    if (platform::log_file() >= 0)
        say(STDERR_FILENO, "moon2510: moon2510.log in the player's directory has more\n");
}

bool moon_go_on;

extern "C" void moon_missing(const char *name)
{
    static const char *asked = getenv("MOON_GO_ON");
    if (asked ? atoi(asked) != 0 : moon_go_on) {
        static const char *said[256];
        static int count;
        for (int i = 0; i < count; i++)
            if (said[i] == name)
                return;
        if (count < 256)
            said[count++] = name;
        platform::log_line("gone on without %s", name);
        return;
    }
    fflush(stdout);
    char what[300];
    snprintf(what, sizeof what, "moon2510: not there yet: %s\n", name);
    report(what, 0);
    _exit(3);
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
#if defined(__APPLE__) && defined(__aarch64__)
    uintptr_t place = at->__ss.__pc, stack = at->__ss.__sp;
#elif defined(__APPLE__)
    uintptr_t place = at->__ss.__rip, stack = at->__ss.__rsp;
#elif defined(__x86_64__)
    uintptr_t place = at.gregs[REG_RIP], stack = at.gregs[REG_RSP];
#elif defined(__aarch64__)
    uintptr_t place = at.pc, stack = at.sp;
#else
    uintptr_t place = 0, stack = 0;
#endif
    char what[200];
    snprintf(what, sizeof what, "moon2510: signal %d (%s) at address %p, code at %#lx, thread %ld of %d\n",
             number, name_of(number), about->si_addr, (unsigned long)place, thread_number(),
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
    snprintf(what, sizeof what, "thread %ld:\n", thread_number());
    for (int file : {STDERR_FILENO, platform::log_file()})
        if (file >= 0) {
            say(file, what);
            backtrace_symbols_fd(callers + 2, count - 2, file);
        }
    written = 1;
}

static void say_all(int, siginfo_t *, void *)
{
    report("moon2510: told to end (SIGQUIT); its threads:\n", 0);
#ifndef __APPLE__                       // (there only the one that got it is written)
    static char entries[16384];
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
#endif
    _exit(3);
}

void moon_watch_faults()
{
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
