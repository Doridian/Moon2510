// The vehicles a player's parts order from orbit (OrderedVehicle; the
// player's ordered_vehicles and, once sent, orders_on_their_way): how they're
// made, copied and kept.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"
#include "arrays.h"
#include "game.h"
#include "params.h"
#include "stream.h"
#include "buildingkind.h"
#include "commandnumbers.h"

#pragma inline_depth(255)

extern "C" Level *g_current_level;          // the level whose part is in turn

static __forceinline void destruct_elements(OrderedVehicle *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void construct_elements(OrderedVehicle *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct_empty();
}

// A slot set to an object, held, and the one before let go of
template <class T>
static __forceinline void set(T *&slot, T *object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// The constructor for a command's order: what it costs, how long it takes
// (longer to ground that's high) and how much room, from the vehicle's
// entry. Without a command, for a vehicle there already: paid for, and half as
// long down
OrderedVehicle *OrderedVehicle::construct(UnitCommand *command, PlayerPart *part,
                                          CountedObject *orderer, int before_x, int before_y, int after_x, int after_y,
                                          int empty)
{
    this->command = 0;
    ordered_by = 0;
    *(const Vftable *volatile *)this = &OrbitOrderVtable::vftable;
    set(this->command, command);
    paying_part = part;
    set(ordered_by, orderer);
    field_24 = before_x;
    field_28 = before_y;
    field_2c = after_x;
    field_30 = after_y;
    if (!empty && command) {
        Transport *vehicle =
            (Transport *)make_map_object(command->field_1c, part, 1);
        const DWORD *values = vehicle->entry_values;
        if (vehicle->is_one_tile)
            room_taken = 1;
        else
            room_taken = 3;
        cost = values[0x10 / 4];
        is_paid = 0;
        int kind = values[0x7c / 4];
        if (kind != BUILDING_GENERATOR && kind != BUILDING_SOLAR_BATTERY && kind != BUILDING_SILO
            && kind != BUILDING_PLASMA_CANNON) {
            if (kind == BUILDING_LASER_WALL)
                payment_reason = 7;
            else
                payment_reason = 5;
        } else {
            payment_reason = 9;
        }
        wait_ticks = values[0x14 / 4];
        const ParameterValue *carrier = g_parameters.values(values[0xc8 / 4]);
        int ground = g_ground_height[command->parameters[1]][command->parameters[0]];
        if (carrier[0x7c / 4].word > 0) {
            wait_ticks -= 0xd00 / carrier[0x7c / 4].word;
            if (ground + 0x1000 >= 0x1f00) {
                travel_ticks = (ground - 0xf00) / carrier[0x7c / 4].word;
                if (travel_ticks < 0)
                    travel_ticks = 0;
            } else {
                travel_ticks = 0;
            }
        } else {
            travel_ticks = 0;
        }
        vehicle->give_up();
        vehicle_count = 0;
    } else if (!empty) {
        cost = 0;
        is_paid = 1;
        payment_reason = 0;
        wait_ticks = 0;
        if (orderer) {
            CActive *vehicle = static_cast<CActive *>(orderer);
            if (vehicle->is_one_tile)
                room_taken = 1;
            else
                room_taken = 3;
            const ParameterValue *carrier = g_parameters.values(vehicle->entry_values[0xc8 / 4]);
            int ground = g_ground_height[(BYTE)(vehicle->position.y >> 8)]
                                     [(BYTE)(vehicle->position.x >> 8)];
            if (carrier[0x7c / 4].word > 0 && ground + 0x1000 >= 0x1f00) {
                travel_ticks = (ground - 0xf00) / (carrier[0x7c / 4].word * 2);
                if (travel_ticks < 0)
                    travel_ticks = 0;
            } else {
                travel_ticks = 0;
            }
        } else {
            travel_ticks = 0;
        }
        vehicle_count = 0;
    } else {
        room_taken = 0;
        cost = 0;
        is_paid = 0;
        payment_reason = 0;
        wait_ticks = 0;
        travel_ticks = 0;
        vehicle_count = 0;
    }
    return this;
}

static __forceinline void copy_order(OrderedVehicle *to, const OrderedVehicle *from)
{
    hold(to->command, from->command);
    to->paying_part = from->paying_part;
    hold(to->ordered_by, from->ordered_by);
    to->room_taken = from->room_taken;
    to->cost = from->cost;
    to->is_paid = from->is_paid;
    to->payment_reason = from->payment_reason;
    to->wait_ticks = from->wait_ticks;
    to->field_24 = from->field_24;
    to->field_28 = from->field_28;
    to->field_2c = from->field_2c;
    to->field_30 = from->field_30;
    to->travel_ticks = from->travel_ticks;
    to->vehicle_count = from->vehicle_count;
}

// Its operator =
OrderedVehicle *OrderedVehicle::FUN_00474cd0(const OrderedVehicle *from)
{
    copy_order(this, from);
    return this;
}

void OrderedVehicleArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &OrbitOrderVtable::vftable);
    let_go(order->ordered_by);
    let_go(order->command);
}

