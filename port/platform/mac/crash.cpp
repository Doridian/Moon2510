// A crash's report for a Mac: the signals, and the callers
#include "../system.h"
#include "../error.h"
#include <execinfo.h>
#include <mach/mach.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/ucontext.h>
#include <unistd.h>

namespace platform::os {

static void (*report)(const char *what, uintptr_t stack);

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

// Whether the instruction before a place is a call: bl or blr
static bool is_after_call(uintptr_t at)
{
    unsigned before = ((const unsigned *)at)[-1];
    return (before & 0xfc000000) == 0x94000000 || (before & 0xfffffc1f) == 0xd63f0000;
}

// The words on the stack that are behind a call of ours: also there where the way
// back ends early, as behind some libraries' functions
void write_stack(int file, uintptr_t top)
{
    vm_size_t read = 0;
    // (a read that fails where nothing is, instead of a fault of its own)
    for (vm_size_t size = sizeof in_stack; size >= 256 && !read; size /= 2)
        if (vm_read_overwrite(mach_task_self(), top, size, (vm_address_t)in_stack, &read) != KERN_SUCCESS)
            read = 0;
    static const MemoryRange program = program_in_memory();
    say(file, "calls found on the stack, the last first, some of them over already:\n");
    int count = 0;
    for (size_t i = 0; i < read / sizeof(uintptr_t) && count < 40; i++) {
        uintptr_t at = in_stack[i];
        if (at % 4 || at < program.start + 8 || at >= program.end || !is_after_call(at))
            continue;
        void *one = (void *)at;
        backtrace_symbols_fd(&one, 1, file);
        count++;
    }
}

// The faults that are watched for
static const struct { int number; const char *name; } FAULTS[] = {
    {SIGSEGV, "SEGV"}, {SIGBUS, "BUS"}, {SIGILL, "ILL"}, {SIGTRAP, "TRAP"}, {SIGFPE, "FPE"}, {SIGABRT, "ABRT"},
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
    const auto &at = ((ucontext_t *)state)->uc_mcontext->__ss;
#if defined(__aarch64__)
    uintptr_t place = at.__pc, stack = at.__sp;
#else
    uintptr_t place = at.__rip, stack = at.__rsp;
#endif
    uint64_t thread = 0;
    pthread_threadid_np(nullptr, &thread);
    char what[200];
    snprintf(what, sizeof what, "moon2510: signal %d (%s) at address %p, code at %#lx, thread %llu of %d\n",
             number, name_of(number), about->si_addr, (unsigned long)place, (unsigned long long)thread, (int)getpid());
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
    uint64_t thread = 0;
    pthread_threadid_np(nullptr, &thread);
    char what[80];
    snprintf(what, sizeof what, "thread %llu:\n", (unsigned long long)thread);
    for (int file : {STDERR_FILENO, log_file()})
        if (file >= 0) {
            say(file, what);
            backtrace_symbols_fd(callers + 2, count > 2 ? count - 2 : 0, file);
        }
    written = 1;
}

static void say_all(int, siginfo_t *, void *)
{
    report("moon2510: told to end (SIGQUIT); its threads:\n", 0);
    thread_act_array_t threads;
    mach_msg_type_number_t many = 0;
    if (task_threads(mach_task_self(), &threads, &many) == KERN_SUCCESS)
        for (mach_msg_type_number_t i = 0; i < many; i++) {
            pthread_t one = pthread_from_mach_thread_np(threads[i]);
            if (!one || pthread_equal(one, pthread_self()))
                continue;
            written = 0;
            // (the system's own threads don't take it)
            if (pthread_kill(one, SIGUSR2))
                continue;
            for (int tries = 0; tries < 20 && !written; tries++)
                usleep(5000);
        }
    _exit(3);
}

void run_watched(const std::function<void()> &body) { body(); }

void watch_crashes(void (*with)(const char *what, uintptr_t stack))
{
    report = with;
    void *once[1];
    backtrace(once, 1);                 // loads what it needs, which a handler shouldn't
    // (a stack of its own, for when the program's has run out)
    static char room[128 * 1024];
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
