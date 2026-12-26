// The units with a list of others (UnitList, src/unit.h): what's asked
// of all of them at once, their places, and what the script natives ask of
// the list through the base's slots.
#include <windows.h>
#include <string.h>
#include "address.h"
#include "vehicle.h"
#include "unitbase.h"
#include "array.h"
#include "player.h"
#include "part.h"
#include "ai.h"
#include "command.h"
#include "script.h"
#include "index.h"
#include "serial.h"
#include "building.h"
#include "lists.h"
#include "resize.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "vehiclebits.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

// The null object the lists store in a slot they clear: 0, in .rdata
static CountedObject *const g_null_object_unit_list = 0;

// The ids of the lists' own two scripts
extern "C" const GUID g_group_script_id;
extern "C" const GUID g_ai_group_script_id;

// A script told (handler 0) and its block given back
static __forceinline void end_script(RunningScript *script)
{
    if (script) {
        script->end();
        deallocate(script);
    }
}

// What slowest_speeds gives, kept until the next
extern "C" int g_slowest_speeds[7];

// What's known of a command's type (src/command.cpp)
extern "C" CommandType *__stdcall command_type_of(int type);

// The list's elements: a unit, held, and its place

UnitListEntry *UnitListEntry::copy(const UnitListEntry *other)
{
    *this = *other;
    return this;
}

// MFC's DestructElements for them: each one's unit let go of
inline void destruct_elements(UnitListEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->~UnitListEntry();
}

// The same, where the game calls the holder's destructor out of line, which
// is the element's
static __forceinline void destroy(UnitListEntry *elements, int count)
{
    for (; count; count--, elements++)
        ((ArrayElement *)elements)->deleting_destructor(0);
}

// MFC's RemoveAt with a count of one
static __forceinline void remove_at(UnitListEntryArray *array, int index)
{
    int move = array->count - (index + 1);
    destruct_elements(&array->elements[index], 1);
    if (move)
        memcpy((void *)&array->elements[index], (void *)&array->elements[index + 1],
               move * sizeof *array->elements);
    array->count--;
}

__forceinline void UnitListEntryArray::add(const UnitListEntry &element)
{
    int index = count;
    set_size(index + 1, -1, 1);
    elements[index].copy(&element);
}

void UnitListEntryArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

UnitListEntryArray *UnitListEntryArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &UnitListEntryArrayInUse::vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int UnitListEntryArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        destroy(elements, this->count);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; ++i) {
        UnitListEntry element;
        stream->read_object((CountedObject **)&element.listed_unit);
        if (!element.place_offset.read_out_of_line(stream))
            stream->status = 2;
        read_value(stream, element.occupant_here);
        read_value(stream, element.occupant_ahead);
        read_value(stream, element.state_bits);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int UnitListEntryArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; ++i) {
        UnitListEntry *element = &elements[i];
        stream->write_object(element->listed_unit);
        if (!((Position *)&element->place_offset)->write(stream))
            stream->status = 2;
        write_value(stream, element->occupant_here);
        write_value(stream, element->occupant_ahead);
        write_value(stream, element->state_bits);
    }
    return 1;
}

// Made and let go of

UnitList *UnitList::construct()
{
    CActive::construct();
    set_vftable(&units, &UnitListEntryArray::vftable);
    units.elements = 0;
    units.grow_by = 0;
    units.room = 0;
    units.count = 0;
    list_command = 0;
    first_unit_route = 0;
    first_x = first_y = first_layer = sent_x = sent_y = sent_layer = 0;
    script = 0;
    set_vftable(this, &vftable);
    native_flags = 8;
    given_index = -1;
    list_number = -1;
    return this;
}

UnitList *UnitList::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void UnitList::destruct()
{
    set_vftable(this, &vftable);
    while (units.size())
        let_go_of_unit(units[0].listed_unit, 1, 0, 0);
    CActive::own_release_all();
    if (script) {
        call_script_handler(script, 4);
        end_script(script);
        script = 0;
    }
    let_go(list_command);
    set_vftable(&units, &UnitListEntryArrayInUse::vftable);
    if (units.elements) {
        destruct_elements(units.elements, units.size());
        deallocate(units.elements);
        units.elements = 0;
    }
    set_vftable(&units, &ArrayRoot::vftable);
    CActive::destruct();
}

int UnitList::own_read(Stream *stream)
{
    if (!CActive::own_read(stream))
        return 0;
    ScriptOwner owner;
    owner.unit = this;
    if (!read_running_script(stream, &script, owner))
        return 0;
    if (!units.read(stream))
        stream->status = 2;
    read_value(stream, given_index);
    read_value(stream, first_unit_route);
    read_value(stream, first_x);
    read_value(stream, first_y);
    read_value(stream, first_layer);
    read_value(stream, sent_x);
    read_value(stream, sent_y);
    read_value(stream, sent_layer);
    read_value(stream, native_flags);
    let_go(list_command);
    list_command = 0;
    stream->read_object((CountedObject **)&list_command);
    read_value(stream, speeds[0]);
    read_value(stream, speeds[1]);
    read_value(stream, speeds[2]);
    read_value(stream, speeds[3]);
    read_value(stream, speeds[4]);
    read_value(stream, speeds[5]);
    read_value(stream, speeds[6]);
    read_value(stream, list_number);
    return 1;
}

int UnitList::own_write(Stream *stream)
{
    if (!CActive::own_write(stream))
        return 0;
    if (!write_running_script(stream, script))
        return 0;
    if (!units.write(stream))
        stream->status = 2;
    write_value(stream, given_index);
    write_value(stream, first_unit_route);
    write_value(stream, first_x);
    write_value(stream, first_y);
    write_value(stream, first_layer);
    write_value(stream, sent_x);
    write_value(stream, sent_y);
    write_value(stream, sent_layer);
    write_value(stream, native_flags);
    stream->write_object(list_command);
    write_value(stream, speeds[0]);
    write_value(stream, speeds[1]);
    write_value(stream, speeds[2]);
    write_value(stream, speeds[3]);
    write_value(stream, speeds[4]);
    write_value(stream, speeds[5]);
    write_value(stream, speeds[6]);
    write_value(stream, list_number);
    return 1;
}

