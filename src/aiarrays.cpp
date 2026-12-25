// The arrays of what the computer player has ordered in a level (src/ai.h):
// their streams, destructors and the elements' own functions.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "part.h"
#include "unit.h"
#include "serial.h"
#include "arrays.h"

// --- the elements -------------------------------------------------------------

template <class T>
static __forceinline void destroy_elements(T *elements, int count)
{
    for (; count; count--, elements++)
        elements->~T();
}

// A slot's object read from a stream: the one it held let go of first
static __forceinline void read_held(Stream *stream, CountedObject *&slot)
{
    if (slot)
        slot->give_up();
    slot = 0;
    stream->read_object(&slot);
}

// One added at an array's end
template <class A, class E>
static __forceinline void add_element(A *array, const E &entry)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index] = entry;
}

// The deleting destructors, out of line
template <class T>
static __forceinline T *delete_element(T *element, unsigned flags)
{
    element->~T();
    if (flags & 1)
        deallocate(element);
    return element;
}

OrderedProduct *OrderedProduct::deleting_destructor(unsigned flags)
{
    return delete_element(this, flags);
}

BuildingPlan *BuildingPlan::deleting_destructor(unsigned flags)
{
    return delete_element(this, flags);
}

ObjectPair *ObjectPair::deleting_destructor(unsigned flags)
{
    return delete_element(this, flags);
}

void ObjectPair::destruct()
{
    this->~ObjectPair();
}

OrderedProduct &OrderedProduct::assign_called(const OrderedProduct &other)
{
    *this = other;
    return *this;
}

BuildingPlan &BuildingPlan::assign_called(const BuildingPlan &other)
{
    *this = other;
    return *this;
}

// --- the arrays' destructors ----------------------------------------------------

