// What the clock and the threads share: the platform layer's own, not for
// the game.
#ifndef MOON_PLATFORM_WAITING_H
#define MOON_PLATFORM_WAITING_H

#include <condition_variable>
#include <mutex>
#include "clock.h"

namespace platform {

// One lock and one condition for all that's waited for. There are few
// threads and few waits, and any of a set can be the one that ends a wait.
struct Waiting {
    std::mutex lock;
    std::condition_variable changed;
    ClockMode mode = ClockMode::Real;
    int64_t stepped = 0;                // the clock when it isn't Real
};
Waiting &waiting();

int64_t clock_locked(const Waiting &all);       // the clock, the lock held
int clock_times();                              // how many times as fast as the machine's it runs

// Waits until ready() is true, or the clock reaches the end (-1: no end).
// The lock is held at the call and after; whether it was ready
template <class Ready>
bool wait_until(Waiting &all, std::unique_lock<std::mutex> &held, int64_t end, Ready ready)
{
    for (;;) {
        if (ready())
            return true;
        int64_t left = end < 0 ? 1 : end - clock_locked(all);
        if (left <= 0)
            return false;
        if (end < 0 || all.mode == ClockMode::Stepped) {
            all.changed.wait(held);
        } else if (all.mode == ClockMode::Jumping) {
            all.stepped = end;
            all.changed.notify_all();
        } else {
            all.changed.wait_for(held, std::chrono::nanoseconds(left * (1000000000 / CLOCK_RATE) / clock_times()));
        }
    }
}

}

#endif
