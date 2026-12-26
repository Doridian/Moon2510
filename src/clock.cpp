// The game's clock: a 64-bit counter, and its rate in kHz.
//
// The original reads the time stamp counter (rdtsc) and measures its rate
// against the performance counter. The tick thread's interval is that rate
// times 1000, over 20 ticks a second, computed in 32 bits: with a TSC at
// 4.295 GHz or more it wraps, the interval comes out hundreds of times too
// short, and the simulation runs as fast as the machine can. Ours is the
// performance counter, whose rate Windows gives exactly. Not the original's
// code (config/functions.tsv: fix); the port needs the same.
#include <windows.h>
#include "globals.h"

extern "C" unsigned __int64 game_clock()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

extern "C" int measure_clock_rate()
{
    LARGE_INTEGER rate;
    QueryPerformanceFrequency(&rate);
    // a few MHz in practice; the game keeps the rate in kHz, in 32 bits
    g_clock_rate = (int)(rate.LowPart / 1000);
    return g_clock_rate;
}
