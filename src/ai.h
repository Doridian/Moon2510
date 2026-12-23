// The computer player. Class_0073aa64 is what a player makes at +0x58, for
// the whole game: which production records it orders by role, and what to
// research. Class_0073ab3c is what the player's part in a level makes at
// +0x12c: what it builds, orders and does with its units there. Only what
// our code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_AI_H
#define E2150_AI_H

#include "array.h"
#include "counted.h"
#include "part.h"
#include "collection.h"
#include "command.h"
#include "research.h"
#include "params.h"

class Class_00730a1c;
class Class_00730aec;
class Class_00733594;
class Class_00733b90;
class Class_0072b6fc;
class Class_0072c744;
class Class_0072dd94;
class Class_0073d078;
class Class_007372b8;
class Type_006ce670;

// The vtables the arrays' destructors start with, the array template's by its
// element (they end with their root's, Class_0072b394's): the array classes
// themselves derive from it and add the streams' slots
class Class_0073aad8 { public: static const Vftable vftable; };
class Class_0073aae8 { public: static const Vftable vftable; };
class Class_0073aaf8 { public: static const Vftable vftable; };
class Class_0073ab08 { public: static const Vftable vftable; };
class Class_0073ab18 { public: static const Vftable vftable; };
class Class_0073ab28 { public: static const Vftable vftable; };
class Class_0073abb0 { public: static const Vftable vftable; };
class Class_0073abc0 { public: static const Vftable vftable; };
class Class_0073abd0 { public: static const Vftable vftable; };
class Class_0073abe0 { public: static const Vftable vftable; };
class Class_0073abf0 { public: static const Vftable vftable; };
class Class_0073ac00 { public: static const Vftable vftable; };

// What Class_0073aa64 knows of the parameter entries it could research
// (0x575620 goes through the groups by type: 0x5751d0, 0x575520, 0x574ea0,
// 0x574b90): each its entry's id, the time (0x574830) and cost of what's
// left to research for it, 0 for none and 0x10000 or more for never, and
// some of the entry's values, by their offsets
struct Type_00577c30 {
    // A new element's id is -1
    Type_00577c30() : field_0(0xffffffff) {}

    unsigned field_0;                   // the entry's id
    unsigned field_4;                   // the time to research it
    unsigned field_8;                   // from +0x78, +0x7c and +0x5c (0x5751d0)
    unsigned field_c;                   // from those and +0x84, or 0 with +0x80
    unsigned field_10;                  // from those and +0x88
    unsigned field_14;                  // the entry's +0x68: what Type_00577e10's
                                        // field_8 is compared with (0x573ae0)
    unsigned field_18;                  // its +0x74
    unsigned field_1c;                  // the cost to research it
    unsigned field_20;                  // its +0x3c, a mask 0x52c2c0 matches
    unsigned field_24;                  // its +0x40
};
struct Type_00577e10 {
    Type_00577e10() : field_0(0xffffffff) {}

    unsigned field_0;                   // the entry's id
    unsigned field_4;                   // the time to research it
    unsigned field_8;                   // its +0x54
    unsigned field_c;                   // its +0x84
    unsigned field_10;                  // its +0x74
    unsigned field_14;                  // the cost to research it
};
struct Type_00577ff0 {
    Type_00577ff0() : field_0(0xffffffff) {}

    unsigned field_0;                   // the entry's id
    unsigned field_4;                   // the time to research it
    unsigned field_8;                   // the cost to research it
    unsigned field_c;                   // bits by its kind (0x574ea0): 1, 2, 4 and 8 by
                                        // 0x47b230, 0x100 to 0x1000
    int field_10;                       // how many of field_14 and field_18 there are
    unsigned field_14;                  // its +0x6c and +0x70, masks 0x52c2c0 matches
    unsigned field_18;                  // with Type_00577c30's field_20
    unsigned field_1c;                  // its +0x38
    unsigned field_20;                  // its +0x40
};
struct Type_00574b90 {
    Type_00574b90() : field_0(0xffffffff) {}

