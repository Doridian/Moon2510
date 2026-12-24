// The vehicles: Class_00732688 and the six classes deriving from it
// (0x43a0d0, 0x459380, 0x498c60, 0x52e880, 0x531f70 and 0x54c4f0 make
// them). A vehicle has a destination and an angle to end at, a route to it
// and the step it's in, and what its script asks it for is an action from 2
// to 12 (Type_00535210, src/unit.h).
#ifndef E2150_VEHICLE_H
#define E2150_VEHICLE_H

#include "unit.h"
#include "array.h"
#include "region.h"

class Class_0072c744;
class Class_0072d8d4;

// The eight ways out of a tile, by number: the step in x and y, the angle
struct Type_0073a8b8 {
    signed char field_0;
    signed char field_1;
    BYTE field_2;
};
extern "C" const Type_0073a8b8 DAT_0073a8b8[8];

// A tile one step on, by the way's number
static __forceinline void step(int &x, int &y, int way)
{
    if (DAT_0073a8b8[way].field_0 > 0)
        ++x;
    if (DAT_0073a8b8[way].field_0 < 0)
        --x;
    if (DAT_0073a8b8[way].field_1 > 0)
        ++y;
    if (DAT_0073a8b8[way].field_1 < 0)
        --y;
}

// What stands on a tile, in a layer
static __forceinline int occupant(int x, int y, int layer)
{
    return DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7;
}

static __forceinline void set_occupant(int x, int y, int layer, DWORD what)
{
    DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~(7 << (layer * 3 + 12)) | what << (layer * 3 + 12);
}

// The kind of ground of a tile (0 to 15): in the tunnels, 0 where there's one
// and 15 where there isn't
static inline int ground(DWORD cell, int layer)
{
    return layer ? (cell >> (layer + 18) & 1 ? 0 : 15) : cell & 15;
}

// A route's flags, below its number of steps (the top 5 bits)
const unsigned __int64 ROUTE_ENDS = (unsigned __int64)0x2000000 << 32;      // that's all of it
const unsigned __int64 ROUTE_REGIONS = (unsigned __int64)0x4000000 << 32;   // into another region

// Which of a vehicle's speeds a kind of ground takes: 0xff for none
extern "C" const BYTE DAT_00745d08[16];

// The kinds of ground a vehicle can stand on, by bit: on wheels and tracks,
// and afloat
extern "C" int DAT_0073a890;
extern "C" WORD DAT_0073a894;

// By tile: the heights that are taken in the air, a bit each of 15
extern "C" WORD DAT_007e80a0[256][256];

// By tile: the height the terrain has there
extern "C" WORD DAT_007c00a0[256][256];

// A tile's number in DAT_007e00a0 (src/array.h)
static __forceinline int top_half(int x, int y)
{
    return DAT_007e00a0[y][x / 2] >> (BYTE)(x % 2 ? 0 : 4) & 15;
}

// What the search for a route (0x564e10) is given: a unit's speeds, by the
// kinds of ground, each as it is and three times (0x4c3840 fills them in; not
// known by name)
struct Type_00564e10 {
    WORD field_0;
    WORD field_2;
    WORD field_4;                       // three times field_0
    WORD field_6;                       // three times field_2
    WORD field_8;
    WORD field_a;                       // field_0 again
    WORD field_c;
    WORD field_e;                       // field_2 again
    WORD field_10;
    WORD field_12;
    WORD field_14;                      // three times field_10
    WORD field_16;
    WORD field_18;
    WORD field_1a;
    WORD field_1c;
    WORD field_1e;
};

// The route from a tile to another: the number of steps in its top 5 bits,
// the ways from the lowest, 3 bits each. kind: its lowest bit is the regions'
// (DAT_0089c8a0); 0x4c3840 gives 0, 1 or 2. (Not decompiled.)
extern "C" unsigned __int64 __stdcall FUN_00564e10(int x, int y, int layer, int to_x, int to_y,
                                                   int to_layer, int kind,
                                                   const Type_00564e10 *speeds, const WORD *limits,
                                                   Class_00732c54 *regions);

// A vehicle (0x198 bytes; constructor 0x4a59b0). The slots are written by
// tools/vtable.py (00732688 0073619c).
class Class_00732688 : public Class_0073619c {
public:
    virtual void FUN_004b32c0(Type_004127b0 *position, BYTE *facing, Class_00733b90 *part);
    virtual void LS_004b3bc0(Type_004127b0 *position, BYTE *facing);    // put at a position
                                        // in the air
    virtual int FUN_004b2d20(const Type_004127b0 *position);

