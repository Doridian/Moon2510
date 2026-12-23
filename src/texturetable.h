// The textures' table (DAT_009dc3a0) searched, and a texture let go of, as
// src/textures.cpp and src/texturekeep.cpp both have it inline.
#pragma once
#include <string.h>
#include "widgets.h"
#include "found.h"

__forceinline int Class_0073ae20::find(const char *name)
{
    int low = 0;
    int high = field_8;
    while (low < high) {
        int middle = (high + low) / 2;
        if (_stricmp(field_4[middle]->name(), name) < 0)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= field_8 || _stricmp(field_4[low]->name(), name) > 0)
        return -1;
    return low;
}

// A reference given up: with the last, it's taken out of them all
static __forceinline int give_up(Class_0073ae70 *texture)
{
    int left = --texture->field_4;
    if (left == 0) {
        if (texture->field_1c.field_8 > 0) {
            int index = DAT_009dc3a0.find(texture->name());
            int move = DAT_009dc3a0.field_8 - index - 1;
            if (move)
                memcpy(&DAT_009dc3a0.field_4[index], &DAT_009dc3a0.field_4[index + 1],
                       move * sizeof *DAT_009dc3a0.field_4);
            DAT_009dc3a0.field_8--;
        }
        texture->FUN_005eca20(1);
        left = 0;
    }
    return left;
}
