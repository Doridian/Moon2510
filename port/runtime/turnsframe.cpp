// What the thread that receives messages leaves to the frame (turnsframe.h).
#include <atomic>
#include <windows.h>
#include "turnsframe.h"
#include "../../src/game.h"
#include "../../src/string.h"
#include "../../src/turnflags.h"

extern "C" int g_turn_flags;
extern "C" HANDLE g_turn_thread;         // the thread,
extern "C" DWORD g_turn_thread_id;          // and its id
extern "C" HANDLE g_turns_mutex;
extern "C" GameInterface *g_interface;
extern "C" WideText g_turn_end_text;
extern "C" void show_waiting_for();
extern "C" int __stdcall end_game_with_text(const WCHAR *text);

// (the turns' test plays several machines in one program: tools/turns_check.py)
#ifndef KEPT
#define KEPT
#endif

namespace {

enum { MACHINES = 16, FIRST_GONE = 0x10000 };   // a bit for each that's gone, from this one on
KEPT std::atomic<unsigned> g_left;

bool leave(unsigned bit)
{
    if (!g_turn_thread || GetCurrentThreadId() != g_turn_thread_id)
        return false;
    g_left |= bit;
    return true;
}

}

bool moon_leave_to_frame(int what) { return leave((unsigned)what); }
bool moon_leave_gone_to_frame(BYTE machine) { return leave(machine < MACHINES ? FIRST_GONE << machine : 0); }

void moon_turns_frame()
{
    unsigned left = g_left.exchange(0);
    if (!left || !(g_turn_flags & TURNS_RUNNING))
        return;
    if (g_interface) {
        for (int i = 0; i < MACHINES; i++)
            if (left & FIRST_GONE << i)
                g_interface->send_machine_gone((BYTE)i);
        if (left & SHOWS_PAUSE)
            g_interface->show_pause_if_paused(1);
        if (left & SHOWS_GOES_ON && !(g_turn_flags & (TURNS_PAUSED | TURNS_PAUSE_ASKED)))
            g_interface->resume_or_refresh(1);
    }
    // The queue's own, which that thread changes. (Not held for the order above, which takes it)
    if (!(left & (SHOWS_WAITED_FOR | SHOWS_TEXT)) || !g_turn_thread
        || WaitForSingleObject(g_turns_mutex, INFINITE) != WAIT_OBJECT_0)
        return;
    if (left & SHOWS_WAITED_FOR)
        show_waiting_for();             // (as it is by now)
    if (left & SHOWS_TEXT)
        end_game_with_text(g_turn_end_text.buffer->text);
    ReleaseSemaphore(g_turns_mutex, 1, 0);
}
