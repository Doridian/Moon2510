// The original's globals that our code uses, each declared once. They're
// the executable's own: tools/hook.py binds each name to its address from
// config/symbols.tsv (or the address in a FUN_/DAT_ name).
#ifndef E2150_GLOBALS_H
#define E2150_GLOBALS_H

#include <windows.h>

extern "C" HWND g_hMainWindow;

// The clock's rate in kHz (src/clock.cpp)
extern "C" int DAT_00a66d74;

#endif
