// The players' records as a level's end leaves them (DAT_00767a38), which
// the statistics show; and the message box's buttons (0x46a2b0, 0x46a3a0).
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "player.h"
#include "game.h"

extern "C" Class_00730970 DAT_00767a38; // a record for each player
extern "C" int DAT_00745420;
extern "C" int DAT_00767b28;
extern "C" int DAT_00767b2c;            // the interface's player's race
extern "C" int DAT_00767b30;            // 0x46a1c0's first argument
extern "C" int DAT_00767b34;
extern "C" int DAT_00767b38;

extern "C" void __stdcall FUN_004d1ab0(int player);     // a player's things destroyed

static __forceinline void destruct_elements(Type_004c93a0 *elements, int count)
{
    for (; count--; elements++) {
        elements->field_11c.release();
        elements->field_11c.field_0 = 0;
    }
}

extern "C" int __cdecl FUN_0046a400()
{
    DAT_00745420 = 5;
    DAT_00767b28 = 0;
    DAT_00767b2c = 0;
    DAT_00767b30 = 0;
    DAT_00767b34 = 0;
    DAT_00767b38 = 0;
    return 1;
}

extern "C" void __cdecl FUN_0046a140()
{
    if (DAT_00767a38.field_4) {
        destruct_elements(DAT_00767a38.field_4, DAT_00767a38.field_8);
        FUN_0071e2bc(DAT_00767a38.field_4);
        DAT_00767a38.field_4 = 0;
    }
    DAT_00767a38.field_8 = DAT_00767a38.field_c = 0;
    DAT_00767b2c = 0;
    DAT_00767b30 = 0;
}

// The records taken at a level's end: a player's things destroyed first, if
// one's given, then each player's part's in the surface
extern "C" void __stdcall FUN_0046a1c0(int a, int player)
{
    DAT_00767a38.FUN_0046abb0(0, -1, 1);
    DAT_00767b2c = 0;
    DAT_00767b30 = 0;
    if (player != -1)
        FUN_004d1ab0(player);
    if (!DAT_00767aac[0])
        return;
    DAT_00767b30 = a;
    for (int i = 0; i < 16; i++)
        if (DAT_00767a6c[i] && DAT_00767a6c[i]->FUN_0046ded0(0)
            && DAT_00767a6c[i]->FUN_0046ded0(0)->field_130) {
            const Type_004c93a0 *record = DAT_00767a6c[i]->FUN_0046ded0(0)->FUN_004c93a0();
            int index = DAT_00767a38.field_8;
            if (index >= DAT_00767a38.field_8)
                DAT_00767a38.FUN_0046abb0(index + 1, -1, 1);
            DAT_00767a38.field_4[index].FUN_0046b270(record);
        }
    if (DAT_00767a68 && DAT_00767a68->FUN_0047e0a0())
        DAT_00767b2c = DAT_00767a68->FUN_0047e0a0()->field_8->field_2c;
}

// What 0x6405d0 makes a window with: up to 16 buttons, and the window's own
class Type_0046a2b0 {
public:
    void FUN_0046a2b0(int index, int a, int b, int c, const char *name, int d);
    void FUN_0046a3a0(const RECT *edges, int a, int b, int c, int d);

    int field_0[16];                    // each one's bits: b from bit 8, bit 5 for c, and a
    int field_40[16];
    Type_006fe590 field_80[16];         // its name
    int field_c0;
    unsigned field_c4;                  // the window's bits: bit 30 for c, bit 31 for d, and b
    RECT field_c8;
};

void Type_0046a2b0::FUN_0046a2b0(int index, int a, int b, int c, const char *name, int d)
{
    field_40[index] = d;
    field_0[index] = (c ? 0x20 : 0) | b << 8 | a;
    if (name) {
        field_80[index].assign(name);
    } else {
        Type_006fe590 none;
        none.init();
        field_80[index].release();
        field_80[index].field_0 = none.field_0;
        ++none.field_0->field_0;
        none.release();
    }
}

void Type_0046a2b0::FUN_0046a3a0(const RECT *edges, int a, int b, int c, int d)
{
    field_c8 = *edges;
    field_c0 = a;
    field_c4 = (c ? 0x40000000 : 0) | (d ? 0x80000000 : 0) | b;
}