int UnitList::make_numbered(int entry, int number)
{
    if (!own_make_from_entry(entry))
        return 0;
    native_flags = 8;
    list_number = number;
    join_numbered_objects();
    return 1;
}

void UnitList::make_again(int entry, int number)
{
    if (entry != (int)entry_id) {
        if (own_make_from_entry(entry))
            list_number = number;
    } else {
        list_number = number;
    }
}

void UnitList::start_own_script(int which)
{
    LoadedScript *script;
    if (which)
        script = load_script_by_id(g_ai_group_script_id);
    else
        script = load_script_by_id(g_group_script_id);
    this->script = 0;
    if (script) {
        ScriptOwner owner;
        owner.unit = this;
        this->script = start_script_copy(script, owner);
        call_script_handler(this->script, 3);
        script->release_reference();
    }
}

// The script: another, by its file's id, if it's one for the list. The old
// one is told (handler 4) and let go of, the new one started (handler 3).

static __forceinline int same_id(const GUID &a, const GUID &b)
{
    return !memcmp(&a, &b, sizeof a);
}

static __forceinline GUID id_of(RunningScript *script)
{
    return script->script.loaded->script_id;
}

int UnitList::change_script(GUID id)
{
    if (!same_id(id, g_no_guid)) {
        if (script && same_id(id, id_of(script)))
            return 1;
        if (is_script_for_unit(this, id)) {
            if (script) {
                call_script_handler(script, 4);
                end_script(script);
            }
            LoadedScript *script = load_script_by_id(id);
            this->script = 0;
            if (script) {
                ScriptOwner owner;
                owner.unit = this;
                this->script = start_script_copy(script, owner);
                call_script_handler(this->script, 3);
            }
            set_changed();
            if (script)
                script->release_reference();
            return 1;
        }
    }
    return 0;
}

void UnitList::get_script_id(GUID *id)
{
    if (script)
        *id = script->script.loaded->script_id;
    else
        *id = g_no_guid;
}

void UnitList::own_release_all()
{
    RunningScript *script = this->script;
    if (script) {
        script->end();
        deallocate(script);
        this->script = 0;
    }
    CActive::own_release_all();
}

// As a level goes: its units there, a command for something there, and the
// script's told
void UnitList::own_leave_level(Level *level)
{
    CActive::own_leave_level(level);
    int count = units.count;
    for (int i = 0; i < count;) {
        if (units.elements[i].listed_unit
            && units.elements[i].listed_unit->player_part()->get_level() == level) {
            let_go_of_unit(units.elements[i].listed_unit, 1, 0, 0);
            --count;
        } else {
            ++i;
        }
    }
    if (list_command && list_command->target_object
        && ((MapObject *)list_command->target_object)->player_part()
        && ((MapObject *)list_command->target_object)->player_part()->get_level() == level)
        clear(list_command, g_null_object_unit_list);
    if (script)
        call_script_handler(script, 4);
}

// Given to another player, with its units: taken out of the one's lists and
// put in the other's
void UnitList::own_change_player(PlayerPart *part, int given)
{
    int i;
    player_part()->remove_group(this);
    for (i = 0; i < units.size(); ++i) {
        units[i].listed_unit->own_keep_leader(0);
        units[i].listed_unit->ChangePlayer(part, given);
    }
    CActive::own_change_player(part, given);
    for (i = 0; i < units.size(); ++i)
        units[i].listed_unit->own_keep_leader(this);
    player_part()->add_group(this);
}

// The commands of types 5 to 0x8a are the script's, as a unit's are:
// whether it has a handler for it
int UnitList::own_give_command(UnitCommand *command)
{
    native_flags &= 0x7fffffff;
    if (!command || command->type < 5 || command->type > 0x8a)
        return 0;
    CountedObject *old = list_command;
    list_command = command;
    if (list_command)
        ++list_command->references;
    release(old);
    CommandType *entry = command_type_of(command->type);
    if (!entry)
        return 0;
    int taken = 0;
    if (script) {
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
            taken = call_script_handler_with(script, command->type, ADDRESS_WORD(command->target_object));
            break;
        case 4:
            taken = call_script_handler_with_three(script, command->type, command->parameters[0],
                                                   command->parameters[1], command->parameters[2]);
            break;
        case 5:
            taken = call_script_handler_with_five(script, command->type, command->parameters[0],
                                                  command->parameters[1], command->parameters[2],
                                                  command->parameters[3], command->entry);
            break;
        case 6:
            taken = call_script_handler_with_six(script, command->type, command->parameters[0],
                                                 command->parameters[1], command->parameters[2],
                                                 command->parameters[3], command->parameters[4],
                                                 command->parameters[5]);
            break;
        default:
            taken = 0;
        }
    }
    if (!taken) {
        CActive::end_command(list_command, 0);
        clear(list_command, g_null_object_unit_list);
    }
    return taken;
}

// Its messages, in the voice of its first unit, by that one's hit points: 0
// above two thirds, 1 above a third, 2

void UnitList::own_say_voice(int message)
{
    if (player_part()->get_game_interface() && units.size()) {
        WORD hp = units[0].listed_unit->GetHP();
        WORD most = units[0].listed_unit->max_hp();
        player_part()->say_for_unit(
            units[0].listed_unit->voice, message,
            hp > most * 2 / 3 ? 0 : (hp <= most / 3) + 1);
    }
}

