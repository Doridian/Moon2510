#include <atomic>                       // (before windows.h, whose max is a macro)
#include <chrono>
#include <windows.h>
#include "pacelog.h"
#include "../platform/error.h"
#include "../../src/turnflags.h"
#include "../../src/turnlink.h"
#include "../../src/turnparts.h"
#include "../../src/turns.h"

extern "C" int g_turn_flags;
extern "C" SessionMachineArray g_session_players;

static const int SLOW_FRAME = 150;      // milliseconds: three times what one takes
static const int LONG_WAIT = 500;
static const int LINES_MOST = 40;       // of one game: the sums go on

static std::atomic<int> g_turns_done;

struct Slowness {
    int times, longest;

    // Whether it's among those that get a line
    bool add(int took)
    {
        longest = took > longest ? took : longest;
        return ++times <= LINES_MOST;
    }
};

static struct Course {
    long long began, last_frame, last_turn;     // by the clock; began 0: there's no game
    int frames, turns;
    Slowness slow, waits;
} g_course;

static long long milliseconds()
{
    using namespace std::chrono;
    return duration_cast<std::chrono::milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void moon_pace_turn() { g_turns_done++; }

static void begin(long long now)
{
    g_course = Course();
    g_course.began = g_course.last_frame = g_course.last_turn = now;
    g_course.turns = g_turns_done;
    platform::log_line("a network game begins: %d players, this machine %s", g_session_players.count,
                       g_turn_flags & TURNS_FOLLOWS ? "is a guest" : "is the host");
}

static void end(long long now)
{
    const Course &course = g_course;
    int seconds = (int)((now - course.began) / 1000);
    platform::log_line("the network game has ended after %d:%02d: %d frames, %d of them slow (the longest took %d ms); "
                       "the turns stood still %d times (the longest for %d ms)", seconds / 60, seconds % 60,
                       course.frames, course.slow.times, course.slow.longest, course.waits.times, course.waits.longest);
    g_course.began = 0;
}

void moon_pace_frame()
{
    long long now = milliseconds();
    bool runs = g_turn_flags & TURNS_NETWORK && g_turn_flags & TURNS_RUNNING;
    if (runs != (g_course.began != 0)) {
        if (runs)
            begin(now);
        else
            end(now);
        return;
    }
    if (!runs)
        return;
    int seconds = (int)((now - g_course.began) / 1000);
    int took = (int)(now - g_course.last_frame);
    g_course.last_frame = now;
    g_course.frames++;
    if (took >= SLOW_FRAME && g_course.slow.add(took))
        platform::log_line("%d:%02d: a frame took %d ms", seconds / 60, seconds % 60, took);
    int turns = g_turns_done;
    if (turns != g_course.turns) {
        // (a slow frame holds the turns up too: that's no wait)
        int stood = (int)(now - g_course.last_turn) - (took >= SLOW_FRAME ? took : 0);
        if (stood >= LONG_WAIT && g_course.waits.add(stood))
            platform::log_line("%d:%02d: the turns stood still for %d ms", seconds / 60, seconds % 60, stood);
    }
    if (turns != g_course.turns || g_turn_flags & TURNS_PAUSED) {
        g_course.turns = turns;
        g_course.last_turn = now;
    }
}
