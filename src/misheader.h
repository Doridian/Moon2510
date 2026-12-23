// A .mis file's header (docs/FORMATS.md, ".mis"): a level has one (+0x44,
// src/player.h), and so has what lists the maps to play on.
#ifndef E2150_MISHEADER_H
#define E2150_MISHEADER_H

#include <windows.h>
#include "string.h"

class Class_0073d078;

// 0xa4 bytes; constructor 0x568a30
class Type_00568a30 {
public:
    // A player's starting point
    struct Start {
        BYTE field_0;                   // x, from the left edge: GetStartingPointX's
        BYTE field_1;                   // y, from the top edge: GetStartingPointY's
        BYTE unknown_02[2];
        DWORD field_4;                  // bit 0: the point is set and there's a player;
                                        // bits 2-3: its race (0x468060)
    };

    Type_00568a30 *FUN_00568a30();      // the constructor
    Type_00568a30 *FUN_0063f860(const Type_00568a30 *other);    // the copy constructor
    __forceinline void construct();     // the same, inline in what holds one
    // The assignment
    __forceinline void copy(const Type_00568a30 *other)
    {
        field_0.ref(&other->field_0);
        field_4 = other->field_4;
        field_14 = other->field_14;
        field_18 = other->field_18;
        field_1c = other->field_1c;
        field_1e = other->field_1e;
        field_20 = other->field_20;
        for (int i = 0; i < 16; i++)
            field_24[i] = other->field_24[i];
    }
    void FUN_00568b00(int number, int x, int y);    // a starting point set, or none for -1
    int FUN_00568b50();                 // how many are set
    int ReadMisHeader(Class_0073d078 *stream, unsigned version);
    int WriteMisHeader(Class_0073d078 *stream, unsigned version);

    Type_006fe590 field_0;              // the .mis's name
    GUID field_4;                       // the .lnd's id in the index (0x55bf50 checks it)
    BYTE field_14;                      // 0 or 1 water, 2 lava: what 0x612f30 and 0x615a90
                                        // draw the water grid as
    BYTE unknown_15[3];
    int field_18;                       // the resources left: ResourcesLeftInMoney scales it.
                                        // The resources grid's sum at first (0x55eb20), less
                                        // what's mined (0x4993f0)
    WORD field_1c;                      // the .lnd's width and height (0x55bf50 checks them)
    WORD field_1e;
    DWORD field_20;                     // bit 0: those and the id are known (0x55bf50 sets it)
    Start field_24[16];                 // the players' starting points, by number
};

extern "C" const char DAT_00759e7c[];   // no text
extern "C" const GUID DAT_0073ded8;     // no id

__forceinline void Type_00568a30::construct()
{
    field_0.field_0 = 0;
    field_0.init();
    field_20 = 0;
    field_4 = DAT_0073ded8;
    field_0.assign(DAT_00759e7c);
    for (int i = 0; i < 16; i++)
        field_24[i].field_4 = 0;
}

// With what its .lnd and its tile set say (0xc0 bytes; constructor 0x568f70)
class Type_00568f70 {
public:
    Type_00568f70 *FUN_00568f70();      // the constructor

    Type_00568a30 field_0;
    Type_006fe590 field_a4;             // the .lnd's name
    GUID field_a8;                      // its tile set's id in the index (0x5602e0 fills these),
    Type_006fe590 field_b8;             // its file,
    BYTE field_bc;                      // and the first byte of it
};

#endif
