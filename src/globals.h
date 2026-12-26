// The original's globals that our code uses, each declared once. They're
// the executable's own: tools/port_link.py makes each by its address, from
// config/symbols.tsv (or the address in a FUN_/DAT_ name).
#ifndef E2150_GLOBALS_H
#define E2150_GLOBALS_H

#include <windows.h>

extern "C" HWND g_hMainWindow;

// The clock's rate in kHz (src/clock.cpp)
extern "C" int g_clock_rate;

// The registry's roots the game's key is opened under: all access, and
// reading (the settings' code sets them; a key src/index.cpp opens that is one of
// them clears it)
extern "C" HKEY g_registry_root;
extern "C" HKEY g_registry_read_root;

#endif
