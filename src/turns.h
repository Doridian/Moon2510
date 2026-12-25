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
struct Type_0068fbf0 {
    void construct();               // the constructor: a name, empty
    void deleting_destructor(unsigned flags);  // the deleting destructor

    DWORD field_0;                  // DirectPlay's number for it
    ByteText field_4;               // its player's name
    int field_8;                    // DirectPlay has said that its data was set
    int field_c;
    unsigned __int64 field_10;      // when it came, or its data was last set
    BYTE machine_number;            // the game's number for it: a bit of TurnOrders::reached
    int field_1c[3];                // not used here
};

// MFC's CArray of them
struct Class_0068fbf0 {
    typedef Type_0068fbf0 Element;

    Class_0068fbf0 *deleting_destructor(unsigned flags);  // the deleting destructor

    const Vftable *field_0;         // the vtable
    Type_0068fbf0 *elements;
    int count;
    int room;                       // room for how many
    int grow_by;                    // the step it grows by
};

#endif
