// The weapons (src/weapon.cpp): mounts (src/objects.h) with ammunition, a
// target, which is an object or a point, and a state they go through as they
// turn to it, fire and load again. The vehicles' slots 120 to 143
// (src/vehicle.cpp) hand on to them.
#ifndef E2150_WEAPON_H
#define E2150_WEAPON_H

#include "effects.h"
#include "mesh.h"
#include "objects.h"
#include "part.h"
#include "shot.h"

class Class_00733c50;

// The shots a weapon keeps hold of (0x14 bytes; constructor 0x455980): the
// shape of MFC's CArray, its first three slots Class_0072bcd4's
class Class_0072dd6c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read
    virtual int FUN_00474150(Class_0073d078 *stream);   // written
    virtual Class_0072dd6c *FUN_004559d0(unsigned flags);   // the deleting destructor

    Class_0072dd6c *FUN_00455980();     // the constructor: empty

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_00732114 **field_4;           // the elements, held
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The arrays' base, as its destructor leaves it
struct Class_0072dd80 {
    static const Vftable vftable;
};

// A weapon's parameters, what its code reads of them (+0x10's)
struct Type_0044c910 {
    BYTE unknown_00[0x38];
    int field_38;                       // its range: 0x455560 adds its unit's rank's
    unsigned field_3c;                  // bit 0: its barrel goes down from level, not up
    BYTE unknown_40[0x4c - 0x40];
    int field_4c;                       // how far past the end of its turn a target can be
    unsigned field_50;                  // the same of its barrel
    int field_54;                       // 1: it shows its rockets, 2: its barrel stays
    int field_58;                       // the barrel's angle once it has opened
    int field_5c;                       // how many shots it fires before it loads
    BYTE unknown_60[4];
    int field_64;                       // its ammunition's entry
    unsigned field_68;                  // how it fires, 1 to 14 and 17: FUN_00455670's
    int field_6c;
    int field_70;                       // what it adds to its ammunition's distance
    int field_74;                       // what it adds to its ammunition's value 0x84
    int field_78;                       // how much ammunition it waits for (0x44c910)
    int field_7c;                       // the ticks it loads for, less by its unit's rank's
    int field_80;                       // whether it waits for any
    int field_84;
    int field_88;                       // the most ammunition it holds
    BYTE unknown_8c[4];
    int field_90;                       // the entry of its shots' flash, or -1
};

// What a path is found to be (0x453620, 0x452c80)
enum {
    PATH_CLEAR = 4
};

// Which way a weapon points, and its barrel
struct Type_0044e700 {
    signed char field_0;
    signed char field_1;
    signed char field_2;
};

// A weapon (0x108 bytes; constructor 0x44c760): the kind 0x102
class Class_0072d8d4 : public Class_0072f50c {
public:
    virtual int FUN_004554c0();         // how far its shots go, in 1/256

    static const Vftable vftable;

    Class_0072d8d4 *FUN_0044c760();     // the constructor

    // Its own functions in the base's slots
    Class_0072d8d4 *FUN_0044c840(unsigned flags);   // 3, the deleting destructor
    int FUN_0044d4e0(Class_0073d078 *stream);   // 1: read
    int FUN_0044d890(Class_0073d078 *stream);   // 2: written
    int FUN_0044c910(int entry);        // 6: made of an entry
    void FUN_0044cab0(int number);      // 7: put on a unit, by its number, -1 to ask it
    void FUN_0044d070();                // 14: its objects let go of
    void FUN_0044d160(Class_0073a940 *level);   // 15: those of a level
    BYTE FUN_00455450(Class_0073d150 *object);  // 17: a shot coming at it
    void FUN_004526f0(Class_0073d150 *object, Class_00730aec *other);   // 18: a target gone,
                                        // or its player's another
    WORD FUN_00455410();                 // 58, 59: its ammunition, with what's on it
    WORD FUN_00455430();
    int FUN_0044f560(int a);            // 40: its tick
    void FUN_0044d2c0();                // 61
    int FUN_0044e650();                 // 292: turned to where it rests: 1 once it is

    // Its ammunition
    void FUN_0044ccf0(int entry, int count);    // loaded with so many more
    void FUN_0044cfb0(int count);       // left with so many: its unit's script told

    // Its target
    void FUN_0044e970(Class_0073d150 *object, int a, int b);    // asked to fire at an object
    void FUN_0044ea00(int x, int y, int z, int a, int b);       // and at a tile
    void FUN_0044ef20(Class_0073d150 *object, int a);   // an object its target
    void FUN_0044f290(WORD x, WORD y, WORD z, int a);   // a point its target
    void FUN_0044eb10();                // none
    void LS_004508c0();                 // none, and it turns back unless it's at rest
    void LS_00452740();                 // its target looked at again once it's loaded
    void FUN_0044ed30();                // none, and it turns back
    void FUN_00455490(Class_0073d150 *object);  // an object its target, unless it has one
    void FUN_00452990(int a);           // 1: it looks for targets itself
    void FUN_00450e20();                // a target looked for, every so many ticks
    void FUN_00450b40();                // its target looked at again, once a burst is over

    // Fired from a point; the ticks its burst takes left in *ticks. 0: it goes
    // on, 1: it's over, 2: it can't
    BYTE FUN_004511b0(const Type_004127b0 *from, int *ticks);

    // Where it is and where it points
    void FUN_0044e700(int spot, Type_004127b0 *position, Type_0044e700 *angles, int turned);
    void FUN_0044e900(Type_004127b0 *position, BYTE *facing);   // where it fires from
    int FUN_0044e4b0(char from, char to);   // a tick of its turn: 1 once it points there

