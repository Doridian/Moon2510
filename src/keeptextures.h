// Textures held in slots and in the array of those that are kept (inline
// wherever the game does it).
#ifndef E2150_KEEPTEXTURES_H
#define E2150_KEEPTEXTURES_H

#include "mesh.h"

// The textures that are kept for the dialogs, never let go of here
extern "C" struct Type_009dc3b8 {
    void set_size(int size, int step, int free);        // MFC's SetSize

    typedef Texture *Element;

    BYTE unknown_00[4];                 // its vtable
    Texture **elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
} g_kept_textures;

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
    for (int i = 0; i < g_kept_textures.count; i++)
        if (g_kept_textures.elements[i] == texture)
            return;
    int last = g_kept_textures.count;
    if (last >= g_kept_textures.count)
        g_kept_textures.set_size(last + 1, -1, 1);
    hold_texture(g_kept_textures.elements[last], texture);
}

#endif
