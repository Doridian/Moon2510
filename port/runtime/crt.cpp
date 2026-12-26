// VC6's C runtime, where the game's code relies on what the system's does
// otherwise, and its functions src/ calls by their address.
#include <windows.h>
#include "runtime.h"
#include "smooth.h"
#include "../../src/address.h"

// --- memory, the exit -----------------------------------------------------------

extern "C" void deallocate(void *block)
{
    forget_address(block);
    free(block);
}

extern "C" void *move_bytes(void *to, const void *from, unsigned size)
{
    return memmove(to, from, size);
}

// atexit: what ends the static objects. The port's process ends without:
// they only give back memory.
extern "C" int register_exit(void (*)()) { return 0; }

// --- threads ----------------------------------------------------------------------

extern "C" HANDLE moon_make_thread(void *(*start)(void *), void *argument, unsigned *id);

struct ThreadStart {
    unsigned (*start)(void *);
    void *argument;
};

static void *run_thread(void *given)
{
    ThreadStart begin = *(ThreadStart *)given;
    delete (ThreadStart *)given;
    moon_start_fpu();
    begin.start(begin.argument);
    return 0;
}

// _beginthreadex
extern "C" uintptr_t begin_thread(void *, unsigned, unsigned (*start)(void *), void *argument,
                                  unsigned, unsigned *id)
{
    return (uintptr_t)moon_make_thread(run_thread, new ThreadStart{start, argument}, id);
}

// --- numbers ----------------------------------------------------------------------

// Each thread has a state of its own, 1 at its start
static thread_local uint32_t random_state = 1;

// The drawing takes the clock for a seed, and its chances from that. A frame
// that's drawn again (between.cpp) gets those of the original's last one: the
// state that began with, and the seeds it set, in the same order
static const int SEEDS = 64;            // more a frame aren't remembered
static thread_local struct {
    uint32_t state = 1;
    uint32_t seeds[SEEDS];
    int count = 0;
} last_frame;
static thread_local bool drawn_again;   // now: what follows is for that
static thread_local int next_seed;      // of last_frame's
static thread_local uint32_t state_before;

extern "C" void moon_srand(unsigned seed)
{
    if (drawn_again) {
        random_state = next_seed < last_frame.count ? last_frame.seeds[next_seed++] : seed;
        return;
    }
    if (last_frame.count < SEEDS)
        last_frame.seeds[last_frame.count++] = seed;
    random_state = seed;
}

// The original begins a frame
void moon_random_frame()
{
    last_frame.state = random_state;
    last_frame.count = 0;
}

void moon_random_again(bool on)
{
    if (on) {
        state_before = random_state;
        random_state = last_frame.state;
        next_seed = 0;
    } else {
        random_state = state_before;
    }
    drawn_again = on;
}

extern "C" int moon_rand()
{
    random_state = random_state * 0x343fd + 0x269ec3;
    return random_state >> 16 & 0x7fff;
}

int moon_weather_rand()
{
    static uint32_t state = 1;
    if (!moon_is_smooth())
        return moon_rand();             // the original's
    state = state * 0x343fd + 0x269ec3;
    return (int)(state >> 16 & 0x7fff);
}

// --- qsort ------------------------------------------------------------------------

static void exchange(char *a, char *b, size_t size)
{
    if (a != b)
        for (; size; size--, a++, b++) {
            char held = *a;
            *a = *b;
            *b = held;
        }
}

// Quicksort about the middle element, and up to eight by choosing the
// largest: where equal elements end is part of what the simulation does
extern "C" void moon_qsort(void *base, size_t count, size_t size,
                           int (*compare)(const void *, const void *))
{
    if (count < 2 || !size)
        return;
    char *low = (char *)base;
    char *high = low + (count - 1) * size;
    if (count <= 8) {
        for (; high > low; high -= size) {
            char *most = low;
            for (char *at = low + size; at <= high; at += size)
                if (compare(at, most) > 0)
                    most = at;
            exchange(most, high, size);
        }
        return;
    }
    exchange(low + count / 2 * size, low, size);
    char *up = low;
    char *down = high + size;
    for (;;) {
        do
            up += size;
        while (up <= high && compare(up, low) <= 0);
        do
            down -= size;
        while (down > low && compare(down, low) >= 0);
        if (down < up)
            break;
        exchange(up, down, size);
    }
    exchange(low, down, size);
    moon_qsort(low, (down - low) / size, size, compare);
    if (up < high)
        moon_qsort(up, (high - up) / size + 1, size, compare);
}

// --- texts ------------------------------------------------------------------------

extern "C" int _memicmp(const void *a, const void *b, size_t size)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (; size; size--, x++, y++) {
        int from = *x >= 'A' && *x <= 'Z' ? *x + 32 : *x;
        int other = *y >= 'A' && *y <= 'Z' ? *y + 32 : *y;
        if (from != other)
            return from - other;
    }
    return 0;
}

// -1 where the text doesn't fit, and then no end; no end either where it
// fits exactly
extern "C" int _vsnprintf(char *text, size_t size, const char *format, va_list arguments)
{
    va_list again;
    va_copy(again, arguments);
    int length = vsnprintf(0, 0, format, arguments);
    if (length >= 0) {
        char *whole = (char *)malloc((size_t)length + 1);
        vsnprintf(whole, (size_t)length + 1, format, again);
        memcpy(text, whole, (size_t)length < size ? (size_t)length + 1 : size);
        free(whole);
    }
    va_end(again);
    return length < 0 || (size_t)length > size ? -1 : length;
}

extern "C" int _snprintf(char *text, size_t size, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int length = _vsnprintf(text, size, format, arguments);
    va_end(arguments);
    return length;
}
