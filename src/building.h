// The buildings (Class_0072c744, 0x2f0 bytes; constructor 0x4172e0): units
// (src/unit.h) that a player's part lists (its slot 360, 0x42e010, adds one
// through 0x41b990 and the part's 0x4cbae0). It adds no slots: its own
// functions in the bases' slots are declared here by address, and called
// through the bases' names.
#ifndef E2150_BUILDING_H
#define E2150_BUILDING_H

#include "unit.h"
#include "array.h"
#include "mesh.h"
#include "player.h"

class Class_0072c744;

// A side each of bits 2 to 5 (0x42b000)
struct Type_0042b000 {
    unsigned bits_0 : 2;
    unsigned sides : 4;
    unsigned bits_6 : 26;
};

// A building's entry's values (docs/FORMATS.md, "Parameters": 82 words, its
// first 31 every unit's), which +0x10 points at. By offset; an id is an
// entry's: its group's index in the high word, its own in the low.
struct Type_00417cb0 {
    BYTE unknown_00[8];
    int field_8;
    BYTE unknown_0c[0x10 - 0xc];
    int field_10;                       // what it costs (0x4318f0 pays it back)
    BYTE unknown_14[0x6c - 0x14];
    unsigned field_6c[4];               // bit 30 clear in one that isn't 0: 0x434710
    int field_7c;                       // its kind
    BYTE unknown_80[0xb8 - 0x80];
    int field_b8;                       // 0x42f840's, for 0x10
    BYTE unknown_bc[0xc0 - 0xbc];
    int field_c0;                       // and for the rest
    int field_c4;                       // an id's: +0x2a4 at first (0x431170)
    BYTE unknown_c8[0xd4 - 0xc8];
    int field_d4;                       // 0: it needs nothing to be switched on
                                        // (0x41b8b0, 0x41d550)
    BYTE unknown_d8[0xdc - 0xd8];
    unsigned field_dc;                  // the id of the buildings it carries
    int field_e0;                       // how many it can carry
    int field_e4;                       // what one of its kind gives (0x4203c0)
    unsigned field_e8;                  // how far it reaches, in tiles (0x420680)
    unsigned field_ec;                  // and as a source (0x4204b0)
    BYTE unknown_f0[0xf4 - 0xf0];
    unsigned field_f4;                  // bits: 1, 0x10 and 0x20 by 0x423850, 0x4239c0
                                        // and 0x423a00
    int field_f8;                       // the ticks between its loads (0x423730)
    BYTE unknown_fc[0x104 - 0xfc];
    int field_104;
    int field_108;                      // how much money goes at a time (0x423bc0)
    BYTE unknown_10c[0x11c - 0x10c];
    int field_11c;                      // added to its reach (0x42f060)
    BYTE unknown_120[0x128 - 0x120];
    int field_128;                      // ticks
    BYTE unknown_12c[0x130 - 0x12c];
    int field_130;                      // an id, or -1
    Type_0042b000 field_134;            // its four sides (0x42b000)
    BYTE unknown_138[0x144 - 0x138];
    int field_144;                      // 2: it's loaded while its animation is up
                                        // (0x423ab0)
};

// A reference to a counted object, held while it lasts, as the game's
// functions return one (0x41efa0, 0x423670)
template <class T>
class Held {
public:
    __forceinline Held(Class_0073d150 *none, int) : field_0((T *)none) {}    // a null one
    __forceinline Held(T *object) : field_0(object)
    {
        if (field_0)
            ++field_0->field_8;
    }
    __forceinline Held(const Held &other) : field_0(other.field_0)
    {
        if (field_0)
            ++field_0->field_8;
    }
    __forceinline ~Held() { release(field_0); }

    T *field_0;
};

// Pairs of counted objects held (vtable 0x72ccf0): the building's +0x2d0
struct Type_00438150 {
    Class_0073d150 *field_0;
    Class_0073d150 *field_4;
};

class Class_0072ccf0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00438510(int a);
    virtual int FUN_00438710(int a);
    virtual Class_0072ccf0 *FUN_00417730(unsigned flags);  // the deleting destructor

    // The index of the pair with the object, and with the other if it isn't
    // 0, or -1
    int FUN_00438150(Class_0073d150 *object, Class_0073d150 *other);

    Type_00438150 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The array of the buildings a source supplies (0x14 bytes; vtable 0x72cd50):
