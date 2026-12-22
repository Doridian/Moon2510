// The vehicles that build (Class_0072d2e4): put down buildings, and change
// the ground, along a list of points
#ifndef E2150_BUILDER_H
#define E2150_BUILDER_H

#include "vehicle.h"
#include "array.h"
#include "effects.h"

// What its second array holds: a tile's corner, and the height it's to have
// (0x10 bytes)
struct Type_0044c530 {
    Type_0044c530()
    {
        field_0 = field_1 = 0;
        field_2 = 0;
        field_3 = 0;
        field_4 = field_8 = 0;
        field_c = 0;
    }
    Type_0044c530(BYTE x, BYTE y, BYTE kind)
    {
        field_0 = x;
        field_1 = y;
        field_2 = kind;
        field_3 = 0;
        field_4 = field_8 = 0;
        field_c = 0;
    }
    Type_0044c530 *FUN_00446fc0();      // the same, out of line

    BYTE field_0;                       // x and
    BYTE field_1;                       // y, in tiles
    BYTE field_2;                       // its kind: up to 5 by the ground about the tiles
    BYTE field_3;                       // what a step changes, a signed byte
    int field_4;                        // how much higher it's to be
    int field_8;
    int field_c;                        // the height it's to have
};

// That array (0x14 bytes; vtable 0x72d8b0)
class Class_0072d8b0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0044c290(Class_0073d078 *stream);   // read, and
    virtual int FUN_0044c400(Class_0073d078 *stream);   // written: 1
    virtual Class_0072d8b0 *FUN_0044c720(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release: its room
    // given back at 0
    void FUN_0044c530(int size, int grow, int release);

    static const Vftable vftable;

    typedef Type_0044c530 Element;

    Type_0044c530 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A builder's parameters, what its code reads of them (+0x10's). The pairs
// from +0xf4 are the first and last frames of its mesh's third animation,
// by its work: for the works 1 and 2, 7 to 9, and 3 and 4; three each, as it
// starts, goes on and ends
struct Type_0043bf80 {
    BYTE unknown_00[0xc8];
    int field_c8;                       // an entry: a kind with 0x10101 sets its +0x1b8
    BYTE unknown_cc[4];
    int field_d0;                       // an entry: what its commands 0x21 and 0x22 build
    int field_d4;                       // the look of the tunnels it digs, the first of four
    unsigned field_d8;                  // whether it can do what its command 0x24 asks (0x44c040)
    int field_dc;                       // how much a step of the work 4 levels, in 256ths
    int field_e0;                       // how much a step changes a corner by
    unsigned field_e4;                  // and 0x27 and 0x28
    int field_e8;                       // which way it faces a building, a bridge, a tile
    int field_ec;                       // or what it digs, off its heading;
    int field_f0;                       // which way it faces a tile it changes, off its heading
    int field_f4;
    int field_f8;
    int field_fc;
    int field_100;
    int field_104;
    int field_108;
    int field_10c;
    int field_110;
    int field_114;
    int field_118;
    int field_11c;
    int field_120;
    int field_124;
    int field_128;
    int field_12c;
    int field_130;
    int field_134;
    int field_138;
    BYTE unknown_13c[4];
    int field_140;                      // the effect its two slots 0x24 and 0x25 have, or -1
};

// A vehicle that builds (0x238 bytes; constructor 0x43a0d0)
class Class_0072d2e4 : public Class_00732688 {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots
    int FUN_0043a750(Class_0073d078 *stream);   // 1 and 2: read, written
    int FUN_0043ab20(Class_0073d078 *stream);
    int FUN_0043a340(int entry) ;       // 6: made from a parameter entry
    void FUN_0043a3b0();                // 14 and 15: let go of by a level
    void FUN_0043a540(Class_0073a940 *level);
    void FUN_0043a730(int a);           // 16
    void FUN_0043ae70(int *cursors);    // 350
    void FUN_0043ae80(Class_00733b90 *part, int b);     // 360, ChangePlayer
    void FUN_0043aed0();                // 355
    void FUN_0043af70();                // 356
    void FUN_0043b860();                // 365: the action asked for taken up
    void FUN_0043bf60();                // 366: stopped
    void FUN_0044a5e0();                // 270 and 271: the actions 0x19 and 0x1a
    void FUN_0044a610();
    int FUN_0044a640();                 // 272: whether it's at work
    void FUN_0044a6b0(int x, int y, int z, int facing, int entry);  // 273: a building to
                                        // put at a tile
    void FUN_0044a880(int work);        // 274: a work to do, 2 to 9
    int FUN_0044a8d0();                 // 275: which
    int FUN_0044a900();                 // 276: slot 277 for the tile it's on
    int FUN_0044a960(int x, int y, int z);  // 277: whether it can do it from a tile
    int FUN_0044aee0();                 // 279 and 280
    int FUN_0044af10();
    int FUN_0044af60(int x, int y, int z, int to_x, int to_y, int to_z);  // 281: the points
                                        // from one to another added
    int FUN_0044b8a0(int x, int y, int z);  // 282: a point added to its list
    int FUN_0044bab0(int x, int y, int z);  // 283: whether it's one that can be
    void FUN_0044bbd0();                // 284: the list and the rest cleared, the work kept
    int FUN_0044bc10();                 // 285 to 287: the point it's at in the list, or the
    int FUN_0044bd10();                 // tile it's on
    int FUN_0044be10();
    int FUN_0044bec0();                 // 288: whether there's a point left
    int FUN_0044bf60();                 // 289: on to the next

