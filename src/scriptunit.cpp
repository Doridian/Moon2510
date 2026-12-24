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
extern "C" CommandType *__stdcall FUN_00458a60(int type);

// Whether two ids are the same
extern "C" int __stdcall FUN_005360c0(const GUID &a, const GUID &b)
{
    return !memcmp(&a, &b, sizeof a);
}

// A held object written
extern "C" void __stdcall FUN_006ce790(Stream *stream, Type_00537590 *object);

// The resources in a tile
extern "C" int __stdcall FUN_00536900(int x, int y)
{
    return g_resources[y][x];
}

// The counted references out of line

int CountedObject::add_reference()
{
    return ++references;
}

Type_00537590 *Type_00537590::take_over(CountedObject *object)
{
    if (this->object)
        this->object->release_reference();
    this->object = object;
    return this;
}

Type_00537590 *Type_00537590::hold(CountedObject *object)
{
    CountedObject *old = this->object;
    this->object = object;
    if (object)
        object->add_reference();
    if (old)
        old->release_reference();
    return this;
}

int Type_00537590::FUN_005375f0(CountedObject *object)
{
    return this->object != object;
}

CountedObject **Type_00537590::FUN_00537680()
{
    if (object)
        object->release_reference();
    object = 0;
    return &object;
}

// A held object read (0x535da0's kind of reference)
extern "C" Stream *__stdcall FUN_00537610(Stream *stream, Type_00537590 *object)
{
    return stream->read_object(object->FUN_00537680());
}

// The same for a script's reference

void Type_006ce730::destruct()
{
    if (loaded)
        loaded->release_reference();
}

Type_006ce730 *Type_006ce730::FUN_00537560(LoadedScript *script)
{
    if (loaded)
        loaded->release_reference();
    loaded = script;
    return this;
}

Type_00751cf0 *Class_00751cf0::FUN_005376a0(int index)
{
    return &elements[index];
}

// A length's size, and the distance of two: the larger and half the smaller
extern "C" int __stdcall FUN_00537630(const int &value)
{
    return value < 0 ? -value : value;
}

extern "C" int __stdcall FUN_00537650(const int &a, const int &b)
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
extern "C" Stream *__stdcall FUN_005353a0(Stream *stream, UnitAction *action)
{
    read_value(stream, action->action);
    read_value(stream, action->field_2);
    read_value(stream, action->field_4);
    read_value(stream, action->field_6);
    read_value(stream, action->field_8);
    read_value(stream, action->field_a);
    read_value(stream, action->field_c);
    read_value(stream, action->field_e);
    stream->read_object(action->action_object.FUN_00537680());
    return stream;
}

extern "C" Stream *__stdcall FUN_00535550(Stream *stream, UnitAction *action)
{
    write_value(stream, action->action);
    write_value(stream, action->field_2);
    write_value(stream, action->field_4);
    write_value(stream, action->field_6);
    write_value(stream, action->field_8);
    write_value(stream, action->field_a);
    write_value(stream, action->field_c);
    write_value(stream, action->field_e);
    stream->write_object(action->action_object.get());
    return stream;
}

void ScriptedUnit::set_action_state(int state)
{
    action_state = state;
    if (FUN_00535be0())
        FUN_00535c60();
}

int ScriptedUnit::FUN_00535c00()
{
    switch (get_state()) {
    case 0:
        return 1;
    case 1:
        if (field_114 > 0) {
            --field_114;
            return 1;
        }
        set_done(1);
        set_action_state(0);
        return 1;
    default:
        return 0;
    }
}

// Slot 365: action 1 taken up, in state 0 or 1
void ScriptedUnit::FUN_00535c60()
{
    switch (FUN_00535c90()) {
    case 1: {
        int state = get_state();
        if (state >= 0 && state <= 1)
            FUN_00535ca0();
        break;
    }
    }
}

void ScriptedUnit::FUN_00535ca0()
{
    UnitAction action;
    action.construct();
    FUN_00535cf0(&action);
    field_114 = action.field_e;
    set_done(0);
    set_state(1);
    action.destruct();
}

void ScriptedUnit::FUN_00535cf0(UnitAction *out)
{
    out->action = asked_action.action;
    out->field_2 = asked_action.field_2;
    out->field_4 = asked_action.field_4;
    out->field_6 = asked_action.field_6;
    out->field_8 = asked_action.field_8;
    out->field_a = asked_action.field_a;
    out->field_c = asked_action.field_c;
    out->field_e = asked_action.field_e;
    out->action_object.assign(asked_action.action_object.object);
    asked_action.action = 0;
    asked_action.action_object.take(DAT_00736198);
}

