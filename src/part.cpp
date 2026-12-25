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
extern "C" int DAT_00749010[24];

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

void PlayerPart::FUN_004c8100()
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

void PlayerPart::FUN_004c8230(GameInterface *game)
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

ObjectArray **PlayerPart::FUN_004cb630()
{
    return &field_34;
}

ObjectArray **PlayerPart::FUN_004cb640()
{
    return &field_280;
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

int PlayerPart::FUN_004cfa60(BYTE bits)
{
    return field_128 & bits;
}

// Whether an ally's part in the same level has its AI's bit 0
int PlayerPart::FUN_004c9000()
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
                entry = g_parameters.FUN_004ba710(0xb);
                break;
            case RACE_ED:
                entry = g_parameters.FUN_004ba710(0xa);
                break;
            case RACE_LC:
                entry = g_parameters.FUN_004ba710(0xc);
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

void PlayerPart::FUN_004c9150(int amount)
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
int PlayerPart::FUN_004c9280()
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

int PlayerPart::FUN_004c9540()
{
    int others_ac = statistics.vehicles_destroyed - statistics.vehicles_destroyed_by_player[player_number];
    int others_6c = statistics.buildings_destroyed - statistics.buildings_destroyed_by_player[player_number];
    int score = (statistics.vehicles_made + statistics.field_3c * 2 + others_ac) * 2
        - (statistics.vehicles_destroyed_by_player[player_number]
           + statistics.buildings_destroyed_by_player[player_number]) * 3
        + (others_6c + statistics.research_done * 2) * 5 + statistics.vehicles_made_kind_2;
    if (others_6c + others_ac > statistics.vehicles_made + statistics.field_3c)
        score += (others_6c - statistics.vehicles_made - statistics.field_3c + others_ac) * 4;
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

void PlayerPart::FUN_004c9660(Building *lab)
{
    player->FUN_0046e2f0(lab);
}

void PlayerPart::FUN_004c9680(Building *lab)
{
    player->FUN_0046e680(lab);
}

SortedNumberArray *PlayerPart::FUN_004c96a0()
{
    return player->get_open_items();
}

ResearchQueue *PlayerPart::get_research_queue()
{
    return player->get_research_queue();
}

int PlayerPart::time_at_research_rate(int time)
{
    return player->FUN_0046f0d0(time);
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
        player->FUN_0046e880(command->parameter);
        return 1;
    case 0x153:
        player->FUN_0046ea90(command->parameter);
        return 1;
    case 0x154:
        player->FUN_0046ec50(command->parameter);
        return 1;
    case 0x155:
        player->FUN_0046f8c0(command->parameter);
        return 1;
    case 0x156:
        player->FUN_0046f910(command->parameter,
                             (((((command->parameters[3] << 8) + command->parameters[2]) << 8)
                               + command->parameters[1]) << 8) + command->parameters[0]);
        return 1;
    case 0x157:
        if (command->target_object && (command->target_object->flags & FLAG_EXISTS)
            && IS_A(command->target_object, OBJECT_BUILDING))
            static_cast<Building *>(command->target_object)->FUN_00410d60(
                command->parameters[0], command->parameters[1], command->field_1c,
                command->field_20);
        return 1;
    case 0x158:
        if (command->target_object && (command->target_object->flags & FLAG_EXISTS)
            && IS_A(command->target_object, OBJECT_BUILDING))
            static_cast<Building *>(command->target_object)->FUN_00411b30(command->parameter);
        return 1;
    case COMMAND_BUILD_FROM_ORBIT:
    case 0x161:
        player->FUN_00471870(command, this);
        return 1;
    case 0x162:
        player->FUN_00472070(command->parameters[0], command->field_1c);
        return 1;
    case 0x163:
        player->is_research_paused = command->parameters[0];
        return 1;
    case 0x164:
        player->is_production_paused = command->parameters[0];
        return 1;
    case 0x165:
        LS_004c9dd0();
        return 1;
    case 0x159:
        FUN_0046fe00(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15a:
        FUN_0046ff00(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15b:
        FUN_00470000(command->parameters[0], command->parameters[1]);
        return 1;
    case 0x15c:
        FUN_00470130(command->parameters[0], command->parameters[1], command->parameters[3]);
        return 1;
    case 0x15e:
        FUN_004ca760(command->parameters[0], command->parameter);
        return 1;
    }
    return 0;
}

// An amount of money given to an ally's part in the same level, no more
// than there is
void PlayerPart::FUN_004ca760(int player, int amount)
{
    if (this->player->field_290 && (this->player->allies & (1 << player))) {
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

void PlayerPart::FUN_004cb390(MessageSoundArray *voice, int message, int condition)
{
    if (message != -1 && voice && message_times.may_say(message)
        && !(level->mission->mission_flags & 4))
        say_unit_message(0, voice, message, condition);
}

void PlayerPart::FUN_004cb3d0(MessageSoundArray *voice, int message,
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
        if (message_times.FUN_0054fab0(message)) {
            if (wait && last_message_tick + g_ticks_a_second * 3 > g_world_tick) {
                waiting_messages.add(message, last_message_tick + g_ticks_a_second * 3 - g_world_tick);
                return;
            }
            last_message_tick = g_world_tick;
            if (voice && (message < 9 || message > 11 || !g_speaks_fewer_messages)
                && !(level->mission->mission_flags & 8))
                say_part_message(voice, message);
        }
    } else if (DAT_00749010[message] && player->is_shown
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
        if (message_times.FUN_0054fab0(message)) {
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
    } else if (DAT_00749010[message] && player->is_shown
               && !(level->mission->mission_flags & 8)) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                player->part_in(level)->say_at(message, position, wait);
                return;
            }
    }
}

// --- the game's interface ---------------------------------------------------

OrderedVehicleArray *PlayerPart::FUN_004cb650()
{
    return &player->ordered_vehicles;
}

void PlayerPart::FUN_004cb660()
{
    if (game_interface)
        game_interface->ask_for_third_music();
}

void PlayerPart::FUN_004cc8e0(int x, int y, int layer, int direction, int entry,
    CountedObject *object)
{
    ai->FUN_00585140(x, y, layer, direction, entry, object);
}

void PlayerPart::FUN_004cc910(Building *building, int added)
{
    if (game_interface)
        game_interface->FUN_00489510(building, added);
}

void PlayerPart::FUN_004cdb90(int id)
{
    if (game_interface)
        game_interface->record_added(id);
}

void PlayerPart::FUN_004cdbb0(CActive *unit, int change)
{
    if (game_interface)
        game_interface->object_changed(unit, change);
}

void PlayerPart::labs_changed()
{
    if (game_interface)
        game_interface->labs_changed();
}

void PlayerPart::FUN_004cdbe0(int entry, int enabled)
{
    if (game_interface)
        game_interface->building_enabled(entry, enabled);
}

void PlayerPart::FUN_004cdc00(int item, int enabled)
{
    if (game_interface)
        game_interface->FUN_005e4480(item, enabled);
}

// --- its buildings ----------------------------------------------------------

void PlayerPart::change_designs(int id, int other, int change)
{
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        building_at(buildings, i)->FUN_0042f650(id, other, change);
    if (game_interface)
        game_interface->record_changed(id, other, change);
}

int PlayerPart::FUN_004ce120()
{
    int i = -1;
    int sum = 0;
    while (List<Inline>::next_live(sources, i))
        sum += building_at(sources, i)->FUN_00422d30();
    return sum;
}

int PlayerPart::FUN_004cf2d0()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        if (building_at(buildings, i)->building_kind == BUILDING_TRANSPORT_CENTER)
            count++;
    return count;
}

void PlayerPart::FUN_004cf960(int enabled)
{
    can_send_money = enabled;
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        building_at(buildings, i)->FUN_00423d00(enabled);
}

int PlayerPart::FUN_004d0190()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(vehicles, i))
        if ((vehicles->elements[i]->class_bits() & 0x4c00101) == 0x4c00101
            && static_cast<CActive *>(vehicles->elements[i])->electronics != 0x400)
            count++;
    return count;
}

