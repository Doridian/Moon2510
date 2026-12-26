// A player's part in a level (PlayerPart): its lists of buildings and
// vehicles, its money, its messages, the commands it carries out, and what
// it tells the game's interface, its AI and its player.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "index.h"
#include "game.h"
#include "mission.h"
#include "arrays.h"
#include "params.h"
#include "serial.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"

// The null object a slot is set to as it's let go of: 0, in .rdata
static CountedObject *const g_null_object_part = 0;

// How many of the world's ticks a second has (20)
extern "C" int g_ticks_a_second;

// By message, whether it's said through the player's part that's shown when
// this one isn't
extern "C" int g_messages_of_hidden_parts[24];

// The resources of a tile in money
extern "C" int g_resource_load;         // what ResourcesLeftInMoney divides by, and
extern "C" int g_money_per_load;        // multiplies by
extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

// --- the lists --------------------------------------------------------------

static __forceinline Building *building_at(ObjectArray *list, int index)
{
    return static_cast<Building *>(list->elements[index]);
}

// --- its fields -------------------------------------------------------------

void PlayerPart::set_message_time()
{
    message_time = (g_world_tick >> 6) & 0xff;
}

// The number of the lowest bit set, or 0
static __forceinline int bit_number(WORD bits)
{
    for (int i = 0; i < 16; i++)
        if (bits & (1 << i))
            return i;
    return 0;
}

extern "C" int __stdcall lowest_bit(WORD bits)
{
    return bit_number(bits);
}

static __forceinline void set_voice(MessageSoundArray *&slot, MessageSoundArray *voice)
{
    if (slot)
        slot->release_reference();
    slot = voice;
}

void PlayerPart::set_game_interface(GameInterface *game)
{
    game_interface = game;
    if (player) {
        if (game)
            player->is_shown = 1;
        else
            player->is_shown = 0;
    }
}

GameInterface *PlayerPart::get_game_interface()
{
    return game_interface;
}

void PlayerPart::set_level(Level *level, BYTE base)
{
    this->level = level;
    level_index = ::level_index(level);
    is_base = base;
}

int PlayerPart::get_level_index()
{
    return level_index;
}

ObjectArray **PlayerPart::get_sources()
{
    return &sources;
}

ObjectArray **PlayerPart::buildings_slot()
{
    return &buildings;
}

ObjectArray **PlayerPart::get_carried_buildings()
{
    return &carried_buildings;
}

ObjectArray **PlayerPart::get_copulas()
{
    return &copulas;
}

ObjectArray **PlayerPart::get_laser_walls()
{
    return &laser_walls;
}

UnitListArray **PlayerPart::groups_slot()
{
    return &unit_lists;
}

VehicleArray **PlayerPart::vehicles_slot()
{
    return &vehicles;
}

Building *PlayerPart::get_transport_centre()
{
    return transport_centre;
}

SortedNumberArray *PlayerPart::researched_items()
{
    return &player->research->buildings_by_level[level_index];
}

int PlayerPart::has_ai_bits(BYTE bits)
{
    return headquarters_tasks & bits;
}

// Whether an ally's part in the same level has its AI's bit 0
int PlayerPart::has_ally_with_ai()
{
    if (player->allies) {
        for (int i = 0; i < 16; i++)
            if ((player->allies & (1 << i)) && g_players[i]
                && g_players[i]->part_in(level_index)
                && g_players[i]->part_in(level_index)->ai
                && (g_players[i]->part_in(level_index)->ai->features & 1))
                return 1;
    }
    return 0;
}

// Its player, whose bit, number and friends it keeps, and the voice of the
// player's race while the player has a part shown
void PlayerPart::set_player(Player *player)
{
    this->player = player;
    if (player) {
        player_bit = player->player_bit;
        player_number = bit_number(player_bit);
        friends = player->friends;
        if (player->is_shown) {
            int entry = -1;
            switch (player->race) {
            case RACE_UCS:
                entry = g_parameters.special_entry_id(0xb);
                break;
            case RACE_ED:
                entry = g_parameters.special_entry_id(0xa);
                break;
            case RACE_LC:
                entry = g_parameters.special_entry_id(0xc);
                break;
            }
            if (entry != -1)
                set_voice(voice, load_message_sounds(entry));
            else
                set_voice(voice, (MessageSoundArray *)g_null_object_part);
        } else
            set_voice(voice, (MessageSoundArray *)g_null_object_part);
    }
    // The commands a script has to enable
    if (disabled_commands.index_of_called(0x12c) == -1)
        disabled_commands.insert_called(0x12c);
    if (disabled_commands.index_of_called(0x13a) == -1)
        disabled_commands.insert_called(0x13a);
    if (disabled_commands.index_of_called(0x13b) == -1)
        disabled_commands.insert_called(0x13b);
    if (disabled_commands.index_of_called(0x13c) == -1)
        disabled_commands.insert_called(0x13c);
    if (disabled_commands.index_of_called(0x13d) == -1)
        disabled_commands.insert_called(0x13d);
    if (disabled_commands.index_of_called(0x13e) == -1)
        disabled_commands.insert_called(0x13e);
    if (disabled_commands.index_of_called(0x13f) == -1)
        disabled_commands.insert_called(0x13f);
    enable_command_type(0x140, 0);
    enable_command_type(0x141, 0);
    enable_command_type(0x142, 0);
    enable_command_type(0x143, 0);
    enable_command_type(0x144, 0);
    enable_command_type(0x145, 0);
    enable_command_type(0x146, 0);
    enable_command_type(0x147, 0);
    enable_command_type(0x148, 0);
    enable_command_type(0x149, 0);
}

// --- money ------------------------------------------------------------------

void PlayerPart::receive_money(int amount, int reason)
{
    money += amount;
    statistics.money_by_reason[reason] += amount;
    statistics.money_by_reason[0] += amount;
}

void PlayerPart::refund(int amount, int reason)
{
    money += amount;
    statistics.money_by_reason[reason] -= amount;
    statistics.money_by_reason[4] -= amount;
}

// Money paid out, by reason
static __forceinline void pay(PlayerPart *part, int amount, int reason)
{
    part->money -= amount;
    part->statistics.money_by_reason[reason] += amount;
    part->statistics.money_by_reason[4] += amount;
}

static __forceinline void gain(PlayerPart *part, int amount)
{
    part->money += amount;
    part->statistics.money_by_reason[2] += amount;
    part->statistics.money_by_reason[0] += amount;
}

void PlayerPart::pay(int amount, int reason)
{
    ::pay(this, amount, reason);
}

void PlayerPart::take_money(int amount)
{
    money -= amount;
}

int PlayerPart::take_units_limit(int amount)
{
    if (player->has_units_limit()) {
        if (player->units_limit_left() >= amount) {
            player->use_units_limit(amount);
            return amount;
        }
        return 0;
    }
    return amount;
}

