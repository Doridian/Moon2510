// Functions beside WinMain: the main window and the message pump.
#include <windows.h>
#include "globals.h"

// __stdcall: the original returns with ret 4
extern "C" void __stdcall FUN_0040a950(int show)
{
    ShowWindow(g_hMainWindow, show);
    UpdateWindow(g_hMainWindow);
    SetForegroundWindow(g_hMainWindow);
}

// Dispatches every message waiting, and returns.
extern "C" void FUN_0040b060()
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}