// Slot 366: the action and the command let go of
void ScriptedUnit::FUN_00535dd0()
{
    FUN_0040c3d0();
    field_fc.take_over(DAT_00736198);
    asked_action.action = 0;
    asked_action.action_object.take_over(DAT_00736198);
    set_changed();
}

// An action with an object
void ScriptedUnit::FUN_00535e80(WORD action, CountedObject *object)
{
    asked_action.action = action;
    asked_action.action_object.hold(object);
    FUN_00535db0();
}

// An action with an object and one word
void ScriptedUnit::FUN_00535eb0(WORD action, CountedObject *object, WORD e)
{
    asked_action.action = action;
    asked_action.action_object.hold(object);
    asked_action.field_e = e;
    FUN_00535db0();
}

// Slot 367: the bit that says it's waiting
void ScriptedUnit::set_done(int done)
{
    if (done)
        FUN_00536640(0x800000, 0);
    else
        FUN_00536640(0x800000, 1);
}

void ScriptedUnit::FUN_00536640(DWORD bits, int on)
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
    field_fc.construct();
    asked_action.construct();
    field_118.construct();
    set_vftable(this, &vftable);
    script = 0;
    action_state = 0;
    field_114 = 0;
    asked_action.action = 0;
    return this;
}

ScriptedUnit *ScriptedUnit::FUN_005351e0(unsigned flags)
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
        script->FUN_00535280(1);
        script = 0;
    }
    field_118.FUN_0051a310();
    asked_action.destruct();
    field_fc.destruct();
    CActive::destruct();
}

RunningScript *RunningScript::FUN_00535280(unsigned flags)
{
    FUN_006ce200();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ScriptedUnit::FUN_005352b0(Stream *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    Type_006ce670_0 owner;
    owner.unit = this;
    if (!FUN_006ce550(stream, &script, owner))
        return 0;
    stream->FUN_00458b80(action_state);
    FUN_00537610(stream, &field_fc);
    FUN_005353a0(stream, &asked_action);
    stream->FUN_00458b80(field_114);
    read_wide_string(stream, &field_118);
    return 1;
}

ByteText *ByteText::FUN_00535370(const ByteText *other)
{
    release();
    buffer = other->buffer;
    buffer->references++;
    return this;
}

int ScriptedUnit::FUN_00535440(Stream *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!FUN_006ce5e0(stream, script))
        return 0;
    stream->FUN_00458bf0(action_state);
    FUN_006ce790(stream, &field_fc);
    FUN_00535550(stream, &asked_action);
    stream->FUN_00458bf0(field_114);
    stream->FUN_005354e0(field_118.FUN_005354d0());
    return 1;
}

const WCHAR *WideText::FUN_005354d0()
{
    return buffer->text;
}

Stream *Stream::FUN_005354e0(const WCHAR *text)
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

void ScriptedUnit::FUN_00535700()
{
    field_fc.take_over(DAT_00736198);
    asked_action.action = 0;
    asked_action.action_object.take_over(DAT_00736198);
    call_script_handler(script, 4);
    FUN_0040c3d0();
}

static inline MapObject *mapped(Type_00537590 &object)
{
    return static_cast<MapObject *>(object.get());
}

static inline MapObject *target(Type_00537590 &command)
{
    return static_cast<MapObject *>(
        static_cast<UnitCommand *>(command.get())->target());
}

void ScriptedUnit::FUN_00535750(Level *level)
{
    FUN_0040c510(level);
    if (field_fc.get() && target(field_fc)
        && target(field_fc)->player_part()
        && target(field_fc)->player_part()->get_level() == level)
        field_fc.take_over(DAT_00736198);
    if (asked_action.action_object.get() && mapped(asked_action.action_object)->player_part()
        && mapped(asked_action.action_object)->player_part()->get_level() == level) {
        asked_action.action = 0;
        asked_action.action_object.take_over(DAT_00736198);
    }
    call_script_handler(script, 4);
}

// Slot 360: given to another player; its script's event 7
void ScriptedUnit::FUN_00535850(PlayerPart *player, int b)
{
    FUN_00410030(player, b);
    FUN_00535960(7);
}

// Slot 346: a command given
int ScriptedUnit::FUN_00535910(UnitCommand *command)
{
    if (!FUN_00535940())
        FUN_005359e0(command);
    return 1;
}

int ScriptedUnit::FUN_00535940()
{
    return field_c3 & 0x11;
}