void PlayerPart::give_back_units_limit(int amount)
{
    if (player->has_units_limit())
        player->give_back_units_limit(amount);
}

void PlayerPart::take_back_added_money(int amount)
{
    money -= amount;
    statistics.money_by_reason[0] -= amount;
    statistics.money_by_reason[2] -= amount;
}

// The money it has, and what its buildings of the kinds 0xb and 0x1f hold
int PlayerPart::money_with_held()
{
    int held = 0;
    int i = -1;
    while (List<Inline>::next_live(buildings, i)) {
        Building *building = building_at(buildings, i);
        if (building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC)
            held += building->money;
    }
    return money + held;
}

int PlayerPart::score()
{
    int others_ac = statistics.vehicles_destroyed - statistics.vehicles_destroyed_by_player[player_number];
    int others_6c = statistics.buildings_destroyed - statistics.buildings_destroyed_by_player[player_number];
    int score = (statistics.vehicles_made + statistics.buildings_made * 2 + others_ac) * 2
        - (statistics.vehicles_destroyed_by_player[player_number]
           + statistics.buildings_destroyed_by_player[player_number]) * 3
        + (others_6c + statistics.research_done * 2) * 5 + statistics.vehicles_captured;
    if (others_6c + others_ac > statistics.vehicles_made + statistics.buildings_made)
        score += (others_6c - statistics.vehicles_made - statistics.buildings_made + others_ac) * 4;
    return score;
}

int __stdcall PlayerPart::light_of_day(int time)
{
    if (time > 0x46 && time <= 0x5f)
        return (time - 0x46) * 100 / 25;
    if (time > 0xb4 && time <= 0xd2)
        return (0xd2 - time) * 100 / 30;
    if (time > 0x5f && time <= 0xb4)
        return 100;
    return 0;
}

// --- its player's research --------------------------------------------------

void PlayerPart::lab_added(Building *lab)
{
    player->add_lab(lab);
}

void PlayerPart::lab_removed(Building *lab)
{
    player->remove_lab(lab);
}

SortedNumberArray *PlayerPart::get_open_items()
{
    return player->get_open_items();
}

ResearchQueue *PlayerPart::get_research_queue()
{
    return player->get_research_queue();
}

int PlayerPart::time_at_research_rate(int time)
{
    return player->time_at_research_rate(time);
}

// --- the commands -----------------------------------------------------------

// A command to the player carried out: the research queue (0x116 to 0x118),
// the production records (0x119, 0x11a), a unit's own (0x11b, 0x11c),
// diplomacy (0x11d to 0x120), money for an ally (0x122) and the transports'
// (0x124 to 0x126)
int PlayerPart::carry_out_player_command(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_RESEARCH_ITEM:
        player->research_item(command->parameter);
        return 1;
    case 0x153:
        player->take_out_of_queue(command->parameter);
        return 1;
    case 0x154:
        player->hold_or_go_on(command->parameter);
        return 1;
    case 0x155:
        player->remove_design(command->parameter);
        return 1;
    case 0x156:
        player->move_design(command->parameter,
                            (((((command->parameters[3] << 8) + command->parameters[2]) << 8)
                              + command->parameters[1]) << 8) + command->parameters[0]);
        return 1;
    case 0x157:
        if (command->target_object && (command->target_object->flags & FLAG_EXISTS)
            && IS_A(command->target_object, OBJECT_BUILDING))
            static_cast<Building *>(command->target_object)->change_weapon(
                command->parameters[0], command->parameters[1], command->entry,
                command->second_entry);
        return 1;
    case 0x158:
        if (command->target_object && (command->target_object->flags & FLAG_EXISTS)
            && IS_A(command->target_object, OBJECT_BUILDING))
            static_cast<Building *>(command->target_object)->buy_shield(command->parameter);
        return 1;
    case COMMAND_BUILD_FROM_ORBIT:
    case 0x161:
        player->carry_out_orbit_order(command, this);
        return 1;
    case 0x162:
        player->take_back_order(command->parameters[0], command->entry);
        return 1;
    case 0x163:
        player->is_research_paused = command->parameters[0];
        return 1;
    case 0x164:
        player->is_production_paused = command->parameters[0];
        return 1;
    case 0x165:
        buy_better_shields();
        return 1;
    case 0x159:
        make_enemy(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15a:
        make_neutral(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15b:
        offer_alliance(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15c:
        answer_alliance_offer(command->parameters[0], command->parameters[1], command->parameters[3]);
        return 1;
    case 0x15e:
        send_money(command->parameters[0], command->parameter);
        return 1;
    }
    return 0;
}

// An amount of money given to an ally's part in the same level, no more
// than there is
void PlayerPart::send_money(int player, int amount)
{
    if (this->player->can_give_money && (this->player->allies & (1 << player))) {
        if (money < amount)
            amount = money;
        if (amount > 0 && g_players[player]
            && g_players[player]->part_in(level_index)) {
            ::pay(this, amount, 13);
            gain(g_players[player]->part_in(level_index), amount);
        }
    }
}

// --- messages ---------------------------------------------------------------

void PlayerPart::say_for_unit(MessageSoundArray *voice, int message, int condition)
{
    if (message != -1 && voice && message_times.may_say(message)
        && !(level->mission->mission_flags & 4))
        say_unit_message(0, voice, message, condition);
}

void PlayerPart::say_for_unit_at(MessageSoundArray *voice, int message,
                                 const Position *position, int condition)
{
    if (message != -1 && voice && message_times.may_say(message)
        && !(level->mission->mission_flags & 4)) {
        player->keep_event_position(position);
        say_unit_message(0, voice, message, condition);
    }
}

// A message said, if it's long enough since it last was: through the
// player's part that's shown, for those that ask for it, and after three
// seconds if another was said since
extern "C" int g_speaks_fewer_messages;   // while set, the messages 9 to 11 aren't spoken

void PlayerPart::say(int message, int wait)
{
    if (game_interface) {
        if (message_times.may_say_message(message)) {
            if (wait && last_message_tick + g_ticks_a_second * 3 > g_world_tick) {
                waiting_messages.add(message, last_message_tick + g_ticks_a_second * 3 - g_world_tick);
                return;
            }
            last_message_tick = g_world_tick;
            if (voice && (message < 9 || message > 11 || !g_speaks_fewer_messages)
                && !(level->mission->mission_flags & 8))
                say_part_message(voice, message);
        }
    } else if (g_messages_of_hidden_parts[message] && player->is_shown
               && !(level->mission->mission_flags & 8)) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                player->part_in(level)->say(message, wait);
                return;
            }
    }
}

