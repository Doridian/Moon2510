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

// The null object the lists store in a slot they clear: 0, in .rdata
static CountedObject *const DAT_00733590 = 0;

// The ids of the lists' own two scripts
extern "C" const GUID DAT_00748dd8;
extern "C" const GUID DAT_00748e78;

// A script told (handler 0) and its block given back
static __forceinline void end_script(RunningScript *script)
{
    if (script) {
        script->FUN_006ce200();
        deallocate(script);
    }
}

// What 0x4c5400 gives, kept until the next
extern "C" int DAT_0076cee0[7];

// What's known of a command's type (src/command.cpp)
extern "C" CommandType *__stdcall FUN_00458a60(int type);

// The list's elements: a unit, held, and its place

UnitListEntry *UnitListEntry::FUN_004c71f0(const UnitListEntry *other)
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

// The same, where the game calls the holder's destructor (0x404820), which
// is the element's
static __forceinline void destroy(UnitListEntry *elements, int count)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}

// MFC's RemoveAt with a count of one
static __forceinline void remove_at(Class_00733b48 *array, int index)
{
    int move = array->count - (index + 1);
    destruct_elements(&array->elements[index], 1);
    if (move)
        memcpy((void *)&array->elements[index], (void *)&array->elements[index + 1],
               move * sizeof *array->elements);
    array->count--;
}

__forceinline void Class_00733b48::add(const UnitListEntry &element)
{
    int index = count;
    FUN_004c6eb0(index + 1, -1, 1);
    elements[index].FUN_004c71f0(&element);
}

void Class_00733b48::FUN_004c6eb0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Class_00733b48 *Class_00733b48::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00733b58::vftable);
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

int Class_00733b48::FUN_004c6bf0(Stream *stream)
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
        if (!element.field_4.FUN_006ff990(stream))
            stream->status = 2;
        read_value(stream, element.field_c);
        read_value(stream, element.field_10);
        read_value(stream, element.field_14);
        int index = this->count;
        FUN_004c6eb0(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int Class_00733b48::FUN_004c6dc0(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; ++i) {
        UnitListEntry *element = &elements[i];
        stream->write_object(element->listed_unit);
        if (!((Position *)&element->field_4)->write(stream))
            stream->status = 2;
        write_value(stream, element->field_c);
        write_value(stream, element->field_10);
        write_value(stream, element->field_14);
    }
    return 1;
}

// Made and let go of

UnitList *UnitList::construct()
{
    CActive::construct();
    set_vftable(&units, &Class_00733b48::vftable);
    units.elements = 0;
    units.grow_by = 0;
    units.room = 0;
    units.count = 0;
    field_150 = 0;
    field_130 = 0;
    field_138 = field_13c = field_140 = field_144 = field_148 = field_14c = 0;
    script = 0;
    set_vftable(this, &vftable);
    native_flags = 8;
    field_128 = -1;
    field_158 = -1;
    return this;
}

UnitList *UnitList::FUN_004c1360(unsigned flags)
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
        FUN_004c25a0(units[0].listed_unit, 1, 0, 0);
    CActive::FUN_0040c3d0();
    if (script) {
        call_script_handler(script, 4);
        end_script(script);
        script = 0;
    }
    let_go(field_150);
    set_vftable(&units, &Class_00733b58::vftable);
    if (units.elements) {
        destruct_elements(units.elements, units.size());
        deallocate(units.elements);
        units.elements = 0;
    }
    set_vftable(&units, &ArrayRoot::vftable);
    CActive::destruct();
}

int UnitList::FUN_004c1c00(Stream *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    Type_006ce670_0 owner;
    owner.unit = this;
    if (!FUN_006ce550(stream, &script, owner))
        return 0;
    if (!units.FUN_004c6bf0(stream))
        stream->status = 2;
    read_value(stream, field_128);
    read_value(stream, field_130);
    read_value(stream, field_138);
    read_value(stream, field_13c);
    read_value(stream, field_140);
    read_value(stream, field_144);
    read_value(stream, field_148);
    read_value(stream, field_14c);
    read_value(stream, native_flags);
    let_go(field_150);
    field_150 = 0;
    stream->read_object((CountedObject **)&field_150);
    read_value(stream, speeds[0]);
    read_value(stream, speeds[1]);
    read_value(stream, speeds[2]);
    read_value(stream, speeds[3]);
    read_value(stream, speeds[4]);
    read_value(stream, speeds[5]);
    read_value(stream, speeds[6]);
    read_value(stream, field_158);
    return 1;
}

int UnitList::FUN_004c1e00(Stream *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!FUN_006ce5e0(stream, script))
        return 0;
    if (!units.FUN_004c6dc0(stream))
        stream->status = 2;
    write_value(stream, field_128);
    write_value(stream, field_130);
    write_value(stream, field_138);
    write_value(stream, field_13c);
    write_value(stream, field_140);
    write_value(stream, field_144);
    write_value(stream, field_148);
    write_value(stream, field_14c);
    write_value(stream, native_flags);
    stream->write_object(field_150);
    write_value(stream, speeds[0]);
    write_value(stream, speeds[1]);
    write_value(stream, speeds[2]);
    write_value(stream, speeds[3]);
    write_value(stream, speeds[4]);
    write_value(stream, speeds[5]);
    write_value(stream, speeds[6]);
    write_value(stream, field_158);
    return 1;
}

