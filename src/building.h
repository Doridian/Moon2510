// The buildings (Class_0072c744, 0x2f0 bytes; constructor 0x4172e0): units
// (src/unit.h) that a player's part lists (its slot 360, 0x42e010, adds one
// through 0x41b990 and the part's 0x4cbae0). It adds no slots.
#ifndef E2150_BUILDING_H
#define E2150_BUILDING_H

#include "unit.h"
#include "array.h"

class Class_0072c744 : public Class_0072b6fc {
public:
    int FUN_005374f0();                 // its kind (+0xfc)

    BYTE unknown_f4[0xfc - 0xf4];
    int field_fc;                       // its kind: GetNumberOfBuildings counts by it
    BYTE unknown_100[0x158 - 0x100];
    Class_0072bcd4 field_158;           // the buildings it carries (constructed at 0x417363)
    BYTE unknown_16c[0x218 - 0x16c];
    int field_218;                      // money it holds, in kinds 0xb and 0x1f: GetMoney's
                                        // 0x4c9280 adds it to the player's
    BYTE unknown_21c[0x2f0 - 0x21c];
};

#endif