    void LS_0044c040(Class_00731024 *commands);     // 395: the script's commands that it can be
    int LS_0044c3d0(int command);       // given added; 396: whether one is (src/unitcommands.cpp)

    // Its other functions
    Class_0072d2e4 *FUN_0043a0d0();     // the constructor
    Class_0072d2e4 *FUN_0043a1b0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0043afb0();                 // slot 368: a tick of its action
    int FUN_0044aa20();                 // slot 278: the tile to go to for its work, its x
    int FUN_0043c4c0();                 // whether its work can begin
    BYTE FUN_0043cbb0();                // begun: 0 it can't be, 1 not yet, 2 it is
    int FUN_0043e0b0();                 // a tick of it: 0 once it's done
    int FUN_0043fda0(int index, Type_004127b0 *out);    // where to stand for a point
    int FUN_00449f80(Class_0072cd10 *list);     // the points left copied: 0 for none
    void FUN_0043b8b0();                // the actions 0x19 and 0x1a taken up
    void FUN_0043bce0(int all);         // its work stopped, and with all forgotten
    void FUN_0043bf80();                // the frames as its work starts,
    void FUN_0043c0d0();                // as it goes on,
    void FUN_0043c240();                // and as it ends
    int FUN_0043f570(int x, int y, int z);  // whether a tile is beside the point it's at
    void FUN_0043f8a0();                // the ground it was changing shown
    void FUN_0043fa50(Class_0072cd10 *list, int x, int y, int z, int to_x, int to_y, int to_z);
                                        // the points from one to another listed
    int FUN_0043ff80();                 // whether there's a point left, from the one it's at on
    int FUN_00440040();                 // its points done, the tiles between them flattened
    int FUN_004473e0(WORD command);     // the price of what a command builds
    int FUN_00447450(int x, int y, int z, int to_x, int to_y, int to_z);    // 0x44af60's for
    int FUN_00449280(int x, int y, int z, int to_x, int to_y, int to_z);    // the works 5, 6
    int FUN_00449f50();                 // 0 if what it works on, held for a work of type 1, has bit 2 clear
    int FUN_0044a2c0(Type_004127b0 *out);   // the point it's at in the list
    void FUN_0044a350();                // its two effects made
    int FUN_004443b0(int index, Type_004127b0 *out);    // where to stand for a point in the
                                        // tunnels
    int FUN_00445300(int x, int y, int layer);  // whether a tile isn't too steep as it's to be
    int FUN_00445480(int x, int y, int layer, Type_004127b0 *out);  // where to stand for a tile
    int FUN_00444750(int work, Type_004127b0 *out, int distance);   // where to stand for the
                                        // first of its points
    void FUN_00445d20();                // the corners to change at it listed in its second array
    void FUN_00445750();                // a way made off the tile it's on, if it has none
    void FUN_00446fe0();                // its second array's heights set

    Type_0043bf80 *values() { return (Type_0043bf80 *)field_10; }

    // The point it's at, by index; -1 none
    __forceinline int current()
    {
        if (field_198 == 2 || field_198 == 3 || field_198 == 4 || field_198 == 9)
            return 0;
        if (field_198 == 5 || field_198 == 6 || field_198 == 7 || field_198 == 8) {
            if (field_224 != -1)
                return field_224;
        }
        return -1;
    }

    WORD field_198;                     // its work: 0 none, 1 a building, 2 to 9 the ground
    Class_00730aec *field_19c;          // the building to put down, made, held;
    Class_00730aec *field_1a0;          // and the one its entry's +0xac names, or the same
    BYTE field_1a4;                     // where: x, y and z in tiles, and the facing (its
    BYTE field_1a5;                     // high bits)
    BYTE field_1a6;
    BYTE field_1a7;
    BYTE field_1a8;                     // the tile it's changing with the works 5 and 6:
    BYTE field_1a9;                     // x, y
    BYTE field_1aa;
    BYTE field_1ab;
    int field_1ac;                      // frames left of the animation
    signed char field_1b0;              // and the way it goes, 1 or -1
    int field_1b4;                      // -1: none
    BYTE field_1b8;                     // its values' +0xc8 has the kind 0x10101
    Class_0072cd10 field_1bc;           // the points, in tiles; the third word whether one
                                        // is any good
    Type_004127b0 field_1d0;            // the last point it did,
    Type_004127b0 field_1d6;            // and the one before
    Class_0072d8b0 field_1dc;
    Class_00730aec *field_1f0;          // held
    Class_00730aec *field_1f4;
    int field_1f8;
    int field_1fc;
    int field_200;
    int field_204;                      // with either, the works 5 and 6 are at +0x1a8
    int field_208;
    int field_20c;
    int field_210;
    Type_006ffa90 field_214;            // the tiles the works 5 and 6 change
    int field_224;                      // the point it's at, by index; -1 none
    int field_228;
    BYTE field_22c;
    BYTE field_22d;
    Class_007367d0 *field_230[2];       // the effects at its slots 0x24 and 0x25, held
};

#endif