int PlayerPart::FUN_004d02c0()
{
    int count = 0;
    int i = -1;
    while (List<Inline>::next_live(vehicles, i))
        if (IS_A(vehicles->elements[i], OBJECT_CARRIER)
            && static_cast<CActive *>(vehicles->elements[i])->electronics != 0x400)
            count++;
    return count;
}

int PlayerPart::FUN_004d03f0()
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

int PlayerPart::FUN_004d0520()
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
        return part->FUN_004d0520() > 0;
    case 2:
        if (refineries(part) > 0 && mines(part) > 0 && part->FUN_004d02c0() > 0)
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
        resources = part->FUN_004cfcc0(&count);
        break;
    default:
        return 0;
    case 1:
        resources = part->FUN_004cfba0();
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
int PlayerPart::FUN_004d0640(int *money)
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
    player->FUN_00470410(building);
}

void PlayerPart::FUN_004ce240(CActive *transport, Building *building, int loaded)
{
    player->FUN_004706b0(transport, building, loaded);
}

void PlayerPart::FUN_004ce260(CActive *vehicle)
{
    player->FUN_004709e0(vehicle);
}

void PlayerPart::FUN_004ce280(CActive *transport)
{
    player->FUN_00471430(transport);
}

void PlayerPart::FUN_004ce2a0(CActive *transport)
{
    player->FUN_00471490(transport);
}

