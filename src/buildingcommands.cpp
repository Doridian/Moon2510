// The commands a building can be given (Building, src/building.h): the
// list the panel shows, each with its texts by their keys in the language's
// table.
#include <windows.h>
#include <stdlib.h>
#include "building.h"
#include "buildingstate.h"
#include "command.h"
#include "interface.h"
#include "player.h"
#include "state.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"

#pragma inline_depth(255)

extern "C" unsigned g_forbidden_commands;  // the panels a mission does without, by the natives
extern "C" void __stdcall name_by_race(WideText *name, int race);
extern "C" WORD g_characters_by_key[0x168];  // the commands' keys

// The texts with how far it is with selling itself or blowing itself up, and
// what each does then, kept from the first use on; their destructors
extern "C" BYTE g_building_commands_statics;  // which have been made
extern "C" WideText g_building_autodestruction_progress_text;
extern "C" WideText g_command_autodestruction_cancel_description_text;
extern "C" WideText g_command_sold_building_progress_text;
extern "C" WideText g_command_cancel_sell_building_description_text;

#define DESTROYED(text, name)                                                                     \
    extern "C" void name()                                                                        \
    {                                                                                             \
        WideText::Buffer *buffer = text.buffer;                                                   \
        if (buffer) {                                                                             \
            buffer->less();                                                                       \
            if (buffer->unused())                                                                 \
                deallocate(buffer);                                                               \
        }                                                                                         \
        text.buffer = 0;                                                                          \
    }
DESTROYED(g_command_cancel_sell_building_description_text,
          destruct_command_cancel_sell_building_description_text)
DESTROYED(g_command_sold_building_progress_text, destruct_command_sold_building_progress_text)
DESTROYED(g_command_autodestruction_cancel_description_text,
          destruct_command_autodestruction_cancel_description_text)
DESTROYED(g_building_autodestruction_progress_text, destruct_building_autodestruction_progress_text)

#define NEED_TEXT(text, bit, destroyed)                                                           \
    if (!(g_building_commands_statics & bit)) {                                                   \
        g_building_commands_statics |= bit;                                                       \
        text.init();                                                                              \
        atexit(destroyed);                                                                        \
    }

// One added, its texts by their keys
#define ADD(commands, command, name, description, parameter)                                       \
    commands->add(MenuCommand(command, name, description, parameter));

// A text of the function's own
struct Text : WideText {
    __forceinline Text() { init(); }
    __forceinline ~Text() { release(); }
};

// One with its texts made already
struct ShownCommand : MenuCommand {
    __forceinline ShownCommand(int command, const WCHAR *name, const WCHAR *description, int key)
    {
        command_type = command;
        has_second_name = 0;
        units_differ = 0;
        is_hidden = 0;
        works_by_key = 1;
        if (name)
            command_name.assign(name);
        parameter = 0;
        this->key = key;
        if (description)
            this->description.assign(description);
    }
};

static __forceinline void add_shown(SelectionCommandArray *commands, int command,
                                    const WCHAR *name, const WCHAR *description)
{
    commands->add(ShownCommand(command, name, description, g_characters_by_key[command]));
}

// The seconds left until it blows itself up, to be stopped
static __forceinline void list_self_destruction_progress(Building *building,
                                                         SelectionCommandArray *commands)
{
    int done = building->ticks_to_destruction / g_ticks_a_second;
    NEED_TEXT(g_building_autodestruction_progress_text, 1, destruct_building_autodestruction_progress_text)
    NEED_TEXT(g_command_autodestruction_cancel_description_text, 2,
              destruct_command_autodestruction_cancel_description_text)
    Text shown;
    if (g_building_autodestruction_progress_text.buffer->length == 0) {
        look_up_text(&g_building_autodestruction_progress_text, "translateBuildingAutodestructionProgress");
        look_up_text(&g_command_autodestruction_cancel_description_text,
                     "translateCommandAutodestructionCancelDescription");
    }
    format_wide(&shown, g_building_autodestruction_progress_text.chars(), done);
    add_shown(commands, COMMAND_BUILDING_AUTODESTRUCTION, shown.chars(),
        g_command_autodestruction_cancel_description_text.chars());
}

