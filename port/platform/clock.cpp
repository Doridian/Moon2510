#include "clock.h"
#include "waiting.h"
#include <chrono>
#include <thread>

namespace platform {

static const int64_t SECONDS_TO_1970 = 11644473600;     // from 1601
static const int64_t STEPPED_START = (SECONDS_TO_1970 + 946684800) * CLOCK_RATE;    // 2000

Waiting &waiting()
{
    static Waiting &all = *new Waiting;     // never let go: threads may outlive main
    return all;
}

static int g_times = 1;                 // clock_speed's

void clock_speed(int times)
{
    if (times > 0)
        g_times = times;
}

int clock_times() { return g_times; }

static int64_t real_now()
{
    using namespace std::chrono;
    static const steady_clock::time_point start = steady_clock::now();
    return duration_cast<nanoseconds>(steady_clock::now() - start).count() / (1000000000 / CLOCK_RATE) * g_times;
}

int64_t clock_locked(const Waiting &all)
{
    return all.mode == ClockMode::Real ? real_now() : all.stepped;
}

void clock_mode(ClockMode mode)
{
    Waiting &all = waiting();
    std::lock_guard<std::mutex> held(all.lock);
    if (all.mode == ClockMode::Real && mode != ClockMode::Real)
        all.stepped = 0;
    all.mode = mode;
    all.changed.notify_all();
}

int64_t clock_now()
{
    Waiting &all = waiting();
    std::lock_guard<std::mutex> held(all.lock);
    return clock_locked(all);
}

uint32_t clock_milliseconds()
{
    return (uint32_t)(clock_now() / (CLOCK_RATE / 1000));
}

void clock_step(int64_t counts)
{
    Waiting &all = waiting();
    std::lock_guard<std::mutex> held(all.lock);
    if (all.mode == ClockMode::Real || counts <= 0)
        return;
    all.stepped += counts;
    all.changed.notify_all();
}

void clock_sleep(uint32_t milliseconds)
{
    if (!milliseconds) {
        std::this_thread::yield();
        return;
    }
    Waiting &all = waiting();
    std::unique_lock<std::mutex> held(all.lock);
    int64_t end = clock_locked(all) + milliseconds * (CLOCK_RATE / 1000);
    wait_until(all, held, end, [] { return false; });
}

void clock_sleep_until(int64_t end)
{
    Waiting &all = waiting();
    std::unique_lock<std::mutex> held(all.lock);
    wait_until(all, held, end, [] { return false; });
}

int64_t date_now()
{
    Waiting &all = waiting();
    {
        std::lock_guard<std::mutex> held(all.lock);
        if (all.mode != ClockMode::Real)
            return STEPPED_START + all.stepped;
    }
    using namespace std::chrono;
    int64_t since = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
    return SECONDS_TO_1970 * CLOCK_RATE + since / 100;
}

// Days since 1 March of year 0 and back, by eras of 400 years
static int64_t days_of(int64_t year, int month, int day)
{
    year -= month <= 2;
    int64_t era = (year >= 0 ? year : year - 399) / 400;
    int64_t in_era = year - era * 400;
    int64_t in_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    return era * 146097 + in_era * 365 + in_era / 4 - in_era / 100 + in_year;
}

int64_t stamp_of(const Date &date)
{
    int64_t days = days_of(date.year, date.month, date.day) - days_of(1601, 1, 1);
    int64_t seconds = ((days * 24 + date.hour) * 60 + date.minute) * 60 + date.second;
    return seconds * CLOCK_RATE + date.millisecond * (CLOCK_RATE / 1000);
}

Date date_of(int64_t stamp, bool local)
{
    int64_t seconds = stamp / CLOCK_RATE - SECONDS_TO_1970;
    Date date;
    date.millisecond = (int)(stamp % CLOCK_RATE / (CLOCK_RATE / 1000));
    time_t time = (time_t)seconds;
    struct tm parts;
#ifdef _WIN32
    local ? localtime_s(&parts, &time) : gmtime_s(&parts, &time);
#else
    local ? localtime_r(&time, &parts) : gmtime_r(&time, &parts);
#endif
    date.year = parts.tm_year + 1900;
    date.month = parts.tm_mon + 1;
    date.day = parts.tm_mday;
    date.weekday = parts.tm_wday;
    date.hour = parts.tm_hour;
    date.minute = parts.tm_min;
    date.second = parts.tm_sec;
    return date;
}

}
