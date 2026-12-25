// The units with a script (ScriptedUnit, src/unit.h), beyond the action
// they're asked for (src/unit.cpp) and the calls of their script
// (src/script.cpp): made, read and written, the command their script
// carries out, the script itself, and what the script natives ask of them
// (the base's slots 82 to 95).
#include <windows.h>
#include <string.h>
#include "address.h"
#include "unit.h"
#include "building.h"
#include "player.h"
#include "command.h"
#include "script.h"
#include "index.h"
#include "serial.h"
#include "objectkind.h"

// What's known of a command's type (src/command.cpp)
extern "C" CommandType *__stdcall command_type_of(int type);

// Whether two ids are the same
extern "C" int __stdcall is_same_id(const GUID &a, const GUID &b)
{
    return !memcmp(&a, &b, sizeof a);
}

// A held object written
extern "C" void __stdcall write_held_object(Stream *stream, HeldCounted *object);

// The resources in a tile
extern "C" int __stdcall resources_at(int x, int y)
{
    return g_resources[y][x];
}

// The counted references out of line

int CountedObject::add_reference()
{
    return ++references;
}

HeldCounted *HeldCounted::take_over(CountedObject *object)
{
    if (this->object)
        this->object->release_reference();
    this->object = object;
    return this;
}

HeldCounted *HeldCounted::hold(CountedObject *object)
{
    CountedObject *old = this->object;
    this->object = object;
    if (object)
        object->add_reference();
    if (old)
        old->release_reference();
    return this;
}

int HeldCounted::is_other(CountedObject *object)
{
    return this->object != object;
}

CountedObject **HeldCounted::empty_place()
{
    if (object)
        object->release_reference();
    object = 0;
    return &object;
}

// A held object read (CountedObject::add_reference's kind of reference)
extern "C" Stream *__stdcall read_held_object(Stream *stream, HeldCounted *object)
{
    return stream->read_object(object->empty_place());
}

// The same for a script's reference

void ScriptReference::destruct()
{
    if (loaded)
        loaded->release_reference();
}

ScriptReference *ScriptReference::take_over(LoadedScript *script)
{
    if (loaded)
        loaded->release_reference();
    loaded = script;
    return this;
}

ScriptHandler *ScriptHandlerArray::at(int index)
{
    return &elements[index];
}

// A length's size, and the distance of two: the larger and half the smaller
extern "C" int __stdcall size_of_length(const int &value)
{
    return value < 0 ? -value : value;
}

extern "C" int __stdcall about_distance(const int &a, const int &b)
{
    return a < b ? a / 2 + b : b / 2 + a;
}

// The action asked for

UnitAction *UnitAction::construct()
{
    action_object.construct();
    return this;
}

void UnitAction::destruct()
{
    action_object.destruct();
}

// Read and written, field by field
extern "C" Stream *__stdcall read_unit_action(Stream *stream, UnitAction *action)
{
    read_value(stream, action->action);
    read_value(stream, action->x);
    read_value(stream, action->y);
    read_value(stream, action->z);
    read_value(stream, action->field_8);
    read_value(stream, action->field_a);
    read_value(stream, action->field_c);
    read_value(stream, action->value);
    stream->read_object(action->action_object.empty_place());
    return stream;
}

extern "C" Stream *__stdcall write_unit_action(Stream *stream, UnitAction *action)
{
    write_value(stream, action->action);
    write_value(stream, action->x);
    write_value(stream, action->y);
    write_value(stream, action->z);
    write_value(stream, action->field_8);
    write_value(stream, action->field_a);
    write_value(stream, action->field_c);
    write_value(stream, action->value);
    stream->write_object(action->action_object.get());
    return stream;
}

void ScriptedUnit::set_action_state(int state)
{
    action_state = state;
    if (has_asked_action())
        take_up_action();
}

int ScriptedUnit::carry_out_action()
{
    switch (get_state()) {
    case 0:
        return 1;
    case 1:
        if (wait_ticks > 0) {
            --wait_ticks;
            return 1;
        }
        set_gives_way(1);
        set_action_state(0);
        return 1;
    default:
        return 0;
    }
}

// Slot 365: action 1 taken up, in state 0 or 1
void ScriptedUnit::take_up_action()
{
    switch (get_asked_action()) {
    case 1: {
        int state = get_state();
        if (state >= 0 && state <= 1)
            start_waiting();
        break;
    }
    }
}

void ScriptedUnit::start_waiting()
{
    UnitAction action;
    action.construct();
    take_asked_action(&action);
    wait_ticks = action.value;
    set_gives_way(0);
    set_state(1);
    action.destruct();
}

