// The arrays of a player and of its part in a level (src/part.h): how
// they're resized, let go of and saved, and their elements copied.
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "research.h"
#include "player.h"
#include "command.h"
#include "transport.h"

#pragma inline_depth(255)

// Their bases' vtables, which the destructors store
class __declspec(novtable) Class_00733be4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733be4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    PendingOrder *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// --- the elements -------------------------------------------------------------

static __forceinline void destruct_elements(OrderedVehicle *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(PartStatistics *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_11c.release();
        elements->field_11c.buffer = 0;
    }
}

static __forceinline void construct_elements(PartStatistics *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

// --- the destructors ------------------------------------------------------------

Class_00733bc4 *Class_00733bc4::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733bd4::vftable, elements, flags);
}

void Class_00733bc4::destruct()
{
    destruct_array(this, &Class_00733bd4::vftable, elements);
}

void OrderArray::destruct()
{
    destruct_array(this, &Class_0072b374::vftable, (CountedObject **)0);
}

CellArray *CellArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733c80::vftable, (CountedObject **)0, flags);
}

UnitListArray *UnitListArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733c90::vftable, (CountedObject **)0, flags);
}

VehicleArray *VehicleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733ca0::vftable, (CountedObject **)0, flags);
}

Class_00730a58 *Class_00730a58::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730a78::vftable, elements, flags);
}

void Class_00730a58::destruct()
{
    destruct_array(this, &Class_00730a78::vftable, elements);
}

Class_00730a68 *Class_00730a68::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730a88::vftable, elements, flags);
}

void Class_00730a68::destruct()
{
    destruct_array(this, &Class_00730a88::vftable, elements);
}

ResearchQueue *ResearchQueue::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730a98::vftable, elements, flags);
}

void ResearchQueue::destruct()
{
    destruct_array(this, &Class_00730a98::vftable, elements);
}

// --- the vehicles' orders ---------------------------------------------------------

OrderedVehicle *OrderedVehicle::deleting_destructor(unsigned flags)
{
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    let_go(field_c);
    let_go(command);
    if (flags & 1)
        deallocate(this);
    return this;
}

static CountedObject *const DAT_00730a14 = 0;      // no object

OrderedVehicle *OrderedVehicle::FUN_0046b430()
{
    command = 0;
    field_c = 0;
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    clear(command, DAT_00730a14);
    field_8 = 0;
    clear(field_c, DAT_00730a14);
    field_10 = 0;
    field_14 = 0;
    field_18 = 0;
    field_1c = 0;
    field_20 = 0;
    field_30 = 0;
    field_2c = 0;
    field_28 = 0;
    field_24 = 0;
    field_34 = 0;
    field_38 = 0;
    return this;
}

// One written to a stream, and read
extern "C" Stream *__stdcall FUN_0046b730(Stream *stream,
                                          const OrderedVehicle *order)
{
    stream->write_object(order->command);
    stream->write_object((CountedObject *)order->field_8);
    stream->write_object(order->field_c);
    write_value(stream, order->field_10);
    write_value(stream, order->field_14);
    write_value(stream, order->field_18);
    write_value(stream, order->field_1c);
    write_value(stream, order->field_20);
    write_value(stream, order->field_24);
    write_value(stream, order->field_28);
    write_value(stream, order->field_2c);
    write_value(stream, order->field_30);
    write_value(stream, order->field_34);
    write_value(stream, order->field_38);
    return stream;
}

extern "C" Stream *__stdcall FUN_0046b830(Stream *stream, OrderedVehicle *order)
{
    clear(order->command, 0);
    stream->read_object((CountedObject **)&order->command);
    stream->read_object((CountedObject **)&order->field_8);
    clear(order->field_c, 0);
    stream->read_object(&order->field_c);
    read_value(stream, order->field_10);
    read_value(stream, order->field_14);
    read_value(stream, order->field_18);
    read_value(stream, order->field_1c);
    read_value(stream, order->field_20);
    read_value(stream, order->field_24);
    read_value(stream, order->field_28);
    read_value(stream, order->field_2c);
    read_value(stream, order->field_30);
    if (save_is_at_least(10, 1)) {
        read_value(stream, order->field_34);
        read_value(stream, order->field_38);
    } else {
        order->field_34 = 0;
        order->field_38 = 0;
    }
    return stream;
}

// --- a part's record ----------------------------------------------------------------

