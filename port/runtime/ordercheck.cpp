// The players' orders, looked through before they're carried out
// (GameInterface::message_received, src/received.cpp). The original carries out
// what comes: it reads as many numbers as a message says it has, and takes
// players, levels and entries for places in its arrays. What's refused here
// can't come from the game itself. That a player is allowed an order isn't
// asked: the world's code does (whose a unit is, what it costs), or doesn't.
#include <stddef.h>
#include <string.h>
#include <windows.h>
#include "received.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/interface.h"
#include "../../src/objectkind.h"
#include "../../src/params.h"
#include "../../src/player.h"
#include "../../src/research.h"

extern "C" CommandType *__stdcall command_type_of(int type);

namespace {

enum { ORDER_COMMAND, ORDER_RECORD_ADDED, ORDER_RECORD_CHANGED, ORDER_FILES };
enum { PLAYERS = 16, LEVELS = 4, WEAPONS = 4 };
enum { NAME_MOST = 255, FILES_MOST = 0x1000 };
enum { NONE = -1 };

// What a command is about, by its type (src/scriptunit.cpp hands them so to the scripts)
enum { ABOUT_POINT = 4, ABOUT_BUILDING_PLACE = 5, ABOUT_AREA = 6 };

// The original's own (is_entry, src/received.cpp) lets through negative ones
bool is_entry(int id)
{
    int group = id >> 16;
    return group >= 0 && group < g_parameters.groups.count
           && (id & 0xffff) < g_parameters.groups.elements[group].entry_count;
}
// An entry's value 0, what it makes, or 0: groups 7 to 10 hold data
int kind_of_entry(int id)
{
    if (!is_entry(id))
        return 0;
    int type = g_parameters.groups.elements[id >> 16].entry_type;
    return type >= 7 && type <= 10 ? 0 : g_parameters.values(id)->word;
}
bool makes(int id, int kind) { return (kind_of_entry(id) & kind) == kind; }

bool makes_building(int id) { return makes(id, OBJECT_BUILDING); }
// What goes on another object: a weapon or other equipment
bool makes_equipment(int id) { return makes(id, 2); }       // Mount's bit, a weapon's too
// Added to the first of its group that an entry names (PlayerResearch::add_up_costs): NONE, or an entry's
// place in it, of which that function sees that there is one
bool is_shield(int place) { return place >= NONE && place <= 0xffff; }
bool is_player(int number) { return number < PLAYERS && g_players[number]; }

// The commands that a player carries out, not a unit (PlayerPart::carry_out_player_command
// and FUN_004c9910, src/part.cpp)
bool player_command_is_good(const CommandMessage &command, int player)
{
    const BYTE *values = command.parameters;
    switch (command.command_type) {
    case COMMAND_RESEARCH_ITEM:
    case 0x153:
    case 0x154:
        return command.field_14 >= 0 && command.field_14 < g_parameters.items.count;
    case 0x157:                         // a building's weapon, and what's on it
        return values[1] < WEAPONS && (!(values[0] & 3) || makes_equipment(command.field_18))
               && ((values[0] & 3) != 3 || makes_equipment(command.field_1c))
               && (command.field_18 == NONE || makes_equipment(command.field_18))
               && (command.field_1c == NONE || makes_equipment(command.field_1c));
    case 0x158:                         // its shield: checked by the unit, but for its group
        return is_shield(command.field_14);
    case 0x159:                         // diplomacy: the player's own
    case 0x15a:
    case 0x15b:
        return values[0] == player && is_player(values[1]);
    case 0x15c:
        return values[1] == player && is_player(values[0]);
    case 0x15d:                         // units and money for another
    case 0x15e:
        return is_player(values[0]);
    case COMMAND_BUILD_FROM_ORBIT:
        return makes_building(command.field_18) && values[2] == 0;
    case 0x161:
        return makes_building(command.field_18) && values[2] == 0 && values[5] == 0;
    case 0x162:
        return values[0] < LEVELS;
    }
    return true;
}

bool command_is_good(const BYTE *bytes, int size, int player)
{
    const int head = offsetof(CommandMessage, numbers);
    CommandMessage command;
    if (size < head)
        return false;
    memcpy(&command, bytes, head);
    if (command.objects_change > 4 || size - head < command.number_count * 4)
        return false;
    int type = command.command_type;
    // (the first of these has four numbers of its own there: TransportOrder)
    if (type != 0x15f && (command.field_18 != NONE && !is_entry(command.field_18)
                          || command.field_1c != NONE && !is_entry(command.field_1c)))
        return false;
    if (type == 0xae)                   // a player has left
        return command.parameters[0] < PLAYERS;
    if (type >= COMMAND_PAUSE && type <= 0xac)
        return true;                    // (set_ticks_a_turn sets its own bounds)
    if (type == 0xad)                   // the ticks between two messages
        return command.field_14 >= 0 && command.field_14 <= 1000;
    if (type >= COMMAND_CREATE_PLATOON && type <= COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB)
        return player_command_is_good(command, player);
    // Two sorts that the interface gives and the table of the types doesn't have: a unit made
    // (or not any more), by its record's number, and what's recorded. A factory given a number
    // of no record stops at it for good
    if (type == COMMAND_PRODUCE)
        return !command.parameters[0] || g_players[player]->research->record_by_id(command.field_14);
    if (type >= COMMAND_BEGIN_RECORD && type <= COMMAND_REPEAT_RECORD_EXECUTION)
        return true;
    const CommandType *known = command_type_of(type);
    if (!known)
        return false;
    const BYTE *values = command.parameters;
    switch (known->target_kind) {
    case ABOUT_POINT:
        return values[2] <= 1;
    case ABOUT_BUILDING_PLACE:
        return values[2] <= 1 && values[3] <= 3 && makes_building(command.field_18);
    case ABOUT_AREA:
        return values[2] <= 1 && values[5] <= 1;
    }
    return true;
}

bool record_is_good(const BYTE *bytes, int size)
{
    const int head = offsetof(RecordMessage, name);
    RecordMessage record;
    if (size < head)
        return false;
    memcpy(&record, bytes, head);
    if (record.name_length < 0 || record.name_length > NAME_MOST || size - head < record.name_length * 2
        || !makes(record.field_10, OBJECT_ACTIVE) || !is_shield(record.field_20))
        return false;
    for (const RecordMessage::Place &place : record.places)
        if (place.equipment != NONE && !makes_equipment(place.equipment)
            || place.entry_in_equipment != NONE && !makes_equipment(place.entry_in_equipment))
            return false;
    return true;
}

bool files_are_good(const BYTE *bytes, int size)
{
    const int head = offsetof(PlayerFilesMessage, ids);
    int count;
    if (size < head)
        return false;
    memcpy(&count, bytes + offsetof(PlayerFilesMessage, id_count), 4);
    return count >= 0 && count <= FILES_MOST && size - head >= count * (int)sizeof(GUID);
}

bool is_good(const BYTE *order, int size, int player)
{
    if (size < 1 || player < 0 || player >= PLAYERS)
        return false;
    if (*order == ORDER_FILES)          // (they may come before the player is there)
        return files_are_good(order, size);
    if (!is_player(player))
        return false;
    switch (*order) {
    case ORDER_COMMAND:
        return command_is_good(order, size, player);
    case ORDER_RECORD_ADDED:
    case ORDER_RECORD_CHANGED:
        return record_is_good(order, size);
    }
    return false;
}

}

bool moon_order_is_good(const BYTE *order, int size, int player)
{
    if (is_good(order, size, player))
        return true;
    int type = 0;
    if (size > (int)offsetof(CommandMessage, parameters) && *order == ORDER_COMMAND)
        memcpy(&type, order + offsetof(CommandMessage, command_type), 2);
    moon_refused("an order of player %d's makes no sense: kind %d, type %#x, %d bytes", player,
                 size ? *order : -1, type, size);
    return false;
}
