// The SetSize of the array of what the views draw (Class_0073aed8,
// src/terrain.h), out of line.
#include <windows.h>
#include <string.h>
#include "terrain.h"
#include "setsize.h"

// An element as it's made: its two places empty, over memory cleared
struct ViewSlot : public Type_009dcd6c {
    ViewSlot()
    {
        clear(field_c);
        clear(field_38);
    }

    __forceinline static void clear(RECT &place)
    {
        place.left = 0;
        place.top = 0;
        place.right = 0;
        place.bottom = 0;
    }
};

__forceinline void construct_elements(Type_009dcd6c *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(Type_009dcd6c));
    for (; count; count--, elements++)
        ::new ((void *)elements) ViewSlot;
}

// (nothing to let go of)
__forceinline void destruct_elements(Type_009dcd6c *, int) {}

void Class_0073aed8::FUN_0065b380(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