    unsigned field_0;                   // the entry's id
    unsigned field_4;                   // the time to research it
    unsigned field_8;                   // the cost to research it
    unsigned field_c;                   // 0 or 1 by its kind, or its +0x4c (0x574b90)
    unsigned field_10;                  // its +0x3c
    unsigned field_14;                  // its +0x40
};
struct Type_00577a80 {
    unsigned field_0;                   // the entry's id
    unsigned field_4;                   // the time to research it
    unsigned field_8;                   // the cost to research it
};

// Their arrays (0x14 bytes each; the shape of MFC's CArray)
class Class_0073aac8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577060(Class_0073d078 *stream);
    virtual int FUN_005771e0(Class_0073d078 *stream);
    virtual Class_0073aac8 *FUN_005781d0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_00577c30(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_00577c30(size, -1, 1);
    }

    typedef Type_00577c30 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The groups of type 3's
class Class_0073aab8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577340(Class_0073d078 *stream);
    virtual int FUN_00577470(Class_0073d078 *stream);
    virtual Class_0073aab8 *FUN_00573820(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_00577e10(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_00577e10(size, -1, 1);
    }

    typedef Type_00577e10 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Type 1's
class Class_0073aaa8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577580(Class_0073d078 *stream);
    virtual int FUN_005776f0(Class_0073d078 *stream);
    virtual Class_0073aaa8 *FUN_00573860(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_00577ff0(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_00577ff0(size, -1, 1);
    }

    typedef Type_00577ff0 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Type 6's that aren't of the kind 0x802 (0x574b90)
class Class_0073aa98 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577840(Class_0073d078 *stream);
    virtual int FUN_00577970(Class_0073d078 *stream);
    virtual Class_0073aa98 *FUN_005738a0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_00577e10(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_00577e10(size, -1, 1);
    }

    typedef Type_00574b90 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// And those that are
class Class_0073aa78 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577840(Class_0073d078 *stream);
    virtual int FUN_00577970(Class_0073d078 *stream);
    virtual Class_0073aa78 *FUN_00578210(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_00577e10(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_00577e10(size, -1, 1);
    }

    typedef Type_00574b90 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Types 7's and 4's
class Class_0073aa88 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00577a80(Class_0073d078 *stream);
    virtual int FUN_00577b70(Class_0073d078 *stream);
    virtual Class_0073aa88 *FUN_005738e0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_004bd970(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_004bd970(size, -1, 1);
    }

    typedef Type_00577a80 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What a player makes at +0x58 (0xe0 bytes; constructor 0x573920, given
// the player): counted, references at +4. AddResearch and 0x58db40 call
// 0x576e90 on it after a change.
class Class_0073aa64 : public Class_0073d16c {
public:
    virtual int FUN_00573a20(int a);    // its tick: field_c's bits carried out

    static const Vftable vftable;

    // The slots before are the base's: its own functions in them (its kind;
    // read from a stream, written to one; the deleting destructor)
    int FUN_0045cab0();
    int FUN_00574360(Class_0073d078 *stream);
    int FUN_00574460(Class_0073d078 *stream);
    Class_0073aa64 *FUN_005736e0(unsigned flags);

    Class_0073aa64 *FUN_00573920(Class_00730a1c *player);   // the constructor
    Class_0073aa64 *FUN_005735f0();     // the same, for a stream to fill

    // What to research
    unsigned FUN_00573a90(unsigned a, unsigned id);     // the best field_c there is in
                                        // field_64 of field_8 a, in id's group
    int FUN_00573ae0();                 // which of field_50's, by its worth, or -1
    int FUN_00573c50();                 // which of field_64's, or -1
    int FUN_00573d30(unsigned mask);    // the quickest of field_50's for the mask, or -1
    int FUN_00573db0();                 // the quickest for a field_78 there's none for
    void FUN_00573ed0();                // the best of all queued, while the queue's empty
    int FUN_00574580(int item, int *cost);  // the time to research the item and what it
                                        // needs, 0x10000 if it can't be; its cost added
    int FUN_00574830(unsigned id, int *cost);   // the same for an entry, with those
                                        // before it in its group
    int FUN_005748e0(int item);         // the item to research first for the item, -1
                                        // if the player has it, -2 if it needs itself
    int FUN_005749d0(unsigned id);      // the same for an entry
    void FUN_00574b90(Class_00730f78 *group, unsigned id);  // an entry added, by the
    void FUN_00574ea0(Class_00730f78 *group, unsigned id);  // group's type: 6, 1, 2, 3
    void FUN_005751d0(Class_00730f78 *group, unsigned id);
    void FUN_00575520(Class_00730f78 *group, unsigned id);
    void FUN_00575620();                // all of them again

    // Its production records by role, 0 to 15 (field_10)
    void FUN_005759c0(int id);          // a production record gone: the ones that name it
                                        // set to -1
    int FUN_005759f0(int role, int update);     // the role's record, chosen again first
    int FUN_00575b40(int id);           // each chosen again: the record changed to the
    int FUN_00575ca0(int id);           // best the player has now, or added; its id
    int FUN_00575e10(int id);
    int FUN_00575f80(int id);
    int FUN_005760e0(int id);
    int FUN_005762b0(int id, int role); // roles 12 and 14
    int LS_00578170(int id);            // role 15
    int FUN_00576480(int id, unsigned kinds);
    int FUN_00576620(unsigned mask, unsigned *worth, int chance, int b);
    int FUN_00576920(int id, int role);
    void FUN_00576e90();                // 0x5759f0 for each of its 16
    void FUN_00576eb0(int item);        // a research item the player now has
    int FUN_00576ee0(int player);       // whether it takes the player's offer of an
                                        // alliance (0x470000, SetAlly's)
    void FUN_00576f50(Class_0072b6fc *unit, int slot, unsigned *first, unsigned *second,
                      int b);           // the parts for a unit's slot (0x58dd80), or -1
    int FUN_00577000(int role);         // whether the role's record's entry has its +0x94

    Class_00730a1c *field_8;            // its player
    unsigned field_c;                   // bit 0: field_10 chosen again at the next tick;
                                        // bit 1: 0x575620's; both at first
    int field_10[16];                   // its production records' ids by role, or -1
    Class_0073aac8 field_50;
    Class_0073aab8 field_64;
    Class_0073aaa8 field_78;
    Class_0073aa98 field_8c;
    Class_0073aa78 field_a0;
    Class_0073aa88 field_b4;
    Class_0073aa88 field_c8;
    unsigned field_dc;                  // bits: what 0x573ed0 may research; all at first
};

// --- the computer player in a level ------------------------------------------

// The references an array holds given up, as MFC's DestructElements
template <class T>
__forceinline void give_up_elements(T **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->give_up();
}

// Type_004127b0 where its constructors are inline: cleared, or a copy
struct Inline_004127b0 {
    Inline_004127b0() : field_0(0), field_2(0), field_4(0) {}
    Inline_004127b0(const Type_004127b0 &other)
    {
        field_0 = other.field_0;
        field_2 = other.field_2;
        field_4 = other.field_4;
    }

    WORD field_0;
    WORD field_2;
    WORD field_4;
};

// A counted object held, as an array's element
struct Held_0073d150 {
    Held_0073d150() : field_0(0) {}
    ~Held_0073d150()
    {
        if (field_0)
            field_0->give_up();
    }

    Class_0073d150 *field_0;
};

// A held slot assigned another's object: read from the other slot twice, as
// an inline operator = of the holders has it
__forceinline void assign_held(Class_0073d150 *&slot, Class_0073d150 *const &other)
{
    Class_0073d150 *old = slot;
    slot = other;
    if (slot)
        ++slot->field_8;
    release(old);
}

// A building ordered (0x5855a0) or a thing asked for of one (0x57ae90),
// until it's done: who builds it, held, or 0; where; its kind and number,
// as Class_0072c744's field_2ec
struct Type_0058edd0 {
    Type_0058edd0() : field_0(0) {}
    ~Type_0058edd0()
    {
        if (field_0)
            field_0->give_up();
    }
    __forceinline Type_0058edd0 &operator=(const Type_0058edd0 &other)
    {
        assign_held(field_0, other.field_0);
        field_4.field_0 = other.field_4.field_0;
        field_4.field_2 = other.field_4.field_2;
        field_4.field_4 = other.field_4.field_4;
        field_c = other.field_c;
        return *this;
    }

    Class_0073d150 *field_0;
    Inline_004127b0 field_4;            // x and y in tiles, and 0
    int field_c;
};

// A unit ordered of a building (0x57b690): the building and field_10 held
struct Type_0058f070 {
    Type_0058f070() : field_0(0), field_10(0) {}
    Type_0058f070(Class_0073d150 *building) : field_0(building), field_10(0)
    {
        if (field_0)
            ++field_0->field_8;
    }
    ~Type_0058f070()
    {
        if (field_10)
            field_10->give_up();
        if (field_0)
            field_0->give_up();
    }
    Type_0058f070 *FUN_00590080(unsigned flags);   // the deleting destructor
    Type_0058f070 &FUN_0058fff0(const Type_0058f070 &other);    // operator =
    __forceinline Type_0058f070 &operator=(const Type_0058f070 &other)
    {
        assign_held(field_0, other.field_0);
        field_4 = other.field_4;
        field_8 = other.field_8;
        field_c = other.field_c;
        assign_held(field_10, other.field_10);
        field_14 = other.field_14;
        return *this;
    }

    Class_0073d150 *field_0;
    int field_4;                        // its role (Class_0073aa64's field_10)
    int field_8;                        // its production record's id
    int field_c;                        // 0
    Class_0073d150 *field_10;           // 0 at first
    int field_14;
};

// What 0x57d390 adds: something to build
struct Type_0058f470 {
    Type_0058f470() : field_c(0) {}
    __forceinline Type_0058f470(const Type_0058f470 &other)
        : field_0(other.field_0), field_4(other.field_4), field_8(other.field_8),
          field_c(other.field_c)
    {
        if (field_c)
            ++field_c->field_8;
        field_10 = other.field_10;
        field_14 = other.field_14;
        field_18 = other.field_18;
        field_1c = other.field_1c;
    }
    Type_0058f470 *FUN_0057d380();      // the same, out of line
    ~Type_0058f470()
    {
        if (field_c)
            field_c->give_up();
    }
    Type_0058f470 *FUN_00590100(unsigned flags);   // the deleting destructor
    Type_0058f470 &FUN_0058fda0(const Type_0058f470 &other);    // operator =
    __forceinline Type_0058f470 &operator=(const Type_0058f470 &other)
    {
        field_0 = other.field_0;
        field_4 = other.field_4;
        field_8 = other.field_8;
        assign_held(field_c, other.field_c);
        field_10 = other.field_10;
        field_14 = other.field_14;
        field_18 = other.field_18;
        field_1c = other.field_1c;
        return *this;
    }

    int field_0;
    int field_4;
    int field_8;
    Class_0073d150 *field_c;
    int field_10;
    int field_14;
    int field_18;
    int field_1c;
};

// A unit wanted (0x580070 adds one)
struct Type_0057d6b0 {
    int field_0;                        // -1, or 0x10 for role 6 (0x581a30)
    int field_4;                        // its role
};

struct Type_0058f7a0 {
    Type_0058f7a0() : field_0(0), field_4(0) {}
    ~Type_0058f7a0()
    {
        if (field_4)
            field_4->give_up();
        if (field_0)
            field_0->give_up();
    }
    __forceinline Type_0058f7a0 &operator=(const Type_0058f7a0 &other)
    {
        assign_held(field_0, other.field_0);
        assign_held(field_4, other.field_4);
        return *this;
    }
    void FUN_0058ff90();                // the destructor, out of line
    Type_0058f7a0 *FUN_004393f0(unsigned flags);    // the deleting destructor

    Class_0073d150 *field_0;
    Class_0073d150 *field_4;
};

// The arrays of those
class Class_0073aba0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0058e2d0(Class_0073d078 *stream);
    virtual int FUN_0058e470(Class_0073d078 *stream);
    virtual Class_0073aba0 *FUN_00578ec0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073aba0 *FUN_0058fbc0(unsigned flags);   // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0058edd0(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_0058edd0(size, -1, 1);
    }

    typedef Type_0058edd0 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0073ab90 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0058e530(Class_0073d078 *stream);
    virtual int FUN_0058e780(Class_0073d078 *stream);
    virtual Class_0073ab90 *FUN_00578f50(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073ab90 *FUN_0058fc50(unsigned flags);   // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0058f070(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_0058f070(size, -1, 1);
    }

    typedef Type_0058f070 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0073ab80 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0058e880(Class_0073d078 *stream);
    virtual int FUN_0058eaa0(Class_0073d078 *stream);
    virtual Class_0073ab80 *FUN_00579010(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0058f6f0();                // the destructor, out of line
    Class_0073ab80 *FUN_0058fd10(unsigned flags);   // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0058f470(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_0058f470(size, -1, 1);
    }

    typedef Type_0058f470 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0073ab70 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0058ebd0(Class_0073d078 *stream);
    virtual int FUN_0058eca0(Class_0073d078 *stream);
    virtual Class_0073ab70 *FUN_005790a0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0058f770();                // the destructor, out of line
    Class_0073ab70 *FUN_0058fe10(unsigned flags);   // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0046ae60(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_0046ae60(size, -1, 1);
    }

    typedef Type_0057d6b0 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0073ab60 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00438510(Class_0073d078 *stream);
    virtual int FUN_00438710(Class_0073d078 *stream);
    virtual Class_0073ab60 *FUN_005790e0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0058fa70();                // the destructor, out of line
    Class_0073ab60 *FUN_0058fe50(unsigned flags);   // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0058f7a0(int size, int grow, int release);   // MFC's SetSize
    __forceinline void resize(int size)
    {
        FUN_0058f7a0(size, -1, 1);
    }

    typedef Type_0058f7a0 Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Two more of the arrays of counted references (src/array.h): vehicles, a
// part's +0x40 too, which 0x4cb670 adds one to
class Class_00733c50 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);
    virtual int FUN_00474150(Class_0073d078 *stream);
    virtual Class_00733c50 *FUN_004d2710(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0058f350();                // the destructor, out of line

    __forceinline void construct()
    {
        construct_array(this);
    }

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    typedef Class_0073d150 *Element;
    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The regions seen by a search (0x1c bytes; vtable 0x73ac10): MFC's CMap by
// the region's address, inline in 0x57ebb0. The only one is at 0x9d0950.
class Class_0073ac10 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073ac10 *FUN_0058ff10(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket's number
        Class_0073d168 *field_8;        // the region
        int field_c;                    // 0
    };

    Entry **field_4;                    // the buckets, or 0
    unsigned field_8;                   // how many: 17
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    Type_006ffe20 *field_14;            // the blocks they come from
    int field_18;                       // how many a block has: 10

    static __forceinline unsigned hash(const Class_0073d168 *key)
    {
        return (unsigned)(size_t)key >> 4;
    }

    __forceinline Entry *find(const Class_0073d168 *key, unsigned &bucket)
    {
        bucket = hash(key) % field_8;
        if (!field_4)
            return 0;
        for (Entry *entry = field_4[bucket]; entry; entry = entry->field_0)
            if (entry->field_8 == key)
                return entry;
        return 0;
    }

    // MFC's Lookup
    __forceinline int lookup(const Class_0073d168 *key)
    {
        unsigned bucket;
        return find(key, bucket) != 0;
    }

    // MFC's InitHashTable
    __forceinline void init_table(unsigned size)
    {
        field_4 = (Entry **)FUN_006f32e0(size * sizeof(Entry *));
        memset(field_4, 0, size * sizeof(Entry *));
        field_8 = size;
    }

    // MFC's NewAssoc
    __forceinline Entry *new_entry()
    {
        if (!field_10) {
            // the entries start 8 bytes into a block
            Entry *entry = (Entry *)(FUN_006ffe20(&field_14, field_18, sizeof(Entry)) + 1);
            entry += field_18 - 1;
            for (int i = field_18 - 1; i >= 0; i--, entry--) {
                entry->field_0 = field_10;
                field_10 = entry;
            }
        }
        Entry *entry = field_10;
        field_10 = entry->field_0;
        field_c++;
        entry->field_8 = 0;
        entry->field_c = 0;
        return entry;
    }

    // MFC's operator []
    __forceinline int &at(Class_0073d168 *key)
    {
        unsigned bucket;
        Entry *entry = find(key, bucket);
        if (!entry) {
            if (!field_4)
                init_table(field_8);
            entry = new_entry();
            entry->field_4 = bucket;
            entry->field_8 = key;
            entry->field_0 = field_4[bucket];
            field_4[bucket] = entry;
        }
        return entry->field_c;
    }

    // MFC's RemoveAll, its elements' destructors empty
    __forceinline void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                    ;
        }
        if (field_4)
            FUN_0071e2bc(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        remove_all();
        set_vftable(this, &Class_0072b394::vftable);
    }
};