void PlayerPart::say_at(int message, const Position *position, int wait)
{
    if (game_interface) {
        if (message_times.may_say_message(message)) {
            player->keep_event_position(position);
            if (wait && last_message_tick + g_ticks_a_second * 3 > g_world_tick) {
                waiting_messages.add(message, last_message_tick + g_ticks_a_second * 3 - g_world_tick);
                return;
            }
            last_message_tick = g_world_tick;
            if (voice && (message < 9 || message > 11 || !g_speaks_fewer_messages)
                && !(level->mission->mission_flags & 8))
                say_part_message(voice, message);
        }
    } else if (g_messages_of_hidden_parts[message] && player->is_shown
               && !(level->mission->mission_flags & 8)) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                player->part_in(level)->say_at(message, position, wait);
                return;
            }
    }
}

// --- the game's interface ---------------------------------------------------

OrderedVehicleArray *PlayerPart::get_ordered_vehicles()
{
    return &player->ordered_vehicles;
}

void PlayerPart::ask_for_third_music()
{
    if (game_interface)
        game_interface->ask_for_third_music();
}

void PlayerPart::event_for_ai(int x, int y, int layer, int direction, int entry,
    CountedObject *object)
{
    ai->order_failed(x, y, layer, direction, entry, object);
}

void PlayerPart::show_reach_change(Building *building, int added)
{
    if (game_interface)
        game_interface->show_reach_change(building, added);
}

void PlayerPart::record_added(int id)
{
    if (game_interface)
        game_interface->record_added(id);
}

void PlayerPart::object_changed(CActive *unit, int change)
{
    if (game_interface)
        game_interface->object_changed(unit, change);
}

void PlayerPart::labs_changed()
{
    if (game_interface)
        game_interface->labs_changed();
}

void PlayerPart::building_enabled(int entry, int enabled)
{
    if (game_interface)
        game_interface->building_enabled(entry, enabled);
}

void PlayerPart::tell_interface_research_enabled(int item, int enabled)
{
    if (game_interface)
        game_interface->FUN_004edea0(item, enabled);
}

// --- its buildings ----------------------------------------------------------

void PlayerPart::change_designs(int id, int other, int change)
{
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        building_at(buildings, i)->production_record_changed(id, other, change);
    if (game_interface)
        game_interface->record_changed(id, other, change);
}

int PlayerPart::sum_of_sources()
{
    int i = -1;
    int sum = 0;
    while (List<Inline>::next_live(sources, i))
        sum += building_at(sources, i)->power_available();
    return sum;
}

int PlayerPart::count_transport_centres()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        if (building_at(buildings, i)->building_kind == BUILDING_TRANSPORT_CENTER)
            count++;
    return count;
}

void PlayerPart::set_can_send_money(int enabled)
{
    can_send_money = enabled;
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        building_at(buildings, i)->enable_sending_money(enabled);
}

int PlayerPart::count_harvesters()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(vehicles, i))
        if ((vehicles->elements[i]->class_bits() & 0x4c00101) == 0x4c00101
            && static_cast<CActive *>(vehicles->elements[i])->electronics != 0x400)
            count++;
    return count;
}

int PlayerPart::count_carriers()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(vehicles, i))
        if (IS_A(vehicles->elements[i], OBJECT_CARRIER)
            && static_cast<CActive *>(vehicles->elements[i])->electronics != 0x400)
            count++;
    return count;
}

int PlayerPart::count_working_mines()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(buildings, i)) {
        Building *building = building_at(buildings, i);
        if ((building->building_kind == BUILDING_MINE
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && building->is_to_be_on
            && building->is_on)
            count++;
    }
    return count;
}

int PlayerPart::count_working_transport_bases()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(buildings, i)) {
        Building *building = building_at(buildings, i);
        if ((building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && building->is_to_be_on
            && building->is_on)
            count++;
    }
    return count;
}

static __forceinline bool works(const Building *building)
{
    return building->is_to_be_on && building->is_on;
}

