// Threads and what they wait for (docs/PLATFORM.md, "The threads"). All of
// it can be waited for together, with a limit by the platform's clock.
#ifndef MOON_PLATFORM_THREADS_H
#define MOON_PLATFORM_THREADS_H

#include <stdint.h>

namespace platform {

constexpr uint32_t FOREVER = 0xffffffff;

// Something to wait for
class Waitable {
public:
    bool wait(uint32_t milliseconds = FOREVER);     // false: not in that time

    Waitable(const Waitable &) = delete;
    Waitable &operator=(const Waitable &) = delete;

protected:
    Waitable() = default;
    ~Waitable() = default;

private:
    friend int wait_any(Waitable *const *list, int count, uint32_t milliseconds);
    virtual bool take() = 0;            // it's there, and now taken. The lock is held
};

// The first of them that's there: its index, or -1 if none was in that time
int wait_any(Waitable *const *list, int count, uint32_t milliseconds = FOREVER);

// So many may hold it at once
class Semaphore final : public Waitable {
public:
    explicit Semaphore(int count, int most = 0x7fffffff) : count(count), most(most) {}
    bool release(int by = 1);           // false: more than there may be, and nothing done

private:
    bool take() override;
    int count;
    int most;
};

// Set or not. One that resets itself lets one waiter through each time
class Signal final : public Waitable {
public:
    explicit Signal(bool set, bool resets_itself = false) : on(set), resets_itself(resets_itself) {}
    void set();
    void reset();

private:
    bool take() override;
    bool on;
    bool resets_itself;
};

// A thread. Waiting for it is waiting for its end
class Thread final : public Waitable {
public:
    typedef unsigned (*Function)(void *argument);

    Thread() = default;
    ~Thread();                          // left to itself if it still runs
    bool start(Function function, void *argument);  // false: it was already
    unsigned id() const;                // never 0 once it's started

private:
    struct Running;
    bool take() override;
    Running *running = nullptr;
};

unsigned current_thread();              // its id

}

#endif