// The seconds left until it is sold, to be stopped
static __forceinline void list_sale_progress(Building *building, SelectionCommandArray *commands)
{
    int done = building->ticks_to_destruction / g_ticks_a_second;
    NEED_TEXT(g_command_sold_building_progress_text, 4, destruct_command_sold_building_progress_text)
    NEED_TEXT(g_command_cancel_sell_building_description_text, 8,
              destruct_command_cancel_sell_building_description_text)
    Text shown;
    if (g_command_sold_building_progress_text.buffer->length == 0) {
        look_up_text(&g_command_sold_building_progress_text, "translateCommandSoldBuildingProgress");
        look_up_text(&g_command_cancel_sell_building_description_text,
                     "translateCommandCancelSellBuildingDescription");
    }
    format_wide(&shown, g_command_sold_building_progress_text.chars(), done);
    add_shown(commands, COMMAND_SELL_BUILDING, shown.chars(),
              g_command_cancel_sell_building_description_text.chars());
}

// Being sold, or the seconds left until it is, to be stopped
static __forceinline void list_sale(Building *building, SelectionCommandArray *commands)
{
    if (building->get_recycle_percent() > 0 && (building->entry_values[0xac / 4] != -1
        || building->player_part()->player->race == RACE_LC
        && building->entry_values[0xc8 / 4] != -1)) {
        if (building->building_flags & BUILDING_IS_SOLD) {
            list_sale_progress(building, commands);
        } else {
            ADD(commands, COMMAND_SELL_BUILDING, "translateCommandSoldBuilding",
                "translateCommandSoldBuildingDescription", 0)
        }
    }
}

// What its lights do now
static __forceinline void list_lights(Building *building, SelectionCommandArray *commands)
{
    const char *name;
    const char *description;
    switch (building->light_mode) {
    case 0:
        name = "translateCommandLightAuto";
        description = "translateCommandLightAutoDescription";
        break;
    case 1:
    default:
        name = "translateCommandLightOn";
        description = "translateCommandLightOnDescription";
        break;
    case 2:
        name = "translateCommandLightOff";
        description = "translateCommandLightOffDescription";
        break;
    }
    ADD(commands, COMMAND_SET_LIGHTS, name, description, 0)
}

// Another weapon, for one that has a place for it
static __forceinline void list_weapon_change(Building *building, SelectionCommandArray *commands)
{
    if (building->building_kind != BUILDING_COPULA && building->building_kind != BUILDING_WALL) {
        int armed = 0;
        for (int i = 0; i < 4; i++)
            if (building->entry_values[0x6c / 4 + i]
                && !(building->entry_values[0x6c / 4 + i] & 0x40000000)) {
                armed = 1;
                break;
            }
        if ((armed || building->find_better_shield() || building->is_shield_on)
            && building->building_kind != BUILDING_OF_ANOTHER_RACE && !(g_forbidden_commands & 4))
            ADD(commands, COMMAND_CHANGE_WEAPON, "translateCommandChangeWeapon",
                "translateCommandChangeWeaponDescription", 0)
    }
}

static __forceinline void list_research(Building *building, SelectionCommandArray *commands)
{
    if (!(g_forbidden_commands & 2))
        ADD(commands, COMMAND_CONSTRUCTION, "translateCommandConstruction",
            "translateCommandConstructionDescription", 0)
    if (!(g_forbidden_commands & 1))
        ADD(commands, COMMAND_RESEARCH, "translateCommandResearch",
            "translateCommandResearchDescription", 0)
}

static __forceinline void list_production(Building *building, SelectionCommandArray *commands)
{
    const char *name;
    const char *description;
    switch (building->production_mode) {
    case 0:
    default:
        name = "translateCommandProductionNormal";
        description = "translateCommandProductionNormalDescription";
        break;
    case 1:
        name = "translateCommandProductionContinuous";
        description = "translateCommandProductionContinuousDescription";
        break;
    }
    ADD(commands, COMMAND_SET_REPEAT_PRODUCTION_MODE, name, description, 0)
    ADD(commands, COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
        "translateCommandSetDestinationDescription", 0)
    ADD(commands, COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
        "translateCommandShowDestinationDescription", 0)
}

