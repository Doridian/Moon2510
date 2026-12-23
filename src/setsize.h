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
        array->field_10 = grow_by;
    if (new_size == 0 && release) {
        if (array->field_4) {
            destruct_elements(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
        return;
    }
    if (!array->field_4) {
        array->field_4 = (T *)FUN_006f32e0(new_size * sizeof(T));
        construct_elements(array->field_4, new_size);
        array->field_8 = array->field_c = new_size;
    } else if (new_size <= array->field_c) {
        if (new_size > array->field_8)
            construct_elements(&array->field_4[array->field_8], new_size - array->field_8);
        else if (array->field_8 > new_size)
            destruct_elements(&array->field_4[new_size], array->field_8 - new_size);
        array->field_8 = new_size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->field_c + grow ? array->field_c + grow : new_size;
        T *data = (T *)FUN_006f32e0(new_room * sizeof(T));
        memcpy((void *)data, array->field_4, array->field_8 * sizeof(T));
        construct_elements(&data[array->field_8], new_size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = data;
        array->field_8 = new_size;
        array->field_c = new_room;
    }
}

#endif