    int FUN_0044df20(const Type_004127b0 *to);  // a tick of its turn to a point, its barrel's
                                        // too: 1 once both point there
    // The flash of a shot, unless its parameters have none
    void FUN_004552f0(const Type_004127b0 *position, const BYTE *directions);

    // Whether it can hit
    void FUN_0044dc40(const Type_004127b0 *from, const Type_004127b0 *to, Class_0073d150 *target,
                      Type_004127b0 *hit, Class_0073d150 **object, int *distance, int a);
    BYTE FUN_00452b90(Class_0073d150 *object);
    BYTE FUN_00452c80(int x, int y, int z);
    BYTE FUN_00453580(Class_00730aec *object, Type_004127b0 *from, BYTE facing);
    BYTE FUN_00453620(Class_00730aec *object, Type_004127b0 *to, Type_004127b0 *aim,
                      Type_004127b0 *from, BYTE facing);
    int FUN_00453bf0(Class_0073d150 *object, const Type_004127b0 *to, const Type_004127b0 *from);
    int FUN_00453ce0(Type_0042cb30 to, const Type_004127b0 *from);
    int FUN_00453dd0(const Type_004127b0 *from, Class_0073d150 *object, const Type_004127b0 *to);
    int FUN_00453fc0(const Type_004127b0 *from, int angle, Class_0073d150 *object,
                     const Type_004127b0 *to);
    int FUN_00454af0(const Type_004127b0 *from, Class_0073d150 *object, const Type_004127b0 *to);

    int FUN_00453200(Class_0073d150 *object);   // which way an object is, in eighths
    int FUN_004533e0(Type_004127b0 position);   // and a point

    // What it is
    int FUN_0044dc30();                 // whether it's one of the kind 2
    int FUN_00455560();                 // its range
    int FUN_00455580();                 // what it does by its ammunition's values in 20
                                        // ticks, or -1
    int FUN_00455670();                 // how it fires, 0 to 14

    Type_0044c910 *values() { return (Type_0044c910 *)field_10; }
    Class_0072b6fc *unit() { return (Class_0072b6fc *)field_50; }

    BYTE field_68;                      // its state: 0 at rest, 1 out of ammunition, 2 looking
                                        // for a target, 3 and 4 turning to it (3 one that
                                        // doesn't turn), 5 firing, 6 and 7 done with it
    BYTE unknown_69[3];
    int field_6c;                       // ticks until it looks at its target again
    BYTE field_70;                      // 1: it looks for targets itself
    WORD field_72;                      // bits: 0 it waits for ammunition, 1 value 0x6c's bit 1,
                                        // 2 its unit flies, 3 its unit is a building, 4 it
                                        // shows its rockets, 5 it turns, 6 its barrel moves,
                                        // 7 it fires as kinds 2 and 9 do, 8 value 0x6c's bit 0
    BYTE field_74;
    int field_78;                       // ticks
    int field_7c;                       // its ammunition's entry
    int field_80;                       // how much of it there is
    int field_84;                       // the ticks it loads for (value 0x7c)
    int field_88;                       // value 0x84
    int field_8c;                       // the shots before it loads (value 0x5c)
    int field_90;                       // how much ammunition it waits for: 1, or what it
                                        // fires before it loads or half of that
    int field_94;
    BYTE field_98;                      // its number on its unit
    int field_9c;
    int field_a0;                       // whether its target is a point
    BYTE field_a4;                      // 1 or 2 (0x453bf0)
    Class_0073d150 *field_a8;           // its target, held
    BYTE field_ac;                      // the part of it aimed at (slot 23)
    Type_004127b0 field_ae;             // its position
    Type_004127b0 field_b4;
    int field_bc;
    BYTE field_c0;
    Type_004127b0 field_c2;             // where its unit was as it got the target
    Type_004127b0 field_c8;             // and the target
    int field_d0;
    int field_d4;                       // whether its barrel points at it, and
    int field_d8;                       // whether it can hit
    Class_0072dd6c *field_dc;           // its shots, 0 until it fires the first
    Class_0073d150 *field_e0;           // held
    int field_e4;
    int field_e8;
    WORD field_ec;                      // how high its muzzle is (the mesh's first spot)
    Class_0073d150 *field_f0;           // held
    Type_004127b0 field_f4;
    Type_004127b0 field_fa;
    BYTE field_100;
    BYTE field_101;                     // 4: 0x4526f0 lets go of +0xf4
};

// Another mount (0x7c bytes; vtable 0x73118c): the kind 0x802
class Class_0073118c : public Class_0072f50c {
public:
    static const Vftable vftable;

    Class_0073118c *FUN_00497880();     // the constructor
    // Its own functions in the base's slots
    Class_0073118c *FUN_004978a0(unsigned flags);   // 3: the deleting destructor
    int FUN_004978d0(Class_0073d078 *stream);   // 1: read
    int FUN_00497930(Class_0073d078 *stream);   // 2: written
    int FUN_004979a0(int entry);        // 6: made of an entry
    int FUN_004979e0(int a);            // 40: a tick
    void FUN_00497a30();                // what it does every 21 ticks

    int field_68;                       // the ticks left: 21 at first
    unsigned field_6c;                  // its values' +0x4c, bits 0 to 3: 0x4b6aa0's and the
                                        // three after it; 8 what 0x583ca0 looks for, 2 and 4
                                        // 0x583e10
    int field_70;                       // and +0x54: how far it turns in a tick
};

#endif