// One more of the parts that stand about it
static __forceinline void list_part(Building *building, SelectionCommandArray *commands)
{
    switch (building->building_kind) {
    case BUILDING_POWER_PLANT:
        ADD(commands, COMMAND_BUILDING_ADD_PART, "translateCommandAddGenerator",
            "translateCommandAddGeneratorDescription", 0)
        break;
    case BUILDING_SOLAR_POWER_PLANT:
        ADD(commands, COMMAND_BUILDING_ADD_PART, "translateCommandAddSolarBattery",
            "translateCommandAddSolarBatteryDescription", 0)
        break;
    case BUILDING_BALLISTIC_CONTROL:
        ADD(commands, COMMAND_BUILDING_ADD_PART, "translateCommandAddSilos",
            "translateCommandAddSilosDescription", 0)
        break;
    case BUILDING_PLASMA_CONTROL:
        ADD(commands, COMMAND_BUILDING_ADD_PART, "translateCommandAddPlasmaCannon",
            "translateCommandAddPlasmaCannonDescription", 0)
        break;
    }
}

static __forceinline void list_teleport(Building *building, SelectionCommandArray *commands)
{
    ADD(commands, COMMAND_SET_TELEPORT_DESTINATION, "translateCommandSetTeleportDestination",
        "translateCommandSetTeleportDestinationDescription", 0)
    if (building->linked_building)
        ADD(commands, COMMAND_SHOW_TELEPORT_DESTINATION, "translateCommandShowTeleportDestination",
            "translateCommandShowTeleportDestinationDescription", 0)
    ADD(commands, COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
        "translateCommandSetDestinationDescription", 0)
    ADD(commands, COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
        "translateCommandShowDestinationDescription", 0)
}

static __forceinline void list_suppliers(Building *building, SelectionCommandArray *commands)
{
    const char *name;
    const char *description;
    ADD(commands, COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetSuppliersLandingZone",
        "translateCommandSetSuppliersLandingZoneDescription", 0)
    ADD(commands, COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowSuppliersLandingZone",
        "translateCommandShowSuppliersLandingZoneDescription", 0)
    switch (building->suppliers_response) {
    case 0:
    default:
        name = "translateCommandSetSuppliersResponseSlow";
        description = "translateCommandSetSuppliersResponseSlowDescription";
        break;
    case 1:
        name = "translateCommandSetSuppliersResponseAverage";
        description = "translateCommandSetSuppliersResponseAverageDescription";
        break;
    case 2:
        name = "translateCommandSetSuppliersResponseQuick";
        description = "translateCommandSetSuppliersResponseQuickDescription";
        break;
    }
    ADD(commands, COMMAND_SET_SUPPLIERS_RESPONSE, name, description, 0)
}

static __forceinline void list_transport_centre(Building *building, SelectionCommandArray *commands)
{
    if (building->player_part()->count_transport_centres() > 1) {
        if (building->is_transport_centre_active)
            ADD(commands, COMMAND_TRANSPORT_CENTER_ACTIVE, "translateCommandTransportCenterActive",
                "translateCommandTransportCenterActiveDescription", 0)
        else
            ADD(commands, COMMAND_TRANSPORT_CENTER_ACTIVE,
                "translateCommandTransportCenterInactive",
                "translateCommandTransportCenterInactiveDescription", 0)
    }
    if (building->is_transport_centre_active
        && building->player_part()->player->can_call_transport_to(building))
        ADD(commands, COMMAND_CALL_TRANSPORTER, "translateCommandCallTransporter",
            "translateCommandCallTransporterDescription", 0)
    ADD(commands, COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
        "translateCommandSetDestinationDescription", 0)
    ADD(commands, COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
        "translateCommandShowDestinationDescription", 0)
}

// Money for another player, where there is only one level
static __forceinline void list_refinery(Building *building, SelectionCommandArray *commands)
{
    if (building->player_part()->has_ally_with_ai()) {
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels < 2 && building->player_part()->player->can_give_money)
            ADD(commands, COMMAND_GIVE_MONEY, "translateCommandGiveMoney",
                "translateCommandGiveMoneyDescription", 0)
    }
}

static __forceinline PlayerPart *part_beside(Building *building, int player)
{
    Player *other = g_players[player];
    return other->part_in(building->player_part()->get_level_index());
}

