// Textures held in slots and in the array of those that are kept (inline
// wherever the game does it).
#ifndef E2150_KEEPTEXTURES_H
#define E2150_KEEPTEXTURES_H

#include "mesh.h"

// The textures that are kept for the dialogs, never let go of here
extern "C" struct Type_009dc3b8 {
    void FUN_0063b300(int size, int step, int free);    // MFC's SetSize

    typedef Class_0073ae70 *Element;

    BYTE unknown_00[4];                 // its vtable
    Class_0073ae70 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
} DAT_009dc3b8;

// A slot given a texture it holds a reference to, the old one let go of
__forceinline void hold_texture(Class_0073ae70 *&slot, Class_0073ae70 *texture)
{
    Class_0073ae70 *old = slot;
    slot = texture;
    if (texture)
        ++texture->field_4;
    if (old)
        old->FUN_005ed2c0();
}

__forceinline void keep_texture(Class_0073ae70 *texture)
{
    for (int i = 0; i < DAT_009dc3b8.field_8; i++)
        if (DAT_009dc3b8.field_4[i] == texture)
            return;
    int last = DAT_009dc3b8.field_8;
    if (last >= DAT_009dc3b8.field_8)
        DAT_009dc3b8.FUN_0063b300(last + 1, -1, 1);
    hold_texture(DAT_009dc3b8.field_4[last], texture);
}

#endif
