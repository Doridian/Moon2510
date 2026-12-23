// A network game's turns: the orders each machine gives go in a queue, and
// the machine that decides hands them out in turns of so many ticks, so that
// all carry out the same ones at the same tick. DirectPlay, below them,
// isn't decompiled (docs/ROADMAP.md, "Multiplayer").
#ifndef E2150_TURNS_H
#define E2150_TURNS_H

#include <windows.h>
#include "mission.h"

// The bits of the game running (DAT_00a3ea10)
enum {
    TURNS_FOLLOWS = 1,              // another machine decides
    TURNS_NETWORK = 4,              // it's one of several machines
    TURNS_RUNNING = 8,              // its turns go on
    TURNS_WAITING = 0x200,          // for others
    TURNS_WAITED_FOR = 0x400,       // others wait
    TURNS_PAUSE_ASKED = 0x1000,
    TURNS_PAUSED = 0x2000,
    TURNS_STOPPED = 0x4000,         // nothing sent
    TURNS_LOBBY = 0x100000,         // started from the online lobby
    TURNS_GO_ON = 0x1000000,        // the pause ends once the others are there
    TURNS_TEXT = 0x20000000,        // DAT_00a3e8c0 is to be shown at the turn's end
};

// A machine in the game (0x28 bytes)
struct Type_0068fbf0 {
    DWORD field_0;                  // DirectPlay's number for it
    int field_4[5];
    BYTE field_18;                  // and the game's
    int field_1c[3];
};

// The orders of a machine, or of all in a turn (0x14 bytes)
struct Type_0064d910 {
    int field_0;                    // the turn, or -1 less it; of an order not yet in one, its
                                    // number, INT_MIN where another decides
    int field_4;
    BYTE field_8;                   // whose: Type_0068fbf0's, 0xff if it isn't there
    WORD field_a;                   // a bit for each machine that has the turn, 0xffff for all
    BYTE *field_c;                  // the orders
    int field_10;                   // and their size
};

// MFC's CArray of them
class Class_0064d910 {
public:
    typedef Type_0064d910 Element;

    void FUN_0064d910(int size, int grow, int release);     // SetSize

    // SetAtGrow at the end, inline
    __forceinline void add(const Type_0064d910 &orders)
    {
        int index = field_8;
        if (index >= field_8)
            FUN_0064d910(index + 1, -1, 1);
        field_4[index] = orders;
    }

    const Vftable *field_0;         // the vtable
    Type_0064d910 *field_4;         // the elements
    int field_8;                    // how many
    int field_c;                    // room for how many
    int field_10;                   // the step it grows by
};

#endif
