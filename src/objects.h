// The small map objects (src/kinds.cpp has their kinds): two families on
// the map object. Class_0072f50c (kind 2) is on another object, and carries
// up to five itself; Class_0072eabc (kind 0x401) lasts a number of ticks.
#ifndef E2150_OBJECTS_H
#define E2150_OBJECTS_H

#include "unit.h"

class Class_0073a940;

class Class_0072f50c : public Class_00730aec {
public:
    virtual Class_00733b90 *FUN_0045e630();
    virtual int FUN_0045e810(Type_006ff9e0 *from, Type_006ff9e0 *to);    // turned towards
    virtual int FUN_0045e980();

    static const Vftable vftable;

    Class_0072f50c *FUN_0045dac0();     // the constructor
    void FUN_0045dba0();                // the destructor
    Class_0072f50c *FUN_0045db00(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045dc30(int entry);   // slot 6: made of an entry
    void FUN_0045dcc0(int a);           // slot 7
    void FUN_0045dd10();                // its place and angles on what it's on
    void FUN_0045dd90();                // slot 5: what's on it off it, and let go of
    void FUN_0045de50();                // slots 14 and 15
    void FUN_0045de90(Class_0073a940 *level);
    int FUN_0045df00(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045e070(Class_0073d078 *stream);   // slot 2: written
    Class_00730aec *FUN_0045e1a0(int a);    // slot 27: the first object on it
    int FUN_0045e1b0(Class_00730aec *object, int a, int b); // slot 28: put on it
    int FUN_0045e220(int a);            // slot 29: taken off it
    void FUN_0045e210(Class_00730aec *part, int b);    // slot 30: the same, by slot 29
    Class_00730aec *FUN_0045e280(int place);    // slot 33: one of the four more
    int FUN_0045e290(Class_00730aec *object, int place);    // slot 34: one of them put on it,
                                        // in the first place free with -1
    int FUN_0045e320(Class_00730aec *object, int place);    // slot 36: taken off
    int FUN_0045e3b0(int place);        // slot 35: the same by its place, all with -1
    void FUN_0045e480();                // slot 61
    void FUN_0045e4a0();                // slot 63
    BYTE FUN_0045e640();                // its heading, with what it's on's
    BYTE FUN_0045e660();                // the heading of what it's on
    BYTE FUN_0045e680(BYTE heading);    // the same with another for the last
    BYTE FUN_0045e6b0();
    Class_00730aec *FUN_0045e4c0(int a, int b);     // slot 66: what its entry says it leaves, there
    void FUN_0045e6e0(Class_00730aec *part, Type_004127b0 *position);    // slots 31 and 32: the
    void FUN_0045e740(Class_00730aec *part, BYTE *a, BYTE *b);   // place on it, and its angles
    int FUN_0045e770();                 // slot 39
    BYTE FUN_0045e790(Class_0073d150 *object);  // slot 17
    void FUN_0045e7b0();                // slot 19
    int FUN_0045e7d0(int a);            // slot 40
    WORD FUN_0045ea70();                // slot 58, the first object's
    WORD FUN_0045ea90();                // slot 59, likewise
    void FUN_0045eab0(int a);           // slot 20
    WORD FUN_0045eae0();                // slot 44, of field_58's

    Class_00730aec *field_3c;           // the objects on it, held
    Class_00730aec *field_40[4];
    Class_00730aec *field_50;           // the unit or building it's on, through what's
                                        // between (0x45dcc0)
    BYTE field_54;                      // how far it turns in a tick (0x45e980)
    BYTE field_55;
    BYTE field_56;                      // the middle of its turn
    BYTE field_57;                      // the heading it turns to
    BYTE field_58;                      // how far it can turn: 0x80 all round
    BYTE unknown_59[3];
    int field_5c;                       // whether it turns all round
    BYTE field_60;
    BYTE field_61;
    WORD field_62;                      // its place on what it's on
    WORD field_64;
    WORD field_66;
};

template <class T> class Held;

// One that has something of its own to do, step by step (kind 0x402)
class Class_0072e3d8 : public Class_0072f50c {
public:
    static const Vftable vftable;

    Class_0072e3d8 *FUN_0045bef0();     // the constructor
    Class_0072e3d8 *FUN_0045bf10(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045bf40(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045bf80(Class_0073d078 *stream);   // slot 2: written
    // An animation begun, by the frames its entry gives, and a tick of one:
    // 0 once it's over
    void FUN_0045bfc0();
    void FUN_0045c000();
    int FUN_0045c030();
    void FUN_0045c070();
    void FUN_0045c0b0();
    int FUN_0045c0e0();
    int FUN_0045c120();                 // slot 202: whether there's an object in the first
                                        // of the four places
    Held<Class_00730aec> FUN_0045c140();    // what's in it taken out, held,
    void FUN_0045c1c0(Class_00730aec *load);    // and put in

    int field_68;                       // the ticks left
};

class Class_0072eabc : public Class_007372b8 {
public:
    virtual int FUN_0045c430(int ticks);    // how long it lasts, set
    virtual int FUN_0049bd90_s328();

    static const Vftable vftable;

    Class_0072eabc *FUN_0045c2d0();     // the constructor
    void FUN_0045c320();                // the destructor
    Class_0072eabc *FUN_0045c2f0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045c330(unsigned entry);   // slot 6: made of an entry
    int FUN_0045c350(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045c3a0(Class_0073d078 *stream);   // slot 2: written
    int FUN_0045c400(int a);            // slot 40, a tick: 0 once its time is up

    int field_68;                       // the ticks left
    int field_6c;                       // of how many
};

// With a position more (kind 0x100401)
class Class_0072efe0 : public Class_0072eabc {
public:
    static const Vftable vftable;

    Class_0072efe0 *FUN_0045c450();     // the constructor
    void FUN_0045c4b0();                // the destructor
    Class_0072efe0 *FUN_0045c480(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045c4c0(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045c500(Class_0073d078 *stream);   // slot 2: written
    void FUN_0045c540(Type_004127b0 *position); // slot 321: its position more

    Type_004127b0 field_70;
};

// Between two others, held: seen while both are (vtable 0x73a350; a
// building's +0x26c, 0x42c0d0)
class Class_0073a350 : public Class_0072efe0 {
public:
    static const Vftable vftable;

    Class_0073a350 *FUN_0055b000();     // the constructor
    Class_0073a350 *FUN_0055b030(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0055b0c0(Class_0073d078 *stream);   // slot 1: read
    int FUN_0055b170(Class_0073d078 *stream);   // slot 2: written
    int FUN_0055b1c0(int a);            // slot 40, a tick: 1, its ticks over and over
    void FUN_0055b3f0();
    int FUN_0055b400(WORD bits);        // slot 304: whether players see both
    // From a building's place to another's, by their number: turned that way
    void FUN_0055b1e0(Class_0072c744 *to, Class_0072c744 *from, int slot);

    Class_007372b8 *field_78;
    Class_007372b8 *field_7c;
};

// The light between two objects (0x98 bytes, kind 0x2100401, from the pool
// 0x460b30): what Class_00738d7c builds with. Its position is one end, the
// position more the other.
class Class_0072c21c : public Class_0072efe0 {
public:
    static const Vftable vftable;

    Class_0072c21c *FUN_00416b80();     // the constructor
    Class_0072c21c *FUN_00416bd0(unsigned flags);   // slot 3, the deleting destructor
    void FUN_00416c60();                // slot 14
    int FUN_00416cf0(Class_0073d078 *stream);   // slot 1: read
    int FUN_00416dd0(Class_0073d078 *stream);   // slot 2: written
    int FUN_00416e40(WORD players);     // slot 304: whether both are seen
    void FUN_00416e90(Class_00730aec *from, Class_00730aec *to);
    void FUN_004171a0();                // moved with them
    void FUN_00417250();                // both let go of

    Class_00730aec *field_78;           // the one it comes from, held
    Type_004127b0 field_7c;             // where on it, by its mesh's slot 0x2d
    BYTE unknown_82[2];
    Class_00730aec *field_84;           // the one it goes to, held
    Type_004127b0 field_88;             // and where on that
    BYTE unknown_8e[2];
};

class Class_007367d0;

// Those from a pool (src/pool.cpp), kind 0x20401: a mark left on the ground
// (the bits of DAT_008080a0)
class Class_0072f9b0 : public Class_0072eabc {
public:
    virtual unsigned FUN_0045f590();    // the low four bits of its entry's flags

    static const Vftable vftable;

    Class_0072f9b0 *FUN_0045eaf0();     // the constructor
    void FUN_0045eb40();                // the destructor
    Class_0072f9b0 *FUN_0045eb10(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045eb50(unsigned entry);   // slot 6: made of an entry
    void FUN_0045ebd0();                // its cell marked
    int FUN_0045ec30(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045ec70(Class_0073d078 *stream);   // slot 2: written
    void FUN_0045ecb0();                // slot 291
    int FUN_0045ed20(int a);            // slot 40: a tick
    __forceinline int end();

    int field_70;
};

// The same on another object, held (kind 0x1020401)
class Class_0072fed8 : public Class_0072f9b0 {
public:
    static const Vftable vftable;

    Class_0072fed8 *FUN_0045f5a0();     // the constructor
    Class_0072fed8 *FUN_0045f5d0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_0045f630(Class_0073d078 *stream);   // slots 1 and 2: read, written
    int FUN_0045f710(Class_0073d078 *stream);
    void FUN_0045f7e0();                // slot 14
    int FUN_0045fa60(int a);            // slot 40: a tick, moved and turned with its object
    void FUN_0045f830(Class_00730aec *object, int a);   // its object set

    Class_00730aec *field_74;           // the object
    Type_004127b0 field_78;             // where it was
    BYTE unknown_7e[2];
    int field_80;
    BYTE field_84;
    BYTE field_85;
    WORD field_86;
    WORD field_88;
};

// A piece thrown off, which may break into others (kind 0x40401)
class Class_00730438 : public Class_0072eabc {
public:
    static const Vftable vftable;

    Class_00730438 *FUN_004620e0();     // the constructor
    Class_00730438 *FUN_00462100(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00462160(unsigned entry);   // slot 6: made of an entry
    int FUN_004621a0(Class_0073d078 *stream);   // slot 1: read
    int FUN_00462270(Class_0073d078 *stream);   // slot 2: written
    void FUN_004623b0();                // slot 14
    void FUN_00462340(int a);           // slot 16: taken away
    int FUN_00462400(int a);            // slot 40: a tick
    void FUN_00462650(const Type_004127b0 *position, const Type_006ff9e0 *facing);
                                        // put on the map and sent off, somewhat at random
    void FUN_004628d0();                // the mark it leaves where it comes down, and
    void FUN_004629a0();                // the pieces it breaks into
    Class_00730438 *construct();        // 0x4620e0, inline

    int field_70;                       // how far it goes in a tick, along
    int field_74;                       // and down the map,
    int field_78;                       // and in all
    int field_7c;                       // its slope, in 1/65536 of a 256th of a turn, and
    int field_80;                       // what's taken off it each tick
    int field_84;                       // the ticks until what's on the ground stops it too
    Class_007367d0 *field_88;           // the puffs it leaves behind it, held
};

// 63 numbers (vtable 0x72eaac, 0x100 bytes; two of the game's own, 0x47b4b0):
// each an index of DAT_007452d0
class Class_0072eaac {
public:
    static const Vftable vftable;

    Class_0072eaac *FUN_0045c1e0();     // the constructor: as DAT_0072e9e0 has them
    int FUN_0045c200(Class_0073d078 *stream);   // slot 1: read
    int FUN_0045c230(Class_0073d078 *stream);   // slot 2: written
    void FUN_0045c270(const Class_0072eaac *other); // another's where they're higher by
                                                    // the table
    void FUN_0045c2b0(int value);       // all set
    void FUN_0054f920();                // the destructor

    struct Values {
        int field_0[63];
    };

    Vftable *field_0;                   // the vtable
    Values field_4;
};

// An object of the kind 0x801 (0x7c bytes), which a vehicle lays on the
// ground (src/minelayer.cpp)
class Class_00731624 : public Class_007372b8 {
public:
    static const Vftable vftable;

    Class_00731624 *FUN_00497ec0();     // the constructor
    int FUN_00498110(Class_00733b90 *part);     // whose it is, set; 1
    Class_00733b90 *FUN_00498130();     // and returned
    // Its own functions in the base's slots
    Class_00731624 *FUN_00497ef0(unsigned flags);   // 3: the deleting destructor
    int FUN_00497f20(Class_0073d078 *stream);   // 1: read
    int FUN_00497f80(Class_0073d078 *stream);   // 2: written
    int FUN_00498030(int x, int y, int z, BYTE facing, int a);   // 13: at a tile
    void FUN_004980c0(int a);           // 16: taken away
    int FUN_00498140(const Type_004127b0 *from, Type_004127b0 *out);    // 24: its place
    int FUN_00498170(int a);            // 40, a tick: what's on it hit, and it's gone
    WORD FUN_00498720();                // 44: the players who can see it
    void FUN_00497ff0();                // 291
    void FUN_004986c0(int a);           // 303
    int FUN_00498700(WORD players);     // 304: whether one of these can
    void FUN_00498730(WORD players);    // 309: these see it

    Class_00733b90 *field_68;           // its player's part
    int field_6c;                       // the ticks until it looks what's on it: 6 at first
    WORD field_70;
};

// The pools' room for one of its size (src/pool.cpp)
extern "C" void *__stdcall FUN_00461700(unsigned size);
extern "C" void *__stdcall FUN_0045ff50(unsigned size);
extern "C" void *__stdcall FUN_00460670(unsigned size);

#endif
