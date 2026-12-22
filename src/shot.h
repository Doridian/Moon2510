// The shots in flight (constructor 0x49ba30), as far as the code so far looks
// at them.
#ifndef E2150_SHOT_H
#define E2150_SHOT_H

#include "objects.h"
#include "effects.h"

// An ammunition's parameters, what its shots' code reads of them (+0x10's)
struct Type_0049bea0 {
    BYTE unknown_00[0x24];
    int field_24;                       // the entry of the effect it goes with, -1 for none
    BYTE unknown_28[0x54 - 0x28];
    int field_54;                       // its kind (0x49bda0 has what each does in a tick)
    int field_58;
    BYTE unknown_5c[0x68 - 0x5c];
    int field_68;                       // whether what it's shot at is told (slot 17)
    unsigned field_6c;                  // how fast it goes, 0 for at once
    int field_70;                       // the ticks a burst of it takes
    int field_74;                       // more of how far it goes
    int field_78;                       // whether it hits all around it (0x49da90), as far as
    int field_7c;                       // so many tiles
    int field_80;                       // the kinds of harm it does
    int field_84;                       // more of it by the unit's rank: 0x49bea0 adds it to
                                        // what the weapon says
    BYTE unknown_88[4];
    int field_8c;                       // the entry of what it leaves where it hits, -1 for none
};

// An object held, and how far it is
struct Type_004a5120 {
    Type_004a5120() : field_0(0), field_4(0) {}
    Type_004a5120(const Type_004a5120 &other)
    {
        field_0 = other.field_0;
        if (field_0)
            field_0->field_8++;
        field_4 = other.field_4;
    }
    __forceinline Type_004a5120 &operator=(const Type_004a5120 &other)
    {
        set(other.field_0);
        field_4 = other.field_4;
        return *this;
    }
    // Its object set, the one before let go of
    __forceinline void set(Class_0073d150 *object)
    {
        Class_0073d150 *old = field_0;
        field_0 = object;
        if (object)
            object->field_8++;
        ::let_go(old);
    }
    Type_004a5120 *FUN_004a58b0(const Type_004a5120 *other);   // the same, out of line
    ~Type_004a5120()
    {
        ::let_go(field_0);
    }

    Class_0073d150 *field_0;
    int field_4;
};

// Objects held by how far they are, the farthest first (0x18 bytes; vtable
// 0x732640, its base's 0x732664 as it's made and 0x732650 as it's destroyed)
class __declspec(novtable) Class_00732640 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004a5120(Class_0073d078 *stream);   // read, and
    virtual int FUN_00415930(Class_0073d078 *stream);   // written (0x72b6ec's)
    virtual Class_00732640 *FUN_004a5290(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_00732640 *FUN_004a5320();     // the base's constructor: empty
    Class_00732640 *FUN_004a5820(unsigned flags);   // and its deleting destructor
    void FUN_004a53a0(int size, int grow, int release);     // MFC's SetSize
    void FUN_004a5610(int first, int last);     // sorted (quicksort); last -1: all

    Type_004a5120 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    int (__stdcall *field_14)(const Type_004a5120 *a, const Type_004a5120 *b);  // whether a
                                        // is before b
};
// The vtable its destructors store
class Class_00732650 {
public:
    static const Vftable vftable;
};
extern "C" int __stdcall FUN_004a5300(const Type_004a5120 *a, const Type_004a5120 *b);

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
    // 60, hit by a shot: gone, and 1
    int FUN_004a5040(Class_00732114 *shot, const Type_004127b0 *position, int part, int amount,
                     int kinds, int *held, int now);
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
    int FUN_0049d6c0(Class_0073d150 *object, const Type_004127b0 *position);    // an object hit
    int FUN_0049d8b0(const Type_004127b0 *position);    // the ground, and what lies there
    int FUN_0049da90(const Type_004127b0 *position);    // all around: those found hit, tick
                                        // by tick, by 0x49e220
    int FUN_0049c210(Class_0073d078 *stream);   // 1: read
    int FUN_0049c600(Class_0073d078 *stream);   // 2: written
    int FUN_0049d7b0(int amount);       // some of its harm done to its target: 1 if that's gone
    // What it leaves where it hits, on an object if it hits one and not its shield
    void FUN_004a47d0(Class_0073d150 *object, Type_0042cb30 position, int shield);
    // The mark on an object, or on the ground
    void FUN_004a4c90(Class_0073d150 *object, Type_004127b0 *position, const BYTE *angles);
    void FUN_004a5060();                // the effect it goes with made
    // Set going to the point it's shot at, by its kind: how far it goes in a tick each way
    void FUN_004a1a00();                // 12 and 13
    void FUN_004a1d80();                // 16
    void FUN_004a20d0();                // 6 and 9, and
    void FUN_004a25c0();                // at an object
    void FUN_004a27c0();                // 10
    void FUN_004a2b90();                // 7 and 14: up first
    void FUN_004a22e0();                // how it goes on from where it is, for the kinds that turn
    void FUN_004a1030();                // those that shoot rockets down told of it
    void FUN_0049e670();               // with bit 2 of +4, over by the next tick

    Type_0049bea0 *values() { return (Type_0049bea0 *)field_10; }

    void (Class_00732114::*field_70)(); // what it does in a tick, by its kind
    int field_74;                       // its kind,
    int field_78;                       // and of the kind 6 which
    int field_7c;                       // the ticks until it looks where its target is again
    BYTE field_80;                      // its number among the weapon's
    BYTE field_81;
    BYTE unknown_82[2];
    int field_84;
    int field_88;                       // how much it does each time
    Class_00732640 field_8c;            // objects, held
    int field_a4;                       // how far the kind 18 has come, in 1/256 of a tile
    Type_004127b0 field_a8;             // where it's shot at,
    Class_0073d150 *field_b0;           // the object there, held,
    BYTE field_b4;                      // and which part of it
    Class_00730aec *field_b8;           // who shot it
    int field_bc;
    BYTE field_c0;                      // the weapon's number
    BYTE unknown_c1[3];
    // How it flies: the angles in 1/65536 of a 256th of a turn, the lengths
    // in 1/256 of a position's
    int field_c4;                       // its heading,
    int field_c8;                       // and how steeply it goes up
    int field_cc;                       // how fast it can turn in a tick, and
    int field_d0;                       // that up and down
    int field_d4;                       // where it is
    int field_d8;
    int field_dc;
    int field_e0;                       // how far it goes in a tick, each way
    int field_e4;
    int field_e8;
    int field_ec;                       // on the ground,
    int field_f0;                       // and in all
    int field_f4;                       // whether it goes straight up or down to its target
    int field_f8;                      // how it turns in a tick up or down,
    int field_fc;                      // and around
    int field_100;                      // 1 shot at an object, 2 at a point of its part
    int field_104;                      // how far it is from there
    int field_108;                      // and was when it was shot
    int field_10c;                      // 0x49e670 sets +0x8c to it
    int field_110;                      // how far it goes
    int field_114;
    Type_004127b0 field_118;
    BYTE unknown_11e[2];
    int field_120;
    WORD field_124;                     // how high the kinds 7 and 14 go first
    BYTE unknown_126[2];
    int field_128;
    int field_12c;
    Class_007367d0 *field_130;          // an effect, held
    BYTE field_134;                     // saved
};

#endif
