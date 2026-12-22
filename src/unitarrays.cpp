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

// The vtables the destructors store
struct Class_0072bce4 {
    static const Vftable vftable;
};

// What the elements are let go of by
static __forceinline void let_go_elements(Class_0073d150 **element, int count)
{
    for (; count--; element++)
        let_go(*element);
}

static __forceinline void let_go_elements(Type_0075e160 *element, int count)
{
    for (; count--; element++)
        let_go(element->field_0);
}

template <class A, class T>
static __forceinline A *delete_array(A *array, const Vftable *table, T *elements, unsigned flags)
{
    set_vftable(array, table);
    if (array->field_4) {
        let_go_elements((T *)array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

Class_0072bca8 *Class_0072bca8::FUN_00416220(unsigned flags)
{
    return delete_array(this, &Class_0072bcb8::vftable, (Class_0073d150 **)0, flags);
}

Class_0072b6ec *Class_0072b6ec::FUN_004162b0(unsigned flags)
{
    return delete_array(this, &Class_0072b6ec::vftable, (Type_0075e160 *)0, flags);
}

Class_0072bcd4 *Class_0072bcd4::FUN_00416340(unsigned flags)
{
    return delete_array(this, &Class_0072bce4::vftable, (Class_0073d150 **)0, flags);
}

// --- the array of units found -------------------------------------------------

static __forceinline void destroy(Class_0072b6dc *array)
{
    set_vftable(array, &Class_0072b6ec::vftable);
    if (array->field_4) {
        Type_0075e160 *element = array->field_4;
        for (int count = array->field_8; count--; element++)
            if (element->field_0)
                element->field_0->FUN_0040bb50();
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_0072b6dc *Class_0072b6dc::FUN_00415b10(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_00415b80(const Type_0075e160 *a, const Type_0075e160 *b)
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
    DAT_0075e160.field_4 = 0;
    DAT_0075e160.field_10 = 0;
    DAT_0075e160.field_c = 0;
    DAT_0075e160.field_8 = 0;
    DAT_0075e160.field_14 = FUN_00415b80;
    set_vftable(&DAT_0075e160, &Class_0072b6dc::vftable);
    atexit(FUN_0040bae0);
}

// --- a building in turn ---------------------------------------------------------

// The buildings 0x413240 finds: made as it's first called, given back as the
// program ends
extern "C" Class_0072bcd4 DAT_0075a040;
extern "C" BYTE DAT_0075a054;           // bit 0: it's made

static __forceinline void destroy(Class_0072bcd4 *array)
{
    set_vftable(array, &Class_0072bce4::vftable);
    if (array->field_4) {
        Class_0073d150 **element = array->field_4;
        int count = array->field_8;
        if (count != 0)
            for (; count--; element++)
                let_go(*element);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

extern "C" void FUN_00413630()
{
    destroy(&DAT_0075a040);
}

// MFC's RemoveAll: the elements given back out of line, one by one
static __forceinline void destruct(Type_0075e160 *element, int count)
{
    for (; count--; element++)
        ((Type_00404820 *)element)->FUN_00404820(0);
}

static __forceinline void destruct(Class_0072dd94 **element, int count)
{
    for (; count--; element++)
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

int Class_0072b6ec::FUN_004157c0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        Type_0075e160 read;
        stream->FUN_006ef240(&read.field_0);
        read_value(stream, read.field_4);
        int index = field_8;
        FUN_00415ba0(index + 1, -1, 1);
        Type_0075e160 &element = field_4[index];
        ::set(element.field_0, read.field_0);
        element.field_4 = read.field_4;
    }
    return 1;
}

int Class_0072b6ec::FUN_00415930(Class_0073d078 *stream)
{
    int count = field_8;
    stream->FUN_006f4990(&count, sizeof count);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Type_0075e160 &element = field_4[i];
        stream->FUN_006ef0b0(element.field_0);
        write_value(stream, element.field_4);
    }
    return 1;
}

int Class_0072bca8::FUN_004159c0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    ::remove_all(this);
    for (int i = 0; i < count; i++) {
        Class_0073d150 *read = 0;
        stream->FUN_006ef240(&read);
        Class_0073d150 *object = read;
        int index = field_8;
        FUN_0056cee0(index + 1, -1, 1);
        ::set(((Class_0073d150 **)field_4)[index], object);
        ::let_go(read);
    }
    return 1;
}

void Class_0072b6ec::FUN_00415ba0(int size, int grow, int release)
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
        field_4 = (Type_0075e160 *)FUN_006f32e0(size * sizeof *field_4);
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
        Type_0075e160 *moved = (Type_0075e160 *)FUN_006f32e0(room * sizeof *moved);
        memcpy(moved, field_4, field_8 * sizeof *moved);
        construct_elements(&moved[field_8], size - field_8);
        FUN_0071e2bc(field_4);
        field_4 = moved;
        field_8 = size;
        field_c = room;
    }
}

// Quicksort, about the middle one; last -1: the whole array.
// Inline once in 0x413fb0
__forceinline void Class_0072b6dc::FUN_00415e30(int first, int last)
{
    if (last == -1) {
        last = field_8 - 1;
        if (field_8 == 0)
            return;
    }
    int from = first;
    int to = last;
    Type_0075e160 middle(field_4[(first + last) / 2]);
    if (first < last) {
        do {
            while (field_14(&field_4[first], &middle))
                first++;
            while (field_14(&middle, &field_4[last]))
                last--;
            if (first > last)
                break;
            Type_0075e160 swapped(field_4[first]);
            field_4[first] = field_4[last];
            field_4[last] = swapped;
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

static __forceinline void add(Class_0072bcd4 &array, Class_0072c744 *building)
{
    int index = array.field_8;
    array.FUN_0056cee0(index + 1, -1, 1);
    hold(array.field_4[index], (Class_0073d150 *)building);
}

Class_0072c744 *Class_0072b6fc::FUN_00413240(int kind)
{
    if (!(DAT_0075a054 & 1)) {
        DAT_0075a054 |= 1;
        DAT_0075a040.field_4 = 0;
        DAT_0075a040.field_10 = 0;
        DAT_0075a040.field_c = 0;
        DAT_0075a040.field_8 = 0;
        set_vftable(&DAT_0075a040, &Class_0072bcd4::vftable);
        atexit(FUN_00413630);
    }
    Type_004127b0 at(0, 0, 0);
    int count = DAT_0075a040.field_8;
    if (count > 0) {
        Class_0073d150 **element = DAT_0075a040.field_4;
        for (int i = 0; i < count; i++, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        DAT_0075a040.field_8 = 0;
    }
    Class_0072c744 *best;
    start(best, FUN_00412f80(kind));
    if (best) {
        add(DAT_0075a040, best);
        at.FUN_00413220(&best->field_28);
        int most = far_apart(field_28, at);
        most += most / 2;
        Class_0072bcd4 **buildings = FUN_00477690()->FUN_004cb610();
        int i = -1;
        while (List<ByDeleting>::next_live(*buildings, i)) {
            Class_0072c744 *building = (Class_0072c744 *)(*buildings)->field_4[i];
            if (building->field_fc != kind || building == best)
                continue;
            if (best->field_114 && !building->field_114)
                continue;
            at.field_0 = building->field_28.field_0;
            at.field_2 = building->field_28.field_2;
            at.field_4 = building->field_28.field_4;
            if (far_apart(field_28, at) <= most)
                add(DAT_0075a040, building);
        }
        int turn = FUN_00477690()->field_280++;
        hold(best, (Class_0072c744 *)DAT_0075a040.field_4[turn % DAT_0075a040.field_8]);
    }
    int left = DAT_0075a040.field_8;
    if (left > 0) {
        Class_0073d150 **element = DAT_0075a040.field_4;
        for (; left--; element++)
            let_go(*element);
        DAT_0075a040.field_8 = 0;
    }
    let_go(best);
    return best;
}
