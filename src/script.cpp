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

ScriptFunction LinkedScriptImage::handler_function(int slot)
{
    return handlers.FUN_005376a0(slot)->function;
}

ScriptFunction LinkedScriptImage::event_function(int event)
{
    return *events.FUN_004961d0(event);
}

ScriptFunction LinkedScriptImage::FUN_006ce530(int state)
{
    return *states.FUN_004961d0(state);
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

int LoadedScript::FUN_006ce760()
{
    return ++references;
}

// Each native call's rel32 pointed at the native, by its registration index
void LinkedScriptImage::FUN_006d02d0(void *const *natives)
{
#ifndef PORT
    for (int i = 0; i < native_calls.count; i++) {
        unsigned offset = native_calls.elements[i].field_0;
        BYTE *site = code.elements + offset;
        *(int *)site = (BYTE *)natives[native_calls.elements[i].field_4] - site - 4;
    }
#endif
}

// The events' offsets made addresses, the empty ones left 0
void LinkedScriptImage::FUN_006cf540()
{
    for (int i = 0; i < events.count; i++) {
        ScriptFunction *event = &events.elements[i];
        if (*event)
            *event = FUNCTION_AT(code.elements, *event);
    }
}

// The states' offsets made addresses
void LinkedScriptImage::FUN_006cf580()
{
    for (int i = 0; i < states.count; i++)
        states.elements[i] = FUNCTION_AT(code.elements, states.elements[i]);
}

// --- the reference to a script ---------------------------------------------------

ScriptReference *ScriptReference::FUN_006ce730(LoadedScript *script)
{
    LoadedScript *old = loaded;
    loaded = script;
    if (script)
        script->FUN_006ce760();
    if (old)
        old->release_reference();
    return this;
}

ScriptReference *ScriptReference::FUN_006ce7b0()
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
    copy->script.FUN_006ce730(script);
    copy->owner = owner;
    memset(&copy->script_variables, 0, script->get_variables_size());
    copy->script_variables.loop_budget = 200;
    copy->wait_ticks = 0;
    return copy;
}

// A running copy with no script yet, for its variables to be loaded into
extern "C" RunningScript *__stdcall FUN_006ce6e0(unsigned size)
{
    RunningScript *copy = (RunningScript *)allocate_cleared(size + COPY_HEAD);
    copy->script.loaded = 0;
    copy->owner.unit = 0;
    memset(&copy->script_variables, 0, size);
    copy->script_variables.loop_budget = 200;
    copy->wait_ticks = 0;
    return copy;
}

void RunningScript::FUN_006ce660(int budget)
{
    script_variables.loop_budget = budget;
}

void RunningScript::end()
{
    call_script_handler(this, 0);
    script.FUN_00537560(g_null_script);
    script.destruct();
}

extern "C" void __stdcall tick_script(RunningScript *copy)
{
    if (copy->wait_ticks > 0) {
        copy->wait_ticks--;
        return;
    }
    ScriptFunction state = copy->script.get_script()->FUN_006ce530(copy->script_variables.field_0);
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

extern "C" int __stdcall FUN_006ce280(RunningScript *copy, int slot, int value)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_1(copy, f, value);
}

extern "C" int __stdcall FUN_006ce2c0(RunningScript *copy, int slot, int value_1, int value_2,
                                      int value_3)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_3(copy, f, value_1, value_2, value_3);
}

extern "C" int __stdcall FUN_006ce300(RunningScript *copy, int slot, int value_1, int value_2,
                                      int value_3, int value_4, int value_5)
{
    ScriptFunction f = copy->script.get_script()->handler_function(slot);
    if (!f)
        return 0;
    return CALL_5(copy, f, value_1, value_2, value_3, value_4, value_5);
}

extern "C" int __stdcall FUN_006ce350(RunningScript *copy, int slot, int value_1, int value_2,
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

extern "C" int __stdcall FUN_006ce4b0(RunningScript *copy, int event, int value)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_1(copy, f, value);
}

extern "C" int __stdcall FUN_006ce470(RunningScript *copy, int event, int value_1, int value_2)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_2(copy, f, value_1, value_2);
}

