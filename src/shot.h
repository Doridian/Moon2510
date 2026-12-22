// The shots in flight (constructor 0x49ba30), as far as the code so far looks
// at them.
#ifndef E2150_SHOT_H
#define E2150_SHOT_H

#include "objects.h"

// An ammunition's parameters, what its shots' code reads of them (+0x10's)
struct Type_0049bea0 {
    BYTE unknown_0[0x70];
    int field_70;                       // the ticks a burst of it takes
    BYTE unknown_74[0x84 - 0x74];
    int field_84;                       // more of it by the unit's rank: 0x49bea0 adds it to
                                        // what the weapon says
};

// A shot (0x13c bytes): the kind 0x10401
class Class_00732114 : public Class_0072eabc {
public:
    virtual int FUN_0049cd60(Class_0073d150 *object, int part);     // shot at an object
    virtual int FUN_0049ca20(const Type_004127b0 *position);        // and at a point

    Class_00732114 *FUN_0049ba30();     // the constructor
    // What it's shot by: its unit, the weapon's number and the shot's
    void FUN_0049bea0(int more, int distance, Class_00730aec *unit, BYTE weapon, BYTE number);
    // Shot at a point of an object's part
    int FUN_0049cfe0(Class_0073d150 *object, const Type_004127b0 *position, BYTE part, int a);
    void FUN_0049d4a0(const Type_004127b0 *position, const BYTE *angles);   // moved
    void FUN_0049d4c0();                // where its target is looked up again
    int FUN_0049d6b0();                 // its kind: 1 heats what it hits, 3 and 12 take its
                                        // electronics (0x40d880)
    void FUN_0049e670();                // with bit 2 of +4, over by the next tick

    Type_0049bea0 *values() { return (Type_0049bea0 *)field_10; }

    BYTE unknown_78[0x8c - 0x78];
    int field_8c;
    BYTE unknown_90[0xc0 - 0x90];
    Class_00730aec *field_c0;           // who shot it
    BYTE unknown_c4[0x114 - 0xc4];
    int field_114;                      // 0x49e670 sets +0x8c to it
    BYTE unknown_118[0x13c - 0x118];
};

#endif