void ScriptedUnit::take_asked_action(UnitAction *out)
{
    out->action = asked_action.action;
    out->x = asked_action.x;
    out->y = asked_action.y;
    out->z = asked_action.z;
    out->field_8 = asked_action.field_8;
    out->field_a = asked_action.field_a;
    out->field_c = asked_action.field_c;
    out->value = asked_action.value;
    out->action_object.assign(asked_action.action_object.object);
    asked_action.action = 0;
    asked_action.action_object.take(g_null_object_unit);
}

// Slot 366: the action and the command let go of
void ScriptedUnit::stop_action()
{
    CActive::own_release_all();
    command_in_hand.take_over(g_null_object_unit);
    asked_action.action = 0;
    asked_action.action_object.take_over(g_null_object_unit);
    set_changed();
}

// An action with an object
void ScriptedUnit::ask_for_action_on(WORD action, CountedObject *object)
{
    asked_action.action = action;
    asked_action.action_object.hold(object);
    take_up_when_idle();
}

// An action with an object and one word
void ScriptedUnit::ask_for_action_on_with(WORD action, CountedObject *object, WORD value)
{
    asked_action.action = action;
    asked_action.action_object.hold(object);
    asked_action.value = value;
    take_up_when_idle();
}

// Slot 367: the bit that says it's waiting
void ScriptedUnit::set_gives_way(int done)
{
    if (done)
        set_flags(0x800000, 0);
    else
        set_flags(0x800000, 1);
}

void ScriptedUnit::set_flags(DWORD bits, int on)
{
    if (on)
        flags |= bits;
    else
        flags &= ~bits;
}

// Made and let go of

ScriptedUnit *ScriptedUnit::construct()
{
    CActive::construct();
    command_in_hand.construct();
    asked_action.construct();
    unit_name.construct();
    set_vftable(this, &vftable);
    script = 0;
    action_state = 0;
    wait_ticks = 0;
    asked_action.action = 0;
    return this;
}

ScriptedUnit *ScriptedUnit::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void ScriptedUnit::destruct()
{
    set_vftable(this, &vftable);
    if (script) {
        script->deleting_destructor(1);
        script = 0;
    }
    unit_name.release_called();
    asked_action.destruct();
    command_in_hand.destruct();
    CActive::destruct();
}

RunningScript *RunningScript::deleting_destructor(unsigned flags)
{
    end();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ScriptedUnit::own_read(Stream *stream)
{
    if (!CActive::own_read(stream))
        return 0;
    ScriptOwner owner;
    owner.unit = this;
    if (!read_running_script(stream, &script, owner))
        return 0;
    stream->read_number(action_state);
    read_held_object(stream, &command_in_hand);
    read_unit_action(stream, &asked_action);
    stream->read_number(wait_ticks);
    read_wide_string(stream, &unit_name);
    return 1;
}

ByteText *ByteText::assign_called(const ByteText *other)
{
    release();
    buffer = other->buffer;
    buffer->references++;
    return this;
}

int ScriptedUnit::own_write(Stream *stream)
{
    if (!CActive::own_write(stream))
        return 0;
    if (!write_running_script(stream, script))
        return 0;
    stream->write_number(action_state);
    write_held_object(stream, &command_in_hand);
    write_unit_action(stream, &asked_action);
    stream->write_number(wait_ticks);
    stream->write_wide_text(unit_name.characters_called());
    return 1;
}

const WCHAR *WideText::characters_called()
{
    return buffer->text;
}

Stream *Stream::write_wide_text(const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write_value(this, length);
        if (length)
            write_bytes(this, text, length * sizeof(WCHAR));
    } else {
        write_value(this, 0);
    }
    return this;
}

// Slots 5, 14 and 15: its script told (handler 4) as the unit goes, and the
// objects of a level that goes let go of

void ScriptedUnit::own_release_all()
{
    command_in_hand.take_over(g_null_object_unit);
    asked_action.action = 0;
    asked_action.action_object.take_over(g_null_object_unit);
    call_script_handler(script, 4);
    CActive::own_release_all();
}

static inline MapObject *mapped(HeldCounted &object)
{
    return static_cast<MapObject *>(object.get());
}

static inline MapObject *target(HeldCounted &command)
{
    return static_cast<MapObject *>(
        static_cast<UnitCommand *>(command.get())->target());
}

