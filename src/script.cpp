// Entering the scripts (docs/SCRIPTS.md, "Entering a script"): a running
// copy made, ticked, its handler slots and events called, and the image's
// links and descriptors.
#include <string.h>
#include "address.h"
#include "script.h"
#include "string.h"
#include "mission.h"
#include "levels.h"
#include "unit.h"

// --- the image ---------------------------------------------------------------

// A script of a player's can be another kind than it's used as, with fewer of
// them, and it sets its state itself: none there, in the port
#ifdef PORT
#define NONE_PAST(array, index) \
    if ((unsigned)(index) >= (unsigned)(array).count) \
        return 0
#else
#define NONE_PAST(array, index)
#endif

ScriptFunction LinkedScriptImage::handler_function(int slot)
{
    NONE_PAST(handlers, slot);
    return handlers.at(slot)->function;
}

ScriptFunction LinkedScriptImage::event_function(int event)
{
    NONE_PAST(events, event);
    return *events.at_called(event);
}

ScriptFunction LinkedScriptImage::state_function(int state)
{
    NONE_PAST(states, state);
    return *states.at_called(state);
}

unsigned LinkedScriptImage::get_variables_size()
{
    return variables_size;
}

int LoadedScript::release_reference()
{
    if (--references)
        return references;
    g_loaded_scripts.remove(script_id);
    if (this)
        deleting_destructor(1);
    return 0;
}

int LoadedScript::add_reference()
{
    return ++references;
}

// Each native call's rel32 pointed at the native, by its registration index
void LinkedScriptImage::link_natives(void *const *natives)
{
#ifndef PORT
    for (int i = 0; i < native_calls.count; i++) {
        unsigned offset = native_calls.elements[i].code_offset;
        BYTE *site = code.elements + offset;
        *(int *)site = (BYTE *)natives[native_calls.elements[i].native_index] - site - 4;
    }
#endif
}

// The events' offsets made addresses, the empty ones left 0
void LinkedScriptImage::link_events()
{
    for (int i = 0; i < events.count; i++) {
        ScriptFunction *event = &events.elements[i];
        if (*event)
            *event = FUNCTION_AT(code.elements, *event);
    }
}

// The states' offsets made addresses
void LinkedScriptImage::link_states()
{
    for (int i = 0; i < states.count; i++)
        states.elements[i] = FUNCTION_AT(code.elements, states.elements[i]);
}

// --- the reference to a script ---------------------------------------------------

ScriptReference *ScriptReference::hold(LoadedScript *script)
{
    LoadedScript *old = loaded;
    loaded = script;
    if (script)
        script->add_reference();
    if (old)
        old->release_reference();
    return this;
}

ScriptReference *ScriptReference::let_go()
{
    if (loaded)
        loaded->release_reference();
    loaded = 0;
    return this;
}

// --- a running copy ------------------------------------------------------------

// What's before a copy's variables
const unsigned COPY_HEAD = sizeof(RunningScript) - sizeof(ScriptVariables);

static LoadedScript *const g_null_script = 0;      // a null script, static

extern "C" RunningScript *__stdcall start_script_copy(LoadedScript *script, ScriptOwner owner)
{
    RunningScript *copy = (RunningScript *)allocate_cleared(script->get_variables_size() + COPY_HEAD);
    copy->script.loaded = 0;
    copy->script.hold(script);
    copy->owner = owner;
    memset(&copy->script_variables, 0, script->get_variables_size());
    copy->script_variables.loop_budget = 200;
    copy->wait_ticks = 0;
    return copy;
}

// A running copy with no script yet, for its variables to be loaded into
extern "C" RunningScript *__stdcall make_empty_script_copy(unsigned size)
{
    RunningScript *copy = (RunningScript *)allocate_cleared(size + COPY_HEAD);
    copy->script.loaded = 0;
    copy->owner.unit = 0;
    memset(&copy->script_variables, 0, size);
    copy->script_variables.loop_budget = 200;
    copy->wait_ticks = 0;
    return copy;
}

void RunningScript::set_loop_budget(int budget)
{
    script_variables.loop_budget = budget;
}

void RunningScript::end()
{
    call_script_handler(this, 0);
    script.take_over(g_null_script);
    script.destruct();
}

extern "C" void __stdcall tick_script(RunningScript *copy)
{
    if (copy->wait_ticks > 0) {
        copy->wait_ticks--;
        return;
    }
    ScriptFunction state = copy->script.get_script()->state_function(copy->script_variables.state);
    if (state)
        copy->wait_ticks = CALL_0(copy, state);
}

// --- the handler slots -----------------------------------------------------------

extern "C" int __stdcall call_script_handler(RunningScript *copy, int slot)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_0(copy, f);
}

extern "C" int __stdcall call_script_handler_with(RunningScript *copy, int slot, int value)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_1(copy, f, value);
}

extern "C" int __stdcall call_script_handler_with_three(RunningScript *copy, int slot, int value_1,
                                                        int value_2,
                                                        int value_3)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_3(copy, f, value_1, value_2, value_3);
}

extern "C" int __stdcall call_script_handler_with_five(RunningScript *copy, int slot, int value_1,
                                                       int value_2,
                                                       int value_3, int value_4, int value_5)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_5(copy, f, value_1, value_2, value_3, value_4, value_5);
}

extern "C" int __stdcall call_script_handler_with_six(RunningScript *copy, int slot, int value_1, int value_2,
                                                      int value_3, int value_4, int value_5, int value_6)
{
    ScriptFunction g = copy->script.get_script()->handler_function(slot);
    if (!g)
        return 0;
    return CALL_6(copy, g, value_1, value_2, value_3, value_4, value_5, value_6);
}

