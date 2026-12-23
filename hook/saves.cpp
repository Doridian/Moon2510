// A saved game made and loaded at given ticks, for the replay harness
// (docs/HOOK.md, "Orders"): the orders SAVE_ORDER and LOAD_ORDER.
//
// The save is made on the tick thread between two ticks, as the game makes
// its autosave (0x464b20, 0x465870, both from the world tick). The load is
// the main thread's, as from the load dialog (0x5221d0): it draws, makes a
// window of its own, and stops the tick thread and waits for it (0x40af20),
// then starts a new one. So the tick thread leaves it to a timer that the
// main thread's message pump runs. It holds the ticks first, as the dialog
// does (0x652db0), and gives up its own: no tick runs between the order and
// the loaded game's first. A tick thread told to stop while it's in a tick
// wouldn't give back its semaphore (0x40ab40), and the new one would wait
// for it for good.
#include <windows.h>
#include "saves.h"
#include "../src/globals.h"
#include "../src/index.h"

// Saved under a file name and a title, and loaded (a: 0, no copy kept as the
// last game loaded); 1 if it worked
extern "C" int __stdcall FUN_004655d0(const char *file, const WCHAR *title, int a);
extern "C" int __stdcall FUN_00464da0(const char *file, int a);
extern "C" int FUN_004679e0();                      // a quick save
extern "C" int __stdcall FUN_00465980(int mission); // the save at a mission's end
extern "C" int __stdcall FUN_00466d30(const char *file, SYSTEMTIME *saved);     // when it was
extern "C" int __stdcall FUN_0040afc0(int paused);  // the ticks held, or let run (0)

// The save's file: written to the player's data directory, as every name the
// index (0x6f7530) doesn't have
static const char SAVE[] = "replay.sav";

static void result(const char *what, int worked)
{
    char line[64];
    wsprintfA(line, "saves: %s %s\r\n", what, worked ? "worked" : "FAILED");
    say(line);
}

void save_game(int how)
{
    if (how == SAVE_QUICK) {
        result("quick save", FUN_004679e0());
    } else if (how == SAVE_MISSION) {
        result("mission's save", FUN_00465980(1));
    } else {
        result("save", FUN_004655d0(SAVE, L"replay", 0));
        SYSTEMTIME now;
        SYSTEMTIME saved;
        GetLocalTime(&now);
        result("time", FUN_00466d30(SAVE, &saved) && saved.wYear == now.wYear
                           && saved.wDayOfWeek == now.wDayOfWeek);
    }
}

static void CALLBACK load_now(HWND window, UINT, UINT id, DWORD)
{
    KillTimer(window, id);
    // One this game didn't save (tools/replay.py crossed): the index hasn't it
    Type_006f67d0 entry;
    entry.init();
    if (!DAT_00759f58.FUN_006f7530(SAVE, &entry)) {
        DAT_00759f58.FUN_006f8570(DAT_00759fb8.field_0->field_c, SAVE);
        say("saves: another game's, put into the index\r\n");
    }
    entry.release();
    result("load", FUN_00464da0(SAVE, 0));
    FUN_0040afc0(0);
}

void load_game()
{
    FUN_0040afc0(1);
    if (!SetTimer(g_hMainWindow, 1, 1, load_now)) {
        result("load", 0);
        FUN_0040afc0(0);
    }
}