void UnitList::own_say_voice_at(int message, const Position *position)
{
    if (player_part()->get_game_interface() && units.size()) {
        WORD hp = units[0].listed_unit->GetHP();
        WORD most = units[0].listed_unit->max_hp();
        player_part()->say_for_unit_at(
            units[0].listed_unit->voice, message, position,
            hp > most * 2 / 3 ? 0 : (hp <= most / 3) + 1);
    }
}

static __forceinline void swap(UnitListEntry &a, UnitListEntry &b)
{
    UnitListEntry old(a);
    a = b;
    b = old;
}

// Another made the first: the places from its own, and the two swapped
void UnitList::make_first(int index)
{
    if (index) {
        int x = units.elements[index].place_offset.x - units.elements[0].place_offset.x;
        int y = units.elements[index].place_offset.y - units.elements[0].place_offset.y;
        for (int i = 0; i < units.count; ++i) {
            units.elements[i].place_offset.x -= x;
            units.elements[i].place_offset.y -= y;
        }
        swap(units.elements[0], units.elements[index]);
    }
}

// A unit let go of. One that moves is only marked (if asked), unless it's
// forced; with none left in the mission's own level, the list isn't live any
// more, and its player told.
int UnitList::let_go_of_unit(CountedObject *unit, int force, int told, int mark)
{
    int i;
    if (!force && ((CActive *)unit)->IsMoving()) {
        if (mark) {
            for (i = 0; i < units.size(); ++i) {
                if (units[i].listed_unit == unit) {
                    units[i].state_bits |= 0x40;
                    return 0;
                }
            }
        }
        return 0;
    }
    position.copy(units[0].listed_unit->position);
    for (i = 0; i < units.size(); ++i) {
        if (units[i].listed_unit == unit) {
            unit->flags &= ~FLAG_IN_GROUP;
            ((CActive *)unit)->set_leader(0, 0);
            if (i == 0 && units.size() > 1) {
                make_first(1);
                remove_at(&units, 1);
            } else {
                remove_at(&units, i);
            }
            if (is_selected())
                ((CActive *)unit)->set_told(0, 1);
            break;
        }
    }
    if (!units.size() && player_part()
        && player_part()->player->control == 1) {
        flags &= ~FLAG_EXISTS;
        if (told)
            say_message_at(12, &position, 0);
    }
    return 1;
}

// A unit joins, if it doesn't move and is of the list's kind: on the
// ground (0, 1), afloat (2), flying (3 to 5). The first sets the kind.
int UnitList::add_unit(CActive *unit)
{
    if (unit->IsMoving())
        return 0;
    if (!units.count) {
        given_index = 0;
        first_x = unit->position.x;
        first_y = unit->position.y;
        first_layer = unit->position.z >> 13;
        sent_x = first_x;
        sent_y = first_y;
        sent_layer = first_layer;
    }
    if (!(native_flags & 7)) {
        switch (unit->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) {
        case 0:
        case 1:
            native_flags = native_flags & ~7 | 2;
            break;
        case 2:
            native_flags = native_flags & ~7 | 4;
            break;
        case 3:
        case 4:
        case 5:
            native_flags = native_flags & ~7 | 1;
            break;
        }
    }
    switch (unit->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) {
    case 0:
    case 1:
        if (!(native_flags & 2))
            return 0;
        break;
    case 2:
        if (!(native_flags & 4))
            return 0;
        break;
    case 3:
    case 4:
    case 5:
        if (!(native_flags & 1))
            return 0;
        break;
    }
    {
        UnitListEntry added;
        added.listed_unit = unit;
        if (unit)
            ++unit->references;
        added.state_bits = 0;
        units.add(added);
        UnitListEntry *first = units.elements;
        UnitListEntry *last = &first[units.count - 1];
        CountedObject *old = last->listed_unit;
        last->listed_unit = unit;
        if (unit)
            ++unit->references;
        release(old);
        last->place_offset.x =
            (last->listed_unit->position.x - first->listed_unit->position.x) >> 8;
        last->place_offset.y =
            (last->listed_unit->position.y - first->listed_unit->position.y) >> 8;
        last->place_offset.z = 0;
        last->occupant_here = 0;
        last->occupant_ahead = 0;
        last->state_bits = 0;
        unit->flags |= FLAG_IN_GROUP;
        ((Vehicle *)unit)->kept_way = 0;
        find_slowest_speeds();
        if (hides_friends() || jams_enemies() || has_radar()) {
            if (!unit->player_part()->get_ai()->is_idle()) {
                set_light_mode(2);
                for (int i = 0; i < units.count; ++i)
                    units.elements[i].listed_unit->change_light_mode(2);
            }
        }
    }
    return 1;
}

static __forceinline DWORD least(const DWORD &a, const DWORD &b)
{
    return a < b ? a : b;
}

// The slowest speeds, by the kinds of ground
void UnitList::find_slowest_speeds()
{
    speeds[0] = 0;
    speeds[1] = 0;
    speeds[2] = 0;
    speeds[3] = 0;
    speeds[4] = 0;
    speeds[5] = 0;
    speeds[6] = 0;
    if (units.size()) {
        speeds[0] = units[0].listed_unit->entry_values[VALUE_SPEEDS];
        speeds[1] = units[0].listed_unit->entry_values[VALUE_SPEED_1];
        speeds[2] = units[0].listed_unit->entry_values[VALUE_SPEED_2];
        speeds[3] = units[0].listed_unit->entry_values[VALUE_SPEED_3];
        speeds[4] = units[0].listed_unit->entry_values[VALUE_SPEED_ON_WATER];
        speeds[5] = units[0].listed_unit->entry_values[VALUE_SPEED_ON_WATER_2];
        speeds[6] = units[0].listed_unit->entry_values[VALUE_SPEED_IN_AIR];
    }
    for (int i = 1; i < units.size(); ++i) {
        speeds[0] = least(speeds[0], units[i].listed_unit->entry_values[VALUE_SPEEDS]);
        speeds[1] = least(speeds[1], units[i].listed_unit->entry_values[VALUE_SPEED_1]);
        speeds[2] = least(speeds[2], units[i].listed_unit->entry_values[VALUE_SPEED_2]);
        speeds[3] = least(speeds[3], units[i].listed_unit->entry_values[VALUE_SPEED_3]);
        speeds[4] = least(speeds[4], units[i].listed_unit->entry_values[VALUE_SPEED_ON_WATER]);
        speeds[5] = least(speeds[5], units[i].listed_unit->entry_values[VALUE_SPEED_ON_WATER_2]);
        speeds[6] = least(speeds[6], units[i].listed_unit->entry_values[VALUE_SPEED_IN_AIR]);
    }
}