// Slot 347: whether it's carrying a command out
int ScriptedUnit::FUN_00535950()
{
    return field_fc.FUN_005375f0(0);
}

// The commands of types 5 to 0x8a are the script's: its handler of the
// type is called with the command's parameters. One it has no handler for
// is done at once.
void ScriptedUnit::FUN_005359e0(UnitCommand *command)
{
    if (!command || command->type < 5 || command->type > 0x8a)
        return;
    field_fc.hold(command);
    CommandType *entry = FUN_00458a60(command->type);
    if (!entry)
        return;
    int taken;
    switch (entry->field_6) {
    case 0:
        taken = call_script_handler(script, command->type);
        break;
    case 1:
        taken = FUN_006ce280(script, command->type, (signed char)command->parameters[0]);
        set_changed();
        break;
    case 2:
        taken = FUN_006ce280(script, command->type, command->parameters[0]);
        set_changed();
        break;
    case 3:
        taken = FUN_006ce280(script, command->type, ADDRESS_WORD(holder(command->target_object)->get()));
        break;
    case 4:
        taken = FUN_006ce2c0(script, command->type, command->parameters[0],
                             command->parameters[1], command->parameters[2]);
        break;
    case 5:
        taken = FUN_006ce300(script, command->type, command->parameters[0],
                             command->parameters[1], command->parameters[2], command->parameters[3],
                             command->field_1c);
        break;
    case 6:
        taken = FUN_006ce350(script, command->type, command->parameters[0],
                             command->parameters[1], command->parameters[2], command->parameters[3],
                             command->parameters[4], command->parameters[5]);
        break;
    default:
        taken = 0;
    }
    if (!taken) {
        CActive::end_command(static_cast<UnitCommand *>(field_fc.get()), 0);
        field_fc.take_over(DAT_00736198);
    }
}

// Slot 79: the command done, and the next taken
void ScriptedUnit::FUN_005366e0(int a)
{
    CActive::end_command(static_cast<UnitCommand *>(field_fc.get()), a);
    field_fc.take_over(DAT_00736198);
}

// The script: another, by its file's id, if it's one for the unit. The old
// one is told (handler 4) and let go of, the new one started (handler 3).
int ScriptedUnit::FUN_00535fa0(GUID id)
{
    if (!FUN_005360c0(id, g_no_guid)) {
        if (script && FUN_005360c0(id, script->FUN_005360e0()))
            return 1;
        if (FUN_00476460(this, id)) {
            if (script) {
                call_script_handler(script, 4);
                if (script)
                    script->FUN_00535280(1);
            }
            Type_006ce730 script;
            script.construct();
            script.FUN_00537560(load_script_by_id(id));
            this->script = 0;
            FUN_00410bf0(0);
            if (script.FUN_005375f0(0)) {
                Type_006ce670_0 owner;
                owner.unit = this;
                this->script = start_script_copy(script.FUN_004a5110(), owner);
                call_script_handler(this->script, 3);
            }
            FUN_00535dd0();
            script.destruct();
            return 1;
        }
    }
    return 0;
}

GUID RunningScript::FUN_005360e0()
{
    return script.loaded->field_c8;
}

void ScriptedUnit::FUN_00536110(GUID *id)
{
    if (script)
        *id = script->FUN_005360e0();
    else
        *id = g_no_guid;
}

// A handler slot's texts, value and flags, none while it has no function

const WCHAR *RunningScript::FUN_00536230(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfa00(slot, variables());
    return g_empty_wide_text;
}

const WCHAR *RunningScript::FUN_00536270(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfb20(slot);
    return g_empty_wide_text;
}

int RunningScript::FUN_005362b0(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfba0(slot);
    return 0;
}

int RunningScript::FUN_005362f0(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfbd0(slot) & 1;
    return 0;
}

int RunningScript::FUN_00536330(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfbd0(slot) & 2;
    return 0;
}

const WCHAR *RunningScript::FUN_00536370(int slot)
{
    if (script.loaded->has(slot))
        return script.loaded->FUN_006cfb60(slot);
    return g_empty_wide_text;
}

int ScriptedUnit::FUN_00536560(int slot, WideText *out)
{
    const WCHAR *text = script->FUN_00536230(slot);
    if (text && *text) {
        out->FUN_005365a0(text);
        return 1;
    }
    return 0;
}

WideText *WideText::FUN_005365a0(const WCHAR *text)
{
    assign(text);
    return this;
}

// The base's slots 82 to 95

int PlayerPart::FUN_005367a0()
{
    return player->colour;
}

