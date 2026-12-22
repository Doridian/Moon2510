// The game's window and its timers: the window's procedure, where its
// movies' window is, and the intervals of the ticks and the frames in the
// clock's counts (src/setup.cpp has the intervals' first values).
#include <windows.h>
#include "globals.h"
#include "index.h"

// An interval in the clock's counts, by how many there are a second
extern "C" int FUN_006f3070();        // the clock's rate measured
#define MAKE_INTERVAL(interval, rate)                                           \
    {                                                                           \
        if (!DAT_00a66d74)                                                      \
            FUN_006f3070();                                                     \
        interval = (unsigned)DAT_00a66d74 * 1000 / (rate);                      \
    }

extern "C" HANDLE DAT_00759f24;         // set while the game goes on
extern "C" int DAT_00745420;            // 2: a game over the network
extern "C" DWORD DAT_00a3ea10;

// Whether the game stands still
extern "C" int FUN_0040b030()
{
    if (DAT_00745420 == 2)
        return DAT_00a3ea10 & 0x3000;
    return WaitForSingleObject(DAT_00759f24, 0) != WAIT_OBJECT_0;
}

extern "C" int DAT_00759f54;            // while 1 the mouse's messages are ignored
extern "C" void (__cdecl *DAT_00a66eac)();      // called as the window is made active,
extern "C" void (__cdecl *DAT_00a66eb0)();      // and as it no longer is

extern "C" void __stdcall FUN_0066ea40(int active);
extern "C" void __stdcall FUN_00681360(int sound, int done, int first);
extern "C" void __stdcall FUN_006816e0(int sound, int value, int done);

const WPARAM KEY_CONSOLE = 0xc0;       // the key left of 1: src/console.cpp's

// The messages that the sounds' threads send the window
const UINT WM_SOUND_1 = WM_USER + 1;
const UINT WM_SOUND_2 = WM_USER + 2;
const UINT WM_SOUND_3 = WM_USER + 3;

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM a, LPARAM b)
{
    switch (message) {
    case WM_ACTIVATE:
        if (LOWORD(a) == WA_INACTIVE && SetForegroundWindow(window))
            return 0;
        FUN_0066ea40(LOWORD(a) != WA_INACTIVE);
        switch ((int)a) {
        case WA_ACTIVE:
            if (DAT_00a66eac)
                DAT_00a66eac();
            break;
        case WA_CLICKACTIVE:
            if (DAT_00a66eac)
                DAT_00a66eac();
            break;
        case WA_INACTIVE:
            if (DAT_00a66eb0)
                DAT_00a66eb0();
            break;
        }
        return 0;
    case WM_CLOSE:
        return 0;
    case WM_KEYDOWN:
        if (a == KEY_CONSOLE)
            return 0;
        break;
    case WM_SYSCOMMAND:
        if (a == SC_SCREENSAVE)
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
        if (DAT_00759f54)
            return 0;
        break;
    case WM_POWERBROADCAST:
        if (a == PBT_APMQUERYSUSPEND)
            return BROADCAST_QUERY_DENY;
        break;
    case WM_DEVICECHANGE:
        DAT_00759f58.FUN_00488420(a, b);
        break;
    case WM_SOUND_1:
    case WM_SOUND_2:
        FUN_00681360(a, HIWORD(b) == 0, message == WM_SOUND_1);
        break;
    case WM_SOUND_3:
        FUN_006816e0(a, b, HIWORD(b) == 0);
        break;
    }
    return DefWindowProcA(window, message, a, b);
}

extern "C" int DAT_00740f18;            // frames a second
extern "C" int DAT_00740f1c;            // and the second rate
extern "C" int DAT_00740f20;            // ticks a second
extern "C" volatile __int64 DAT_00759ef0;        // their intervals
extern "C" volatile __int64 DAT_00759ee8;
extern "C" volatile __int64 DAT_00759f10;
extern "C" int DAT_00759f20;

extern "C" void __stdcall FUN_0069edd0(__int64 interval);

// The ticks a second set
extern "C" void __stdcall FUN_0040b260(int rate)
{
    DAT_00740f20 = rate;
    MAKE_INTERVAL(DAT_00759f10, rate)
    DAT_00759f20 = 1;
    FUN_0069edd0(DAT_00759f10);
}

extern "C" void __stdcall FUN_0040b2c0(int rate, int second)
{
    DAT_00740f18 = rate;
    DAT_00740f1c = second;
    MAKE_INTERVAL(DAT_00759ef0, rate)
    MAKE_INTERVAL(DAT_00759ee8, second)
}

// The second interval none, or as its rate has it
extern "C" void __stdcall FUN_0040b340(int none)
{
    if (none)
        DAT_00759ee8 = 0;
    else
        MAKE_INTERVAL(DAT_00759ee8, DAT_00740f1c)
}

// The tick's interval made longer by thousandths, kept within so many
// thousandths of what the rate has; the interval
extern "C" __int64 __stdcall FUN_0040b3a0(int change, int limit)
{
    if (!DAT_00a66d74)
        FUN_006f3070();
    unsigned __int64 most = (unsigned __int64)(unsigned)DAT_00a66d74 * 1000000
        / (unsigned)((1000 - limit) * DAT_00740f20);
    if (!DAT_00a66d74)
        FUN_006f3070();
    unsigned __int64 least = (unsigned __int64)(unsigned)DAT_00a66d74 * 1000000
        / (unsigned)((limit + 1000) * DAT_00740f20);
    unsigned __int64 interval = DAT_00759f10 + DAT_00759f10 * change / 1000;
    if (interval < least)
        DAT_00759f10 = least;
    else if (interval > most)
        DAT_00759f10 = most;
    else
        DAT_00759f10 = interval;
    return DAT_00759f10;
}

extern "C" int DAT_00759f4c;            // where the window is
extern "C" int DAT_00759f50;

extern "C" void __stdcall FUN_0040b4e0(int x, int y)
{
    DAT_00759f4c = x;
    DAT_00759f50 = y;
    MoveWindow(g_hMainWindow, x, y, 640, 480, FALSE);
}

extern "C" void FUN_0040b520()
{
    DAT_00759f54 = 1;
}

extern "C" void FUN_0040b530()
{
    DAT_00759f54 = 0;
}
