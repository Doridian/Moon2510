// A position, three words (src/unit.h, src/array.h)
#ifndef E2150_POSITION_H
#define E2150_POSITION_H

#include <windows.h>

// Three words (constructor 0x4127b0, which clears them): a unit's at +0x28,
// which 0x536f20 copies out. The scripts read each one's high byte, and the
// third's top 3 bits (0x4b5fe0, 0x4b6000, 0x4b6020, 0x536e90 and its two
// neighbours).
class Type_004127b0 {
public:
    // Inline: the game calls 0x4127b0 where VC6 didn't inline it
    Type_004127b0()
    {
        field_0 = 0;
        field_2 = 0;
        field_4 = 0;
    }

    WORD field_0;
    WORD field_2;
    WORD field_4;
};

#endif