int UnitList::FUN_004c1520(int entry, int a)
{
    if (!FUN_0040c020(entry))
        return 0;
    native_flags = 8;
    field_158 = a;
    FUN_0054c020();
    return 1;
}

void UnitList::FUN_004c1560(int entry, int a)
{
    if (entry != (int)entry_id) {
        if (FUN_0040c020(entry))
            field_158 = a;
    } else {
        field_158 = a;
    }
}

void UnitList::FUN_004c1820(int which)
{
    LoadedScript *script;
    if (which)
        script = load_script_by_id(DAT_00748e78);
    else
        script = load_script_by_id(DAT_00748dd8);
    this->script = 0;
    if (script) {
        Type_006ce670_0 owner;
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
    return script->script.loaded->field_c8;
}

int UnitList::FUN_004c1880(GUID id)
{
    if (!same_id(id, g_no_guid)) {
        if (script && same_id(id, id_of(script)))
            return 1;
        if (FUN_00476460(this, id)) {
            if (script) {
                call_script_handler(script, 4);
                end_script(script);
            }
            LoadedScript *script = load_script_by_id(id);
            this->script = 0;
            if (script) {
                Type_006ce670_0 owner;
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

void UnitList::FUN_004c19a0(GUID *id)
{
    if (script)
        *id = script->script.loaded->field_c8;
    else
        *id = g_no_guid;
}

void UnitList::FUN_004c1a00()
{
    RunningScript *script = this->script;
    if (script) {
        script->FUN_006ce200();
        deallocate(script);
        this->script = 0;
    }
    FUN_0040c3d0();
}

// As a level goes: its units there, a command for something there, and the
// script's told
void UnitList::FUN_004c1a40(Level *level)
{
    FUN_0040c510(level);
    int count = units.count;
    for (int i = 0; i < count;) {
        if (units.elements[i].listed_unit
            && units.elements[i].listed_unit->player_part()->get_level() == level) {
            FUN_004c25a0(units.elements[i].listed_unit, 1, 0, 0);
            --count;
        } else {
            ++i;
        }
    }
    if (field_150 && field_150->target_object
        && ((MapObject *)field_150->target_object)->player_part()
        && ((MapObject *)field_150->target_object)->player_part()->get_level() == level)
        clear(field_150, DAT_00733590);
    if (script)
        call_script_handler(script, 4);
}

// Given to another player, with its units: taken out of the one's lists and
// put in the other's
void UnitList::FUN_004c1b40(PlayerPart *part, int b)
{
    int i;
    player_part()->FUN_004cd620(this);
    for (i = 0; i < units.size(); ++i) {
        units[i].listed_unit->FUN_0040df50(0);
        units[i].listed_unit->ChangePlayer(part, b);
    }
    FUN_00410030(part, b);
    for (i = 0; i < units.size(); ++i)
        units[i].listed_unit->FUN_0040df50(this);
    player_part()->FUN_004cd3a0(this);
}

// The commands of types 5 to 0x8a are the script's, as a unit's are
// (0x5359e0): whether it has a handler for it
int UnitList::FUN_004c2020(UnitCommand *command)
{
    native_flags &= 0x7fffffff;
    if (!command || command->type < 5 || command->type > 0x8a)
        return 0;
    CountedObject *old = field_150;
    field_150 = command;
    if (field_150)
        ++field_150->references;
    release(old);
    CommandType *entry = FUN_00458a60(command->type);
    if (!entry)
        return 0;
    int taken = 0;
    if (script) {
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
            taken = FUN_006ce280(script, command->type, ADDRESS_WORD(command->target_object));
            break;
        case 4:
            taken = FUN_006ce2c0(script, command->type, command->parameters[0],
                                 command->parameters[1], command->parameters[2]);
            break;
        case 5:
            taken = FUN_006ce300(script, command->type, command->parameters[0],
                                 command->parameters[1], command->parameters[2],
                                 command->parameters[3], command->field_1c);
            break;
        case 6:
            taken = FUN_006ce350(script, command->type, command->parameters[0],
                                 command->parameters[1], command->parameters[2],
                                 command->parameters[3], command->parameters[4],
                                 command->parameters[5]);
            break;
        default:
            taken = 0;
        }
    }
    if (!taken) {
        CActive::end_command(field_150, 0);
        clear(field_150, DAT_00733590);
    }
    return taken;
}

// Its messages, in the voice of its first unit, by that one's hit points: 0
// above two thirds, 1 above a third, 2

void UnitList::FUN_004c2250(int message)
{
    if (player_part()->FUN_004c8260() && units.size()) {
        WORD hp = units[0].listed_unit->GetHP();
        WORD most = units[0].listed_unit->max_hp();
        player_part()->FUN_004cb390(
            units[0].listed_unit->voice, message,
            hp > most * 2 / 3 ? 0 : (hp <= most / 3) + 1);
    }
}

void UnitList::FUN_004c2310(int message, const Position *position)
{
    if (player_part()->FUN_004c8260() && units.size()) {
        WORD hp = units[0].listed_unit->GetHP();
        WORD most = units[0].listed_unit->max_hp();
        player_part()->FUN_004cb3d0(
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
void UnitList::FUN_004c23d0(int index)
{
    if (index) {
        int x = units.elements[index].field_4.field_0 - units.elements[0].field_4.field_0;
        int y = units.elements[index].field_4.field_2 - units.elements[0].field_4.field_2;
        for (int i = 0; i < units.count; ++i) {
            units.elements[i].field_4.field_0 -= x;
            units.elements[i].field_4.field_2 -= y;
        }
        swap(units.elements[0], units.elements[index]);
    }
}

// A unit let go of. One that moves is only marked (if asked), unless it's
// forced; with none left in the mission's own level, the list isn't live any
// more, and its player told.
int UnitList::FUN_004c25a0(CountedObject *unit, int force, int told, int mark)
{
    int i;
    if (!force && ((CActive *)unit)->IsMoving()) {
        if (mark) {
            for (i = 0; i < units.size(); ++i) {
                if (units[i].listed_unit == unit) {
                    units[i].field_14 |= 0x40;
                    return 0;
                }
            }
        }
        return 0;
    }
    position.copy(units[0].listed_unit->position);
    for (i = 0; i < units.size(); ++i) {
        if (units[i].listed_unit == unit) {
            unit->flags &= ~0x400000;
            ((CActive *)unit)->set_leader(0, 0);
            if (i == 0 && units.size() > 1) {
                FUN_004c23d0(1);
                remove_at(&units, 1);
            } else {
                remove_at(&units, i);
            }
            if (FUN_0049bd90_s295())
                ((CActive *)unit)->FUN_00410640(0, 1);
            break;
        }
    }
    if (!units.size() && player_part()
        && player_part()->player->field_4c == 1) {
        flags &= ~2;
        if (told)
            FUN_004107d0(12, &position, 0);
    }
    return 1;
}

// A unit joins, if it doesn't move and is of the list's kind: on the
// ground (0, 1), afloat (2), flying (3 to 5). The first sets the kind.
int UnitList::FUN_004c2a70(CActive *unit)
{
    if (unit->IsMoving())
        return 0;
    if (!units.count) {
        field_128 = 0;
        field_138 = unit->position.x;
        field_13c = unit->position.y;
        field_140 = unit->position.z >> 13;
        field_144 = field_138;
        field_148 = field_13c;
        field_14c = field_140;
    }
    if (!(native_flags & 7)) {
        switch (unit->entry_values[38] >> 3 & 7) {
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
    switch (unit->entry_values[38] >> 3 & 7) {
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
        added.field_14 = 0;
        units.add(added);
        UnitListEntry *first = units.elements;
        UnitListEntry *last = &first[units.count - 1];
        CountedObject *old = last->listed_unit;
        last->listed_unit = unit;
        if (unit)
            ++unit->references;
        release(old);
        last->field_4.field_0 =
            (last->listed_unit->position.x - first->listed_unit->position.x) >> 8;
        last->field_4.field_2 =
            (last->listed_unit->position.y - first->listed_unit->position.y) >> 8;
        last->field_4.field_4 = 0;
        last->field_c = 0;
        last->field_10 = 0;
        last->field_14 = 0;
        unit->flags |= 0x400000;
        ((Vehicle *)unit)->field_130 = 0;
        FUN_004c2860();
        if (FUN_0049bd90_s134() || FUN_0049bd90_s133() || FUN_0049bd90_s132()) {
            if (!unit->player_part()->get_ai()->FUN_0057a420()) {
                FUN_00410bf0(2);
                for (int i = 0; i < units.count; ++i)
                    units.elements[i].listed_unit->FUN_00547ac0_s116(2);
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
void UnitList::FUN_004c2860()
{
    speeds[0] = 0;
    speeds[1] = 0;
    speeds[2] = 0;
    speeds[3] = 0;
    speeds[4] = 0;
    speeds[5] = 0;
    speeds[6] = 0;
    if (units.size()) {
        speeds[0] = units[0].listed_unit->entry_values[31];
        speeds[1] = units[0].listed_unit->entry_values[32];
        speeds[2] = units[0].listed_unit->entry_values[33];
        speeds[3] = units[0].listed_unit->entry_values[34];
        speeds[4] = units[0].listed_unit->entry_values[35];
        speeds[5] = units[0].listed_unit->entry_values[36];
        speeds[6] = units[0].listed_unit->entry_values[37];
    }
    for (int i = 1; i < units.size(); ++i) {
        speeds[0] = least(speeds[0], units[i].listed_unit->entry_values[31]);
        speeds[1] = least(speeds[1], units[i].listed_unit->entry_values[32]);
        speeds[2] = least(speeds[2], units[i].listed_unit->entry_values[33]);
        speeds[3] = least(speeds[3], units[i].listed_unit->entry_values[34]);
        speeds[4] = least(speeds[4], units[i].listed_unit->entry_values[35]);
        speeds[5] = least(speeds[5], units[i].listed_unit->entry_values[36]);
        speeds[6] = least(speeds[6], units[i].listed_unit->entry_values[37]);
    }
}

// What a click on each kind of thing does (0x4a9160 is a vehicle's own)
void UnitList::FUN_004c2dd0(Class_0072eaac *cursors)
{
    if (native_flags & 2) {
        cursors->field_4.field_0[0] = 8;
        cursors->field_4.field_0[2] = 8;
        cursors->field_4.field_0[5] = 8;
        cursors->field_4.field_0[28] = 9;
        cursors->field_4.field_0[30] = 9;
        cursors->field_4.field_0[32] = 9;
        cursors->field_4.field_0[62] = 8;
        cursors->field_4.field_0[33] = 9;
        cursors->field_4.field_0[34] = 9;
        cursors->field_4.field_0[35] = 10;
        cursors->field_4.field_0[36] = 10;
        cursors->field_4.field_0[55] = 9;
    }
    if (speeds[4]) {
        cursors->field_4.field_0[3] = 8;
        cursors->field_4.field_0[4] = 8;
    }
    if (native_flags & 1) {
        cursors->field_4.field_0[0] = 8;
        cursors->field_4.field_0[1] = 8;
        cursors->field_4.field_0[2] = 8;
        cursors->field_4.field_0[3] = 8;
        cursors->field_4.field_0[4] = 8;
        cursors->field_4.field_0[5] = 8;
        cursors->field_4.field_0[62] = 8;
        cursors->field_4.field_0[35] = 10;
        cursors->field_4.field_0[36] = 10;
        cursors->field_4.field_0[55] = 9;
    }
    for (int i = 0; i < units.size(); ++i) {
        if (units[i].listed_unit->FUN_00546c40_s294() & 1) {
            cursors->field_4.field_0[16] = 16;
            cursors->field_4.field_0[17] = 16;
            cursors->field_4.field_0[18] = 16;
            cursors->field_4.field_0[19] = 16;
            cursors->field_4.field_0[20] = 16;
            cursors->field_4.field_0[21] = 16;
            cursors->field_4.field_0[26] = 16;
            cursors->field_4.field_0[27] = 16;
            cursors->field_4.field_0[59] = 16;
            break;
        }
    }
}

int UnitList::FUN_004c32c0(int slot, WideText *out)
{
    const WCHAR *text;
    if (script->script.loaded->handlers.elements[slot].field_0)
        text = script->script.loaded->FUN_006cfa00(slot, script->variables());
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
    if (unit->flags & 0x1000 && unit->flags & 0x2000)
        return (int)((Vehicle *)unit)->way & 7;
    return -1;
}

void UnitList::FUN_004c3370(int found)
{
    int i;
    if (found) {
        for (i = 0; i < units.size(); ++i) {
            if (!(units[i].listed_unit->flags & 2)) {
                int move = units.size() - (i + 1);
                destroy(&units[i], 1);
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
                units[i].field_c = occupant(x, y, layer);
                if (units[i].field_c != 4 && units[i].field_c)
                    set_occupant(x, y, layer, 0);
                units[i].field_10 = 0;
                if (units[i].listed_unit->flags & 0x2000) {
                    step(x, y, way_out(units[i].listed_unit));
                    units[i].field_10 =
                        occupant(x, y, units[i].listed_unit->position.z >> 13);
                    if (units[i].field_10 != 4 && units[i].field_10)
                        set_occupant(x, y, layer, 0);
                }
            }
        }
    } else {
        for (i = 0; i < units.size(); ++i) {
            if (!(units[i].listed_unit->flags & 2)) {
                remove_at(&units, i);
                --i;
            } else {
                units[i].field_c = 0;
                units[i].field_10 = 0;
            }
        }
    }
}

void UnitList::FUN_004c3680()
{
    for (int i = 0; i < units.count; ++i) {
        int x = high_byte(units.elements[i].listed_unit->position.x);
        int y = high_byte(units.elements[i].listed_unit->position.y);
        int layer = units.elements[i].listed_unit->position.z >> 13;
        if (units.elements[i].field_c != 4 && units.elements[i].field_c)
            set_occupant(x, y, layer, units.elements[i].field_c);
        if (units.elements[i].listed_unit->flags & 0x2000) {
            step(x, y, way_out(units.elements[i].listed_unit));
            if (units.elements[i].field_10 != 4 && units.elements[i].field_10)
                set_occupant(x, y, layer, units.elements[i].field_10);
        }
    }
}

int UnitList::FUN_004c51b0(int index, unsigned __int64 route, int x, int y, int layer)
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
        DWORD kind = units[index].listed_unit->entry_values[38] >> 3 & 7;
        if (kind == 1 && !speeds[4])
            kind = 0;
        MapRegion *region = region_at(x, y, layer, kind);
        if (!region)
            return 0;
        if ((region->field_10 >> 1 & 3) != kind)
            return 0;
        if (occupant(x, y, layer) == 4)
            return 0;
    }
    return 1;
}

int UnitList::FUN_004c5560(RegionArray *regions, unsigned __int64 route,
                           CActive *unit)
{
    int x = high_byte(unit->position.x);
    int y = high_byte(unit->position.y);
    int layer = unit->position.z >> 13;
    DWORD kind = unit->entry_values[38] >> 3 & 7;
    if (!unit->FUN_0040def0())
        return 0;
    MapRegion *region = region_at(x, y, layer, kind);
    if (!region || (region->field_10 >> 1 & 3) != kind)
        region = 0;
    regions->add(region);
    for (int i = 0; i < (int)(route >> 59); ++i) {
        step(x, y, (int)(route >> i * 3) & 7);
        MapRegion *next = region_at(x, y, layer, kind);
        if (!next)
            return 0;
        if ((next->field_10 >> 1 & 3) != kind)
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
__int64 UnitList::FUN_004c59f0(CActive *unit, RegionArray *regions)
{
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == unit) {
            if (units.elements[i].field_14 & 8) {
                units.elements[i].field_14 &= ~8;
                if (FUN_004c5560(regions, field_130, unit))
                    return field_130 | (__int64)0x400000000000000;
                FUN_004c3370(units.elements[i].field_14 & 0x20);
                units.elements[i].field_14 &= ~0x20;
                return 0;
            }
            FUN_004c3370(units.elements[i].field_14 & 0x20);
            units.elements[i].field_14 &= ~0x20;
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
    int high = units.elements[i].listed_unit->FUN_0049bd90_s94();
    int low = units.elements[i].listed_unit->FUN_0049bd90_s92();
    int to_y = units.elements[i].field_4.field_2 + y;
    int right = units.elements[i].listed_unit->FUN_0049bd90_s93();
    int left = units.elements[i].listed_unit->FUN_0049bd90_s91();
    int to_x = units.elements[i].field_4.field_0 + x;
    if (to_y < low)
        to_y = low;
    else if (to_y > high)
        to_y = high;
    units.elements[i].listed_unit->MoveToPoint(within(to_x, left, right), to_y, layer);
}

void UnitList::FUN_004c65e0()
{
    int x, y, z;
    BYTE angle;
    ((Vehicle *)units[0].listed_unit)->FUN_004b29a0(&x, &y, &z, &angle);
    field_138 = x;
    field_144 = x;
    field_13c = y;
    field_148 = y;
    field_140 = z;
    field_14c = z;
    for (int i = 1; i < units.size(); ++i) {
        units[i].field_14 &= ~0x20;
        units[i].listed_unit->MoveToPoint(
            within(units[i].field_4.field_0 + x,
                   units[i].listed_unit->FUN_0049bd90_s91(),
                   units[i].listed_unit->FUN_0049bd90_s93()),
            within(units[i].field_4.field_2 + y,
                   units[i].listed_unit->FUN_0049bd90_s92(),
                   units[i].listed_unit->FUN_0049bd90_s94()),
            z);
    }
}

// What's asked of all of them

int UnitList::FUN_004c14c0(int a)
{
    int all = 0;
    for (int i = 0; i < units.count; ++i) {
        CActive *unit = units.elements[i].listed_unit;
        if (unit->flags & 2)
            all |= unit->FUN_0054b6c0(a);
    }
    return all;
}

void UnitList::FUN_004c2230(UnitCommand *command, int b)
{
    CActive::end_command(command, b);
}

void UnitList::FUN_004c2820(UnitCommand *command)
{
    for (int i = 0; i < units.count; ++i)
        units.elements[i].listed_unit->give_command(command);
}

void UnitList::FUN_004c2d70(int on, int told)
{
    CActive::FUN_00410640(on, told);
    for (int i = 0; i < units.count; ++i)
        units.elements[i].listed_unit->FUN_00410640(on, 0);
}

// Its units' hit points, the most they can have, how many they are, and
// what slot 351 says of them, -1 if it says so of all

void UnitList::FUN_004c2eb0(int *hp, int *max_hp, int *count, int *ammo)
{
    *hp = 0;
    *max_hp = 0;
    *ammo = -1;
    *count = units.count;
    for (int i = 0; i < units.count; ++i) {
        *hp += units.elements[i].listed_unit->GetHP();
        *max_hp += units.elements[i].listed_unit->max_hp();
        int left = units.elements[i].listed_unit->FUN_00415120();
        if (left != -1) {
            if (*ammo == -1)
                *ammo = 0;
            *ammo += left;
        }
    }
}

CActive *UnitList::FUN_004c2f70()
{
    if (units.count)
        return units.elements[field_128].listed_unit;
    return 0;
}

// Whether a unit is in its place: +4 and +6 from the first, in its layer

int UnitList::FUN_004c37c0(int index)
{
    UnitListEntry *element = &units.elements[index];
    MapObject *unit = element->listed_unit;
    MapObject *first = units.elements->listed_unit;
    if ((high_byte(unit->position.x)) - (high_byte(first->position.x)) == element->field_4.field_0
        && (high_byte(unit->position.y)) - (high_byte(first->position.y)) == element->field_4.field_2
        && !((first->position.z ^ unit->position.z) & 0xe000))
        return 1;
    return 0;
}

void UnitList::FUN_004c4150(CActive *unit)
{
    FUN_004c25a0(unit, 1, 1, 0);
}

// Its units into another list, those that move aside

int UnitList::FUN_004c4170(UnitList *list, int b)
{
    if (!list || list == this)
        return 0;
    int count = units.count;
    for (int i = 0; i < count;) {
        if (!units.elements[i].listed_unit->IsMoving()) {
            CActive *unit = units.elements[i].listed_unit;
            if (unit)
                ++unit->references;
            FUN_004c25a0(unit, 0, 0, 0);
            unit->set_leader(list, 1);
            --count;
            release(unit);
        } else {
            ++i;
        }
    }
    if (!units.count)
        FUN_00476a20(0);
    flags &= ~2;
    return 1;
}

int UnitList::FUN_004c4260()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < units.count; ++i) {
        sum += units.elements[i].listed_unit->position.x;
        ++count;
    }
    return sum / count;
}

int UnitList::FUN_004c4290()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < units.count; ++i) {
        sum += units.elements[i].listed_unit->position.y;
        ++count;
    }
    return sum / count;
}

void UnitList::FUN_004c48f0(int a)
{
    CActive::end_command(field_150, a);
    clear(field_150, DAT_00733590);
}

// Whose side an object is on, whether its player sees it

int UnitList::FUN_004c49c0(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_enemy(object->player_part());
    return 0;
}

int UnitList::FUN_004c4a40(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_neutral(object->player_part());
    return 0;
}

int UnitList::FUN_004c4ac0(MapObject *object)
{
    if (object && object->player_part())
        return player_part()->is_friend(object->player_part());
    return 0;
}

int UnitList::FUN_004c4b40(PlacedObject *object)
{
    if (object) {
        WORD side = player_part()->player->player_bit;
        return object->FUN_0054b6c0(side);
    }
    return 0;
}

// Its level's edges, inside the border: left, top, right and bottom

int UnitList::FUN_004c4ba0()
{
    int edge = player_part()->get_level()->edges.left;
    return edge + player_part()->get_level()->border + 1;
}

int UnitList::FUN_004c4c00()
{
    int edge = player_part()->get_level()->edges.top;
    return edge + player_part()->get_level()->border + 1;
}

int UnitList::FUN_004c4c60()
{
    int edge = player_part()->get_level()->edges.right;
    return edge - player_part()->get_level()->border - 1;
}

int UnitList::FUN_004c4cc0()
{
    int edge = player_part()->get_level()->edges.bottom;
    return edge - player_part()->get_level()->border - 1;
}

static inline int apart(int a, int b)
{
    int d = a - b;
    return d < 0 ? -d : d;
}

int UnitList::FUN_004c4d30(int x, int y)
{
    MapObject *first = units.elements->listed_unit;
    int down = apart(high_byte(first->position.y), y);
    int along = apart(high_byte(first->position.x), x);
    if (along < down)
        return along / 2 + down;
    return down / 2 + along;
}

int UnitList::FUN_004c4d90()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->FUN_0049bd90_s131())
            return 1;
    return 0;
}

int UnitList::FUN_004c4de0()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->FUN_0049bd90_s132())
            return 1;
    return 0;
}

int UnitList::FUN_004c4e30()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->FUN_0049bd90_s133())
            return 1;
    return 0;
}

int UnitList::FUN_004c4e80()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->FUN_0049bd90_s134())
            return 1;
    return 0;
}

int UnitList::FUN_004c6590()
{
    for (int i = 0; i < units.count; ++i)
        if (units.elements[i].listed_unit->IsMoving())
            return 1;
    return 0;
}

void UnitList::FUN_004c5160()
{
    for (int i = 0; i < units.count; ++i) {
        units.elements[i].field_4.field_0 = i % 4;
        units.elements[i].field_4.field_2 = i / 4;
    }
}

// Its speeds, by the kinds of ground; the last three are a unit's own where
// the list has 0

const int *UnitList::FUN_004c5400(CActive *unit)
{
    DAT_0076cee0[0] = speeds[0];
    DAT_0076cee0[1] = speeds[1];
    DAT_0076cee0[2] = speeds[2];
    DAT_0076cee0[3] = speeds[3];
    DAT_0076cee0[4] = speeds[4];
    if (!speeds[4])
        DAT_0076cee0[4] = unit->entry_values[35];
    DAT_0076cee0[5] = speeds[5];
    if (!speeds[5])
        DAT_0076cee0[5] = unit->entry_values[36];
    DAT_0076cee0[6] = speeds[6];
    return DAT_0076cee0;
}

void UnitList::FUN_004c54b0(int on)
{
    for (int i = 0; i < units.size(); ++i) {
        if (on) {
            units[i].field_14 |= 1;
            // The game takes the unit's place from itself, so always 0
            units[i].field_4.field_0 = (units[i].listed_unit->position.x
                                        - units[i].listed_unit->position.x) >> 8;
            units[i].field_4.field_2 = (units[i].listed_unit->position.y
                                        - units[i].listed_unit->position.y) >> 8;
        } else {
            units[i].field_14 &= ~1;
        }
    }
}

void UnitList::FUN_004c5ae0(CActive *)
{
    FUN_004c3680();
}

void UnitList::FUN_004c5af0(CountedObject *unit)
{
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == unit) {
            units.elements[i].field_14 |= 4;
            units.elements[i].field_14 &= ~0x10;
        }
    }
}

