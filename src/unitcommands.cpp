// The commands a unit's script gives it (src/command.h): each handler slot
// from 5 on that has a name, with its key and texts; for the vehicles that
// repair, those their part can do. And a unit's name.
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "unit.h"
#include "player.h"
#include "command.h"
#include "script.h"
#include "interface.h"
#include "production.h"
#include "repair.h"
#include "serial.h"

extern "C" int __stdcall FUN_006ce470(RunningScript *copy, int event, int a, int b);

int WideText::get_length() const
{
    return buffer->length;
}

WideText *WideText::construct()
{
    buffer = 0;
    init();
    return this;
}

void ScriptedUnit::FUN_005356e0()
{
    CActive::FUN_0040c300();
}

PlayerResearch *PlayerPart::FUN_005356d0()
{
    return player->research;
}

const WCHAR *ScriptedUnit::LS_00538140()
{
    return field_118.FUN_005354d0();
}

void ScriptedUnit::LS_005380e0(const char *key)
{
    if (key)
        field_118.LS_00538100(key);
}

int WideText::LS_00538100(const char *key)
{
    return look_up_text(this, key);
}

// Held objects written (0x6ef0b0)
extern "C" void __stdcall FUN_006ce790(Stream *stream, Type_00537590 *object)
{
    stream->write_object(object->get());
}

// A design's name: the record's own, or one made of its parts
void ScriptedUnit::FUN_00535630()
{
    FUN_0040cf00();
    if (field_118.get_length())
        return;
    int id = field_90;
    if (id != -1) {
        ProductionRecord *record = player_part()->FUN_005356d0()->FUN_0052d3a0(id);
        if (record)
            field_118.FUN_00535370(&record->record_name);
    } else {
        char room[sizeof(ProductionRecord)];
        ProductionRecord *record = (ProductionRecord *)room;
        WideText name;
        field_118.FUN_00535370(FUN_0052b650(&name, record->FUN_004b92c0(this)));
        name.FUN_0051a310();
        record->FUN_004b9460();
    }
}

int ScriptedUnit::LS_00537010(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = script->FUN_00536230(command);
        if (name && *name)
            return 1;
    }
    return 0;
}

int ScriptedUnit::LS_00537160()
{
    int own = ScriptedUnit::LS_00415d20();
    if (own != 0xff)
        return own;
    return player_part()->LS_004d1080();
}

void ScriptedUnit::FUN_00536180(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = script->FUN_00536230(i);
        if (name && *name) {
            const WCHAR *second = script->FUN_00536270(i);
            const WCHAR *description = script->FUN_00536370(i);
            int room[sizeof(MenuCommand) / sizeof(int)];
            MenuCommand *made = (MenuCommand *)room;
            commands->add(*made->FUN_005363b0(i, 0, script->FUN_005362b0(i), name,
                                              second, description,
                                              script->FUN_00536330(i),
                                              script->FUN_005362f0(i)));
            made->destruct();
        }
    }
}

MenuCommand *MenuCommand::FUN_005363b0(int command, int parameter, int key,
                                       const WCHAR *name, const WCHAR *second,
                                       const WCHAR *description, int c, int d)
{
    command_name.buffer = 0;
    command_name.init();
    field_1c.buffer = 0;
    field_1c.init();
    field_24.buffer = 0;
    field_24.init();
    return set(command, parameter, key, name, second, description, c, d);
}

// --- the vehicles that repair --------------------------------------------------

int RepairVehicle::LS_00531d20()
{
    return repair_part->LS_00557310_s244();
}

int RepairVehicle::LS_00531d50()
{
    return repair_part->LS_00557310_s245();
}

extern "C" int __stdcall LS_00531d00(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s244();
    return 0;
}

extern "C" int __stdcall LS_00531d30(MapObject *unit)
{
    if (unit)
        return unit->LS_00557310_s245();
    return 0;
}


// The script's handler slot's texts, key and flags, inline
static __forceinline int has(RunningScript *script, int slot)
{
    return script->script.loaded->handlers.elements[slot].field_0 != 0;
}

static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    if (has(script, slot))
        return script->script.loaded->FUN_006cfa00(slot, script->variables());
    return L"";
}