__forceinline void assign(PartStatistics &to, const PartStatistics &from)
{
    int i;
    for (i = 0; i < 15; i++)
        to.money_by_reason[i] = from.money_by_reason[i];
    to.field_3c = from.field_3c;
    to.field_40[0] = from.field_40[0];
    to.field_40[1] = from.field_40[1];
    to.field_40[2] = from.field_40[2];
    to.field_4c = from.field_4c;
    to.field_50 = from.field_50;
    to.field_54 = from.field_54;
    to.field_58 = from.field_58;
    to.field_5c = from.field_5c;
    to.field_60 = from.field_60;
    to.field_64 = from.field_64;
    to.field_68 = from.field_68;
    for (i = 0; i < 16; i++)
        to.field_6c[i] = from.field_6c[i];
    for (i = 0; i < 16; i++)
        to.field_ac[i] = from.field_ac[i];
    for (i = 0; i < 9; i++)
        to.field_ec[i] = from.field_ec[i];
    to.field_110 = from.field_110;
    to.field_114 = from.field_114;
    to.field_118 = from.field_118;
    share(to.field_11c, from.field_11c);
    to.field_120 = from.field_120;
    to.field_124 = from.field_124;
    to.field_128 = from.field_128;
    to.field_12c = from.field_12c;
    to.field_130 = from.field_130;
    to.field_134 = from.field_134;
    to.field_138 = from.field_138;
    to.field_13c = from.field_13c;
}

PartStatistics *PartStatistics::FUN_0046b270(const PartStatistics *from)
{
    assign(*this, *from);
    return this;
}

PartStatistics *PartStatistics::deleting_destructor(unsigned flags)
{
    field_11c.release();
    field_11c.buffer = 0;
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the arrays' sizes ----------------------------------------------------------------

void Class_00730970::FUN_0046abb0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00733bc4::FUN_0046ae60(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00730a58::FUN_004741c0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// --- saved games ------------------------------------------------------------------------

// The array's size and the step it grows by, ahead of its elements
template <class A>
__forceinline void write_sizes(Stream *stream, A *array)
{
    int size = array->count;
    stream->write(&size, sizeof size);
    write_value(stream, array->grow_by);
}

int Class_00730970::FUN_0046a430(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        PartStatistics *gone = elements;
        for (int count = this->count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    count = room = 0;
    for (int i = 0; i < size; i++) {
        PartStatistics record;
        record.construct();
        FUN_005267a0(stream, &record);
        int index = count;
        FUN_0046abb0(index + 1, -1, 1);
        elements[index].FUN_0046b270(&record);
        record.field_11c.release();
        record.field_11c.buffer = 0;
    }
    return 1;
}

int Class_00730970::FUN_0046a550(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        FUN_00526460(stream, elements + i);
    return 1;
}

int Class_00733bc4::FUN_004d1bb0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        Type_0046ae60 message;
        read_value(stream, message.field_0);
        read_value(stream, message.field_4);
        int index = count;
        FUN_0046ae60(index + 1, -1, 1);
        elements[index] = message;
    }
    return 1;
}

int Class_00733bc4::FUN_004d1c80(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const Type_0046ae60 &message = elements[i];
        write_value(stream, message.field_0);
        write_value(stream, message.field_4);
    }
    return 1;
}

int Class_00730a58::FUN_004739d0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        Type_00473630 money;
        read_value(stream, money.field_0);
        read_value(stream, money.field_4);
        read_value(stream, money.field_8);
        read_value(stream, money.field_c);
        int index = count;
        FUN_004741c0(index + 1, -1, 1);
        elements[index] = money;
    }
    return 1;
}

int Class_00730a58::FUN_00473ae0(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const Type_00473630 &money = elements[i];
        write_value(stream, money.field_0);
        write_value(stream, money.field_4);
        write_value(stream, money.field_8);
        write_value(stream, money.field_c);
    }
    return 1;
}

// --- the orders for a part's next tick ----------------------------------------------------

static __forceinline void construct(PendingOrder *order)
{
    order->field_4 = 0;
    construct_array(&order->field_8);
    order->field_1c.construct();
}

static __forceinline void destruct(PendingOrder *order)
{
    order->field_1c.FUN_004b9460();
    destruct_array(&order->field_8, &Class_0072b374::vftable, (CountedObject **)0);
    let_go(order->field_4);
}

static __forceinline void construct_elements(PendingOrder *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            construct(elements);
}

// Orders let go of, as the array's own code does it: the objects' array by
// its elements' deleting destructors
static __forceinline void destruct_elements(PendingOrder *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_1c.FUN_004b9460();
        destruct_array(&elements->field_8, &Class_0072b374::vftable, (Type_00404820 *)0);
        let_go(elements->field_4);
    }
}

static __forceinline void destruct_elements(Type_00404820 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00404820(0);
}

static __forceinline void copy_slot(CountedObject **to, CountedObject *const *from)
{
    CountedObject *value = *from;
    CountedObject *old = *to;
    *to = value;
    if (value)
        ++value->references;
    release(old);
}

static __forceinline void copy_elements(CountedObject **to, CountedObject *const *from,
                                        int count)
{
    for (; count; count--) {
        CountedObject *const *source = from++;
        copy_slot(to++, source);
    }
}

// The objects of one order given to another: MFC's Copy
static __forceinline void copy_objects(OrderArray *to, const OrderArray *from)
{
    to->FUN_0056cee0(from->count, -1, 1);
    copy_elements(to->elements, from->elements, from->count);
}

