// The units' arrays: the ones of commands and of units found, how they're
// read, written, sized, sorted and given back (the shape of MFC's CArray,
// src/array.h).
#include <windows.h>
#include <stdlib.h>
#include "unitbase.h"
#include "command.h"
#include "building.h"
#include "part.h"
#include "lists.h"
#include "serial.h"

// What the elements are let go of by
static __forceinline void let_go_elements(CountedObject **element, int count)
{
    for (; count; count--, element++)
        let_go(*element);
}

static __forceinline void let_go_elements(FoundUnit *element, int count)
{
    for (; count; count--, element++)
        let_go(element->field_0);
}

template <class A, class T>
static __forceinline A *delete_array(A *array, const Vftable *table, T *elements, unsigned flags)
{
    set_vftable(array, table);
    if (array->elements) {
        let_go_elements((T *)array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(array);
    return array;
}

CommandArray *CommandArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072bcb8::vftable, (CountedObject **)0, flags);
}

Class_0072b6ec *Class_0072b6ec::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072b6ec::vftable, (FoundUnit *)0, flags);
}

ObjectArray *ObjectArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072bce4::vftable, (CountedObject **)0, flags);
}

// --- the array of units found -------------------------------------------------

static __forceinline void destroy(Class_0072b6dc *array)
{
    set_vftable(array, &Class_0072b6ec::vftable);
    if (array->elements) {
        FoundUnit *element = array->elements;
        for (int count = array->count; count; count--, element++)
            if (element->field_0)
                element->field_0->release_reference();
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

Class_0072b6dc *Class_0072b6dc::FUN_00415b10(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall FUN_00415b80(const FoundUnit *a, const FoundUnit *b)
{
    return a->field_4 < b->field_4;
}

// The static one made and, as the program ends, given back
extern "C" BYTE DAT_0075e158;           // bit 0: it's gone

extern "C" void FUN_0040bae0()
{
    if (!(DAT_0075e158 & 1)) {
        DAT_0075e158 |= 1;
        destroy(&DAT_0075e160);
    }
}

extern "C" void FUN_0040baa0()
{
    DAT_0075e160.elements = 0;
    DAT_0075e160.grow_by = 0;
    DAT_0075e160.room = 0;
    DAT_0075e160.count = 0;
    DAT_0075e160.field_14 = FUN_00415b80;
    set_vftable(&DAT_0075e160, &Class_0072b6dc::vftable);
    atexit(FUN_0040bae0);
}

// --- a building in turn ---------------------------------------------------------

// The buildings 0x413240 finds: made as it's first called, given back as the
// program ends
extern "C" ObjectArray DAT_0075a040;
extern "C" BYTE DAT_0075a054;           // bit 0: it's made

static __forceinline void destroy(ObjectArray *array)
{
    set_vftable(array, &Class_0072bce4::vftable);
    if (array->elements) {
        CountedObject **element = array->elements;
        int count = array->count;
        if (count != 0)
            for (; count; count--, element++)
                let_go(*element);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

extern "C" void FUN_00413630()
{
    destroy(&DAT_0075a040);
}

// MFC's RemoveAll: the elements given back out of line, one by one
static __forceinline void destruct(FoundUnit *element, int count)
{
    for (; count; count--, element++)
        ((Type_00404820 *)element)->FUN_00404820(0);
}

static __forceinline void destruct(UnitCommand **element, int count)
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

int Class_0072b6ec::FUN_004157c0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        FoundUnit read;
        stream->read_object(&read.field_0);
        read_value(stream, read.field_4);
        int index = this->count;
        FUN_00415ba0(index + 1, -1, 1);
        FoundUnit &element = elements[index];
        ::set(element.field_0, read.field_0);
        element.field_4 = read.field_4;
    }
    return 1;
}

int Class_0072b6ec::FUN_00415930(Stream *stream)
{
    int count = this->count;
    stream->write(&count, sizeof count);
    write_value(stream, grow_by);
    for (int i = 0; i < this->count; i++) {
        FoundUnit &element = elements[i];
        stream->write_object(element.field_0);
        write_value(stream, element.field_4);
    }
    return 1;
}

int CommandArray::FUN_004159c0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        CountedObject *read = 0;
        stream->read_object(&read);
        CountedObject *object = read;
        int index = this->count;
        FUN_0056cee0(index + 1, -1, 1);
        ::set(((CountedObject **)elements)[index], object);
        ::let_go(read);
    }
    return 1;
}

void Class_0072b6ec::FUN_00415ba0(int size, int grow, int release)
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
        elements = (FoundUnit *)allocate_cleared(size * sizeof *elements);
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
        FoundUnit *moved = (FoundUnit *)allocate_cleared(room * sizeof *moved);
        memcpy(moved, elements, count * sizeof *moved);
        construct_elements(&moved[count], size - count);
        deallocate(elements);
        elements = moved;
        count = size;
        this->room = room;
    }
}