// What it can leave to the computer, and whose view it can have
static __forceinline void list_headquarters(Building *building, SelectionCommandArray *commands)
{
    if (building->headquarters_ai == -1) {
        // What it can leave to the computer, and whose view it can have
        if (!building->player_part()->has_ai_bits(1))
            ADD(commands, COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIResearches",
                "translateCommandHeadquatersAIResearchesDescription", 1)
        if (!building->player_part()->has_ai_bits(2))
            ADD(commands, COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIConstructions",
                "translateCommandHeadquatersAIConstructionsDescription", 2)
        if (!building->player_part()->has_ai_bits(4))
            ADD(commands, COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAICannonsAuto",
                "translateCommandHeadquatersAICannonsAutoDescription", 4)
        if (!building->player_part()->has_ai_bits(8))
            ADD(commands, COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIDefence",
                "translateCommandHeadquatersAIDefenceDescription", 8)
        for (int i = 0; i < 16; i++) {
            if (i == building->player_part()->player_number || !g_players[i])
                continue;
            if (!part_beside(building, i) || !part_beside(building, i)->get_ai()
                || !(part_beside(building, i)->get_ai()->features & 1))
                continue;
            if (building->player_part()->is_friend(part_beside(building, i)))
                continue;
            WORD seen_by = g_players[i]->lent_views;
            if (building->player_part()->player->player_bit & seen_by)
                continue;
            Text shown;
            Text about;
            Text player;
            Text format;
            player.assign(g_players[i]->name_characters());
            name_by_race(&player, building->player_part()->player->race);
            look_up_text(&format, "translateCommandSpyPlayer_s");
            format_wide(&shown, format.chars(), player.chars());
            look_up_text(&format, "translateCommandSpyPlayer_sDescription");
            format_wide(&about, format.chars(), player.chars());
            add_shown(commands, COMMAND_SPY_PLAYER_0 + i, shown.chars(), about.chars());
        }
    } else {
        ADD(commands, COMMAND_HEADQUARTERS_AI_STOP, "translateCommandHeadquatersAIStop",
            "translateCommandHeadquatersAIStopDescription", 0)
    }
}

static __forceinline Level *level_of(Building *building)
{
    return building->player_part()->get_level();
}

// What it can make once it is ready (STATE_WEATHER_READY), or has waited long enough
static __forceinline void list_weather(Building *building, SelectionCommandArray *commands)
{
    if (building->state == STATE_WEATHER_READY) {
        if (level_of(building)->can_rain() && level_of(building)->can_rain())
            ADD(commands, COMMAND_CREATE_RAIN_STORM, "translateCommandRainStorm",
                "translateCommandRainStormDescription", 0)
        if (level_of(building)->can_rain_meteors())
            ADD(commands, COMMAND_CREATE_METEOR_RAIN, "translateCommandMeteorRain",
                "translateCommandMeteorRainDescription", 0)
        if (level_of(building)->is_bad_weather())
            ADD(commands, COMMAND_REMOVE_CLOUD, "translateCommandClearSky",
                "translateCommandClearSkyDescription", 0)
    }
    if ((building->state == STATE_WEATHER_CHARGES || building->state == STATE_WEATHER_READY)
        && building->state_ticks >= 9000) {
        if (level_of(building)->can_rain())
            ADD(commands, COMMAND_CREATE_RAIN, "translateCommandRain",
                "translateCommandRainDescription", 0)
        if (level_of(building)->can_snow())
            ADD(commands, COMMAND_CREATE_SNOW, "translateCommandSnow",
                "translateCommandSnowDescription", 0)
        if (level_of(building)->can_have_wind())
            ADD(commands, COMMAND_CREATE_WIND, "translateCommandWind",
                "translateCommandWindDescription", 0)
    }
}