void PlayerPart::FUN_004ce2c0(Building *building)
{
    player->FUN_00471650(building);
}

void PlayerPart::FUN_004ce2e0(CActive *building, int entry, int x, int y, int angle)
{
    player->FUN_00472170(building, entry, x, y, angle);
}

void PlayerPart::FUN_004ce310(CActive *transport, int count, int speed)
{
    player->FUN_004725e0(transport, count, speed);
}

void PlayerPart::LS_004ce970(CActive *vehicle)
{
    player->LS_00473b60(vehicle);
}

void PlayerPart::LS_004cff70(int player)
{
    this->player->LS_00475760(player, this);
}

void PlayerPart::FUN_004ce330(int a, int x, int y, int z, int angle, int number,
                              CountedObject *orderer)
{
    player->FUN_00472650(a, x, y, z, angle, number, orderer);
}

void PlayerPart::FUN_004cf5a0(CActive *transport)
{
    player->FUN_00472bf0(transport);
}

int PlayerPart::FUN_004cf5c0(PlayerPart *from, PlayerPart *to)
{
    return player->FUN_00472e90(from, to);
}

// --- its lists' elements ----------------------------------------------------

// A unit's cost, less what it lacks of its shield, and those of what it
// carries: of a unit with a weapon, and of a minelayer
extern "C" int __stdcall FUN_004cba20(CActive *unit)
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
    if ((unit->FUN_00546c40_s294() & 1)
        || IS_A(unit, OBJECT_MINELAYER))
        return FUN_004cba20(unit);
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
        statistics.vehicles_made_kind_2++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->use_units_limit(amount);
        break;
    case 3:
        statistics.vehicles_made_kind_3++;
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

void PlayerPart::FUN_004cb810(CActive *vehicle, int kind)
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
        statistics.vehicles_lost_kind_1++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->give_back_units_limit(amount);
        break;
    case 2:
        statistics.vehicles_lost_kind_2++;
        if (player->has_units_limit() && (amount = military_cost(vehicle)) > 0)
            player->give_back_units_limit(amount);
        break;
    }
    if (ai)
        ai->FUN_00585ed0(vehicle);
    if (game_interface)
        game_interface->vehicle_removed(vehicle);
    release(held);
}

void PlayerPart::FUN_004cbae0(Building *building)
{
    if (!buildings) {
        ObjectArray *array = (ObjectArray *)allocate_cleared(sizeof(ObjectArray));
        buildings = array ? array->construct() : 0;
    }
    add(buildings, building);
    if (game_interface)
        game_interface->building_added(building);
    if (building->building_kind == BUILDING_SPACE_STATION)
        player->FUN_00470360(building);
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
        ai->FUN_00585110(building);
}

void PlayerPart::FUN_004cbca0(Building *building)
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
        player->FUN_004703b0(building);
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
        ai->FUN_00585ab0(building);
    release(held);
}

void PlayerPart::add_carried_building(Building *carrier, Building *building, int told)
{
    if (!carried_buildings)
        carried_buildings = new_array(carried_buildings);
    add(carried_buildings, building);
    if (told && carrier)
        ai->FUN_00586120(carrier, building);
    if (game_interface)
        game_interface->object_added(building);
}

void PlayerPart::FUN_004cc020(Building *, Building *building)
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

void PlayerPart::FUN_004cc440(CountedObject *object)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_34, i)) {
        hold(held, field_34->elements[i]);
        if (held == object) {
            List<Inline>::remove(field_34, i);
            break;
        }
    }
    release(held);
}

void PlayerPart::FUN_004cc640(Building *building)
{
    if (!field_280)
        field_280 = new_array(field_280);
    add(field_280, building);
    if (game_interface)
        game_interface->object_added(building);
}

