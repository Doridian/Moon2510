// What the units' base class (CActive, src/unitbase.cpp) and its own
// base (PlacedObject, src/unitroot.cpp) hold and use: the parts at +0x48,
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
static CountedObject *const g_null_object_active = 0;
static CountedObject *const g_null_object_unitbase = 0;

// By cell, the bits of the players with a stake in it (DAT_0088a0a0's), the
// top bit for objects of no player (0x5474c0)
extern "C" WORD g_player_stakes[];

// The ranks' values (0x40d030 copies them from the parameters' group 9):
// what each adds, in hundredths or tiles, by rank
extern "C" int g_rank_values[9][6];
// How many destroyed enemies take a unit to each rank
extern "C" int DAT_00740fd0[9];

// An empty function, where the game's debug output was: a text and its values
extern "C" void __cdecl FUN_004a7da0(const char *text, ...);

// A part of a unit, held at its base's +0x48 (0x44 bytes)
class UnitPart : public MapObject {
public:
    static const Vftable vftable;

    virtual int FUN_0055aea0(PlacedObject *owner);

    UnitPart *construct();              // the constructor
    void take_off_map();                // off the map, if it's on it

    // Its own functions in the bases' slots (src/unitpart.cpp)
    UnitPart *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    void own_release_held();            // 5
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    int own_put_at_tile(int x, int y, int layer, int d, int flags);  // 13: put on the map
};

__forceinline int size_of(int value)
{
    return value < 0 ? -value : value;
}

// How far apart two places are, about: the longer way and half the shorter
__forceinline int far_apart(const Position &a, const Position &b)
{
    int down = size_of(a.y - b.y);
    int across = size_of(a.x - b.x);
    return across < down ? across / 2 + down : down / 2 + across;
}

// The array the units look for others in (g_found_units; its elements 8 bytes):
// a unit, held, and what it's ordered by
struct FoundUnit {
    FoundUnit()
    {
        unit = 0;
        distance = 0x7fffffff;
    }
    FoundUnit(const FoundUnit &other)
    {
        unit = other.unit;
        if (unit)
            unit->references++;
        distance = other.distance;
    }
    __forceinline FoundUnit &operator=(const FoundUnit &other)
    {
        set(other.unit);
        distance = other.distance;
        return *this;
    }
    // Its object set, the one before let go of
    __forceinline void set(CountedObject *object)
    {
        CountedObject *old = unit;
        unit = object;
        if (object)
            object->references++;
        let_go(old);
    }
    ~FoundUnit()
    {
        let_go(unit);
    }
    // The copy constructor and the assignment, out of line
    FoundUnit *FUN_004559a0(const FoundUnit *other);
    FoundUnit *FUN_004a58b0(const FoundUnit *other);

    CountedObject *unit;
    int distance;
};

// Arrays of them (0x14 bytes, and the order after), known by their vtables:
// the first the sorted one's base, whose destructor stores it
class FoundUnitArray {
public:
    typedef FoundUnit Element;

    virtual unsigned class_bits();
    virtual int FUN_004157c0(Stream *stream);           // read, and
    virtual int FUN_00415930(Stream *stream);           // written: 1
    virtual FoundUnitArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    FoundUnit *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class SortedFoundUnitArray : public FoundUnitArray {
public:
    SortedFoundUnitArray *own_deleting_destructor(unsigned flags);  // its deleting destructor
    void sort(int first, int last);                 // sorted (quicksort); last -1: all

    static const Vftable vftable;

    int (__stdcall *is_before)(const FoundUnit *a, const FoundUnit *b);         // whether a
                                        // is before b
};
extern "C" SortedFoundUnitArray g_found_units;
extern "C" int __stdcall FUN_00415b80(const FoundUnit *a, const FoundUnit *b);

extern "C" FoundUnit *g_found_unit_elements;  // its elements
extern "C" int g_found_unit_count;          // how many
extern "C" int g_next_found_unit;           // the one the next call gives (CActive::own_next_found_unit)

// A cell's counts of a player's live objects, and the players' bits
__forceinline void count_in(int x, int y, int player)
{
    int cell = y * GRID_WIDTH + x;
    DAT_0088a0a0[cell][player]++;
    g_player_stakes[cell] |= 1 << player;
}
__forceinline void count_out(int x, int y, int player)
{
    int cell = y * GRID_WIDTH + x;
    if (--DAT_0088a0a0[cell][player] == 0)
        g_player_stakes[cell] &= ~(1 << player);
}

// An entry's values by its id: the group's index in the high word, the
// entry's in the low
__forceinline ParameterValue *entry_values(int id)
{
    return g_parameters.groups.elements[id >> 16].entries[id & 0xffff].values;
}

#endif
