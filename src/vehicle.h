// The vehicles: Class_00732688 and the six classes deriving from it
// (0x43a0d0, 0x459380, 0x498c60, 0x52e880, 0x531f70 and 0x54c4f0 make
// them). A vehicle has a destination and an angle to end at, a route to it
// and the step it's in, and what its script asks it for is an action from 2
// to 12 (Type_00535210, src/unit.h).
#ifndef E2150_VEHICLE_H
#define E2150_VEHICLE_H

#include "unit.h"

class Class_0072c744;
class Class_0072d8d4;

// The eight ways out of a tile, by number: the step in x and y, the angle
struct Type_0073a8b8 {
    signed char field_0;
    signed char field_1;
    BYTE field_2;
};
extern "C" const Type_0073a8b8 DAT_0073a8b8[8];

// The vehicles' array at +0x140 (vtable 0x732c54), of objects with their
// references at +4
class Class_00732c54 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732c54 *FUN_004b7c50(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0063b4f0(int size, int grow, int release);

    Class_0073d168 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A vehicle (0x198 bytes; constructor 0x4a59b0). The slots are written by
// tools/vtable.py (00732688 0073619c).
class Class_00732688 : public Class_0073619c {
public:
    virtual int FUN_004a7da0_s368();
    virtual void FUN_004b32c0(Type_004127b0 *position, BYTE *facing, Class_00733b90 *part);
    virtual int FUN_004b2d20(const Type_004127b0 *position);

    // Its own functions in the base's slots
    int FUN_004a5ca0(int entry);        // 6: made from a parameter entry
    void FUN_004a5ff0();                // 5: the base's
    int FUN_004a6000(int a);            // 16
    void FUN_004a6ef0();                // 14 and 15: let go of by a level
    void FUN_004a6f70(Class_0073a940 *level);
    int FUN_004a5f90(int x, int y, int z, int facing);  // 290: off its tile, put at another
    int FUN_004a92a0();                 // 45: whether it flies
    int FUN_004a92d0();                 // 46: whether it flies, and is down
    void FUN_004b5930(int x, int y, int z); // 97 to 104: sent to a point by an action, 2
    void FUN_004b59a0(int x, int y, int z); // (MoveToPoint) to 8
    void FUN_004b5a10(int x, int y, int z);
    void FUN_004b5a80(int x, int y, int z);
    void FUN_004b5af0(int x, int y, int z);
    void FUN_004b5b60(int x, int y, int z);
    void FUN_004b5bd0(int x, int y, int z);
    void FUN_004b5c40(int x, int y, int z, int e);
    void FUN_004b5ca0(Class_0072b6fc *object);  // 105, MoveToObject
    void FUN_004b5e10();                // 106 to 109, StopMoving first: actions 10, 11, 9
    void FUN_004b5e40();                // and 12
    void FUN_004b5e70(int e);
    void FUN_004b5eb0();
    int FUN_004b5ee0();                 // 110, IsMoving: bit 0x1000 of +4
    int FUN_004b5f10();                 // 111: in states 4 or 6
    int FUN_004b6060();                 // 112 to 115: where it is, or steps to: found and
    int FUN_004b60a0();                 // x returned, then y, the layer and the angle kept
    int FUN_004b60d0();
    int FUN_004b6100();
    void FUN_004b6130(int a);           // 116: 0 to 2
    int FUN_004b6180(int x, int y, int z);  // 117: whether it can stand on a tile
    void FUN_004b62e0();                // 118
    int FUN_004b6340();                 // 119: how many weapons it has
    int FUN_004b63d0(int weapon);       // 120 to 130: its weapons, by number; those that
    int FUN_004b6420(int weapon);       // do something take -1 for all of them
    int FUN_004b6470(int weapon);
    void FUN_004b64d0(int weapon, Class_0073d150 *object, int a);
    void FUN_004b65c0(int weapon, int x, int y, int z, int a);
    int FUN_004b66e0(int weapon, Class_0073d150 *object);
    int FUN_004b6740(int weapon, int x, int y, int z);
    void FUN_004b67b0(int weapon, int a);
    void FUN_004b6870(int weapon);
    int FUN_004b6920(int weapon);
    int FUN_004b69e0(int weapon);
    int FUN_004b6aa0();                 // 131 to 134: whether a mount of the kind 0x802 has
    int FUN_004b6b30();                 // the bit 0, 1, 2 or 3
    int FUN_004b6bc0();
    int FUN_004b6c50();
    void FUN_004b6d10();                // 136: +0xd0 let go of
    void FUN_004b6d80(Class_0073d150 *object);  // 137: +0x194 set
    void FUN_004b6df0(int a);           // 138: 0 to 6, on to slot 358
    int FUN_004b6e30(Class_00730aec *object);   // 139: the angle to an object
    int FUN_004b7000(int x, int y, int z);  // 140: and to a tile
    int FUN_004b71c0(int weapon, Class_0073d150 *object);   // 141 to 143
    int FUN_004b7220(int weapon, int x, int y, int z);
    int FUN_004b72c0(int weapon);
    void FUN_004b7500(int on);          // 146: bit 0x1000000 of +4 cleared or set
    int FUN_004b7680();                 // 147: neither it nor the bit 0x800000
    int FUN_004b76b0();                 // 148 to 151: where the building of kind 8 it finds
    int FUN_004b7780();                 // is, or where it is itself
    int FUN_004b77b0();
    int FUN_004b77e0();
    int FUN_004b7810();                 // 152 to 154: the same of the one it stands in
    int FUN_004b7940();
    int FUN_004b7970();
    int FUN_004b79a0();                 // 155: whether that one's +0x114 is set
    int FUN_004b7ab0(int x, int y, int z);  // 156: the same of the one at a tile
    BYTE FUN_004b50b0();                // 293: +0x179
    void FUN_004b58a0(Type_004127b0 *out);  // 22: its position, by +0x18c higher
    int FUN_004b58d0();                 // 317: its height with twice that
    void FUN_004a9230(int a);           // 318
    void FUN_004b2de0(Type_004127b0 *position, BYTE *facing, int down); // 327: put at a point
    void FUN_004b3290(int a, int in);   // 329
    void FUN_004b2c90(Type_004127b0 *position, BYTE *facing);   // 336: the middle of the
                                        // tile it's in, or steps to
    void FUN_004b7b80();                // 337 to 342: its script's events 0 to 5
    void FUN_004b7b90(Class_0073d150 *weapon);
    void FUN_004b7bb0(Class_0073d150 *weapon);
    void FUN_004b7bd0(Class_0073d150 *weapon, int a);
    void FUN_004b7c00(Class_0073d150 *weapon, int a);
    void FUN_004b7c30(int a);
    void FUN_004b5870(int a);           // 343
    void FUN_004a9160(int *cursors);    // 350: what a click on each kind of thing does
    void FUN_004a7db0();                // 355
    void FUN_004a7e20(Class_00733b90 *part, int b);     // 360, ChangePlayer
    void FUN_004a8980();                // 365: the action asked for taken up
    void FUN_004a8f40();                // 366: stopped, as its script is
    void FUN_004b52d0(int on);          // 367: bit 0x800000 of +4 cleared or set

    // Its other functions
    void FUN_004a8a40();                // actions 2 to 12 taken up
    void FUN_004a8fc0(BYTE angle, WORD height);     // turned to an angle where it is
    void FUN_004a9070(BYTE angle);
    int FUN_004a90d0();                 // a tick of its move: whether it still moves
    void FUN_004a9150();                // the bit 0x200000 of +4 cleared
    int FUN_004a9330();                 // on the ground: a tick of the step, and the next
    void FUN_004a96c0();
    int FUN_004acf50();                 // the kinds 0x18 and 0x20: the same
    void FUN_004ad420();
    int FUN_004b1e30();                 // the kind 0x28: both
    void FUN_004b2800(int x, int y, int z, BYTE angle, BYTE flags, int speed);
                                        // the destination set
    void FUN_004b29a0(int *x, int *y, int *z, BYTE *angle);     // the destination made the
                                        // tile it's in, or steps to
    int FUN_004b2a90(int *x, int *y, int *z, BYTE *angle);  // that tile
    int FUN_004b2c10(int x, int y, int z);  // whether it steps to that one
    int FUN_004b5210(int index);        // whether a place in its route is taken up
    Class_0072d8d4 *FUN_004b5770(int index);    // a weapon, by number
    int FUN_004b57f0(Class_0073d150 *weapon);   // and its number
    Class_0073d150 *FUN_004b58f0();     // its +0x194
    void FUN_004b34c0(Class_0073d150 **slot, int a, int b, int c, int d, int e);

    // Its tile
    int tile_x() { return field_28.field_0 >> 8; }
    int tile_y() { return field_28.field_2 >> 8; }
    int layer() { return field_28.field_4 >> 13; }
    // Whether it flies and is down: not moving, and no route
    int is_down()
    {
        return flies() && !IsMoving() && !field_138;
    }

    BYTE field_11c;                     // the destination: x, y in tiles
    BYTE field_11d;
    WORD field_11e;                     // bits 0 and 1 its layer (a flying one's height), 2
                                        // and 3 and 8 and 9 0x4b2800's flags, 4 to 7 the
                                        // angle to end at (its high bits; 0xf none), 11 no
                                        // speed given, 12 to 15 the speed
    WORD field_120;                     // the height to end at (0x4a8fc0)
    BYTE unknown_122[0x128 - 0x122];
    __int64 field_128;                  // the way it goes: its low 3 bits a DAT_0073a8b8's
    __int64 field_130;
    unsigned __int64 field_138;         // the route: how much of it is left
    Class_00732c54 field_140;
    BYTE field_154;
    BYTE field_155;
    WORD field_156;
    WORD field_158;
    BYTE field_15a;
    WORD field_15c;
    WORD field_15e;
    WORD field_160;                     // 1: it can start at once (0x4b2800)
    WORD field_162;                     // the position it was put at: x, y, and the height
    WORD field_164;                     // in its layer
    WORD field_166;
    signed char field_168;              // -1: none
    BYTE field_169;                     // the angle it was put at
    BYTE field_16a;
    BYTE field_16b;
    WORD field_16c;
    WORD field_16e;
    WORD field_170;
    BYTE field_172;
    BYTE field_173;
    BYTE field_174;
    signed char field_175;              // its roll (+0x30) as it turns
    BYTE field_176;
    BYTE field_177;
    BYTE field_178;
    BYTE field_179;
    Class_0073d150 *field_17c[2];       // objects that go with it (0x4b34c0 sets them)
    Class_0073d150 *field_184[2];
    short field_18c;                    // how high its top is, a mount's with it
    signed char field_18e;              // ticks to wait in state 6
    int field_190;
    Class_00730aec *field_194;          // an object, held (slot 137)
};

// A vehicle of the kind 0x8c00101 (0x1d8 bytes; constructor 0x531f70)
class Class_00735bc4 : public Class_00732688 {
public:
    void FUN_00533de0(int id, int count);   // ammunition put in; the entry isn't used

    int field_198;                      // its ammunition; its values' +0xd0 the most
    BYTE unknown_19c[0x1d8 - 0x19c];
};

#endif
