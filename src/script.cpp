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

Type_006ce670_f LinkedScriptImage::FUN_006ce260(int slot)
{
    return handlers.FUN_005376a0(slot)->field_0;
}

Type_006ce670_f LinkedScriptImage::FUN_006ce3d0(int event)
{
    return *field_98.FUN_004961d0(event);
}

Type_006ce670_f LinkedScriptImage::FUN_006ce530(int state)
{
    return *field_ac.FUN_004961d0(state);
}

unsigned LinkedScriptImage::FUN_006ce650()
{
    return field_c0;
}

int LoadedScript::release_reference()
{
    if (--field_c4)
        return field_c4;
    DAT_00a66cb8.remove(field_c8);
    if (this)
        deleting_destructor(1);
    return 0;
}

int LoadedScript::FUN_006ce760()
{
    return ++field_c4;
}

// Each native call's rel32 pointed at the native, by its registration index
void LinkedScriptImage::FUN_006d02d0(void *const *natives)
{
#ifndef PORT
    for (int i = 0; i < field_5c.count; i++) {
        unsigned offset = field_5c.elements[i].field_0;
        BYTE *site = field_8.elements + offset;
        *(int *)site = (BYTE *)natives[field_5c.elements[i].field_4] - site - 4;
    }
#endif
}

// The events' offsets made addresses, the empty ones left 0
void LinkedScriptImage::FUN_006cf540()
{
    for (int i = 0; i < field_98.count; i++) {
        Type_006ce670_f *event = &field_98.elements[i];
        if (*event)
            *event = FUNCTION_AT(field_8.elements, *event);
    }
}

// The states' offsets made addresses
void LinkedScriptImage::FUN_006cf580()
{
    for (int i = 0; i < field_ac.count; i++)
        field_ac.elements[i] = FUNCTION_AT(field_8.elements, field_ac.elements[i]);
}

// --- the reference to a script ---------------------------------------------------

Type_006ce730 *Type_006ce730::FUN_006ce730(LoadedScript *script)
{
    LoadedScript *old = loaded;
    loaded = script;
    if (script)
        script->FUN_006ce760();
    if (old)
        old->release_reference();
    return this;
}

Type_006ce730 *Type_006ce730::FUN_006ce7b0()
{
    if (loaded)
        loaded->release_reference();
    loaded = 0;
    return this;
}

// --- a running copy ------------------------------------------------------------

// What's before a copy's variables
const unsigned COPY_HEAD = sizeof(RunningScript) - sizeof(Type_006ce670_c);

static LoadedScript *const DAT_0073ced4 = 0;       // a null script, static

extern "C" RunningScript *__stdcall start_script_copy(LoadedScript *script, Type_006ce670_0 owner)
{
    RunningScript *copy = (RunningScript *)allocate_cleared(script->FUN_006ce650() + COPY_HEAD);
    copy->script.loaded = 0;
    copy->script.FUN_006ce730(script);
    copy->field_0 = owner;
    memset(&copy->field_c, 0, script->FUN_006ce650());
    copy->field_c.field_4 = 200;
    copy->field_4 = 0;
    return copy;
}

// A running copy with no script yet, for its variables to be loaded into
extern "C" RunningScript *__stdcall FUN_006ce6e0(unsigned size)
{
    RunningScript *copy = (RunningScript *)allocate_cleared(size + COPY_HEAD);
    copy->script.loaded = 0;
    copy->field_0.unit = 0;
    memset(&copy->field_c, 0, size);
    copy->field_c.field_4 = 200;
    copy->field_4 = 0;
    return copy;
}

void RunningScript::FUN_006ce660(int budget)
{
    field_c.field_4 = budget;
}

void RunningScript::FUN_006ce200()
{
    call_script_handler(this, 0);
    script.FUN_00537560(DAT_0073ced4);
    script.destruct();
}

extern "C" void __stdcall FUN_006ce4f0(RunningScript *copy)
{
    if (copy->field_4 > 0) {
        copy->field_4--;
        return;
    }
    Type_006ce670_f state = copy->script.FUN_004a5110()->FUN_006ce530(copy->field_c.field_0);
    if (state)
        copy->field_4 = CALL_0(copy, state);
}

// --- the handler slots -----------------------------------------------------------

extern "C" int __stdcall call_script_handler(RunningScript *copy, int slot)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return CALL_0(copy, f);
}

extern "C" int __stdcall FUN_006ce280(RunningScript *copy, int slot, int a)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return CALL_1(copy, f, a);
}

extern "C" int __stdcall FUN_006ce2c0(RunningScript *copy, int slot, int a, int b, int c)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return CALL_3(copy, f, a, b, c);
}

extern "C" int __stdcall FUN_006ce300(RunningScript *copy, int slot, int a, int b, int c, int d,
                                      int e)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return CALL_5(copy, f, a, b, c, d, e);
}

extern "C" int __stdcall FUN_006ce350(RunningScript *copy, int slot, int a, int b, int c, int d,
                                      int e, int f)
{
    Type_006ce670_f g = copy->script.FUN_004a5110()->FUN_006ce260(slot);
    if (!g)
        return 0;
    return CALL_6(copy, g, a, b, c, d, e, f);
}

