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
    static __forceinline void let_go(CountedObject **element)
    {
        ::let_go(*element);
    }
};

struct ByDestructor {
    static __forceinline void let_go(CountedObject **element)
    {
        FUN_00497010(element);
    }
};

struct ByDeleting {
    static __forceinline void let_go(CountedObject **element)
    {
        ((Type_00404820 *)element)->FUN_00404820(0);
    }
};

// An array and its elements given back
static __forceinline void delete_array(ObjectArray *array)
{
    array->deleting_destructor(1);
}

static __forceinline void delete_array(VehicleArray *array)
{
    array->deleting_destructor(1);
}

static __forceinline void delete_array(UnitListArray *array)
{
    array->deleting_destructor(1);
}

static __forceinline void delete_array(Class_00730aa8 *array)
{
    array->deleting_destructor(1);
}

// A list's array made as its first element is added, inline
template <class A>
static __forceinline A *new_array(A *)
{
    A *array = (A *)allocate_cleared(sizeof(A));
    if (array) {
        array->elements = 0;
        array->grow_by = 0;
        array->room = 0;
        array->count = 0;
        set_vftable(array, &A::vftable);
        return array;
    }
    return 0;
}

// MFC's Add
template <class A>
static __forceinline void add(A *array, CountedObject *object)
{
    int index = array->count;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(((CountedObject **)array->elements)[index], object);
}

// An element as it's constructed: empty
struct EmptySlot {
    CountedObject *field_0;

    EmptySlot() : field_0(0) {}
};

// MFC's InsertAt with a count of one: the last of the elements is let go of
// before the rest move up
template <class A>
static __forceinline void insert_at(A *array, int index, CountedObject *object)
{
    int old_size = array->count;
    if (index >= old_size)
        array->FUN_0056cee0(index + 1, -1, 1);
    else {
        array->FUN_0056cee0(old_size + 1, -1, 1);
        CountedObject **gone = (CountedObject **)&array->elements[old_size];
        int count;
        for (count = 1; count; count--, gone++)
            FUN_00497010(gone);
        FUN_0071eb10(&array->elements[index + 1], &array->elements[index],
                     (old_size - index) * sizeof *array->elements);
        construct_elements((EmptySlot *)&array->elements[index], 1);
    }
    for (int n = 1; n; n--, index++)
        hold(((CountedObject **)array->elements)[index], object);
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
        int move = this->count - (index + 1);
        CountedObject **gone = (CountedObject **)&this->elements[index];
        for (int count = 1; count; count--, gone++)
            Release::let_go(gone);
        if (move)
            memcpy(&this->elements[index], &this->elements[index + 1], move * sizeof *this->elements);
        this->count--;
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
        if (index >= list->count)
            return 0;
        ++index;
        while (index < list->count) {
            if (list->elements[index]->flags & 1)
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
        if (index >= list->count)
            return 0;
        ++index;
        while (index < list->count) {
            if (list->elements[index]->flags & 1)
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
        if (list->count == 0 && list) {
            delete_array(list);
            list = 0;
        }
    }
};

template <class Release>
static __forceinline void destruct_held(CountedObject **elements, int count, Release *)
{
    for (; count; count--, elements++)
        Release::let_go(elements);
}

// MFC's SetSize for such an array, inline
template <class A, class Release>
static __forceinline void set_size(A *array, int size, Release *form)
{
    if (size == 0) {
        if (array->elements) {
            Type_00404820 *gone = (Type_00404820 *)array->elements;
            for (int count = array->count; count; count--, gone++)
                gone->FUN_00404820(0);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (CountedObject **)allocate_cleared(size * sizeof *array->elements);
        construct_elements((EmptySlot *)array->elements, size);
        array->count = array->room = size;
    } else if (size <= array->room) {
        if (size > array->count)
            construct_elements((EmptySlot *)&array->elements[array->count], size - array->count);
        else if (array->count > size) {
            destruct_held(&array->elements[size], array->count - size, form);
        }
        array->count = size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < array->room + grow ? array->room + grow : size;
        CountedObject **data = (CountedObject **)allocate_cleared(room * sizeof *data);
        memcpy(data, array->elements, array->count * sizeof *data);
        construct_elements((EmptySlot *)&data[array->count], size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = size;
        array->room = room;
    }
}

template <class A, class Release>
static __forceinline void add_inline(A *array, CountedObject *object, Release *form)
{
    int index = array->count;
    set_size(array, index + 1, form);
    hold(array->elements[index], object);
}

template <class A>
static __forceinline void add_inline(A *array, CountedObject *object)
{
    add_inline(array, object, (ByDestructor *)0);
}

// One of an array's objects let go of, the rest moved down
static __forceinline void remove_object(OrderArray &objects, int index)
{
    int move = objects.count - (index + 1);
    let_go(objects.elements[index]);
    if (move)
        memcpy(&objects.elements[index], &objects.elements[index + 1],
               move * sizeof *objects.elements);
    objects.count--;
}

#endif
