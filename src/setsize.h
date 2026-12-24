// MFC's CArray::SetSize with its three arguments, the body of the copies
// the game has out of line for its arrays (src/array.h has the shape the
// game's code has inline, with the size alone).
#ifndef E2150_SETSIZE_H
#define E2150_SETSIZE_H

#include <string.h>
#include "counted.h"
#include "string.h"

// MFC's SetSize with its three arguments, out of line in the game for each
// of its arrays (src/array.h has the other, inline): grow, unless -1, the
// step it grows by; release: the elements given back when it's 0
template <class A>
__forceinline void array_set_size(A *array, int new_size, int grow_by, int release)
{
    typedef typename A::Element T;
    if (grow_by != -1)
        array->grow_by = grow_by;
    if (new_size == 0 && release) {
        if (array->elements) {
            destruct_elements(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
        return;
    }
    if (!array->elements) {
        array->elements = (T *)allocate_cleared(new_size * sizeof(T));
        construct_elements(array->elements, new_size);
        array->count = array->room = new_size;
    } else if (new_size <= array->room) {
        if (new_size > array->count)
            construct_elements(&array->elements[array->count], new_size - array->count);
        else if (array->count > new_size)
            destruct_elements(&array->elements[new_size], array->count - new_size);
        array->count = new_size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->room + grow ? array->room + grow : new_size;
        T *data = (T *)allocate_cleared(new_room * sizeof(T));
        memcpy((void *)data, array->elements, array->count * sizeof(T));
        construct_elements(&data[array->count], new_size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = new_size;
        array->room = new_room;
    }
}

#endif
