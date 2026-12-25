// The arrays of a building (src/building.h): how they're read and written,
// resized and let go of
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "building.h"
#include "research.h"

#pragma inline_depth(255)

// Their bases, by their vtables, which the destructors store
class Class_0072cd30 { public: static const Vftable vftable; };
class Class_0072cd40 { public: static const Vftable vftable; };
class Class_0072cd90 { public: static const Vftable vftable; };
class Class_0072cda0 { public: static const Vftable vftable; };
class Class_0072cdb0 { public: static const Vftable vftable; };

// --- the elements -------------------------------------------------------------

__forceinline void ObjectWithOrders::construct()
{
    object = 0;
    field_10.elements = 0;
    field_10.grow_by = 0;
    field_10.room = 0;
    field_10.count = 0;
    field_10.is_before = is_less;
    set_vftable(&field_10, &SortedNumberArray::vftable);
    field_4 = 0;
    field_8 = 0;
    since_tick = 0;
}

__forceinline void ObjectWithOrders::destroy()
{
    destruct_array(&field_10, &NumberArrayBase::vftable, field_10.elements);
    ::let_go(object);
}

__forceinline void ObjectWithOrders::let_go()
{
    set_vftable(&field_10, &NumberArrayBase::vftable);
    if (field_10.elements) {
        FUN_005f0340(field_10.elements, field_10.count);
        deallocate(field_10.elements);
        field_10.elements = 0;
    }
    ((NumberArrayBase *)&field_10)->FUN_00431d00();
    ::let_go(object);
}

// The elements as those the out of line functions let go of
struct LetGo_00437b30 {
    ObjectWithOrders element;
};

static __forceinline void destruct_elements(LetGo_00437b30 *elements, int count)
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
        ::let_go(elements->field_4);
        ::let_go(elements->field_0);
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

void NumberArrayBase::FUN_00431d00()
{
    set_vftable(this, &ArrayRoot::vftable);
}

ObjectWithOrders *ObjectWithOrders::FUN_00437b60(const ObjectWithOrders *from)
{
    object = 0;
    field_10.elements = 0;
    field_10.grow_by = 0;
    field_10.room = 0;
    field_10.count = 0;
    field_10.is_before = is_less;
    set_vftable(&field_10, &SortedNumberArray::vftable);
    hold(object, from->object);
    field_4 = from->field_4;
    field_8 = from->field_8;
    since_tick = from->since_tick;
    field_10.set_size(from->field_10.count);
    SortedNumberArray::copy_elements(field_10.elements, from->field_10.elements,
                                     from->field_10.count);
    return this;
}

// --- the destructors ------------------------------------------------------------

void SortedNumberArray::destruct()
{
    destruct_array(this, &NumberArrayBase::vftable, elements);
}

// An array of points' (its last user the grid's: SupplyVehicle::own_deleting_destructor)
void Type_00438a80::destruct()
{
    destruct_array(this, &Class_0072cd80::vftable, elements);
}

void ObjectWithOrdersArray::destruct()
{
    destruct_array(this, &Class_0072cd30::vftable, elements);
}

void HeldPairArray::destruct()
{
    destruct_array(this, &Class_0072cd40::vftable, elements);
}

void ObjectArray::destruct()
{
    destruct_array(this, &HeldObjectArrayBase::vftable, (CountedObject **)0);
}

ObjectWithOrdersArray *ObjectWithOrdersArray::FUN_00439010(unsigned flags)
{
    return delete_array(this, &Class_0072cd30::vftable, (LetGo_00437b30 *)0, flags);
}

ObjectWithOrdersArray *ObjectWithOrdersArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0072cd30::vftable);
    if (elements) {
        ObjectWithOrders *element = elements;
        for (int count = this->count; count; count--, element++) {
            element->field_10.destruct();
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
    return delete_array(this, &Class_0072cd40::vftable, elements, flags);
}

PositionArray *PositionArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &PositionArrayBase::vftable, elements, flags);
}

BuildingArray *BuildingArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072cd90::vftable, (CountedObject **)0, flags);
}

UnitArray *UnitArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072cda0::vftable, (CountedObject **)0, flags);
}

// --- sizes ------------------------------------------------------------------------

SortedNumberArray *SortedNumberArray::construct(int (__stdcall *order)(const int *element, int value))
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &Class_0072cdb0::vftable);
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
void ObjectWithOrdersArray::FUN_00437d20(const ObjectWithOrders *element)
{
    int count = this->count;
    int index;
    for (index = 0; index < count; index++) {
        if (element->field_4 && !elements[index].field_4)
            break;
        int more = element->field_8 - elements[index].field_8;
        if (more > 0
            && (unsigned)element->since_tick <= (unsigned)(elements[index].since_tick + more * 300))
            break;
    }
    if (index < count) {
        set_size(count + 1, -1, 1);
        ObjectWithOrders *gone = &elements[count];
        for (int n = 1; n; n--, gone++) {
            gone->field_10.destruct();
            ::let_go(gone->object);
        }
        move_bytes(&elements[index + 1], &elements[index], (count - index) * sizeof *elements);
        construct_elements(&elements[index], 1);
    } else {
        array_set_size(this, index + 1, -1, 1);
    }
    ObjectWithOrders *to = &elements[index];
    hold(to->object, element->object);
    to->field_4 = element->field_4;
    to->field_8 = element->field_8;
    to->since_tick = element->since_tick;
    to->field_10.copy(element->field_10);
}

// --- saved games ------------------------------------------------------------------

int ObjectWithOrdersArray::FUN_004381d0(Stream *stream)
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
        element->field_10.construct(is_less);
        set_vftable(&element->field_10, &SortedNumberArray::vftable);
        element->field_4 = 0;
        element->field_8 = 0;
        element->since_tick = 0;
        clear(element->object, 0);
        stream->read_object(&element->object);
        read_value(stream, element->field_4);
        read_value(stream, element->field_8);
        read_value(stream, element->since_tick);
        if (!element->field_10.read(stream))
            stream->status = 2;
        int index = count;
        set_size(index + 1, -1, 1);
        ObjectWithOrders *to = &elements[index];
        hold(to->object, element->object);
        to->field_4 = element->field_4;
        to->field_8 = element->field_8;
        to->since_tick = element->since_tick;
        to->field_10.copy(element->field_10);
        element->destroy();
    }
    return 1;
}

int ObjectWithOrdersArray::FUN_00438420(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        ObjectWithOrders *element = &elements[i];
        stream->write_object(element->object);
        write_value(stream, element->field_4);
        write_value(stream, element->field_8);
        write_value(stream, element->since_tick);
        if (!element->field_10.write(stream))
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
