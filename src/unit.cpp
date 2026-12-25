// A unit with a script (ScriptedUnit, src/unit.h): the action it's asked
// to do next, which its slot 365 takes up. The script natives on the
// units' slots 77 to 156 reach these through the vehicles' slots: Wait
// (slot 77) asks for action 1, MoveToPoint (slot 97) for action 2 with a
// point, StopMoving (slot 106) for action 10.
#include <windows.h>
#include "unit.h"

// An action with nothing more: the object and the words before it stay
void ScriptedUnit::start_action(WORD action)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    take_up_when_idle();
}

// An action with one word (+0xe)
void ScriptedUnit::FUN_00535e40(WORD action, WORD e)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    asked_action.value = e;
    take_up_when_idle();
}

// An action with a point
void ScriptedUnit::start_action_at_point(WORD action, WORD x, WORD y, WORD z)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    asked_action.x = x;
    asked_action.y = y;
    asked_action.z = z;
    take_up_when_idle();
}

// An action with a point and one word
void ScriptedUnit::start_action_at_point_with(WORD action, WORD x, WORD y, WORD z, WORD e)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    asked_action.x = x;
    asked_action.y = y;
    asked_action.z = z;
    asked_action.value = e;
    take_up_when_idle();
}

void ScriptedUnit::take_up_when_idle()
{
    if (action_state == 0)
        take_up_action();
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
void ScriptedUnit::own_wait(int ticks)
{
    FUN_00535e40(1, ticks);
}

// Slot 78: whether it's waiting
int ScriptedUnit::own_is_waiting()
{
    return get_state() == 1;
}

// Slot 80: whether no action is asked for
int ScriptedUnit::own_has_no_asked_action()
{
    return asked_action.action == 0;
}
