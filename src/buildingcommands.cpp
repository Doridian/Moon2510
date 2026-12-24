// The commands a building can be given (Building, src/building.h): the
// list the panel shows, each with its texts by their keys in the language's
// table.
#include <windows.h>
#include <stdlib.h>
#include "building.h"
#include "command.h"
#include "interface.h"
#include "player.h"
#include "state.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"

#pragma inline_depth(255)

extern "C" unsigned LSDAT_009f1b1c;     // the panels a mission does without, by the natives
extern "C" void __stdcall FUN_00518410(WideText *name, int race);
extern "C" WORD DAT_0075e91c[0x168];    // the commands' keys

// The texts with how far it is with selling itself or blowing itself up, and
// what each does then, kept from the first use on; their destructors
extern "C" BYTE LSDAT_0077f050;         // which have been made
extern "C" WideText DAT_0075e250;
extern "C" WideText LSDAT_0077f048;
extern "C" WideText LSDAT_0077f044;
extern "C" WideText LSDAT_0077f040;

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
DESTROYED(LSDAT_0077f040, LS_00439a90)
DESTROYED(LSDAT_0077f044, LS_00439ac0)
DESTROYED(LSDAT_0077f048, LS_00439af0)
DESTROYED(DAT_0075e250, FUN_004378f0)

#define NEED_TEXT(text, bit, destroyed)                                                           \
    if (!(LSDAT_0077f050 & bit)) {                                                                \
        LSDAT_0077f050 |= bit;                                                                    \
        text.init();                                                                              \
        atexit(destroyed);                                                                        \
    }

// One added, its texts by their keys
#define ADD(command, name, description, parameter)                                                \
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
        field_4 = 0;
        field_8 = 0;
        field_c = 0;
        field_10 = 1;
        if (name)
            command_name.assign(name);
        field_18 = 0;
        field_20 = key;
        if (description)
            field_24.assign(description);
    }
};

static __forceinline void add_shown(SelectionCommandArray *commands, int command, const WCHAR *name,
                                    const WCHAR *description)
{
    commands->add(ShownCommand(command, name, description, DAT_0075e91c[command]));
}

