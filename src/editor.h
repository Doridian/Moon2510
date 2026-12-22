// The game's own map editor (state 3 of src/state.h): the game object it
// plays with, Class_0073cd9c, and what its files share.
#ifndef E2150_EDITOR_H
#define E2150_EDITOR_H

#include <windows.h>
#include "game.h"
#include "views.h"
#include "menu.h"
#include "dialog.h"
#include "player.h"
#include "levels.h"
#include "array.h"
#include "index.h"

// The null object its slots are cleared with
static Class_0073d150 *const DAT_0073cd98 = 0;

// What the editor does with the mouse, in its state's bits (DAT_00a66a1c)
enum {
    EDIT_KEEP = 4,                      // the list of objects isn't to be chosen from (0x6c3c90)
    EDIT_SMALL = 0x40000,               // the brush's force: 10 and 5,
    EDIT_LARGE = 0x100000,              // 20 and 15,
    EDIT_MIDDLE = 0x800000              // or 15 and 10 (0x6a76b0)
};
extern "C" unsigned DAT_00a66a1c;

extern "C" Class_0073d150 *DAT_00a669f0[5];     // held
extern "C" Class_0073b1bc *DAT_00a469c4;        // the dialog it has open, held, or 0
extern "C" RECT DAT_00a469c8;                   // the tiles water has run over (0x6b1160)
extern "C" Type_006fe590 DAT_00a469dc;
extern "C" Type_006fe590 DAT_00a469e0;
extern "C" int DAT_00a469e4;
extern "C" int DAT_00a469e8;
extern "C" WORD DAT_00a469ec[256][256];         // by tile: heights kept, or the tiles seen
extern "C" int DAT_00a66a20;
extern "C" int DAT_00a66a24;
extern "C" int DAT_00a66a28;
extern "C" int DAT_00a66a2c;                    // the console's variable for a single player's map
extern "C" int DAT_00753b60[8];                 // by terrain kind: whether it's to be painted over
extern "C" int DAT_00753b80;                    // the brush's size, 0 to 4
extern "C" int DAT_00753b84;

extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2
extern "C" DWORD DAT_0091c8b8[256][256];        // the cells' tiles
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer
extern "C" WORD DAT_0099c8b8[256][256];         // and the ground's
extern "C" WORD DAT_008180a0[256][256];         // the water's, bits 0 to 12

extern "C" int __stdcall FUN_0056a730(unsigned what, unsigned x, unsigned y, unsigned layer);

// The map view told of a tile's change, while it shows the current level
static __forceinline void tell_map(unsigned what, int x, int y, int layer)
{
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(what, x, y, layer);
}

// The game object while the map is edited (0x14b0 bytes; constructor
// 0x6a18d0)
class Class_0073cd9c : public Class_00730f90 {
public:
    virtual int FUN_006a1f80(int width, int height, int a);
    virtual int FUN_00547ac0(int a);

    static const Vftable vftable;

    Class_0073cd9c *FUN_006a18d0();     // the constructor
    Class_0073ca8c *FUN_006a1bf0();     // slot 32: the menu on the bar
    void FUN_006a3b80();                // slot 5: its windows let go of
    void FUN_006a5eb0();                // what's held or shown at the mouse given up
    void FUN_006a6e30(int change);      // the brush larger (0), smaller (1) or shown (2)
    void FUN_006a7110(unsigned mode);   // another mode
    void FUN_006a76b0(int change);      // the brush's force greater (0), less (1) or shown (2)
    __forceinline void set_force(unsigned bit, int heights, int resources);
    void FUN_006a77c0(int key);         // the terrain's kind before (0x13a) or after (0x139)
    void FUN_006a7890(int kind);        // a terrain's kind to paint with
    void FUN_006a8180();                // the brush shown
    int FUN_006b2770(int a, int b);     // slot 21: what's put with the mouse let go of
    int FUN_006b2760(int a, int b, int c);     // slot 16
    void FUN_006b0480(int left, int top, int right, int bottom, int keys);  // the resources in
                                        // the tiles more or less
    RECT FUN_006b0710(int x, int y, int keys);  // a tile's water raised or lowered: the tiles
                                        // that changed
    void FUN_006b51c0();                // the kinds chosen painted over, all of the level
    void FUN_006b5470(Class_0073a940 *level, int a);    // slot 9: what it holds given up
    void FUN_006be6f0();                // the resources beside the mouse's tile counted and shown
    void FUN_006c16e0(int a, int b);
    void FUN_006c5070(int a);
    void FUN_006c5970(int a);           // the dialog it has open slid, or its screen made again
    void FUN_006ae700();
    void FUN_006afac0();

    BYTE unknown_81c[4];
    int field_820;                      // whether something is shown at the mouse
    int field_824;                      // the terrain's kind to paint
    int field_828;                      // the brush's size in tiles
    int field_82c;                      // its force, for the heights
    BYTE unknown_830[0x854 - 0x830];
    int field_854;                      // the terrain's kind whose button is pressed
    BYTE unknown_858[0x860 - 0x858];
    int field_860;                      // which of two things is shown at the mouse
    int field_864;
    BYTE unknown_868[0x870 - 0x868];
    int field_870;                      // -1 at first
    BYTE unknown_874[0x884 - 0x874];
    int field_884;
    BYTE unknown_888[0x898 - 0x888];
    Class_0073d150 *field_898;          // held
    int field_89c;                      // the brush's force, for the resources
    int field_8a0;                      // the resources in the level
    BYTE unknown_8a4[0xdb0 - 0x8a4];
    Class_0073d150 *field_db0;          // held
    BYTE unknown_db4[0xf34 - 0xdb4];
    int field_f34;
    BYTE unknown_f38[0xfc8 - 0xf38];
    Class_0073d150 *field_fc8;          // the object put with the mouse, held
    BYTE unknown_fcc[0x106c - 0xfcc];
    Class_0073d150 *field_106c[16];     // by player, held
    BYTE unknown_10ac[0x10c0 - 0x10ac];
    BYTE field_10c0;                    // the mouse's buttons at the last step
    BYTE unknown_10c1[0x1480 - 0x10c1];
    Class_0073b1bc *field_1480[9];      // its windows, held
    int field_14a4;                     // the panel's state
    Class_0073ca8c *field_14a8;         // the menu on the bar
    BYTE unknown_14ac[4];
};

#endif
