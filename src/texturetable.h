// The textures' table (g_texture_table) searched, and a texture let go of, as
// src/textures.cpp and src/texturekeep.cpp both have it inline.
#pragma once
#include <string.h>
#include "widgets.h"
#include "found.h"

__forceinline int TextureTable::find(const char *name)
{
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (high + low) / 2;
        if (_stricmp(elements[middle]->name(), name) < 0)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= count || _stricmp(elements[low]->name(), name) > 0)
        return -1;
    return low;
}

// A reference given up: with the last, it's taken out of them all
static __forceinline int give_up(Texture *texture)
{
    int left = --texture->references;
    if (left == 0) {
        if (texture->texture_images.count > 0) {
            int index = g_texture_table.find(texture->name());
            int move = g_texture_table.count - index - 1;
            if (move)
                memcpy(&g_texture_table.elements[index], &g_texture_table.elements[index + 1],
                       move * sizeof *g_texture_table.elements);
            g_texture_table.count--;
        }
        texture->deleting_destructor(1);
        left = 0;
    }
    return left;
}
