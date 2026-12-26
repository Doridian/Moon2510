#include "test.h"
#include "../clock.h"
#include "../threads.h"

using namespace platform;

namespace {

struct Shared {
    Semaphore one{1, 1};
    Signal go{false};
    int sum = 0;
};

unsigned add(void *argument)
{
    Shared &shared = *(Shared *)argument;
    shared.go.wait();
    for (int i = 0; i < 1000; i++) {
        shared.one.wait();
        shared.sum++;
        shared.one.release();
    }
    return 0;
}

unsigned sleep_long(void *argument)
{
    clock_sleep(1000000);
    ((Signal *)argument)->set();
    return 0;
}

}

void test_threads()
{
    Semaphore two(2, 2);
    CHECK(two.wait(0) && two.wait(0) && !two.wait(0));
    CHECK(two.release(2) && !two.release());

    Signal manual(true), itself(true, true);
    CHECK(manual.wait(0) && manual.wait(0));
    manual.reset();
    CHECK(!manual.wait(0));
    CHECK(itself.wait(0) && !itself.wait(0));

    // Only the one that's found is taken
    itself.set();
    Waitable *list[] = {&manual, &two, &itself};
    CHECK(wait_any(list, 3, 0) == 1);
    CHECK(wait_any(list, 3, 0) == 1);
    CHECK(wait_any(list, 3, 0) == 2);
    CHECK(wait_any(list, 3, 0) == -1);
    int64_t before = clock_now();
    CHECK(wait_any(list, 3, 15) == -1);
    CHECK(clock_now() - before >= 15 * (CLOCK_RATE / 1000));

    Shared shared;
    Thread threads[4];
    CHECK(!threads[0].wait(0) && !threads[0].id());
    for (Thread &thread : threads)
        CHECK(thread.start(add, &shared));
    CHECK(!threads[0].start(add, &shared));
    CHECK(!threads[0].wait(5));
    shared.go.set();
    for (Thread &thread : threads)
        CHECK(thread.wait() && thread.wait(0));
    CHECK(shared.sum == 4000);
    CHECK(threads[0].id() && threads[0].id() != threads[1].id());
    CHECK(current_thread() == current_thread() && current_thread() != threads[0].id());

    // A wait goes on until the clock is stepped to its end
    clock_mode(ClockMode::Stepped);
    static Signal woken(false);
    Thread sleeper;
    CHECK(sleeper.start(sleep_long, &woken));
    for (int i = 0; i < 2000 && !woken.wait(0); i++)
        clock_step(CLOCK_RATE);
    // (steps before the sleep began don't count for it; it may have begun after 2000 seconds,
    // and the clock begins at 0 again: so by more than the 3000 it can last to)
    for (int i = 0; i < 100 && !woken.wait(0); i++) {
        clock_mode(ClockMode::Real);
        clock_sleep(1);
        clock_mode(ClockMode::Stepped);
        clock_step(4000 * CLOCK_RATE);
    }
    CHECK(sleeper.wait());
    CHECK(woken.wait(0));
}