    // Its own functions in the base's slots
    int FUN_004a5ca0(int entry);        // 6: made from a parameter entry
    void FUN_004a5ff0();                // 5: the base's
    void FUN_004a6000(int a);           // 16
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
    void LS_004b6820(Class_0073d150 *object);   // Lost Souls' in that slot (111 there)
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
    void FUN_004b3290(Class_0073d150 *building, int in); // 329
    void FUN_004b2c90(Type_004127b0 *position, BYTE *facing);   // 336: the middle of the
                                        // tile it's in, or steps to
    void FUN_004b7b80();                // 337 to 342: its script's events 0 to 5
    void FUN_004b7b90(Class_0073d150 *weapon);
    void FUN_004b7bb0(Class_0073d150 *weapon);
    int FUN_004b7bd0(Class_0073d150 *weapon, Class_0073d150 *target);    // 1 if the script keeps it from shooting
    void FUN_004b7c00(Class_0073d150 *weapon, int a);
    void FUN_004b7c30(int a);
    void FUN_004b5870(Class_00730aec *weapon);  // 343
    void FUN_004a9160(int *cursors);    // 350: what a click on each kind of thing does
    void FUN_004a7db0();                // 355
    int LS_004b3d40();                  // 363: a tick of its fall, 1 if it isn't falling; the
                                        // first game's is empty
    void FUN_004a7e20(Class_00733b90 *part, int b);     // 360, ChangePlayer
    void FUN_004a8980();                // 365: the action asked for taken up
    void FUN_004a8f40();                // 366: stopped, as its script is
    void FUN_004b52d0(int on);          // 367: bit 0x800000 of +4 cleared or set

