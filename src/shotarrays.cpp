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
static __forceinline void let_go_elements(Type_004a5120 *element, int count)
{
    for (; count; count--, element++)
        let_go(element->field_0);
}

Class_00732640 *Class_00732640::FUN_004a5320()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &Class_00732664::vftable);
    return this;
}

extern "C" int __stdcall FUN_004a5300(const Type_004a5120 *a, const Type_004a5120 *b)
{
    return a->field_4 > b->field_4;
}

static __forceinline void destroy(Class_00732640 *array)
{
    set_vftable(array, &Class_00732650::vftable);
    if (array->field_4) {
        Type_004a5120 *element = array->field_4;
        for (int count = array->field_8; count; count--, element++)
            if (element->field_0)
                element->field_0->FUN_0040bb50();
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_00732640 *Class_00732640::FUN_004a5290(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// Its base's slot 3
Class_00732640 *Class_00732640::FUN_004a5820(unsigned flags)
{
    set_vftable(this, &Class_00732650::vftable);
    if (field_4) {
        let_go_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// MFC's RemoveAll: the elements given back out of line, one by one
static __forceinline void destruct(Type_004a5120 *element, int count)
{
    for (; count; count--, element++)
        ((Type_00404820 *)element)->FUN_00404820(0);
}

template <class A>
static __forceinline void remove_all(A *array)
{
    if (array->field_4) {
        destruct(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    array->field_8 = array->field_c = 0;
}

// An element's object set to one just read
static __forceinline void set(Class_0073d150 *&slot, Class_0073d150 *const &object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        object->field_8++;
    let_go(old);
}

int Class_00732640::FUN_004a5120(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        Type_004a5120 read;
        stream->FUN_006ef240(&read.field_0);
        read_value(stream, read.field_4);
        int index = field_8;
        FUN_004a53a0(index + 1, -1, 1);
        Type_004a5120 &element = field_4[index];
        ::set(element.field_0, read.field_0);
        element.field_4 = read.field_4;
    }
    return 1;
}

void Class_00732640::FUN_004a53a0(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        if (field_4) {
            let_go_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    } else if (!field_4) {
        field_4 = (Type_004a5120 *)FUN_006f32e0(size * sizeof *field_4);
        construct_elements(field_4, size);
        field_8 = field_c = size;
    } else if (size <= field_c) {
        if (size > field_8)
            construct_elements(&field_4[field_8], size - field_8);
        else if (field_8 > size)
            let_go_elements(&field_4[size], field_8 - size);
        field_8 = size;
    } else {
        int step = field_10;
        if (step == 0) {
            step = field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < field_c + step ? field_c + step : size;
        Type_004a5120 *moved = (Type_004a5120 *)FUN_006f32e0(room * sizeof *moved);
        memcpy(moved, field_4, field_8 * sizeof *moved);
        construct_elements(&moved[field_8], size - field_8);
        FUN_0071e2bc(field_4);
        field_4 = moved;
        field_8 = size;
        field_c = room;
    }
}

// Quicksort, about the middle one; last -1: the whole array.
void Class_00732640::FUN_004a5610(int first, int last)
{
    if (last == -1) {
        last = field_8 - 1;
        if (field_8 == 0)
            return;
    }
    int from = first;
    int to = last;
    Type_004a5120 middle(field_4[(first + last) / 2]);
    if (first < last) {
        do {
            while (field_14(&field_4[first], &middle))
                first++;
            while (field_14(&middle, &field_4[last]))
                last--;
            if (first > last)
                break;
            Type_004a5120 swapped(field_4[first]);
            field_4[first] = field_4[last];
            field_4[last] = swapped;
            first++;
            last--;
        } while (first < last);
        if (from < last)
            FUN_004a5610(from, last);
        if (first < to)
            FUN_004a5610(first, to);
    }
}

Type_004a5120 *Type_004a5120::FUN_004a58b0(const Type_004a5120 *other)
{
    Class_0073d150 *old = field_0;
    field_0 = other->field_0;
    if (field_0)
        field_0->field_8++;
    ::release(old);
    field_4 = other->field_4;
    return this;
}

// What a reference refers to
Class_0073d150 *Type_00537590::FUN_004a5110()
{
    return field_0;
}
