// The arrays of a player and of its part in a level (src/part.h): how
// they're resized, let go of and saved, and their elements copied.
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "research.h"
#include "player.h"
#include "command.h"
#include "transport.h"
#include "arraysizes.h"

#pragma inline_depth(255)

// Their bases' vtables, which the destructors store
class __declspec(novtable) PendingOrderArrayBase {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual PendingOrderArrayBase *deleting_destructor(unsigned flags);  // the deleting destructor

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
    return delete_array(this, &MessageTimesBase::vftable, elements, flags);
}

void MessageTimeArray::destruct()
{
    destruct_array(this, &MessageTimesBase::vftable, elements);
}

void OrderArray::destruct()
{
    destruct_array(this, &OrderArrayBase::vftable, (CountedObject **)0);
}

CellArray *CellArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &CellArrayBase::vftable, (CountedObject **)0, flags);
}

UnitListArray *UnitListArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &UnitListArrayBase::vftable, (CountedObject **)0, flags);
}

VehicleArray *VehicleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &VehicleArrayBase::vftable, (CountedObject **)0, flags);
}

MoneyTransferArray *MoneyTransferArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &MoneyTransferArrayBase::vftable, elements, flags);
}

void MoneyTransferArray::destruct()
{
    destruct_array(this, &MoneyTransferArrayBase::vftable, elements);
}

OrderedVehicleArray *OrderedVehicleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &OrderedVehicleArrayBase::vftable, elements, flags);
}

void OrderedVehicleArray::destruct()
{
    destruct_array(this, &OrderedVehicleArrayBase::vftable, elements);
}

ResearchQueue *ResearchQueue::deleting_destructor(unsigned flags)
{
    return delete_array(this, &ResearchQueueBase::vftable, elements, flags);
}

void ResearchQueue::destruct()
{
    destruct_array(this, &ResearchQueueBase::vftable, elements);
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
    other_wall_y = 0;
    other_wall_x = 0;
    joined_wall_y = 0;
    joined_wall_x = 0;
    travel_ticks = 0;
    vehicle_count = 0;
    return this;
}

// One written to a stream, and read
extern "C" Stream *__stdcall write_ordered_vehicle(Stream *stream,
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
    write_value(stream, order->joined_wall_x);
    write_value(stream, order->joined_wall_y);
    write_value(stream, order->other_wall_x);
    write_value(stream, order->other_wall_y);
    write_value(stream, order->travel_ticks);
    write_value(stream, order->vehicle_count);
    return stream;
}

extern "C" Stream *__stdcall read_ordered_vehicle(Stream *stream, OrderedVehicle *order)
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
    read_value(stream, order->joined_wall_x);
    read_value(stream, order->joined_wall_y);
    read_value(stream, order->other_wall_x);
    read_value(stream, order->other_wall_y);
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
    to.buildings_made = from.buildings_made;
    to.building_counts[0] = from.building_counts[0];
    to.building_counts[1] = from.building_counts[1];
    to.building_counts[2] = from.building_counts[2];
    to.shields_bought = from.shields_bought;
    to.research_done = from.research_done;
    to.vehicles_made = from.vehicles_made;
    to.vehicles_captured = from.vehicles_captured;
    to.vehicles_received = from.vehicles_received;
    to.vehicles_lost = from.vehicles_lost;
    to.vehicles_lost_to_capture = from.vehicles_lost_to_capture;
    to.vehicles_given_away = from.vehicles_given_away;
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
    to.player_control = from.player_control;
    to.player_is_shown = from.player_is_shown;
    to.player_bit = from.player_bit;
    to.player_number = from.player_number;
    to.race = from.race;
    to.player_colour = from.player_colour;
    to.money = from.money;
    to.picture = from.picture;
}

PartStatistics *PartStatistics::assign(const PartStatistics *from)
{
    ::assign(*this, *from);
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

int PartStatisticsArray::read(Stream *stream)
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
        read_part_statistics(stream, &record);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index].assign(&record);
        record.player_name.release();
        record.player_name.buffer = 0;
    }
    return 1;
}

int PartStatisticsArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_part_statistics(stream, elements + i);
    return 1;
}

int MessageTimeArray::read(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        MessageTime message;
        read_value(stream, message.message);
        read_value(stream, message.ticks_left);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = message;
    }
    return 1;
}

int MessageTimeArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const MessageTime &message = elements[i];
        write_value(stream, message.message);
        write_value(stream, message.ticks_left);
    }
    return 1;
}

int MoneyTransferArray::read(Stream *stream)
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

int MoneyTransferArray::write(Stream *stream)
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

PendingOrder *PendingOrder::assign(const PendingOrder *from)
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

PendingOrderArrayBase *PendingOrderArrayBase::deleting_destructor(unsigned flags)
{
    return delete_array(this, &PendingOrderArrayBase::vftable, elements, flags);
}

void PendingOrderArray::destruct()
{
    destruct_array(this, &PendingOrderArrayBase::vftable, elements);
}

// The orders being carried out (src/partorders.cpp), let go of when the game
// ends
extern "C" PendingOrderArray g_carried_out_orders;

void __cdecl destruct_carried_out_orders()
{
    set_vftable(&g_carried_out_orders, &PendingOrderArrayBase::vftable);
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
    return delete_array(this, &PendingOrderArrayBase::vftable, elements, flags);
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

void PlayerPart::order_record_added(const ProductionRecord *record)
{
    PendingOrder order;
    has_waiting_order = 1;
    ::construct(&order);
    order.kind = 1;
    order.record = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::order_record_changed(const ProductionRecord *record)
{
    PendingOrder order;
    has_waiting_order = 1;
    ::construct(&order);
    order.kind = 2;
    order.record = *record;
    add_order(&pending_orders, &order);
    ::destruct(&order);
}

void PlayerPart::order_command(UnitCommand *command, ListSlot *objects)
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

int PendingOrderArray::read(Stream *stream)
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
        if (!(&order.record)->read(stream))
            stream->status = STATUS_MISUSE;
        add_order(this, &order);
        ::destruct(&order);
    }
    return 1;
}

int PendingOrderArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        PendingOrder *order = &elements[i];
        write_value(stream, order->kind);
        stream->write_object(order->command);
        if (!order->objects.write(stream))
            stream->status = STATUS_MISUSE;
        if (!order->record.write(stream))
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
