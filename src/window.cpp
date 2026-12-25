// The game's window and its timers: the window's procedure, where its
// movies' window is, and the intervals of the ticks and the frames in the
// clock's counts (src/setup.cpp has the intervals' first values).
#include <windows.h>
#include "globals.h"
#include "index.h"
#include "turnflags.h"

// An interval in the clock's counts, by how many there are a second
extern "C" int measure_clock_rate();  // the clock's rate measured
#define MAKE_INTERVAL(interval, rate)                                           \
    {                                                                           \
        if (!g_clock_rate)                                                      \
            measure_clock_rate();                                               \
        interval = (unsigned)g_clock_rate * 1000 / (rate);                      \
    }

extern "C" HANDLE g_not_paused_event;   // set while the game goes on
extern "C" int g_game_state;            // 2: a game over the network
extern "C" DWORD g_turn_flags;

// Whether the game stands still
extern "C" int is_paused()
{
    if (g_game_state == 2)
        return g_turn_flags & (TURNS_PAUSE_ASKED | TURNS_PAUSED);
    return WaitForSingleObject(g_not_paused_event, 0) != WAIT_OBJECT_0;
}

extern "C" int g_mouse_is_ignored;      // while 1 the mouse's messages are ignored
extern "C" void (__cdecl *g_window_activated)();  // called as the window is made active,
extern "C" void (__cdecl *g_window_deactivated)();  // and as it no longer is

extern "C" void __stdcall take_input(int active);
extern "C" void __stdcall host_address_found(int request, int done, int first);
extern "C" void __stdcall socket_is_ready(int socket, int event, int done);


// What Winsock tells the window (docs/PLATFORM.md): a host's address found,
// for one of two askers, and what a socket is ready for
const UINT WM_HOST_FIRST = WM_USER + 1;
const UINT WM_HOST_SECOND = WM_USER + 2;
const UINT WM_SOCKET = WM_USER + 3;

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_ACTIVATE:
        if (LOWORD(wparam) == WA_INACTIVE && SetForegroundWindow(window))
            return 0;
        take_input(LOWORD(wparam) != WA_INACTIVE);
        switch ((int)wparam) {
        case WA_ACTIVE:
            if (g_window_activated)
                g_window_activated();
            break;
        case WA_CLICKACTIVE:
            if (g_window_activated)
                g_window_activated();
            break;
        case WA_INACTIVE:
            if (g_window_deactivated)
                g_window_deactivated();
            break;
        }
        return 0;
    case WM_CLOSE:
        return 0;
    case WM_SYSCOMMAND:
        if (wparam == SC_SCREENSAVE)
            return 1;
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
        if (g_mouse_is_ignored)
            return 0;
        break;
    case WM_POWERBROADCAST:
        if (wparam == PBT_APMQUERYSUSPEND)
            return BROADCAST_QUERY_DENY;
        break;
    case WM_DEVICECHANGE:
        g_index.device_changed(wparam, lparam);
        break;
    case WM_HOST_FIRST:
    case WM_HOST_SECOND:
        host_address_found(wparam, HIWORD(lparam) == 0, message == WM_HOST_FIRST);
        break;
    case WM_SOCKET:
        socket_is_ready(wparam, lparam, HIWORD(lparam) == 0);
        break;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

extern "C" int g_greatest_frame_rate;   // frames a second
extern "C" int g_least_frame_rate;      // and the second rate
extern "C" int g_ticks_a_second;        // ticks a second
extern "C" volatile __int64 g_shortest_frame_interval;  // their intervals
extern "C" volatile __int64 g_longest_frame_interval;
extern "C" volatile __int64 g_tick_length;
extern "C" int g_ticks_start_now;

extern "C" void __stdcall set_turn_length(__int64 interval);

// The ticks a second set
extern "C" void __stdcall set_tick_rate(int rate)
{
    g_ticks_a_second = rate;
    MAKE_INTERVAL(g_tick_length, rate)
    g_ticks_start_now = 1;
    set_turn_length(g_tick_length);
}

extern "C" void __stdcall set_frame_rates(int rate, int second)
{
    g_greatest_frame_rate = rate;
    g_least_frame_rate = second;
    MAKE_INTERVAL(g_shortest_frame_interval, rate)
    MAKE_INTERVAL(g_longest_frame_interval, second)
}

// The second interval none, or as its rate has it
extern "C" void __stdcall set_frame_limit_off(int none)
{
    if (none)
        g_longest_frame_interval = 0;
    else
        MAKE_INTERVAL(g_longest_frame_interval, g_least_frame_rate)
}

// The tick's interval made longer by thousandths, kept within so many
// thousandths of what the rate has; the interval
extern "C" __int64 __stdcall adjust_tick_length(int change, int limit)
{
    if (!g_clock_rate)
        measure_clock_rate();
    unsigned __int64 most = (unsigned __int64)(unsigned)g_clock_rate * 1000000
        / (unsigned)((1000 - limit) * g_ticks_a_second);
    if (!g_clock_rate)
        measure_clock_rate();
    unsigned __int64 least = (unsigned __int64)(unsigned)g_clock_rate * 1000000
        / (unsigned)((limit + 1000) * g_ticks_a_second);
    unsigned __int64 interval = g_tick_length + g_tick_length * change / 1000;
    if (interval < least)
        g_tick_length = least;
    else if (interval > most)
        g_tick_length = most;
    else
        g_tick_length = interval;
    return g_tick_length;
}

extern "C" int g_window_x;              // where the window is
extern "C" int g_window_y;

extern "C" void __stdcall move_window_called(int x, int y)
{
    g_window_x = x;
    g_window_y = y;
    MoveWindow(g_hMainWindow, x, y, 640, 480, FALSE);
}

extern "C" void ignore_mouse()
{
    g_mouse_is_ignored = 1;
}

extern "C" void heed_mouse()
{
    g_mouse_is_ignored = 0;
}