// What a click on each kind of thing does (Vehicle::own_set_cursors is a vehicle's own)
void UnitList::own_set_cursors(CursorTable *cursors)
{
    if (native_flags & 2) {
        cursors->cursors.cursor_by_target[0] = 8;
        cursors->cursors.cursor_by_target[2] = 8;
        cursors->cursors.cursor_by_target[5] = 8;
        cursors->cursors.cursor_by_target[28] = 9;
        cursors->cursors.cursor_by_target[30] = 9;
        cursors->cursors.cursor_by_target[32] = 9;
        cursors->cursors.cursor_by_target[62] = 8;
        cursors->cursors.cursor_by_target[33] = 9;
        cursors->cursors.cursor_by_target[34] = 9;
        cursors->cursors.cursor_by_target[35] = 10;
        cursors->cursors.cursor_by_target[36] = 10;
        cursors->cursors.cursor_by_target[55] = 9;
    }
    if (speeds[4]) {
        cursors->cursors.cursor_by_target[3] = 8;
        cursors->cursors.cursor_by_target[4] = 8;
    }
    if (native_flags & 1) {
        cursors->cursors.cursor_by_target[0] = 8;
        cursors->cursors.cursor_by_target[1] = 8;
        cursors->cursors.cursor_by_target[2] = 8;
        cursors->cursors.cursor_by_target[3] = 8;
        cursors->cursors.cursor_by_target[4] = 8;
        cursors->cursors.cursor_by_target[5] = 8;
        cursors->cursors.cursor_by_target[62] = 8;
        cursors->cursors.cursor_by_target[35] = 10;
        cursors->cursors.cursor_by_target[36] = 10;
        cursors->cursors.cursor_by_target[55] = 9;
    }
    for (int i = 0; i < units.size(); ++i) {
        if (units[i].listed_unit->weapon_kinds() & 1) {
            cursors->cursors.cursor_by_target[16] = 16;
            cursors->cursors.cursor_by_target[17] = 16;
            cursors->cursors.cursor_by_target[18] = 16;
            cursors->cursors.cursor_by_target[19] = 16;
            cursors->cursors.cursor_by_target[20] = 16;
            cursors->cursors.cursor_by_target[21] = 16;
            cursors->cursors.cursor_by_target[26] = 16;
            cursors->cursors.cursor_by_target[27] = 16;
            cursors->cursors.cursor_by_target[59] = 16;
            break;
        }
    }
}

int UnitList::own_command_state_text(int slot, WideText *out)
{
    const WCHAR *text;
    if (script->script.loaded->handlers.elements[slot].function)
        text = script->script.loaded->present_state_text(slot, script->variables());
    else
        text = g_empty_wide_text;
    if (text && *text) {
        out->assign(text);
        return 1;
    }
    return 0;
}

// What stands on its units' tiles, cleared as a route is looked for, and put
// back

static __forceinline int way_out(MapObject *unit)
{
    if (unit->flags & FLAG_MOVING && unit->flags & FLAG_NEXT_TILE_TAKEN)
        return (int)((Vehicle *)unit)->way & 7;
    return -1;
}

void UnitList::take_occupants_off(int found)
{
    int i;
    if (found) {
        for (i = 0; i < units.size(); ++i) {
            if (!(units[i].listed_unit->flags & FLAG_EXISTS)) {
                int move = units.size() - (i + 1);
                ::destroy(&units[i], 1);
                if (move)
                    memcpy((void *)&units[i], (void *)&units.elements[i + 1],
                           move * sizeof *units.elements);
                units.count--;
                --i;
            } else {
                MapObject *unit = units[i].listed_unit;
                int x = high_byte(unit->position.x);
                int y = high_byte(unit->position.y);
                int layer = unit->position.z >> 13;
                units[i].occupant_here = occupant(x, y, layer);
                if (units[i].occupant_here != 4 && units[i].occupant_here)
                    set_occupant(x, y, layer, OCCUPANT_NONE);
                units[i].occupant_ahead = 0;
                if (units[i].listed_unit->flags & FLAG_NEXT_TILE_TAKEN) {
                    step(x, y, way_out(units[i].listed_unit));
                    units[i].occupant_ahead =
                        occupant(x, y, units[i].listed_unit->position.z >> 13);
                    if (units[i].occupant_ahead != 4 && units[i].occupant_ahead)
                        set_occupant(x, y, layer, OCCUPANT_NONE);
                }
            }
        }
    } else {
        for (i = 0; i < units.size(); ++i) {
            if (!(units[i].listed_unit->flags & FLAG_EXISTS)) {
                remove_at(&units, i);
                --i;
            } else {
                units[i].occupant_here = 0;
                units[i].occupant_ahead = 0;
            }
        }
    }
}

void UnitList::restore_occupants()
{
    for (int i = 0; i < units.count; ++i) {
        int x = high_byte(units.elements[i].listed_unit->position.x);
        int y = high_byte(units.elements[i].listed_unit->position.y);
        int layer = units.elements[i].listed_unit->position.z >> 13;
        if (units.elements[i].occupant_here != 4 && units.elements[i].occupant_here)
            set_occupant(x, y, layer, units.elements[i].occupant_here);
        if (units.elements[i].listed_unit->flags & FLAG_NEXT_TILE_TAKEN) {
            step(x, y, way_out(units.elements[i].listed_unit));
            if (units.elements[i].occupant_ahead != 4 && units.elements[i].occupant_ahead)
                set_occupant(x, y, layer, units.elements[i].occupant_ahead);
        }
    }
}

