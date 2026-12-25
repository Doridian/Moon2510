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
static __forceinline void destruct_elements(ArrayElement *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(Counted **elements, int count)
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
        array->grow_by = grow;
    if (size == 0 && release) {
        if (data) {
            destruct_elements(data, array->count);
            deallocate(data);
            data = 0;
        }
        array->count = array->room = 0;
    } else if (!data) {
        data = (T *)allocate_cleared(size * sizeof(T));
        construct_elements(data, size);
        array->count = array->room = size;
    } else if (size <= array->room) {
        if (size > array->count)
            construct_elements(&data[array->count], size - array->count);
        else if (array->count > size)
            destruct_elements(&data[size], array->count - size);
        array->count = size;
    } else {
        int step = array->grow_by;
        if (step == 0) {
            step = array->count / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < array->room + step ? array->room + step : size;
        T *larger = (T *)allocate_cleared(room * sizeof(T));
        memcpy((void *)larger, data, array->count * sizeof(T));
        construct_elements(&larger[array->count], size - array->count);
        deallocate(data);
        data = larger;
        array->count = size;
        array->room = room;
    }
}

// SetSize(0), inline: every element let go of
template <class A, class T>
static __forceinline void remove_all(A *array, T *&data)
{
    if (data) {
        destruct_elements(data, array->count);
        deallocate(data);
        data = 0;
    }
    array->count = array->room = 0;
}

// An array as it's read starts with how many elements it has and the step
// it grows by, -1 to leave that; it's emptied first.
template <class A, class T>
static __forceinline void read_size(A *array, T *&data, Stream *stream, int &count,
                                    int &grow)
{
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        array->grow_by = grow;
    remove_all(array, data);
}

template <class A>
static __forceinline void write_size(A *array, Stream *stream)
{
    write_value(stream, array->count);
    write_value(stream, array->grow_by);
}

// The destructor: the vtable of the array's base stored first. T is what the
// elements are let go of as.
template <class A, class T>
static __forceinline void destruct_array(A *array, const Vftable *base, T *)
{
    set_vftable(array, base);
    if (array->elements) {
        destruct_elements((T *)array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// MFC's CMap::RemoveAll, inline in the destructor: every entry's object let
// go of, then the buckets and the blocks
static __forceinline void let_go_of(PointTable::Entry *) {}

static __forceinline void let_go_of(TileTable::Entry *entry)
{
    if (entry->numbers)
        entry->numbers->deleting_destructor(1);
}

template <class M, class E>
static __forceinline void destruct_map(M *map, const Vftable *base, E *)
{
    set_vftable(map, base);
    if (map->buckets) {
        for (unsigned i = 0; i < map->bucket_count; i++)
            for (E *entry = map->buckets[i]; entry; entry = entry->next)
                let_go_of(entry);
    }
    if (map->buckets)
        deallocate(map->buckets);
    map->buckets = 0;
    map->count = 0;
    map->free_entries = 0;
    map->blocks->free_chain();
    map->blocks = 0;
    set_vftable(map, &ArrayRoot::vftable);
}

#endif
