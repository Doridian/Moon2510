// What the game's arrays (the shape of MFC's CArray, src/array.h) have out
// of line, as templates: how one is resized, read from a stream, written to
// one and let go of. The element's type picks how its elements are made, let
// go of, read and written.
#ifndef E2150_RESIZE_H
#define E2150_RESIZE_H

#include "lists.h"
#include "serial.h"
#include "level.h"

static __forceinline void destruct_elements(EmptySlot *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->field_0);
}

// The same by the element's deleting destructor
static __forceinline void destruct_elements(Type_00404820 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00404820(0);
}

static __forceinline void destruct_elements(Class_0073d168 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

// MFC's CArray<TYPE>::SetSize, out of line: the step it grows by set unless
// it's -1, and the elements given back when it's emptied only if asked
template <class A, class T>
static __forceinline void resize(A *array, T *&data, int size, int grow, int release)
{
    if (grow != -1)
        array->field_10 = grow;
    if (size == 0 && release) {
        if (data) {
            destruct_elements(data, array->field_8);
            FUN_0071e2bc(data);
            data = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!data) {
        data = (T *)FUN_006f32e0(size * sizeof(T));
        construct_elements(data, size);
        array->field_8 = array->field_c = size;
    } else if (size <= array->field_c) {
        if (size > array->field_8)
            construct_elements(&data[array->field_8], size - array->field_8);
        else if (array->field_8 > size)
            destruct_elements(&data[size], array->field_8 - size);
        array->field_8 = size;
    } else {
        int step = array->field_10;
        if (step == 0) {
            step = array->field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < array->field_c + step ? array->field_c + step : size;
        T *larger = (T *)FUN_006f32e0(room * sizeof(T));
        memcpy((void *)larger, data, array->field_8 * sizeof(T));
        construct_elements(&larger[array->field_8], size - array->field_8);
        FUN_0071e2bc(data);
        data = larger;
        array->field_8 = size;
        array->field_c = room;
    }
}

// SetSize(0), inline: every element let go of
template <class A, class T>
static __forceinline void remove_all(A *array, T *&data)
{
    if (data) {
        destruct_elements(data, array->field_8);
        FUN_0071e2bc(data);
        data = 0;
    }
    array->field_8 = array->field_c = 0;
}

// An array as it's read starts with how many elements it has and the step
// it grows by, -1 to leave that; it's emptied first.
template <class A, class T>
static __forceinline void read_size(A *array, T *&data, Class_0073d078 *stream, int &count,
                                    int &grow)
{
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        array->field_10 = grow;
    remove_all(array, data);
}

template <class A>
static __forceinline void write_size(A *array, Class_0073d078 *stream)
{
    write_value(stream, array->field_8);
    write_value(stream, array->field_10);
}

// The destructor: the vtable of the array's base stored first. T is what the
// elements are let go of as.
template <class A, class T>
static __forceinline void destruct_array(A *array, const Vftable *base, T *)
{
    set_vftable(array, base);
    if (array->field_4) {
        destruct_elements((T *)array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

// MFC's CMap::RemoveAll, inline in the destructor: every entry's object let
// go of, then the buckets and the blocks
static __forceinline void let_go_of(Class_0073a978::Entry *) {}

static __forceinline void let_go_of(Class_0073a910::Entry *entry)
{
    if (entry->field_c)
        entry->field_c->FUN_00525510(1);
}

template <class M, class E>
static __forceinline void destruct_map(M *map, const Vftable *base, E *)
{
    set_vftable(map, base);
    if (map->field_4) {
        for (unsigned i = 0; i < map->field_8; i++)
            for (E *entry = map->field_4[i]; entry; entry = entry->field_0)
                let_go_of(entry);
    }
    if (map->field_4)
        FUN_0071e2bc(map->field_4);
    map->field_4 = 0;
    map->field_c = 0;
    map->field_10 = 0;
    map->field_14->FUN_006ffe50();
    map->field_14 = 0;
    set_vftable(map, &Class_0072b394::vftable);
}

#endif
