// The shots in flight (constructor 0x49ba30), as far as the code so far looks
// at them.
#ifndef E2150_SHOT_H
#define E2150_SHOT_H

#include "objects.h"
#include "effects.h"

// An ammunition's parameters, what its shots' code reads of them (+0x10's)
struct Type_0049bea0 {
    BYTE unknown_0[0x54];
    int field_54;                       // its kind (0x49bda0 has what each does in a tick)
    int field_58;
    BYTE unknown_5c[0x6c - 0x5c];
    unsigned field_6c;                  // how fast it goes, 0 for at once
    int field_70;                       // the ticks a burst of it takes
    int field_74;                       // more of how far it goes
    int field_78;                       // whether the kind 8 is the one 0x49da90 has
    BYTE unknown_7c[0x84 - 0x7c];
    int field_84;                       // more of it by the unit's rank: 0x49bea0 adds it to
                                        // what the weapon says
};

// Objects held, each with a word (0x14 bytes; vtable 0x732640)
struct Type_004a5120 {
    Class_0073d150 *field_0;
    int field_4;
};
class __declspec(novtable) Class_00732640 {
public:
    virtual unsigned FUN_00404110();

    Type_004a5120 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A shot (0x13c bytes): the kind 0x10401
class Class_00732114 : public Class_0072eabc {
public:
    static const Vftable vftable;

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
    // Its own functions in the base's slots
    Class_00732114 *FUN_0049bb80(unsigned flags);   // 3: the deleting destructor
    int FUN_0049bc90(unsigned entry);   // 6: made of an entry
    void FUN_0049c0d0();                // 14: let go of by a level
    void FUN_0049c060(int a);           // 16: taken away
    int FUN_0049e210(int a);            // 40, a tick: what its kind does
    void FUN_0049e690(Type_004127b0 *out);  // 321: where it's shot at
    // What the kinds do in a tick
    void FUN_0049e570();                // 1, 3 and 15
    void FUN_0049e540();                // 2
    void FUN_0049e6c0();                // 6, with +0x80 1,
    void FUN_0049f280();                // and else
    void FUN_004a08a0();                // 7 and 14
    void FUN_004a1010();                // 8
    void FUN_0049f970();                // 9
    void FUN_004a0490();                // 10
    void FUN_004a1710();                // 12 and 13
    void FUN_004a1540();                // 16
    void FUN_004a0090();                // 17
    void FUN_0049e220();                // 18
    void FUN_004a13e0();                // the others
    void FUN_0049bda0(int kind);        // the function chosen by the kind
    void FUN_0049cfc0();                // +0x130 set
    void FUN_0049cfd0();                // and cleared
    // Shot at a point of an object's part, from where it is
    int FUN_0049d400(Class_0073d150 *object, const Type_004127b0 *position, BYTE part, int a);
    void FUN_0049d6c0(Class_0073d150 *object, const Type_004127b0 *position);
    void FUN_0049d8b0(const Type_004127b0 *position);
    void FUN_0049da90(const Type_004127b0 *position);
    void FUN_0049e670();                // with bit 2 of +4, over by the next tick

    Type_0049bea0 *values() { return (Type_0049bea0 *)field_10; }

    void (Class_00732114::*field_78)(); // what it does in a tick, by its kind
    int field_7c;                       // its kind,
    int field_80;                       // and of the kind 6 which
    int field_84;
    BYTE field_88;                      // its number among the weapon's
    BYTE field_89;
    BYTE unknown_8a[2];
    int field_8c;
    int field_90;                       // how much it does each time
    Class_00732640 field_94;            // objects, held
    BYTE unknown_a8[0xb0 - 0xa8];
    Type_004127b0 field_b0;             // where it's shot at,
    Class_0073d150 *field_b8;           // the object there, held,
    BYTE field_bc;                      // and which part of it
    Class_00730aec *field_c0;           // who shot it
    int field_c4;
    BYTE field_c8;                      // the weapon's number
    BYTE unknown_c9[0xd4 - 0xc9];
    unsigned field_d4;
    unsigned field_d8;
    BYTE unknown_dc[0x108 - 0xdc];
    int field_108;                      // 1 shot at an object, 2 at a point of its part
    BYTE unknown_10c[0x114 - 0x10c];
    int field_114;                      // 0x49e670 sets +0x8c to it
    int field_118;                      // how far it goes
    int field_11c;
    BYTE unknown_120[0x130 - 0x120];
    int field_130;
    int field_134;
    Class_007367d0 *field_138;          // an effect, held
};

#endif
