// A unit with a script (ScriptedUnit, src/unit.h): the action it's asked
// to do next (UnitAction), its state, and waiting. The script natives that
// tell a unit to do something ask for an action here, and the unit takes it
// up as soon as it can (own_take_up_action).
#include <windows.h>
#include "unit.h"
#include "unitactions.h"

// An action with nothing more: the object and the words before it stay
void ScriptedUnit::start_action(WORD action)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    take_up_when_idle();
}

// An action with one word
void ScriptedUnit::start_action_with(WORD action, WORD value)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    asked_action.value = value;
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
void ScriptedUnit::start_action_at_point_with(WORD action, WORD x, WORD y, WORD z, WORD value)
{
    asked_action.action = action;
    asked_action.action_object.take_over(g_null_object_unit);
    asked_action.x = x;
    asked_action.y = y;
    asked_action.z = z;
    asked_action.value = value;
    take_up_when_idle();
}

void ScriptedUnit::take_up_when_idle()
{
    if (action_state == VEHICLE_IDLE)
        take_up_action();
}

int ScriptedUnit::has_asked_action()
{
    return asked_action.action != ACTION_NONE;
}

void ScriptedUnit::set_state(int state)
{
    action_state = state;
}

int ScriptedUnit::get_state()
{
    return action_state;
}

int ScriptedUnit::get_asked_action()
{
    return asked_action.action;
}

// Slot 77: wait so many ticks, as action 1
void ScriptedUnit::own_wait(int ticks)
{
    start_action_with(ACTION_WAIT, ticks);
}

// Slot 78: whether it's waiting
int ScriptedUnit::own_is_waiting()
{
    return get_state() == 1;
}

// Slot 80: whether no action is asked for
int ScriptedUnit::own_has_no_asked_action()
{
    return asked_action.action == ACTION_NONE;
}