static __forceinline bool is_refinery(const Building *building)
{
    return (building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && works(building);
}

// How many of its buildings are refineries that work
static __forceinline int refineries(PlayerPart *part)
{
    int count = 0;
    int i = -1;
    while (((ListSlot *)&part->buildings)->next(&i))
        if (is_refinery(building_at(part->buildings, i)))
            count++;
    return count;
}

static __forceinline int mines(PlayerPart *part)
{
    int count = 0;
    int i = -1;
    while (((ListSlot *)&part->buildings)->next(&i)) {
        Building *building = building_at(part->buildings, i);
        if ((building->building_kind == BUILDING_MINE
            || building->building_kind == BUILDING_MINE_LC
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) && works(building))
            count++;
    }
    return count;
}

static __forceinline int harvesters(PlayerPart *part)
{
    int count = 0;
    int i = -1;
    while (((ListSlot *)&part->vehicles)->next(&i))
        if ((part->vehicles->elements[i]->class_bits() & 0x4c00101) == 0x4c00101
            && static_cast<CActive *>(part->vehicles->elements[i])->electronics != 0x400)
            count++;
    return count;
}

// Whether it has what mining takes, by its player's race
static __forceinline int can_mine(PlayerPart *part)
{
    switch (part->player->race) {
    case 3:
        return part->count_working_transport_bases() > 0;
    case 2:
        if (refineries(part) > 0 && mines(part) > 0 && part->count_carriers() > 0)
            return 1;
        break;
    case 1:
        if (refineries(part) > 0 && harvesters(part) > 0)
            return 1;
        break;
    }
    return 0;
}

// What its refineries hold
static __forceinline int held(PlayerPart *part)
{
    int sum = 0;
    int i = -1;
    while (((ListSlot *)&part->buildings)->next(&i)) {
        Building *building = building_at(part->buildings, i);
        if (is_refinery(building))
            sum += building->money_to_go + building->money;
    }
    return sum;
}

static __forceinline int worth(PlayerPart *part)
{
    int resources, count;
    switch (part->player->race) {
    case 2:
    case 3:
        resources = part->minable_resources(&count);
        break;
    default:
        return 0;
    case 1:
        resources = part->unseen_resources();
        break;
    }
    int loads;
    if (resources % g_resource_load)
        loads = resources / g_resource_load + 1;
    else
        loads = resources / g_resource_load;
    return g_money_per_load * loads + part->money + held(part);
}

// Whether it has money to send, and how much: its own, what its refineries
// hold, and what the resources left for it to mine are worth
int PlayerPart::has_money_to_send(int *money)
{
    *money = 0;
    if (!can_mine(this))
        return 0;
    int sum = worth(this);
    *money = sum;
    return sum > 0;
}

// --- the orbit's lists ------------------------------------------------------

void PlayerPart::send_money_from(Building *building)
{
    player->ask_for_money_transport(building);
}

void PlayerPart::money_transport_back(CActive *transport, Building *building, int loaded)
{
    player->money_transport_back(transport, building, loaded);
}

void PlayerPart::vehicle_destroyed(CActive *vehicle)
{
    player->vehicle_destroyed(vehicle);
}

void PlayerPart::money_transport_ended(CActive *transport)
{
    player->money_transport_ended(transport);
}

void PlayerPart::money_brought_to_orbit(CActive *transport)
{
    player->money_brought_to_orbit(transport);
}

void PlayerPart::send_orbit_transport_for(Building *building)
{
    player->send_orbit_transport_for(building);
}

void PlayerPart::order_from_orbit(CActive *building, int entry, int x, int y, int angle)
{
    player->order_from_orbit(building, entry, x, y, angle);
}

void PlayerPart::free_room_when_up(CActive *transport, int count, int speed)
{
    player->free_room_when_up(transport, count, speed);
}

void PlayerPart::add_order_without_command(CActive *vehicle)
{
    player->add_order_without_command(vehicle);
}

void PlayerPart::buy_sight_of(int player)
{
    this->player->buy_sight_of(player, this);
}

void PlayerPart::order_arrived(int a, int x, int y, int z, int angle, int number,
                               CountedObject *orderer)
{
    player->order_arrived(a, x, y, z, angle, number, orderer);
}

void PlayerPart::add_transport_from_orbit(CActive *transport)
{
    player->add_transport_from_orbit(transport);
}

int PlayerPart::time_between_parts(PlayerPart *from, PlayerPart *to)
{
    return player->time_between_parts(from, to);
}

// --- its lists' elements ----------------------------------------------------

// A unit's cost, less what it lacks of its shield, and those of what it
// carries: of a unit with a weapon, and of a minelayer
extern "C" int __stdcall unit_cost(CActive *unit)
{
    int cost = unit->entry_values[VALUE_COST];
    int shield = unit->entry_values[VALUE_SHIELD_GROUP];
    if (shield != -1 && unit->shield_entry != -1) {
        shield = (shield & 0xffff0000) + unit->shield_entry;
        if (shield != -1)
            cost += g_parameters.groups.elements[shield >> 16].entry((WORD)shield)->values->word
                - unit->shield_cost;
    }
    for (int i = 0; i < 4; i++) {
        MapObject *carried = unit->child(i);
        if (carried) {
            cost += carried->entry_values[VALUE_COST];
            carried = carried->child(0);
            if (carried)
                cost += carried->entry_values[VALUE_COST];
        }
    }
    return cost;
}

// The same for a unit that counts as military, 0 for another
static __forceinline int military_cost(CActive *unit)
{
    if ((unit->weapon_kinds() & 1)
        || IS_A(unit, OBJECT_MINELAYER))
        return unit_cost(unit);
    return 0;
}
extern "C" int __stdcall counted_unit_cost(CActive *unit)
{
    return military_cost(unit);
}

// A vehicle added: made (kind 0), made and counted in the units' limit already
// (1: it comes out of the building that made it), captured (2) or received
// from another player (3)
void PlayerPart::add_vehicle(CActive *vehicle, int kind, CountedObject *building)
{
    if (!vehicles)
        vehicles = new_array(vehicles);
    add(vehicles, vehicle);
    int amount;
    switch (kind) {
    case 0:
        if (player->has_units_limit() && (amount = counted_unit_cost(vehicle)) > 0)
            player->use_units_limit(amount);
    case 1:
        statistics.vehicles_made++;
        break;
    case 2:
        statistics.vehicles_captured++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->use_units_limit(amount);
        break;
    case 3:
        statistics.vehicles_received++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->use_units_limit(amount);
        break;
    }
    if (ai)
        ai->assign_made_unit(vehicle, building);
    if (game_interface) {
        game_interface->vehicle_added(vehicle, kind, building);
        return;
    }
    if (player->is_shown) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                PlayerPart *shown = player->part_in(level);
                shown->game_interface->vehicle_added(vehicle, kind, building);
                return;
            }
    }
}

void PlayerPart::remove_vehicle(CActive *vehicle, int kind)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(vehicles, i)) {
        hold(held, vehicles->elements[i]);
        if (held == vehicle) {
            ((ListSlot *)&vehicles)->let_go_at(i);
            break;
        }
    }
    int amount;
    switch (kind) {
    case 0:
        statistics.vehicles_lost++;
        statistics.vehicles_by_rank[vehicle->rank]++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->give_back_units_limit(amount);
        break;
    case 1:
        statistics.vehicles_lost_to_capture++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->give_back_units_limit(amount);
        break;
    case 2:
        statistics.vehicles_given_away++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->give_back_units_limit(amount);
        break;
    }
    if (ai)
        ai->vehicle_removed(vehicle);
    if (game_interface)
        game_interface->vehicle_removed(vehicle);
    release(held);
}

void PlayerPart::add_building(Building *building)
{
    if (!buildings) {
        ObjectArray *array = (ObjectArray *)allocate_cleared(sizeof(ObjectArray));
        buildings = array ? array->construct() : 0;
    }
    add(buildings, building);
    if (game_interface)
        game_interface->building_added(building);
    if (building->building_kind == BUILDING_SPACE_STATION)
        player->set_orbit_building(building);
    if (building->building_kind == BUILDING_SUPPLY_CENTER && objects_to_supply.count > 0) {
        int count = objects_to_supply.count;
        for (int i = 0; i < count; i++) {
            CountedObject *object = objects_to_supply.elements[i];
            if (object->flags & FLAG_EXISTS)
                building->add_waiting_unit(object, -1, 0);
        }
        objects_to_supply.set_size(0, -1, 1);
    }
    if (building->building_kind == BUILDING_TRANSPORT_CENTER) {
        if (!transport_centre) {
            hold(transport_centre, building);
            transport_centre->set_transport_centre_active(1);
        }
        if (is_base == 1 && !player->transport) {
            Transport *transport = static_cast<Transport *>(
                make_map_object(building->entry_values[0x110 / 4], this, 1));
            transport->come_down_to(building);
            player->set_transport(transport);
            release(transport);
        }
    }
    if (ai)
        ai->building_added(building);
}

void PlayerPart::remove_building(Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(buildings, i)) {
        hold(held, buildings->elements[i]);
        if (held == building) {
            ((ListSlot *)&buildings)->let_go_at(i);
            break;
        }
    }
    if (game_interface)
        game_interface->building_removed(building);
    if (building->building_kind == BUILDING_SPACE_STATION)
        player->forget_orbit_building(building);
    if (building->building_kind == BUILDING_TRANSPORT_CENTER && transport_centre == building) {
        clear(transport_centre, g_null_object_part);
        int j = -1;
        while (List<ByDestructor>::next_live(buildings, j))
            if (building_at(buildings, j)->building_kind == BUILDING_TRANSPORT_CENTER) {
                hold(transport_centre, building_at(buildings, j));
                transport_centre->set_transport_centre_active(1);
                break;
            }
    }
    if (ai)
        ai->building_removed(building);
    release(held);
}

void PlayerPart::add_carried_building(Building *carrier, Building *building, int told)
{
    if (!carried_buildings)
        carried_buildings = new_array(carried_buildings);
    add(carried_buildings, building);
    if (told && carrier)
        ai->building_part_added(carrier, building);
    if (game_interface)
        game_interface->object_added(building);
}

