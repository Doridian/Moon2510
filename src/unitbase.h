// What the units' base class (Class_0072b6fc, src/unitbase.cpp) and its own
// base (Class_007372b8, src/unitroot.cpp) hold and use: the parts at +0x48,
// the weapons, the ranks, the cells' counts.
#ifndef E2150_UNITBASE_H
#define E2150_UNITBASE_H

#include "unit.h"
#include "array.h"
#include "mission.h"
#include "objects.h"
#include "params.h"
#include "vehicle.h"
#include "weapon.h"

// The null objects the units store in a slot they clear: 0, in .rdata
static Class_0073d150 *const DAT_0072b6d8 = 0;
static Class_0073d150 *const DAT_007372a4 = 0;

// By cell, the bits of the players with a stake in it (DAT_0088a0a0's), the
// top bit for objects of no player (0x5474c0)
extern "C" WORD DAT_008880a0[];

// The ranks' values (0x40d030 copies them from the parameters' group 9):
// what each adds, in hundredths or tiles, by rank
extern "C" int DAT_0075e178[9][6];
// How many destroyed enemies take a unit to each rank
extern "C" int DAT_00740fd0[9];

// An empty function, where the game's debug output was: a text and its values
extern "C" void __cdecl FUN_004a7da0(const char *text, ...);

// A part of a unit, held at its base's +0x48 (0x44 bytes)
class Class_00739ec0 : public Class_00730aec {
public:
    static const Vftable vftable;

    virtual int FUN_0055aea0(Class_007372b8 *owner);

    Class_00739ec0 *FUN_0055ae50();     // the constructor
    void FUN_0055afe0();                // off the map, if it's on it

    // Its own functions in the bases' slots (src/unitpart.cpp)
    Class_00739ec0 *FUN_0055ae70(unsigned flags);   // 3: the deleting destructor
    void FUN_0055af40();                // 5
    int FUN_0055af60(Class_0073d078 *stream);   // 1: read
    int FUN_0055afa0(Class_0073d078 *stream);   // 2: written
    int FUN_0055aed0(int x, int y, int layer, int d, int flags);    // 13: put on the map
};

__forceinline int size_of(int value)
{
    return value < 0 ? -value : value;
}

// How far apart two places are, about: the longer way and half the shorter
__forceinline int far_apart(const Type_004127b0 &a, const Type_004127b0 &b)
{
    int down = size_of(a.field_2 - b.field_2);
    int across = size_of(a.field_0 - b.field_0);
    return across < down ? across / 2 + down : down / 2 + across;
}

// The array the units look for others in (0x75e160; its elements 8 bytes):
// a unit, held, and what it's ordered by
struct Type_0075e160 {
    Type_0075e160()
    {
        field_0 = 0;
        field_4 = 0x7fffffff;
    }
    Type_0075e160(const Type_0075e160 &other)
    {
        field_0 = other.field_0;
        if (field_0)
            field_0->field_8++;
        field_4 = other.field_4;
    }
    __forceinline Type_0075e160 &operator=(const Type_0075e160 &other)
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
        let_go(old);
    }
    ~Type_0075e160()
    {
        let_go(field_0);
    }
    // The copy constructor and the assignment, out of line
    Type_0075e160 *FUN_004559a0(const Type_0075e160 *other);
    Type_0075e160 *FUN_004a58b0(const Type_0075e160 *other);

    Class_0073d150 *field_0;
    int field_4;
};

// Arrays of them (0x14 bytes, and the order after), known by their vtables:
// the first the sorted one's base, whose destructor stores it
class Class_0072b6ec {
public:
    typedef Type_0075e160 Element;

    virtual unsigned FUN_00404110();
    virtual int FUN_004157c0(Class_0073d078 *stream);   // read, and
    virtual int FUN_00415930(Class_0073d078 *stream);   // written: 1
    virtual Class_0072b6ec *FUN_004162b0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00415ba0(int size, int grow, int release);     // MFC's SetSize

    Type_0075e160 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0072b6dc : public Class_0072b6ec {
public:
    Class_0072b6dc *FUN_00415b10(unsigned flags);   // its deleting destructor
    void FUN_00415e30(int first, int last);         // sorted (quicksort); last -1: all

    static const Vftable vftable;

    int (__stdcall *field_14)(const Type_0075e160 *a, const Type_0075e160 *b);  // whether a
                                        // is before b
};
extern "C" Class_0072b6dc DAT_0075e160;
extern "C" int __stdcall FUN_00415b80(const Type_0075e160 *a, const Type_0075e160 *b);

extern "C" Type_0075e160 *DAT_0075e164;     // its elements
extern "C" int DAT_0075e168;                // how many
extern "C" int DAT_00740ff4;                // the one the next call gives (0x4141e0)

// A cell's counts of a player's live objects, and the players' bits
__forceinline void count_in(int x, int y, int player)
{
    int cell = y * GRID_WIDTH + x;
    DAT_0088a0a0[cell][player]++;
    DAT_008880a0[cell] |= 1 << player;
}
__forceinline void count_out(int x, int y, int player)
{
    int cell = y * GRID_WIDTH + x;
    if (--DAT_0088a0a0[cell][player] == 0)
        DAT_008880a0[cell] &= ~(1 << player);
}

// An entry's values by its id: the group's index in the high word, the
// entry's in the low
__forceinline Type_00550230 *entry_values(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_18;
}

#endif
