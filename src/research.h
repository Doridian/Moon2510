// A player's research and production (Class_00735134, the player's +0x54):
// which research items it has, and the records of what it can produce.
#ifndef E2150_RESEARCH_H
#define E2150_RESEARCH_H

#include "array.h"

class Class_00730a1c;

// An array of words kept sorted (0x18 bytes; constructor 0x4381b0, which
// sets the order to 0x4389c0's): Class_0072b6a0's slots and fields, and
// the order its binary searches use (0x529640's, 0x529b80's)
class Class_0072cd70 : public Class_0072b6a0 {
public:
    Class_0072cd70 *FUN_004381b0();     // the constructor: empty (src/building.cpp)

    static const Vftable vftable;

    // True while element < value; __stdcall, as its callers don't pop
    // the arguments (0x4389c0, the items', ends ret 8)
    int (__stdcall *field_14)(const int *element, int value);

    // The value's index, or -1: a binary search (inline in 0x46e880 and
    // 0x52df60)
    __forceinline int index_of(int value)
    {
        int low = 0, high = field_8;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&field_4[middle], value))
                low = middle + 1;
            else
                high = middle;
        }
        if (low >= field_8 || field_14(&value, field_4[low]))
            return -1;
        return low;
    }
};

// A production record (0x50 bytes): what 0x52d3a0 finds by its id, and the
// computer player's production order (0x105, 0x57b690) names
struct Type_0052d3a0 {
    Type_0052d3a0 *FUN_004b9140();      // the constructor: no parts, no id
    void FUN_004b9460();                // the destructor
    int FUN_004b9680(const Type_0052d3a0 *other) const;     // whether it makes the same:
                                        // field_8, field_18, field_1c and the parts

    BYTE unknown_0[4];
    int field_4;                        // its id
    unsigned field_8;                   // what it makes: a parameter entry's id
                                        // (0x577000 reads the entry through it)
    unsigned field_c;                   // bits: 0x20 made in a building of kind
                                        // 5, 2 in one of kind 7, neither in one
                                        // of kind 6 or 0x20 (0x57b690)
    int field_10;                       // what its maker counts +0x1a0 up to (0x42ee40)
    BYTE unknown_14[4];
    int field_18;                       // -1 at first; 0x576920 sets it from 0x52d690
    GUID field_1c;                      // the script it's given: 0x5759f0's choose one of two,
                                        // by whether the computer plays (GUID_NULL at first)
    unsigned field_2c[4][2];            // what's put on it, by slot: entries' ids, or -1
    Type_006fe590 field_4c;
};

// The records (the shape of MFC's CArray, vtable 0x735110)
class Class_00735110 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00527d10(int a);
    virtual int FUN_00527e90(int a);
    virtual Class_00735110 *FUN_00528150(unsigned flags);  // the deleting destructor

    Type_0052d3a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A player's research and production (0x2b0 bytes; constructor 0x5281c0,
