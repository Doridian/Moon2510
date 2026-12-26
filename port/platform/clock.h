// The time (docs/PLATFORM.md, "The clock"): one clock for the game's ticks,
// its waits and its dates. It can be stood still and stepped by hand, for
// replays and tests.
#ifndef MOON_PLATFORM_CLOCK_H
#define MOON_PLATFORM_CLOCK_H

#include <stdint.h>

namespace platform {

// Counts a second. The game keeps the rate in kHz, and 1000 times that in
// 32 bits, so it has to stay under 4.29 GHz.
constexpr int64_t CLOCK_RATE = 10000000;

enum class ClockMode {
    Real,                               // the machine's
    Stepped,                            // stands still but for clock_step; waits last until then
    Jumping                             // a wait that would last moves it to its end. For one
                                        // thread: a second one's waits would all end at once
};

void clock_mode(ClockMode mode);
void clock_speed(int times);            // the machine's clock runs so many times as fast, and waits are as much
                                        // shorter: for the harness, before anything has asked for the time
int64_t clock_now();                    // since the program started, never backwards
uint32_t clock_milliseconds();
void clock_step(int64_t counts);        // nothing if the clock is Real
void clock_sleep(uint32_t milliseconds);        // 0: the other threads' turn
void clock_sleep_until(int64_t end);    // as clock_now() has it

// A date, as the calendar has it
struct Date {
    int year, month, day;               // from 1
    int weekday;                        // 0: Sunday
    int hour, minute, second, millisecond;
};

// The time as files have it: 100 ns since 1601, UTC (Windows' FILETIME). In
// the other modes it starts at 1 January 2000 and moves with the clock.
int64_t date_now();
Date date_of(int64_t stamp, bool local);
int64_t stamp_of(const Date &date);     // UTC

}

#endif
