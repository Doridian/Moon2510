// The vehicles a player's parts order from orbit (OrderedVehicle, the
// player's +0xd4 and +0xe8; 0x472760 goes through them each tick): how
// they're made, copied and kept.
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
#include "commandnumbers.h"

#pragma inline_depth(255)

extern "C" WORD g_ground_height[256][256];  // the ground's height, by tile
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
            elements->FUN_0046b430();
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
// (longer to ground that's high: +0x34) and how much room, from the vehicle's
// entry. Without a command, for a vehicle there already: paid for, and half as
// long down
OrderedVehicle *OrderedVehicle::construct(UnitCommand *command, PlayerPart *part,
                                          CountedObject *orderer, int a, int b, int c, int d,
                                          int empty)
{
    this->command = 0;
    field_c = 0;
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    set(this->command, command);
    field_8 = part;
    set(field_c, orderer);
    field_24 = a;
    field_28 = b;
    field_2c = c;
    field_30 = d;
    if (!empty && command) {
        Transport *vehicle =
            (Transport *)make_map_object(command->field_1c, part, 1);
        const DWORD *values = vehicle->entry_values;
        if (vehicle->field_54)
            field_10 = 1;
        else
            field_10 = 3;
        field_14 = values[0x10 / 4];
        field_18 = 0;
        int kind = values[0x7c / 4];
        if (kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15) {
            if (kind == 0x1b)
                field_1c = 7;
            else
                field_1c = 5;
        } else {
            field_1c = 9;
        }
        field_20 = values[0x14 / 4];
        const ParameterValue *carrier = g_parameters.values(values[0xc8 / 4]);
        int ground = g_ground_height[command->parameters[1]][command->parameters[0]];
        if (carrier[0x7c / 4].word > 0) {
            field_20 -= 0xd00 / carrier[0x7c / 4].word;
            if (ground + 0x1000 >= 0x1f00) {
                field_34 = (ground - 0xf00) / carrier[0x7c / 4].word;
                if (field_34 < 0)
                    field_34 = 0;
            } else {
                field_34 = 0;
            }
        } else {
            field_34 = 0;
        }
        vehicle->give_up();
        field_38 = 0;
    } else if (!empty) {
        field_14 = 0;
        field_18 = 1;
        field_1c = 0;
        field_20 = 0;
        if (orderer) {
            CActive *vehicle = static_cast<CActive *>(orderer);
            if (vehicle->field_54)
                field_10 = 1;
            else
                field_10 = 3;
            const ParameterValue *carrier = g_parameters.values(vehicle->entry_values[0xc8 / 4]);
            int ground = g_ground_height[(BYTE)(vehicle->position.y >> 8)]
                                     [(BYTE)(vehicle->position.x >> 8)];
            if (carrier[0x7c / 4].word > 0 && ground + 0x1000 >= 0x1f00) {
                field_34 = (ground - 0xf00) / (carrier[0x7c / 4].word * 2);
                if (field_34 < 0)
                    field_34 = 0;
            } else {
                field_34 = 0;
            }
        } else {
            field_34 = 0;
        }
        field_38 = 0;
    } else {
        field_10 = 0;
        field_14 = 0;
        field_18 = 0;
        field_1c = 0;
        field_20 = 0;
        field_34 = 0;
        field_38 = 0;
    }
    return this;
}

static __forceinline void copy_order(OrderedVehicle *to, const OrderedVehicle *from)
{
    hold(to->command, from->command);
    to->field_8 = from->field_8;
    hold(to->field_c, from->field_c);
    to->field_10 = from->field_10;
    to->field_14 = from->field_14;
    to->field_18 = from->field_18;
    to->field_1c = from->field_1c;
    to->field_20 = from->field_20;
    to->field_24 = from->field_24;
    to->field_28 = from->field_28;
    to->field_2c = from->field_2c;
    to->field_30 = from->field_30;
    to->field_34 = from->field_34;
    to->field_38 = from->field_38;
}

// Its operator =
OrderedVehicle *OrderedVehicle::FUN_00474cd0(const OrderedVehicle *from)
{
    copy_order(this, from);
    return this;
}

void Class_00730a68::FUN_00474350(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &Class_00730a18::vftable);
    let_go(order->field_c);
    let_go(order->command);
}

// One added at the end, inline
static __forceinline void add(Class_00730a68 *orders, const OrderedVehicle *order)
{
    int index = orders->count;
    orders->FUN_00474350(index + 1, -1, 1);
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
                         CountedObject *orderer, int a, int b, int c, int d)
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
    int count = carrier->FUN_00555b30(x, y, angle, entry, orderer, a, b, c, d);
    int sent;
    if (count > 0) {
        field_114 += count;
        field_118[part_index(this, carrier->player_part())] += count;
        OrderedVehicle order;
        add(&field_ec, order.construct(command, part, orderer, a, b, c, d, 1));
        ::destruct(&order);
        sent = 1;
    } else {
        sent = 0;
    }
    g_current_level = level;
    release(carrier);
    return sent;
}

int Class_00730a68::FUN_00473bc0(Stream *stream)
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
        order.FUN_0046b430();
        FUN_0046b830(stream, &order);
        add(this, &order);
        ::destruct(&order);
    }
    return 1;
}

// Money a vehicle brought to orbit counted; the player's told of it, with the
// next of its race's five messages, after as many times as the vehicle's
// entry says (half as many the first time)
void Player::FUN_00471490(CActive *a)
{
    Class_0073933c *vehicle = static_cast<Class_0073933c *>(a);
    field_88 += vehicle->field_114;
    field_8c++;
    field_c0 = 0;
    if (field_98)
        field_98->FUN_00423f50();
    if ((!field_90 && field_8c >= (int)vehicle->entry_values[0x8c / 4] / 2)
        || field_8c - field_90 >= (int)vehicle->entry_values[0x8c / 4]) {
        field_90 = field_8c;
        int id = (g_parameters.FUN_004ba710(0x10) & 0xffff0000) + race - 1;
        const ParameterValue *messages = g_parameters.values(id);
        ByteText text;
        text.init();
        if (messages && field_94 <= 4 && messages[field_94 + 1].text) {
            text.assign(messages[field_94 + 1].text);
            field_94++;
            for (int i = 0; i < 4; i++)
                if (parts[i] && parts[i]->FUN_004c8260()) {
                    parts[i]->FUN_004c8260()->FUN_00489990(text);
                    break;
                }
        }
        text.release();
    }
}
