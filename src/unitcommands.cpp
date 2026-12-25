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

extern "C" int __stdcall call_script_event_with_two(RunningScript *copy, int event, int a, int b);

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

void ScriptedUnit::own_release_held()
{
    CActive::own_release_held();
}

PlayerResearch *PlayerPart::get_research()
{
    return player->research;
}

const WCHAR *ScriptedUnit::own_get_script_name()
{
    return unit_name.characters_called();
}

void ScriptedUnit::own_set_script_name(const char *key)
{
    if (key)
        unit_name.look_up_key(key);
}

int WideText::look_up_key(const char *key)
{
    return look_up_text(this, key);
}

// Held objects written (Stream::write_object)
extern "C" void __stdcall write_held_object(Stream *stream, HeldCounted *object)
{
    stream->write_object(object->get());
}

// A design's name: the record's own, or one made of its parts
void ScriptedUnit::own_put_from_save()
{
    CActive::own_put_from_save();
    if (unit_name.get_length())
        return;
    int id = record_id_made_from;
    if (id != -1) {
        ProductionRecord *record = player_part()->get_research()->record_by_id(id);
        if (record)
            unit_name.share_called(&record->record_name);
    } else {
        char room[sizeof(ProductionRecord)];
        ProductionRecord *record = (ProductionRecord *)room;
        WideText name;
        unit_name.share_called(name_of_record(&name, record->construct_from_unit(this)));
        name.release_called();
        record->destruct_called();
    }
}

int ScriptedUnit::own_has_command(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = script->handler_state_text(command);
        if (name && *name)
            return 1;
    }
    return 0;
}

int ScriptedUnit::own_recycle_percent()
{
    int own = ScriptedUnit::get_recycle_percent();
    if (own != 0xff)
        return own;
    return player_part()->get_unit_recycle_percent();
}

void ScriptedUnit::own_add_script_commands(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = script->handler_state_text(i);
        if (name && *name) {
            const WCHAR *second = script->handler_second_name(i);
            const WCHAR *description = script->handler_description(i);
            int room[sizeof(MenuCommand) / sizeof(int)];
            MenuCommand *made = (MenuCommand *)room;
            commands->add(*made->construct_with(i, 0, script->handler_key(i), name,
                                                second, description,
                                                script->handler_flag_1(i),
                                                script->handler_flag_0(i)));
            made->destruct();
        }
    }
}

MenuCommand *MenuCommand::construct_with(int command, int parameter, int key,
                                         const WCHAR *name, const WCHAR *second,
                                         const WCHAR *description, int hidden, int by_key)
{
    command_name.buffer = 0;
    command_name.init();
    second_name.buffer = 0;
    second_name.init();
    this->description.buffer = 0;
    this->description.init();
    return set(command, parameter, key, name, second, description, hidden, by_key);
}

// --- the vehicles that repair --------------------------------------------------

int RepairVehicle::own_can_capture_vehicles()
{
    return repair_part->can_capture_vehicles();
}

int RepairVehicle::own_can_capture_buildings()
{
    return repair_part->can_capture_buildings();
}

extern "C" int __stdcall native_can_capture_vehicles(MapObject *unit)
{
    if (unit)
        return unit->can_capture_vehicles();
    return 0;
}

extern "C" int __stdcall native_can_capture_buildings(MapObject *unit)
{
    if (unit)
        return unit->can_capture_buildings();
    return 0;
}


// The script's handler slot's texts, key and flags, inline
static __forceinline int has(RunningScript *script, int slot)
{
    return script->script.loaded->handlers.elements[slot].function != 0;
}

static __forceinline const WCHAR *name_of(RunningScript *script, int slot)
{
    if (has(script, slot))
        return script->script.loaded->present_state_text(slot, script->variables());
    return L"";
}

static __forceinline int in(int command, int a, int b)
{
    return command == a || command == b;
}