void PlayerPart::remove_carried_building(Building *, Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(carried_buildings, i)) {
        hold(held, carried_buildings->elements[i]);
        if (held == building) {
            List<ByDeleting>::remove(carried_buildings, i);
            break;
        }
    }
    if (game_interface)
        game_interface->object_removed(building);
    release(held);
}

void PlayerPart::remove_copula(CountedObject *object)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(copulas, i)) {
        hold(held, copulas->elements[i]);
        if (held == object) {
            List<Inline>::remove(copulas, i);
            break;
        }
    }
    release(held);
}

void PlayerPart::add_laser_wall(Building *building)
{
    if (!laser_walls)
        laser_walls = new_array(laser_walls);
    add(laser_walls, building);
    if (game_interface)
        game_interface->object_added(building);
}

void PlayerPart::remove_laser_wall(Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(laser_walls, i)) {
        hold(held, laser_walls->elements[i]);
        if (held == building) {
            List<ByDeleting>::remove(laser_walls, i);
            break;
        }
    }
    if (game_interface)
        game_interface->object_removed(building);
    release(held);
}

// A group, put before the first with a higher list_number, or the same
// and a higher entry
void PlayerPart::add_group(UnitList *unit)
{
    UnitListArray *array = unit_lists;
    if (!array) {
        if (!unit_lists) {
            UnitListArray *made = (UnitListArray *)allocate_cleared(sizeof(UnitListArray));
            unit_lists = made ? made->construct() : 0;
        }
        add(unit_lists, unit);
    } else {
        int count = array->count;
        for (int i = 0; i < count; i++) {
            UnitList *other = array->elements[i];
            if (unit->list_number < other->list_number
                || (unit->list_number == other->list_number && unit->entry_id < other->entry_id)) {
                insert_at(array, i, unit);
                goto added;
            }
        }
        if (!unit_lists)
            unit_lists = new_array(unit_lists);
        add(unit_lists, unit);
    }
added:
    if (game_interface)
        game_interface->unit_list_added(unit);
}

void PlayerPart::remove_group(UnitList *unit)
{
    UnitList *held = 0;
    int i = -1;
    while (List<Inline>::next_live(unit_lists, i)) {
        hold(held, unit_lists->elements[i]);
        if (held == unit) {
            List<ByDeleting>::remove(unit_lists, i);
            break;
        }
    }
    if (game_interface)
        game_interface->unit_list_removed(held);
    release(held);
}

// A research item its player now has
void PlayerPart::research_item_done(int item, int given)
{
    int i = -1;
    while (List<ByDestructor>::next_live(buildings, i))
        building_at(buildings, i)->item_researched(item);
    i = -1;
    while (List<ByDestructor>::next_live(carried_buildings, i))
        building_at(carried_buildings, i)->item_researched(item);
    i = -1;
    while (List<ByDestructor>::next_live(laser_walls, i))
        building_at(laser_walls, i)->item_researched(item);
    if (game_interface)
        game_interface->research_item_done(item, given);
    if (given == 0) {
        statistics.research_done++;
        if (player->labs_by_level[level_index] > 0)
            say(8, 0);
    }
}

void PlayerPart::give_building_number_back(MapObject *object, int value)
{
    for (SortedValues *values = sorted_values; values; values = values->next)
        if (((values->group_id ^ object->entry_id) & 0xffff0000) == 0) {
            if (values) {
                int index = values->values.index_of(value);
                if (index != -1)
                    values->values.remove_at(index);
            }
            return;
        }
}

// The building of kind 0x1d chosen, or another instead of it: whether one was
int PlayerPart::choose_transport_centre(Building *building, int chosen)
{
    if (chosen) {
        if (transport_centre)
            transport_centre->set_transport_centre_active(0);
        hold(transport_centre, building);
        return 1;
    }
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        if (building_at(buildings, i) != building
            && building_at(buildings, i)->building_kind == BUILDING_TRANSPORT_CENTER) {
            hold(transport_centre, building_at(buildings, i));
            transport_centre->set_transport_centre_active(1);
            return 1;
        }
    return 0;
}

void PlayerPart::make_transport(Building *building)
{
    Transport *transport = static_cast<Transport *>(
                make_map_object(building->entry_values[0x110 / 4], this, 1));
    transport->come_down_to(building);
    player->set_transport(transport);
    release(transport);
}

// The AI's features a bit of field_128 stands for
static __forceinline int ai_bits(BYTE bit)
{
    switch (bit) {
    case 1:
        return 0x1000;
    case 2:
        return 2;
    case 4:
        return 0x20000000;
    case 8:
        return 0x2000;
    default:
        return 0;
    }
}

int PlayerPart::set_ai_bit(BYTE bit, int set)
{
    if (set) {
        headquarters_tasks |= bit;
        return 1;
    }
    headquarters_tasks &= ~bit;
    ai->set_features(ai_bits(bit), 0);
    return 1;
}

int PlayerPart::set_ai_feature(BYTE bit, int set)
{
    ai->set_features(ai_bits(bit), set);
    return 1;
}

// The resources left in the cells of the level its player hasn't seen
int PlayerPart::unseen_resources()
{
    int sum = 0;
    int left = level->edges.left >> 2;
    int top = level->edges.top >> 2;
    int right = (level->edges.right - 1) >> 2;
    int bottom = (level->edges.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            WORD bits = g_unseen_cells[0][y][x];
            WORD seen = player->player_bit & bits;
            if (!seen) {
                RECT cell;
                cell.top = y * 4;
                cell.left = x * 4;
                cell.bottom = cell.top + 3;
                cell.right = cell.left + 3;
                for (int row = cell.top; row <= cell.bottom; row++)
                    for (int tile = cell.left; tile <= cell.right; tile++)
                        sum += g_resources[row][tile];
            }
        }
    return sum;
}

// minable_resources's: the tiles the mines can reach, kept between its calls
extern "C" SavedRectangleArray g_mineable_tiles;
extern "C" BYTE g_mineable_tiles_made;      // bit 0 once it's made
extern "C" BYTE g_searched_tiles[256][256];  // room the searches share (src/airways.cpp): here the tiles
                                            // counted already

void __cdecl destruct_mineable_tiles()
{
    destruct_array(&g_mineable_tiles, &RectangleArray::vftable, g_mineable_tiles.elements);
}