// The tiles to try, round and round
struct Type_009d6978 {
    __forceinline void clear()
    {
        field_2008 = 0;
        field_2004 = 0x800;
    }
    __forceinline void put(int tile)
    {
        int at = field_2008;
        field_2008 = (field_2008 + 1) % 0x801;
        field_0[at] = tile;
    }
    __forceinline int take()
    {
        int at = field_2004;
        field_2004 = (field_2004 + 1) % 0x801;
        return field_0[at];
    }

    int field_0[0x801];                 // x and y << 16
    int field_2004;                     // the next to try
    int field_2008;                     // where the next goes
};

// A bit a tile: put there already
struct Type_009d8988 {
    __forceinline int has(int tile) { return field_0[tile >> 5] & 1 << (tile & 31); }
    __forceinline void add(int tile) { field_0[tile >> 5] |= 1 << (tile & 31); }

    unsigned field_0[256 * 256 / 32];
};

extern "C" Type_009d6978 DAT_009d6978;
extern "C" Type_009d8988 DAT_009d8988;

// What a player's part in a level makes at +0x12c (0x2cc bytes;
// constructor 0x579570, given the part)
class Class_0073ab3c : public Class_0073d16c {
public:
    virtual int FUN_0057a430(int a);    // its tick

    static const Vftable vftable;

