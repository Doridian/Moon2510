// A unit with a script (Class_0073619c, src/unit.h): the action it's asked
// to do next, which its slot 365 takes up. The script natives on the
// units' slots 77 to 156 reach these through the vehicles' slots: Wait
// (slot 77) asks for action 1, MoveToPoint (slot 97) for action 2 with a
// point, StopMoving (slot 106) for action 10.
#include <windows.h>
#include "unit.h"

// An action with nothing more: the object and the words before it stay
void Class_0073619c::FUN_00535e10(WORD action)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_00537590(DAT_00736198);
    FUN_00535db0();
}

// An action with one word (+0xe)
void Class_0073619c::FUN_00535e40(WORD action, WORD e)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_00537590(DAT_00736198);
    field_100.field_e = e;
    FUN_00535db0();
}

// An action with a point
void Class_0073619c::FUN_00535ef0(WORD action, WORD x, WORD y, WORD z)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_00537590(DAT_00736198);
    field_100.field_2 = x;
    field_100.field_4 = y;
    field_100.field_6 = z;
    FUN_00535db0();
}

// An action with a point and one word
void Class_0073619c::FUN_00535f40(WORD action, WORD x, WORD y, WORD z, WORD e)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_00537590(DAT_00736198);
    field_100.field_2 = x;
    field_100.field_4 = y;
    field_100.field_6 = z;
    field_100.field_e = e;
    FUN_00535db0();
}

void Class_0073619c::FUN_00535db0()
{
    if (field_f8 == 0)
        FUN_00535c60();
}

int Class_0073619c::FUN_00535be0()
{
    return field_100.field_0 != 0;
}

void Class_0073619c::FUN_00535bf0(int state)
{
    field_f8 = state;
}

int Class_0073619c::FUN_00535c50()
{
    return field_f8;
}

int Class_0073619c::FUN_00535c90()
{
    return field_100.field_0;
}

// Slot 77: wait so many ticks, as action 1
void Class_0073619c::FUN_00536690(int ticks)
{
    FUN_00535e40(1, ticks);
}

// Slot 78: whether it's waiting
int Class_0073619c::FUN_005366d0()
{
    return FUN_00535c50() == 1;
}

// Slot 80: whether no action is asked for
int Class_0073619c::FUN_00536740()
{
    return field_100.field_0 == 0;
}