int UnitList::FUN_004c5b40(CActive *unit, CActive *other)
{
    if (unit->FUN_0040def0() != other->FUN_0040def0())
        return 0;
    int found = -1;
    for (int i = 0; i < units.count; ++i) {
        if (units.elements[i].listed_unit == other && units.elements[i].field_14 & 4)
            return 0;
        if (units.elements[i].listed_unit == unit)
            found = i;
    }
    if (found >= 0)
        units.elements[found].field_14 |= 0x10;
    return 1;
}

int UnitList::FUN_004c6730()
{
    return high_byte(units.elements->listed_unit->position.x);
}

int UnitList::FUN_004c6750()
{
    return high_byte(units.elements->listed_unit->position.y);
}

int UnitList::FUN_004c6770()
{
    return units.elements->listed_unit->position.z >> 13;
}

// The places turned, by the angle: a quarter, a half, three quarters

void UnitList::FUN_004c6b00(int angle)
{
    int i;
    switch (angle) {
    case 0x40:
        for (i = 0; i < units.count; ++i) {
            short x = units.elements[i].field_4.field_0;
            units.elements[i].field_4.field_0 = units.elements[i].field_4.field_2;
            units.elements[i].field_4.field_2 = -x;
        }
        break;
    case 0x80:
        for (i = 0; i < units.count; ++i)
            units.elements[i].field_4.field_0 = -units.elements[i].field_4.field_0;
        break;
    case 0xc0:
        for (i = 0; i < units.count; ++i) {
            short x = units.elements[i].field_4.field_0;
            units.elements[i].field_4.field_0 = -units.elements[i].field_4.field_2;
            units.elements[i].field_4.field_2 = x;
        }
        break;
    }
}