void ScriptedUnit::own_leave_level(Level *level)
{
    CActive::own_leave_level(level);
    if (command_in_hand.get() && target(command_in_hand)
        && target(command_in_hand)->player_part()
        && target(command_in_hand)->player_part()->get_level() == level)
        command_in_hand.take_over(g_null_object_unit);
    if (asked_action.action_object.get() && mapped(asked_action.action_object)->player_part()
        && mapped(asked_action.action_object)->player_part()->get_level() == level) {
        asked_action.action = 0;
        asked_action.action_object.take_over(g_null_object_unit);
    }
    call_script_handler(script, 4);
}

// Slot 360: given to another player; its script's event 7
void ScriptedUnit::own_change_player(PlayerPart *player, int b)
{
    CActive::own_change_player(player, b);
    call_script_event(7);
}

// Slot 346: a command given
int ScriptedUnit::own_give_command(UnitCommand *command)
{
    if (!ignores_commands())
        carry_out_command(command);
    return 1;
}

int ScriptedUnit::ignores_commands()
{
    return influences & 0x11;
}

// Slot 347: whether it's carrying a command out
int ScriptedUnit::own_has_command_in_hand()
{
    return command_in_hand.is_other(0);
}

// The commands of types 5 to 0x8a are the script's: its handler of the
// type is called with the command's parameters. One it has no handler for
// is done at once.
void ScriptedUnit::carry_out_command(UnitCommand *command)
{
    if (!command || command->type < 5 || command->type > 0x8a)
        return;
    command_in_hand.hold(command);
    CommandType *entry = command_type_of(command->type);
    if (!entry)
        return;
    int taken;
    switch (entry->target_kind) {
    case 0:
        taken = call_script_handler(script, command->type);
        break;
    case 1:
        taken = call_script_handler_with(script, command->type, (signed char)command->parameters[0]);
        set_changed();
        break;
    case 2:
        taken = call_script_handler_with(script, command->type, command->parameters[0]);
        set_changed();
        break;
    case 3:
        taken = call_script_handler_with(script, command->type,
                                         ADDRESS_WORD(holder(command->target_object)->get()));
        break;
    case 4:
        taken = call_script_handler_with_three(script, command->type, command->parameters[0],
                                               command->parameters[1], command->parameters[2]);
        break;
    case 5:
        taken = call_script_handler_with_five(script, command->type, command->parameters[0],
                                              command->parameters[1], command->parameters[2],
                                              command->parameters[3],
                                              command->entry);
        break;
    case 6:
        taken = call_script_handler_with_six(script, command->type, command->parameters[0],
                                             command->parameters[1], command->parameters[2],
                                             command->parameters[3],
                                             command->parameters[4], command->parameters[5]);
        break;
    default:
        taken = 0;
    }
    if (!taken) {
        CActive::end_command(static_cast<UnitCommand *>(command_in_hand.get()), 0);
        command_in_hand.take_over(g_null_object_unit);
    }
}

// Slot 79: the command done, and the next taken
void ScriptedUnit::own_command_done(int a)
{
    CActive::end_command(static_cast<UnitCommand *>(command_in_hand.get()), a);
    command_in_hand.take_over(g_null_object_unit);
}

// The script: another, by its file's id, if it's one for the unit. The old
// one is told (handler 4) and let go of, the new one started (handler 3).
int ScriptedUnit::change_script(GUID id)
{
    if (!is_same_id(id, g_no_guid)) {
        if (script && is_same_id(id, script->get_script_id()))
            return 1;
        if (is_script_for_unit(this, id)) {
            if (script) {
                call_script_handler(script, 4);
                if (script)
                    script->deleting_destructor(1);
            }
            ScriptReference script;
            script.construct();
            script.take_over(load_script_by_id(id));
            this->script = 0;
            set_light_mode(0);
            if (script.is_other(0)) {
                ScriptOwner owner;
                owner.unit = this;
                this->script = start_script_copy(script.get_script(), owner);
                call_script_handler(this->script, 3);
            }
            stop_action();
            script.destruct();
            return 1;
        }
    }
    return 0;
}

GUID RunningScript::get_script_id()
{
    return script.loaded->script_id;
}

void ScriptedUnit::script_id_of(GUID *id)
{
    if (script)
        *id = script->get_script_id();
    else
        *id = g_no_guid;
}

// A handler slot's texts, value and flags, none while it has no function

const WCHAR *RunningScript::handler_state_text(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->present_state_text(slot, variables());
    return g_empty_wide_text;
}

const WCHAR *RunningScript::handler_second_name(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->handler_second_name(slot);
    return g_empty_wide_text;
}

int RunningScript::handler_key(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->handler_key(slot);
    return 0;
}

int RunningScript::handler_flag_0(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->get_handler_flags(slot) & 1;
    return 0;
}

int RunningScript::handler_flag_1(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->get_handler_flags(slot) & 2;
    return 0;
}