template <class A, class Template>
static __forceinline void destruct_held(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        destroy_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

void BuildingPlanArray::destruct()
{
    destruct_held(this, (BuildingPlanArrayBase *)0);
}

void ObjectPairArray::destruct()
{
    destruct_held(this, (ObjectPairArrayBase *)0);
}

template <class A, class Template>
static __forceinline void destruct_plain(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

void WantedUnitArray::destruct()
{
    destruct_plain(this, (WantedUnitArrayBase *)0);
}

// The same for arrays of references
template <class A, class Template>
static __forceinline void destruct_references(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        give_up_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

void CountedObjectArray::destruct()
{
    destruct_references(this, (CountedObjectArrayBase *)0);
}

void VehicleArray::destruct()
{
    destruct_references(this, (VehicleArrayBase *)0);
}

void UnitListArray::destruct()
{
    destruct_references(this, (UnitListArrayBase *)0);
}

// The array template's own deleting destructors, by its element
template <class A>
static __forceinline A *delete_if(A *array, unsigned flags)
{
    if (flags & 1)
        deallocate(array);
    return array;
}

CountedObjectArray *CountedObjectArray::base_deleting_destructor(unsigned flags)
{
    destruct_references(this, (CountedObjectArrayBase *)0);
    return delete_if(this, flags);
}

OrderedBuildingArray *OrderedBuildingArray::base_deleting_destructor(unsigned flags)
{
    destruct_held(this, (OrderedBuildingArrayInUse *)0);
    return delete_if(this, flags);
}

OrderedProductArray *OrderedProductArray::base_deleting_destructor(unsigned flags)
{
    destruct_held(this, (OrderedProductArrayInUse *)0);
    return delete_if(this, flags);
}

BuildingPlanArray *BuildingPlanArray::base_deleting_destructor(unsigned flags)
{
    destruct_held(this, (BuildingPlanArrayBase *)0);
    return delete_if(this, flags);
}

WantedUnitArray *WantedUnitArray::base_deleting_destructor(unsigned flags)
{
    destruct_plain(this, (WantedUnitArrayBase *)0);
    return delete_if(this, flags);
}

ObjectPairArray *ObjectPairArray::base_deleting_destructor(unsigned flags)
{
    destruct_held(this, (ObjectPairArrayBase *)0);
    return delete_if(this, flags);
}

// --- the arrays' streams --------------------------------------------------------

// An element destroyed by its deleting destructor, its flags 0
static __forceinline void delete_out_of_line(ObjectPair *element)
{
    element->deleting_destructor(0);
}
static __forceinline void delete_out_of_line(OrderedBuilding *element)
{
    ((ArrayElement *)element)->deleting_destructor(0);
}
static __forceinline void delete_out_of_line(OrderedProduct *element)
{
    element->deleting_destructor(0);
}
static __forceinline void delete_out_of_line(BuildingPlan *element)
{
    element->deleting_destructor(0);
}

template <class T>
static __forceinline void delete_elements(T *elements, int count)
{
    for (; count; count--, elements++)
        delete_out_of_line(elements);
}

// How many there are, and the step, read; what the array held is given back
template <class A>
static __forceinline void read_start(A *array, Stream *stream, int &count, int &grow)
{
    count = 0;
    grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        array->grow_by = grow;
    if (array->elements) {
        delete_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    array->count = array->room = 0;
}

int OrderedBuildingArray::read(Stream *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        OrderedBuilding entry;
        read_held(stream, entry.builder);
        if (!((Position *)&entry.tile)->read(stream))
            stream->status = STATUS_MISUSE;
        read_value(stream, entry.building_number);
        add_element(this, entry);
    }
    return 1;
}

int OrderedBuildingArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Element &entry = elements[i];
        stream->write_object(entry.builder);
        if (!((Position *)&entry.tile)->write(stream))
            stream->status = STATUS_MISUSE;
        write_value(stream, entry.building_number);
    }
    return 1;
}

int OrderedProductArray::read(Stream *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        OrderedProduct entry;
        read_held(stream, entry.maker);
        read_value(stream, entry.role);
        read_value(stream, entry.record_id);
        read_value(stream, entry.field_c);
        read_held(stream, entry.field_10);
        read_value(stream, entry.building_number);
        add_element(this, entry);
    }
    return 1;
}

int OrderedProductArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Element &entry = elements[i];
        stream->write_object(entry.maker);
        write_value(stream, entry.role);
        write_value(stream, entry.record_id);
        write_value(stream, entry.field_c);
        stream->write_object(entry.field_10);
        write_value(stream, entry.building_number);
    }
    return 1;
}

int BuildingPlanArray::read(Stream *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        BuildingPlan entry;
        read_value(stream, entry.plan_kind);
        read_value(stream, entry.building_kind);
        read_value(stream, entry.building_number);
        read_held(stream, entry.field_c);
        read_value(stream, entry.near_x);
        read_value(stream, entry.near_y);
        read_value(stream, entry.wanted_parts);
        read_value(stream, entry.field_1c);
        add_element(this, entry);
    }
    return 1;
}

int BuildingPlanArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Element &entry = elements[i];
        write_value(stream, entry.plan_kind);
        write_value(stream, entry.building_kind);
        write_value(stream, entry.building_number);
        stream->write_object(entry.field_c);
        write_value(stream, entry.near_x);
        write_value(stream, entry.near_y);
        write_value(stream, entry.wanted_parts);
        write_value(stream, entry.field_1c);
    }
    return 1;
}

int WantedUnitArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Element &entry = elements[i];
        write_value(stream, entry.role);
        write_value(stream, entry.building_number);
    }
    return 1;
}

int ObjectPairArray::read(Stream *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        ObjectPair entry;
        read_held(stream, entry.commanded);
        read_held(stream, entry.command);
        add_element(this, entry);
    }
    return 1;
}

int ObjectPairArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        const Element &entry = elements[i];
        stream->write_object(entry.commanded);
        stream->write_object(entry.command);
    }
    return 1;
}