// Set of a speed and its third in what the search is given
static __forceinline void fill_speeds(Type_00564e10 &speeds, const DWORD *by_kind)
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
// here, the units' own tiles taken as free, and where it leads (+0x144) is
// where the others' places are counted from. At a building's way in, the
// search goes on from the building's point behind it, three steps at most.
void UnitList::FUN_004c3840(int x, int y, int layer)
{
    if (units.count == 0) {
        field_138 = x;
        field_144 = x;
        field_13c = y;
        field_148 = y;
        field_140 = layer;
        field_14c = layer;
        return;
    }
    if (!(native_flags & 1) && !(native_flags & 0x10000000)) {
        FUN_004c3370(1);
        WORD limits[8];
        limits[0] = 0;
        limits[1] = 0x40;
        limits[2] = 0x100;
        limits[3] = 0x1000;
        limits[4] = 0xffff;
        limits[5] = 0xffff;
        limits[6] = 0xffff;
        limits[7] = 0;
        Type_00564e10 speeds;
        fill_speeds(speeds, this->speeds);
        RegionArray regions;
        regions.start();
        __try {
            MapObject *first = units.elements->listed_unit;
            field_130 = FUN_00564e10(high_byte(first->position.x), high_byte(first->position.y),
                                     first->position.z >> 13, x, y, layer,
                                     this->native_flags & 4 ? 2 : this->speeds[4] != 0, &speeds, limits, &regions);
        } __except (1) {
            field_130 = 0;
        }
        regions.FUN_0063b4f0(0, -1, 1);
        field_144 = high_byte(units.elements->listed_unit->position.x);
        field_148 = high_byte(units.elements->listed_unit->position.y);
        field_14c = units.elements->listed_unit->position.z >> 13;
        field_138 = x;
        field_13c = y;
        field_140 = layer;
        unsigned __int64 route = field_130;
        int i;
        for (i = 0; i < route >> 59; ++i)
            step(field_144, field_148, (int)(route >> i * 3) & 7);
        if (occupant(field_144, field_148, field_14c) == 4) {
            CountedObject *object = 0;
            FUN_005488c0(field_144, field_148, field_14c, &object);
            if (IS_A(object, OBJECT_BUILDING)) {
                Building *building = ((Building *)object)->FUN_00430d00();
                if (building)
                    ++building->references;
                if (building) {
                    Position point(0, 0, 0);
                    int direction;
                    building->FUN_005e4480_s331(&point, &direction);
                    field_144 = point.x >> 8;
                    field_148 = point.y >> 8;
                    field_14c = building->position.z >> 13;
                    unsigned __int64 on = 0;
                    __try {
                        on = FUN_00564e10(point.x >> 8, point.y >> 8,
                                          building->position.z >> 13, x, y, layer,
                                          this->native_flags & 4 ? 2 : this->speeds[4] != 0, &speeds, limits,
                                          &regions);
                    } __except (1) {
                    }
                    for (int n = 0; n < ((int)(on >> 59) < 3 ? (int)(on >> 59) : 3); ++n)
                        step(field_144, field_148, (int)(on >> n * 3) & 7);
                    release(building);
                }
            }
            release(object);
        }
        for (i = 0; i < units.count; ++i) {
            units.elements[i].field_14 |= 0x20;
            send(i, field_144, field_148, field_14c);
        }
        FUN_004c3680();
        for (i = 0; i < units.count; ++i) {
            if (!units.elements[i].listed_unit->IsMoving() && FUN_004c37c0(i)
                && FUN_004c51b0(i, field_130, high_byte(units.elements[i].listed_unit->position.x),
                                high_byte(units.elements[i].listed_unit->position.y),
                                units.elements[i].listed_unit->position.z >> 13)
                && !(units.elements[i].field_14 & 0x10))
                units.elements[i].field_14 |= 8;
            else
                units.elements[i].field_14 &= ~8;
        }
        for (i = 0; i < units.count; ++i)
            units.elements[i].field_14 &= ~0x14;
        destruct_array(&regions, &RegionArray::vftable, (Counted **)0);
    } else {
        field_138 = x;
        field_144 = x;
        field_13c = y;
        field_148 = y;
        field_140 = layer;
        field_14c = layer;
        for (int i = 0; i < units.count; ++i)
            send(i, x, y, layer);
    }
}

