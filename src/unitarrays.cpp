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
        let_go(element->unit);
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
    return delete_array(this, &CommandArrayBase::vftable, (CountedObject **)0, flags);
}

FoundUnitArray *FoundUnitArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &FoundUnitArray::vftable, (FoundUnit *)0, flags);
}

ObjectArray *ObjectArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &HeldObjectArrayBase::vftable, (CountedObject **)0, flags);
}

// --- the array of units found -------------------------------------------------

static __forceinline void destroy(SortedFoundUnitArray *array)
{
    set_vftable(array, &FoundUnitArray::vftable);
    if (array->elements) {
        FoundUnit *element = array->elements;
        for (int count = array->count; count; count--, element++)
            if (element->unit)
                element->unit->release_reference();
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

SortedFoundUnitArray *SortedFoundUnitArray::own_deleting_destructor(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall is_nearer(const FoundUnit *a, const FoundUnit *b)
{
    return a->distance < b->distance;
}

// The static one made and, as the program ends, given back
extern "C" BYTE g_found_units_gone;     // bit 0: it's gone

extern "C" void destruct_found_units()
{
    if (!(g_found_units_gone & 1)) {
        g_found_units_gone |= 1;
        destroy(&g_found_units);
    }
}

extern "C" void construct_found_units()
{
    g_found_units.elements = 0;
    g_found_units.grow_by = 0;
    g_found_units.room = 0;
    g_found_units.count = 0;
    g_found_units.is_before = is_nearer;
    set_vftable(&g_found_units, &SortedFoundUnitArray::vftable);
    atexit(destruct_found_units);
}

// --- a building in turn ---------------------------------------------------------

// The buildings CActive::next_building_of_kind finds: made as it's first called, given back as the
// program ends
extern "C" ObjectArray g_found_buildings;
extern "C" BYTE g_found_buildings_statics;  // bit 0: it's made

static __forceinline void destroy(ObjectArray *array)
{
    set_vftable(array, &HeldObjectArrayBase::vftable);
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

extern "C" void destruct_found_buildings()
{
    destroy(&g_found_buildings);
}

// MFC's RemoveAll: the elements given back out of line, one by one
static __forceinline void destruct(FoundUnit *element, int count)
{
    for (; count; count--, element++)
        ((ArrayElement *)element)->deleting_destructor(0);
}

static __forceinline void destruct(UnitCommand **element, int count)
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

int FoundUnitArray::read(Stream *stream)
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
        stream->read_object(&read.unit);
        read_value(stream, read.distance);
        int index = this->count;
        set_size(index + 1, -1, 1);
        FoundUnit &element = elements[index];
        ::set(element.unit, read.unit);
        element.distance = read.distance;
    }
    return 1;
}

int FoundUnitArray::write(Stream *stream)
{
    int count = this->count;
    stream->write(&count, sizeof count);
    write_value(stream, grow_by);
    for (int i = 0; i < this->count; i++) {
        FoundUnit &element = elements[i];
        stream->write_object(element.unit);
        write_value(stream, element.distance);
    }
    return 1;
}

int CommandArray::read(Stream *stream)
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
        set_size(index + 1, -1, 1);
        ::set(((CountedObject **)elements)[index], object);
        ::let_go(read);
    }
    return 1;
}

void FoundUnitArray::set_size(int size, int grow, int release)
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
// In place in one of the searches
__forceinline void SortedFoundUnitArray::sort(int first, int last)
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
            while (is_before(&elements[first], &middle))
                first++;
            while (is_before(&middle, &elements[last]))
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
            sort(from, last);
        if (first < to)
            sort(first, to);
    }
}

extern "C" void sort_found_units()
{
    g_found_units.sort(0, -1);
}

static __forceinline void add(ObjectArray &array, Building *building)
{
    int index = array.count;
    array.set_size(index + 1, -1, 1);
    hold(array.elements[index], (CountedObject *)building);
}

Building *CActive::next_building_of_kind(int kind)
{
    if (!(g_found_buildings_statics & 1)) {
        g_found_buildings_statics |= 1;
        g_found_buildings.elements = 0;
        g_found_buildings.grow_by = 0;
        g_found_buildings.room = 0;
        g_found_buildings.count = 0;
        set_vftable(&g_found_buildings, &ObjectArray::vftable);
        atexit(destruct_found_buildings);
    }
    Position at(0, 0, 0);
    int count = g_found_buildings.count;
    if (count > 0) {
        CountedObject **element = g_found_buildings.elements;
        for (int i = 0; i < count; i++, element++)
            ((ArrayElement *)element)->deleting_destructor(0);
        g_found_buildings.count = 0;
    }
    Building *best;
    start(best, nearest_building_of_kind(kind));
    if (best) {
        add(g_found_buildings, best);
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
                add(g_found_buildings, building);
        }
        int turn = player_part()->near_building_turn++;
        hold(best, (Building *)g_found_buildings.elements[turn % g_found_buildings.count]);
    }
    int left = g_found_buildings.count;
    if (left > 0) {
        CountedObject **element = g_found_buildings.elements;
        for (; left; left--, element++)
            let_go(*element);
        g_found_buildings.count = 0;
    }
    let_go(best);
    return best;
}
