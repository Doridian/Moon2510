#include "threads.h"
#include "system.h"
#include "waiting.h"
#include <atomic>
#include <thread>
#include <system_error>

namespace platform {

int wait_any(Waitable *const *list, int count, uint32_t milliseconds)
{
    Waiting &all = waiting();
    std::unique_lock<std::mutex> held(all.lock);
    int found = -1;
    int64_t end = milliseconds == FOREVER ? -1
                                          : clock_locked(all) + milliseconds * (CLOCK_RATE / 1000);
    wait_until(all, held, end, [&] {
        for (int i = 0; i < count && found < 0; i++)
            if (list[i]->take())
                found = i;
        return found >= 0;
    });
    return found;
}

bool Waitable::wait(uint32_t milliseconds)
{
    Waitable *self = this;
    return wait_any(&self, 1, milliseconds) == 0;
}

bool Semaphore::release(int by)
{
    Waiting &all = waiting();
    std::lock_guard<std::mutex> held(all.lock);
    if (by <= 0 || count > most - by)
        return false;
    count += by;
    all.changed.notify_all();
    return true;
}

bool Semaphore::take()
{
    if (count <= 0)
        return false;
    count--;
    return true;
}

void Signal::set()
{
    Waiting &all = waiting();
    std::lock_guard<std::mutex> held(all.lock);
    on = true;
    all.changed.notify_all();
}

void Signal::reset()
{
    std::lock_guard<std::mutex> held(waiting().lock);
    on = false;
}

bool Signal::take()
{
    if (!on)
        return false;
    if (resets_itself)
        on = false;
    return true;
}

// Shared by the thread and what waits for it; the last one deletes it
struct Thread::Running {
    Function function;
    void *argument;
    unsigned id;
    bool ended;
    bool left;                          // nothing waits for it any more
};

static std::atomic<unsigned> last_id{0};
static thread_local unsigned own_id = 0;

unsigned current_thread()
{
    if (!own_id)
        own_id = ++last_id;
    return own_id;
}

bool Thread::start(Function function, void *argument)
{
    if (running)
        return false;
    Running *made = new Running{function, argument, ++last_id, false, false};
    // (built without exceptions, the library ends the program if there can't
    // be another thread)
    std::thread([made] {
        own_id = made->id;
        os::run_watched([made] { made->function(made->argument); });
        Waiting &all = waiting();
        std::unique_lock<std::mutex> held(all.lock);
        made->ended = true;
        bool left = made->left;
        all.changed.notify_all();
        held.unlock();
        if (left)
            delete made;
    }).detach();
    running = made;
    return true;
}

Thread::~Thread()
{
    if (!running)
        return;
    std::unique_lock<std::mutex> held(waiting().lock);
    bool ended = running->ended;
    running->left = true;
    held.unlock();
    if (ended)
        delete running;
}

unsigned Thread::id() const { return running ? running->id : 0; }

bool Thread::take() { return running && running->ended; }

}
