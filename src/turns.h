// A network game's turns: the orders each machine gives go in a queue, and
// the machine that decides hands them out in turns of so many ticks, so that
// all carry out the same ones at the same tick (docs/NETPLAY.md, "Turns").
// src/turns.cpp is what the game asks of them, src/turnqueue.cpp the queue and
// both sides of the deciding, src/turnthread.cpp the thread that sends and
// receives, src/transfers.cpp the files sent between them. DirectPlay, below
// all that, isn't decompiled.
#ifndef E2150_TURNS_H
#define E2150_TURNS_H

#include <windows.h>
#include "mission.h"
#include "turnorders.h"

#include "turnflags.h"

// A machine in the game (0x28 bytes). The setup's SessionPlayer is the same
// (src/gamesetup.h)
struct SessionMachine {
    void construct();               // the constructor: a name, empty
    void deleting_destructor(unsigned flags);  // the deleting destructor

    DWORD number;                   // DirectPlay's number for it
    ByteText name;                  // its player's name
    int data_changed;               // DirectPlay has said that its data was set
    int field_c;
    unsigned __int64 last_heard;    // when it came, or its data was last set
    BYTE machine_number;            // the game's number for it: a bit of TurnOrders::reached
    int field_1c[3];                // not used here
};

// MFC's CArray of them
struct SessionMachineArray {
    typedef SessionMachine Element;

    SessionMachineArray *deleting_destructor(unsigned flags);  // the deleting destructor

    const Vftable *field_0;         // the vtable
    SessionMachine *elements;
    int count;
    int room;                       // room for how many
    int grow_by;                    // the step it grows by
};

// What the rest of the game calls: see there. src/turns.cpp:
extern "C" int __stdcall queue_order(BYTE *message, int size);      // an order queued
extern "C" int __stdcall pause_network_game(int pause);
extern "C" int __stdcall show_text_at_turn_end(const WCHAR *text);  // shown at the turn's end
extern "C" int __stdcall tick_turns(int);                           // a tick of the turns
extern "C" int __stdcall take_other_lines(WideTextArray *out);      // what the others have said
extern "C" void __stdcall set_ticks_a_turn(int ticks);
extern "C" int __stdcall set_turn_length(__int64 interval);         // from a tick's, by the clock
extern "C" int __stdcall send_game_line(int result);                // the result, for the lobby
// and src/turnthread.cpp:
extern "C" int __stdcall send_line_to_players(const WCHAR *line, const WCHAR *shown, WORD players);
extern "C" WideText *__stdcall format_said_line(WideText *out, const WCHAR *text, int own);

#endif
