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

// The null object a slot is set to as it's let go of: 0, in .rdata
static CountedObject *const DAT_00733b8c = 0;

// How many of the world's ticks a second has (20)
extern "C" int g_ticks_a_second;

// By message, whether it's said through the player's part that's shown when
// this one isn't
extern "C" int DAT_00749010[];

// The resources of a tile in money
extern "C" int DAT_0074119c;            // what ResourcesLeftInMoney divides by, and
extern "C" int DAT_007411a0;            // multiplies by
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// --- the lists --------------------------------------------------------------

static __forceinline Building *building_at(ObjectArray *list, int index)
{
    return static_cast<Building *>(list->elements[index]);
}

// --- its fields -------------------------------------------------------------

void PlayerPart::FUN_004c8100()
{
    field_4c = (g_world_tick >> 6) & 0xff;
}

// The number of the lowest bit set, or 0
static __forceinline int bit_number(WORD bits)
{
    for (int i = 0; i < 16; i++)
        if (bits & (1 << i))
            return i;
    return 0;
}

extern "C" int __stdcall FUN_004c8120(WORD bits)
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
            player->field_54 = 1;
        else
            player->field_54 = 0;
    }
}

GameInterface *PlayerPart::FUN_004c8260()
{
    return game_interface;
}

void PlayerPart::FUN_004c8270(Level *level, BYTE base)
{
    this->level = level;
    level_index = ::level_index(level);
    is_base = base;
}

int PlayerPart::get_level_index()
{
    return level_index;
}

ObjectArray **PlayerPart::FUN_004c82d0()
{
    return &field_28;
}

ObjectArray **PlayerPart::buildings_slot()
{
    return &buildings;
}

ObjectArray **PlayerPart::FUN_004cb620()
{
    return &field_30;
}

ObjectArray **PlayerPart::FUN_004cb630()
{
    return &field_34;
}

ObjectArray **PlayerPart::FUN_004cb640()
{
    return &field_280;
}

UnitListArray **PlayerPart::FUN_004cc930()
{
    return &unit_lists;
}

VehicleArray **PlayerPart::FUN_004cd390()
{
    return &vehicles;
}

Building *PlayerPart::FUN_004cf3d0()
{
    return field_120;
}

SortedNumberArray *PlayerPart::FUN_004cf900()
{
    return &player->research->field_94[level_index];
}

int PlayerPart::FUN_004cfa60(BYTE bits)
{
    return field_128 & bits;
}

// Whether an ally's part in the same level has its AI's bit 0
int PlayerPart::FUN_004c9000()
{
    if (player->field_3c) {
        for (int i = 0; i < 16; i++)
            if ((player->field_3c & (1 << i)) && g_players[i]
                && g_players[i]->part_in(level_index)
                && g_players[i]->part_in(level_index)->ai
                && (g_players[i]->part_in(level_index)->ai->features & 1))
                return 1;
    }
    return 0;
}

// Its player, whose bit, number and friends it keeps, and the voice of the
// player's race while the player has a part shown
void PlayerPart::FUN_004c8150(Player *player)
{
    this->player = player;
    if (player) {
        field_18 = player->player_bit;
        player_number = bit_number(field_18);
        friends = player->field_42;
        if (player->field_54) {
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
                set_voice(voice, FUN_00675a30(entry));
            else
                set_voice(voice, (MessageSoundArray *)DAT_00733b8c);
        } else
            set_voice(voice, (MessageSoundArray *)DAT_00733b8c);
    }
    // The commands a script has to enable
    if (disabled_commands.FUN_0052e210(0x12c) == -1)
        disabled_commands.FUN_0052e030(0x12c);
    if (disabled_commands.FUN_0052e210(0x13a) == -1)
        disabled_commands.FUN_0052e030(0x13a);
    if (disabled_commands.FUN_0052e210(0x13b) == -1)
        disabled_commands.FUN_0052e030(0x13b);
    if (disabled_commands.FUN_0052e210(0x13c) == -1)
        disabled_commands.FUN_0052e030(0x13c);
    if (disabled_commands.FUN_0052e210(0x13d) == -1)
        disabled_commands.FUN_0052e030(0x13d);
    if (disabled_commands.FUN_0052e210(0x13e) == -1)
        disabled_commands.FUN_0052e030(0x13e);
    if (disabled_commands.FUN_0052e210(0x13f) == -1)
        disabled_commands.FUN_0052e030(0x13f);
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

void PlayerPart::FUN_004c9090(int amount, int reason)
{
    money += amount;
    statistics.money_by_reason[reason] += amount;
    statistics.money_by_reason[0] += amount;
}

void PlayerPart::FUN_004c90d0(int amount, int reason)
{
    money += amount;
    statistics.money_by_reason[reason] -= amount;
    statistics.money_by_reason[4] -= amount;
}

// Paid out, by reason, and 0x4c9220's gain: inline where 0x4ca760 has both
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

int PlayerPart::FUN_004c9170(int amount)
{
    if (player->LS_0054c0a0()) {
        if (player->FUN_004734c0() >= amount) {
            player->FUN_004734d0(amount);
            return amount;
        }
        return 0;
    }
    return amount;
}

void PlayerPart::FUN_004c91c0(int amount)
{
    if (player->LS_0054c0a0())
        player->FUN_004734f0(amount);
}

void PlayerPart::FUN_004c91f0(int amount)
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
    int others_ac = statistics.field_118 - statistics.field_ac[player_number];
    int others_6c = statistics.field_114 - statistics.field_6c[player_number];
    int score = (statistics.field_54 + statistics.field_3c * 2 + others_ac) * 2
        - (statistics.field_ac[player_number] + statistics.field_6c[player_number]) * 3
        + (others_6c + statistics.field_50 * 2) * 5 + statistics.field_58;
    if (others_6c + others_ac > statistics.field_54 + statistics.field_3c)
        score += (others_6c - statistics.field_54 - statistics.field_3c + others_ac) * 4;
    return score;
}

