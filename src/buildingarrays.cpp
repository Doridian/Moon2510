// The arrays of a building (src/building.h): how they're read and written,
// resized and let go of
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "building.h"
#include "research.h"

#pragma inline_depth(255)

// Their bases, by their vtables, which the destructors store
class ObjectWithOrdersArrayBase { public: static const Vftable vftable; };
class HeldPairArrayBase { public: static const Vftable vftable; };
class BuildingArrayBase { public: static const Vftable vftable; };
class UnitArrayBase { public: static const Vftable vftable; };
class SortedNumberArrayBase { public: static const Vftable vftable; };

// --- the elements -------------------------------------------------------------

__forceinline void ObjectWithOrders::construct()
{
    object = 0;
    weapons_supplied.elements = 0;
    weapons_supplied.grow_by = 0;
    weapons_supplied.room = 0;
    weapons_supplied.count = 0;
    weapons_supplied.is_before = is_less;
    set_vftable(&weapons_supplied, &SortedNumberArray::vftable);
    goes_first = 0;
    urgency = 0;
    since_tick = 0;
}

__forceinline void ObjectWithOrders::destroy()
{
    destruct_array(&weapons_supplied, &NumberArrayBase::vftable, weapons_supplied.elements);
    ::let_go(object);
}

__forceinline void ObjectWithOrders::let_go()
{
    set_vftable(&weapons_supplied, &NumberArrayBase::vftable);
    if (weapons_supplied.elements) {
        destruct_words_called(weapons_supplied.elements, weapons_supplied.count);
        deallocate(weapons_supplied.elements);
        weapons_supplied.elements = 0;
    }
    ((NumberArrayBase *)&weapons_supplied)->destruct_root();
    ::let_go(object);
}

// The elements as those the out of line functions let go of
struct LetGo_00439e30 {
    ObjectWithOrders element;
};

static __forceinline void destruct_elements(LetGo_00439e30 *elements, int count)
{
    for (; count; count--, elements++)
        elements->element.let_go();
}

static __forceinline void construct_elements(ObjectWithOrders *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static __forceinline void destruct_elements(ObjectWithOrders *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(HeldPair *elements, int count)
{
    for (; count; count--, elements++) {
        ::let_go(elements->supply_vehicle);
        ::let_go(elements->unit);
    }
}

ObjectWithOrders *ObjectWithOrders::deleting_destructor(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

void ObjectWithOrders::destruct()
{
    destroy();
}

void NumberArrayBase::destruct_root()
{
    set_vftable(this, &ArrayRoot::vftable);
}

ObjectWithOrders *ObjectWithOrders::construct_copy(const ObjectWithOrders *from)
{
    object = 0;
    weapons_supplied.elements = 0;
    weapons_supplied.grow_by = 0;
    weapons_supplied.room = 0;
    weapons_supplied.count = 0;
    weapons_supplied.is_before = is_less;
    set_vftable(&weapons_supplied, &SortedNumberArray::vftable);
    hold(object, from->object);
    goes_first = from->goes_first;
    urgency = from->urgency;
    since_tick = from->since_tick;
    weapons_supplied.set_size(from->weapons_supplied.count);
    SortedNumberArray::copy_elements(weapons_supplied.elements, from->weapons_supplied.elements,
                                     from->weapons_supplied.count);
    return this;
}

// --- the destructors ------------------------------------------------------------

void SortedNumberArray::destruct()
{
    destruct_array(this, &NumberArrayBase::vftable, elements);
}

// An array of points' (its last user the grid's: SupplyVehicle::own_deleting_destructor)
void Type_0043b2e0::destruct()
{
    destruct_array(this, &AmmunitionLoadArrayBase::vftable, elements);
}

void ObjectWithOrdersArray::destruct()
{
    destruct_array(this, &ObjectWithOrdersArrayBase::vftable, elements);
}

void HeldPairArray::destruct()
{
    destruct_array(this, &HeldPairArrayBase::vftable, elements);
}

void ObjectArray::destruct()
{
    destruct_array(this, &HeldObjectArrayBase::vftable, (CountedObject **)0);
}

ObjectWithOrdersArray *ObjectWithOrdersArray::base_deleting_destructor(unsigned flags)
{
    return delete_array(this, &ObjectWithOrdersArrayBase::vftable, (LetGo_00439e30 *)0, flags);
}

ObjectWithOrdersArray *ObjectWithOrdersArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &ObjectWithOrdersArrayBase::vftable);
    if (elements) {
        ObjectWithOrders *element = elements;
        for (int count = this->count; count; count--, element++) {
            element->weapons_supplied.destruct();
            ::let_go(element->object);
        }
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

HeldPairArray *HeldPairArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &HeldPairArrayBase::vftable, elements, flags);
}

PositionArray *PositionArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &PositionArrayBase::vftable, elements, flags);
}

