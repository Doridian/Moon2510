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
    virtual int read(int a);
    virtual int write(int a);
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
        elements->player_name.release();
        elements->player_name.buffer = 0;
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

MessageTimeArray *MessageTimeArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733bd4::vftable, elements, flags);
}

void MessageTimeArray::destruct()
{
    destruct_array(this, &Class_00733bd4::vftable, elements);
}

void OrderArray::destruct()
{
    destruct_array(this, &OrderArrayBase::vftable, (CountedObject **)0);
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
    return delete_array(this, &VehicleArrayBase::vftable, (CountedObject **)0, flags);
}

MoneyTransferArray *MoneyTransferArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730a78::vftable, elements, flags);
}

void MoneyTransferArray::destruct()
{
    destruct_array(this, &Class_00730a78::vftable, elements);
}

OrderedVehicleArray *OrderedVehicleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730a88::vftable, elements, flags);
}

void OrderedVehicleArray::destruct()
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
    *(const Vftable *volatile *)this = &OrbitOrderVtable::vftable;
    let_go(ordered_by);
    let_go(command);
    if (flags & 1)
        deallocate(this);
    return this;
}

static CountedObject *const g_null_object_player = 0;  // no object

OrderedVehicle *OrderedVehicle::construct_empty()
{
    command = 0;
    ordered_by = 0;
    *(const Vftable *volatile *)this = &OrbitOrderVtable::vftable;
    clear(command, g_null_object_player);
    paying_part = 0;
    clear(ordered_by, g_null_object_player);
    room_taken = 0;
    cost = 0;
    is_paid = 0;
    payment_reason = 0;
    wait_ticks = 0;
    field_30 = 0;
    field_2c = 0;
    field_28 = 0;
    field_24 = 0;
    travel_ticks = 0;
    vehicle_count = 0;
    return this;
}

// One written to a stream, and read
extern "C" Stream *__stdcall FUN_0046b730(Stream *stream,
                                          const OrderedVehicle *order)
{
    stream->write_object(order->command);
    stream->write_object((CountedObject *)order->paying_part);
    stream->write_object(order->ordered_by);
    write_value(stream, order->room_taken);
    write_value(stream, order->cost);
    write_value(stream, order->is_paid);
    write_value(stream, order->payment_reason);
    write_value(stream, order->wait_ticks);
    write_value(stream, order->field_24);
    write_value(stream, order->field_28);
    write_value(stream, order->field_2c);
    write_value(stream, order->field_30);
    write_value(stream, order->travel_ticks);
    write_value(stream, order->vehicle_count);
    return stream;
}

extern "C" Stream *__stdcall FUN_0046b830(Stream *stream, OrderedVehicle *order)
{
    clear(order->command, 0);
    stream->read_object((CountedObject **)&order->command);
    stream->read_object((CountedObject **)&order->paying_part);
    clear(order->ordered_by, 0);
    stream->read_object(&order->ordered_by);
    read_value(stream, order->room_taken);
    read_value(stream, order->cost);
    read_value(stream, order->is_paid);
    read_value(stream, order->payment_reason);
    read_value(stream, order->wait_ticks);
    read_value(stream, order->field_24);
    read_value(stream, order->field_28);
    read_value(stream, order->field_2c);
    read_value(stream, order->field_30);
    if (save_is_at_least(10, 1)) {
        read_value(stream, order->travel_ticks);
        read_value(stream, order->vehicle_count);
    } else {
        order->travel_ticks = 0;
        order->vehicle_count = 0;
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
    to.shields_bought = from.shields_bought;
    to.research_done = from.research_done;
    to.vehicles_made = from.vehicles_made;
    to.vehicles_made_kind_2 = from.vehicles_made_kind_2;
    to.vehicles_made_kind_3 = from.vehicles_made_kind_3;
    to.vehicles_lost = from.vehicles_lost;
    to.vehicles_lost_kind_1 = from.vehicles_lost_kind_1;
    to.vehicles_lost_kind_2 = from.vehicles_lost_kind_2;
    for (i = 0; i < 16; i++)
        to.buildings_destroyed_by_player[i] = from.buildings_destroyed_by_player[i];
    for (i = 0; i < 16; i++)
        to.vehicles_destroyed_by_player[i] = from.vehicles_destroyed_by_player[i];
    for (i = 0; i < 9; i++)
        to.vehicles_by_rank[i] = from.vehicles_by_rank[i];
    to.score = from.score;
    to.buildings_destroyed = from.buildings_destroyed;
    to.vehicles_destroyed = from.vehicles_destroyed;
    share(to.player_name, from.player_name);
    to.field_120 = from.field_120;
    to.field_124 = from.field_124;
    to.field_128 = from.field_128;
    to.player_number = from.player_number;
    to.race = from.race;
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
    player_name.release();
    player_name.buffer = 0;
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the arrays' sizes ----------------------------------------------------------------

void PartStatisticsArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void MessageTimeArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void MoneyTransferArray::set_size_called(int size, int grow, int release)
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

int PartStatisticsArray::FUN_0046a430(Stream *stream)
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
        set_size(index + 1, -1, 1);
        elements[index].FUN_0046b270(&record);
        record.player_name.release();
        record.player_name.buffer = 0;
    }
    return 1;
}

int PartStatisticsArray::FUN_0046a550(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        FUN_00526460(stream, elements + i);
    return 1;
}

int MessageTimeArray::FUN_004d1bb0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        MessageTime message;
        read_value(stream, message.field_0);
        read_value(stream, message.field_4);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = message;
    }
    return 1;
}

int MessageTimeArray::FUN_004d1c80(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const MessageTime &message = elements[i];
        write_value(stream, message.field_0);
        write_value(stream, message.field_4);
    }
    return 1;
}

