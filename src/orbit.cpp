// The vehicles a player's parts order from orbit (Type_0046b560, the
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

#pragma inline_depth(255)

extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height, by tile
extern "C" Class_0073a940 *DAT_00767abc;    // the level whose part is in turn

static __forceinline void destruct_elements(Type_0046b560 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0046b4e0(0);
}

static __forceinline void construct_elements(Type_0046b560 *elements, int count)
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
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// The constructor for a command's order: what it costs, how long it takes
// (longer to ground that's high: +0x34) and how much room, from the vehicle's
// entry. Without a command, for a vehicle there already: paid for, and half as
// long down
Type_0046b560 *Type_0046b560::FUN_0046b560(Class_0072dd94 *command, Class_00733b90 *part,
                                           Class_0073d150 *orderer, int a, int b, int c, int d,
                                           int empty)
{
    field_4 = 0;
    field_c = 0;
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    set(field_4, command);
    field_8 = part;
    set(field_c, orderer);
    field_24 = a;
    field_28 = b;
    field_2c = c;
    field_30 = d;
    if (!empty && command) {
        Class_007398f0 *vehicle =
            (Class_007398f0 *)FUN_00475550(command->field_1c, part, 1);
        const DWORD *values = vehicle->field_10;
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
        const Type_00550230 *carrier = DAT_00767ac0.values(values[0xc8 / 4]);
        int ground = DAT_0099c8b8[command->field_10[1]][command->field_10[0]];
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
            Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(orderer);
            if (vehicle->field_54)
                field_10 = 1;
            else
                field_10 = 3;
            const Type_00550230 *carrier = DAT_00767ac0.values(vehicle->field_10[0xc8 / 4]);
            int ground = DAT_0099c8b8[(BYTE)(vehicle->field_24.field_2 >> 8)]
                                     [(BYTE)(vehicle->field_24.field_0 >> 8)];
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

static __forceinline void copy_order(Type_0046b560 *to, const Type_0046b560 *from)
{
    hold(to->field_4, from->field_4);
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
Type_0046b560 *Type_0046b560::FUN_00474cd0(const Type_0046b560 *from)
{
    copy_order(this, from);
    return this;
}

void Class_00730a68::FUN_00474350(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// An order made in a function let go of, inline
static __forceinline void destruct(Type_0046b560 *order)
{
    set_vftable(order, &Class_00730a18::vftable);
    let_go(order->field_c);
    let_go(order->field_4);
}

// One added at the end, inline
static __forceinline void add(Class_00730a68 *orders, const Type_0046b560 *order)
{
    int index = orders->field_8;
    orders->FUN_00474350(index + 1, -1, 1);
    copy_order(&orders->field_4[index], order);
}

// An entry ordered for a building's part, to a place
void Class_00730a1c::FUN_00472170(Class_0072b6fc *building, int entry, int x, int y, int angle)
{
    Class_0072dd94 *command = make_command(0x160);
    command->field_10[0] = x;
    command->field_10[1] = y;
    command->field_10[2] = 0;
    command->field_10[3] = angle;
    command->field_1c = entry;
    Class_00733b90 *part = building->FUN_00477690();
    Type_0046b560 order;
    add(&field_d8, order.FUN_0046b560(command, part, building,
                                      -1, -1, -1, -1, 0));
    destruct(&order);
    command->give_up();
}

static __forceinline int part_index(Class_00730a1c *player, Class_00733b90 *part)
{
    for (int i = 0; i < 4; i++)
        if (part == player->field_8[i])
            return i;
    return -1;
}

// An order's vehicle, or the orderer itself without a command, sent by a
// carrier of its entry's: how many went counted, and the order kept among those on their way
int Class_00730a1c::FUN_00472340(Class_0072dd94 *command, Class_00733b90 *part,
                                 Class_0073d150 *orderer, int a, int b, int c, int d)
{
    int x, y, angle, entry;
    const Type_00550230 *values;
    if (command) {
        x = command->field_10[0];
        y = command->field_10[1];
        angle = command->field_10[3] << 6;
        entry = command->field_1c;
        values = DAT_00767ac0.values(entry);
    } else if (orderer) {
        Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(orderer);
        values = (const Type_00550230 *)vehicle->field_10;
        x = (BYTE)(vehicle->field_24.field_0 >> 8);
        y = (BYTE)(vehicle->field_24.field_2 >> 8);
        angle = vehicle->field_2a;
        entry = -1;
    } else {
        return 0;
    }
    Class_0073a940 *level = DAT_00767abc;
    DAT_00767abc = part->FUN_004c82b0();
    Class_00738d7c *carrier =
        (Class_00738d7c *)(Class_0072b6fc *)FUN_00475550(values[0xc8 / 4].word, part, 1);
    int count = carrier->FUN_00555b30(x, y, angle, entry, orderer, a, b, c, d);
    int sent;
    if (count > 0) {
        field_114 += count;
        field_118[part_index(this, carrier->FUN_00477690())] += count;
        Type_0046b560 order;
        add(&field_ec, order.FUN_0046b560(command, part, orderer, a, b, c, d, 1));
        destruct(&order);
        sent = 1;
    } else {
        sent = 0;
    }
    DAT_00767abc = level;
    release(carrier);
    return sent;
}

int Class_00730a68::FUN_00473bc0(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < size; i++) {
        Type_0046b560 order;
        order.FUN_0046b430();
        FUN_0046b830(stream, &order);
        add(this, &order);
        destruct(&order);
    }
    return 1;
}

// Money a vehicle brought to orbit counted; the player's told of it, with the
// next of its race's five messages, after as many times as the vehicle's
// entry says (half as many the first time)
void Class_00730a1c::FUN_00471490(Class_0072b6fc *a)
{
    Class_0073933c *vehicle = static_cast<Class_0073933c *>(a);
    field_88 += vehicle->field_114;
    field_8c++;
    field_c0 = 0;
    if (field_98)
        field_98->FUN_00423f50();
    if ((!field_90 && field_8c >= (int)vehicle->field_10[0x8c / 4] / 2)
        || field_8c - field_90 >= (int)vehicle->field_10[0x8c / 4]) {
        field_90 = field_8c;
        int id = (DAT_00767ac0.FUN_004ba710(0x10) & 0xffff0000) + field_2c - 1;
        const Type_00550230 *messages = DAT_00767ac0.values(id);
        Type_006fe590 text;
        text.init();
        if (messages && field_94 <= 4 && messages[field_94 + 1].text) {
            text.assign(messages[field_94 + 1].text);
            field_94++;
            for (int i = 0; i < 4; i++)
                if (field_8[i] && field_8[i]->FUN_004c8260()) {
                    field_8[i]->FUN_004c8260()->FUN_00489990(text);
                    break;
                }
        }
        text.release();
    }
}