void PlayerPart::FUN_004cc6f0(Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_280, i)) {
        hold(held, field_280->elements[i]);
        if (held == building) {
            List<ByDeleting>::remove(field_280, i);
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
void PlayerPart::FUN_004cd800(int item, int given)
{
    int i = -1;
    while (List<ByDestructor>::next_live(buildings, i))
        building_at(buildings, i)->item_researched(item);
    i = -1;
    while (List<ByDestructor>::next_live(carried_buildings, i))
        building_at(carried_buildings, i)->item_researched(item);
    i = -1;
    while (List<ByDestructor>::next_live(field_280, i))
        building_at(field_280, i)->item_researched(item);
    if (game_interface)
        game_interface->research_item_done(item, given);
    if (given == 0) {
        statistics.research_done++;
        if (player->labs_by_level[level_index] > 0)
            say(8, 0);
    }
}

void PlayerPart::FUN_004ce070(MapObject *object, int value)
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
int PlayerPart::FUN_004cf3e0(Building *building, int chosen)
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

void PlayerPart::FUN_004cf8a0(Building *building)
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

int PlayerPart::FUN_004cfa80(BYTE bit, int set)
{
    if (set) {
        field_128 |= bit;
        return 1;
    }
    field_128 &= ~bit;
    ai->set_features(ai_bits(bit), 0);
    return 1;
}

int PlayerPart::FUN_004cfb30(BYTE bit, int set)
{
    ai->set_features(ai_bits(bit), set);
    return 1;
}

// The resources left in the cells of the level its player hasn't seen
int PlayerPart::FUN_004cfba0()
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

// FUN_004cfcc0's: the tiles the mines can reach, kept between its calls
extern "C" Class_007309b0 g_mineable_tiles;
extern "C" BYTE DAT_0076cf5c;               // bit 0 once it's made
extern "C" BYTE g_searched_tiles[256][256];  // room the searches share (src/airways.cpp): here the tiles
                                            // counted already

void __cdecl FUN_004cffa0()
{
    destruct_array(&g_mineable_tiles, &RectangleArray::vftable, g_mineable_tiles.elements);
}

// What's left for the mines its buildings have, and how many mines: each
// one's own while there's one, else the resources within three
// tiles of any, each tile counted once
int PlayerPart::FUN_004cfcc0(int *mines)
{
    if (!(DAT_0076cf5c & 1)) {
        DAT_0076cf5c |= 1;
        construct_array(&g_mineable_tiles);
        register_exit(FUN_004cffa0);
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
            int left_there = building->FUN_00423600();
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

int PlayerPart::FUN_004cffe0()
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
void PlayerPart::FUN_004c8000()
{
    int i = -1;
    while (List<Inline>::next_live(unit_lists, i))
        unit_lists->elements[i]->put_from_save();
}

void PlayerPart::FUN_004c8520(Building *building)
{
    int i = -1;
    while (List<Inline>::next_live(sources, i))
        if (sources->elements[i] == building) {
            List<Inline>::remove(sources, i);
            return;
        }
}

// Slot 7: its lists let go of, and its building of kind 0x1d
void PlayerPart::FUN_004ca940()
{
    empty(sources);
    empty(buildings);
    empty(carried_buildings);
    empty(field_34);
    empty(field_280);
    empty(unit_lists);
    empty(vehicles);
    objects_to_supply.set_size(0, -1, 1);
    pending_orders.set_size(0, -1, 1);
    clear(transport_centre, g_null_object_part);
}

// --- commands to several objects --------------------------------------------

int PlayerPart::FUN_004c9910(UnitCommand *command, OrderArray *objects)
{
    switch (command->type) {
    case COMMAND_CREATE_PLATOON:
        FUN_004ca340(objects);
        return 1;
    case 0x15d:
        FUN_004ca660(command->parameters[0], objects);
        return 1;
    case 0x15f:
        FUN_004ca820(*(GUID *)command->parameters, objects);
        return 1;
    case COMMAND_ADD_UNIT_TO_SPECIAL_TAB: {
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *object = (CActive *)objects->elements[i];
            if ((object->flags & FLAG_EXISTS) && object->player_part() == this)
                player->LS_00475560(objects->elements[i], 1, -1);
        }
        break;
    }
    case COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB: {
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *object = (CActive *)objects->elements[i];
            if ((object->flags & FLAG_EXISTS) && object->player_part() == this)
                player->LS_00475560(objects->elements[i], 0, -1);
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}

void PlayerPart::FUN_004ca660(int player, OrderArray *objects)
{
    if (this->player->field_28c && (this->player->allies & (1 << player)) && g_players[player]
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
PartStatistics *PlayerPart::FUN_004c93a0()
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
    statistics.score = FUN_004c9540();
    statistics.player_name.assign(player->name_characters());
    statistics.field_120 = player->control;
    statistics.field_124 = player->is_shown;
    statistics.field_128 = player->player_bit;
    statistics.player_number = player_number;
    statistics.race = player->race;
    statistics.field_134 = player->colour;
    statistics.field_138 = money;
    statistics.field_13c = player->FUN_0046dea0();
    return &statistics;
}

// A building that gives power, put into its two lists
void PlayerPart::FUN_004c82e0(Building *building)
{
    if (!sources)
        sources = new_array(sources);
    add_inline(sources, building);
}

void PlayerPart::FUN_004cc200(CountedObject *object)
{
    if (!field_34)
        field_34 = new_array(field_34);
    add_inline(field_34, object);
}

// The script under the id given to each of the objects that are live and
// this part's: to a vehicle, or to a unit with a list
void PlayerPart::FUN_004ca820(GUID script, OrderArray *objects)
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
                unit->FUN_00535fa0(script);
            else if (IS_A(unit, OBJECT_UNIT_LIST))
                unit->FUN_004c1880(script);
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
    field_34 = 0;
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
    field_280 = 0;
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
    field_128 = 0;
    field_130 = 1;
    field_3c = 0;
    PartAi *made = (PartAi *)allocate_cleared(sizeof(PartAi));
    made = made ? made->construct(this) : 0;
    if (ai)
        ai->give_up();
    ai = made;
    field_284 = 0;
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
    drop_list(field_280);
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
    drop_list(field_34);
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
        if (found->building_kind == BUILDING_SUPPLY_CENTER && found->FUN_004315d0(object)) {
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
        building->FUN_00433000(&all, &idle);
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
        order()->FUN_00437b60(from);
    }
    __forceinline ~OrderCopy()
    {
        order()->field_10.destruct();
        let_go(order()->object);
    }
};

void PlayerPart::FUN_004cec10(Building *but, ObjectWithOrdersArray *objects)
{
    int count = objects->count;
    for (int i = 0; i < count; i++) {
        CountedObject *object = OrderCopy(&objects->elements[i]).order()->object;
        if (!(object->flags & FLAG_EXISTS))
            continue;
        Building *building = best_supply_building(object, but);
        if (building)
            building->add_waiting_unit(object, OrderCopy(&objects->elements[i]).order()->since_tick,
                                       OrderCopy(&objects->elements[i]).order()->field_4);
        else
            keep_waiting(this, object, (ByDestructor *)0);
    }
}

void PlayerPart::FUN_004ceff0(Building *, CountedObject *object, int tick)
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
int PlayerPart::FUN_004cdc20(Building *building)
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
Building *PlayerPart::FUN_004cf5e0()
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
    int id = g_parameters.FUN_004ba710(number);
    return (int *)g_parameters.values(id);
}

MessageTimes *MessageTimes::construct()
{
    set_vftable(this, &vftable);
    int i;
    for (i = 0; i < 7; i++)
        last_said[i] = -10000;
    for (i = 0; i < 24; i++)
        field_20[i] = -10000;
    seconds_between = said_values(0xd);
    field_84 = said_values(0xe);
    return this;
}

int MessageTimes::FUN_0054f930(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        read_value(stream, last_said[i]);
    for (i = 0; i < 24; i++)
        read_value(stream, field_20[i]);
    seconds_between = said_values(0xd);
    field_84 = said_values(0xe);
    return 1;
}

int MessageTimes::FUN_0054fa00(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        write_value(stream, last_said[i]);
    for (i = 0; i < 24; i++)
        write_value(stream, field_20[i]);
    return 1;
}

int MessageTimes::may_say(int message)
{
    if (((int)g_world_tick - last_said[message]) / g_ticks_a_second < seconds_between[message])
        return 0;
    last_said[message] = (int)g_world_tick;
    return 1;
}

int MessageTimes::FUN_0054fab0(int message)
{
    if (((int)g_world_tick - field_20[message]) / g_ticks_a_second < field_84[message])
        return 0;
    field_20[message] = (int)g_world_tick;
    return 1;
}
