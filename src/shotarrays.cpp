// The array of objects a shot holds, by how far they are (Class_00732640 in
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
struct Class_00732664 {
    static const Vftable vftable;
};

// What the elements are let go of by
static __forceinline void let_go_elements(ObjectDistance *element, int count)
{
    for (; count; count--, element++)
        let_go(element->field_0);
}

Class_00732640 *Class_00732640::FUN_004a5320()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &Class_00732664::vftable);
    return this;
}

extern "C" int __stdcall FUN_004a5300(const ObjectDistance *a, const ObjectDistance *b)
{
    return a->field_4 > b->field_4;
}

static __forceinline void destroy(Class_00732640 *array)
{
    set_vftable(array, &Class_00732650::vftable);
    if (array->elements) {
        ObjectDistance *element = array->elements;
        for (int count = array->count; count; count--, element++)
            if (element->field_0)
                element->field_0->release_reference();
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

Class_00732640 *Class_00732640::deleting_destructor(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Its base's slot 3
Class_00732640 *Class_00732640::FUN_004a5820(unsigned flags)
{
    set_vftable(this, &Class_00732650::vftable);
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
        ((Type_00404820 *)element)->FUN_00404820(0);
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

int Class_00732640::FUN_004a5120(Stream *stream)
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
        stream->read_object(&read.field_0);
        read_value(stream, read.field_4);
        int index = this->count;
        FUN_004a53a0(index + 1, -1, 1);
        ObjectDistance &element = elements[index];
        ::set(element.field_0, read.field_0);
        element.field_4 = read.field_4;
    }
    return 1;
}

void Class_00732640::FUN_004a53a0(int size, int grow, int release)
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
void Class_00732640::FUN_004a5610(int first, int last)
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
            while (field_14(&elements[first], &middle))
                first++;
            while (field_14(&middle, &elements[last]))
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
            FUN_004a5610(from, last);
        if (first < to)
            FUN_004a5610(first, to);
    }
}

ObjectDistance *ObjectDistance::assign(const ObjectDistance *other)
{
    CountedObject *old = field_0;
    field_0 = other->field_0;
    if (field_0)
        field_0->references++;
    ::release(old);
    field_4 = other->field_4;
    return this;
}

// What a reference refers to
CountedObject *Type_00537590::get()
{
    return object;
}