// What's left for the mines its buildings have, and how many mines: each
// one's own while there's one, else the resources within three
// tiles of any, each tile counted once
int PlayerPart::minable_resources(int *mines)
{
    if (!(g_mineable_tiles_made & 1)) {
        g_mineable_tiles_made |= 1;
        construct_array(&g_mineable_tiles);
        register_exit(destruct_mineable_tiles);
    }
    if (g_mineable_tiles.count > 0)
        g_mineable_tiles.count = 0;
    EmptyRect near_it;
    *mines = 0;
    int kind;
    switch (player->race) {
    case RACE_UCS:
        return 0;
    case RACE_ED:
        kind = 9;
        break;
    case RACE_LC:
        kind = 0x20;
        break;
    default:
        return 0;
    }
    int sum = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(buildings, i)) {
        Building *building = building_at(buildings, i);
        if (building->building_kind == kind && building->is_to_be_on && building->is_on) {
            int left_there = building->resources_left();
            if (left_there > 0) {
                sum += left_there;
                ++*mines;
                Level *level = this->level;
                int x = building->position.tile_x();
                int y = building->position.tile_y();
                near_it.left = x - 3;
                if (near_it.left < level->edges.left)
                    near_it.left = level->edges.left;
                near_it.top = y - 3;
                if (near_it.top < level->edges.top)
                    near_it.top = level->edges.top;
                near_it.right = x + 3;
                if (near_it.right >= level->edges.right)
                    near_it.right = level->edges.right - 1;
                near_it.bottom = y + 3;
                if (near_it.bottom >= level->edges.bottom)
                    near_it.bottom = level->edges.bottom - 1;
                int index = g_mineable_tiles.count;
                g_mineable_tiles.set_size(index + 1, -1, 1);
                g_mineable_tiles.elements[index] = near_it;
            }
        }
    }
    if (*mines <= 1)
        return sum;
    memset(g_searched_tiles, 0, sizeof g_searched_tiles);
    int resources = 0;
    for (int k = 0; k < g_mineable_tiles.count; k++)
        for (int y = g_mineable_tiles.elements[k].top; y <= g_mineable_tiles.elements[k].bottom; y++)
            for (int x = g_mineable_tiles.elements[k].left; x <= g_mineable_tiles.elements[k].right; x++)
                if (!g_searched_tiles[y][x]) {
                    g_searched_tiles[y][x] = 1;
                    resources += g_resources[y][x];
                }
    return resources;
}

int PlayerPart::has_no_enemy_left()
{
    for (int i = 0; i < 16; i++) {
        if ((g_players[i] && g_players[i]->part_in(level_index)
             && ((1 << i) & player->enemies))
            || ((1 << i) & player->neutrals)) {
            ObjectArray *&buildings = g_players[i]->part_in(level_index)->buildings;
            int j = -1;
            if (buildings) {
                if (!((ListSlot *)&buildings)->next(&j) && buildings) {
                    delete_array(buildings);
                    buildings = 0;
                }
                if (buildings)
                    return 0;
            }
            VehicleArray *&vehicles = g_players[i]->part_in(level_index)->vehicles;
            int k = -1;
            if (vehicles && !List<Inline>::next_live(vehicles, k) && vehicles) {
                delete_array(vehicles);
                vehicles = 0;
            }
            if (vehicles)
                return 0;
        }
    }
    return 1;
}

// Slot 291 of each of its units with lists
void PlayerPart::put_groups_from_save()
{
    int i = -1;
    while (List<Inline>::next_live(unit_lists, i))
        unit_lists->elements[i]->put_from_save();
}

void PlayerPart::remove_power_source(Building *building)
{
    int i = -1;
    while (List<Inline>::next_live(sources, i))
        if (sources->elements[i] == building) {
            List<Inline>::remove(sources, i);
            return;
        }
}

// Slot 7: its lists let go of, and its building of kind 0x1d
void PlayerPart::release_all()
{
    empty(sources);
    empty(buildings);
    empty(carried_buildings);
    empty(copulas);
    empty(laser_walls);
    empty(unit_lists);
    empty(vehicles);
    objects_to_supply.set_size(0, -1, 1);
    pending_orders.set_size(0, -1, 1);
    clear(transport_centre, g_null_object_part);
}

// --- commands to several objects --------------------------------------------

int PlayerPart::carry_out_for_objects(UnitCommand *command, OrderArray *objects)
{
    switch (command->type) {
    case COMMAND_CREATE_PLATOON:
        make_group(objects);
        return 1;
    case 0x15d:
        give_units(command->parameters[0], objects);
        return 1;
    case 0x15f:
        give_script(*(GUID *)command->parameters, objects);
        return 1;
    case COMMAND_ADD_UNIT_TO_SPECIAL_TAB: {
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *object = (CActive *)objects->elements[i];
            if ((object->flags & FLAG_EXISTS) && object->player_part() == this)
                player->change_special_tab(objects->elements[i], 1, -1);
        }
        break;
    }
    case COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB: {
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *object = (CActive *)objects->elements[i];
            if ((object->flags & FLAG_EXISTS) && object->player_part() == this)
                player->change_special_tab(objects->elements[i], 0, -1);
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}

void PlayerPart::give_units(int player, OrderArray *objects)
{
    if (this->player->can_give_units && (this->player->allies & (1 << player)) && g_players[player]
        && g_players[player]->part_in(level_index)) {
        PlayerPart *part = g_players[player]->part_in(level_index);
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *unit = static_cast<CActive *>(objects->elements[i]);
            if (unit->player_part() == this && (unit->flags & FLAG_EXISTS) && (unit->flags & FLAG_ON_MAP)
                && IS_A(unit, OBJECT_VEHICLE)) {
                if (part->player->has_units_limit()) {
                    int amount = military_cost(unit);
                    if (amount > part->player->units_limit_left())
                        continue;
                }
                unit->ChangePlayer(part, 1);
            }
        }
    }
}

// Its record brought up to date: the vehicles by rank, the sums, the
// score, and what it says of the player
PartStatistics *PlayerPart::bring_statistics_up_to_date()
{
    int i = -1;
    while (((ListSlot *)&vehicles)->next(&i)) {
        CActive *vehicle = static_cast<CActive *>(vehicles->elements[i]);
        if ((vehicle->flags & FLAG_EXISTS) && (vehicle->flags & FLAG_ON_MAP))
            statistics.vehicles_by_rank[vehicle->rank]++;
    }
    statistics.buildings_destroyed = 0;
    int j;
    for (j = 0; j < 16; j++)
        statistics.buildings_destroyed += statistics.buildings_destroyed_by_player[j];
    statistics.vehicles_destroyed = 0;
    for (j = 0; j < 16; j++)
        statistics.vehicles_destroyed += statistics.vehicles_destroyed_by_player[j];
    statistics.score = score();
    statistics.player_name.assign(player->name_characters());
    statistics.player_control = player->control;
    statistics.player_is_shown = player->is_shown;
    statistics.player_bit = player->player_bit;
    statistics.player_number = player_number;
    statistics.race = player->race;
    statistics.player_colour = player->colour;
    statistics.money = money;
    statistics.picture = player->get_picture();
    return &statistics;
}

// A building that gives power, put into its two lists
void PlayerPart::add_power_source(Building *building)
{
    if (!sources)
        sources = new_array(sources);
    add_inline(sources, building);
}

