#include "test.h"
#include "../clock.h"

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
    for (int day = 0; day < 200000; day += 13) {
        int64_t stamp = day * 86400 * CLOCK_RATE;
        CHECK(stamp_of(date_of(stamp, false)) == stamp);
    }
}