extern "C" int __stdcall FUN_006ce3f0(RunningScript *copy, int event, int value_1, int value_2,
                                      int value_3)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_3(copy, f, value_1, value_2, value_3);
}

extern "C" int __stdcall FUN_006ce430(RunningScript *copy, int event, int value_1, int value_2,
                                      int value_3, int value_4)
{
    ScriptFunction f = copy->script.get_script()->event_function(event);
    if (!f)
        return 0;
    return CALL_4(copy, f, value_1, value_2, value_3, value_4);
}

// --- the owners --------------------------------------------------------------------

int Mission::FUN_005906a0(int)
{
    if (script) {
        tick_script(script);
        for (int i = 0; i < 8; i++)
            if ((unsigned)level->mission_ticks % (unsigned)timers[i] == 0)
                call_script_event(script, i);
    }
    return 0;
}

void Mission::FUN_005b5550()
{
    if (script)
        call_script_event(script, 13);
}

void Mission::FUN_005b5560(MapObject *vehicle)
{
    if (script)
        FUN_006ce4b0(script, 11, ADDRESS_WORD(vehicle));
}

void Mission::FUN_005b5580(MapObject *building)
{
    if (script)
        FUN_006ce4b0(script, 12, ADDRESS_WORD(building));
}

// The player's part in the mission's level, with a
int Mission::FUN_005b54f0(int number, int player)
{
    if (!script || !g_players[player])
        return 0;
    return FUN_006ce470(script, 10, number,
                        ADDRESS_WORD(g_players[player]->part_in(level_index(level))));
}

// The campaign's event 2, with that number first
extern "C" void __stdcall FUN_005722c0(int first, int second)
{
    FUN_006ce3f0(g_campaign_script, 3, DAT_009d0900, first, second);
}

// The campaign's script's tick, from the world tick (tick_world): the
// state's function, the timers' events, event 0 with a number start_chosen_mission
// left (once), and once EndMission has asked for it (FUN_005722f0 sets
// DAT_009d08dc), the end of the mission: its event 13, then the
// campaign's event 1 with EndMission's value
extern "C" int g_ai_start_mission;      // -1 for none
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, from FUN_00572310
extern "C" int DAT_009d08dc;
extern "C" int DAT_009d08d0;            // EndMission's value, kept
extern "C" int g_ended_player_count;
extern "C" void __stdcall FUN_00657b80(const WCHAR *text);
extern "C" void __stdcall FUN_0046a1c0(int a, int b);

extern "C" int __stdcall FUN_00571440(int)
{
    if (g_campaign_script) {
        tick_script(g_campaign_script);
        for (int i = 0; i < 8; i++)
            if (g_world_tick % g_campaign_timers[i] == 0)
                call_script_event(g_campaign_script, i + 4);
        if (g_ai_start_mission >= 0) {
            FUN_006ce4b0(g_campaign_script, 0, g_ai_start_mission);
            g_ai_start_mission = -1;
            DAT_009d08d4 = 1;
        }
    }
    if (DAT_009d08dc) {
        DAT_009d08dc = 0;
        DAT_009d08d8 = 0;
        g_mission_of_level[0] = -1;
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels <= 1) {
            FUN_00657b80(0);
            return 0;
        }
        Level *level = g_levels[0];
        level->mission->FUN_005b5550();
        int value = level->mission->field_78;
        DAT_009d08d0 = value;
        if (g_campaign_script)
            FUN_006ce470(g_campaign_script, 1, DAT_009d0900, value);
        if (value)
            for (int i = 0; i < 16; i++)
                if (g_players[i])
                    g_players[i]->FUN_00473630();
        FUN_0046a1c0(value, -1);
        FUN_004691d0(g_levels[0], 0);
        if (g_campaign_script)
            FUN_006ce470(g_campaign_script, 2, DAT_009d0900, value);
        DAT_009d08d4 = 1;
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

void ScriptedUnit::FUN_005358a0()
{
    FUN_0040c7a0();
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
    FUN_006ce4b0(script, event, a);
}

int ScriptedUnit::FUN_005359a0(int event, int a, int b)
{
    return FUN_006ce470(script, event, a, b);
}

void ScriptedUnit::FUN_005359c0(int event, int a, int b)
{
    FUN_006ce470(script, event, a, b);
}