    // The slots before are the base's: its own functions in them
    int FUN_0045cb90();
    int FUN_0057a710(Class_0073d078 *stream);
    int FUN_0057aa60(Class_0073d078 *stream);
    Class_0073ab3c *FUN_00578e90(unsigned flags);
    void FUN_00579900();                // the destructor

    Class_0073ab3c *FUN_00579570(Class_00733b90 *part); // the constructor
    Class_0073ab3c *FUN_00578b10();     // the same, for a stream to fill
    void FUN_00579c80(Type_006ce670 *script);   // its script set, and told its part
    void FUN_00579ca0(Class_0073a940 *level);   // a level gone
    int FUN_0057a420();                 // whether the computer doesn't play it

    // Buildings
    Class_0072c744 *FUN_005784a0(int number);   // the one with the number
                                        // (Class_0072c744's field_2ec), or 0
    int FUN_005785a0(unsigned kind);    // how many there are of the number's kind
    void FUN_005786b0();                // the tiles near some of them, into 0x9d0970
    const char *FUN_0057b290(int kind); // the parameter entry's name of a building's kind,
                                        // for the player's race, or 0
    // A builder that's free (field_48's first alone is tried), or 0; for
    // race 3, 1 if there's room to order the building, else 0
    Class_0073d150 *FUN_0057afd0(const Class_007372b8 *building);
    void FUN_0057adf0(Class_0072b6fc *unit, int x, int y, int entry, int number);  // the
                                        // unit told to build it (0x1c)
    void FUN_0057b1c0(int x, int y, int entry, int number); // the same by a builder that's
                                        // free, or by 0x124 for race 3
    void FUN_0057ae90(int number, WORD x, WORD y);  // a building told 0xf9 for the point
    int FUN_0057b690(int unused, int a, int role);  // the role's record ordered (0x105) of a
                                        // building free to make it; whether one was
    void FUN_0057c510(int a);           // its enemies found, and its units told of them
    // The place nearest a point that a function says is right for an
    // object, with a way there from a builder's if it's asked for: 0 without
    // one. First only from tiles that can be come to, then any
    int FUN_00582f30(Class_0072c744 *object, int x, int y, int *out_x, int *out_y,
                     int (__stdcall *right)(Class_0072c744 *object, const int *x, const int *y),
                     int reached);
    int FUN_0057d390(int kind, int number, int c, int d, int priority);    // a building to
                                        // be built, if the player may; whether it may
    Type_0058f470 *FUN_0057ceb0(int priority);  // one added to field_1d0: at the end for
                                        // 0, else after the first
    void FUN_0057cbd0(int a);           // the tiles the part's buildings and what's ordered
                                        // take marked (DAT_009d4978)
    void FUN_0057b940(Class_0072c744 *building, int x, int y, int a);  // those one takes
    void FUN_0057be70(Class_0072c744 *building);    // enemies near one of its buildings:
                                        // kept in field_ac, and a tower meant to be built
    void FUN_0057c160();                // a tower meant to be built if there are few
    void FUN_0057fc50();                // its builders without a region counted out
    void FUN_00581a30();                // its transporters: wanted, and matched with the kind 0x10
    void FUN_00581de0();                // the kinds 0xb to 0xe meant to be built as the enemy has
    void FUN_00586280();                // power for the buildings without: what makes it
    void FUN_00580b30();                // the kind 0x17 told to fire at its enemy's buildings
    void FUN_00580830();                // the same for the kind 0x17
    void FUN_00578850(Type_004127b0 *point);    // its middle: a building, a builder, its
                                        // starting point or the level's middle, in tiles
    void FUN_00588000();                // field_1f8's commands given, and it emptied
    void FUN_005855a0(Class_0073d150 *unit, WORD x, WORD y, int entry, int number);
    void FUN_005856a0(unsigned x, unsigned y);  // the building ordered at the point
                                        // taken off its orders
    void FUN_005857b0(unsigned x, unsigned y, Class_0072c744 *building);
    void FUN_00585110(Class_0072c744 *building);    // a building added
    void FUN_00585ab0(Class_0072c744 *building);    // and removed
    // The point's order given again by a chance of 13 in 17, else given up;
    // with a building, something asked for of it (0xf9); without, a building
    // to be built (0x1c, or 0x124 for race 3)
    void FUN_00585140(unsigned x, unsigned y, int c, int d, int entry, Class_0073d150 *building);
    void FUN_00586120(Class_0072c744 *a, Class_0072c744 *building);    // one of field_30's
                                        // added