// Class_0072bcd4's shape, another element type
class Class_0072cd50 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_0072cd50 *FUN_00438930(unsigned flags);  // the deleting destructor

    Class_0072cd50 *FUN_004388f0();     // the constructor: empty

    static const Vftable vftable;

    Class_0072c744 **field_4;           // the elements, held
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The same of units (0x14 bytes; vtable 0x72cd60): the building's +0x2a0
class Class_0072cd60 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_0072cd60 *FUN_00439280(unsigned flags);  // the deleting destructor

    Class_0072cd60 *FUN_00438910();     // the constructor: empty
    __forceinline Class_0072cd60 *empty()   // and inline (0x431170)
    {
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
        set_vftable(this, &vftable);
        return this;
    }
    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    static const Vftable vftable;

    Class_0072b6fc **field_4;            // the elements, held
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

extern "C" void __stdcall FUN_0041a4c0(int x, int y, int a, Type_004127b0 *point);

// 0x44a6b0 and 0x478ae0's: the low half 0, or 1 while b isn't 0
extern "C" unsigned __stdcall FUN_0042ff60(unsigned a, int b);

// The order 0x4381b0 gives the arrays: whether an element is below a value
extern "C" int __stdcall FUN_004389c0(const int *element, int value);

// The vtables the destructors of arrays of words leave (0x431570)
class Class_0072b6b0 {
public:
    static const Vftable vftable;
};

// An object and what goes with it (0x28 bytes; constructor 0x437b30): the
// building's +0x2a8 and +0x2bc list them
class Type_00437b30 {
public:
    Type_00437b30 *FUN_00437b30();      // the constructor

    Class_0073d150 *field_0;            // held
    int field_4;
    int field_8;
    int field_c;                        // a tick (0x4313d0)
    Class_0072cd70 field_10;
};

