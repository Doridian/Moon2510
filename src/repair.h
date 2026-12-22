// The vehicles that repair, capture and paint (Class_007355e0), and the part
// they do it with
#ifndef E2150_REPAIR_H
#define E2150_REPAIR_H

#include "objects.h"
#include "vehicle.h"

// The part, held at a vehicle's +0x198 (0x78 bytes; constructor 0x52e2e0):
// the kind 0x202. The bits of its values' +0x4c are what it can do.
class Class_00735148 : public Class_0072f50c {
public:
    static const Vftable vftable;

    Class_00735148 *FUN_0052e2e0();     // the constructor
    // Its own functions in the base's slots
    Class_00735148 *FUN_0052e350(unsigned flags);   // 3: the deleting destructor
    int FUN_0052e380(Class_0073d078 *stream);   // 1: read
    int FUN_0052e3e0(Class_0073d078 *stream);   // 2: written
    int FUN_0052e450(int a);            // 40: its turn back carried on
    int FUN_0052e300();                 // 228 to 232: bits 0 to 4 of those values
    int FUN_0052e310();
    int FUN_0052e320();
    int FUN_0052e330();
    int LS_0052ee80();                  // LS 244 and 245: bits 6 and 7
    int LS_0052ee90();
    int FUN_0052e340();

    // The third animation's frames, run from one of its values to the next
    void FUN_0052e490();                // 0x78 to 0x7c
    void FUN_0052e4d0();                // 0x80 to 0x84
    void FUN_0052e510();                // 0x88 to 0x8c, either way
    void FUN_0052e560();                // 0x90 to 0x94
    void FUN_0052e5b0();                // 0x98 to 0x9c
    void FUN_0052e600();                // 0xa0 to 0xa4, either way
    void FUN_0052e660();                // 0xa8 to 0xac
    void FUN_0052e6b0();                // 0xb0 to 0xb4
    void FUN_0052e700();                // 0xb8 to 0xbc, either way
    int FUN_0052e760();                 // the next one: 0 at the end
    int FUN_0052e7b0(int heading);      // whether it can turn to a heading
    int FUN_0052e800(int heading);      // turned to one: 1 once it's there
    void FUN_0052e850();                // it turns back to its middle

    int field_68;                       // how many frames are left
    signed char field_6c;               // 1 or -1: which way they go
    BYTE field_6d;                      // bit 0: it turns back
};

// A vehicle with one (0x1c0 bytes; constructor 0x52e880): the actions 19 to
// 22, the states 42 to 53
class Class_007355e0 : public Class_00732688 {
public:
    static const Vftable vftable;

    Class_007355e0 *FUN_0052e880();     // the constructor
    // Its own functions in the base's slots
    Class_007355e0 *FUN_0052e8f0(unsigned flags);   // 3: the deleting destructor
    int FUN_0052e980(Class_0073d078 *stream);   // 1: read
    int FUN_0052eaf0(Class_0073d078 *stream);   // 2: written
    void FUN_0052ece0();                // 8: its part found, its colour its player's
    void FUN_0052ec20();                // 14 and 15: let go of by a level
    void FUN_0052ec70(Class_0073a940 *level);
    void FUN_00530cc0(Class_0073d150 *object);  // 197 to 200: the actions 19 to 22
    void FUN_00530d00(Class_0073d150 *object);
    void FUN_00530d40(Class_0073d150 *object, WORD color);
    void FUN_00530d80(Class_0073d150 *object);
    int FUN_00530dc0();                 // 201 to 204: whether it does it
    int FUN_00530e20();
    int FUN_00530e80();
    int FUN_00530ee0();
    int FUN_00530f40();                 // 205 to 210: what its part can do
    int FUN_00530f70();
    int FUN_00530fa0();
    int FUN_00530fd0();
    int FUN_00531000();
    int FUN_00531030();
    int FUN_00531060(Class_0072b6fc *object);   // 211 to 214: whether it can do it to an
    int FUN_00531160(Class_0072b6fc *object);   // object: repair a friend's, capture a
    int FUN_00531280(Class_0072b6fc *object);   // disabled one, paint, and better a
    int FUN_00531330(Class_0072b6fc *object);   // friend's
    int FUN_00531410(Class_0072b6fc *object);   // 215 and 216: whether it can from where it
    int FUN_005314a0(Class_0072b6fc *object, int x, int y, int z);  // is, and from a tile
    int FUN_00531520(Class_0072b6fc *object);   // 217 to 219: the tile to do it from
    int FUN_00531670(Class_0072b6fc *object);
    int FUN_005316a0(Class_0072b6fc *object);
    int FUN_005316d0(int color);        // 220: the player's number to paint with
    void FUN_00531750(int off);         // 221 to 223: bits 0 to 2 of +0x19c
    void FUN_005317a0(int off);
    void FUN_005317f0(int off);
    int LS_00531d20();                  // LS 244 and 245: what its part can do
    int LS_00531d50();
    void FUN_00530950(Class_00731024 *commands);    // 361: its script's commands added, those
                                        // its part can do
    int LS_005317d0(int command);       // LS 396: whether it has one of them
    void FUN_0052ede0(int *cursors);    // 350: what a click on each kind of thing does
    void FUN_0052ee40(Class_00733b90 *part, int b);     // 360, ChangePlayer
    void FUN_0052fea0();                // 365: the action asked for taken up
    void FUN_00530900();                // 366: stopped, as its script is

    // Its other functions
    void FUN_0052ed10();                // its part found: on it, or on one of its weapons
    void FUN_0052fef0();                // the actions 19 to 22 taken up
    int FUN_0052ee90();                 // 364: a tick of its action
    void FUN_00530850(int done);        // what it does ended

    // Whether it's in a state all four are in
    __forceinline int is_working()
    {
        return field_f8 == 42 || field_f8 == 43 || field_f8 == 44 || field_f8 == 45
            || field_f8 == 46;
    }
    __forceinline int is_ending() { return field_f8 == 51 || field_f8 == 52; }
    // Whether its part is out: the states 46 to 52
    __forceinline int is_out()
    {
        return field_f8 == 46 || field_f8 == 47 || field_f8 == 48 || field_f8 == 49
            || field_f8 == 50 || field_f8 == 51 || field_f8 == 52;
    }
    int has_object();
    int reaches(Class_0072b6fc *object);
    int captures(Class_0072b6fc *object);
    void follow(Class_0072b6fc *object);
    void draw_in();
    void better(Class_0072b6fc *object);
    void take_up(Class_0073d150 *object, BYTE what);
    void refuse();

    Class_00735148 *field_198;          // its part, held
    BYTE field_19c;                     // what it betters: bit 0 weapons, 1 the chassis, 2
                                        // the shield
    Class_0073d150 *field_1a0;          // the object it works on, held
    BYTE field_1a4;                     // which of the four it does, 1 to 4, 0 none
    short field_1a6;
    BYTE field_1a8;                     // the player's number to paint with
    Type_004127b0 field_1aa;
    BYTE field_1b0;
    BYTE field_1b1;
    int field_1b4;
    int field_1b8;
    BYTE unknown_1bc[4];
};

#endif