// A command waiting (+0xd4) is given; units marked to leave (bit 6) leave as
// they stop. Once all have arrived (bit 2), the first one's route leads on;
// with nowhere left to go, those not in their places are sent to them. If any
// of this faults, the list is taken as empty.
int UnitList::FUN_004c42c0(int)
{
    __try {
        UnitCommand *command = this->command;
        if (command) {
            ++command->references;
            clear(this->command, DAT_00733590);
            give_command(command);
            release(command);
        }
        int i;
        if (units.count) {
#ifdef PORT
            int stopped = g_scripts_stopped;
#endif
            FUN_006ce4f0(script);
#ifdef PORT
            if (g_scripts_stopped != stopped)   // its fault, which goes to the handler
                return 0;
#endif
            int arrived = 1;
            for (i = 0; i < units.count; ++i) {
                if (units.elements[i].listed_unit->IsMoving()) {
                    units.elements[i].field_14 &= ~0x10;
                } else if (units.elements[i].field_14 & 0x40) {
                    units.elements[i].field_14 &= ~0x40;
                    if (FUN_004c25a0(units.elements[i].listed_unit, 0, 0, 0)) {
                        --i;
                        continue;
                    }
                }
                if (!(units.elements[i].field_14 & 4))
                    arrived = 0;
            }
            if (arrived) {
                if (field_144 == field_138 && field_148 == field_13c && field_14c == field_140) {
                    if (native_flags & 0x20000000 && !LS_004c50f0() && !(native_flags & 0x10000000)) {
                        for (int n = 0; n < units.count; ++n) {
                            int x = within(units.elements[n].field_4.field_0 + field_138,
                                           units.elements[n].listed_unit->FUN_0049bd90_s91(),
                                           units.elements[n].listed_unit->FUN_0049bd90_s93());
                            int y = within(units.elements[n].field_4.field_2 + field_13c,
                                           units.elements[n].listed_unit->FUN_0049bd90_s92(),
                                           units.elements[n].listed_unit->FUN_0049bd90_s94());
                            DWORD kind = units.elements[n].listed_unit->entry_values[38] >> 3 & 7;
                            MapRegion *region = region_at(x, y, field_140, kind);
                            if (region && (region->field_10 >> 1 & 3) == kind && !FUN_004c37c0(n)) {
                                units.elements[n].field_14 &= ~4;
                                units.elements[n].field_14 &= ~0x20;
                                units.elements[n].listed_unit->MoveToPoint(x, y, field_14c);
                            }
                        }
                    }
                } else {
                    FUN_004c3840(field_138, field_13c, field_140);
                }
            }
            for (i = 0; i < units.count; ++i) {
                if (units.elements[i].field_14 & 0x10) {
                    units.elements[i].field_14 &= ~0x10;
                    units.elements[i].field_14 |= 0x20;
                    CActive *unit = units.elements[i].listed_unit;
                    unit->MoveToPoint(high_byte(unit->position.x), high_byte(unit->position.y),
                                      unit->position.z >> 13);
                }
            }
        } else {
            native_flags &= ~0x10;
        }
        if (flags & 2)
            return 1;
        LS_004c36d0();
        if (units.count)
            return 1;
    } __except (1) {
    }
    return 0;
}