// Those in an array (vtable 0x72cd00)
class Class_0072cd00 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004381d0(int a);
    virtual int FUN_00438420(int a);
    virtual Class_0072cd00 *FUN_00417680(unsigned flags);  // the deleting destructor

    // The index of the object's, or -1: inline in 0x4313d0 and 0x4315d0
    __forceinline int find(Class_0073d150 *object)
    {
        for (int i = 0; i < field_8; i++)
            if (field_4[i].field_0 == object)
                return i;
        return -1;
    }

    Type_00437b30 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0072c744 : public Class_0072b6fc {
public:
    int FUN_005374f0();                 // its kind (+0xfc)

    // Its own functions in the bases' slots
    int FUN_00417cb0(int id);           // 6: its entry
    void FUN_0041d0c0(int a, Type_004127b0 *point);     // 21: a point of its mesh's
                                        // slots from 0x18
    void FUN_0041d150(Type_004127b0 *point);            // 22
    int FUN_0041d1f0(const Type_004127b0 *from, Type_004127b0 *point);  // 23: the
                                        // nearest of the four 0x41d0c0 gives, and which
    void FUN_0041d2f0(int a, Type_004127b0 *point);     // 298: those from 0x1c
    int FUN_0041d360(const Type_004127b0 *from, Type_004127b0 *point);  // 24
    int FUN_0041d0b0();                 // 45: whether it's a wall (kind 0x23)
    int FUN_0041a3f0();                 // 47
    int FUN_0041d1b0();                 // 317
    void FUN_0041b370(int now);         // 303
    void FUN_0041b440(int a);           // 309
    void FUN_0041b4b0(int a);           // 310
    int FUN_004225f0(int a, int b);     // 64
    int FUN_0042aff0();                 // 323: whether it's of kind 0x1a
    void FUN_0042ffd0(Type_004127b0 *point, int *direction);   // 330
    void FUN_00430090(Type_004127b0 *point, int *direction);   // 331
    void FUN_004303b0(int a);           // 333
    int FUN_0042eff0();                 // 351
    int FUN_0042f060();                 // 352
    int FUN_0042f840(int a);            // 353
    int FUN_00434b10(int a);            // 338

    void FUN_004180b0();
    void FUN_00417d00();
    void FUN_00418d50(int x, int y, int layer, int direction, int a);
    void FUN_0041a7a0(int a);
    void FUN_0041aef0(int a, int b);
    void FUN_0041b270(const Type_004127b0 *position, const BYTE *directions);
    void FUN_0041b8b0();                // put on the map: switched on if it can be
    void FUN_0041b990(int a);           // added to its player's part, by its kind
    void FUN_0041baa0(int a);              // and removed
    void FUN_0041d460();                // switched off
    void FUN_0041d550();                // switched on
    void FUN_0041d6a0(int on);
    int FUN_0041ea40();                 // whether there's room for one more carried
    BYTE FUN_0041e4c0(Class_0072c744 *building, int x, int y, int layer, int a, int b);
    void FUN_0041eae0(int x, int y);    // a building it was to carry gone from +0x13c
    void FUN_0041ec10(Class_0072c744 *building);    // one carried
    void FUN_0041ee30(Class_0072c744 *building);    // and no more
    int FUN_0041ef80();                 // whether it carries all it can
    // The next of its part's sources that reaches the position, or it
    Held<Class_0072c744> FUN_0041efa0(int *index, const Type_004127b0 *position);
    Held<Class_0072c744> FUN_0041f150(int *index);
    void FUN_0041f170();
    int FUN_0041f9e0(int amount);
    int FUN_0041fbb0();                 // a source found: whether it's on
    int FUN_004203c0();
    void FUN_00420420(int percent);
    int FUN_004204b0(const Type_004127b0 *position);
    int FUN_00420680(const Type_004127b0 *position);
    void FUN_00421990();
    void FUN_00422620(Class_0072c744 *building);
    void FUN_004229e0(int a, int b);
    int FUN_00422d30();                 // 0x4ce120 sums it over a part's +0x28
    int FUN_00422d70();
    void FUN_00423250(int angle, int a);
    void FUN_004233c0(int angle);
    int FUN_00423470(Type_004127b0 *point);     // the first tile with resources within
                                        // 3 of it
    int FUN_00423530(int x, int y);     // the resources within 3 of a tile
    int FUN_00423600();
    int FUN_00423620();                 // those within 3 of it, in money
    Held<Class_00730aec> FUN_00423670();    // what it holds in slot 33's 0,
                                        // taken
    int FUN_004236e0();                 // whether there's something to take
    void FUN_00423730();                // the next load
    void FUN_004237b0(Class_00730aec *object);
    int FUN_004237e0();                 // whether it can take one
    void FUN_00423820();                // reserved now
    void FUN_00423840();                // and no more
    void FUN_00423850(int loads);
    int FUN_004239b0(int a);
    void FUN_004239c0(BYTE a);
    void FUN_004239f0(int a);
    int FUN_00423a00(int a);
    int FUN_00423aa0();
    int FUN_00423ab0();
    void FUN_00423af0();
    void FUN_00423b40(Type_004127b0 *point, int *direction);
    int FUN_00423bc0();                 // the money for a load out, and counted as sent
    void FUN_00423d00(int enabled);     // EnableSendingToBase's
    void FUN_00423d90(Type_004127b0 *point, int *direction);
    Held<Class_00730aec> FUN_00423e10(int *amount);
    int FUN_00423ed0();
    void FUN_00423f10(int amount);
    void FUN_00423f50();
    int FUN_004240e0();
    void FUN_00425590();
    void FUN_0041a7d0(int x, int y, int layer, int direction);
    void FUN_0042b000();
    void FUN_0042b080();
    void FUN_0042b0e0(int a, int side);
    void FUN_0042d630(Type_004127b0 *point, int slot);
    void FUN_0042e7a0(Type_004127b0 *point, int *direction, int slot);
    int FUN_0042ea00();                 // whether it makes units (kinds 5, 6, 7 and 0x20)
    Class_00732cc0 *FUN_0042ec60(int id);    // a record of its production, by its id
    int FUN_0042ed10();
    void FUN_0042ed20();
    Class_0073d150 *FUN_0042ed70();     // the vehicle it's letting out, or 0
    int FUN_0042edb0(int id);           // how many of a record from +0x1c4 on in its queue
    int FUN_0042ee00(int id);           // and in all of it
    int FUN_0042ee30();                 // the record it's making, or -1
    int FUN_0042ee40();                 // its field_10
    int FUN_0042ee60();                 // how far it is
    int FUN_0042ee80();                 // whether the units limit holds it
    int FUN_0042efe0();                 // how many it carries
    int FUN_0042f3b0(int x, int y, int a);
    void FUN_0042f5b0(int a);
    void FUN_0042f5e0(int item);        // a research item its player now has (0x4cd800)
    void FUN_0042f650(int id, int other, int change);   // a production record changed
    void FUN_0042ff80(Class_0072c744 *building);    // its +0x290 set, held
    Class_0072c744 *FUN_00430d00();     // and returned
    void FUN_00430770();
    void FUN_004310b0(Type_004127b0 *point, int *direction);
    void FUN_00431170(Class_0072b6fc *object);
    void FUN_004313d0(Class_0073d150 *object, int tick, int a);     // an object to one of
                                        // kind 8 (tick -1 for now)
    int FUN_004315d0(Class_0073d150 *object);
    void FUN_004318f0(int id, int count);
    void FUN_00431a80();
    void FUN_00433000(int *all, int *idle);
    void FUN_00434580(const Type_004127b0 *position, int direction, Type_004127b0 *point,
                      int *out);
    void FUN_00434600(Type_004127b0 *point, int *direction);    // where the transport
                                        // waits by it (0x473090)
    void FUN_00434680();
    int FUN_004346a0();
    void FUN_004346c0(int set);         // its +0x2e4
    int FUN_004346d0();
    void FUN_004346e0(Type_004127b0 *position);
    __forceinline void tile_at(int slot, Type_004127b0 *point, int *direction);
    __forceinline int nearest(int first, const Type_004127b0 *from, Type_004127b0 *point);
    __forceinline void count_sent(int amount);      // money sent to base
    int FUN_00434710();
    int FUN_00434a10();
    int FUN_00434a20();
    int FUN_00434a30();
    void FUN_00434770(int a, int b, int c);
    int FUN_004273f0();
    void FUN_0042fab0();                // 356
    void FUN_00430400(int a);           // 334
    void FUN_00434a60(int a);
    int FUN_00434b00();

    // The base's (src/unit.h)
    void FUN_00410520(int a);           // slots 309 and 310
    void FUN_00410560(int a);
    void FUN_004157b0();                // +4's bit 8 set: to be shown again
    int FUN_0040c020(int id);           // slot 6
    int FUN_0040d780(int a, int b);     // slot 64
    int FUN_00410b80(int a);
    int FUN_00410c90();
    int FUN_00411280();
    void FUN_00410840();
    void FUN_004107d0(int message, const Type_004127b0 *position, int a);   // its player told

    __forceinline Type_00417cb0 *values() { return (Type_00417cb0 *)field_10; }
    // An animation's frame set, unless it's past the last
    __forceinline void set_frame(int animation, int frame)
    {
        if (frame < (int)field_14->frames(animation))
            field_3c[animation] = frame;
    }
    __forceinline void exit_at(const Type_004127b0 *position, int direction,
                               Type_004127b0 *point, int *out);     // 0x434580's
    // Whether it has something to give: over 1% of its stock (+0x19c of +0x190)
    __forceinline int has_stock()
    {
        if (field_19c > 0 && (unsigned)field_190 > 0)
            return (unsigned)(field_19c * 100) / (unsigned)field_190 > 1;
        return 0;
    }
    __forceinline int has_parts();      // 0x434710's
    // The players that see it changed: its two objects told
    __forceinline void show()
    {
        if (field_12c) {
            WORD players = field_60 | field_c4;
            if (players != field_130) {
                field_130 = players;
                for (int i = 0; i < 2; i++)
                    if (field_124[i])
                        field_124[i]->FUN_0054b6f0(field_130);
            }
        }
    }

    BYTE unknown_f4[0xf8 - 0xf4];
    int field_f8;                       // its number in its part (0x4cdc20), or -1
    int field_fc;                       // its kind: GetNumberOfBuildings counts by it
    int field_100;
    Type_004127b0 field_104;            // slot 22's point, unless it's a wall
    BYTE unknown_10a[2];
    Class_0072c744 *field_10c;          // the building it's supplied by, held
    int field_110;                      // whether it's to be on
    int field_114;                      // whether it is
    int field_118;                      // 1 while it looks for a source again,
    int field_11c;                      // in so many ticks (0x425590)
    BYTE field_120;                     // bit 2: destroyed (0x422480)
    BYTE unknown_121;
    WORD field_122;
    Class_007372b8 *field_124[2];       // two objects of its own, held, told who sees it
    int field_12c;                      // whether it has them
    WORD field_130;                     // the players they were told
    BYTE field_132;                     // ticks to the next look at who sees it, from 30
    BYTE unknown_133;
    Class_0072c744 *field_134;          // held
    BYTE field_138;                     // how many more it's to carry
    BYTE unknown_139[3];
    Class_0072cd10 field_13c;           // where they are to be
    int field_150;                      // its state: 0 idle, ...
    Class_0072c744 *field_154;          // the building that carries it, held
    Class_0072bcd4 field_158;           // the buildings it carries (constructed at 0x417363)
    int field_16c;                      // what it gives
    BYTE unknown_170[4];
    int field_174;                      // whether it's a source itself
    Class_0072cd50 *field_178;          // while it is: the buildings it supplies
    BYTE unknown_17c[4];
    int field_180;                      // as a source: what it has, and in stock (+0x188),
    int field_184;                      // and what's taken of each
    int field_188;
    int field_18c;
    int field_190;
    BYTE unknown_194[4];
    int field_198;
    int field_19c;
    int field_1a0;                      // its state's ticks
    Class_0072b6a0 field_1a4;           // the records it's to make, in turn
    int field_1b8;                      // the one it's making, or -1
    int field_1bc;
    int field_1c0;                      // money
    int field_1c4;                      // an index in field_1a4, or -1
    BYTE field_1c8;
    BYTE unknown_1c9[3];
    Class_0073d150 *field_1cc;          // held: the vehicle it's letting out
    BYTE unknown_1d0[4];
    Type_004127b0 field_1d4;            // a position (0x4346e0)
    BYTE unknown_1da[0x1e4 - 0x1da];
    int field_1e4;
    int field_1e8;
    int field_1ec;
    BYTE field_1f0;                     // which of two slots is next (0x42e850)
    BYTE unknown_1f1[3];
    int field_1f4;                      // reserved, for 400 ticks from +0x1f8
    unsigned field_1f8;
    Type_004127b0 field_1fc;            // the tile it mines (0x423470)
    BYTE unknown_202[2];
    int field_204;
    int field_208;
    int field_20c;
    BYTE field_210;
    BYTE unknown_211[3];
    int field_214;                      // money to go
    int field_218;                      // money it holds, in kinds 0xb and 0x1f: GetMoney's
                                        // 0x4c9280 adds it to the player's
    BYTE unknown_21c[4];
    int field_220;                      // an id: what it shoots (0x42f060)
    Class_0073d150 *field_224;          // held
    int field_228;                      // whether it has a point to shoot at,
    Type_004127b0 field_22c;            // which is this
    BYTE unknown_232[2];
    Class_00730aec *field_234;          // held
    Type_004127b0 field_238;
    BYTE unknown_23e[0x25c - 0x23e];
    int field_25c;
    BYTE unknown_260[0x26c - 0x260];
    Class_0072c744 *field_26c[2];       // held
    int field_274[2];
    BYTE field_27c;
    BYTE unknown_27d[3];
    int field_280;
    Class_0073d150 *field_284;          // held
    int field_288;
    int field_28c;                      // money (0x4240e0)
    Class_0072c744 *field_290;          // held
    int field_294;
    BYTE unknown_298[4];
    BYTE field_29c;
    BYTE unknown_29d[3];
    Class_0072cd60 *field_2a0;          // while it has any: a list of units
    int field_2a4;                      // an id, or -1
    Class_0072cd00 field_2a8;           // objects with their orders, waiting
    Class_0072cd00 field_2bc;           // and others
    Class_0072ccf0 field_2d0;           // pairs of objects
    int field_2e4;                      // 0x4cbae0 and 0x4cf3e0 set it
    BYTE field_2e8[3];                  // three bytes 0x434770 takes
    signed char field_2eb;              // 0x434a60's, or -1
    int field_2ec;                      // the AI's number for it: a kind of its own in the
                                        // high word (0x5857b0), its number of it in the low
};

#endif
