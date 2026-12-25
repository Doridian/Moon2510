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
enum { PRODUCTS = 1 };                  // a group's type
// The values that PlayerResearch::add_up_costs reads (src/production.cpp): 4 and 5, a product's 25
enum { COST_VALUES = 5, SHIELD_VALUE = 25 };
// And OrderedVehicle::construct (src/orbit.cpp): a building's carrier, and a carrier's speed
enum { CARRIER_VALUE = 50, CARRIER_SPEED_VALUE = 31 };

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
// One that's brought from orbit, by a carrier that its entry names (NONE for the others,
// where the original looks as well)
bool comes_from_orbit(int id)
{
    if (!makes_building(id) || g_parameters.entry_by_id(id)->value_count <= CARRIER_VALUE)
        return false;
    int carrier = g_parameters.values(id)[CARRIER_VALUE].word;
    return is_entry(carrier) && g_parameters.entry_by_id(carrier)->value_count > CARRIER_SPEED_VALUE;
}
// What goes on another object: a weapon or other equipment. Mount's bit, a weapon's too
bool makes_equipment(int id) { return makes(id, 2) && g_parameters.entry_by_id(id)->value_count > COST_VALUES; }
// What a player's records are of: a unit's first part, of a group of those
bool is_product(int id)
{
    return makes(id, OBJECT_ACTIVE) && g_parameters.groups.elements[id >> 16].entry_type == PRODUCTS
           && g_parameters.entry_by_id(id)->value_count > SHIELD_VALUE;
}
// Added to the first of its group that an entry names (PlayerResearch::add_up_costs): NONE, or an entry's
// place in it, of which that function sees that there is one
bool is_shield(int place) { return place >= NONE && place <= 0xffff; }
// A product's shield. The original adds the place to -1 where a product takes none, and looks in group -1
bool fits_shield(int product, int place)
{
    return place == NONE || is_shield(place)
           && is_entry((g_parameters.values(product)[SHIELD_VALUE].word & 0xffff0000) + place);
}
bool is_player(int number) { return number < PLAYERS && g_players[number]; }

// What's wrong with each, for the log, or 0. All go by the order and the world alone,
// so that every machine refuses the same (docs/NETPLAY.md, "What's checked")

// The commands that a player carries out, not a unit (PlayerPart::carry_out_player_command
// and FUN_004c9910, src/part.cpp)
const char *wrong_in_player_command(const CommandMessage &command, int player)
{
    const BYTE *values = command.parameters;
    switch (command.command_type) {
    case COMMAND_RESEARCH_ITEM:
    case 0x153:
    case 0x154:
        return command.field_14 >= 0 && command.field_14 < g_parameters.items.count ? 0 : "no such research";
    case 0x157:                         // a building's weapon, and what's on it
        // (What's on it taken off alone is an order that the construction dialog can give, with NONE.
        // The original makes an object of NONE and calls a function of it (WeaponChange::own_tick,
        // src/effects.cpp): it's refused, and the weapon stays as it was)
        return values[1] < WEAPONS && (!(values[0] & 3) || makes_equipment(command.field_18))
               && ((values[0] & 3) != 3 || makes_equipment(command.field_1c))
               && (command.field_18 == NONE || makes_equipment(command.field_18))
               && (command.field_1c == NONE || makes_equipment(command.field_1c)) ? 0 : "no such weapon";
    case 0x158:                         // its shield: checked by the unit, but for its group
        return is_shield(command.field_14) ? 0 : "no such shield";
    case 0x159:                         // diplomacy: the player's own
    case 0x15a:
    case 0x15b:
        return values[0] == player && is_player(values[1]) ? 0 : "diplomacy of another player, or with none";
    case 0x15c:
        return values[1] == player && is_player(values[0]) ? 0 : "diplomacy of another player, or with none";
    case 0x15d:                         // units and money for another
    case 0x15e:
        return is_player(values[0]) ? 0 : "no such player";
    case COMMAND_BUILD_FROM_ORBIT:
        return comes_from_orbit(command.field_18) && values[2] == 0 ? 0 : "not from orbit, or not above ground";
    case 0x161:
        return comes_from_orbit(command.field_18) && values[2] == 0 && values[5] == 0 ? 0
            : "not from orbit, or not above ground";
    case 0x162:
        return values[0] < LEVELS ? 0 : "no such level";
    }
    return 0;
}

