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

// How far a line between two places has come: the walk's own (0x411ea0)
extern "C" void __stdcall FUN_0043fbe0(int kind, Class_0072cd10 *points, Type_0042cb30 from,
                                       Type_0042cb30 to, Type_004127b0 *at, const RECT *edges,
                                       int a);
// The next of the points the kind can be at, first in the array; 0 with none
extern "C" int __stdcall FUN_0043fae0(int kind, Class_0072cd10 *points, const Type_004127b0 *last,
                                      const Type_004127b0 *at, const RECT *edges, int a, int b);

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// The two arrays it keeps between its calls
extern "C" Class_0072cd10 DAT_00767b58;     // the row's tiles
extern "C" Class_0072bca8 DAT_00767b40;     // and a command for each
extern "C" BYTE DAT_00767b6c;               // bits 0 and 1 once they're made

void __cdecl FUN_00471fb0();                // their destructors (src/arraybases.cpp)
void __cdecl FUN_00472030();

static __forceinline void construct_elements(Type_0046b560 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_0046b430();
}

static __forceinline void destruct_elements(Type_0046b560 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0046b4e0(0);
}

// An order made in a function let go of, inline
static __forceinline void destruct(Type_0046b560 *order)
{
    set_vftable(order, &Class_00730a18::vftable);
    let_go(order->field_c);
    let_go(order->field_4);
}

static __forceinline void remove_points()
{
    if (DAT_00767b58.field_8 > 0)
        DAT_00767b58.field_8 = 0;
}

void Class_00730a1c::FUN_00471870(Class_0072dd94 *command, Class_00733b90 *part)
{
    switch (command->field_c) {
    case 0x160: {
        Type_0046b560 order;
        const Type_0046b560 *made = order.FUN_0046b560(command, part, 0, -1, -1, -1, -1, 0);
        int index = field_d8.field_8;
        array_set_size(&field_d8, index + 1);
        field_d8.field_4[index].FUN_00474cd0(made);
        destruct(&order);
        break;
    }
    case 0x161: {
        Type_004127b0 from(0, 0, 0);
        Type_004127b0 to(0, 0, 0);
        Type_004127b0 at(0, 0, 0);
        Type_004127b0 last(0, 0, 0);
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
        int count = DAT_00767b40.field_8;
        if (count > 0) {
            Type_00404820 *gone = (Type_00404820 *)DAT_00767b40.field_4;
            for (; count; count--, gone++)
                gone->FUN_00404820(0);
            DAT_00767b40.field_8 = 0;
        }
        from.field_0 = command->field_10[0];
        from.field_2 = command->field_10[1];
        to.field_0 = command->field_10[3];
        to.field_2 = command->field_10[4];
        FUN_0043fbe0(2, &DAT_00767b58, by_value(from), by_value(to), &at,
                     &part->FUN_004c82b0()->field_8, 0);
        for (;;) {
            if (!FUN_0043fae0(2, &DAT_00767b58, &last, &at, &part->FUN_004c82b0()->field_8, 0, 0))
                break;
            last.field_0 = DAT_00767b58.field_4[0].field_0;
            last.field_2 = DAT_00767b58.field_4[0].field_2;
            Class_0072dd94 *one = make_command(0x160);
            one->field_10[0] = (BYTE)DAT_00767b58.field_4[0].field_0;
            one->field_10[1] = (BYTE)DAT_00767b58.field_4[0].field_2;
            one->field_10[2] = 0;
            one->field_10[3] = 0;
            one->field_1c = command->field_1c;
            // MFC's RemoveAt(0)
            int move = DAT_00767b58.field_8 - 1;
            if (move)
                memcpy(&DAT_00767b58.field_4[0], &DAT_00767b58.field_4[1],
                       move * sizeof *DAT_00767b58.field_4);
            DAT_00767b58.field_8--;
            int index = DAT_00767b40.field_8;
            DAT_00767b40.FUN_0056cee0(index + 1, -1, 1);
            hold(DAT_00767b40.field_4[index], one);
            release(one);
        }
        count = DAT_00767b40.field_8;
        Class_00730a68 *orders = &field_d8;
        for (int i = 0; i < count; i++) {
            // the tiles before and after it, -1 at the row's ends
            int before_x, before_y;
            if (i > 0) {
                before_x = DAT_00767b40.field_4[i - 1]->field_10[0];
                before_y = DAT_00767b40.field_4[i - 1]->field_10[1];
            } else
                before_x = before_y = -1;
            int after_x, after_y;
            if (i < count - 1) {
                after_x = DAT_00767b40.field_4[i + 1]->field_10[0];
                after_y = DAT_00767b40.field_4[i + 1]->field_10[1];
            } else {
                after_x = -1;
                after_y = -1;
            }
            // Only the tiles near enough
            if (!part || !part->LS_004d1090(DAT_00767b40.field_4[i]->field_10[0],
                                            DAT_00767b40.field_4[i]->field_10[1], 0))
                continue;
            Type_0046b560 order;
            const Type_0046b560 *made =
                order.FUN_0046b560(DAT_00767b40.field_4[i], part, 0, before_x, before_y,
                                   after_x, after_y, 0);
            int index = orders->field_8;
            orders->FUN_00474350(index + 1, -1, 1);
            orders->field_4[index].FUN_00474cd0(made);
            destruct(&order);
        }
        remove_points();
        count = DAT_00767b40.field_8;
        if (count > 0) {
            Class_0072bca8::let_go(DAT_00767b40.field_4, count);
            DAT_00767b40.field_8 = 0;
        }
        break;
    }
    }
}