const WCHAR *RunningScript::handler_description(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->handler_description(slot);
    return g_empty_wide_text;
}

int ScriptedUnit::own_command_name(int slot, WideText *out)
{
    const WCHAR *text = script->handler_state_text(slot);
    if (text && *text) {
        out->assign_called(text);
        return 1;
    }
    return 0;
}

WideText *WideText::assign_called(const WCHAR *text)
{
    assign(text);
    return this;
}

// The base's slots 82 to 95

int PlayerPart::get_colour()
{
    return player->colour;
}

int ScriptedUnit::own_get_player_colour()
{
    return player_part()->get_colour();
}

int PlayerPart::sees_cell(int x, int y, int z)
{
    return g_unseen_cells[z][y >> 2][x >> 2] & player->player_bit;
}

int ScriptedUnit::own_is_tile_unexplored(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return player_part()->sees_cell(x, y, z);
}

int ScriptedUnit::own_has_resources_at(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->sees_cell(x, y, z) || z)
        return 0;
    return resources_at(x, y) > 0;
}

int ScriptedUnit::own_resources_seen_at(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->sees_cell(x, y, z) || z)
        return 0;
    return resources_at(x, y);
}

int ScriptedUnit::own_has_load_at(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->sees_cell(x, y, z))
        return 0;
    HeldCounted object;
    object.construct();
    first_object_on(x, y, z, &object.object);
    if (object.is_other(0) && IS_A(object.get(), OBJECT_SCENERY)
        && static_cast<PlacedObject *>(object.get())->is_load()
        && static_cast<PlacedObject *>(object.get())
               ->is_seen_by(player_part()->get_player_bit())) {
        object.destruct();
        return 1;
    }
    object.destruct();
    return 0;
}

WORD PlayerPart::get_player_bit()
{
    return player->player_bit;
}

int MapObject::is_load()
{
    return entry_values[21] & 0x20;
}

int ScriptedUnit::own_is_object_enemy(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_part_enemy(object->player_part());
    return 0;
}

int PlayerPart::is_part_enemy(PlayerPart *part)
{
    if (!part)
        return 0;
    return player->enemies & part->player->player_bit;
}

int ScriptedUnit::own_is_object_neutral(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_part_neutral(object->player_part());
    return 0;
}

int PlayerPart::is_part_neutral(PlayerPart *part)
{
    if (!part)
        return 0;
    return player->neutrals & part->player->player_bit;
}

int ScriptedUnit::own_is_object_friend(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_part_friend(object->player_part());
    return 0;
}

int PlayerPart::is_part_friend(PlayerPart *part)
{
    if (!part)
        return 0;
    return friends & part->player->player_bit;
}

int ScriptedUnit::own_is_object_seen(PlacedObject *object)
{
    if (object)
        return object->is_seen_by(player_part()->get_player_bit());
    return 0;
}

int Level::left_edge()
{
    return edges.left;
}

int Level::top_edge()
{
    return edges.top;
}

int Level::right_edge()
{
    return edges.right;
}

int Level::bottom_edge()
{
    return edges.bottom;
}

int Level::get_border()
{
    return border;
}

int ScriptedUnit::own_level_left()
{
    return player_part()->get_level()->left_edge()
        + player_part()->get_level()->get_border() + 1;
}

int ScriptedUnit::own_level_top()
{
    return player_part()->get_level()->top_edge()
        + player_part()->get_level()->get_border() + 1;
}

int ScriptedUnit::own_level_right()
{
    return player_part()->get_level()->right_edge()
        - player_part()->get_level()->get_border() - 1;
}

int ScriptedUnit::own_level_bottom()
{
    return player_part()->get_level()->bottom_edge()
        - player_part()->get_level()->get_border() - 1;
}

int ScriptedUnit::own_distance_to(int x, int y)
{
    return about_distance(size_of_length((high_byte(position.x)) - x),
                          size_of_length((high_byte(position.y)) - y));
}

// The base's small ones the natives call

void MapObject::copy_position(Position *position)
{
    position->x = this->position.x;
    position->y = this->position.y;
    position->z = this->position.z;
}

int MapObject::is_teleport()
{
    return entry_values[31] == 0x10;
}

int MapObject::is_tunnel_entrance()
{
    return entry_values[31] == 0x19;
}

int MapObject::is_recycle_centre()
{
    return entry_values[31] == 0x1e;
}

int PlayerPart::get_player_number()
{
    return player_number;
}

int CActive::flies_called()
{
    return flies();
}

int Building::get_building_kind()
{
    return building_kind;
}

BYTE *MapObject::get_heading()
{
    return &heading;
}