    // Units
    void FUN_00579230(Class_00733c60 *groups, int count);   // how many groups there are
    void FUN_00580070();
    void FUN_00580330();                // builders wanted while there are few
    void FUN_00582160();
    void LS_00580870(int *x, int *y);           // the tile nearest its starting point that can
                                        // be driven on
    int FUN_0057d6b0();                 // the first it can of what's to be built, or asked
                                        // for of a building, ordered; 0 if there was none
    void FUN_00581020();                // what brings money in, by its race: the buildings and
                                        // the units wanted, and those units sent to them
    void FUN_0057f040();                // its groups sent at the enemy: something of it chosen,
                                        // or out of a fight that goes on too far from home
    int LS_00580da0(Class_00730aec *unit);      // whether a unit is by its starting point
    int LS_00580e60(int player);        // its units of role 15 sent for the player's hero, or
                                        // back home: 0 if there's none to fetch
    void LS_005820a0();                 // four units of role 15 wanted
    void LS_00583d10();                 // its transporters shared out between the kind 0x10
    // A vehicle put into a group without one of the kind 0x20c00101
    int LS_00586400(Class_0072b6fc *vehicle, Class_00733c60 *first, Class_00733c60 *second);
    void FUN_0058dd80(Class_0072c744 *unit);    // its mounts' parts changed for better ones
    void FUN_0057e850();                // its enemy chosen again
    Class_00733b90 *FUN_00580650();     // its enemy's part in the level
    int FUN_005806b0();
    int FUN_00583aa0(Class_00733c60 *groups, int most);     // the last group of fewer units
                                        // that's not empty or is the only one, or -1
    void FUN_00583b40(Class_00733594 *group, Class_0072b6fc *vehicle, int index);
    void FUN_00583bf0(Class_00733c60 *first, Class_00733c60 *second, Class_0072b6fc *vehicle,
                      int most);
    int FUN_00583ca0(Class_0072b6fc *vehicle, Class_00733c60 *first, Class_00733c60 *second);
    int FUN_00583e10(Class_0072b6fc *vehicle, Class_00733c60 *first, Class_00733c60 *second);
                                        // into the first group without one of its kind
    int FUN_00586250(Class_00733c60 *groups);   // how many units the groups have
    void FUN_00585be0(Class_0073d150 *unit);    // taken out of field_d4
    void FUN_00583fd0(Class_0072b6fc *vehicle, Class_0073d150 *maker);  // one added
    void FUN_00585ed0(Class_0072b6fc *vehicle); // and removed
    void FUN_0058e010(int bits, int set);   // field_1c4's (AIEnableFeatures')
    void FUN_005881b0();                // its bit 0 cleared, and the others told by a text
    // The object put on the map at a point, for the AI's player; 0 if it
    // couldn't be (0x588630 tries twice)
    int FUN_00583620(Class_0073d150 *object, int a, int x, int y, int *b, int *c);