    // Its other functions
    int LS_004b70a0();                  // LS 124: whether it's on the ground
    int LS_004b7150();                  // LS 126: bit 8 of its values' +0x98
    int LS_004b78e0(int weapon);        // LS 139: whether a weapon has bit 0x100 of +0x72,
                                        // or any of them for -1
    Class_0073d150 *FUN_004b6ce0();     // 135: +0xd0
    int LS_004b84b0();                  // LS 155 to 157: x, y and the layer of what
    int LS_004b84e0();                  // LS_004b8410 found last
    int LS_004b8510();
    // A place to go to from x, y within as many steps: how many it takes, 0x7fffffff if
    // there's none; the way it goes first left in x and y
    int FUN_004b4c30(int left, __int64 ways, int *x, int *y, int strict);
    int LS_004b2800();                  // whether it can start at once (+0x160)
    void LS_004b2930(int x, int y, int size);   // the heights its route has taken, from a tile
                                        // on, given back, and no more of it left than two steps
    void LS_004b4030();                 // the kind 2: its rotor turning at once
    void LS_004b4050();                 // and a tick of it
    void FUN_004b2fc0(Class_0072b6fc *building, const Type_004127b0 *position);
                                        // sent on to a position, if it was sent to the building
                                        // or to one of those with it
    static const Vftable vftable;
    Class_00732688 *FUN_004a59b0();     // the constructor
    void FUN_004a5b60();                // the destructor
    Class_00732688 *FUN_004a5a10(unsigned flags);   // slot 3, the deleting destructor
    int FUN_004a6ff0(Class_0073d078 *stream);   // slots 1 and 2: read, written
    int FUN_004a7400(Class_0073d078 *stream);
    void FUN_004a7810();                // slot 322
    __forceinline void take_route(int x, int y);
    __forceinline int cut_route();
    int FUN_004a7ef0();                 // slot 364: a tick of its action
    __forceinline int shares_air();
    __forceinline void drop();
    void FUN_004a8a40();                // actions 2 to 12 taken up
    void FUN_004a8fc0(BYTE angle, WORD height);     // turned to an angle where it is
    void FUN_004a9070(BYTE angle);
    int FUN_004a90d0();                 // a tick of its move: whether it still moves
    void FUN_004a9150();                // the bit 0x200000 of +4 cleared
    int FUN_004a9330();                 // on the ground: a tick of the step, and the next
    int FUN_004a96c0();                 // whether there's one
    int FUN_004acf50();                 // the kinds 0x18 and 0x20: the same
    int FUN_004ad420();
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
    int FUN_004a5ce0(int x, int y, int z, BYTE facing, int flags);  // slot 13: put on a tile
    void FUN_004b21d0(int kind, int x, int y, int layer, int height);   // slot 326: what
                                        // stands on a tile (3 bits), and how high it is
    WORD FUN_004b50c0(int ground, int x, int y, int layer); // its speed on a kind of ground
    void FUN_004b37c0(int ground, int x, int y, int layer); // a mark left on kinds 1 and 3
    void FUN_004b22f0(int on, int x, int y, int from, int to, int size);    // heights at a
                                        // tile taken or given back
    WORD FUN_004b23e0(WORD heights, WORD taken, BYTE *flags, int size);     // the heights a
    WORD FUN_004b25c0(WORD heights, WORD taken, int up, int size, int climb);   // vehicle can
    WORD FUN_004b26f0(WORD from, WORD through, WORD to);                    // go to
    int FUN_004b1b70(int x, int y, int *height);    // flying on the spot: 8 or an error, or
                                        // how far to go up or down, over a tile
    int FUN_004aab10(int x, int y, int layer, int next);    // the way to go on from a tile:
                                        // 0 to 7; negative, ticks to wait, or 0x80000000
                                        // there, 0x80000001 can't
    int FUN_004ae810(int x, int y, int *height, int *after, int next);  // the same in the air,
                                        // with the height to fly at there and after
    // One in the way at a tile told to make room (way 8: the one below, 9: above): 0 or
    // more, negated, the ticks till it has; the route it mustn't get in the way of
    int FUN_004b38f0(int x, int y, int layer, int way, int steps, unsigned __int64 route);
    // How soon it could itself, and by which way (+0x15a), those in its own way included; -1
    // if it can't
    __forceinline int stands_at(int x, int y);
    __forceinline void leave_route(int x, int y, int size);
    int FUN_004b3c20(int steps, unsigned __int64 route, int up);
    int FUN_004b4190(int ticks, int way);   // and it does
    int FUN_004aa490(int count, int *ways); // the ticks till it's free to go, and those that the
                                        // steps after take
    // Whether nothing on it has to be folded or put back before it goes
    int is_free()
    {
        return field_16c == 0 && field_16e == 0 && field_172 == 0 && field_174 == 0
            && !(field_4 & 0x2000);
    }
    // The same for one that flies, where some kinds' don't matter
    int is_free_in_air()
    {
        return field_16c == 0 && field_16e == 0 && (field_172 == 0 || (field_10[38] & 7) == 3)
            && (field_174 == 0 || (field_10[38] & 7) == 2) && field_170 == 0 && field_173 == 0;
    }
    // A step along a curve: where it is after a part of it
    void follow_curve();
    __forceinline void roll_on(int before);
    __forceinline void drop_waiting();
    void FUN_004b34c0(Class_0073d150 **slot, int a, int b, int c, int d, int e);

    // Its tile
    int tile_x() { return high_byte(field_24.field_0); }
    int tile_y() { return high_byte(field_24.field_2); }
    int layer() { return field_24.field_4 >> 13; }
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

// A vehicle of the kind 0x8c00101 (0x1d8 bytes; constructor 0x531f70): it
// lays its ammunition on the ground, an object of the kind 0x801 each time
// (src/minelayer.cpp), where it's told to or over a whole area, tile by tile
class Class_00735bc4 : public Class_00732688 {
public:
    static const Vftable vftable;

