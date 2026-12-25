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

// How far a line between two places has come: the walk's own (line_tiles)
extern "C" void __stdcall FUN_0043fbe0(int kind, PositionArray *points, PositionArgument from,
                                       PositionArgument to, Position *at, const RECT *edges,
                                       int a);
// The next of the points the kind can be at, first in the array; 0 with none
extern "C" int __stdcall FUN_0043fae0(int kind, PositionArray *points, const Position *last,
                                      const Position *at, const RECT *edges, int a, int b);

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

// The two arrays it keeps between its calls
extern "C" PositionArray g_row_tiles;       // the row's tiles
extern "C" CommandArray g_row_commands;     // and a command for each
extern "C" BYTE g_orbit_statics;            // bits 0 and 1 once they're made

void __cdecl FUN_00471fb0();                // their destructors (src/arraybases.cpp)
void __cdecl FUN_00472030();

static __forceinline void construct_elements(OrderedVehicle *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct_empty();
}

static __forceinline void destruct_elements(OrderedVehicle *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &OrbitOrderVtable::vftable);
    let_go(order->ordered_by);
    let_go(order->command);
}

static __forceinline void remove_points()
{
    if (g_row_tiles.count > 0)
        g_row_tiles.count = 0;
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
        if (!(g_orbit_statics & 1)) {
            g_orbit_statics |= 1;
            construct_array(&g_row_tiles);
            register_exit(FUN_00472030);
        }
        if (!(g_orbit_statics & 2)) {
            g_orbit_statics |= 2;
            construct_array(&g_row_commands);
            register_exit(FUN_00471fb0);
        }
        remove_points();
        int count = g_row_commands.count;
        if (count > 0) {
            ArrayElement *gone = (ArrayElement *)g_row_commands.elements;
            for (; count; count--, gone++)
                gone->deleting_destructor(0);
            g_row_commands.count = 0;
        }
        from.x = command->parameters[0];
        from.y = command->parameters[1];
        to.x = command->parameters[3];
        to.y = command->parameters[4];
        FUN_0043fbe0(2, &g_row_tiles, by_value(from), by_value(to), &at,
                     &part->get_level()->edges, 0);
        for (;;) {
            if (!FUN_0043fae0(2, &g_row_tiles, &last, &at, &part->get_level()->edges, 0, 0))
                break;
            last.x = g_row_tiles.elements[0].x;
            last.y = g_row_tiles.elements[0].y;
            UnitCommand *one = make_command(COMMAND_BUILD_FROM_ORBIT);
            one->parameters[0] = (BYTE)g_row_tiles.elements[0].x;
            one->parameters[1] = (BYTE)g_row_tiles.elements[0].y;
            one->parameters[2] = 0;
            one->parameters[3] = 0;
            one->field_1c = command->field_1c;
            // MFC's RemoveAt(0)
            int move = g_row_tiles.count - 1;
            if (move)
                memcpy(&g_row_tiles.elements[0], &g_row_tiles.elements[1],
                       move * sizeof *g_row_tiles.elements);
            g_row_tiles.count--;
            int index = g_row_commands.count;
            g_row_commands.set_size(index + 1, -1, 1);
            hold(g_row_commands.elements[index], one);
            release(one);
        }
        count = g_row_commands.count;
        OrderedVehicleArray *orders = &ordered_vehicles;
        for (int i = 0; i < count; i++) {
            // the tiles before and after it, -1 at the row's ends
            int before_x, before_y;
            if (i > 0) {
                before_x = g_row_commands.elements[i - 1]->parameters[0];
                before_y = g_row_commands.elements[i - 1]->parameters[1];
            } else
                before_x = before_y = -1;
            int after_x, after_y;
            if (i < count - 1) {
                after_x = g_row_commands.elements[i + 1]->parameters[0];
                after_y = g_row_commands.elements[i + 1]->parameters[1];
            } else {
                after_x = -1;
                after_y = -1;
            }
            // Only the tiles near enough
            if (!part || !part->is_near_starting_place(g_row_commands.elements[i]->parameters[0],
                                                       g_row_commands.elements[i]->parameters[1], 0))
                continue;
            OrderedVehicle order;
            const OrderedVehicle *made =
                order.construct(g_row_commands.elements[i], part, 0, before_x, before_y,
                                after_x, after_y, 0);
            int index = orders->count;
            orders->set_size(index + 1, -1, 1);
            orders->elements[index].FUN_00474cd0(made);
            ::destruct(&order);
        }
        remove_points();
        count = g_row_commands.count;
        if (count > 0) {
            CommandArray::let_go(g_row_commands.elements, count);
            g_row_commands.count = 0;
        }
        break;
    }
    }
}
