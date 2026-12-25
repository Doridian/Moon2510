// The array of objects a shot holds, by how far they are (ObjectDistanceArray in
// src/shot.h): how it's made, read, sized, sorted and given back, as
// src/unitarrays.cpp's of units found; and two more arrays made as the
// program starts.
#include <windows.h>
#include <stdlib.h>
#include "array.h"
#include "command.h"
#include "lists.h"
#include "serial.h"
#include "shot.h"

// The vtable of its base, as it's made
struct ObjectDistanceArrayBase {
    static const Vftable vftable;
};

// What the elements are let go of by
static __forceinline void let_go_elements(ObjectDistance *element, int count)
{
    for (; count; count--, element++)
        let_go(element->object);
}

ObjectDistanceArray *ObjectDistanceArray::construct_empty()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &ObjectDistanceArrayBase::vftable);
    return this;
}

extern "C" int __stdcall is_farther(const ObjectDistance *a, const ObjectDistance *b)
{
    return a->distance > b->distance;
}

static __forceinline void destroy(ObjectDistanceArray *array)
{
    set_vftable(array, &ObjectDistanceArrayDestroyed::vftable);
    if (array->elements) {
        ObjectDistance *element = array->elements;
        for (int count = array->count; count; count--, element++)
            if (element->object)
                element->object->release_reference();
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

ObjectDistanceArray *ObjectDistanceArray::deleting_destructor(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Its base's deleting destructor
ObjectDistanceArray *ObjectDistanceArray::deleting_destructor_of_base(unsigned flags)
{
    set_vftable(this, &ObjectDistanceArrayDestroyed::vftable);
    if (elements) {
        let_go_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// MFC's RemoveAll: the elements given back out of line, one by one
static __forceinline void destruct(ObjectDistance *element, int count)
{
    for (; count; count--, element++)
        ((ArrayElement *)element)->deleting_destructor(0);
}

template <class A>
static __forceinline void remove_all(A *array)
{
    if (array->elements) {
        destruct(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    array->count = array->room = 0;
}

// An element's object set to one just read
static __forceinline void set(CountedObject *&slot, CountedObject *const &object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        object->references++;
    let_go(old);
}

int ObjectDistanceArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        ObjectDistance read;
        stream->read_object(&read.object);
        read_value(stream, read.distance);
        int index = this->count;
        set_size(index + 1, -1, 1);
        ObjectDistance &element = elements[index];
        ::set(element.object, read.object);
        element.distance = read.distance;
    }
    return 1;
}

void ObjectDistanceArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        if (elements) {
            let_go_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (ObjectDistance *)allocate_cleared(size * sizeof *elements);
        construct_elements(elements, size);
        count = room = size;
    } else if (size <= room) {
        if (size > count)
            construct_elements(&elements[count], size - count);
        else if (count > size)
            let_go_elements(&elements[size], count - size);
        count = size;
    } else {
        int step = grow_by;
        if (step == 0) {
            step = count / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < this->room + step ? this->room + step : size;
        ObjectDistance *moved = (ObjectDistance *)allocate_cleared(room * sizeof *moved);
        memcpy(moved, elements, count * sizeof *moved);
        construct_elements(&moved[count], size - count);
        deallocate(elements);
        elements = moved;
        count = size;
        this->room = room;
    }
}

// Quicksort, about the middle one; last -1: the whole array.
void ObjectDistanceArray::sort(int first, int last)
{
    if (last == -1) {
        last = count - 1;
        if (count == 0)
            return;
    }
    int from = first;
    int to = last;
    ObjectDistance middle(elements[(first + last) / 2]);
    if (first < last) {
        do {
            while (is_before(&elements[first], &middle))
                first++;
            while (is_before(&middle, &elements[last]))
                last--;
            if (first > last)
                break;
            ObjectDistance swapped(elements[first]);
            elements[first] = elements[last];
            elements[last] = swapped;
            first++;
            last--;
        } while (first < last);
        if (from < last)
            sort(from, last);
        if (first < to)
            sort(first, to);
    }
}

ObjectDistance *ObjectDistance::assign(const ObjectDistance *other)
{
    CountedObject *old = object;
    object = other->object;
    if (object)
        object->references++;
    ::release(old);
    distance = other->distance;
    return this;
}

// What a reference refers to
CountedObject *HeldCounted::get()
{
    return object;
}
