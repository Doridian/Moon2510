// A shot in flight (constructor 0x49ba30), as far as the code so far looks
// at it.
#ifndef E2150_SHOT_H
#define E2150_SHOT_H

#include "objects.h"

class Class_00732114 : public Class_0072eabc {
public:
    int FUN_0049d6b0();                 // its kind: 1 heats what it hits, 3 and 12 take its
                                        // electronics (0x40d880)
    void FUN_0049e670();                // with bit 2 of +4, over by the next tick

    BYTE unknown_78[0x8c - 0x78];
    int field_8c;
    BYTE unknown_90[0xc0 - 0x90];
    Class_00730aec *field_c0;           // who shot it
    BYTE unknown_c4[0x114 - 0xc4];
    int field_114;                      // 0x49e670 sets +0x8c to it
};

#endif