void PlayerPart::add_copula(CountedObject *object)
{
    if (!copulas)
        copulas = new_array(copulas);
    add_inline(copulas, object);
}

// The script under the id given to each of the objects that are live and
// this part's: to a vehicle, or to a unit with a list
void PlayerPart::give_script(GUID script, OrderArray *objects)
{
    if (memcmp(&script, &g_no_guid, sizeof script) == 0)
        return;
    ByteText name;
    __int64 found = g_index.stamp_of(
        g_index.name_of_id(&name, &script)->buffer->text);
    name.release();
    if (found == 0)
        return;
    int count = objects->count;
    for (int i = 0; i < count; i++) {
        CountedObject *object = objects->elements[i];
        UnitList *unit = static_cast<UnitList *>(object);
        if (unit->player_part() == this && (unit->flags & FLAG_EXISTS)
            && ((unit->flags & FLAG_ON_MAP) || IS_A(unit, OBJECT_UNIT_LIST))) {
            if ((unit->class_bits() & 0x400101) == 0x400101)
                unit->CActive::change_script(script);
            else if (IS_A(unit, OBJECT_UNIT_LIST))
                unit->change_script(script);
        }
    }
}

// --- its constructor and destructor -------------------------------------------

PlayerPart *PlayerPart::construct()
{
    ((SavedObject *)this)->construct();
    sources = 0;
    buildings = 0;
    carried_buildings = 0;
    copulas = 0;
    unit_lists = 0;
    vehicles = 0;
    message_times.construct();
    voice = 0;
    construct_array(&waiting_messages);
    construct_array(&objects_to_supply);
    construct_array(&pending_orders);
    transport_centre = 0;
    ai = 0;
    statistics.construct();
    laser_walls = 0;
    disabled_commands.elements = 0;
    disabled_commands.grow_by = 0;
    disabled_commands.room = 0;
    disabled_commands.count = 0;
    disabled_commands.is_before = is_less;
    set_vftable(&disabled_commands, &SortedNumberArray::vftable);
    set_vftable(this, &vftable);
    money = 0;
    player = 0;
    game_interface = 0;
    level = 0;
    level_index = 0;
    is_base = 0;
    player_bit = 0;
    player_number = 0;
    friends = 0;
    lent_view = 0;
    has_waiting_order = 0;
    last_message_tick = 0;
    sorted_values = 0;
    can_send_money = 1;
    headquarters_tasks = 0;
    is_in_statistics = 1;
    field_3c = 0;
    PartAi *made = (PartAi *)allocate_cleared(sizeof(PartAi));
    made = made ? made->construct(this) : 0;
    if (ai)
        ai->give_up();
    ai = made;
    near_building_turn = 0;
    starting_place_distance = 0x200;
    memset(building_recycle_percents, 0x32, sizeof building_recycle_percents);
    unit_recycle_percent = 0x32;
    return this;
}

PlayerPart *PlayerPart::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// A list's array given back, if it has one
template <class A>
static __forceinline void drop_list(A *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

static __forceinline void delete_words(SortedValues *words)
{
    if (words) {
        words->values.destruct();
        deallocate(words);
    }
}

void PlayerPart::destruct()
{
    set_vftable(this, &vftable);
    while (sorted_values) {
        SortedValues *next = sorted_values->next;
        delete_words(sorted_values);
        sorted_values = next;
    }
    disabled_commands.destruct();
    drop_list(laser_walls);
    statistics.player_name.release();
    statistics.player_name.buffer = 0;
    if (ai)
        ai->release_reference();
    let_go(transport_centre);
    pending_orders.destruct();
    objects_to_supply.destruct();
    waiting_messages.destruct();
    if (voice)
        voice->release_reference();
    message_times.destruct();
    drop_list(vehicles);
    drop_list(unit_lists);
    drop_list(copulas);
    drop_list(carried_buildings);
    drop_list(buildings);
    drop_list(sources);
    set_vftable(this, &ArrayRoot::vftable);
}

// --- units for its supply centers ------------------------------------------

// Kept waiting until there's such a building, once
template <class Release>
static __forceinline void keep_waiting(PlayerPart *part, CountedObject *object,
                                       Release *how)
{
    for (int i = 0; i < part->objects_to_supply.count; i++)
        if (part->objects_to_supply.elements[i] == object)
            return;
    add_inline(&part->objects_to_supply, object, how);
}

void PlayerPart::send_to_supply_building(CountedObject *object, int a)
{
    Building *building = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(buildings, i)) {
        Building *found = building_at(buildings, i);
        if (found->building_kind == BUILDING_SUPPLY_CENTER && found->has_waiting_unit(object)) {
            building = found;
            break;
        }
    }
    if (building) {
        building->add_waiting_unit(object, -1, a);
        return;
    }
    building = best_supply_building(object, 0);
    if (building) {
        building->add_waiting_unit(object, -1, a);
        return;
    }
    keep_waiting(this, object, (ByDestructor *)0);
}

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// The longer side and half the shorter
static __forceinline int distance(const Position &a, const Position &b)
{
    int y = magnitude(b.y - a.y);
    int x = magnitude(b.x - a.x);
    return x < y ? x / 2 + y : y / 2 + x;
}

// What a distance weighs: more by the cell the further it is
static __forceinline int distance_weight(int distance)
{
    if (distance <= 0x1000)
        return (distance >> 8) * 5;
    if (distance <= 0x2400)
        return (((distance - 0x1000) >> 8) + 8) * 10;
    if (distance <= 0x6400)
        return (((distance - 0x2400) >> 8) + 24) * 15;
    return ((distance - 0x6400) >> 8) * 25 + 1680;
}

static __forceinline int weight(const Position &a, const Position &b,
                                Building *building, int all, int idle)
{
    int away = distance(a, b);
    int waiting = building->waiting_orders.count;
    int time = distance_weight(away);
    return waiting * 10 - (idle + all) * 15 + time;
}

Building *PlayerPart::best_supply_building(CountedObject *object, Building *but)
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
    int best_all = 0;
    Building *best = 0;
    int least = 0x7fffffff;
    from.assign(&((MapObject *)object)->position);
    int i = -1;
    while (List<ByDeleting>::next_live(buildings, i)) {
        Building *building = building_at(buildings, i);
        int all, idle;
        if (building->building_kind != BUILDING_SUPPLY_CENTER || building == but)
            continue;
        building->count_supply_units(&all, &idle);
        if (!best) {
            best = building;
            best_all = all;
            to.assign(&building->position);
            least = weight(from, to, building, all, idle);
            continue;
        }
        if (best->is_on && !building->is_on)
            continue;
        if (building->is_on && !best->is_on) {
            best = building;
            best_all = all;
            to.copy(building->position);
            least = weight(from, to, building, all, idle);
            continue;
        }
        if (best_all > 0 && all == 0)
            continue;
        if (all > 0 && best_all == 0) {
            best = building;
            best_all = all;
            to.copy(building->position);
            least = weight(from, to, building, all, idle);
            continue;
        }
        to.copy(building->position);
        int found = weight(from, to, building, all, idle);
        if (found < least) {
            least = found;
            best = building;
            best_all = all;
        }
    }
    return best;
}