void Building::list_commands(SelectionCommandArray *commands)
{
    if (building_kind == BUILDING_WALL || building_kind == BUILDING_UNDER_COPULA)
        return;
    if (building_kind == BUILDING_COPULA && field_25c == -1)
        return;
    if (building_flags & 0x10)
        return;
    if (building_flags & 1) {
        int done = field_122 / g_ticks_a_second;
        NEED_TEXT(DAT_0075e250, 1, FUN_004378f0)
        NEED_TEXT(LSDAT_0077f048, 2, LS_00439af0)
        Text shown;
        if (DAT_0075e250.buffer->length == 0) {
            look_up_text(&DAT_0075e250, "translateBuildingAutodestructionProgress");
            look_up_text(&LSDAT_0077f048, "translateCommandAutodestructionCancelDescription");
        }
        format_wide(&shown, DAT_0075e250.chars(), done);
        add_shown(commands, COMMAND_BUILDING_AUTODESTRUCTION, shown.chars(),
            LSDAT_0077f048.chars());
    } else {
        ADD(COMMAND_BUILDING_AUTODESTRUCTION, "translateCommandAutodestruction",
            "translateCommandAutodestructionDescription", 0)
    }
    if (LS_00415d20() > 0
        && (entry_values[0xac / 4] != -1
            || player_part()->player->race == RACE_LC && entry_values[0xc8 / 4] != -1)) {
        if (building_flags & 8) {
            int done = field_122 / g_ticks_a_second;
            NEED_TEXT(LSDAT_0077f044, 4, LS_00439ac0)
            NEED_TEXT(LSDAT_0077f040, 8, LS_00439a90)
            Text shown;
            if (LSDAT_0077f044.buffer->length == 0) {
                look_up_text(&LSDAT_0077f044, "translateCommandSoldBuildingProgress");
                look_up_text(&LSDAT_0077f040, "translateCommandCancelSellBuildingDescription");
            }
            format_wide(&shown, LSDAT_0077f044.chars(), done);
            add_shown(commands, COMMAND_SELL_BUILDING, shown.chars(), LSDAT_0077f040.chars());
        } else {
            ADD(COMMAND_SELL_BUILDING, "translateCommandSoldBuilding",
                "translateCommandSoldBuildingDescription", 0)
        }
    }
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
        ADD(COMMAND_BUILDING_TURN_ON_OFF, name, description, 0)
    }
    if (building_kind == BUILDING_COPULA)
        return;
    switch (field_c6) {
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
    ADD(COMMAND_SET_LIGHTS, name, description, 0)
    if (FUN_00415240())
        ADD(COMMAND_ATTACK, "translateCommandAttack", "translateCommandAttackDescription", 0)
    if (LS_00415740()) {
        switch (LS_00435480()) {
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
    if (building_kind != BUILDING_COPULA && building_kind != BUILDING_WALL) {
        int armed = 0;
        for (int i = 0; i < 4; i++)
            if (entry_values[0x6c / 4 + i] && !(entry_values[0x6c / 4 + i] & 0x40000000)) {
                armed = 1;
                break;
            }
        if ((armed || FUN_00410c90() || field_a4) && building_kind != 0x22 && !(LSDAT_009f1b1c & 4))
            ADD(COMMAND_CHANGE_WEAPON, "translateCommandChangeWeapon",
                "translateCommandChangeWeaponDescription", 0)
    }
    if (FUN_00411280() && building_kind != 0x22)
        ADD(COMMAND_UPGRADE_ALL_WEAPONS, "translateCommandUpgradeAllWeapons",
            "translateCommandUpgradeAllWeaponsDescription", 0)
    if (FUN_00414fe0())
        ADD(COMMAND_SEND_SUPPLY_REQUEST, "translateCommandSendSupplyRequest",
            "translateCommandSendSupplyRequestDescription", 0)
    if (building_kind == BUILDING_RESEARCH_CENTER) {
        if (!(LSDAT_009f1b1c & 2))
            ADD(COMMAND_CONSTRUCTION, "translateCommandConstruction",
                "translateCommandConstructionDescription", 0)
        if (!(LSDAT_009f1b1c & 1))
            ADD(COMMAND_RESEARCH, "translateCommandResearch",
                "translateCommandResearchDescription", 0)
    }
    if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE) {
        switch (field_1cc) {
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
        ADD(COMMAND_SET_REPEAT_PRODUCTION_MODE, name, description, 0)
        ADD(COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
            "translateCommandSetDestinationDescription", 0)
        ADD(COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
            "translateCommandShowDestinationDescription", 0)
    }
    if ((building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL)
        && carried.count > 0 || (building_kind == BUILDING_SILO
        || building_kind == BUILDING_PLASMA_CANNON) && carrier)
        ADD(COMMAND_BUILDING_SUPER_ATTACK, "translateCommandAttack",
            "translateCommandAttackDescription", 0)
    if ((building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL)
        && entry_values[0xdc / 4] != -1 && carried.count < (int)entry_values[0xe0 / 4]
        && FUN_0041ea40()) {
        switch (building_kind) {
        case BUILDING_POWER_PLANT:
            ADD(COMMAND_BUILDING_ADD_PART, "translateCommandAddGenerator",
                "translateCommandAddGeneratorDescription", 0)
            break;
        case BUILDING_SOLAR_POWER_PLANT:
            ADD(COMMAND_BUILDING_ADD_PART, "translateCommandAddSolarBattery",
                "translateCommandAddSolarBatteryDescription", 0)
            break;
        case BUILDING_BALLISTIC_CONTROL:
            ADD(COMMAND_BUILDING_ADD_PART, "translateCommandAddSilos",
                "translateCommandAddSilosDescription", 0)
            break;
        case BUILDING_PLASMA_CONTROL:
            ADD(COMMAND_BUILDING_ADD_PART, "translateCommandAddPlasmaCannon",
                "translateCommandAddPlasmaCannonDescription", 0)
            break;
        }
    }
    if (building_kind == BUILDING_TELEPORT) {
        ADD(COMMAND_SET_TELEPORT_DESTINATION, "translateCommandSetTeleportDestination",
            "translateCommandSetTeleportDestinationDescription", 0)
        if (field_294)
            ADD(COMMAND_SHOW_TELEPORT_DESTINATION, "translateCommandShowTeleportDestination",
                "translateCommandShowTeleportDestinationDescription", 0)
        ADD(COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
            "translateCommandSetDestinationDescription", 0)
        ADD(COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
            "translateCommandShowDestinationDescription", 0)
    }
    if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        ADD(COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
            "translateCommandSetDestinationDescription", 0)
        ADD(COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
            "translateCommandShowDestinationDescription", 0)
    }
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        ADD(COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetSuppliersLandingZone",
            "translateCommandSetSuppliersLandingZoneDescription", 0)
        ADD(COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowSuppliersLandingZone",
            "translateCommandShowSuppliersLandingZoneDescription", 0)
        switch (field_2a0) {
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
        ADD(COMMAND_SET_SUPPLIERS_RESPONSE, name, description, 0)
    }
    if (building_kind == BUILDING_TRANSPORT_CENTER) {
        if (player_part()->FUN_004cf2d0() > 1) {
            if (field_2e8)
                ADD(COMMAND_TRANSPORT_CENTER_ACTIVE, "translateCommandTransportCenterActive",
                    "translateCommandTransportCenterActiveDescription", 0)
            else
                ADD(COMMAND_TRANSPORT_CENTER_ACTIVE, "translateCommandTransportCenterInactive",
                    "translateCommandTransportCenterInactiveDescription", 0)
        }
        if (field_2e8 && player_part()->player->FUN_00472f60(this))
            ADD(COMMAND_CALL_TRANSPORTER, "translateCommandCallTransporter",
                "translateCommandCallTransporterDescription", 0)
        ADD(COMMAND_SET_ASSEMBLY_POINT, "translateCommandSetDestination",
            "translateCommandSetDestinationDescription", 0)
        ADD(COMMAND_SHOW_ASSEMBLY_POINT, "translateCommandShowDestination",
            "translateCommandShowDestinationDescription", 0)
    }
    if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC) {
        if (player_part()->FUN_004c9000()) {
            int levels = 0;
            for (int i = 0; i < 4; i++)
                if (g_levels[i])
                    levels++;
            if (levels < 2 && player_part()->player->field_290)
                ADD(COMMAND_GIVE_MONEY, "translateCommandGiveMoney",
                    "translateCommandGiveMoneyDescription", 0)
        }
    }
    if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (money + money_to_go > 0)
            ADD(COMMAND_CALL_RESOURCE_TRANSPORTER, "translateCommandCallResourceTransporter",
                "translateCommandCallResourceTransporterDescription", 0)
        ADD(COMMAND_GET_MONEY_TO_TRANSPORT_BASE, "translateCommandGetMoneyToResourceTransportBase",
            "translateCommandGetMoneyToResourceTransportBaseDescription", 0)
    }
    if (building_kind == BUILDING_SPACE_STATION) {
        ADD(COMMAND_GET_MONEY_TO_SPACE_STATION, "translateCommandGetMoneyToSpaceStation",
            "translateCommandGetMoneyToSpaceStationDescription", 0)
        ADD(COMMAND_PUT_MONEY_FROM_SPACE_STATION, "translateCommandPutMoneyFromSpaceStation",
            "translateCommandPutMoneyFromSpaceStationDescription", 0)
    }
    if (building_kind == BUILDING_HEADQUARTERS) {
        if (field_2ef == -1) {
            // What it can leave to the computer, and whose view it can have
            if (!player_part()->FUN_004cfa60(1))
                ADD(COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIResearches",
                    "translateCommandHeadquatersAIResearchesDescription", 1)
            if (!player_part()->FUN_004cfa60(2))
                ADD(COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIConstructions",
                    "translateCommandHeadquatersAIConstructionsDescription", 2)
            if (!player_part()->FUN_004cfa60(4))
                ADD(COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAICannonsAuto",
                    "translateCommandHeadquatersAICannonsAutoDescription", 4)
            if (!player_part()->FUN_004cfa60(8))
                ADD(COMMAND_HEADQUARTERS_AI, "translateCommandHeadquatersAIDefence",
                    "translateCommandHeadquatersAIDefenceDescription", 8)
            for (int i = 0; i < 16; i++) {
                if (i == player_part()->player_number || !g_players[i])
                    continue;
#define THEIR_PART() g_players[i]->part_in(player_part()->get_level_index())
                if (!THEIR_PART() || !THEIR_PART()->get_ai()
                    || !(THEIR_PART()->get_ai()->features & 1))
                    continue;
                if (player_part()->is_friend(THEIR_PART()))
                    continue;
                if (player_part()->player->player_bit & g_players[i]->field_3e)
                    continue;
                Text shown;
                Text about;
                Text player;
                Text format;
                player.assign(g_players[i]->FUN_0046de30());
                FUN_00518410(&player, player_part()->player->race);
                look_up_text(&format, "translateCommandSpyPlayer_s");
                format_wide(&shown, format.chars(), player.chars());
                look_up_text(&format, "translateCommandSpyPlayer_sDescription");
                format_wide(&about, format.chars(), player.chars());
                add_shown(commands, COMMAND_SPY_PLAYER_0 + i, shown.chars(), about.chars());
            }
        } else {
            ADD(COMMAND_HEADQUARTERS_AI_STOP, "translateCommandHeadquatersAIStop",
                "translateCommandHeadquatersAIStopDescription", 0)
        }
    }
    if (building_kind == BUILDING_WEATHER_CONTROL) {
#define ITS_LEVEL() player_part()->get_level()
        if (state == 0x26) {
            if (ITS_LEVEL()->FUN_00568160() && ITS_LEVEL()->FUN_00568160())
                ADD(COMMAND_CREATE_RAIN_STORM, "translateCommandRainStorm",
                    "translateCommandRainStormDescription", 0)
            if (ITS_LEVEL()->FUN_00568180())
                ADD(COMMAND_CREATE_METEOR_RAIN, "translateCommandMeteorRain",
                    "translateCommandMeteorRainDescription", 0)
            if (ITS_LEVEL()->FUN_00568100())
                ADD(COMMAND_REMOVE_CLOUD, "translateCommandClearSky",
                    "translateCommandClearSkyDescription", 0)
        }
        if ((state == 0x25 || state == 0x26) && state_ticks >= 9000) {
            if (ITS_LEVEL()->FUN_00568160())
                ADD(COMMAND_CREATE_RAIN, "translateCommandRain", "translateCommandRainDescription",
                    0)
            if (ITS_LEVEL()->FUN_00568150())
                ADD(COMMAND_CREATE_SNOW, "translateCommandSnow", "translateCommandSnowDescription",
                    0)
            if (ITS_LEVEL()->FUN_005681a0())
                ADD(COMMAND_CREATE_WIND, "translateCommandWind", "translateCommandWindDescription",
                    0)
        }
    }
}
