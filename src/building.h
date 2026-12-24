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
#include "objects.h"
#include "effects.h"
#include "unitbase.h"
#include "vehicle.h"

class Class_0072c744;
class Class_007377f4;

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
    int field_14;                       // the ticks it takes to put up
    BYTE unknown_18[0x2c - 0x18];
    int field_2c;                       // an entry's id, or -1 (0x422480)
    BYTE unknown_30[0x6c - 0x30];
    unsigned field_6c[4];               // bit 30 clear in one that isn't 0: 0x434710
    int field_7c;                       // its kind
    BYTE unknown_80[0xac - 0x80];
    int field_ac;                       // the id of what one it carries stands on, or -1
                                        // (0x41df00)
    int field_b0;                       // the look of the tunnel dug under it, or -1
    BYTE unknown_b4[0xb8 - 0xb4];
    int field_b8;                       // 0x42f840's, for 0x10
    BYTE unknown_bc[0xc0 - 0xbc];
    int field_c0;                       // and for the rest
    int field_c4;                       // an id's: +0x2a4 at first (0x431170)
    int field_c8;                       // an entry's id, or -1 (0x434e80)
    BYTE unknown_cc[0xd0 - 0xcc];
    int field_d0;                       // the entry of its two objects at +0x124, or -1
                                        // (0x41b520)
    int field_d4;                       // 0: it needs nothing to be switched on
                                        // (0x41b8b0, 0x41d550)
    BYTE unknown_d8[0xdc - 0xd8];
    unsigned field_dc;                  // the id of the buildings it carries
    int field_e0;                       // how many it can carry
    int field_e4;                       // what one of its kind gives (0x4203c0)
    unsigned field_e8;                  // how far it reaches, in tiles (0x420680)
    unsigned field_ec;                  // and as a source (0x4204b0)
    int field_f0;                       // what one of kind 4 gives (0x586280)
    unsigned field_f4;                  // bits: 1, 0x10 and 0x20 by 0x423850, 0x4239c0
                                        // and 0x423a00
    int field_f8;                       // the ticks between its loads (0x423730)
    BYTE unknown_fc[0x100 - 0xfc];
    int field_100;                      // an id: what it loads (0x423f50)
    int field_104;
    int field_108;                      // how much money goes at a time (0x423bc0)
    BYTE unknown_10c[0x110 - 0x10c];
    int field_110;                      // an id: its transport's (0x423f50)
    BYTE unknown_114[0x118 - 0x114];
    int field_118;                      // an id: what it shoots, in kinds 0x14 and 0x15
    int field_11c;                      // added to its reach (0x42f060)
    BYTE unknown_120[0x124 - 0x120];
    int field_124;                      // an id: an effect's, as it shoots or lets out
    int field_128;                      // ticks
    BYTE unknown_12c[0x130 - 0x12c];
    int field_130;                      // an id, or -1
    Type_0042b000 field_134;            // its four sides (0x42b000)
    int field_138;                      // the frame its door is open at
    BYTE unknown_13c[0x140 - 0x13c];
    int field_140;                      // an id: the beams' between it and those joined to it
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
    __forceinline Held &operator=(const Held &other)
    {
        hold(field_0, other.field_0);
        return *this;
    }
    __forceinline ~Held()
    {
        if (field_0)
            field_0->give_up();
    }

    T *field_0;
};

// Pairs of counted objects held (vtable 0x72ccf0): the building's +0x2d0
struct Type_00438150 {
    __forceinline void destroy()        // the last first, as a destructor does
    {
        if (field_4)
            field_4->give_up();
        if (field_0)
            field_0->give_up();
    }
    __forceinline void let_go()         // the first out of line (0x431740)
    {
        if (field_4)
            field_4->give_up();
        FUN_00497010(&field_0);
    }

    void FUN_004393f0(unsigned flags);  // the deleting destructor

    Class_0073d150 *field_0;
    Class_0073d150 *field_4;
};