int ScriptedUnit::FUN_00536790()
{
    return player_part()->FUN_005367a0();
}

int PlayerPart::FUN_00536830(int x, int y, int z)
{
    return DAT_00767f70[z][y >> 2][x >> 2] & player->player_bit;
}

int ScriptedUnit::FUN_005367e0(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return player_part()->FUN_00536830(x, y, z);
}

int ScriptedUnit::FUN_005368a0(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->FUN_00536830(x, y, z) || z)
        return 0;
    return FUN_00536900(x, y) > 0;
}

int ScriptedUnit::FUN_00536950(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->FUN_00536830(x, y, z) || z)
        return 0;
    return FUN_00536900(x, y);
}

int ScriptedUnit::FUN_005369e0(int x, int y, int z)
{
    if (!is_in_level(x, y, z) || player_part()->FUN_00536830(x, y, z))
        return 0;
    Type_00537590 object;
    object.construct();
    FUN_00549010(x, y, z, &object.object);
    if (object.FUN_005375f0(0) && (object.get()->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY
        && static_cast<PlacedObject *>(object.get())->FUN_00536ae0()
        && static_cast<PlacedObject *>(object.get())
               ->FUN_0054b6c0(player_part()->FUN_00536ad0())) {
        object.destruct();
        return 1;
    }
    object.destruct();
    return 0;
}

WORD PlayerPart::FUN_00536ad0()
{
    return player->player_bit;
}

int MapObject::FUN_00536ae0()
{
    return entry_values[21] & 0x20;
}

int ScriptedUnit::FUN_00536af0(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->FUN_00536b40(object->player_part());
    return 0;
}

int PlayerPart::FUN_00536b40(PlayerPart *part)
{
    if (!part)
        return 0;
    return player->field_48 & part->player->player_bit;
}

int ScriptedUnit::FUN_00536b70(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->FUN_00536bc0(object->player_part());
    return 0;
}

int PlayerPart::FUN_00536bc0(PlayerPart *part)
{
    if (!part)
        return 0;
    return player->field_46 & part->player->player_bit;
}

int ScriptedUnit::FUN_00536bf0(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->FUN_00536c40(object->player_part());
    return 0;
}

int PlayerPart::FUN_00536c40(PlayerPart *part)
{
    if (!part)
        return 0;
    return friends & part->player->player_bit;
}

int ScriptedUnit::FUN_00536c70(PlacedObject *object)
{
    if (object)
        return object->FUN_0054b6c0(player_part()->FUN_00536ad0());
    return 0;
}

int Level::FUN_00536cf0()
{
    return edges.left;
}

int Level::FUN_00536d50()
{
    return edges.top;
}

int Level::FUN_00536da0()
{
    return edges.right;
}

int Level::FUN_00536df0()
{
    return edges.bottom;
}

int Level::FUN_00536d00()
{
    return border;
}

int ScriptedUnit::FUN_00536cb0()
{
    return player_part()->get_level()->FUN_00536cf0()
        + player_part()->get_level()->FUN_00536d00() + 1;
}

int ScriptedUnit::FUN_00536d10()
{
    return player_part()->get_level()->FUN_00536d50()
        + player_part()->get_level()->FUN_00536d00() + 1;
}

int ScriptedUnit::FUN_00536d60()
{
    return player_part()->get_level()->FUN_00536da0()
        - player_part()->get_level()->FUN_00536d00() - 1;
}

int ScriptedUnit::FUN_00536db0()
{
    return player_part()->get_level()->FUN_00536df0()
        - player_part()->get_level()->FUN_00536d00() - 1;
}

int ScriptedUnit::FUN_00536e30(int x, int y)
{
    return FUN_00537650(FUN_00537630((high_byte(position.x)) - x),
                        FUN_00537630((high_byte(position.y)) - y));
}

// The base's small ones the natives call

void MapObject::FUN_00536f20(Position *position)
{
    position->x = this->position.x;
    position->y = this->position.y;
    position->z = this->position.z;
}

int MapObject::FUN_00536f50()
{
    return entry_values[31] == 0x10;
}

int MapObject::FUN_00536f60()
{
    return entry_values[31] == 0x19;
}

int MapObject::LS_00537a50()
{
    return entry_values[31] == 0x1e;
}

int PlayerPart::FUN_005371e0()
{
    return player_number;
}

int CActive::FUN_00537280()
{
    return flies();
}

int Building::FUN_005374f0()
{
    return building_kind;
}

BYTE *MapObject::get_heading()
{
    return &heading;
}