// An element of a building's orders, as a copy of it
struct OrderCopy {
    int words[sizeof(ObjectWithOrders) / 4];    // constructed by the copy alone

    __forceinline ObjectWithOrders *order()
    {
        return (ObjectWithOrders *)words;
    }
    __forceinline OrderCopy(const ObjectWithOrders *from)
    {
        order()->construct_copy(from);
    }
    __forceinline ~OrderCopy()
    {
        order()->weapons_supplied.destruct();
        let_go(order()->object);
    }
};

void PlayerPart::supply_units_again(Building *but, ObjectWithOrdersArray *objects)
{
    int count = objects->count;
    for (int i = 0; i < count; i++) {
        CountedObject *object = OrderCopy(&objects->elements[i]).order()->object;
        if (!(object->flags & FLAG_EXISTS))
            continue;
        Building *building = best_supply_building(object, but);
        if (building)
            building->add_waiting_unit(object, OrderCopy(&objects->elements[i]).order()->since_tick,
                                       OrderCopy(&objects->elements[i]).order()->goes_first);
        else
            keep_waiting(this, object, (ByDestructor *)0);
    }
}

void PlayerPart::supply_unit(Building *, CountedObject *object, int tick)
{
    if (!(object->flags & FLAG_EXISTS))
        return;
    Building *building = best_supply_building(object, 0);
    if (building) {
        building->add_waiting_unit(object, tick, 0);
        return;
    }
    keep_waiting(this, object, (Inline *)0);
}

// --- numbers and places for its buildings ----------------------------------

// Numbers for a group, none yet, as the game makes them inline
static __forceinline SortedValues *construct_numbers(SortedValues *numbers)
{
    construct_array(&numbers->values);
    numbers->values.is_before = is_less;
    numbers->group_id = -1;
    return numbers;
}

static __forceinline SortedValues *new_numbers()
{
    SortedValues *numbers = (SortedValues *)allocate_cleared(sizeof(SortedValues));
    return numbers ? construct_numbers(numbers) : 0;
}

// The lowest number from 1 that no building of the entry's group has in this
// part: kept, and given
int PlayerPart::take_building_number(Building *building)
{
    SortedValues *numbers;
    for (numbers = sorted_values; numbers; numbers = numbers->next)
        if (!((building->entry_id ^ numbers->group_id) & 0xffff0000))
            break;
    if (numbers) {
        int count = numbers->values.count;
        int last = 0;
        int i;
        for (i = 0; i < count; i++) {
            int number = numbers->values.elements[i];
            if (last + 1 < number) {
                if (i >= count)
                    break;
                last++;
                numbers->values.insert(last);
                return last;
            }
            last = number;
        }
        if (count > 0) {
            int number = numbers->values.elements[count - 1] + 1;
            int index = numbers->values.count;
            numbers->values.set_size_called(index + 1, -1, 1);
            numbers->values.elements[index] = number;
            return number;
        }
        numbers->values.insert(1);
        return 1;
    }
    SortedValues *made = new_numbers();
    made->group_id = building->entry_id;
    made->values.insert_grown(1);
    made->next = sorted_values;
    sorted_values = made;
    return 1;
}

// Whether the building can stand at a place, and put there if so
static __forceinline BYTE can_stand(Building *building, int x, int y)
{
    Position position(x, y, 0);
    return building->can_stand_at(&position, 0, 0);
}

// Its transport center; if there's none, one made of the first
// entry of that kind that the player can build in this level, by its starting
// point if there's one, else at the first place within the level's edges; 0
// if it has none, or no place
Building *PlayerPart::get_or_make_transport_centre()
{
    if (transport_centre)
        return transport_centre;
    const SortedNumberArray &entries = player->research->buildings_by_level[level_index];
    int count = entries.count;
    int i;
    for (i = 0; i < count; i++)
        if (g_parameters.values(entries.elements[i])[0x7c / 4].word == 0x1d)
            break;
    if (i < count) {
        MapObject *made = make_map_object(entries.elements[i], this, 1);
        Building *building = static_cast<Building *>(made);
        if (level->header.starting_points[player_number].start_flags & 1) {
            int x = level->header.starting_points[player_number].x + level->edges.left;
            int y = level->header.starting_points[player_number].y + level->edges.top;
            if (can_stand(building, x, y)) {
                building->put_at_tile(x, y, 0, 0, 1);
                release(building);
                return building;
            }
            for (int by = y - 2; by < y + 2; by++)
                for (int bx = x - 2; bx < x + 2; bx++)
                    if ((bx != x || by != y) && can_stand(building, bx, by)) {
                        building->put_at_tile(bx, by, 0, 0, 1);
                        release(building);
                        return building;
                    }
        }
        RECT edges = level->edges;
        int border = level->border;
        int left = edges.left + border + 2;
        int right = edges.right - border - 2;
        int bottom = edges.bottom - border - 2;
        for (int y = edges.top + border + 2; y < bottom; y++)
            for (int x = left; x < right; x++)
                if (can_stand(building, x, y)) {
                    building->put_at_tile(x, y, 0, 0, 1);
                    release(building);
                    return building;
                }
        release(building);
    }
    return 0;
}

// --- when its messages were last said ------------------------------------------

// The values of an entry given by its number among the sounds' entries
static __forceinline int *said_values(int number)
{
    int id = g_parameters.special_entry_id(number);
    return (int *)g_parameters.values(id);
}

MessageTimes *MessageTimes::construct()
{
    set_vftable(this, &vftable);
    int i;
    for (i = 0; i < 7; i++)
        last_said[i] = -10000;
    for (i = 0; i < 24; i++)
        part_last_said[i] = -10000;
    seconds_between = said_values(0xd);
    part_seconds_between = said_values(0xe);
    return this;
}

int MessageTimes::read(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        read_value(stream, last_said[i]);
    for (i = 0; i < 24; i++)
        read_value(stream, part_last_said[i]);
    seconds_between = said_values(0xd);
    part_seconds_between = said_values(0xe);
    return 1;
}

int MessageTimes::write(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        write_value(stream, last_said[i]);
    for (i = 0; i < 24; i++)
        write_value(stream, part_last_said[i]);
    return 1;
}

int MessageTimes::may_say(int message)
{
    if (((int)g_world_tick - last_said[message]) / g_ticks_a_second < seconds_between[message])
        return 0;
    last_said[message] = (int)g_world_tick;
    return 1;
}

int MessageTimes::may_say_message(int message)
{
    if (((int)g_world_tick - part_last_said[message]) / g_ticks_a_second < part_seconds_between[message])
        return 0;
    part_last_said[message] = (int)g_world_tick;
    return 1;
}
