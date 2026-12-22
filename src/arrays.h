// What the players' arrays (src/part.h) have in common, as the game has it
// inline: their constructor and destructor, and how they're saved.
#ifndef E2150_ARRAYS_H
#define E2150_ARRAYS_H

#include "setsize.h"
#include "production.h"
#include "part.h"
#include "lists.h"


// A value written to a stream, by its size (read, src/production.h, is the
// other way round)
template <class T>
static __forceinline void write_value(Class_0073d078 *stream, T value)
{
    stream->FUN_006f4990(&value, sizeof value);
}

// An array and its elements let go of: the vtable of its base stored first.
// T is what the elements are let go of as.
template <class T, class A>
__forceinline void destruct_array(A *array, const Vftable *table, T *)
{
    set_vftable(array, table);
    if (array->field_4) {
        destruct_elements((T *)array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

template <class T, class A>
__forceinline A *delete_array(A *array, const Vftable *table, T *as, unsigned flags)
{
    destruct_array(array, table, as);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

#endif