void UnitList::LS_004c36d0()
{
    int count = units.count;
    for (int i = 0; i < count; )
        if (!units.elements[i].listed_unit->IsMoving()) {
            FUN_004c25a0(units.elements[i].listed_unit, 0, 0, 0);
            count--;
        } else {
            i++;
        }
    if (units.count == 0)
        FUN_00476a20(0);
}

extern "C" const WCHAR g_empty_wide_text[];  // no text

int UnitList::LS_004c3b50(int slot)
{
    if (script && slot >= 5 && slot < 0x8b) {
        const WCHAR *text;
        if (script->script.loaded->handlers.elements[slot].field_0)
            text = (const WCHAR *)script->script.loaded->FUN_006cfa00(slot, script->variables());
        else
            text = g_empty_wide_text;
        if (text && *text)
            return 1;
    }
    return 0;
}

int UnitList::LS_004c4970()
{
    return native_flags & 4;
}

int UnitList::LS_004c50f0()
{
    return native_flags & 1;
}

int UnitList::LS_004c56a0()
{
    for (int i = 0; i < units.count; i++)
        if (IS_A(units.elements[i].listed_unit, OBJECT_REPAIR_VEHICLE))
            return 1;
    return 0;
}

// A number kept within two others
extern "C" int __stdcall LS_004c7730(const int &value, const int &least, const int &most)
{
    if (value < least)
        return least;
    if (value > most)
        return most;
    return value;
}