// --- the events ------------------------------------------------------------------

extern "C" int __stdcall call_script_event(RunningScript *copy, int event)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_0(copy, f);
}

extern "C" int __stdcall call_script_event_with(RunningScript *copy, int event, int value)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_1(copy, f, value);
}

extern "C" int __stdcall call_script_event_with_two(RunningScript *copy, int event, int value_1, int value_2)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_2(copy, f, value_1, value_2);
}

extern "C" int __stdcall call_script_event_with_three(RunningScript *copy, int event, int value_1,
                                                      int value_2,
                                                      int value_3)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_3(copy, f, value_1, value_2, value_3);
}

extern "C" int __stdcall call_script_event_with_four(RunningScript *copy, int event, int value_1, int value_2,
                                                     int value_3, int value_4)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_4(copy, f, value_1, value_2, value_3, value_4);
}

// --- the owners --------------------------------------------------------------------

int Mission::tick(int)
{
    if (script) {
        tick_script(script);
        for (int i = 0; i < 8; i++)
            if ((unsigned)level->mission_ticks % (unsigned)timers[i] == 0)
                call_script_event(script, i);
    }
    return 0;
}

void Mission::call_end_event()
{
    if (script)
        call_script_event(script, 13);
}

void Mission::call_vehicle_lost_event(MapObject *vehicle)
{
    if (script)
        call_script_event_with(script, 11, ADDRESS_WORD(vehicle));
}

void Mission::call_building_lost_event(MapObject *building)
{
    if (script)
        call_script_event_with(script, 12, ADDRESS_WORD(building));
}

// The player's part in the mission's level, with a
int Mission::call_artefact_event(int number, int player)
{
    if (!script || !g_players[player])
        return 0;
    return call_script_event_with_two(script, 10, number,
                                      ADDRESS_WORD(g_players[player]->part_in(level_index(level))));
}

// The campaign's event 2, with that number first
extern "C" void __stdcall tell_campaign(int first, int second)
{
    call_script_event_with_three(g_campaign_script, 3, g_first_level_mission, first, second);
}

// The campaign's script's tick, from the world tick (tick_world): the
// state's function, the timers' events, event 0 with a number start_chosen_mission
// left (once), and once EndMission has asked for it (end_mission_by_script sets
// g_mission_end_asked), the end of the mission: its event 13, then the
// campaign's event 1 with EndMission's value
extern "C" int g_ai_start_mission;      // -1 for none
extern "C" int g_last_save_is_due;
extern "C" int g_mission_end_asked_by_button;  // with g_mission_end_asked, from end_mission_by_button
extern "C" int g_mission_end_asked;
extern "C" int g_last_mission_result;   // EndMission's value, kept
extern "C" int g_ended_player_count;
extern "C" void __stdcall end_game_with_text(const WCHAR *text);
extern "C" void __stdcall take_mission_records(int a, int b);

extern "C" int __stdcall tick_campaign(int)
{
    if (g_campaign_script) {
        tick_script(g_campaign_script);
        for (int i = 0; i < 8; i++)
            if (g_world_tick % g_campaign_timers[i] == 0)
                call_script_event(g_campaign_script, i + 4);
        if (g_ai_start_mission >= 0) {
            call_script_event_with(g_campaign_script, 0, g_ai_start_mission);
            g_ai_start_mission = -1;
            g_last_save_is_due = 1;
        }
    }
    if (g_mission_end_asked) {
        g_mission_end_asked = 0;
        g_mission_end_asked_by_button = 0;
        g_mission_of_level[0] = -1;
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels <= 1) {
            end_game_with_text(0);
            return 0;
        }
        Level *level = g_levels[0];
        level->mission->call_end_event();
        int value = level->mission->result;
        g_last_mission_result = value;
        if (g_campaign_script)
            call_script_event_with_two(g_campaign_script, 1, g_first_level_mission, value);
        if (value)
            for (int i = 0; i < 16; i++)
                if (g_players[i])
                    g_players[i]->start_sending_money_to_base();
        take_mission_records(value, -1);
        destroy_level(g_levels[0], 0);
        if (g_campaign_script)
            call_script_event_with_two(g_campaign_script, 2, g_first_level_mission, value);
        g_last_save_is_due = 1;
        if (g_ended_player_count > 0)
            g_interface->show_mission_end();
    }
    return 0;
}

void ScriptedUnit::own_set_script(LoadedScript *script)
{
    ScriptOwner owner;
    owner.unit = this;
    this->script = start_script_copy(script, owner);
}

void ScriptedUnit::own_after_set_up()
{
    own_after_set_up_called();
    call_script_handler(script, 3);
}

int ScriptedUnit::own_tick(int a)
{
    if (!tick_fall())
        return 1;
    if (!CActive::own_tick(a))
        return 0;
    carry_out_action();
    if (script)
        tick_script(script);
    return 1;
}

void ScriptedUnit::call_script_event(int event)
{
    ::call_script_event(script, event);
}

void ScriptedUnit::call_script_event_with(int event, int a)
{
    ::call_script_event_with(script, event, a);
}

int ScriptedUnit::ask_script_event(int event, int a, int b)
{
    return ::call_script_event_with_two(script, event, a, b);
}

void ScriptedUnit::call_script_event_with_two(int event, int a, int b)
{
    ::call_script_event_with_two(script, event, a, b);
}
