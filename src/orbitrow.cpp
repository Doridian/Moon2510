// What a player does with a part's command to order from orbit: one vehicle
// (0x160), or one for each of a row of tiles (0x161). The orders themselves
// are src/orbit.cpp.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "lists.h"
#include "arrays.h"
#include "commandnumbers.h"

// How far a line between two places has come: the walk's own (0x411ea0)
extern "C" void __stdcall FUN_0043fbe0(int kind, PositionArray *points, Type_0042cb30 from,
                                       Type_0042cb30 to, Position *at, const RECT *edges,
                                       int a);
// The next of the points the kind can be at, first in the array; 0 with none
extern "C" int __stdcall FUN_0043fae0(int kind, PositionArray *points, const Position *last,
                                      const Position *at, const RECT *edges, int a, int b);

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// The two arrays it keeps between its calls
extern "C" PositionArray DAT_00767b58;      // the row's tiles
extern "C" CommandArray DAT_00767b40;       // and a command for each
extern "C" BYTE DAT_00767b6c;               // bits 0 and 1 once they're made

void __cdecl FUN_00471fb0();                // their destructors (src/arraybases.cpp)
void __cdecl FUN_00472030();

static __forceinline void construct_elements(OrderedVehicle *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_0046b430();
}

static __forceinline void destruct_elements(OrderedVehicle *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &Class_00730a18::vftable);
    let_go(order->field_c);
    let_go(order->command);
}

static __forceinline void remove_points()
{
    if (DAT_00767b58.count > 0)
        DAT_00767b58.count = 0;
}

void Player::FUN_00471870(UnitCommand *command, PlayerPart *part)
{
    switch (command->type) {
    case COMMAND_BUILD_FROM_ORBIT: {
        OrderedVehicle order;
        const OrderedVehicle *made = order.construct(command, part, 0, -1, -1, -1, -1, 0);
        int index = ordered_vehicles.count;
        array_set_size(&ordered_vehicles, index + 1);
        ordered_vehicles.elements[index].FUN_00474cd0(made);
        ::destruct(&order);
        break;
    }
    case 0x161: {
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        Position at(0, 0, 0);
        Position last(0, 0, 0);
        if (!(DAT_00767b6c & 1)) {
            DAT_00767b6c |= 1;
            construct_array(&DAT_00767b58);
            FUN_0071e4c5(FUN_00472030);
        }
        if (!(DAT_00767b6c & 2)) {
            DAT_00767b6c |= 2;
            construct_array(&DAT_00767b40);
            FUN_0071e4c5(FUN_00471fb0);
        }
        remove_points();
        int count = DAT_00767b40.count;
        if (count > 0) {
            Type_00404820 *gone = (Type_00404820 *)DAT_00767b40.elements;
            for (; count; count--, gone++)
                gone->FUN_00404820(0);
            DAT_00767b40.count = 0;
        }
        from.x = command->parameters[0];
        from.y = command->parameters[1];
        to.x = command->parameters[3];
        to.y = command->parameters[4];
        FUN_0043fbe0(2, &DAT_00767b58, by_value(from), by_value(to), &at,
                     &part->get_level()->edges, 0);
        for (;;) {
            if (!FUN_0043fae0(2, &DAT_00767b58, &last, &at, &part->get_level()->edges, 0, 0))
                break;
            last.x = DAT_00767b58.elements[0].x;
            last.y = DAT_00767b58.elements[0].y;
            UnitCommand *one = make_command(COMMAND_BUILD_FROM_ORBIT);
            one->parameters[0] = (BYTE)DAT_00767b58.elements[0].x;
            one->parameters[1] = (BYTE)DAT_00767b58.elements[0].y;
            one->parameters[2] = 0;
            one->parameters[3] = 0;
            one->field_1c = command->field_1c;
            // MFC's RemoveAt(0)
            int move = DAT_00767b58.count - 1;
            if (move)
                memcpy(&DAT_00767b58.elements[0], &DAT_00767b58.elements[1],
                       move * sizeof *DAT_00767b58.elements);
            DAT_00767b58.count--;
            int index = DAT_00767b40.count;
            DAT_00767b40.FUN_0056cee0(index + 1, -1, 1);
            hold(DAT_00767b40.elements[index], one);
            release(one);
        }
        count = DAT_00767b40.count;
        Class_00730a68 *orders = &ordered_vehicles;
        for (int i = 0; i < count; i++) {
            // the tiles before and after it, -1 at the row's ends
            int before_x, before_y;
            if (i > 0) {
                before_x = DAT_00767b40.elements[i - 1]->parameters[0];
                before_y = DAT_00767b40.elements[i - 1]->parameters[1];
            } else
                before_x = before_y = -1;
            int after_x, after_y;
            if (i < count - 1) {
                after_x = DAT_00767b40.elements[i + 1]->parameters[0];
                after_y = DAT_00767b40.elements[i + 1]->parameters[1];
            } else {
                after_x = -1;
                after_y = -1;
            }
            // Only the tiles near enough
            if (!part || !part->LS_004d1090(DAT_00767b40.elements[i]->parameters[0],
                                            DAT_00767b40.elements[i]->parameters[1], 0))
                continue;
            OrderedVehicle order;
            const OrderedVehicle *made =
                order.construct(DAT_00767b40.elements[i], part, 0, before_x, before_y,
                                after_x, after_y, 0);
            int index = orders->count;
            orders->FUN_00474350(index + 1, -1, 1);
            orders->elements[index].FUN_00474cd0(made);
            ::destruct(&order);
        }
        remove_points();
        count = DAT_00767b40.count;
        if (count > 0) {
            CommandArray::let_go(DAT_00767b40.elements, count);
            DAT_00767b40.count = 0;
        }
        break;
    }
    }
}