int __stdcall PlayerPart::FUN_004c95d0(int time)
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
    return player->FUN_0046eef0();
}

ResearchQueue *PlayerPart::FUN_004c96b0()
{
    return player->FUN_0046ef00();
}

int PlayerPart::FUN_004c96c0(int time)
{
    return player->FUN_0046f0d0(time);
}

// --- the commands -----------------------------------------------------------

// A command to the player carried out: the research queue (0x116 to 0x118),
// the production records (0x119, 0x11a), a unit's own (0x11b, 0x11c),
// diplomacy (0x11d to 0x120), money for an ally (0x122) and the transports'
// (0x124 to 0x126)
int PlayerPart::FUN_004c96e0(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_RESEARCH_ITEM:
        player->FUN_0046e880(command->field_18);
        return 1;
    case 0x153:
        player->FUN_0046ea90(command->field_18);
        return 1;
    case 0x154:
        player->FUN_0046ec50(command->field_18);
        return 1;
    case 0x155:
        player->FUN_0046f8c0(command->field_18);
        return 1;
    case 0x156:
        player->FUN_0046f910(command->field_18,
                             (((((command->parameters[3] << 8) + command->parameters[2]) << 8)
                               + command->parameters[1]) << 8) + command->parameters[0]);
        return 1;
    case 0x157:
        if (command->target_object && (command->target_object->flags & 2)
            && (command->target_object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
            static_cast<Building *>(command->target_object)->FUN_00410d60(
                command->parameters[0], command->parameters[1], command->field_1c,
                command->field_20);
        return 1;
    case 0x158:
        if (command->target_object && (command->target_object->flags & 2)
            && (command->target_object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
            static_cast<Building *>(command->target_object)->FUN_00411b30(command->field_18);
        return 1;
    case COMMAND_BUILD_FROM_ORBIT:
    case 0x161:
        player->FUN_00471870(command, this);
        return 1;
    case 0x162:
        player->FUN_00472070(command->parameters[0], command->field_1c);
        return 1;
    case 0x163:
        player->field_294 = command->parameters[0];
        return 1;
    case 0x164:
        player->field_298 = command->parameters[0];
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
        FUN_004ca760(command->parameters[0], command->field_18);
        return 1;
    }
    return 0;
}

// An amount of money given to an ally's part in the same level, no more
// than there is
void PlayerPart::FUN_004ca760(int player, int amount)
{
    if (this->player->field_290 && (this->player->field_3c & (1 << player))) {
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

void PlayerPart::FUN_004cb390(MessageSoundArray *voice, int message, int a)
{
    if (message != -1 && voice && field_50.FUN_0054fa70(message)
        && !(level->mission->field_7c & 4))
        FUN_00675530(0, voice, message, a);
}

void PlayerPart::FUN_004cb3d0(MessageSoundArray *voice, int message,
                              const Position *position, int a)
{
    if (message != -1 && voice && field_50.FUN_0054fa70(message)
        && !(level->mission->field_7c & 4)) {
        player->FUN_00473420(position);
        FUN_00675530(0, voice, message, a);
    }
}

// A message said, if it's long enough since it last was: through the
// player's part that's shown, for those that ask for it, and after three
// seconds if another was said since
extern "C" int LSDAT_00a60fb0;            // while set, the messages 9 to 11 aren't spoken

void PlayerPart::say(int message, int wait)
{
    if (game_interface) {
        if (field_50.FUN_0054fab0(message)) {
            if (wait && field_dc + g_ticks_a_second * 3 > g_world_tick) {
                field_e0.add(message, field_dc + g_ticks_a_second * 3 - g_world_tick);
                return;
            }
            field_dc = g_world_tick;
            if (voice && (message < 9 || message > 11 || !LSDAT_00a60fb0)
                && !(level->mission->field_7c & 8))
                FUN_006755b0(voice, message);
        }
    } else if (DAT_00749010[message] && player->field_54
               && !(level->mission->field_7c & 8)) {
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
        if (field_50.FUN_0054fab0(message)) {
            player->FUN_00473420(position);
            if (wait && field_dc + g_ticks_a_second * 3 > g_world_tick) {
                field_e0.add(message, field_dc + g_ticks_a_second * 3 - g_world_tick);
                return;
            }
            field_dc = g_world_tick;
            if (voice && (message < 9 || message > 11 || !LSDAT_00a60fb0)
                && !(level->mission->field_7c & 8))
                FUN_006755b0(voice, message);
        }
    } else if (DAT_00749010[message] && player->field_54
               && !(level->mission->field_7c & 8)) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                player->part_in(level)->say_at(message, position, wait);
                return;
            }
    }
}

// --- the game's interface ---------------------------------------------------

Class_00730a68 *PlayerPart::FUN_004cb650()
{
    return &player->ordered_vehicles;
}

void PlayerPart::FUN_004cb660()
{
    if (game_interface)
        game_interface->FUN_00489560();
}

void PlayerPart::FUN_004cc8e0(int a, int b, int c, int d, int e, CountedObject *f)
{
    ai->FUN_00585140(a, b, c, d, e, f);
}

void PlayerPart::FUN_004cc910(Building *building, int a)
{
    if (game_interface)
        game_interface->FUN_00489510(building, a);
}

void PlayerPart::FUN_004cdb90(int id)
{
    if (game_interface)
        game_interface->FUN_00489a40(id);
}

void PlayerPart::FUN_004cdbb0(CActive *unit, int a)
{
    if (game_interface)
        game_interface->FUN_00489aa0(unit, a);
}

void PlayerPart::FUN_004cdbd0()
{
    if (game_interface)
        game_interface->FUN_00489b50();
}

void PlayerPart::FUN_004cdbe0(int entry, int enabled)
{
    if (game_interface)
        game_interface->FUN_00489ba0(entry, enabled);
}

void PlayerPart::FUN_004cdc00(int item, int enabled)
{
    if (game_interface)
        game_interface->FUN_005e4480(item, enabled);
}

// --- its buildings ----------------------------------------------------------

void PlayerPart::FUN_004cda70(int id, int other, int change)
{
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        building_at(buildings, i)->FUN_0042f650(id, other, change);
    if (game_interface)
        game_interface->FUN_004899d0(id, other, change);
}

int PlayerPart::FUN_004ce120()
{
    int i = -1;
    int sum = 0;
    while (List<Inline>::next_live(field_28, i))
        sum += building_at(field_28, i)->FUN_00422d30();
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
    field_124 = enabled;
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
        if ((vehicles->elements[i]->class_bits() & OBJECT_CARRIER) == OBJECT_CARRIER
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
    if (resources % DAT_0074119c)
        loads = resources / DAT_0074119c + 1;
    else
        loads = resources / DAT_0074119c;
    return DAT_007411a0 * loads + part->money + held(part);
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

void PlayerPart::FUN_004ce220(Building *building)
{
    player->FUN_00470410(building);
}

void PlayerPart::FUN_004ce240(CActive *a, Building *b, int c)
{
    player->FUN_004706b0(a, b, c);
}

void PlayerPart::FUN_004ce260(CActive *a)
{
    player->FUN_004709e0(a);
}

void PlayerPart::FUN_004ce280(CActive *a)
{
    player->FUN_00471430(a);
}

void PlayerPart::FUN_004ce2a0(CActive *a)
{
    player->FUN_00471490(a);
}

void PlayerPart::FUN_004ce2c0(Building *building)
{
    player->FUN_00471650(building);
}

void PlayerPart::FUN_004ce2e0(CActive *a, int b, int c, int d, int e)
{
    player->FUN_00472170(a, b, c, d, e);
}

void PlayerPart::FUN_004ce310(CActive *a, int count, int speed)
{
    player->FUN_004725e0(a, count, speed);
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

void PlayerPart::FUN_004cf5a0(CActive *a)
{
    player->FUN_00472bf0(a);
}

int PlayerPart::FUN_004cf5c0(PlayerPart *from, PlayerPart *to)
{
    return player->FUN_00472e90(from, to);
}

// --- its lists' elements ----------------------------------------------------

// A unit's cost, less what it lacks of its shield, and those of what it
// carries: a unit with bit 0 of its slot 294, or of the kind 0x8c00101
extern "C" int __stdcall FUN_004cba20(CActive *unit)
{
    int cost = unit->entry_values[4];
    int shield = unit->entry_values[25];
    if (shield != -1 && unit->shield_entry != -1) {
        shield = (shield & 0xffff0000) + unit->shield_entry;
        if (shield != -1)
            cost += g_parameters.groups.elements[shield >> 16].entry((WORD)shield)->values->word
                - unit->field_b4;
    }
    for (int i = 0; i < 4; i++) {
        MapObject *carried = unit->child(i);
        if (carried) {
            cost += carried->entry_values[4];
            carried = carried->child(0);
            if (carried)
                cost += carried->entry_values[4];
        }
    }
    return cost;
}

// A vehicle added: made (kind 0), there from the start (1), given (2) or
// come from another level (3)
// The same for a unit that counts as military, 0 for another
static __forceinline int military_cost(CActive *unit)
{
    if ((unit->FUN_00546c40_s294() & 1)
        || (unit->class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER)
        return FUN_004cba20(unit);
    return 0;
}
extern "C" int __stdcall LS_004cc3f0(CActive *unit)
{
    return military_cost(unit);
}

void PlayerPart::FUN_004cb670(CActive *vehicle, int kind, CountedObject *building)
{
    if (!vehicles)
        vehicles = new_array(vehicles);
    add(vehicles, vehicle);
    int amount;
    switch (kind) {
    case 0:
        if (player->LS_0054c0a0() && (amount = LS_004cc3f0(vehicle)) > 0)
            player->FUN_004734d0(amount);
    case 1:
        statistics.field_54++;
        break;
    case 2:
        statistics.field_58++;
        if (player->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            player->FUN_004734d0(amount);
        break;
    case 3:
        statistics.field_5c++;
        if (player->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            player->FUN_004734d0(amount);
        break;
    }
    if (ai)
        ai->assign_made_unit(vehicle, building);
    if (game_interface) {
        game_interface->FUN_004897c0(vehicle, kind, building);
        return;
    }
    if (player->field_54) {
        for (int level = 0; level < 4; level++)
            if (player->part_in(level) && player->part_in(level)->game_interface) {
                PlayerPart *shown = player->part_in(level);
                shown->game_interface->FUN_004897c0(vehicle, kind, building);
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
            ((ListSlot *)&vehicles)->FUN_0056cbf0(i);
            break;
        }
    }
    int amount;
    switch (kind) {
    case 0:
        statistics.field_60++;
        statistics.field_ec[vehicle->field_ba]++;
        if (player->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            player->FUN_004734f0(amount);
        break;
    case 1:
        statistics.field_64++;
        if (player->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            player->FUN_004734f0(amount);
        break;
    case 2:
        statistics.field_68++;
        if (player->LS_0054c0a0() && (amount = military_cost(vehicle)) > 0)
            player->FUN_004734f0(amount);
        break;
    }
    if (ai)
        ai->FUN_00585ed0(vehicle);
    if (game_interface)
        game_interface->FUN_00489820(vehicle);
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
        game_interface->FUN_004892c0(building);
    if (building->building_kind == BUILDING_SPACE_STATION)
        player->FUN_00470360(building);
    if (building->building_kind == BUILDING_SUPPLY_CENTER && field_f4.count > 0) {
        int count = field_f4.count;
        for (int i = 0; i < count; i++) {
            CountedObject *object = field_f4.elements[i];
            if (object->flags & 2)
                building->FUN_004313d0(object, -1, 0);
        }
        field_f4.FUN_0056cee0(0, -1, 1);
    }
    if (building->building_kind == BUILDING_TRANSPORT_CENTER) {
        if (!field_120) {
            hold(field_120, building);
            field_120->FUN_004346c0(1);
        }
        if (is_base == 1 && !player->transport) {
            Transport *transport = static_cast<Transport *>(
                make_map_object(building->entry_values[0x110 / 4], this, 1));
            transport->FUN_00558900(building);
            player->FUN_00472e40(transport);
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
            ((ListSlot *)&buildings)->FUN_0056cbf0(i);
            break;
        }
    }
    if (game_interface)
        game_interface->FUN_00489310(building);
    if (building->building_kind == BUILDING_SPACE_STATION)
        player->FUN_004703b0(building);
    if (building->building_kind == BUILDING_TRANSPORT_CENTER && field_120 == building) {
        clear(field_120, DAT_00733b8c);
        int j = -1;
        while (List<ByDestructor>::next_live(buildings, j))
            if (building_at(buildings, j)->building_kind == BUILDING_TRANSPORT_CENTER) {
                hold(field_120, building_at(buildings, j));
                field_120->FUN_004346c0(1);
                break;
            }
    }
    if (ai)
        ai->FUN_00585ab0(building);
    release(held);
}

void PlayerPart::FUN_004cbf60(Building *carrier, Building *building, int told)
{
    if (!field_30)
        field_30 = new_array(field_30);
    add(field_30, building);
    if (told && carrier)
        ai->FUN_00586120(carrier, building);
    if (game_interface)
        game_interface->FUN_00489490(building);
}

void PlayerPart::FUN_004cc020(Building *, Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<Inline>::next_live(field_30, i)) {
        hold(held, field_30->elements[i]);
        if (held == building) {
            List<ByDeleting>::remove(field_30, i);
            break;
        }
    }
    if (game_interface)
        game_interface->FUN_004894d0(building);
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
        game_interface->FUN_00489490(building);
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
        game_interface->FUN_004894d0(building);
    release(held);
}

// A unit with a list, put before the first with a higher +0x158, or the same
// and a higher entry
void PlayerPart::FUN_004cd3a0(UnitList *unit)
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
            if (unit->field_158 < other->field_158
                || (unit->field_158 == other->field_158 && unit->entry_id < other->entry_id)) {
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
        game_interface->FUN_00489570(unit);
}

void PlayerPart::FUN_004cd620(UnitList *unit)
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
        game_interface->FUN_004895c0(held);
    release(held);
}

// A research item its player now has
void PlayerPart::FUN_004cd800(int item, int a)
{
    int i = -1;
    while (List<ByDestructor>::next_live(buildings, i))
        building_at(buildings, i)->FUN_0042f5e0(item);
    i = -1;
    while (List<ByDestructor>::next_live(field_30, i))
        building_at(field_30, i)->FUN_0042f5e0(item);
    i = -1;
    while (List<ByDestructor>::next_live(field_280, i))
        building_at(field_280, i)->FUN_0042f5e0(item);
    if (game_interface)
        game_interface->FUN_00489840(item, a);
    if (a == 0) {
        statistics.field_50++;
        if (player->field_14c[level_index] > 0)
            say(8, 0);
    }
}

void PlayerPart::FUN_004ce070(MapObject *object, int value)
{
    for (Type_004ce070 *values = field_44; values; values = values->field_1c)
        if (((values->field_0 ^ object->entry_id) & 0xffff0000) == 0) {
            if (values) {
                int index = values->field_4.index_of(value);
                if (index != -1)
                    values->field_4.remove_at(index);
            }
            return;
        }
}

// The building of kind 0x1d chosen, or another instead of it: whether one was
int PlayerPart::FUN_004cf3e0(Building *building, int chosen)
{
    if (chosen) {
        if (field_120)
            field_120->FUN_004346c0(0);
        hold(field_120, building);
        return 1;
    }
    int i = -1;
    while (List<Inline>::next_live(buildings, i))
        if (building_at(buildings, i) != building
            && building_at(buildings, i)->building_kind == BUILDING_TRANSPORT_CENTER) {
            hold(field_120, building_at(buildings, i));
            field_120->FUN_004346c0(1);
            return 1;
        }
    return 0;
}

void PlayerPart::FUN_004cf8a0(Building *building)
{
    Transport *transport = static_cast<Transport *>(
                make_map_object(building->entry_values[0x110 / 4], this, 1));
    transport->FUN_00558900(building);
    player->FUN_00472e40(transport);
    release(transport);
}

// The bits of the AI's +0x1c4 a bit of +0x128 stands for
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
    ai->FUN_0058e010(ai_bits(bit), 0);
    return 1;
}

int PlayerPart::FUN_004cfb30(BYTE bit, int set)
{
    ai->FUN_0058e010(ai_bits(bit), set);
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
            WORD bits = DAT_00767f70[0][y][x];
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

// 0x4cfcc0's: the tiles the mines can reach, kept between its calls
extern "C" Class_007309b0 DAT_0076cf48;
extern "C" BYTE DAT_0076cf5c;               // bit 0 once it's made
extern "C" BYTE DAT_0078c0a0[256][256];     // the tiles counted already

void __cdecl FUN_004cffa0()
{
    destruct_array(&DAT_0076cf48, &Class_007309c0::vftable, DAT_0076cf48.elements);
}

// What's left for the mines its buildings have, and how many mines: each
// one's own (0x423600) while there's one, else the resources within three
// tiles of any, each tile counted once
int PlayerPart::FUN_004cfcc0(int *mines)
{
    if (!(DAT_0076cf5c & 1)) {
        DAT_0076cf5c |= 1;
        construct_array(&DAT_0076cf48);
        FUN_0071e4c5(FUN_004cffa0);
    }
    if (DAT_0076cf48.count > 0)
        DAT_0076cf48.count = 0;
    Inline_006ffa90 near_it;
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
                int index = DAT_0076cf48.count;
                DAT_0076cf48.FUN_0046afc0(index + 1, -1, 1);
                DAT_0076cf48.elements[index] = near_it;
            }
        }
    }
    if (*mines <= 1)
        return sum;
    memset(DAT_0078c0a0, 0, sizeof DAT_0078c0a0);
    int resources = 0;
    for (int k = 0; k < DAT_0076cf48.count; k++)
        for (int y = DAT_0076cf48.elements[k].top; y <= DAT_0076cf48.elements[k].bottom; y++)
            for (int x = DAT_0076cf48.elements[k].left; x <= DAT_0076cf48.elements[k].right; x++)
                if (!DAT_0078c0a0[y][x]) {
                    DAT_0078c0a0[y][x] = 1;
                    resources += g_resources[y][x];
                }
    return resources;
}

int PlayerPart::FUN_004cffe0()
{
    for (int i = 0; i < 16; i++) {
        if ((g_players[i] && g_players[i]->part_in(level_index)
             && ((1 << i) & player->field_48))
            || ((1 << i) & player->field_46)) {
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
        unit_lists->elements[i]->FUN_00546bc0();
}

void PlayerPart::FUN_004c8520(Building *building)
{
    int i = -1;
    while (List<Inline>::next_live(field_28, i))
        if (field_28->elements[i] == building) {
            List<Inline>::remove(field_28, i);
            return;
        }
}

// Slot 7: its lists let go of, and its building of kind 0x1d
void PlayerPart::FUN_004ca940()
{
    empty(field_28);
    empty(buildings);
    empty(field_30);
    empty(field_34);
    empty(field_280);
    empty(unit_lists);
    empty(vehicles);
    field_f4.FUN_0056cee0(0, -1, 1);
    pending_orders.FUN_004d22b0(0, -1, 1);
    clear(field_120, DAT_00733b8c);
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
            if ((object->flags & 2) && object->player_part() == this)
                player->LS_00475560(objects->elements[i], 1, -1);
        }
        break;
    }
    case COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB: {
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *object = (CActive *)objects->elements[i];
            if ((object->flags & 2) && object->player_part() == this)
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
    if (this->player->field_28c && (this->player->field_3c & (1 << player)) && g_players[player]
        && g_players[player]->part_in(level_index)) {
        PlayerPart *part = g_players[player]->part_in(level_index);
        int count = objects->count;
        for (int i = 0; i < count; i++) {
            CActive *unit = static_cast<CActive *>(objects->elements[i]);
            if (unit->player_part() == this && (unit->flags & 2) && (unit->flags & 4)
                && (unit->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
                if (part->player->LS_0054c0a0()) {
                    int amount = military_cost(unit);
                    if (amount > part->player->FUN_004734c0())
                        continue;
                }
                unit->ChangePlayer(part, 1);
            }
        }
    }
}

// Its record brought up to date: the vehicles by their +0xc2, the sums, the
// score, and what it says of the player
PartStatistics *PlayerPart::FUN_004c93a0()
{
    int i = -1;
    while (((ListSlot *)&vehicles)->next(&i)) {
        CActive *vehicle = static_cast<CActive *>(vehicles->elements[i]);
        if ((vehicle->flags & 2) && (vehicle->flags & 4))
            statistics.field_ec[vehicle->field_ba]++;
    }
    statistics.field_114 = 0;
    int j;
    for (j = 0; j < 16; j++)
        statistics.field_114 += statistics.field_6c[j];
    statistics.field_118 = 0;
    for (j = 0; j < 16; j++)
        statistics.field_118 += statistics.field_ac[j];
    statistics.field_110 = FUN_004c9540();
    statistics.field_11c.assign(player->FUN_0046de30());
    statistics.field_120 = player->field_4c;
    statistics.field_124 = player->field_54;
    statistics.field_128 = player->player_bit;
    statistics.field_12c = player_number;
    statistics.field_130 = player->race;
    statistics.field_134 = player->colour;
    statistics.field_138 = money;
    statistics.field_13c = player->FUN_0046dea0();
    return &statistics;
}

// Added to +0x28 and to +0x34, MFC's SetSize inline
void PlayerPart::FUN_004c82e0(Building *building)
{
    if (!field_28)
        field_28 = new_array(field_28);
    add_inline(field_28, building);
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
        if (unit->player_part() == this && (unit->flags & 2)
            && ((unit->flags & 4) || (unit->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST)) {
            if ((unit->class_bits() & 0x400101) == 0x400101)
                unit->FUN_00535fa0(script);
            else if ((unit->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST)
                unit->FUN_004c1880(script);
        }
    }
}

// --- its constructor and destructor -------------------------------------------

PlayerPart *PlayerPart::construct()
{
    ((SavedObject *)this)->construct();
    field_28 = 0;
    buildings = 0;
    field_30 = 0;
    field_34 = 0;
    unit_lists = 0;
    vehicles = 0;
    field_50.construct();
    voice = 0;
    construct_array(&field_e0);
    construct_array(&field_f4);
    construct_array(&pending_orders);
    field_120 = 0;
    ai = 0;
    statistics.construct();
    field_280 = 0;
    disabled_commands.elements = 0;
    disabled_commands.grow_by = 0;
    disabled_commands.room = 0;
    disabled_commands.count = 0;
    disabled_commands.field_14 = FUN_004389c0;
    set_vftable(&disabled_commands, &SortedNumberArray::vftable);
    set_vftable(this, &vftable);
    money = 0;
    player = 0;
    game_interface = 0;
    level = 0;
    level_index = 0;
    is_base = 0;
    field_18 = 0;
    player_number = 0;
    friends = 0;
    field_22 = 0;
    field_108 = 0;
    field_dc = 0;
    field_44 = 0;
    field_124 = 1;
    field_128 = 0;
    field_130 = 1;
    field_3c = 0;
    PartAi *made = (PartAi *)allocate_cleared(sizeof(PartAi));
    made = made ? made->construct(this) : 0;
    if (ai)
        ai->give_up();
    ai = made;
    field_284 = 0;
    field_2c8 = 0x200;
    memset(field_2a0, 0x32, sizeof field_2a0);
    field_2c5 = 0x32;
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

static __forceinline void delete_words(Type_004ce070 *words)
{
    if (words) {
        words->field_4.destruct();
        deallocate(words);
    }
}

void PlayerPart::destruct()
{
    set_vftable(this, &vftable);
    while (field_44) {
        Type_004ce070 *next = field_44->field_1c;
        delete_words(field_44);
        field_44 = next;
    }
    disabled_commands.destruct();
    drop_list(field_280);
    statistics.field_11c.release();
    statistics.field_11c.buffer = 0;
    if (ai)
        ai->release_reference();
    let_go(field_120);
    pending_orders.destruct();
    field_f4.destruct();
    field_e0.destruct();
    if (voice)
        voice->release_reference();
    field_50.destruct();
    drop_list(vehicles);
    drop_list(unit_lists);
    drop_list(field_34);
    drop_list(field_30);
    drop_list(buildings);
    drop_list(field_28);
    set_vftable(this, &ArrayRoot::vftable);
}

// --- objects for its buildings of kind 8 ------------------------------------

// Kept in +0xf4 until there's such a building, once
template <class Release>
static __forceinline void keep_waiting(PlayerPart *part, CountedObject *object,
                                       Release *how)
{
    for (int i = 0; i < part->field_f4.count; i++)
        if (part->field_f4.elements[i] == object)
            return;
    add_inline(&part->field_f4, object, how);
}

void PlayerPart::FUN_004ce360(CountedObject *object, int a)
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
        building->FUN_004313d0(object, -1, a);
        return;
    }
    building = FUN_004ce6f0(object, 0);
    if (building) {
        building->FUN_004313d0(object, -1, a);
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

Building *PlayerPart::FUN_004ce6f0(CountedObject *object, Building *but)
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

void PlayerPart::FUN_004cec10(Building *but, Class_0072cd00 *objects)
{
    int count = objects->count;
    for (int i = 0; i < count; i++) {
        CountedObject *object = OrderCopy(&objects->elements[i]).order()->object;
        if (!(object->flags & 2))
            continue;
        Building *building = FUN_004ce6f0(object, but);
        if (building)
            building->FUN_004313d0(object, OrderCopy(&objects->elements[i]).order()->field_c,
                                   OrderCopy(&objects->elements[i]).order()->field_4);
        else
            keep_waiting(this, object, (ByDestructor *)0);
    }
}

void PlayerPart::FUN_004ceff0(Building *, CountedObject *object, int tick)
{
    if (!(object->flags & 2))
        return;
    Building *building = FUN_004ce6f0(object, 0);
    if (building) {
        building->FUN_004313d0(object, tick, 0);
        return;
    }
    keep_waiting(this, object, (Inline *)0);
}

// --- numbers and places for its buildings ----------------------------------

// Numbers for a group, none yet, as the game makes them inline
static __forceinline Type_004ce070 *construct_numbers(Type_004ce070 *numbers)
{
    construct_array(&numbers->field_4);
    numbers->field_4.field_14 = FUN_004389c0;
    numbers->field_0 = -1;
    return numbers;
}

static __forceinline Type_004ce070 *new_numbers()
{
    Type_004ce070 *numbers = (Type_004ce070 *)allocate_cleared(sizeof(Type_004ce070));
    return numbers ? construct_numbers(numbers) : 0;
}

// The lowest number from 1 that no building of the entry's group has in this
// part (+0x44): kept, and given
int PlayerPart::FUN_004cdc20(Building *building)
{
    Type_004ce070 *numbers;
    for (numbers = field_44; numbers; numbers = numbers->field_1c)
        if (!((building->entry_id ^ numbers->field_0) & 0xffff0000))
            break;
    if (numbers) {
        int count = numbers->field_4.count;
        int last = 0;
        int i;
        for (i = 0; i < count; i++) {
            int number = numbers->field_4.elements[i];
            if (last + 1 < number) {
                if (i >= count)
                    break;
                last++;
                numbers->field_4.insert(last);
                return last;
            }
            last = number;
        }
        if (count > 0) {
            int number = numbers->field_4.elements[count - 1] + 1;
            int index = numbers->field_4.count;
            numbers->field_4.FUN_006c5cd0(index + 1, -1, 1);
            numbers->field_4.elements[index] = number;
            return number;
        }
        numbers->field_4.insert(1);
        return 1;
    }
    Type_004ce070 *made = new_numbers();
    made->field_0 = building->entry_id;
    made->field_4.insert_grown(1);
    made->field_1c = field_44;
    field_44 = made;
    return 1;
}

// Whether the building can stand at a place, and put there if so
static __forceinline BYTE can_stand(Building *building, int x, int y)
{
    Position position(x, y, 0);
    return building->FUN_00428600(&position, 0, 0);
}

// Its building of kind 0x1d (+0x120); if there's none, one made of the first
// entry of that kind that the player can build in this level, by its starting
// point if there's one, else at the first place within the level's edges; 0
// if it has none, or no place
Building *PlayerPart::FUN_004cf5e0()
{
    if (field_120)
        return field_120;
    const SortedNumberArray &entries = player->research->field_94[level_index];
    int count = entries.count;
    int i;
    for (i = 0; i < count; i++)
        if (g_parameters.values(entries.elements[i])[0x7c / 4].word == 0x1d)
            break;
    if (i < count) {
        MapObject *made = make_map_object(entries.elements[i], this, 1);
        Building *building = static_cast<Building *>(made);
        if (level->header.starting_points[player_number].field_4 & 1) {
            int x = level->header.starting_points[player_number].field_0 + level->edges.left;
            int y = level->header.starting_points[player_number].field_1 + level->edges.top;
            if (can_stand(building, x, y)) {
                building->FUN_0049bd80(x, y, 0, 0, 1);
                release(building);
                return building;
            }
            for (int by = y - 2; by < y + 2; by++)
                for (int bx = x - 2; bx < x + 2; bx++)
                    if ((bx != x || by != y) && can_stand(building, bx, by)) {
                        building->FUN_0049bd80(bx, by, 0, 0, 1);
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
                    building->FUN_0049bd80(x, y, 0, 0, 1);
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

Class_00737de4 *Class_00737de4::construct()
{
    set_vftable(this, &vftable);
    int i;
    for (i = 0; i < 7; i++)
        field_4[i] = -10000;
    for (i = 0; i < 24; i++)
        field_20[i] = -10000;
    field_80 = said_values(0xd);
    field_84 = said_values(0xe);
    return this;
}

int Class_00737de4::FUN_0054f930(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        read_value(stream, field_4[i]);
    for (i = 0; i < 24; i++)
        read_value(stream, field_20[i]);
    field_80 = said_values(0xd);
    field_84 = said_values(0xe);
    return 1;
}

int Class_00737de4::FUN_0054fa00(Stream *stream)
{
    int i;
    for (i = 0; i < 7; i++)
        write_value(stream, field_4[i]);
    for (i = 0; i < 24; i++)
        write_value(stream, field_20[i]);
    return 1;
}

int Class_00737de4::FUN_0054fa70(int message)
{
    if (((int)g_world_tick - field_4[message]) / g_ticks_a_second < field_80[message])
        return 0;
    field_4[message] = (int)g_world_tick;
    return 1;
}

int Class_00737de4::FUN_0054fab0(int message)
{
    if (((int)g_world_tick - field_20[message]) / g_ticks_a_second < field_84[message])
        return 0;
    field_20[message] = (int)g_world_tick;
    return 1;
}