// Quicksort, about the middle one; last -1: the whole array.
// Inline once in 0x413fb0
__forceinline void Class_0072b6dc::FUN_00415e30(int first, int last)
{
    if (last == -1) {
        last = count - 1;
        if (count == 0)
            return;
    }
    int from = first;
    int to = last;
    FoundUnit middle(elements[(first + last) / 2]);
    if (first < last) {
        do {
            while (field_14(&elements[first], &middle))
                first++;
            while (field_14(&middle, &elements[last]))
                last--;
            if (first > last)
                break;
            FoundUnit swapped(elements[first]);
            elements[first] = elements[last];
            elements[last] = swapped;
            first++;
            last--;
        } while (first < last);
        if (from < last)
            FUN_00415e30(from, last);
        if (first < to)
            FUN_00415e30(first, to);
    }
}

extern "C" void FUN_00413fb0()
{
    DAT_0075e160.FUN_00415e30(0, -1);
}

static __forceinline void add(ObjectArray &array, Building *building)
{
    int index = array.count;
    array.FUN_0056cee0(index + 1, -1, 1);
    hold(array.elements[index], (CountedObject *)building);
}

Building *CActive::FUN_00413240(int kind)
{
    if (!(DAT_0075a054 & 1)) {
        DAT_0075a054 |= 1;
        DAT_0075a040.elements = 0;
        DAT_0075a040.grow_by = 0;
        DAT_0075a040.room = 0;
        DAT_0075a040.count = 0;
        set_vftable(&DAT_0075a040, &ObjectArray::vftable);
        atexit(FUN_00413630);
    }
    Position at(0, 0, 0);
    int count = DAT_0075a040.count;
    if (count > 0) {
        CountedObject **element = DAT_0075a040.elements;
        for (int i = 0; i < count; i++, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        DAT_0075a040.count = 0;
    }
    Building *best;
    start(best, FUN_00412f80(kind));
    if (best) {
        add(DAT_0075a040, best);
        at.assign(&best->position);
        int most = far_apart(position, at);
        most += most / 2;
        ObjectArray **buildings = player_part()->buildings_slot();
        int i = -1;
        while (List<ByDeleting>::next_live(*buildings, i)) {
            Building *building = (Building *)(*buildings)->elements[i];
            if (building->building_kind != kind || building == best)
                continue;
            if (best->is_on && !building->is_on)
                continue;
            at.x = building->position.x;
            at.y = building->position.y;
            at.z = building->position.z;
            if (far_apart(position, at) <= most)
                add(DAT_0075a040, building);
        }
        int turn = player_part()->field_284++;
        hold(best, (Building *)DAT_0075a040.elements[turn % DAT_0075a040.count]);
    }
    int left = DAT_0075a040.count;
    if (left > 0) {
        CountedObject **element = DAT_0075a040.elements;
        for (; left; left--, element++)
            let_go(*element);
        DAT_0075a040.count = 0;
    }
    let_go(best);
    return best;
}
