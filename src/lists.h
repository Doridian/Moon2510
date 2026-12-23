// The lists' code as a part, a player and a building have it inline
// (src/part.cpp, src/player.cpp, src/building.cpp): arrays of counted
// references (src/array.h) made as their first element is added, walked
// past the elements no longer live, and given back once empty.
#ifndef E2150_LISTS_H
#define E2150_LISTS_H

#include <string.h>
#include "array.h"
#include "collection.h"
#include "command.h"
#include "part.h"
#include "ai.h"

// An element of a list let go of, in the three forms the game's code has:
// inline, by the element's destructor (0x497010), and by its deleting
// destructor (0x404820, its flags 0)
struct Inline {
    static __forceinline void let_go(Class_0073d150 **element)
    {
        ::let_go(*element);
    }
};

struct ByDestructor {
    static __forceinline void let_go(Class_0073d150 **element)
    {
        FUN_00497010(element);
    }
};

struct ByDeleting {
    static __forceinline void let_go(Class_0073d150 **element)
    {
        ((Type_00404820 *)element)->FUN_00404820(0);
    }
};

// An array and its elements given back
static __forceinline void delete_array(Class_0072bcd4 *array)
{
    array->FUN_00416340(1);
}

static __forceinline void delete_array(Class_00733c50 *array)
{
    array->FUN_004d2710(1);
}

static __forceinline void delete_array(Class_00733c60 *array)
{
    array->FUN_004d2160(1);
}

static __forceinline void delete_array(Class_00730aa8 *array)
{
    array->FUN_00474bd0(1);
}

// A list's array made as its first element is added, inline
template <class A>
static __forceinline A *new_array(A *)
{
    A *array = (A *)FUN_006f32e0(sizeof(A));
    if (array) {
        array->field_4 = 0;
        array->field_10 = 0;
        array->field_c = 0;
        array->field_8 = 0;
        set_vftable(array, &A::vftable);
        return array;
    }
    return 0;
}

// MFC's Add
template <class A>
static __forceinline void add(A *array, Class_0073d150 *object)
{
    int index = array->field_8;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(((Class_0073d150 **)array->field_4)[index], object);
}

// An element as it's constructed: empty
struct EmptySlot {
    Class_0073d150 *field_0;

    EmptySlot() : field_0(0) {}
};

// MFC's InsertAt with a count of one: the last of the elements is let go of
// before the rest move up
template <class A>
static __forceinline void insert_at(A *array, int index, Class_0073d150 *object)
{
    int old_size = array->field_8;
    if (index >= old_size)
        array->FUN_0056cee0(index + 1, -1, 1);
    else {
        array->FUN_0056cee0(old_size + 1, -1, 1);
        Class_0073d150 **gone = (Class_0073d150 **)&array->field_4[old_size];
        int count;
        for (count = 1; count; count--, gone++)
            FUN_00497010(gone);
        FUN_0071eb10(&array->field_4[index + 1], &array->field_4[index],
                     (old_size - index) * sizeof *array->field_4);
        construct_elements((EmptySlot *)&array->field_4[index], 1);
    }
    for (int n = 1; n; n--, index++)
        hold(((Class_0073d150 **)array->field_4)[index], object);
}

// A list emptied and its array given back
template <class A>
static __forceinline void empty(A *&list)
{
    if (list) {
        list->FUN_0056cee0(0, -1, 1);
        if (list)
            delete_array(list);
        list = 0;
    }
}

// An array that loses one element: MFC's RemoveAt. As a member of the array
// and not a function given it, VC6 gives the walks the original's registers.
template <class Release, class A>
struct Shrinking : A {
    __forceinline void remove_at(int index)
    {
        int move = this->field_8 - (index + 1);
        Class_0073d150 **gone = (Class_0073d150 **)&this->field_4[index];
        for (int count = 1; count; count--, gone++)
            Release::let_go(gone);
        if (move)
            memcpy(&this->field_4[index], &this->field_4[index + 1], move * sizeof *this->field_4);
        this->field_8--;
    }
};

template <class Release>
struct List {
    template <class A>
    static __forceinline void remove_at(A *array, int index)
    {
        ((Shrinking<Release, A> *)array)->remove_at(index);
    }

    // The next live element after index (the object's bit 0 set), the ones no
    // longer live let go of on the way; 0 at the end
    template <class A>
    static __forceinline int next_live(A *&list, int &index)
    {
        if (!list)
            return 0;
        if (index >= list->field_8)
            return 0;
        ++index;
        while (index < list->field_8) {
            if (list->field_4[index]->field_4 & 1)
                return 1;
            ((Shrinking<Release, A> *)list)->remove_at(index);
        }
        return 0;
    }

    // The same through remove_at, where VC6 needs it for the original's
    // registers
    template <class A>
    static __forceinline int next_live_at(A *&list, int &index)
    {
        if (!list)
            return 0;
        if (index >= list->field_8)
            return 0;
        ++index;
        while (index < list->field_8) {
            if (list->field_4[index]->field_4 & 1)
                return 1;
            remove_at(list, index);
        }
        return 0;
    }

    // An element let go of, and the array once it's empty
    template <class A>
    static __forceinline void remove(A *&list, const int &index)
    {
        ((Shrinking<Release, A> *)list)->remove_at(index);
        if (list->field_8 == 0 && list) {
            delete_array(list);
            list = 0;
        }
    }
};

template <class Release>
static __forceinline void destruct_held(Class_0073d150 **elements, int count, Release *)
{
    for (; count; count--, elements++)
        Release::let_go(elements);
}

// MFC's SetSize for such an array, inline
template <class A, class Release>
static __forceinline void set_size(A *array, int size, Release *form)
{
    if (size == 0) {
        if (array->field_4) {
            Type_00404820 *gone = (Type_00404820 *)array->field_4;
            for (int count = array->field_8; count; count--, gone++)
                gone->FUN_00404820(0);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!array->field_4) {
        array->field_4 = (Class_0073d150 **)FUN_006f32e0(size * sizeof *array->field_4);
        construct_elements((EmptySlot *)array->field_4, size);
        array->field_8 = array->field_c = size;
    } else if (size <= array->field_c) {
        if (size > array->field_8)
            construct_elements((EmptySlot *)&array->field_4[array->field_8], size - array->field_8);
        else if (array->field_8 > size) {
            destruct_held(&array->field_4[size], array->field_8 - size, form);
        }
        array->field_8 = size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < array->field_c + grow ? array->field_c + grow : size;
        Class_0073d150 **data = (Class_0073d150 **)FUN_006f32e0(room * sizeof *data);
        memcpy(data, array->field_4, array->field_8 * sizeof *data);
        construct_elements((EmptySlot *)&data[array->field_8], size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = data;
        array->field_8 = size;
        array->field_c = room;
    }
}

template <class A, class Release>
static __forceinline void add_inline(A *array, Class_0073d150 *object, Release *form)
{
    int index = array->field_8;
    set_size(array, index + 1, form);
    hold(array->field_4[index], object);
}

template <class A>
static __forceinline void add_inline(A *array, Class_0073d150 *object)
{
    add_inline(array, object, (ByDestructor *)0);
}

// One of an array's objects let go of, the rest moved down
static __forceinline void remove_object(Class_0072b384 &objects, int index)
{
    int move = objects.field_8 - (index + 1);
    let_go(objects.field_4[index]);
    if (move)
        memcpy(&objects.field_4[index], &objects.field_4[index + 1],
               move * sizeof *objects.field_4);
    objects.field_8--;
}

#endif
