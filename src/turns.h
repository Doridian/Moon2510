// A network game's turns: the orders each machine gives go in a queue, and
// the machine that decides hands them out in turns of so many ticks, so that
// all carry out the same ones at the same tick. DirectPlay, below them,
// isn't decompiled (docs/ROADMAP.md, "Multiplayer").
#ifndef E2150_TURNS_H
#define E2150_TURNS_H

#include <windows.h>
#include "mission.h"
#include "turnorders.h"

#include "turnflags.h"

// A machine in the game (0x28 bytes)
struct Type_0068fbf0 {
    void construct();               // the constructor: a name, empty
    void deleting_destructor(unsigned flags);  // the deleting destructor

    DWORD field_0;                  // DirectPlay's number for it
    ByteText field_4;               // its name
    int field_8;                    // whether it's to be asked for its data
    int field_c;
    unsigned __int64 field_10;      // when it came, or last told something
    BYTE machine_number;            // and the game's number for it
    int field_1c[3];                // with 0x18's, 0x28 bytes
};

// MFC's CArray of them
struct Class_0068fbf0 {
    typedef Type_0068fbf0 Element;

    Class_0068fbf0 *deleting_destructor(unsigned flags);  // the deleting destructor

    const Vftable *field_0;         // the vtable
    Type_0068fbf0 *elements;        // the elements
    int count;                      // how many
    int room;                       // room for how many
    int grow_by;                    // the step it grows by
};

#endif