int UnitList::can_take_route(int index, unsigned __int64 route, int x, int y, int layer)
{
    for (int i = 0; i < route >> 59; ++i) {
        int way = (int)(route >> i * 3) & 7;
        int to_y = y;
        int to_x = x;
        if (way == 1 || way == 6)
            ++to_x;
        if (way == 7) {
            --to_x;
            ++to_y;
        } else if (way == 2 || way == 6) {
            ++to_y;
        }
        if (!(g_tiles[to_y][to_x] & 1 << ((way / 4 + layer * 2 + 2) * 2 + way % 2)))
            return 0;
        step(x, y, way);
        DWORD kind = units[index].listed_unit->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
        if (kind == 1 && !speeds[4])
            kind = 0;
        MapRegion *region = region_at(x, y, layer, kind);
        if (!region)
            return 0;
        if ((region->ground_kind >> 1 & 3) != kind)
            return 0;
        if (occupant(x, y, layer) == OCCUPANT_BUILDING)
            return 0;
    }
    return 1;
}

int UnitList::list_route_regions(RegionArray *regions, unsigned __int64 route,
                                 CActive *unit)
{
    int x = high_byte(unit->position.x);
    int y = high_byte(unit->position.y);
    int layer = unit->position.z >> 13;
    DWORD kind = unit->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
    if (!unit->get_leader())
        return 0;
    MapRegion *region = region_at(x, y, layer, kind);
    if (!region || (region->ground_kind >> 1 & 3) != kind)
        region = 0;
    regions->add(region);
    for (int i = 0; i < (int)(route >> 59); ++i) {
        step(x, y, (int)(route >> i * 3) & 7);
        MapRegion *next = region_at(x, y, layer, kind);
        if (!next)
            return 0;
        if ((next->ground_kind >> 1 & 3) != kind)
            return 0;
        if (region != next) {
            regions->add_inline(next);
            region = next;
        }
    }
    return 1;
}

// The first one's route for another, once it has been sent (bit 3): the
// regions it goes through are added to the array
__int64 UnitList::route_for(CActive *unit, RegionArray *regions)
{
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == unit) {
            if (units.elements[i].state_bits & 8) {
                units.elements[i].state_bits &= ~8;
                if (list_route_regions(regions, first_unit_route, unit))
                    return first_unit_route | (__int64)0x400000000000000;
                take_occupants_off(units.elements[i].state_bits & 0x20);
                units.elements[i].state_bits &= ~0x20;
                return 0;
            }
            take_occupants_off(units.elements[i].state_bits & 0x20);
            units.elements[i].state_bits &= ~0x20;
            return 0;
        }
    }
    return 0;
}

// Stopped where its first unit is, or steps to; the others by it
static __forceinline int within(const int &value, const int &low, const int &high)
{
    return value < low ? low : value > high ? high : value;
}

// One of the units sent to its place around a point, inside its level's edges
__forceinline void UnitList::send(int i, const int &x, const int &y, const int &layer)
{
    int high = units.elements[i].listed_unit->level_bottom();
    int low = units.elements[i].listed_unit->level_top();
    int to_y = units.elements[i].place_offset.y + y;
    int right = units.elements[i].listed_unit->level_right();
    int left = units.elements[i].listed_unit->level_left();
    int to_x = units.elements[i].place_offset.x + x;
    if (to_y < low)
        to_y = low;
    else if (to_y > high)
        to_y = high;
    units.elements[i].listed_unit->MoveToPoint(within(to_x, left, right), to_y, layer);
}

void UnitList::own_stop_moving()
{
    int x, y, z;
    BYTE angle;
    ((Vehicle *)units[0].listed_unit)->end_way_at_next_tile(&x, &y, &z, &angle);
    first_x = x;
    sent_x = x;
    first_y = y;
    sent_y = y;
    first_layer = z;
    sent_layer = z;
    for (int i = 1; i < units.size(); ++i) {
        units[i].state_bits &= ~0x20;
        units[i].listed_unit->MoveToPoint(
            within(units[i].place_offset.x + x,
                   units[i].listed_unit->level_left(),
                   units[i].listed_unit->level_right()),
            within(units[i].place_offset.y + y,
                   units[i].listed_unit->level_top(),
                   units[i].listed_unit->level_bottom()),
            z);
    }
}

// What's asked of all of them

int UnitList::is_any_unit_seen_by(int players)
{
    int all = 0;
    for (int i = 0; i < units.count; ++i) {
        CActive *unit = units.elements[i].listed_unit;
        if (unit->flags & FLAG_EXISTS)
            all |= unit->is_seen_by(players);
    }
    return all;
}

void UnitList::own_end_command(UnitCommand *command, int done)
{
    CActive::end_command(command, done);
}

void UnitList::give_command_to_each(UnitCommand *command)
{
    for (int i = 0; i < units.count; ++i)
        units.elements[i].listed_unit->give_command(command);
}

void UnitList::own_set_told(int on, int told)
{
    CActive::set_told(on, told);
    for (int i = 0; i < units.count; ++i)
        units.elements[i].listed_unit->set_told(on, 0);
}

// Its units' hit points, the most they can have, how many they are, and
// how much ammunition they have in hundredths, -1 if none needs any

void UnitList::add_up(int *hp, int *max_hp, int *count, int *ammo)
{
    *hp = 0;
    *max_hp = 0;
    *ammo = -1;
    *count = units.count;
    for (int i = 0; i < units.count; ++i) {
        *hp += units.elements[i].listed_unit->GetHP();
        *max_hp += units.elements[i].listed_unit->max_hp();
        int left = units.elements[i].listed_unit->harm_in_20_ticks();
        if (left != -1) {
            if (*ammo == -1)
                *ammo = 0;
            *ammo += left;
        }
    }
}