static __forceinline void assign(PendingOrder *to, const PendingOrder *from)
{
    to->field_0 = from->field_0;
    UnitCommand *old = to->field_4;
    to->field_4 = from->field_4;
    if (from->field_4)
        ++from->field_4->references;
    release(old);
    copy_objects(&to->field_8, &from->field_8);
    to->field_1c = from->field_1c;
}

PendingOrder *PendingOrder::FUN_004c7260(const PendingOrder *from)
{
    field_0 = from->field_0;
    hold(field_4, from->field_4);
    copy_objects(&field_8, &from->field_8);
    field_1c = from->field_1c;
    return this;
}

void PendingOrder::destruct()
{
    ::destruct(this);
}

PendingOrder *PendingOrder::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00733be4 *Class_00733be4::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733be4::vftable, elements, flags);
}

void Class_00733bb4::destruct()
{
    destruct_array(this, &Class_00733be4::vftable, elements);
}

// The orders being carried out: 0x4c86b0's (src/partorders.cpp), let go of
// when the game ends
extern "C" Class_00733bb4 DAT_0076cfc0;

void __cdecl FUN_004c8f10()
{
    set_vftable(&DAT_0076cfc0, &Class_00733be4::vftable);
    if (DAT_0076cfc0.elements) {
        PendingOrder *gone = DAT_0076cfc0.elements;
        int count = DAT_0076cfc0.count;
        if (count)
            for (; count; count--, gone++) {
                gone->field_1c.FUN_004b9460();
                destruct_array(&gone->field_8, &Class_0072b374::vftable, (Type_00404820 *)0);
                let_go(gone->field_4);
            }
        deallocate(DAT_0076cfc0.elements);
        DAT_0076cfc0.elements = 0;
    }
    set_vftable(&DAT_0076cfc0, &ArrayRoot::vftable);
}

Class_00733bb4 *Class_00733bb4::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733be4::vftable, elements, flags);
}

void Class_00733bb4::FUN_004d22b0(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        if (elements) {
            PendingOrder *gone = elements;
            for (int count = this->count; count; count--, gone++) {
                gone->field_1c.FUN_004b9460();
                gone->field_8.destruct();
                let_go(gone->field_4);
            }
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
        return;
    }
    array_set_size(this, size, -1, 0);
}

// The order added to a part's: MFC's Add
static __forceinline void add_order(Class_00733bb4 *orders, const PendingOrder *order)
{
    int index = orders->count;
    orders->FUN_004d22b0(index + 1, -1, 1);
    assign(&orders->elements[index], order);
}

void PlayerPart::FUN_004c99a0(const ProductionRecord *record)
{
    PendingOrder order;
    field_108 = 1;
    ::construct(&order);
    order.field_0 = 1;
    order.field_1c = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::FUN_004c9d00(const ProductionRecord *record)
{
    PendingOrder order;
    field_108 = 1;
    ::construct(&order);
    order.field_0 = 2;
    order.field_1c = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::FUN_004c9fb0(UnitCommand *command, ListSlot *objects)
{
    PendingOrder order;
    field_108 = 1;
    ::construct(&order);
    order.field_0 = 0;
    hold(order.field_4, command);
    int i = -1;
    while (List<Inline>::next_live(objects->array, i))
        add(&order.field_8, objects->array->elements[i]);
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

int Class_00733bb4::FUN_004d1d20(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        PendingOrder *gone = elements;
        for (int count = this->count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    count = room = 0;
    for (int i = 0; i < size; i++) {
        PendingOrder order;
        construct(&order);
        read_value(stream, order.field_0);
        clear(order.field_4, 0);
        stream->read_object((CountedObject **)&order.field_4);
        if (!(&order.field_8)->FUN_004045d0(stream))
            stream->status = STATUS_MISUSE;
        if (!(&order.field_1c)->FUN_004b9490(stream))
            stream->status = STATUS_MISUSE;
        add_order(this, &order);
        ::destruct(&order);
    }
    return 1;
}

int Class_00733bb4::FUN_004d2070(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        PendingOrder *order = &elements[i];
        write_value(stream, order->field_0);
        stream->write_object(order->field_4);
        if (!order->field_8.FUN_00404720(stream))
            stream->status = STATUS_MISUSE;
        if (!order->field_1c.FUN_004b9550(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// Numbers' SetSize, which the game calls wherever it isn't inline
void NumberArray::FUN_006c5cd0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

OrderArray *OrderArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072b374::vftable, (CountedObject **)0, flags);
}

Type_00404820 *Type_00404820::FUN_00404820(unsigned flags)
{
    if (field_0)
        field_0->give_up();
    if (flags & 1)
        deallocate(this);
    return this;
}

int NumberArray::FUN_00409530(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

// --- constructors where they weren't inlined --------------------------------------------

OrderArray *OrderArray::FUN_00486b20()
{
    construct_array(this);
    return this;
}

Class_00730aa8 *Class_00730aa8::construct()
{
    construct_array(this);
    return this;
}
