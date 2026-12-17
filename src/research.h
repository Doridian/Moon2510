// A player's research and production (Class_00735134, the player's +0x54):
// which research items it has, and the records of what it can produce.
#ifndef E2150_RESEARCH_H
#define E2150_RESEARCH_H

#include "array.h"

// An array of words kept sorted (0x18 bytes; constructor 0x4381b0, which
// sets the order to 0x4389c0's): Class_0072b6a0's slots and fields, and
// the order its binary searches use (0x529640's, 0x529b80's)
class Class_0072cd70 : public Class_0072b6a0 {
public:
    int (*field_14)(const int *element, int value);    // true while element < value
};

// A production record (0x50 bytes): what 0x52d3a0 finds by its id, and the
// computer player's production order (0x105, 0x57b690) names
struct Type_0052d3a0 {
    BYTE unknown_0[4];
    int field_4;                        // its id
    unsigned field_8;                   // what it makes: a parameter entry's id
                                        // (0x577000 reads the entry through it)
    unsigned field_c;                   // bits: 0x20 made in a building of kind
                                        // 5, 2 in one of kind 7, neither in one
                                        // of kind 6 or 0x20 (0x57b690)
    BYTE unknown_10[0x50 - 0x10];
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

#endif
