// The orders of a network game's turns, and the array of them, which its start
// (src/setupstart.cpp) and its turns (src/turns.h) both have.
#ifndef E2150_TURNORDERS_H
#define E2150_TURNORDERS_H

#include <windows.h>
#include "string.h"

// The orders of a machine, or of all in a turn (0x14 bytes)
struct TurnOrders {
    int turn;                       // the turn, or -1 less it; of an order not yet in one, its
                                    // number, INT_MIN where another decides
    int order;                      // the order's own number at the machine that gave it
    BYTE machine;                   // whose: Type_0068fbf0's in the low 4 bits, 0xff if it isn't
                                    // there; 0x10 more each time it's sent
    WORD reached;                   // a bit for each machine that has the turn, 0xffff for all
    BYTE *bytes;                    // the orders
    int size;                       // and their size
};

// MFC's CArray of them
struct TurnOrdersArray {
    typedef TurnOrders Element;

    void FUN_0064d910(int size, int grow, int release);     // SetSize

    // SetAtGrow at the end, inline
    __forceinline void add(const TurnOrders &orders)
    {
        int index = count;
        if (index >= count)
            FUN_0064d910(index + 1, -1, 1);
        elements[index] = orders;
    }

    const Vftable *field_0;         // the vtable
    TurnOrders *elements;           // the elements
    int count;                      // how many
    int room;                       // room for how many
    int grow_by;                    // the step it grows by
};

#endif