int RepairVehicle::own_has_command(int command)
{
    const WCHAR *name;
    if (command == 14 || command == 21) {
        name = name_of(script, command);
        return name && *name
               && (repair_part->can_repair_units() || repair_part->can_repair_buildings());
    }
    if (command == 15 || command == 22) {
        name = name_of(script, command);
        return name && *name
               && (repair_part->can_capture_disabled_vehicles()
                   || repair_part->can_capture_disabled_buildings()
                   || repair_part->can_capture_vehicles() || repair_part->can_capture_buildings());
    }
    if (command == 16 || command == 23 || command == 0x87) {
        name = name_of(script, command);
        return name && *name && repair_part->can_paint();
    }
    if (command == 17 || command == 24 || (command >= 18 && command <= 20)) {
        name = name_of(script, command);
        return name && *name && repair_part->entry_values[0x4c / 4] & 0x20;
    }
    return ScriptedUnit::own_has_command(command);
}

void RepairVehicle::own_add_script_commands(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(script, i);
        if (!name || !*name)
            continue;
        if (in(i, 14, 21) && !repair_part->can_repair_units() && !repair_part->can_repair_buildings())
            continue;
        if (in(i, 15, 22) && !repair_part->can_capture_disabled_vehicles()
            && !repair_part->can_capture_disabled_buildings()
            && !repair_part->can_capture_vehicles() && !repair_part->can_capture_buildings())
            continue;
        if ((in(i, 16, 23) || i == 0x87) && !repair_part->can_paint())
            continue;
        if ((in(i, 17, 24) || (i >= 18 && i <= 20)) && !(repair_part->entry_values[0x4c / 4] & 0x20))
            continue;
        const WCHAR *second = has(script, i) ? script->script.loaded->handler_second_name(i)
                                               : L"";
        const WCHAR *description = has(script, i) ? script->script.loaded->handler_description(i)
                                                    : L"";
        int d = has(script, i) ? script->script.loaded->get_handler_flags(i) & 1 : 0;
        int c = has(script, i) ? script->script.loaded->get_handler_flags(i) & 2 : 0;
        int key = has(script, i) ? script->script.loaded->handler_key(i) : 0;
        MenuCommand made;
        commands->add(*made.set(i, 0, key, name, second, description, c, d));
    }
}

// --- the vehicles that build ---------------------------------------------------

// Whether a builder's parameters let it do what a command of its script asks
static __forceinline int can_do(const BuilderValues *values, int command)
{
    if (command == 0x23)
        return values->wall_entry != -1;
    if (in(command, 0x25, 0x26) && values->bridge_entry == -1)
        return 0;
    if (command == 0x21)
        return (unsigned)values->ditch_ticks > 0;
    if (command == 0x22)
        return (unsigned)values->flatten_ticks > 0;
    if (command == 0x24)
        return (unsigned)values->ground_4_ticks > 0;
    if (in(command, 0x27, 0x28))
        return (unsigned)values->tunnel_ticks > 0;
    return 1;
}

void BuilderVehicle::own_add_script_commands(SelectionCommandArray *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(script, i);
        if (!name || !*name)
            continue;
        if (!can_do(values(), i))
            continue;
        const WCHAR *second = has(script, i) ? script->script.loaded->handler_second_name(i)
                                               : L"";
        const WCHAR *description = has(script, i) ? script->script.loaded->handler_description(i)
                                                    : L"";
        int d = has(script, i) ? script->script.loaded->get_handler_flags(i) & 1 : 0;
        int c = has(script, i) ? script->script.loaded->get_handler_flags(i) & 2 : 0;
        int key = has(script, i) ? script->script.loaded->handler_key(i) : 0;
        MenuCommand made;
        commands->add(*made.set(i, 0, key, name, second, description, c, d));
    }
}

int BuilderVehicle::own_has_command(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = name_of(script, command);
        if (name && *name)
            return can_do(values(), command);
    }
    return 0;
}