BuildingArray *BuildingArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &BuildingArrayBase::vftable, (CountedObject **)0, flags);
}

UnitArray *UnitArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &UnitArrayBase::vftable, (CountedObject **)0, flags);
}

// --- sizes ------------------------------------------------------------------------

SortedNumberArray *SortedNumberArray::construct(int (__stdcall *order)(const int *element, int value))
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &SortedNumberArrayBase::vftable);
    is_before = order;
    return this;
}

void ObjectWithOrdersArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// One added: after those that go first, being flagged (+4) while it isn't, or
// asked for sooner (since_tick) with 300 ticks less for each step of urgency
// (+8) that it has more. MFC's InsertAt.
void ObjectWithOrdersArray::insert_by_urgency(const ObjectWithOrders *element)
{
    int count = this->count;
    int index;
    for (index = 0; index < count; index++) {
        if (element->goes_first && !elements[index].goes_first)
            break;
        int more = element->urgency - elements[index].urgency;
        if (more > 0
            && (unsigned)element->since_tick <= (unsigned)(elements[index].since_tick + more * 300))
            break;
    }
    if (index < count) {
        set_size(count + 1, -1, 1);
        ObjectWithOrders *gone = &elements[count];
        for (int n = 1; n; n--, gone++) {
            gone->weapons_supplied.destruct();
            ::let_go(gone->object);
        }
        move_bytes(&elements[index + 1], &elements[index], (count - index) * sizeof *elements);
        construct_elements(&elements[index], 1);
    } else {
        array_set_size(this, index + 1, -1, 1);
    }
    ObjectWithOrders *to = &elements[index];
    hold(to->object, element->object);
    to->goes_first = element->goes_first;
    to->urgency = element->urgency;
    to->since_tick = element->since_tick;
    to->weapons_supplied.copy(element->weapons_supplied);
}

// --- saved games ------------------------------------------------------------------

int ObjectWithOrdersArray::read(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        ObjectWithOrders *gone = elements;
        for (int count = this->count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    count = room = 0;
    for (int i = 0; i < size; i++) {
        Room<ObjectWithOrders> element;
        element->object = 0;
        element->weapons_supplied.construct(is_less);
        set_vftable(&element->weapons_supplied, &SortedNumberArray::vftable);
        element->goes_first = 0;
        element->urgency = 0;
        element->since_tick = 0;
        clear(element->object, 0);
        stream->read_object(&element->object);
        read_value(stream, element->goes_first);
        read_value(stream, element->urgency);
        read_value(stream, element->since_tick);
        if (!element->weapons_supplied.read(stream))
            stream->status = 2;
        int index = count;
        set_size(index + 1, -1, 1);
        ObjectWithOrders *to = &elements[index];
        hold(to->object, element->object);
        to->goes_first = element->goes_first;
        to->urgency = element->urgency;
        to->since_tick = element->since_tick;
        to->weapons_supplied.copy(element->weapons_supplied);
        element->destroy();
    }
    return 1;
}

int ObjectWithOrdersArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        ObjectWithOrders *element = &elements[i];
        stream->write_object(element->object);
        write_value(stream, element->goes_first);
        write_value(stream, element->urgency);
        write_value(stream, element->since_tick);
        if (!element->weapons_supplied.write(stream))
            stream->status = 2;
    }
    return 1;
}

int PositionArray::read(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    count = room = 0;
    for (int i = 0; i < size; i++) {
        Position position(0, 0, 0);
        if (!position.read(stream))
            stream->status = 2;
        int index = count;
        set_size_called(index + 1, -1, 1);
        elements[index].copy(position);
    }
    return 1;
}

int PositionArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = 2;
    return 1;
}

int ListSlot::read(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        ObjectArray *array = (ObjectArray *)allocate_cleared(sizeof(ObjectArray));
        if (array) {
            array->elements = 0;
            array->grow_by = 0;
            array->room = 0;
            array->count = 0;
            set_vftable(array, &ObjectArray::vftable);
        } else {
            array = 0;
        }
        this->array = array;
        array->read(stream);
    }
    return 1;
}
