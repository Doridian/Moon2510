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
