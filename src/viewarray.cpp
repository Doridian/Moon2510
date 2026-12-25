// The SetSize of the array of what the views draw (DrawnViewArray,
// src/terrain.h), out of line.
#include <windows.h>
#include <string.h>
#include "terrain.h"
#include "setsize.h"

// An element as it's made: its two places empty, over memory cleared
struct ViewSlot : public DrawnView {
    ViewSlot()
    {
        clear(screen_place);
        clear(room);
    }

    __forceinline static void clear(RECT &place)
    {
        place.left = 0;
        place.top = 0;
        place.right = 0;
        place.bottom = 0;
    }
};

__forceinline void construct_elements(DrawnView *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(DrawnView));
    for (; count; count--, elements++)
        ::new ((void *)elements) ViewSlot;
}

// (nothing to let go of)
__forceinline void destruct_elements(DrawnView *, int) {}

void DrawnViewArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