static __forceinline int in(int command, int a, int b)
{
    return command == a || command == b;
}

int RepairVehicle::LS_005317d0(int command)
{
    const WCHAR *name;
    if (command == 14 || command == 21) {
        name = name_of(script, command);
        return name && *name
               && (repair_part->FUN_0049bd90_s228() || repair_part->FUN_0049bd90_s229());
    }
    if (command == 15 || command == 22) {
        name = name_of(script, command);
        return name && *name
               && (repair_part->FUN_0049bd90_s230() || repair_part->FUN_0049bd90_s231()
                   || repair_part->LS_00557310_s244() || repair_part->LS_00557310_s245());
    }
    if (command == 16 || command == 23 || command == 0x87) {
        name = name_of(script, command);
        return name && *name && repair_part->FUN_0049bd90_s232();
    }
    if (command == 17 || command == 24 || (command >= 18 && command <= 20)) {
        name = name_of(script, command);
        return name && *name && repair_part->entry_values[0x4c / 4] & 0x20;
    }
    return LS_00537010(command);
}

void RepairVehicle::FUN_00530950(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(script, i);
        if (!name || !*name)
            continue;
        if (in(i, 14, 21) && !repair_part->FUN_0049bd90_s228() && !repair_part->FUN_0049bd90_s229())
            continue;
        if (in(i, 15, 22) && !repair_part->FUN_0049bd90_s230() && !repair_part->FUN_0049bd90_s231()
            && !repair_part->LS_00557310_s244() && !repair_part->LS_00557310_s245())
            continue;
        if ((in(i, 16, 23) || i == 0x87) && !repair_part->FUN_0049bd90_s232())
            continue;
        if ((in(i, 17, 24) || (i >= 18 && i <= 20)) && !(repair_part->entry_values[0x4c / 4] & 0x20))
            continue;
        const WCHAR *second = has(script, i) ? script->script.loaded->FUN_006cfb20(i)
                                               : L"";
        const WCHAR *description = has(script, i) ? script->script.loaded->FUN_006cfb60(i)
                                                    : L"";
        int d = has(script, i) ? script->script.loaded->FUN_006cfbd0(i) & 1 : 0;
        int c = has(script, i) ? script->script.loaded->FUN_006cfbd0(i) & 2 : 0;
        int key = has(script, i) ? script->script.loaded->FUN_006cfba0(i) : 0;
        MenuCommand made;
        commands->add(*made.set(i, 0, key, name, second, description, c, d));
    }
}

// --- the vehicles that build ---------------------------------------------------

// Whether a builder's parameters let it do what a command of its script asks
static __forceinline int can_do(const Type_0043bf80 *values, int command)
{
    if (command == 0x23)
        return values->field_c8 != -1;
    if (in(command, 0x25, 0x26) && values->field_d0 == -1)
        return 0;
    if (command == 0x21)
        return (unsigned)values->field_e0 > 0;
    if (command == 0x22)
        return (unsigned)values->field_dc > 0;
    if (command == 0x24)
        return (unsigned)values->field_d8 > 0;
    if (in(command, 0x27, 0x28))
        return (unsigned)values->field_e4 > 0;
    return 1;
}

void BuilderVehicle::LS_0044c040(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(script, i);
        if (!name || !*name)
            continue;
        if (!can_do(values(), i))
            continue;
        const WCHAR *second = has(script, i) ? script->script.loaded->FUN_006cfb20(i)
                                               : L"";
        const WCHAR *description = has(script, i) ? script->script.loaded->FUN_006cfb60(i)
                                                    : L"";
        int d = has(script, i) ? script->script.loaded->FUN_006cfbd0(i) & 1 : 0;
        int c = has(script, i) ? script->script.loaded->FUN_006cfbd0(i) & 2 : 0;
        int key = has(script, i) ? script->script.loaded->FUN_006cfba0(i) : 0;
        MenuCommand made;
        commands->add(*made.set(i, 0, key, name, second, description, c, d));
    }
}

int BuilderVehicle::LS_0044c3d0(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = name_of(script, command);
        if (name && *name)
            return can_do(values(), command);
    }
    return 0;
}