void Building::list_commands(SelectionCommandArray *commands)
{
    if (building_kind == BUILDING_WALL || building_kind == BUILDING_UNDER_COPULA)
        return;
    if (building_kind == BUILDING_COPULA && raising_ticks == -1)
        return;
    if (building_flags & BUILDING_IS_TAKEN_DOWN)
        return;
    if (building_flags & BUILDING_DESTROYS_ITSELF) {
        list_self_destruction_progress(this, commands);
    } else {
        ADD(commands, COMMAND_BUILDING_AUTODESTRUCTION, "translateCommandAutodestruction",
            "translateCommandAutodestructionDescription", 0)
    }
    list_sale(this, commands);
    const char *name;
    const char *description;
    if (building_kind != BUILDING_TRANSPORT_CENTER) {
        if (is_to_be_on) {
            name = "translateCommandPowerOn";
            description = "translateCommandPowerOnDescription";
        } else {
            name = "translateCommandPowerOff";
            description = "translateCommandPowerOffDescription";
        }
        ADD(commands, COMMAND_BUILDING_TURN_ON_OFF, name, description, 0)
    }
    if (building_kind == BUILDING_COPULA)
        return;
    list_lights(this, commands);
    if (has_weapon_to_aim())
        ADD(commands, COMMAND_ATTACK, "translateCommandAttack",
            "translateCommandAttackDescription", 0)
    if (has_weapon_firing_as_10()) {
        switch (weapons_seek_targets()) {
        case 0:
        default:
            name = "translateCommandStateHoldFire";
            break;
        case 1:
            name = "translateCommandStateFireAtWill";
            break;
        }
        Text text;
        Text about;
        look_up_text(&text, name);
        look_up_text(&about, "translateCommandStateFireModeDescription");
        // Without the star and the spaces it begins with
        int star = 0;
        for (int i = 0; i < (int)text.buffer->length; i++) {
            if (text.own_char(i) == ' ')
                continue;
            if (text.own_char(i) == '*') {
                star = 1;
                continue;
            }
            if (star) {
                WideText rest;
                share(text, *text.from(&rest, i));
                rest.release();
            }
            break;
        }
        add_shown(commands, 0x39, text.chars(), about.chars());
    }
    list_weapon_change(this, commands);
    if (has_better_weapon() && building_kind != BUILDING_OF_ANOTHER_RACE)
        ADD(commands, COMMAND_UPGRADE_ALL_WEAPONS, "translateCommandUpgradeAllWeapons",
            "translateCommandUpgradeAllWeaponsDescription", 0)
    if (can_be_supplied())
        ADD(commands, COMMAND_SEND_SUPPLY_REQUEST, "translateCommandSendSupplyRequest",
            "translateCommandSendSupplyRequestDescription", 0)
    if (building_kind == BUILDING_RESEARCH_CENTER)
        list_research(this, commands);
    if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE)
        list_production(this, commands);
    if ((building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL)
        && carried.count > 0 || (building_kind == BUILDING_SILO
        || building_kind == BUILDING_PLASMA_CANNON) && carrier)
        ADD(commands, COMMAND_BUILDING_SUPER_ATTACK, "translateCommandAttack",
            "translateCommandAttackDescription", 0)
    if ((building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL)
        && entry_values[0xdc / 4] != -1 && carried.count < (int)entry_values[0xe0 / 4]
        && has_room_to_carry())
        list_part(this, commands);
    if (building_kind == BUILDING_TELEPORT)
        list_teleport(this, commands);
    if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        ADD(commands, COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
            "translateCommandSetDestinationDescription", 0)
        ADD(commands, COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
            "translateCommandShowDestinationDescription", 0)
    }
    if (building_kind == BUILDING_SUPPLY_CENTER)
        list_suppliers(this, commands);
    if (building_kind == BUILDING_TRANSPORT_CENTER)
        list_transport_centre(this, commands);
    if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC)
        list_refinery(this, commands);
    if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (money + money_to_go > 0)
            ADD(commands, COMMAND_CALL_RESOURCE_TRANSPORTER,
                "translateCommandCallResourceTransporter",
                "translateCommandCallResourceTransporterDescription", 0)
        ADD(commands, COMMAND_GET_MONEY_TO_TRANSPORT_BASE,
            "translateCommandGetMoneyToResourceTransportBase",
            "translateCommandGetMoneyToResourceTransportBaseDescription", 0)
    }
    if (building_kind == BUILDING_SPACE_STATION) {
        ADD(commands, COMMAND_GET_MONEY_TO_SPACE_STATION, "translateCommandGetMoneyToSpaceStation",
            "translateCommandGetMoneyToSpaceStationDescription", 0)
        ADD(commands, COMMAND_PUT_MONEY_FROM_SPACE_STATION,
            "translateCommandPutMoneyFromSpaceStation",
            "translateCommandPutMoneyFromSpaceStationDescription", 0)
    }
    if (building_kind == BUILDING_HEADQUARTERS)
        list_headquarters(this, commands);
    if (building_kind == BUILDING_WEATHER_CONTROL)
        list_weather(this, commands);
}