CActive *UnitList::get_given_unit()
{
    if (units.count)
        return units.elements[given_index].listed_unit;
    return 0;
}

// Whether a unit is in its place: +4 and +6 from the first, in its layer

int UnitList::is_in_place(int index)
{
    UnitListEntry *element = &units.elements[index];
    MapObject *unit = element->listed_unit;
    MapObject *first = units.elements->listed_unit;
    if ((high_byte(unit->position.x)) - (high_byte(first->position.x)) == element->place_offset.x
        && (high_byte(unit->position.y)) - (high_byte(first->position.y)) == element->place_offset.y
        && !((first->position.z ^ unit->position.z) & 0xe000))
        return 1;
    return 0;
}

void UnitList::let_go_and_tell(CActive *unit)
{
    let_go_of_unit(unit, 1, 1, 0);
}

// Its units into another list, those that move aside

int UnitList::own_set_leader(UnitList *list, int leaves_first)
{
    if (!list || list == this)
        return 0;
    int count = units.count;
    for (int i = 0; i < count;) {
        if (!units.elements[i].listed_unit->IsMoving()) {
            CActive *unit = units.elements[i].listed_unit;
            if (unit)
                ++unit->references;
            let_go_of_unit(unit, 0, 0, 0);
            unit->set_leader(list, 1);
            --count;
            release(unit);
        } else {
            ++i;
        }
    }
    if (!units.count)
        leave_map(0);
    flags &= ~FLAG_EXISTS;
    return 1;
}

int UnitList::own_x_of_position()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < units.count; ++i) {
        sum += units.elements[i].listed_unit->position.x;
        ++count;
    }
#ifdef PORT                                 // only a camera that follows it asks: the original divides by 0
    if (!count)
        return position.x;
#endif
    return sum / count;
}

int UnitList::own_y_of_position()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < units.count; ++i) {
        sum += units.elements[i].listed_unit->position.y;
        ++count;
    }
#ifdef PORT                                 // only a camera that follows it asks: the original divides by 0
    if (!count)
        return position.y;
#endif
    return sum / count;
}

void UnitList::own_command_done(int done)
{
    CActive::end_command(list_command, done);
    clear(list_command, g_null_object_unit_list);
}

// Whose side an object is on, whether its player sees it

int UnitList::own_is_object_enemy(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_enemy(object->player_part());
    return 0;
}

int UnitList::own_is_object_neutral(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_neutral(object->player_part());
    return 0;
}

int UnitList::own_is_object_friend(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_friend(object->player_part());
    return 0;
}

int UnitList::own_is_object_seen(PlacedObject *object)
{
    if (object) {
        WORD side = player_part()->player->player_bit;
        return object->is_seen_by(side);
    }
    return 0;
}

// Its level's edges, inside the border: left, top, right and bottom

int UnitList::own_level_left()
{
    int edge = player_part()->get_level()->edges.left;
    return edge + player_part()->get_level()->border + 1;
}

int UnitList::own_level_top()
{
    int edge = player_part()->get_level()->edges.top;
    return edge + player_part()->get_level()->border + 1;
}

int UnitList::own_level_right()
{
    int edge = player_part()->get_level()->edges.right;
    return edge - player_part()->get_level()->border - 1;
}

int UnitList::own_level_bottom()
{
    int edge = player_part()->get_level()->edges.bottom;
    return edge - player_part()->get_level()->border - 1;
}

static inline int apart(int a, int b)
{
    int d = a - b;
    return d < 0 ? -d : d;
}

int UnitList::own_distance_to(int x, int y)
{
    MapObject *first = units.elements->listed_unit;
    int down = apart(high_byte(first->position.y), y);
    int along = apart(high_byte(first->position.x), x);
    if (along < down)
        return along / 2 + down;
    return down / 2 + along;
}

int UnitList::own_raises_ranks()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->raises_ranks())
            return 1;
    return 0;
}

int UnitList::own_has_radar()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->has_radar())
            return 1;
    return 0;
}

int UnitList::own_jams_enemies()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->jams_enemies())
            return 1;
    return 0;
}

int UnitList::own_hides_friends()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->hides_friends())
            return 1;
    return 0;
}

int UnitList::own_is_moving()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->IsMoving())
            return 1;
    return 0;
}

void UnitList::place_in_rows()
{
    for (int i = 0; i < units.count; ++i) {
        units.elements[i].place_offset.x = i % 4;
        units.elements[i].place_offset.y = i / 4;
    }
}

// Its speeds, by the kinds of ground; the last three are a unit's own where
// the list has 0

const int *UnitList::slowest_speeds(CActive *unit)
{
    g_slowest_speeds[0] = speeds[0];
    g_slowest_speeds[1] = speeds[1];
    g_slowest_speeds[2] = speeds[2];
    g_slowest_speeds[3] = speeds[3];
    g_slowest_speeds[4] = speeds[4];
    if (!speeds[4])
        g_slowest_speeds[4] = unit->entry_values[VALUE_SPEED_ON_WATER];
    g_slowest_speeds[5] = speeds[5];
    if (!speeds[5])
        g_slowest_speeds[5] = unit->entry_values[VALUE_SPEED_ON_WATER_2];
    g_slowest_speeds[6] = speeds[6];
    return g_slowest_speeds;
}

void UnitList::set_places_kept(int on)
{
    for (int i = 0; i < units.size(); ++i) {
        if (on) {
            units[i].state_bits |= 1;
#ifdef PORT
            if (is_mended(MEND_FORMATION)) {
                units[i].place_offset.x = (units[i].listed_unit->position.x >> 8) - (units[0].listed_unit->position.x >> 8);
                units[i].place_offset.y = (units[i].listed_unit->position.y >> 8) - (units[0].listed_unit->position.y >> 8);
                continue;
            }
#endif
            // The game takes the unit's place from itself, so always 0
            units[i].place_offset.x = (units[i].listed_unit->position.x
                                       - units[i].listed_unit->position.x) >> 8;
            units[i].place_offset.y = (units[i].listed_unit->position.y
                                       - units[i].listed_unit->position.y) >> 8;
        } else {
            units[i].state_bits &= ~1;
        }
    }
}

