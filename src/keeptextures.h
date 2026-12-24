// Textures held in slots and in the array of those that are kept (inline
// wherever the game does it).
#ifndef E2150_KEEPTEXTURES_H
#define E2150_KEEPTEXTURES_H

#include "mesh.h"

// The textures that are kept for the dialogs, never let go of here
extern "C" struct Type_009dc3b8 {
    void FUN_0063b300(int size, int step, int free);    // MFC's SetSize

    typedef Texture *Element;

    BYTE unknown_00[4];                 // its vtable
    Texture **elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
} DAT_009dc3b8;

// A slot given a texture it holds a reference to, the old one let go of
__forceinline void hold_texture(Texture *&slot, Texture *texture)
{
    Texture *old = slot;
    slot = texture;
    if (texture)
        ++texture->references;
    if (old)
        old->release_reference();
}

__forceinline void keep_texture(Texture *texture)
{
    for (int i = 0; i < DAT_009dc3b8.count; i++)
        if (DAT_009dc3b8.elements[i] == texture)
            return;
    int last = DAT_009dc3b8.count;
    if (last >= DAT_009dc3b8.count)
        DAT_009dc3b8.FUN_0063b300(last + 1, -1, 1);
    hold_texture(DAT_009dc3b8.elements[last], texture);
}

#endif