// One added at the end, inline
static __forceinline void add(OrderedVehicleArray *orders, const OrderedVehicle *order)
{
    int index = orders->count;
    orders->set_size(index + 1, -1, 1);
    copy_order(&orders->elements[index], order);
}

// An entry ordered for a building's part, to a place
void Player::FUN_00472170(CActive *building, int entry, int x, int y, int angle)
{
    UnitCommand *command = make_command(COMMAND_BUILD_FROM_ORBIT);
    command->parameters[0] = x;
    command->parameters[1] = y;
    command->parameters[2] = 0;
    command->parameters[3] = angle;
    command->field_1c = entry;
    PlayerPart *part = building->player_part();
    OrderedVehicle order;
    add(&ordered_vehicles, order.construct(command, part, building,
                                           -1, -1, -1, -1, 0));
    ::destruct(&order);
    command->give_up();
}

static __forceinline int part_index(Player *player, PlayerPart *part)
{
    for (int i = 0; i < 4; i++)
        if (part == player->parts[i])
            return i;
    return -1;
}

// An order's vehicle, or the orderer itself without a command, sent by a
// carrier of its entry's: how many went counted, and the order kept among those on their way
int Player::FUN_00472340(UnitCommand *command, PlayerPart *part,
                         CountedObject *orderer, int before_x, int before_y, int after_x, int after_y)
{
    int x, y, angle, entry;
    const ParameterValue *values;
    if (command) {
        x = command->parameters[0];
        y = command->parameters[1];
        angle = command->parameters[3] << 6;
        entry = command->field_1c;
        values = g_parameters.values(entry);
    } else if (orderer) {
        CActive *vehicle = static_cast<CActive *>(orderer);
        values = (const ParameterValue *)vehicle->entry_values;
        x = (BYTE)(vehicle->position.x >> 8);
        y = (BYTE)(vehicle->position.y >> 8);
        angle = vehicle->heading;
        entry = -1;
    } else {
        return 0;
    }
    Level *level = g_current_level;
    g_current_level = part->get_level();
    BuildingTransport *carrier =
        (BuildingTransport *)(CActive *)make_map_object(values[0xc8 / 4].word, part, 1);
    int count = carrier->FUN_00555b30(x, y, angle, entry, orderer, before_x, before_y, after_x, after_y);
    int sent;
    if (count > 0) {
        vehicles_awaited += count;
        vehicles_awaited_by_level[part_index(this, carrier->player_part())] += count;
        OrderedVehicle order;
        add(&orders_on_their_way, order.construct(command, part, orderer, before_x, before_y, after_x, after_y, 1));
        ::destruct(&order);
        sent = 1;
    } else {
        sent = 0;
    }
    g_current_level = level;
    release(carrier);
    return sent;
}

int OrderedVehicleArray::FUN_00473bc0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    count = room = 0;
    for (int i = 0; i < size; i++) {
        OrderedVehicle order;
        order.construct_empty();
        FUN_0046b830(stream, &order);
        add(this, &order);
        ::destruct(&order);
    }
    return 1;
}

// Money a vehicle brought to orbit counted; the player's told of it, with the
// next of its race's five messages, after as many times as the vehicle's
// entry says (half as many the first time)
void Player::FUN_00471490(CActive *transport)
{
    MoneyTransport *vehicle = static_cast<MoneyTransport *>(transport);
    money_sent_to_orbit += vehicle->money;
    orbit_send_count++;
    orbit_transport_out = 0;
    if (orbit_building)
        orbit_building->send_money();
    if ((!orbit_send_count_told && orbit_send_count >= (int)vehicle->entry_values[0x8c / 4] / 2)
        || orbit_send_count - orbit_send_count_told >= (int)vehicle->entry_values[0x8c / 4]) {
        orbit_send_count_told = orbit_send_count;
        int id = (g_parameters.FUN_004ba710(0x10) & 0xffff0000) + race - 1;
        const ParameterValue *messages = g_parameters.values(id);
        ByteText text;
        text.init();
        if (messages && orbit_messages_told <= 4 && messages[orbit_messages_told + 1].text) {
            text.assign(messages[orbit_messages_told + 1].text);
            orbit_messages_told++;
            for (int i = 0; i < 4; i++)
                if (parts[i] && parts[i]->get_game_interface()) {
                    parts[i]->get_game_interface()->show_text(text);
                    break;
                }
        }
        text.release();
    }
}
