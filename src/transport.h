// The transports, units (src/unit.h) that fly: the one between a player's
// base and its mission (Class_007398f0, 0x154 bytes; constructor 0x556e70),
// which the player holds at +0x158, those between buildings (Class_0073933c)
// and Class_00738d7c, on their base Class_007387c8. Their slots are written
// by tools/vtable.py (007398f0 0072b6fc); src/transport.cpp has their
// functions.
#ifndef E2150_TRANSPORT_H
#define E2150_TRANSPORT_H

#include "unit.h"
#include "building.h"
#include "effects.h"
#include "objects.h"
#include "part.h"

class Class_0072dd94;

// Their base (0x108 bytes, kind 0x40101; constructor 0x553f00). The tile one
// is over has bit 15 of DAT_007e80a0's.
class Class_007387c8 : public Class_0072b6fc {
public:
    virtual void FUN_005541d0(const Type_004127b0 *position, const BYTE *angles);   // moved

    static const Vftable vftable;

    Class_007387c8 *FUN_00553f00();     // the constructor
    Class_007387c8 *FUN_00553f50(unsigned flags);   // slot 3, the deleting destructor
    void FUN_00553f80();                // the destructor
    int FUN_00553f90(Class_0073d078 *stream);   // slot 1: read
    int FUN_00554020(Class_0073d078 *stream);   // slot 2: written
    void FUN_005540c0();                // slot 291
    int FUN_00554100(unsigned entry);   // slot 6: made of an entry
    void FUN_00554140(int a);           // slot 16: off the map
    void FUN_00554180(Class_0072eaac *values);  // slot 350: what's drawn with, as at first
    BYTE FUN_005541a0();                // slot 293: its +0x105
    void FUN_005541b0();                // slot 355: 0x7fff of slot 300's
    void FUN_00554250(const Type_004127b0 *position, const BYTE *angles);   // put there,
                                        // its speed its entry's
    void FUN_005542b0(const Type_004127b0 *position, const BYTE *angles);   // to go there
    int FUN_00554300();                 // a tick down: whether it isn't there yet
    void FUN_005543b0();                // to rise 0x1000, to 0x1f00 at most
    int FUN_005543f0();                 // a tick up: whether it isn't there yet
    void FUN_005545e0(int way);         // a tick of its engine: 1 up, 0 on the ground,
                                        // -1 down

    // A tick of +0x68 (0x554300, 0x5543f0): 10 less, to 0
    __forceinline void fade()
    {
        BYTE value = field_68;
        if (value > 0) {
            if (value > 10)
                field_68 = value - 10;
            else
                field_68 = 0;
        }
    }
    __forceinline void move(const Type_004127b0 &position) { FUN_005541d0(&position, &field_2e); }
    __forceinline void set_frame(int animation, int frame)
    {
        if (frame < field_14->frames(animation))
            field_3c[animation] = (BYTE)frame;
    }

    Type_004127b0 field_f4;             // where it's going
    Type_006ff9e0 field_fa;             // and its angles there
    BYTE unknown_fd[3];
    int field_100;                      // its speed
    BYTE field_104;                     // its entry's value 0x80: bit 1 its engine turns
                                        // (+0x105), bit 2 its third animation runs with
                                        // it, and it flies forward as it rises
    BYTE field_105;                     // the turn of its engine
    BYTE unknown_106[2];
};

// One between buildings (0x11c bytes, kind 0x2040101): with money or an
// object for one
class Class_0073933c : public Class_007387c8 {
public:
    static const Vftable vftable;

    Class_0073933c *FUN_00556310();     // the constructor
    Class_0073933c *FUN_00556340(unsigned flags);   // slot 3, the deleting destructor
    int FUN_005563d0(Class_0073d078 *stream);   // slot 1: read
    int FUN_005564b0(Class_0073d078 *stream);   // slot 2: written
    void FUN_00556540(int a);           // slot 16: off the map
    void FUN_005565b0();                // slot 14
    void FUN_00556640();                // slot 61
    void FUN_00556660(const Type_004127b0 *position, const BYTE *angles);   // slot 363: moved
    int FUN_00556690(int a);            // slot 40: a tick
    void FUN_00556bb0(Class_0072c744 *building);    // sent to a building
    void FUN_00556d00(int ticks);       // to wait
    void FUN_00556d20(Class_0072c744 *building);    // made at a building, with its money
    void FUN_00556e60();                // off now

    int field_108;                      // its state: 1 and 4 down to the building, 6 and 7
                                        // on it, 2 and 5 up, 3 waiting, 8 as it's made, 9
                                        // and 10 its third animation instead of the flight
    int field_10c;                      // the ticks left of 3, 6 and 7
    Class_0072c744 *field_110;          // the building it's sent to, held
    int field_114;                      // the money it has
    Class_007367d0 *field_118;          // the puffs behind it, held
};

// The light between two objects (0x98 bytes, from the pool 0x460b30): what
// Class_00738d7c builds with
class Class_0072c21c : public Class_0072efe0 {
public:
    Class_0072c21c *FUN_00416b80();     // the constructor
    void FUN_00416e90(Class_00730aec *from, Class_00730aec *to);
    void FUN_004171a0();                // moved with them
    void FUN_00417250();                // both let go of