int MoneyTransferArray::FUN_004739d0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        MoneyTransfer money;
        read_value(stream, money.money_left);
        read_value(stream, money.money_each_time);
        read_value(stream, money.ticks_between);
        read_value(stream, money.ticks_to_next);
        int index = count;
        set_size_called(index + 1, -1, 1);
        elements[index] = money;
    }
    return 1;
}

int MoneyTransferArray::FUN_00473ae0(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const MoneyTransfer &money = elements[i];
        write_value(stream, money.money_left);
        write_value(stream, money.money_each_time);
        write_value(stream, money.ticks_between);
        write_value(stream, money.ticks_to_next);
    }
    return 1;
}

// --- the orders for a part's next tick ----------------------------------------------------

static __forceinline void construct(PendingOrder *order)
{
    order->command = 0;
    construct_array(&order->objects);
    order->record.construct();
}

static __forceinline void destruct(PendingOrder *order)
{
    order->record.destruct_called();
    destruct_array(&order->objects, &OrderArrayBase::vftable, (CountedObject **)0);
    let_go(order->command);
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
        elements->record.destruct_called();
        destruct_array(&elements->objects, &OrderArrayBase::vftable, (ArrayElement *)0);
        let_go(elements->command);
    }
}

static __forceinline void destruct_elements(ArrayElement *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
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
    to->set_size(from->count, -1, 1);
    copy_elements(to->elements, from->elements, from->count);
}

static __forceinline void assign(PendingOrder *to, const PendingOrder *from)
{
    to->kind = from->kind;
    UnitCommand *old = to->command;
    to->command = from->command;
    if (from->command)
        ++from->command->references;
    release(old);
    copy_objects(&to->objects, &from->objects);
    to->record = from->record;
}

PendingOrder *PendingOrder::FUN_004c7260(const PendingOrder *from)
{
    kind = from->kind;
    hold(command, from->command);
    copy_objects(&objects, &from->objects);
    record = from->record;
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

void PendingOrderArray::destruct()
{
    destruct_array(this, &Class_00733be4::vftable, elements);
}

// The orders being carried out: 0x4c86b0's (src/partorders.cpp), let go of
// when the game ends
extern "C" PendingOrderArray g_carried_out_orders;

void __cdecl FUN_004c8f10()
{
    set_vftable(&g_carried_out_orders, &Class_00733be4::vftable);
    if (g_carried_out_orders.elements) {
        PendingOrder *gone = g_carried_out_orders.elements;
        int count = g_carried_out_orders.count;
        if (count)
            for (; count; count--, gone++) {
                gone->record.destruct_called();
                destruct_array(&gone->objects, &OrderArrayBase::vftable, (ArrayElement *)0);
                let_go(gone->command);
            }
        deallocate(g_carried_out_orders.elements);
        g_carried_out_orders.elements = 0;
    }
    set_vftable(&g_carried_out_orders, &ArrayRoot::vftable);
}

PendingOrderArray *PendingOrderArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00733be4::vftable, elements, flags);
}

void PendingOrderArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        if (elements) {
            PendingOrder *gone = elements;
            for (int count = this->count; count; count--, gone++) {
                gone->record.destruct_called();
                gone->objects.destruct();
                let_go(gone->command);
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
static __forceinline void add_order(PendingOrderArray *orders, const PendingOrder *order)
{
    int index = orders->count;
    orders->set_size(index + 1, -1, 1);
    assign(&orders->elements[index], order);
}

void PlayerPart::FUN_004c99a0(const ProductionRecord *record)
{
    PendingOrder order;
    has_waiting_order = 1;
    ::construct(&order);
    order.kind = 1;
    order.record = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::FUN_004c9d00(const ProductionRecord *record)
{
    PendingOrder order;
    has_waiting_order = 1;
    ::construct(&order);
    order.kind = 2;
    order.record = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::FUN_004c9fb0(UnitCommand *command, ListSlot *objects)
{
    PendingOrder order;
    has_waiting_order = 1;
    ::construct(&order);
    order.kind = 0;
    hold(order.command, command);
    int i = -1;
    while (List<Inline>::next_live(objects->array, i))
        add(&order.objects, objects->array->elements[i]);
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

int PendingOrderArray::FUN_004d1d20(Stream *stream)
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
        read_value(stream, order.kind);
        clear(order.command, 0);
        stream->read_object((CountedObject **)&order.command);
        if (!(&order.objects)->read(stream))
            stream->status = STATUS_MISUSE;
        if (!(&order.record)->FUN_004b9490(stream))
            stream->status = STATUS_MISUSE;
        add_order(this, &order);
        ::destruct(&order);
    }
    return 1;
}

int PendingOrderArray::FUN_004d2070(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        PendingOrder *order = &elements[i];
        write_value(stream, order->kind);
        stream->write_object(order->command);
        if (!order->objects.write(stream))
            stream->status = STATUS_MISUSE;
        if (!order->record.FUN_004b9550(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// Numbers' SetSize, which the game calls wherever it isn't inline
void NumberArray::set_size_called(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

OrderArray *OrderArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &OrderArrayBase::vftable, (CountedObject **)0, flags);
}

ArrayElement *ArrayElement::deleting_destructor(unsigned flags)
{
    if (object)
        object->give_up();
    if (flags & 1)
        deallocate(this);
    return this;
}

int NumberArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

// --- constructors where they weren't inlined --------------------------------------------

OrderArray *OrderArray::construct_called()
{
    construct_array(this);
    return this;
}

TransportArray *TransportArray::construct()
{
    construct_array(this);
    return this;
}
