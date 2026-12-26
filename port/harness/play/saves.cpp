// A saved game made and loaded at given ticks, for the replay harness
// (docs/REPLAY.md, "Orders"): the orders SAVE_ORDER and LOAD_ORDER.
//
// The save is made on the tick thread between two ticks, as the game makes
// its autosave (autosave_game, save_restart_game, both from the world tick). The load is
// the main thread's, as from the load dialog (files_dialog_procedure): it draws, makes a
// window of its own, and stops the tick thread and waits for it (run_tick_thread),
// then starts a new one. So the tick thread leaves it to a timer that the
// main thread's message pump runs. It holds the ticks first, as the dialog
// does (pause_game), and gives up its own: no tick runs between the order and
// the loaded game's first. A tick thread told to stop while it's in a tick
// wouldn't give back its semaphore (run_ticks), and the new one would wait
// for it for good.
#include <windows.h>
#include "saves.h"
#include "../../../src/globals.h"
#include "../../../src/index.h"

// Saved under a file name and a title, and loaded (a: 0, no copy kept as the
// last game loaded); 1 if it worked
extern "C" int __stdcall save_game_called(const char *file, const WCHAR *title, int a);
extern "C" int __stdcall load_game_called(const char *file, int a);
extern "C" int save_quick_game();                   // a quick save
extern "C" int __stdcall save_at_mission_end(int mission); // the save at a mission's end
extern "C" int __stdcall read_save_time(const char *file, SYSTEMTIME *saved);   // when it was
extern "C" int __stdcall set_game_paused(int paused);  // the ticks held, or let run (0)

// The save's file: written to the player's data directory, as every name the
// index (NameIndex::find_file) doesn't have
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
        result("quick save", save_quick_game());
    } else if (how == SAVE_MISSION) {
        result("mission's save", save_at_mission_end(1));
    } else {
        result("save", save_game_called(SAVE, L"replay", 0));
        SYSTEMTIME now;
        SYSTEMTIME saved;
        GetLocalTime(&now);
        result("time", read_save_time(SAVE, &saved) && saved.wYear == now.wYear
                           && saved.wDayOfWeek == now.wDayOfWeek);
    }
}

static void CALLBACK load_now(HWND window, UINT, UINT id, DWORD)
{
    KillTimer(window, id);
    // One this game didn't save (tools/replay.py crossed): the index hasn't it
    IndexRecord entry;
    entry.init();
    if (!g_index.find_file(SAVE, &entry)) {
        g_index.add_file(g_data_directory.buffer->text, SAVE);
        say("saves: another game's, put into the index\r\n");
    }
    entry.release();
    result("load", load_game_called(SAVE, 0));
    set_game_paused(0);
}

void load_game()
{
    set_game_paused(1);
    if (!SetTimer(g_hMainWindow, 1, 1, load_now)) {
        result("load", 0);
        set_game_paused(0);
    }
}