    Class_00735bc4 *FUN_00531f70();     // the constructor
    // Its own functions in the base's slots
    Class_00735bc4 *FUN_00532000(unsigned flags);   // 3: the deleting destructor
    int FUN_00532060(int entry);        // 6: made from a parameter entry
    int FUN_005320b0(Class_0073d078 *stream);   // 1: read
    int FUN_005321a0(Class_0073d078 *stream);   // 2: written
    void FUN_005322b0(Class_00733b90 *part, int b);     // 360, ChangePlayer
    int FUN_005323b0();                 // 364: a tick of its action
    void FUN_005326d0();                // 365: the action asked for taken up
    void FUN_005328f0();                // 366: stopped, as its script is
    int FUN_005329b0();                 // 363: every 12th time, it looks around it
    void FUN_00532ca0();                // 354: what's laid around it seen by its players
    WORD FUN_00533da0();                // 58 and 59: its ammunition with its weapons',
    WORD FUN_00533dc0();                // and the most
    void FUN_005342f0();                // 157 to 160: told to lay, whether it lays,
    int FUN_00534320();                 // whether it has any to, and how many
    int FUN_00534370();
    int FUN_005343a0();
    int FUN_005343e0(int x, int y, int z);  // 161: whether it can lay at a tile
    int FUN_00534460(int x, int y, int z, int to_x, int to_y, int to_z);    // 162 to 164: an
    int FUN_00534520(int x, int y, int z, int to_x, int to_y, int to_z);    // area to cover, in
    int FUN_005345e0(int x, int y, int z, int to_x, int to_y, int to_z);    // the ways 1 to 3
    int FUN_005346a0(int x, int y, int z, int to_x, int to_y, int to_z);    // 165: a line
    int FUN_00534b20(int x, int y, int z);  // 166: one more tile
    void FUN_00534e50();                // 167: nothing left to do
    int FUN_00534eb0();                 // 168: whether there is something
    int FUN_00534ee0();                 // 169 to 171: the tile to lay at next
    int FUN_00534f40();
    int FUN_00534fb0();
    int FUN_00535020();                 // 172: on to the one after
    int FUN_005350b0();                 // 173 to 177: in the ways 1 to 3, 1, 2, 3 and 4
    int FUN_005350f0();
    int FUN_00535120();
    int FUN_00535150();
    int FUN_00535180();

    // Its other functions
    void FUN_005327a0();                // action 13 taken up: it starts to lay
    void FUN_005329e0();                // what's laid in front of it hit
    int FUN_00532f50(WORD x, WORD y, WORD z, WORD to_x, WORD to_y, WORD to_z, int way);
                                        // an area set, and its first tile found
    int FUN_00533200();                 // the next tile: 1, row by row
    int FUN_00533480();                 // 2, every other one of each row
    int FUN_00533880();                 // 3, by chance, at most four on
    int FUN_00533b50();                 // 4, the next in the list
    int FUN_00533bf0(int x, int y, int z);  // whether it can lay at a tile
    void FUN_00533de0(int id, int count);   // ammunition put in; the entry isn't used
    int FUN_00533e00(Class_0072cd10 *points);   // the list copied out, in the way 4
    int FUN_00534050(Type_004127b0 *point);     // the next tile, in the way 4
    int FUN_005340a0(Type_004127b0 *point, int *direction); // and in the others
    void FUN_00534100();                // two effects, at its mesh's slots 36 and 37

    // The mesh's third animation back from the tile, frame by frame
    __forceinline void raise()
    {
        if (field_10[0xe0 / 4] > field_10[0xdc / 4]) {
            field_1a8 = 1;
            field_1a4 = field_10[0xe0 / 4] - field_34[2];
        } else {
            field_1a8 = -1;
            field_1a4 = field_34[2] - field_10[0xe0 / 4];
        }
    }

    int field_198;                      // its ammunition; its values' +0xd0 the most
    int field_19c;                      // the way it goes from tile to tile (1 to 3 over an
                                        // area, 4 a list), 0 none
    int field_1a0;                      // how many times until it looks around it
    int field_1a4;                      // how many frames are left, and which way they go
    int field_1a8;
    Type_004127b0 field_1ac;            // the area, in tiles: its least and its greatest x
    Type_004127b0 field_1b2;            // and y
    Type_004127b0 field_1b8;            // the tile to lay at next
    BYTE field_1be;                     // which way it goes on: along the rows from the left
                                        // (0, 1) or the right (2, 3), or along the columns
                                        // from the top (4, 5) or the bottom (6, 7); on down
                                        // or up, or to the right or the left
    Class_0072cd10 field_1c0;           // the list
};

// The heights its route has taken, from a tile, but for the first
__forceinline void Class_00732688::leave_route(int x, int y, int size)
{
    int left = 8;
    int ways = 0;
    unsigned __int64 route = field_138 >> 8;
    while (route) {
        step(x, y, (int)((unsigned __int64)field_128 >> ways) & 7);
        FUN_004b22f0(0, x, y, ((int)route & 15) - 1, ((int)(field_138 >> (left + 4)) & 15) - 1,
                     size);
        ways += 3;
        left += 8;
        route = field_138 >> left;
    }
    field_138 &= 0xff;
}

#endif
