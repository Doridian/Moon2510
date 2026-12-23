// A wall or a bridge being built (Class_0072cdc4): what stands on its tiles
// until it's paid for, and then puts it there.
#ifndef E2150_SITE_H
#define E2150_SITE_H

#include "effects.h"

class Class_00733b90;

// 0x9c bytes, kind 0x10201; made by a builder (src/builder.h). Its mesh's
// second animation raises it and takes it away again, the third goes with
// how far it is
class Class_0072cdc4 : public Class_00733060 {
public:
    static const Vftable vftable;

    Class_0072cdc4 *FUN_00439470();     // the constructor
    Class_0072cdc4 *FUN_00439490(unsigned flags);   // slot 3, the deleting destructor
    int FUN_004394f0(Class_0073d078 *stream);   // slot 1: read
    int FUN_00439630(Class_0073d078 *stream);   // slot 2: written
    void FUN_00439770();                // slot 14
    int FUN_004397c0(int x, int y, unsigned layer, int facing, int a);  // slot 13: at a tile
    void FUN_00439860(int what, int x, int y, int layer, int facing);   // slot 326: what
                                        // stands on its tiles set
    int FUN_00439bb0(int a);            // slot 40: a tick
    int FUN_00439d20();                 // of building: 1 once it's done
    void FUN_0043a0a0(Class_00733b90 *part);    // the part that pays,
    void FUN_0043a0b0(int height, signed char kind);    // a bridge's height and kind
    void FUN_00439fc0(Class_0073d150 *object, const Type_004127b0 *, int, int, int);  // slot 322: told what it's to be

    Class_00733b90 *field_6c;           // the part that pays for it
    Class_00733060 *field_70;           // what it's to be, held
    int field_74;                       // the ticks left,
    int field_78;                       // of these
    BYTE field_7c;                      // its state: 0 it rises, 1 it's built, 2 it goes
    BYTE unknown_7d[3];
    int field_80;                       // the ticks to the next payment, every 20
    int field_84;                       // 1 while the part is short of money
    int field_88;                       // what's paid each time
    int field_8c;                       // paid so far
    int field_90;                       // and what it costs
    int field_94;                       // a bridge's height
    signed char field_98;               // and its kind (0x4be510)
    BYTE unknown_99[3];

    __forceinline int take(int amount);
};

#endif
