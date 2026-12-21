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

// The null objects the units store in a slot they clear: 0, in .rdata
extern "C" Class_0073d150 *const DAT_0072b6d8;
extern "C" Class_0073d150 *const DAT_007372a4;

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
    virtual int FUN_0055aea0(Class_007372b8 *owner);

    Class_00739ec0 *FUN_0055ae50();     // the constructor
    void FUN_0055afe0();                // off the map, if it's on it
};

// A weapon (0x108 bytes; constructor 0x44c760): the kind 0x102
class Class_0072d8d4 : public Class_0072f50c {
public:
    virtual int FUN_004554c0();

    void FUN_0044ccf0(int id, int count);   // ammunition put in: its entry, how much
    int FUN_00455580();                 // -1 with no ammunition
    int FUN_00455670();

    BYTE unknown_70[0x78 - 0x70];
    union {
        unsigned field_78;
        BYTE field_78_bytes[4];         // the second's bit 0 as 0x414fe0 tests it
    };
    BYTE unknown_7c[4];
    int field_80;                       // its ammunition's entry, or -1
    int field_84;                       // its ammunition; its values' +0x88 the most
    BYTE unknown_88[0x108 - 0x88];
};

// A vehicle of the kind 0x8c00101 (0x1d8 bytes; constructor 0x531f70). Its
// base is the vehicles' Class_00732688 (0x198 bytes, on Class_0073619c),
// which isn't declared yet: its fields are the unknown ones up to +0x198
class Class_00735bc4 : public Class_0073619c {
public:
    void FUN_00533de0(int id, int count);   // ammunition put in; the entry isn't used

    BYTE unknown_11c[0x198 - 0x11c];
    int field_198;                      // its ammunition; its values' +0xd0 the most
    BYTE unknown_19c[0x1d8 - 0x19c];
};

// The array the units look for others in (0x75e160; its elements 8 bytes):
// a unit, held, and what it's ordered by
struct Type_0075e160 {
    Class_0073d150 *field_0;
    int field_4;
};
extern "C" Type_0075e160 *DAT_0075e164;     // its elements
extern "C" int DAT_0075e168;                // how many
extern "C" int DAT_00740ff4;                // the one the next call gives (0x4141e0)

// By tile, y first: bits 0 to 3 the ground's kind, three bits a layer from
// 12 on what stands there, one a layer from 18 the tunnels'
extern "C" DWORD DAT_008dc8a0[256][256];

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