// the player's 0x46b990 makes it)
class Class_00735134 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_005285e0(int a);
    virtual int FUN_005287c0(int a);
    virtual Class_00735134 *FUN_005283f0(unsigned flags);  // the deleting destructor

    int FUN_0052df60(int item);         // whether it has every item the item needs
    void FUN_00529640(int item);        // the item researched: into field_c
    void FUN_00528a90(Class_00730a1c *player, int race);    // its player set (0x46ce50)
    void FUN_005289b0(int level);       // a level it has a part in (0x46d030)
    void FUN_005294e0();
    void FUN_005296d0(Class_00730a1c *other);   // the other player's (0x46f960)
    // The best it has of an entry's group (weapons' ammunition, shields,
    // weapons, units), or -1: the group by the id's high word
    int FUN_0052bff0(unsigned id);
    int FUN_0052c060(unsigned id);
    int FUN_0052c0d0(unsigned id);
    int FUN_0052c1a0(unsigned id);
    // The four by what a unit has: a shield's and ammunition's by its own
    // and its weapon's values, a part's, a kind's
    __forceinline int better_shield(DWORD *values) { return FUN_0052c060(values[0x64 / 4]); }
    __forceinline int better_ammunition(DWORD *values) { return FUN_0052bff0(values[0x64 / 4]); }
    __forceinline int better_part(unsigned id) { return FUN_0052c0d0(id); }
    __forceinline int better_kind(unsigned id) { return FUN_0052c1a0(id); }
    int FUN_0052c2f0(Type_0052d3a0 *record);    // a production record added: its id, or
                                        // the id of the one like it there is
    int FUN_0052c320(Type_0052d3a0 *record);    // one changed: what 0x4cda70 is told
    // A record by its id, or 0: in field_260[0], [1] and [2]
    Type_0052d3a0 *FUN_0052d2b0(int id);
    Type_0052d3a0 *FUN_0052d300(int id);
    Type_0052d3a0 *FUN_0052d350(int id);
    Type_0052d3a0 *FUN_0052d3a0(int id);    // the record with the id, or 0
    void FUN_0052c9e0(int id);          // one gone: moved to field_260[3]
    void FUN_0052cd30(int id, int other);   // one moved to the other's place
    void FUN_0052d750(int level, const char *name, int enabled);    // EnableBuilding's
    void FUN_0052db90(const char *name, int enabled);   // EnableResearch's

    int field_4;
    int field_8;
    // The research items it has, by their index (0x767ac0's items):
    // AddResearch's 0x529640 adds one here, taking it out of field_24 or
    // field_3c (0x529b80)
    Class_0072cd70 field_c;
    Class_0072cd70 field_24;
    Class_0072cd70 field_3c;
    Class_0072cd70 field_54;
    Class_0072cd70 field_6c;
    int field_84[4];
    Class_0072cd70 field_94[4];
    Class_0072cd70 field_f4[4];
    Class_0072cd70 field_154[4];
    Class_0072cd70 field_1b4[7];
    int field_25c;
    Class_00735110 field_260[4];        // the production records (0x52d3a0 searches them)
};

// An entry of a player's research queue (0x2c bytes; 0x46e880 makes one)
struct Type_0046e880 {
    int field_0;                        // the research item, by its index
    BYTE field_4;                       // 0 waiting, 1 held (0x46ec50 toggles it; not
                                        // numbered), 2 being researched (0x46f0f0)
    BYTE unknown_5[3];
    int field_8;                        // what's been paid for it: its cost less this is
                                        // what's left (0x46f0f0)
    int field_c[4];                     // what each of the player's parts paid: 0x46ea90
                                        // gives it back to each part there is
    int field_1c;                       // its cost (the item's 0x531eb0)
    int field_20;                       // its time at the player's rate (0x46f0d0); the
                                        // rate's change scales it (0x46ef20)
    int field_24;                       // the same, scaled the same
    int field_28;                       // its number in the queue from 1, or -1 if held

    // Inline in 0x46e880, which then clears field_c again itself
    Type_0046e880()
    {
        for (int i = 0; i < 4; i++)
            field_c[i] = 0;
        field_4 = 0;
        field_8 = 0;
        field_28 = -1;
    }
};

// A player's research queue (the shape of MFC's CArray, vtable 0x730a48;
// the player's +0x114): 0x46e880 adds an item and the ones it needs,
// AddResearch's 0x46e170 takes one out
class Class_00730a48 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00473dc0(int a);
    virtual int FUN_00473f60(int a);
    virtual Class_00730a48 *FUN_0046bd70(unsigned flags);  // the deleting destructor

    void FUN_00474800(int size, int grow, int a);   // MFC's SetSize
    // MFC's Add, inline
    __forceinline void add(const Type_0046e880 &entry)
    {
        int n = field_8;
        FUN_00474800(n + 1, -1, 1);
        field_4[n] = entry;
    }
    // MFC's RemoveAt with a count of one, inline; its DestructElements
    // loop does nothing for these elements, but VC6 still takes the
    // element's address before the copy, as the original does
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_0046e880 *gone = &field_4[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8 -= 1;
    }

    Type_0046e880 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

#endif