void UnitList::restore_occupants_for(CActive *)
{
    restore_occupants();
}

void UnitList::unit_arrived(CountedObject *unit)
{
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == unit) {
            units.elements[i].state_bits |= 4;
            units.elements[i].state_bits &= ~0x10;
        }
    }
}

int UnitList::asks_to_go_first(CActive *unit, CActive *other)
{
    if (unit->get_leader() != other->get_leader())
        return 0;
    int found = -1;
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == other && units.elements[i].state_bits & 4)
            return 0;
        if (units.elements[i].listed_unit == unit)
            found = i;
    }
    if (found >= 0)
        units.elements[found].state_bits |= 0x10;
    return 1;
}

int UnitList::first_unit_x()
{
    return high_byte(units.elements->listed_unit->position.x);
}

int UnitList::first_unit_y()
{
    return high_byte(units.elements->listed_unit->position.y);
}

int UnitList::first_unit_layer()
{
    return units.elements->listed_unit->position.z >> 13;
}

// The places turned, by the angle: a quarter, a half, three quarters

void UnitList::turn_places(int angle)
{
    int i;
    switch (angle) {
    case 0x40:
        for (i = 0; i < units.count; ++i) {
            short x = units.elements[i].place_offset.x;
            units.elements[i].place_offset.x = units.elements[i].place_offset.y;
            units.elements[i].place_offset.y = -x;
        }
        break;
    case 0x80:
        for (i = 0; i < units.count; ++i)
            units.elements[i].place_offset.x = -units.elements[i].place_offset.x;
        break;
    case 0xc0:
        for (i = 0; i < units.count; ++i) {
            short x = units.elements[i].place_offset.x;
            units.elements[i].place_offset.x = -units.elements[i].place_offset.y;
            units.elements[i].place_offset.y = x;
        }
        break;
    }
}

// Set of a speed and its third in what the search is given
static __forceinline void fill_speeds(RouteSpeeds &speeds, const DWORD *by_kind)
{
    speeds.field_0 = (WORD)by_kind[0];
    speeds.field_2 = (WORD)by_kind[2];
    speeds.field_4 = speeds.field_0 * 3;
    speeds.field_6 = speeds.field_2 * 3;
    speeds.field_8 = (WORD)by_kind[1];
    speeds.field_a = speeds.field_0;
    speeds.field_c = (WORD)by_kind[3];
    speeds.field_e = speeds.field_2;
    speeds.field_10 = (WORD)by_kind[4];
    speeds.field_12 = (WORD)by_kind[5];
    speeds.field_14 = speeds.field_10 * 3;
    speeds.field_16 = 0;
    speeds.field_18 = 0;
    speeds.field_1e = 0;
    speeds.field_1c = 0;
}

// Its units sent to a point, each to its place. All of them follow the first
// one's route, if there's one for the first few steps (bit 3): it's found
// here, the units' own tiles taken as free, and where it leads (sent_x) is
// where the others' places are counted from. At a building's way in, the
// search goes on from the building's point behind it, three steps at most.
void UnitList::send_to_places(int x, int y, int layer)
{
    if (units.count == 0) {
        first_x = x;
        sent_x = x;
        first_y = y;
        sent_y = y;
        first_layer = layer;
        sent_layer = layer;
        return;
    }
    if (!(native_flags & 1) && !(native_flags & 0x10000000)) {
        take_occupants_off(1);
        WORD limits[8];
        limits[0] = 0;
        limits[1] = 0x40;
        limits[2] = 0x100;
        limits[3] = 0x1000;
        limits[4] = 0xffff;
        limits[5] = 0xffff;
        limits[6] = 0xffff;
        limits[7] = 0;
        RouteSpeeds speeds;
        fill_speeds(speeds, this->speeds);
        RegionArray regions;
        regions.start();
        __try {
            MapObject *first = units.elements->listed_unit;
            first_unit_route = find_route(high_byte(first->position.x), high_byte(first->position.y),
                                          first->position.z >> 13, x, y, layer,
                                          this->native_flags & 4 ? 2 : this->speeds[4] != 0, &speeds, limits, &regions);
        } __except (1) {
            first_unit_route = 0;
        }
        regions.set_size(0, -1, 1);
        sent_x = high_byte(units.elements->listed_unit->position.x);
        sent_y = high_byte(units.elements->listed_unit->position.y);
        sent_layer = units.elements->listed_unit->position.z >> 13;
        first_x = x;
        first_y = y;
        first_layer = layer;
        unsigned __int64 route = first_unit_route;
        int i;
        for (i = 0; i < route >> 59; ++i)
            step(sent_x, sent_y, (int)(route >> i * 3) & 7);
        if (occupant(sent_x, sent_y, sent_layer) == OCCUPANT_BUILDING) {
            CountedObject *object = 0;
            find_object_at(sent_x, sent_y, sent_layer, &object);
            if (IS_A(object, OBJECT_BUILDING)) {
                Building *building = ((Building *)object)->get_linked_building();
                if (building)
                    ++building->references;
                if (building) {
                    Position point(0, 0, 0);
                    int direction;
                    building->place_outside_door(&point, &direction);
                    sent_x = point.x >> 8;
                    sent_y = point.y >> 8;
                    sent_layer = building->position.z >> 13;
                    unsigned __int64 on = 0;
                    __try {
                        on = find_route(point.x >> 8, point.y >> 8,
                                        building->position.z >> 13, x, y, layer,
                                        this->native_flags & 4 ? 2 : this->speeds[4] != 0, &speeds, limits,
                                        &regions);
                    } __except (1) {
                    }
                    for (int n = 0; n < ((int)(on >> 59) < 3 ? (int)(on >> 59) : 3); ++n)
                        step(sent_x, sent_y, (int)(on >> n * 3) & 7);
                    release(building);
                }
            }
            release(object);
        }
        for (i = 0; i < units.count; ++i) {
            units.elements[i].state_bits |= 0x20;
            send(i, sent_x, sent_y, sent_layer);
        }
        restore_occupants();
        for (i = 0; i < units.count; ++i) {
            if (!units.elements[i].listed_unit->IsMoving() && is_in_place(i)
                && can_take_route(i, first_unit_route, high_byte(units.elements[i].listed_unit->position.x),
                                  high_byte(units.elements[i].listed_unit->position.y),
                                  units.elements[i].listed_unit->position.z >> 13)
                && !(units.elements[i].state_bits & 0x10))
                units.elements[i].state_bits |= 8;
            else
                units.elements[i].state_bits &= ~8;
        }
        for (i = 0; i < units.count; ++i)
            units.elements[i].state_bits &= ~0x14;
        destruct_array(&regions, &RegionArray::vftable, (Counted **)0);
    } else {
        first_x = x;
        sent_x = x;
        first_y = y;
        sent_y = y;
        first_layer = layer;
        sent_layer = layer;
        for (int i = 0; i < units.count; ++i)
            send(i, x, y, layer);
    }
}

