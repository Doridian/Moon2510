// The transport between a player's base and its mission (Class_007398f0,
// 0x154 bytes; constructor 0x556e70), a unit (src/unit.h) that the player
// holds at +0x158. Its slots are written by tools/vtable.py (007398f0
// 0072b6fc).
#ifndef E2150_TRANSPORT_H
#define E2150_TRANSPORT_H

#include "unit.h"

// Its base (0x108 bytes; constructor 0x553f00)
class Class_007387c8 : public Class_0072b6fc {
public:
    virtual int FUN_005541d0(int a, int b);

    BYTE unknown_f4[0x108 - 0xf4];
};

class Class_007398f0 : public Class_007387c8 {
public:
    int waiting() { return field_110 == 1 || field_110 == 4; }
    int leaving() { return field_110 == 3 || field_110 == 5; }

    BYTE unknown_108[0x110 - 0x108];
    int field_110;                      // its state: 1 waiting in a level, 2 to 5 on its
                                        // way (0x558cf0, the commands 0x111 and 0x112)
    BYTE unknown_114[0x128 - 0x114];
    Class_00733b90 *field_128;          // the part whose level it's going to (0x558cf0)
    BYTE unknown_12c[0x154 - 0x12c];
};

#endif
