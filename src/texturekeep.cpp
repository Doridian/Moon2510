// The dialogs' textures, held in DAT_009dc3b8 until nothing else holds them
// (src/keeptextures.h).
#include <windows.h>
#include "renderer.h"
#include "widgets.h"
#include "keeptextures.h"
#include "texturetable.h"

#pragma inline_depth(255)

extern "C" BYTE DAT_009dc39c;           // bit 0 once they're let go of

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
                int index = g_texture_table.FUN_005ec990(texture->name());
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

extern "C" void __cdecl FUN_005ec750()
{
    if (DAT_009dc39c & 1)
        return;
    DAT_009dc39c |= 1;
    set_vftable(&DAT_009dc3b8, &Class_0073ae40::vftable);
    if (DAT_009dc3b8.elements) {
        let_go(DAT_009dc3b8.elements, DAT_009dc3b8.count);
        deallocate(DAT_009dc3b8.elements);
        DAT_009dc3b8.elements = 0;
    }
    set_vftable(&DAT_009dc3b8, &ArrayRoot::vftable);
}

extern "C" void FUN_005ec720()
{
    set_vftable(&DAT_009dc3b8, &Class_0073ae40::vftable);
    DAT_009dc3b8.elements = 0;
    DAT_009dc3b8.count = DAT_009dc3b8.room = DAT_009dc3b8.grow_by = 0;
    atexit(FUN_005ec750);
}

Class_0073ae40 *Class_0073ae40::deleting_destructor(unsigned flags)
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
extern "C" void FUN_005ed700()
{
    for (int i = 0; i < DAT_009dc3b8.count; i++) {
        Texture *&slot = DAT_009dc3b8.elements[i];
        if (slot->references != 1)
            continue;
        if (slot)
            slot->release_reference();
        slot = 0;
        if (i < DAT_009dc3b8.count - 1) {
            Texture *last = DAT_009dc3b8.elements[DAT_009dc3b8.count - 1];
            Texture *old = DAT_009dc3b8.elements[i];
            DAT_009dc3b8.elements[i] = last;
            if (last)
                last->references++;
            i--;
            if (old)
                give_up(old);
        }
        array_set_size(&DAT_009dc3b8, DAT_009dc3b8.count - 1);
    }
}