// A command waiting is given; units marked to leave (bit 6) leave as
// they stop. Once all have arrived (bit 2), the first one's route leads on;
// with nowhere left to go, those not in their places are sent to them. If any
// of this faults, the list is taken as empty.
int UnitList::own_tick(int)
{
    __try {
        UnitCommand *command = this->command;
        if (command) {
            ++command->references;
            clear(this->command, g_null_object_unit_list);
            give_command(command);
            release(command);
        }
        int i;
        if (units.count) {
#ifdef PORT
            int stopped = g_scripts_stopped;
#endif
            tick_script(script);
#ifdef PORT
            if (g_scripts_stopped != stopped)   // its fault, which goes to the handler
                return 0;
#endif
            int arrived = 1;
            for (i = 0; i < units.count; ++i) {
                if (units.elements[i].listed_unit->IsMoving()) {
                    units.elements[i].state_bits &= ~0x10;
                } else if (units.elements[i].state_bits & 0x40) {
                    units.elements[i].state_bits &= ~0x40;
                    if (let_go_of_unit(units.elements[i].listed_unit, 0, 0, 0)) {
                        --i;
                        continue;
                    }
                }
                if (!(units.elements[i].state_bits & 4))
                    arrived = 0;
            }
            if (arrived) {
                if (sent_x == first_x && sent_y == first_y && sent_layer == first_layer) {
                    if (native_flags & 0x20000000 && !is_flying() && !(native_flags & 0x10000000)) {
                        for (int n = 0; n < units.count; ++n) {
                            int x = within(units.elements[n].place_offset.x + first_x,
                                           units.elements[n].listed_unit->level_left(),
                                           units.elements[n].listed_unit->level_right());
                            int y = within(units.elements[n].place_offset.y + first_y,
                                           units.elements[n].listed_unit->level_top(),
                                           units.elements[n].listed_unit->level_bottom());
                            DWORD kind = units.elements[n].listed_unit->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
                            MapRegion *region = region_at(x, y, first_layer, kind);
                            if (region && (region->ground_kind >> 1 & 3) == kind && !is_in_place(n)) {
                                units.elements[n].state_bits &= ~4;
                                units.elements[n].state_bits &= ~0x20;
                                units.elements[n].listed_unit->MoveToPoint(x, y, sent_layer);
                            }
                        }
                    }
                } else {
                    send_to_places(first_x, first_y, first_layer);
                }
            }
            for (i = 0; i < units.count; ++i) {
                if (units.elements[i].state_bits & 0x10) {
                    units.elements[i].state_bits &= ~0x10;
                    units.elements[i].state_bits |= 0x20;
                    CActive *unit = units.elements[i].listed_unit;
                    unit->MoveToPoint(high_byte(unit->position.x), high_byte(unit->position.y),
                                      unit->position.z >> 13);
                }
            }
        } else {
            native_flags &= ~0x10;
        }
        if (flags & FLAG_EXISTS)
            return 1;
        let_go_of_those_standing();
        if (units.count)
            return 1;
    } __except (1) {
    }
    return 0;
}

void UnitList::let_go_of_those_standing()
{
    int count = units.count;
    for (int i = 0; i < count; )
        if (!units.elements[i].listed_unit->IsMoving()) {
            let_go_of_unit(units.elements[i].listed_unit, 0, 0, 0);
            count--;
        } else {
            i++;
        }
    if (units.count == 0)
        leave_map(0);
}

extern "C" const WCHAR g_empty_wide_text[];  // no text

int UnitList::own_has_command(int slot)
{
    if (script && slot >= 5 && slot < 0x8b) {
        const WCHAR *text;
        if (script->script.loaded->handlers.elements[slot].function)
            text = (const WCHAR *)script->script.loaded->present_state_text(slot, script->variables());
        else
            text = g_empty_wide_text;
        if (text && *text)
            return 1;
    }
    return 0;
}

int UnitList::is_afloat()
{
    return native_flags & 4;
}

int UnitList::is_flying()
{
    return native_flags & 1;
}

int UnitList::has_repair_vehicle()
{
    for (int i = 0; i < units.count; i++)
        if (IS_A(units.elements[i].listed_unit, OBJECT_REPAIR_VEHICLE))
            return 1;
    return 0;
}

// A number kept within two others
extern "C" int __stdcall within_limits(const int &value, const int &least, const int &most)
{
    if (value < least)
        return least;
    if (value > most)
        return most;
    return value;
}