    BYTE unknown_80[0x98 - 0x80];
};

// One that comes with a building and puts it up (0x14c bytes, kind
// 0x1040101), up to two more like it with it
class Class_00738d7c : public Class_007387c8 {
public:
    static const Vftable vftable;

    Class_00738d7c *FUN_005546e0();     // the constructor
    Class_00738d7c *FUN_00554730(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00554840(Class_0073d078 *stream);   // slot 1: read
    int FUN_00554a90(Class_0073d078 *stream);   // slot 2: written
    void FUN_00554c30();                // slot 14
    void FUN_00554d60();                // slot 61: destroyed: ordered again, the others off
    int FUN_00555a50();                 // whether the building can stand where it's to
    void FUN_005561f0(const Type_004127b0 *position, const BYTE *angles,
                      Class_0072c744 *building);    // to help another put one up
    void FUN_005562e0(const Type_004127b0 *position, const BYTE *angles);   // slot 363: moved

    // Its light let go of; none is the null object
    __forceinline void drop_light(Class_0073d150 *none)
    {
        if (field_120)
            field_120->FUN_00417250();
        clear(field_120, none);
    }

    // Off, with another, after a time
    __forceinline void leave(Class_00738d7c *other, int ticks)
    {
        if (other)
            hold(field_118, other);
        field_100 = field_10[0x7c / 4] * 2;
        FUN_005543b0();
        field_110 = 1;
        field_108 = 3;
        field_12c = ticks;
    }

    int field_108;                      // its state: 3 off, 4 helping another (0x5561f0)
    int field_10c;
    int field_110;                      // 1 the one that has the building's order
    Class_0072c744 *field_114;          // the building it was ordered from, held
    Class_00738d7c *field_118;          // the two others, held
    Class_00738d7c *field_11c;
    Class_0072c21c *field_120;          // its light, held
    Class_0072c744 *field_124;          // the building it puts up, held
    int field_128;
    int field_12c;
    int field_130;                      // where that stands: its tile
    int field_134;
    int field_138;                      // and its heading
    int field_13c;
    int field_140;
    int field_144;
    int field_148;
};

// The vehicles' array as a destructor leaves it first (vtable 0x733ca0)
struct Class_00733ca0 {
    static const Vftable vftable;
};

class Class_007398f0 : public Class_007387c8 {
public:
    static const Vftable vftable;

    Class_007398f0 *FUN_00556e70();     // the constructor
    Class_007398f0 *FUN_00556f10(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00557020(Class_0073d078 *stream);   // slot 1: read
    int FUN_005571e0(Class_0073d078 *stream);   // slot 2: written
    void FUN_00557350();                // slot 291: on the map: its tile's bits
    void FUN_00557420(int a);           // slot 16: off the map
    void FUN_00557520();                // slot 14
    void FUN_00557840();                // slot 61: destroyed, with its vehicles
    int FUN_00557920(Class_0072dd94 *command);  // slot 346: a command given
    void FUN_005588d0(Type_004127b0 *position, int *heading);   // slot 330: where it is
    void FUN_00558900(Class_0072c744 *building);    // put at a building of kind 0x1d
    int FUN_005589d0();                 // whether it can take another vehicle on
    int FUN_00558a00();                 // its entry's values 0x8c and 0x90 apart
    int FUN_00558b70();                 // on its way (its slot 40 having returned 1)
    void FUN_00558cf0(Class_0072dd94 *command);     // the commands 0x111 (off, with its
                                        // vehicles) and 0x112 (to another level)

    void FUN_0055a0a0(Class_00733b90 *part);    // given to another part, its vehicles too
    void FUN_0055ac10();

    int waiting() { return field_110 == 1 || field_110 == 4; }
    int leaving() { return field_110 == 3 || field_110 == 5; }

    int field_108;                      // of its tile's bits in DAT_007e80a0, the lowest
                                        // that's set, up to 14; -1 none
    int field_10c;                      // the highest set, from 0; -1 none
    int field_110;                      // its state: 1 waiting in a level, 2 to 5 on its
                                        // way (0x558cf0, the commands 0x111 and 0x112)
    int field_114;
    int field_118;
    BYTE field_11c;
    BYTE unknown_11d[3];
    int field_120;                      // what it does in states 3 and 4
    Class_0072dd94 *field_124;          // a command to follow then, held
    Class_00733b90 *field_128;          // the part whose level it's going to (0x558cf0)
    Class_00733c50 field_12c;           // its vehicles
    Class_00730aec *field_140;          // held
    Type_004127b0 field_144;            // where its vehicles go (0x4346e0 at a building)
    BYTE unknown_14a[2];
    int field_14c;                      // whether it's on the ground, on its tile
    int field_150;                      // the money it has, 5000 at most
};

// A transport made of an entry, for a part (0x475550)
extern "C" Class_007398f0 *__stdcall FUN_00475550(int entry, Class_00733b90 *part, int a);

#endif
