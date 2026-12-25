// The dialogs' textures, held in g_kept_textures until nothing else holds them
// (src/keeptextures.h).
#include <windows.h>
#include "renderer.h"
#include "widgets.h"
#include "keeptextures.h"
#include "texturetable.h"

#pragma inline_depth(255)

extern "C" BYTE g_ended_kept_textures;  // bit 0 once they're let go of

static __forceinline void construct_elements(Texture **elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            *elements = 0;
}

// The array's shrinking calls the search
static __forceinline void destruct_elements(Texture **elements, int count)
{
    for (; count; count--, elements++) {
        Texture *texture = *elements;
        if (texture && --texture->references == 0) {
            if (texture->texture_images.count > 0) {
                int index = g_texture_table.find_name(texture->name());
                int move = g_texture_table.count - index - 1;
                if (move)
                    memcpy(&g_texture_table.elements[index], &g_texture_table.elements[index + 1],
                           move * sizeof *g_texture_table.elements);
                g_texture_table.count--;
            }
            texture->deleting_destructor(1);
        }
    }
}

static __forceinline void let_go(Texture **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            give_up(*elements);
}

extern "C" void __cdecl destruct_kept_textures()
{
    if (g_ended_kept_textures & 1)
        return;
    g_ended_kept_textures |= 1;
    set_vftable(&g_kept_textures, &TextureArray::vftable);
    if (g_kept_textures.elements) {
        let_go(g_kept_textures.elements, g_kept_textures.count);
        deallocate(g_kept_textures.elements);
        g_kept_textures.elements = 0;
    }
    set_vftable(&g_kept_textures, &ArrayRoot::vftable);
}

extern "C" void construct_kept_textures()
{
    set_vftable(&g_kept_textures, &TextureArray::vftable);
    g_kept_textures.elements = 0;
    g_kept_textures.count = g_kept_textures.room = g_kept_textures.grow_by = 0;
    atexit(destruct_kept_textures);
}

TextureArray *TextureArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        let_go(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The ones nothing else holds let go of: the last takes such a one's place
extern "C" void drop_unused_textures()
{
    for (int i = 0; i < g_kept_textures.count; i++) {
        Texture *&slot = g_kept_textures.elements[i];
        if (slot->references != 1)
            continue;
        if (slot)
            slot->release_reference();
        slot = 0;
        if (i < g_kept_textures.count - 1) {
            Texture *last = g_kept_textures.elements[g_kept_textures.count - 1];
            Texture *old = g_kept_textures.elements[i];
            g_kept_textures.elements[i] = last;
            if (last)
                last->references++;
            i--;
            if (old)
                give_up(old);
        }
        array_set_size(&g_kept_textures, g_kept_textures.count - 1);
    }
}
