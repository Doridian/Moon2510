// A unit with a script (ScriptedUnit, src/unit.h): the action it's asked
// to do next, which its slot 365 takes up. The script natives on the
// units' slots 77 to 156 reach these through the vehicles' slots: Wait
// (slot 77) asks for action 1, MoveToPoint (slot 97) for action 2 with a
// point, StopMoving (slot 106) for action 10.
#include <windows.h>
#include "unit.h"

// An action with nothing more: the object and the words before it stay
void ScriptedUnit::FUN_00535e10(WORD action)
{
    asked_action.action = action;
    asked_action.action_object.take_over(DAT_00736198);
    FUN_00535db0();
}

// An action with one word (+0xe)
void ScriptedUnit::FUN_00535e40(WORD action, WORD e)
{
    asked_action.action = action;
    asked_action.action_object.take_over(DAT_00736198);
    asked_action.field_e = e;
    FUN_00535db0();
}

// An action with a point
void ScriptedUnit::FUN_00535ef0(WORD action, WORD x, WORD y, WORD z)
{
    asked_action.action = action;
    asked_action.action_object.take_over(DAT_00736198);
    asked_action.field_2 = x;
    asked_action.field_4 = y;
    asked_action.field_6 = z;
    FUN_00535db0();
}

// An action with a point and one word
void ScriptedUnit::FUN_00535f40(WORD action, WORD x, WORD y, WORD z, WORD e)
{
    asked_action.action = action;
    asked_action.action_object.take_over(DAT_00736198);
    asked_action.field_2 = x;
    asked_action.field_4 = y;
    asked_action.field_6 = z;
    asked_action.field_e = e;
    FUN_00535db0();
}

void ScriptedUnit::FUN_00535db0()
{
    if (action_state == 0)
        FUN_00535c60();
}

int ScriptedUnit::FUN_00535be0()
{
    return asked_action.action != 0;
}

void ScriptedUnit::set_state(int state)
{
    action_state = state;
}

int ScriptedUnit::get_state()
{
    return action_state;
}

int ScriptedUnit::FUN_00535c90()
{
    return asked_action.action;
}

// Slot 77: wait so many ticks, as action 1
void ScriptedUnit::FUN_00536690(int ticks)
{
    FUN_00535e40(1, ticks);
}

// Slot 78: whether it's waiting
int ScriptedUnit::FUN_005366d0()
{
    return get_state() == 1;
}

// Slot 80: whether no action is asked for
int ScriptedUnit::FUN_00536740()
{
    return asked_action.action == 0;
}