// --- the events ------------------------------------------------------------------

extern "C" int __stdcall call_script_event(RunningScript *copy, int event)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return CALL_0(copy, f);
}

extern "C" int __stdcall FUN_006ce4b0(RunningScript *copy, int event, int a)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return CALL_1(copy, f, a);
}

extern "C" int __stdcall FUN_006ce470(RunningScript *copy, int event, int a, int b)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return CALL_2(copy, f, a, b);
}

extern "C" int __stdcall FUN_006ce3f0(RunningScript *copy, int event, int a, int b, int c)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return CALL_3(copy, f, a, b, c);
}

extern "C" int __stdcall FUN_006ce430(RunningScript *copy, int event, int a, int b, int c, int d)
{
    Type_006ce670_f f = copy->script.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return CALL_4(copy, f, a, b, c, d);
}

// --- the owners --------------------------------------------------------------------

int Mission::FUN_005906a0(int)
{
    if (field_48) {
        FUN_006ce4f0(field_48);
        for (int i = 0; i < 8; i++)
            if ((unsigned)level->field_40 % (unsigned)field_94[i] == 0)
                call_script_event(field_48, i);
    }
    return 0;
}

void Mission::FUN_005b5550()
{
    if (field_48)
        call_script_event(field_48, 13);
}

void Mission::FUN_005b5560(MapObject *a)
{
    if (field_48)
        FUN_006ce4b0(field_48, 11, ADDRESS_WORD(a));
}

void Mission::FUN_005b5580(MapObject *a)
{
    if (field_48)
        FUN_006ce4b0(field_48, 12, ADDRESS_WORD(a));
}

// The player's part in the mission's level, with a
int Mission::FUN_005b54f0(int a, int player)
{
    if (!field_48 || !g_players[player])
        return 0;
    return FUN_006ce470(field_48, 10, a,
                        ADDRESS_WORD(g_players[player]->part_in(level_index(level))));
}

// The campaign's event 2, with that number first
extern "C" void __stdcall FUN_005722c0(int a, int b)
{
    FUN_006ce3f0(DAT_009d0944, 3, DAT_009d0900, a, b);
}

// The campaign's script's tick, from the world tick (0x469610): the
// state's function, the timers' events, event 0 with a number 0x572320
// left (once), and once EndMission has asked for it (0x5722f0 sets
// DAT_009d08dc), the end of the mission: its event 13, then the
// campaign's event 1 with EndMission's value
extern "C" int DAT_007497ec;            // -1 for none
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, from 0x572310
extern "C" int DAT_009d08dc;
extern "C" int DAT_009d08d0;            // EndMission's value, kept
extern "C" int DAT_00767a40;
extern "C" void __stdcall FUN_00657b80(const WCHAR *text);
extern "C" void __stdcall FUN_0046a1c0(int a, int b);

extern "C" int __stdcall FUN_00571440(int)
{
    if (DAT_009d0944) {
        FUN_006ce4f0(DAT_009d0944);
        for (int i = 0; i < 8; i++)
            if (g_world_tick % DAT_009d08e0[i] == 0)
                call_script_event(DAT_009d0944, i + 4);
        if (DAT_007497ec >= 0) {
            FUN_006ce4b0(DAT_009d0944, 0, DAT_007497ec);
            DAT_007497ec = -1;
            DAT_009d08d4 = 1;
        }
    }
    if (DAT_009d08dc) {
        DAT_009d08dc = 0;
        DAT_009d08d8 = 0;
        DAT_009d0930[0] = -1;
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
        if (DAT_009d0944)
            FUN_006ce470(DAT_009d0944, 1, DAT_009d0900, value);
        if (value)
            for (int i = 0; i < 16; i++)
                if (g_players[i])
                    g_players[i]->FUN_00473630();
        FUN_0046a1c0(value, -1);
        FUN_004691d0(g_levels[0], 0);
        if (DAT_009d0944)
            FUN_006ce470(DAT_009d0944, 2, DAT_009d0900, value);
        DAT_009d08d4 = 1;
        if (DAT_00767a40 > 0)
            g_interface->FUN_0048e370();
    }
    return 0;
}

void ScriptedUnit::FUN_00535880(LoadedScript *script)
{
    Type_006ce670_0 owner;
    owner.unit = this;
    this->script = start_script_copy(script, owner);
}

void ScriptedUnit::FUN_005358a0()
{
    FUN_0040c7a0();
    call_script_handler(script, 3);
}

int ScriptedUnit::FUN_005358c0(int a)
{
    if (!FUN_004a7da0_s363())
        return 1;
    if (!FUN_0040e800(a))
        return 0;
    FUN_00535c00();
    if (script)
        FUN_006ce4f0(script);
    return 1;
}

void ScriptedUnit::FUN_00535960(int event)
{
    call_script_event(script, event);
}

void ScriptedUnit::FUN_00535980(int event, int a)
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