    int FUN_00580320(int player);       // whether bit 31 of field_1c4 is clear

    Class_0073aba0 field_8;             // the buildings ordered
    Class_0073aba0 field_1c;            // what 0x57ae90 asked for
    Class_0073ab90 field_30;            // the units ordered
    Class_00733b90 *field_44;           // its part (the constructor's argument)
    Class_00733c50 field_48;            // its builders (0x57afd0)
    Class_00733c50 field_5c;
    Class_00733c50 field_70;
    Class_00733c50 field_84;
    Class_00733c50 field_98;
    Class_0072b384 field_ac;
    Class_00733c50 field_c0;
    Class_00733c50 field_d4;
    int field_e8;                       // for race 3, what's on order: 3 for a building with
                                        // +0x5c 0, 1 for others; 0x57afd0 keeps it under 7
    int field_ec;                       // a player's number, ChooseEnemy's; -1 at first
    Class_0072cd10 field_f0;            // SetPointToAssemble's points
    Class_0072cd10 field_104;           // SetPointToGuard's
    Class_0072cd10 field_118;           // SetPointToQuarter's
    Class_0072cd10 field_12c;           // SetPointToAvoid's
    int field_140;                      // 0 to 31: 0x58d2b0 sets it
    int field_144;                      // 0 to 31: 0x58d2e0 sets it
    int field_148;                      // 0 to 31: 0x58d310 sets it
    Class_00733c60 field_14c;           // 0x58d340 hands one to 0x579230
    Class_00733c60 field_160;           // 0x58d3c0's
    Class_00733c60 field_174;           // 0x58d380's
    Class_00733c60 field_188;           // 0x58d400 hands one to 0x579230
    Class_00733c60 field_19c;           // 0x58d480's
    Class_00733c60 field_1b0;           // 0x58d440's
    unsigned field_1c4;                 // features: AIEnableFeatures sets and clears its bits
                                        // but 0, 2 and 3
    unsigned field_1c8;                 // bit 31: Defeat clears it, and calls 0x6958c0
    unsigned field_1cc;                 // bits: 1, 0x57a430's and 0x580070's; 0 at first
    Class_0073ab80 field_1d0;           // what to build
    Class_0073ab70 field_1e4;           // the units wanted
    Class_0073ab60 field_1f8;
    Class_0073ab50 field_20c;           // 0x58d8f0 empties it
    int field_220[33];                  // 0 at first
    int field_2a4;                      // 0x58dfc0 sets it, above 200 only
    Type_004127b0 field_2a8;            // 0x8000 each at first
    BYTE unknown_2ae[2];
    Class_0072b6a0 field_2b0;           // 0x58d980 adds to it, 0x58dad0 empties it
    BYTE unknown_2c4[4];                // not set by the constructor
    Type_006ce670 *field_2c8;           // its script, running: 0x58d4c0 sets it
};

extern "C" int DAT_009da990;            // what the next building is turned by, 0 to 3 (0x57e240)
extern "C" int DAT_00749874;            // whether the AI's natives work
extern "C" const char DAT_007498a8[];   // AIEnableFeatures
extern "C" const char DAT_007498c8[];   // the AI players' scripts' directory
extern "C" const char DAT_00745498[];   // the scripts' extension
extern "C" const char DAT_00749d64[];   // the key of the text Defeat shows the others

#endif