class Class_0072ccf0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00438510(Class_0073d078 *stream);   // read
    virtual int FUN_00438710(Class_0073d078 *stream);   // written
    virtual Class_0072ccf0 *FUN_00417730(unsigned flags);  // the deleting destructor

    // The index of the pair with the object, and with the other if it isn't
    // 0, or -1
    int FUN_00438150(Class_0073d150 *object, Class_0073d150 *other);
    static const Vftable vftable;

    void FUN_00438ec0();                // the destructor
    void FUN_0058f7a0(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline (0x431650)
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_00438150 *gone = &field_4[index];
        for (int n = 1; n; n--, gone++)
            gone->destroy();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    __forceinline void let_go_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_00438150 *gone = &field_4[index];
        for (int n = 1; n; n--, gone++)
            gone->let_go();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_00438150 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What 0x433130 weighs (0xc bytes): a unit, and which of 0x741130's costs
struct Type_00433130 {
    Class_0072b6fc *field_0;
    int field_4;                        // 0: by the building's +0x29c and field_8
    int field_8;                        // 0 to 2
};

// Words about to go: nothing to do
extern "C" void __stdcall FUN_005f0340(int *words, int count);

// What a unit costs by its distance (0xc bytes; 0x433130): field_0 within ten
// tiles, and past them field_8 more and field_4 over the map's length
struct Type_00741130 {
    int field_0;
    int field_4;
    int field_8;
};

// Room for a class's object, constructed and destroyed by hand: one with the
// original's vtable (0x4313d0's local)
template <class T>
struct Room {
    DWORD words[sizeof(T) / 4];

    __forceinline T *operator->() { return (T *)words; }
};

// Another array of buildings (0x42be60 makes one; 0x14 bytes; vtable 0x72cd50):
// Class_0072bcd4's shape, another element type
class Class_0072cd50 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read
    virtual int FUN_00474150(Class_0073d078 *stream);   // written
    virtual Class_0072cd50 *FUN_00438930(unsigned flags);  // the deleting destructor

    Class_0072cd50 *FUN_004388f0();     // the constructor: empty
    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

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
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read
    virtual int FUN_00474150(Class_0073d078 *stream);   // written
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

// Given back, as src/lists.h's remove does with an empty one
static __forceinline void delete_array(Class_0072cd50 *array)
{
    array->FUN_00438930(1);
}
static __forceinline void delete_array(Class_0072cd60 *array)
{
    array->FUN_00439280(1);
}

// 0x44a6b0 and 0x478ae0's: the low half 0, or 1 while b isn't 0
extern "C" unsigned __stdcall FUN_0042ff60(unsigned a, int b);

// The order 0x4381b0 gives the arrays: whether an element is below a value
extern "C" int __stdcall FUN_004389c0(const int *element, int value);

// The vtables the destructors of arrays of words leave (0x431570)
class Class_0072b6b0 {
public:
    void FUN_00431d00();                // the root's destructor

    static const Vftable vftable;
};

// An array of words, its own vtable the one its base's 0x72cd80 replaces
// (0x431d10 and 0x54c590 have them)
struct Type_00438a80 {
    void FUN_00438a80();                // the destructor

    const Vftable *vftable;
    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// An object and what goes with it (0x28 bytes; constructor 0x437b30): the
// building's +0x2a8 and +0x2bc list them
class Type_00437b30 {
public:
    Type_00437b30 *FUN_00437b30();      // the constructor
    Type_00437b30 *FUN_00437b60(const Type_00437b30 *from);     // the copy constructor

    __forceinline void construct();     // the same inline (src/building.cpp)
    __forceinline void construct(Class_0073d150 *object);   // with an object, held
    __forceinline void destroy();
    __forceinline void let_go();        // an element's, by its words' array's functions
    void FUN_00431570();                // the destructor
    Type_00437b30 *FUN_00439380(unsigned flags);    // the deleting destructor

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
    virtual int FUN_004381d0(Class_0073d078 *stream);   // read
    virtual int FUN_00438420(Class_0073d078 *stream);   // written
    virtual Class_0072cd00 *FUN_00417680(unsigned flags);  // the deleting destructor

    // The index of the object's, or -1: inline in 0x4313d0 and 0x4315d0
    __forceinline int find(Class_0073d150 *object)
    {
        for (int i = 0; i < field_8; i++)
            if (field_4[i].field_0 == object)
                return i;
        return -1;
    }
    void FUN_00437d20(const Type_00437b30 *element);    // one added, in its place
    typedef Type_00437b30 Element;
    void FUN_00438ab0(int size, int grow, int release);     // MFC's SetSize
    static const Vftable vftable;

    void FUN_00438df0();                // the destructor
    Class_0072cd00 *FUN_00439010(unsigned flags);   // its base's deleting destructor

    // SetSize to none, inline (0x425db0)
    __forceinline void remove_all()
    {
        if (field_4) {
            Type_00437b30 *element = field_4;
            for (int n = field_8; n; n--, element++)
                element->FUN_00431570();
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_c = 0;
        field_8 = 0;
    }

    // MFC's RemoveAt with a count of one, inline (0x431a80, 0x432ea0)
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_00437b30 *gone = &field_4[index];
        for (int n = 1; n; n--, gone++)
            gone->let_go();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_00437b30 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A RECT whose constructor is out of line (0x41d6a0 calls it once)
struct Type_0041dee0 : public RECT {
    Type_0041dee0 *FUN_0041dee0(int left, int top, int right, int bottom);
};

// The building beside a tile that carries the building's kind and has room
// for one more, or 0
extern "C" Class_0072c744 *__stdcall FUN_00429ca0(Class_0072c744 *building, int x, int y,
                                                  int layer);

extern "C" void __stdcall FUN_00433cb0(int x, int y, int layer, int direction, int length,
                                       int wide, const RECT *edges,
                                       const Type_004127b0 *position);

// Ammunition for one of a unit's weapons (12 bytes)
struct Type_0054f070 {
    int field_0;                        // the weapon: twice its mount's number, and whether
                                        // it's the mount's second; -1 the unit's own
    int field_4;                        // the ammunition's parameter entry
    int field_8;                        // how much
};

// What a unit is brought (0x14 bytes; constructor inline)
class __declspec(novtable) Class_007377e4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0054f070(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0054f160(Class_0073d078 *stream);   // written to one
    virtual Class_007377e4 *FUN_0054c490(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef Type_0054f070 Element;

    void FUN_00438a80();                // the destructor, out of line
    void FUN_004bd970(int size, int grow, int release);     // MFC's SetSize

    Type_0054f070 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Their base's vtable, which the destructors store
class Class_0072cd80 { public: static const Vftable vftable; };

// A unit to bring ammunition to (0x20 bytes)
struct Type_0054c470 {
    Type_0054c470 *FUN_0054c470();      // the constructor
    void FUN_0054e430();                // the destructor
    Type_0054c470 *FUN_0054f810(unsigned flags);    // the deleting destructor

    Class_0072b6fc *field_0;            // the unit, held
    int field_4;                        // how urgent: worth 0x300 of distance each (0x54e0c0)
    int field_8;                        // the tick it was asked at
    Class_007377e4 field_c;             // what
};

class __declspec(novtable) Class_00737dc0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0054f220(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0054f430(Class_0073d078 *stream);   // written to one
    virtual Class_00737dc0 *FUN_0054c690(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef Type_0054c470 Element;

    void FUN_0054f500(int size, int grow, int release);     // MFC's SetSize

    Type_0054c470 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Their base's vtable, which the destructors store
class Class_00737dd0 { public: static const Vftable vftable; };

// The vehicles that a building of kind 8 has in +0x2a0 (0x1e0 bytes;
// constructor 0x54c4f0; src/supply.cpp): they bring its ammunition to units
class Class_007377f4 : public Class_00732688 {
public:
    static const Vftable vftable;

    Class_007377f4 *FUN_0054c4f0();     // the constructor
    // Its own functions in the bases' slots
    Class_007377f4 *FUN_0054c590(unsigned flags);   // 3: the deleting destructor
    int FUN_0054c760(Class_0073d078 *stream);   // 1: read
    int FUN_0054c900(Class_0073d078 *stream);   // 2: written
    void FUN_0054ca70();                // 322
    void FUN_0054ca80();                // 14 and 15: let go of by a level
    void FUN_0054cb60(Class_0073a940 *level);
    void FUN_0054cce0();                // 8
    void FUN_0054ccf0(int *cursors);    // 381: what a click on each kind of thing does
    void FUN_0054cd20(int a);            // 16
    void FUN_0054cd90(Class_00733b90 *part, int b);     // 394, ChangePlayer
    int FUN_0054ce00();                 // 399: a tick of its action
    void FUN_0054d350();                // 400: the action asked for taken up
    void FUN_0054d830();                // 401: stopped, as its script is
    void FUN_0054e730();                // 261, 262: told to load, and to bring
    void FUN_0054e760();
    int FUN_0054e790();                 // 263: whether it's loading
    int FUN_0054e7e0();                 // 264: whether it's bringing some
    int FUN_0054e840();                 // 265: whether it has any units to go to
    int FUN_0054e8a0(Class_0072c744 *building);     // 266: another building to load at
    int FUN_0054e900();                // 268 to 270: where it loads
    int FUN_0054e960();
    int FUN_0054e990();
    int FUN_0054e9c0();                // 271 to 273: where it waits
    int FUN_0054ea30();
    int FUN_0054ea60();
    Class_0072b6fc *FUN_0054ea90();     // 274: the unit it's going to
    int FUN_0054eae0();                 // 275: whether it can be reached
    int FUN_0054ebe0();                 // 276: whether it's gone
    int FUN_0054ec40();                 // 277: that one done with; the next
    int FUN_0054ed70();                // 278 to 281: where that is
    int LS_0054ed50();
    int FUN_0054ef00();
    int FUN_0054ef30();                 // 282: whether it's there
    void FUN_0054ef70();                // 283: that one made to wait for it
    Class_0073d150 *FUN_0054f060();     // 284

    // Its other functions
    void FUN_0054d430();                // actions 0x17 and 0x18 taken up
    void FUN_0054d950();                // its units given back
    int FUN_0054da20(WORD *height);     // whether it's where its unit is
    int FUN_0054db40(Class_0072c744 *building);     // another building to load at
    void FUN_0054dd60(Class_0072c744 *building);                // its +0x198 let go of, and command 8
    void FUN_0054ddb0(int *room);       // unloaded: how much there's room for
    int FUN_0054df50(const Type_0054c470 *what, int count, int *room);  // a unit added
    void FUN_0054e070();                // its units in order, and the first set out to
    void FUN_0054e0c0();
    void FUN_0054e490();                // its unit's weapons loaded
    __forceinline Type_0054c470 *current();
    __forceinline void lower();
    __forceinline void give_back();

    Class_0072c744 *field_198;          // the building it loads at, held
    Type_004127b0 field_19c;            // where
    BYTE field_1a2;                     // and at which angle
    WORD field_1a4;
    Type_004127b0 field_1a6;            // where it waits, in tiles
    Class_0072c744 *field_1ac;          // the building it loaded at last, held
    Class_00737dc0 field_1b0;           // the units it goes to
    int field_1c4;                      // which one is next, or -1
    int field_1c8;                      // how much ammunition it carries
    BYTE field_1cc;                     // 1: it goes to load; 2: to a unit
    int field_1d0;                      // ticks left to wait
    int field_1d4;                      // frames of its mesh's third animation left
    signed char field_1d8;              // and which way they go
    WORD field_1da;                     // the height to end at
};

class Class_0073933c;

class Class_0073a350;
class Class_0072c744 : public Class_0072b6fc {
public:
    static const Vftable vftable;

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
    int FUN_0041d0b0();                 // 45: whether it's a wall (kind 0x24)
    int FUN_0041a3f0();                 // 47
    int FUN_0041d1b0();                 // 317
    void FUN_0041b370(int now);         // 303
    void FUN_0041b440(int a);           // 309
    void FUN_0041b4b0(int a);           // 310
    Class_00730aec *FUN_004225f0(int a, int b);     // 64
    int FUN_0042aff0();                 // 323: whether it's of kind 0x1a
    void FUN_0042ffd0(Type_004127b0 *point, int *direction);   // 330
    void FUN_00430090(Type_004127b0 *point, int *direction);   // 331
    void FUN_004303b0(Class_0072b6fc *vehicle);           // 333
    int FUN_0042eff0();                 // 351
    int FUN_0042f060();                 // 352
    int FUN_0042f840(int a);            // 353
    int FUN_00434b10(Class_0073d150 *weapon);  // 338
    void FUN_00422480(int a, int b);    // 62: destroyed
    void FUN_00430150(Class_0072b6fc *vehicle);     // 332: a vehicle let out

    void FUN_004180b0();
    void FUN_00417d00();
    void FUN_00418d50(int x, int y, int layer, int direction, int a);
    void FUN_0041a4c0(int x, int y, int a, Type_004127b0 *point);   // a tile's middle
    int FUN_0041a4f0(int x, int y, int direction);  // the height it would stand at there
    void FUN_0041a5c0(const Type_004127b0 *position, const BYTE *angles, int height);
                                        // hung from a transport, to stand at the height
    void FUN_0041a7a0(int a);
    void FUN_0041ad80(int x, int y, int direction);      // set down there
    int FUN_00419e10(int x, int y, int layer, int direction);   // 321: put there
    void FUN_0041a9a0(int x, int y, int layer, int direction);  // a mark on each of its tiles
    void FUN_0041ab70(int x, int y, int layer, int side, int entry);    // and at a tile's side
    void FUN_0041df00(int x, int y, int direction);     // the next it's to carry put there
    int FUN_0041e210(int x, int y, Type_0042b000 sides); // the direction it's to have there
    int FUN_0041e6e0(int x, int y, int layer, int height);
    int FUN_0041e870(int x, int y, int layer, int height);
    BYTE FUN_0042a030(const Type_004127b0 *position, int needed);
    int FUN_0042a640(int x, int y, int layer);
    void FUN_0041aef0(int a, int b);
    void FUN_00420860(int a);           // slot 16: taken off the map
    int FUN_00418310(int x, int y, int layer, int direction, int flags);   // slot 13: put at a tile
    int FUN_00424100(Class_0072dd94 *command);     // slot 377: a command given it
    __forceinline void forget(Class_0072c744 *other);   // of those it's joined to (+0x270)
    void FUN_00419e80(int what, int x, int y, int layer, int direction);     // slot 357: on its
                                        // tiles, or off them
    void FUN_0041b270(const Type_004127b0 *position, const BYTE *directions);
    void FUN_0041b8b0();                // put on the map: switched on if it can be
    void FUN_0041b990(int a);           // added to its player's part, by its kind
    void FUN_0041baa0(int a);              // and removed
    void FUN_0041d460();                // switched off
    void FUN_0041d550();                // switched on
    void FUN_0041d6a0(int on);
    Class_0072c744 *FUN_004172e0();     // the constructor
    void FUN_004177f0();                // the destructor
    Class_0072c744 *FUN_00417610(unsigned flags);   // slot 3, the deleting destructor
    void FUN_00417ad0(int a);           // 7: with the weapons its entry names
    void FUN_0041a220();                // 350: gone from where it stood
    void FUN_0042cba0();                // what it was joined by gone too
    // Its own functions in the base's slots (src/buildinggone.cpp)
    void FUN_004211b0();                // 14: what it holds let go of
    void LS_00421490(Class_0073a940 *level);    // 15: a level going
    void FUN_00421a60();                // 61: destroyed
    int FUN_00424f10(int a);            // 40: its tick
    __forceinline void go_with(int flags);
    __forceinline void both_go(Class_0072c744 *next);
    int FUN_0041bba0(Class_0073d078 *stream);   // 1: read (src/buildingsaved.cpp)
    int FUN_0041c560(Class_0073d078 *stream);   // 2: and written
    // What the kinds do in a tick (field_f4)
    int FUN_00546c50_s0();              // kinds 1 and 0xc: nothing; and
    int LS_00557310();                  // most others: nothing either
    int FUN_00425750();                 // units made and let out
    int FUN_00425da0();                 // 5, 6, 7 and 0x21: that
    int FUN_004260a0();                 // 9: a mine that fills a container
    int FUN_004262c0();                 // 0x1f: one that sells what it mines itself
    int FUN_00426580();                 // 0xa: containers sold
    int FUN_00426750();                 // 0xb: and kept, to be sent to the base
    int FUN_004268c0();                 // 0x20: a mine that keeps its money so
    int FUN_00426ac0();                 // 0x14 and 0x15: rockets shot at a point
    int FUN_00426f50();
    int FUN_004272a0();                 // 0x17: its panel turned and folded
    int FUN_004274d0();                 // 0x10 and 0x19: vehicles let through, under ground
    int FUN_004274e0();
    int FUN_00427d80();                  // 0x1a: a building put up or taken down
    int FUN_00428190();                 // 0x1c: its transport's door
    int LS_00428830();                  // 0x1e: vehicles recycled
    void FUN_0042a9e0(int facing, int *x, int *y, unsigned *side);  // its door's tile, of
                                        // its own 4 by 4, and the side
    void FUN_0042ad00(Class_0073d150 *object, const Type_004127b0 *position, int direction,
                      int d, int second);   // 322: another building to put up
    int FUN_0042b470();                 // more of it up; whether it's done
    int FUN_004255d0();                 // kind 4's tick: its stock filled or used
    int FUN_00428430();                 // kind 0x24's: going down
    int FUN_004280d0();                 // kind 0x1b's
    void FUN_0042bc20(Class_0072c744 *other, int close);    // another joined to it; close:
                                        // known to be within 5 tiles
    void FUN_0042c0d0(Class_0072c744 *other, int on, int a);    // what joins them switched
                                        // on or off
    int FUN_0042d020(int index);
    void FUN_0042d6a0(Class_0072c744 *other);       // joined if it isn't, or no more
    void FUN_0042d920(int x, int y, int other_x, int other_y);  // those on two tiles
    int FUN_0042dab0(Class_0072c744 *other);
    int FUN_0042dcf0(Class_0072c744 *other);        // whether something stands between them
    BYTE FUN_00429c40(const Type_004127b0 *position);   // a tile; whether one beside it
                                        // carries it
    void FUN_00433ad0(const Type_004127b0 *position);
    void FUN_004341e0(int x, int y, int layer, int direction, const RECT *edges,
                      const Type_004127b0 *position);
    void FUN_00431740(Class_0073d150 *other, Class_0072b6fc *object, int a);    // a pair out
                                        // of its +0x2d0, and the object to its +0x2a8
    void FUN_00432ea0();                // its +0x2a8's no longer its player's dropped
    // Inline in src/buildingticks.cpp
    __forceinline void mount(Held<Class_0072b6fc> &weapon, int entry, int place);
    __forceinline void start_money();
    __forceinline int sell();
    __forceinline void add_load();
    __forceinline void keep();
    __forceinline void send_kept();
    __forceinline void move_door();
    __forceinline void set_money(int money);
    __forceinline int pay(int amount, int reason);
    __forceinline void make_next(int index);
    __forceinline void point_at(int slot, Type_004127b0 *position);
    __forceinline Class_00732114 *make_rocket();
    __forceinline void aim(Class_00732114 *shot);
    __forceinline Class_00732114 *shot() { return (Class_00732114 *)field_228; }
    __forceinline void flash_door(int index);
    __forceinline void take_off_map();
    __forceinline void turn_work();
    __forceinline void level_ground();
    __forceinline void show_stock();
    __forceinline void mark_door(int on);
    __forceinline void unjoin(Class_0072c744 *other);
    __forceinline int free_place();
    __forceinline int is_joined(Class_0072c744 *other);
    __forceinline int distance_to(Class_0072c744 *other);
    __forceinline int shares_with(Class_0072b6fc *other);
    __forceinline int keeps_apart(Class_0072b6fc *object);
    __forceinline Class_0072dd94 *send_away(Class_0072b6fc *vehicle);
    int FUN_0041ea40();                 // whether there's room for one more carried
    BYTE FUN_0041e4c0(Class_0072c744 *building, int x, int y, int layer, int a, int b);
    void FUN_0041eae0(int x, int y);    // a building it was to carry gone from +0x13c
    void FUN_0041ec10(Class_0072c744 *building);    // one carried
    void FUN_0041ee30(Class_0072c744 *building);    // and no more
    int FUN_0041ef80();                 // whether it carries all it can
    // The next of its part's sources that reaches the position, or it
    Held<Class_0072c744> FUN_0041efa0(int *index, const Type_004127b0 *position);
    Held<Class_0072c744> FUN_0041f150(int *index);
    void FUN_0041f170();                // what it lacks or has over shared among those of kind
                                        // 4 it supplies, or some of the others let go
    int FUN_0041f9e0(int amount);
    int FUN_0041fbb0(int unless_on);    // a source found, unless told not to when it's on:
                                        // whether it's on
    int find_source();
    void lose_source();
    void FUN_0041fef0(Class_0072c744 *building);    // one it now supplies
    void FUN_004200e0(Class_0072c744 *source);      // another source takes it, and those it
                                        // supplied
    int FUN_004203c0();
    void FUN_00420420(int percent);
    int FUN_004204b0(const Type_004127b0 *position);
    int FUN_00420680(const Type_004127b0 *position);
    void FUN_00421990();
    void FUN_00422620(Class_0072c744 *building);
    void FUN_004229e0(int a, int b);
    void FUN_00423020(int percent, int inner);      // what it gives by the light on it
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
    void FUN_00429e00(int x, int y, int facing, int *a, int *b, int *c, int *d);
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
    int FUN_00422db0();                 // what its source gives, and what more is needed
    int FUN_0042eed0();
    int FUN_0042ef50();
    void FUN_0042be60(Class_0073d150 *object, Class_0072c744 *other);
    int FUN_0042a790(int x, int y, int layer, const Type_004127b0 *position, int direction);
    void FUN_0042ea30(int id, int on);
    void LS_0042b930(Class_00730aec *object);
    void FUN_0041eb80(Class_0072eaac *values);  // 381
    void FUN_004285a0(Class_00732114 *shot);    // the weapon that's ready shoots at a shot
    BYTE FUN_00428600(const Type_004127b0 *position, int direction, int a);
    BYTE FUN_00428630(const Type_004127b0 *position, int direction, int a, int b,
                      Type_004127b0 *out);
    BYTE FUN_004292d0(const Type_004127b0 *position, int direction, int a, int b,
                      Type_004127b0 *out);
                                        // whether it can stand there
    void FUN_00423f50();
    int FUN_004240e0();
    void FUN_00425590();
    void FUN_0041a7d0(int x, int y, int layer, int direction);
    void FUN_0042b000();
    void FUN_0042b080();
    void FUN_0042b0e0(int a, int side);
    void FUN_0042d630(Type_004127b0 *point, int slot);
    void FUN_0042be60(Class_0073a350 *beam, Class_0072c744 *other);  // one between it and
                                        // another, kept by the other's place among its two
    void FUN_0042e7a0(Type_004127b0 *point, int *direction, int slot);
    void FUN_0042e850(Type_004127b0 *point, int *direction, int slot);  // the same; -1: the
                                        // next of two, or the other where it can't be stood on
    int FUN_0042ea00();                 // whether it makes units (kinds 5, 6, 7 and 0x20)
    __forceinline int makes_units()     // and inline
    {
        if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7)
            return 1;
        return 0;
    }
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
    void FUN_0042f0c0(int x, int y, int a);     // told to shoot at a tile: the one of those
                                        // it carries whose turn it is
    void FUN_0042f250(Class_0072c744 *building);    // one it carries moved to the end
    void FUN_0042f5b0(int a);
    void FUN_0042f5e0(int item);        // a research item its player now has (0x4cd800)
    void FUN_0042f650(int id, int other, BYTE change);   // a production record changed
    void FUN_0042ff80(Class_0072c744 *building);    // its +0x290 set, held
    Class_0072c744 *FUN_00430d00();     // and returned
    void FUN_00430d10(Class_0072bcd4 *out);     // the other buildings 0x4b2fc0 looks through
    void FUN_00430770();
    void FUN_004310b0(Type_004127b0 *point, int *direction);
    void FUN_00430ba0(Class_0072c744 *building);    // its +0x290 set, held, and its tile's
                                        // bit 18 (DAT_008dc8a0) with it
    void FUN_00431170(Class_0072b6fc *object);
    void FUN_00431220(Class_0072b6fc *object);      // and removed
    void FUN_00431d10(Class_007377f4 *vehicle);     // one that brings ammunition loaded
    void FUN_00431650(Class_0073d150 *other, Class_0073d150 *object);   // a pair out of
                                        // its +0x2d0
    int FUN_00431940(Class_0073d150 *object);
    __forceinline int ammunition(int id);
    void FUN_0042fe60(Class_0072d8d4 *weapon);
    void FUN_0042fbc0();
    void FUN_00433760(Class_0072b6fc *unit);
    __forceinline void fill(Class_0072d8d4 *weapon);
    __forceinline void refill(Class_0072d8d4 *weapon);
    void FUN_0041a410(int on, int x, int y, int direction);     // its tiles' bits 12 to 14
                                        // set to 4, or cleared
    void FUN_0041b2a0(int a);           // 0x547ad0 for each of its tiles
    WORD FUN_0042f4c0(Type_004127b0 position);
    void FUN_0041ce60();                // put on the map from a saved game
    void FUN_0042f870();                // 363
    void FUN_0042e010(Class_00733b90 *part, int b);     // 360: given to another player
    void FUN_00422170();                // those that go with it destroyed soon after it
    int FUN_00425db0();
    int FUN_00432bd0(Class_0072b6fc *unit);     // whether it can reach one that waits
    int FUN_00433270();                 // whether those that wait need a load's worth
    void FUN_0041b520();
    __forceinline void destroy_wall(Class_00733b90 *part);
    __forceinline void doom(int ticks);
    __forceinline void drop_source();   // its +0x10c let go of
    Class_0072b6fc *FUN_00432d30();     // the nearest of its idle units
    int FUN_00433130(const Type_00433130 *unit);    // what its distance costs
    void FUN_004313d0(Class_0073d150 *object, unsigned tick, int a);     // an object to one of
                                        // kind 8 (tick -1 for now)
    int FUN_004315d0(Class_0073d150 *object);
    void FUN_004318f0(int id, int count);
    void FUN_00431a80();
    void FUN_00433000(int *all, int *idle);
    void FUN_00434580(const Type_004127b0 *position, int direction, Type_004127b0 *point,
                      int *out);
    void FUN_00434600(Type_004127b0 *point, int *direction);    // where the transport
                                        // waits by it (0x473090)
    int FUN_00434680();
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
    void FUN_00434770(int x, int y, int kind);      // rain, snow, a storm, meteors or
                                        // wind there
    int FUN_004273f0();
    void FUN_0042fab0();                // 356
    int FUN_0042d460(const Type_004127b0 *point, int x, int y); // whether a tile isn't on its
                                        // way to a point
    void FUN_00430400(Class_0072b6fc *vehicle);           // 334
    void FUN_00434a60(int a);
    int FUN_00434b00();
    // What a unit that waits is brought, and what it weighs and costs: 0 there
    // isn't room or money for any, 1 it needs none, 2 for a part, 3 all of it
    // (src/buildingloads.cpp)
    BYTE FUN_004324b0(Type_00437b30 *waiting, int room, int money, Type_0054c470 *what,
                      int *weight, int *cost);
    // Only in Lost Souls (src/buildinglater.cpp)
    int LS_00430bf0(Class_0073619c *vehicle);   // 366: whether a vehicle can come in
    int FUN_00437920(Class_0072b6fc *vehicle, int a, int b);    // its next step, or what to do
    int LS_00434e50();                  // its recycle percent
    void LS_00434e80();                 // taken down, with those it carries
    void LS_00435120();                 // left where a transport hung it
    void LS_00435370();                 // let fall to the ground
    void LS_004353b0();
    void LS_004353d0(BYTE how);         // its weapons of the kind 10 told to look for targets
    int LS_00435480();                  // themselves; whether they do
    void FUN_00434b30(Class_00731024 *commands);    // 395: those it can be given now added
    int LS_00439b50(int command);       // whether it can be given a command

    // The base's (src/unit.h)
    void FUN_00410520(int a);           // slots 309 and 310
    void FUN_00410560(int a);
    void FUN_004157b0();                // +4's bit 8 set: to be shown again
    int FUN_0040c020(int id);           // slot 6
    Class_00730aec *FUN_0040d780(int a, int b);     // slot 64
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
            field_34[animation] = frame;
    }
    __forceinline void exit_at(const Type_004127b0 *position, int direction,
                               Type_004127b0 *point, int *out);     // 0x434580's
    // The same where it's known to have some
    __forceinline int has_charge()
    {
        if ((unsigned)field_190 > 0)
            return (unsigned)(field_19c * 100) / (unsigned)field_190 > 1;
        return 0;
    }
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
            WORD players = field_58 | field_bc;
            if (players != field_130) {
                field_130 = players;
                for (int i = 0; i < 2; i++)
                    if (field_124[i])
                        field_124[i]->FUN_0054b6f0(field_130);
            }
        }
    }

    int (Class_0072c744::*field_f4)();  // what it does in a tick, by its kind (0x4180b0)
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
    Class_007367d0 *field_124[2];       // two objects of its own, held, told who sees it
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
    int field_170;                      // the percentage it was given by (0x423020)
    int field_174;                      // whether it's a source itself
    Class_0072bcd4 *field_178;          // while it is: the buildings of kinds 1 to 4 it
                                        // supplies
    Class_0072bcd4 *field_17c;          // and the others
    int field_180;                      // as a source: what it has, and in stock (+0x188),
    int field_184;                      // and what's taken of each
    int field_188;
    int field_18c;
    int field_190;
    BYTE unknown_194[4];
    int field_198;
    int field_19c;
    int field_1a0;                      // its state's ticks
    int field_1a4;                  // the +0x10 of 0x42f330's when +0x1a0 was last set
                                        // by it (Lost Souls' 0x42fcd0)
    Class_0072b6a0 field_1a8;           // the records it's to make, in turn
    int field_1bc;                      // the one it's making, or -1
    int field_1c0;
    int field_1c4;                      // money
    int field_1c8;                      // an index in field_1a4, or -1
    BYTE field_1cc;
    BYTE unknown_1cd[3];
    Class_0072b6fc *field_1d0;          // held: the vehicle it's letting out
    int field_1d4;                      // whether that's to be sent to +0x1d4 (0x430150)
    Type_004127b0 field_1d8;            // a position (0x4346e0)
    BYTE unknown_1de[2];
    int field_1e0;                      // the ticks to the next piece of money
    int field_1e4;                      // whether the last couldn't be paid
    int field_1e8;                      // what goes, or comes, at a time,
    int field_1ec;                      // has so far,
    int field_1f0;                      // and will in all
    BYTE field_1f4;                     // which of two slots is next (0x42e850)
    BYTE unknown_1f5[3];
    int field_1f8;                      // reserved, for 400 ticks from +0x1f8
    unsigned field_1fc;
    Type_004127b0 field_200;            // the tile it mines (0x423470)
    BYTE unknown_206[2];
    int field_208;
    int field_20c;
    int field_210;
    BYTE field_214;
    BYTE unknown_215[3];
    int field_218;                      // money to go
    int field_21c;                      // money it holds, in kinds 0xb and 0x1f: GetMoney's
                                        // 0x4c9280 adds it to the player's
    int field_220;
    int field_224;                      // an id: what it shoots (0x42f060)
    Class_0073d150 *field_228;          // held
    int field_22c;                      // whether it has a point to shoot at,
    Type_004127b0 field_230;            // which is this
    BYTE unknown_236[2];
    Class_00730aec *field_238;          // held
    Type_004127b0 field_23c;
    BYTE unknown_242[2];
    int field_244;                      // its direction
    int field_248;
    RECT field_24c;                     // the tiles it makes level as it's put up
    int field_25c;                      // 0x422480's, with +0x122; the ticks it takes to put
                                        // up, or -1 to take down
    int field_260;                      // the height it goes down to (0x428430), or makes
                                        // them
    DWORD field_264;                    // slot 62's two words (0x422480); how much of it a
                                        // tick does
    Class_0072cd50 *field_268[2];       // for each of the next two: objects (0x42be60)
    Class_0072c744 *field_270[2];       // held
    int field_278[2];                   // whether each is on
    BYTE field_280;
    BYTE unknown_281[3];
    int field_284;
    Class_0073933c *field_288;          // held: the transport for its money
    int field_28c;
    int field_290;                      // money (0x4240e0)
    Class_0072c744 *field_294;          // held
    int field_298;
    int field_29c;                      // 1 for both of a pair just set down (0x42ad00)
    BYTE field_2a0;
    BYTE unknown_2a1[3];
    Class_0072cd60 *field_2a4;          // while it has any: a list of units
    int field_2a8;                      // an id, or -1
    Class_0072cd00 field_2ac;           // objects with their orders, waiting
    Class_0072cd00 field_2c0;           // and others
    Class_0072ccf0 field_2d4;           // pairs of objects
    int field_2e8;                      // 0x4cbae0 and 0x4cf3e0 set it
    BYTE field_2ec[3];                  // three bytes 0x434770 takes
    signed char field_2ef;              // 0x434a60's, or -1
    int field_2f0;                      // the AI's number for it: a kind of its own in the
                                        // high word (0x5857b0), its number of it in the low
};

// Whether a building's player lets another's part see it: the part's player's
// +0x30 and this part's players (+0x24)
__forceinline int Class_0072c744::shares_with(Class_0072b6fc *other)
{
    Class_00733b90 *theirs = other->FUN_00477690();
    Class_00733b90 *part = FUN_00477690();
    if (!theirs)
        return 0;
    int shared = theirs->field_8->field_30 & part->field_20;
    return shared;
}

extern "C" const int DAT_00757140[257];         // arctangents

// The direction of a line, 256 a turn: 0 up the map, 0x40 along it
static __forceinline int direction_of(int x, int y)
{
    if (y == 0)
        return x < 0 ? 0xc0 : 0x40;
    if (x == 0)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return DAT_00757140[(y << 8) / x] + 0x40;
            return 0x80 - DAT_00757140[(x << 8) / y];
        }
        if (x > -y)
            return (0x40 - DAT_00757140[-((y << 8) / x)]) & 0xff;
        return DAT_00757140[-((x << 8) / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-((y << 8) / x)];
        return DAT_00757140[-((x << 8) / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[(y << 8) / x] + 0xc0;
    return 0x100 - DAT_00757140[(x << 8) / y];
}

#endif
