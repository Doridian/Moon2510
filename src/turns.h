// A network game's turns: the orders each machine gives go in a queue, and
// the machine that decides hands them out in turns of so many ticks, so that
// all carry out the same ones at the same tick. DirectPlay, below them,
// isn't decompiled (docs/ROADMAP.md, "Multiplayer").
#ifndef E2150_TURNS_H
#define E2150_TURNS_H

#include <windows.h>
#include "mission.h"

// The bits of the game running (g_turn_flags)
enum {
    TURNS_FOLLOWS = 1,              // another machine decides
    TURNS_NETWORK = 4,              // it's one of several machines
    TURNS_RUNNING = 8,              // its turns go on
    TURNS_WAITING = 0x200,          // for others
    TURNS_WAITED_FOR = 0x400,       // others wait
    TURNS_WAITS = 0x800,            // and one that follows waits too
    TURNS_PAUSE_ASKED = 0x1000,
    TURNS_PAUSED = 0x2000,
    TURNS_STOPPED = 0x4000,         // nothing sent
    TURNS_NEW = 0x8000,             // this machine decides only since another left
    TURNS_LOBBY = 0x100000,         // started from the online lobby
    TURNS_GO_ON = 0x1000000,        // the pause ends once the others are there
    TURNS_TOLD = 0x10000000,        // the lobby knows that it goes on
    TURNS_TEXT = 0x20000000,        // DAT_00a3e8c0 is to be shown at the turn's end
};

// A machine in the game (0x28 bytes)
struct Type_0068fbf0 {
    void construct();               // the constructor: a name, empty
    void deleting_destructor(unsigned flags);  // the deleting destructor

    DWORD field_0;                  // DirectPlay's number for it
    ByteText field_4;               // its name
    int field_8;                    // whether it's to be asked for its data
    int field_c;
    unsigned __int64 field_10;      // when it came, or last told something
    BYTE field_18;                  // and the game's number for it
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

// The orders of a machine, or of all in a turn (0x14 bytes)
struct Type_0064d910 {
    int field_0;                    // the turn, or -1 less it; of an order not yet in one, its
                                    // number, INT_MIN where another decides
    int field_4;                    // the order's own number at the machine that gave it
    BYTE field_8;                   // whose: Type_0068fbf0's in the low 4 bits, 0xff if it isn't
                                    // there; 0x10 more each time it's sent
    WORD field_a;                   // a bit for each machine that has the turn, 0xffff for all
    BYTE *field_c;                  // the orders
    int field_10;                   // and their size
};

// MFC's CArray of them
class Class_0064d910 {
public:
    typedef Type_0064d910 Element;

    void FUN_0064d910(int size, int grow, int release);     // SetSize (src/gamesetup.cpp)

    // SetAtGrow at the end, inline
    __forceinline void add(const Type_0064d910 &orders)
    {
        int index = count;
        if (index >= count)
            FUN_0064d910(index + 1, -1, 1);
        elements[index] = orders;
    }

    const Vftable *field_0;         // the vtable
    Type_0064d910 *elements;        // the elements
    int count;                      // how many
    int room;                       // room for how many
    int grow_by;                    // the step it grows by
};

#endif