const char *wrong_in_command(const BYTE *bytes, int size, int player)
{
    const int head = offsetof(CommandMessage, numbers);
    CommandMessage command;
    if (size < head)
        return "too short";
    memcpy(&command, bytes, head);
    if (command.objects_change > 4 || size - head < command.number_count * 4)
        return "fewer units than it says";
    int type = command.command_type;
    // (the first of these has four numbers of its own there: TransportOrder)
    if (type != 0x15f && (command.field_18 != NONE && !is_entry(command.field_18)
                          || command.field_1c != NONE && !is_entry(command.field_1c)))
        return "no such entry";
    if (type == 0xae)                   // a player has left
        return command.parameters[0] < PLAYERS ? 0 : "no such player";
    if (type >= COMMAND_PAUSE && type <= 0xac)
        return 0;                       // (set_ticks_a_turn sets its own bounds)
    if (type == 0xad)                   // the ticks between two messages
        return command.field_14 >= 0 && command.field_14 <= 1000 ? 0 : "out of bounds";
    if (type >= COMMAND_CREATE_PLATOON && type <= COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB)
        return wrong_in_player_command(command, player);
    // Two sorts that the interface gives and the table of the types doesn't have: a unit made
    // (or not any more), by its record's number, and what's recorded. A factory given a number
    // of no record stops at it for good
    if (type == COMMAND_PRODUCE)
        return !command.parameters[0] || g_players[player]->research->record_by_id(command.field_14) ? 0
            : "no such record";
    if (type >= COMMAND_BEGIN_RECORD && type <= COMMAND_REPEAT_RECORD_EXECUTION)
        return 0;
    const CommandType *known = command_type_of(type);
    if (!known)
        return "no such type";
    const BYTE *values = command.parameters;
    switch (known->target_kind) {
    case ABOUT_POINT:
        return values[2] <= 1 ? 0 : "no such layer";
    case ABOUT_BUILDING_PLACE:
        // (the direction is 0 to 3 from the interface, an angle from a computer player)
        return values[2] <= 1 && (values[3] <= 3 || values[3] % 0x40 == 0) && makes_building(command.field_18) ? 0 : "no building, or no place for one";
    case ABOUT_AREA:
        return values[2] <= 1 && values[5] <= 1 ? 0 : "no such layer";
    }
    return 0;
}

const char *wrong_in_record(const BYTE *bytes, int size)
{
    const int head = offsetof(RecordMessage, name);
    RecordMessage record;
    if (size < head)
        return "too short";
    memcpy(&record, bytes, head);
    if (record.name_length < 0 || record.name_length > NAME_MOST || size - head < record.name_length * 2)
        return "a name longer than it is";
    if (!is_product(record.field_10))
        return "no product";
    if (!fits_shield(record.field_10, record.field_20))
        return "no such shield";
    for (const RecordMessage::Place &place : record.places)
        if (place.equipment != NONE && !makes_equipment(place.equipment)
            || place.entry_in_equipment != NONE && !makes_equipment(place.entry_in_equipment))
            return "no such equipment";
    return 0;
}

const char *wrong_in_files(const BYTE *bytes, int size)
{
    const int head = offsetof(PlayerFilesMessage, ids);
    int count;
    if (size < head)
        return "too short";
    memcpy(&count, bytes + offsetof(PlayerFilesMessage, id_count), 4);
    return count >= 0 && count <= FILES_MOST && size - head >= count * (int)sizeof(GUID) ? 0 : "fewer files than it says";
}

}

const char *moon_wrong_in_order(const BYTE *order, int size, int player)
{
    if (size < 1 || player < 0 || player >= PLAYERS)
        return "empty, or nobody's";
    if (*order == ORDER_FILES)          // (they may come before the player is there)
        return wrong_in_files(order, size);
    if (!is_player(player))
        return "the player isn't there";
    switch (*order) {
    case ORDER_COMMAND:
        return wrong_in_command(order, size, player);
    case ORDER_RECORD_ADDED:
    case ORDER_RECORD_CHANGED:
        return wrong_in_record(order, size);
    }
    return "no such kind of order";
}

bool moon_order_is_good(const BYTE *order, int size, int player)
{
    const char *wrong = moon_wrong_in_order(order, size, player);
    if (!wrong)
        return true;
    WORD type = 0;
    if (size > (int)offsetof(CommandMessage, parameters) && *order == ORDER_COMMAND)
        memcpy(&type, order + offsetof(CommandMessage, command_type), 2);
    moon_refused("an order of player %d's (kind %d, type %#x, %d bytes): %s", player, size ? *order : -1, type, size,
                 wrong);
    return false;
}
