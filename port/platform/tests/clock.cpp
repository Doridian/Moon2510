#include "test.h"
#include "../clock.h"
#include <chrono>

using namespace platform;

void test_clock()
{
    int64_t before = clock_now();
    clock_sleep(20);
    int64_t slept = clock_now() - before;
    CHECK(slept >= 20 * (CLOCK_RATE / 1000));

    clock_mode(ClockMode::Jumping);
    CHECK(clock_now() == 0);
    int64_t date = date_now();
    clock_sleep(3600 * 1000);
    CHECK(clock_now() == 3600 * CLOCK_RATE);
    CHECK(clock_milliseconds() == 3600 * 1000);
    CHECK(date_now() - date == 3600 * CLOCK_RATE);

    clock_mode(ClockMode::Stepped);
    clock_step(CLOCK_RATE);
    CHECK(clock_now() == 3601 * CLOCK_RATE);
    clock_step(-1);
    CHECK(clock_now() == 3601 * CLOCK_RATE);

    // Windows' documented difference between 1601 and 1970
    CHECK(stamp_of({1970, 1, 1, 0, 0, 0, 0, 0}) == 116444736000000000);
    CHECK(date == stamp_of({2000, 1, 1, 0, 0, 0, 0, 0}));
    Date leap = date_of(stamp_of({2024, 2, 29, 0, 23, 59, 58, 7}), false);
    CHECK(leap.year == 2024 && leap.month == 2 && leap.day == 29 && leap.weekday == 4);
    CHECK(leap.hour == 23 && leap.minute == 59 && leap.second == 58 && leap.millisecond == 7);
    // (from 1970 on: Windows' C library knows no day before, and nobody asks for one)
    const int64_t first = stamp_of({1970, 1, 1, 0, 0, 0, 0, 0});
    for (int64_t day = 0; day < 80000; day += 13) {
        int64_t stamp = first + day * 86400 * CLOCK_RATE;
        CHECK(stamp_of(date_of(stamp, false)) == stamp);
    }

    // Faster than the machine's, and what's slept with it
    clock_mode(ClockMode::Real);
    clock_speed(20);
    auto start = std::chrono::steady_clock::now();
    before = clock_now();
    clock_sleep(4000);
    CHECK(clock_now() - before >= 4 * CLOCK_RATE);
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::milliseconds(3000));
    clock_speed(1);
}
