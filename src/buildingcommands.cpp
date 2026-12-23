// The commands a building can be given (Class_0072c744, src/building.h): the
// list the panel shows, each with its texts by their keys in the language's
// table.
#include <windows.h>
#include <stdlib.h>
#include "building.h"
#include "command.h"
#include "interface.h"
#include "player.h"
#include "state.h"

#pragma inline_depth(255)

extern "C" unsigned LSDAT_009f1b1c;     // the panels a mission does without, by the natives
extern "C" void __stdcall FUN_00518410(LSType_00715ff0 *name, int race);
extern "C" WORD DAT_0075e91c[0x168];    // the commands' keys

// The texts with how far it is with selling itself or blowing itself up, and
// what each does then, kept from the first use on; their destructors
extern "C" BYTE LSDAT_0077f050;         // which have been made
extern "C" LSType_00715ff0 DAT_0075e250;
extern "C" LSType_00715ff0 LSDAT_0077f048;
extern "C" LSType_00715ff0 LSDAT_0077f044;
extern "C" LSType_00715ff0 LSDAT_0077f040;

#define DESTROYED(text, name)                                                                     \
    extern "C" void name()                                                                        \
    {                                                                                             \
        LSType_00715ff0::Buffer *buffer = text.field_0;                                           \
        if (buffer) {                                                                             \
            buffer->less();                                                                       \
            if (buffer->unused())                                                                 \
                FUN_0071e2bc(buffer);                                                             \
        }                                                                                         \
        text.field_0 = 0;                                                                         \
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
    commands->FUN_00477e30(Type_0047ae00(command, name, description, parameter));

// A text of the function's own
struct Text : LSType_00715ff0 {
    __forceinline Text() { init(); }
    __forceinline ~Text() { release(); }
};

// One with its texts made already
struct ShownCommand : Type_0047ae00 {
    __forceinline ShownCommand(int command, const WCHAR *name, const WCHAR *description, int key)
    {
        field_0 = command;
        field_4 = 0;
        field_8 = 0;
        field_c = 0;
        field_10 = 1;
        if (name)
            field_14.assign(name);
        field_18 = 0;
        field_20 = key;
        if (description)
            field_24.assign(description);
    }
};

static __forceinline void add_shown(Class_00731024 *commands, int command, const WCHAR *name,
                                    const WCHAR *description)
{
    commands->FUN_00477e30(ShownCommand(command, name, description, DAT_0075e91c[command]));
}

void Class_0072c744::FUN_00434b30(Class_00731024 *commands)
{
    if (field_fc == 0x24 || field_fc == 0x23)
        return;
    if (field_fc == 0x1a && field_25c == -1)
        return;
    if (field_120 & 0x10)
        return;
    if (field_120 & 1) {
        int done = field_122 / DAT_00740f20;
        NEED_TEXT(DAT_0075e250, 1, FUN_004378f0)
        NEED_TEXT(LSDAT_0077f048, 2, LS_00439af0)
        Text shown;
        if (DAT_0075e250.field_0->field_8 == 0) {
            look_up_text(&DAT_0075e250, "translateBuildingAutodestructionProgress");
            look_up_text(&LSDAT_0077f048, "translateCommandAutodestructionCancelDescription");
        }
        LS_00408f00(&shown, DAT_0075e250.chars(), done);
        add_shown(commands, 0x12b, shown.chars(), LSDAT_0077f048.chars());
    } else {
        ADD(0x12b, "translateCommandAutodestruction",
            "translateCommandAutodestructionDescription", 0)
    }
    if (LS_00415d20() > 0
        && (field_10[0xac / 4] != -1
            || FUN_00477690()->field_8->field_2c == 3 && field_10[0xc8 / 4] != -1)) {
        if (field_120 & 8) {
            int done = field_122 / DAT_00740f20;
            NEED_TEXT(LSDAT_0077f044, 4, LS_00439ac0)
            NEED_TEXT(LSDAT_0077f040, 8, LS_00439a90)
            Text shown;
            if (LSDAT_0077f044.field_0->field_8 == 0) {
                look_up_text(&LSDAT_0077f044, "translateCommandSoldBuildingProgress");
                look_up_text(&LSDAT_0077f040, "translateCommandCancelSellBuildingDescription");
            }
            LS_00408f00(&shown, LSDAT_0077f044.chars(), done);
            add_shown(commands, 0x12c, shown.chars(), LSDAT_0077f040.chars());
        } else {
            ADD(0x12c, "translateCommandSoldBuilding", "translateCommandSoldBuildingDescription",
                0)
        }
    }
    const char *name;
    const char *description;
    if (field_fc != 0x1d) {
        if (field_110) {
            name = "translateCommandPowerOn";
            description = "translateCommandPowerOnDescription";
        } else {
            name = "translateCommandPowerOff";
            description = "translateCommandPowerOffDescription";
        }
        ADD(0x12a, name, description, 0)
    }
    if (field_fc == 0x1a)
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
    ADD(0x38, name, description, 0)
    if (FUN_00415240())
        ADD(8, "translateCommandAttack", "translateCommandAttackDescription", 0)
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
        for (int i = 0; i < (int)text.field_0->field_8; i++) {
            if (text.own_char(i) == ' ')
                continue;
            if (text.own_char(i) == '*') {
                star = 1;
                continue;
            }
            if (star) {
                LSType_00715ff0 rest;
                share(text, *text.LS_00716bf0(&rest, i));
                rest.release();
            }
            break;
        }
        add_shown(commands, 0x39, text.chars(), about.chars());
    }
    if (field_fc != 0x1a && field_fc != 0x24) {
        int armed = 0;
        for (int i = 0; i < 4; i++)
            if (field_10[0x6c / 4 + i] && !(field_10[0x6c / 4 + i] & 0x40000000)) {
                armed = 1;
                break;
            }
        if ((armed || FUN_00410c90() || field_a4) && field_fc != 0x22 && !(LSDAT_009f1b1c & 4))
            ADD(0x9a, "translateCommandChangeWeapon", "translateCommandChangeWeaponDescription", 0)
    }
    if (FUN_00411280() && field_fc != 0x22)
        ADD(0x129, "translateCommandUpgradeAllWeapons",
            "translateCommandUpgradeAllWeaponsDescription", 0)
    if (FUN_00414fe0())
        ADD(0x1e, "translateCommandSendSupplyRequest",
            "translateCommandSendSupplyRequestDescription", 0)
    if (field_fc == 0xc) {
        if (!(LSDAT_009f1b1c & 2))
            ADD(0x98, "translateCommandConstruction", "translateCommandConstructionDescription", 0)
        if (!(LSDAT_009f1b1c & 1))
            ADD(0x99, "translateCommandResearch", "translateCommandResearchDescription", 0)
    }
    if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7) {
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
        ADD(0x12d, name, description, 0)
        ADD(0x123, "translateCommandSetDestination", "translateCommandSetDestinationDescription",
            0)
        ADD(0x9e, "translateCommandShowDestination", "translateCommandShowDestinationDescription",
            0)
    }
    if ((field_fc == 0xe || field_fc == 0xf) && field_158.field_8 > 0
        || (field_fc == 0x14 || field_fc == 0x15) && field_154)
        ADD(0x120, "translateCommandAttack", "translateCommandAttackDescription", 0)
    if ((field_fc == 1 || field_fc == 2 || field_fc == 0xe || field_fc == 0xf)
        && field_10[0xdc / 4] != -1 && field_158.field_8 < (int)field_10[0xe0 / 4] && FUN_0041ea40()) {
        switch (field_fc) {
        case 1:
            ADD(0x121, "translateCommandAddGenerator", "translateCommandAddGeneratorDescription", 0)
            break;
        case 2:
            ADD(0x121, "translateCommandAddSolarBattery",
                "translateCommandAddSolarBatteryDescription", 0)
            break;
        case 0xe:
            ADD(0x121, "translateCommandAddSilos", "translateCommandAddSilosDescription", 0)
            break;
        case 0xf:
            ADD(0x121, "translateCommandAddPlasmaCannon",
                "translateCommandAddPlasmaCannonDescription", 0)
            break;
        }
    }
    if (field_fc == 0x10) {
        ADD(0x122, "translateCommandSetTeleportDestination",
            "translateCommandSetTeleportDestinationDescription", 0)
        if (field_294)
            ADD(0x9f, "translateCommandShowTeleportDestination",
                "translateCommandShowTeleportDestinationDescription", 0)
        ADD(0x123, "translateCommandSetDestination", "translateCommandSetDestinationDescription",
            0)
        ADD(0x9e, "translateCommandShowDestination", "translateCommandShowDestinationDescription",
            0)
    }
    if (field_fc == 0x19) {
        ADD(0x123, "translateCommandSetDestination", "translateCommandSetDestinationDescription",
            0)
        ADD(0x9e, "translateCommandShowDestination", "translateCommandShowDestinationDescription",
            0)
    }
    if (field_fc == 8) {
        ADD(0x123, "translateCommandSetSuppliersLandingZone",
            "translateCommandSetSuppliersLandingZoneDescription", 0)
        ADD(0x9e, "translateCommandShowSuppliersLandingZone",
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
        ADD(0x124, name, description, 0)
    }
    if (field_fc == 0x1d) {
        if (FUN_00477690()->FUN_004cf2d0() > 1) {
            if (field_2e8)
                ADD(0x125, "translateCommandTransportCenterActive",
                    "translateCommandTransportCenterActiveDescription", 0)
            else
                ADD(0x125, "translateCommandTransportCenterInactive",
                    "translateCommandTransportCenterInactiveDescription", 0)
        }
        if (field_2e8 && FUN_00477690()->field_8->FUN_00472f60(this))
            ADD(0x136, "translateCommandCallTransporter",
                "translateCommandCallTransporterDescription", 0)
        ADD(0x123, "translateCommandSetDestination", "translateCommandSetDestinationDescription",
            0)
        ADD(0x9e, "translateCommandShowDestination", "translateCommandShowDestinationDescription",
            0)
    }
    if (field_fc == 0xa || field_fc == 0x1f) {
        if (FUN_00477690()->FUN_004c9000()) {
            int levels = 0;
            for (int i = 0; i < 4; i++)
                if (DAT_00767aac[i])
                    levels++;
            if (levels < 2 && FUN_00477690()->field_8->field_290)
                ADD(0x9d, "translateCommandGiveMoney", "translateCommandGiveMoneyDescription", 0)
        }
    }
    if (field_fc == 0xb || field_fc == 0x20) {
        if (field_21c + field_218 > 0)
            ADD(0x137, "translateCommandCallResourceTransporter",
                "translateCommandCallResourceTransporterDescription", 0)
        ADD(0x126, "translateCommandGetMoneyToResourceTransportBase",
            "translateCommandGetMoneyToResourceTransportBaseDescription", 0)
    }
    if (field_fc == 0x1c) {
        ADD(0x127, "translateCommandGetMoneyToSpaceStation",
            "translateCommandGetMoneyToSpaceStationDescription", 0)
        ADD(0x128, "translateCommandPutMoneyFromSpaceStation",
            "translateCommandPutMoneyFromSpaceStationDescription", 0)
    }
    if (field_fc == 0xd) {
        if (field_2ef == -1) {
            // What it can leave to the computer, and whose view it can have
            if (!FUN_00477690()->FUN_004cfa60(1))
                ADD(0x138, "translateCommandHeadquatersAIResearches",
                    "translateCommandHeadquatersAIResearchesDescription", 1)
            if (!FUN_00477690()->FUN_004cfa60(2))
                ADD(0x138, "translateCommandHeadquatersAIConstructions",
                    "translateCommandHeadquatersAIConstructionsDescription", 2)
            if (!FUN_00477690()->FUN_004cfa60(4))
                ADD(0x138, "translateCommandHeadquatersAICannonsAuto",
                    "translateCommandHeadquatersAICannonsAutoDescription", 4)
            if (!FUN_00477690()->FUN_004cfa60(8))
                ADD(0x138, "translateCommandHeadquatersAIDefence",
                    "translateCommandHeadquatersAIDefenceDescription", 8)
            for (int i = 0; i < 16; i++) {
                if (i == FUN_00477690()->field_1c || !DAT_00767a6c[i])
                    continue;
#define THEIR_PART() DAT_00767a6c[i]->FUN_0046ded0(FUN_00477690()->FUN_004c82c0())
                if (!THEIR_PART() || !THEIR_PART()->FUN_004c8ff0()
                    || !(THEIR_PART()->FUN_004c8ff0()->field_1c4 & 1))
                    continue;
                if (FUN_00477690()->is_friend(THEIR_PART()))
                    continue;
                if (FUN_00477690()->field_8->field_30 & DAT_00767a6c[i]->field_3e)
                    continue;
                Text shown;
                Text about;
                Text player;
                Text format;
                player.assign(DAT_00767a6c[i]->FUN_0046de30());
                FUN_00518410(&player, FUN_00477690()->field_8->field_2c);
                look_up_text(&format, "translateCommandSpyPlayer_s");
                LS_00408f00(&shown, format.chars(), player.chars());
                look_up_text(&format, "translateCommandSpyPlayer_sDescription");
                LS_00408f00(&about, format.chars(), player.chars());
                add_shown(commands, 0x13a + i, shown.chars(), about.chars());
            }
        } else {
            ADD(0x139, "translateCommandHeadquatersAIStop",
                "translateCommandHeadquatersAIStopDescription", 0)
        }
    }
    if (field_fc == 0x18) {
#define ITS_LEVEL() FUN_00477690()->FUN_004c82b0()
        if (field_150 == 0x26) {
            if (ITS_LEVEL()->FUN_00568160() && ITS_LEVEL()->FUN_00568160())
                ADD(0x131, "translateCommandRainStorm", "translateCommandRainStormDescription", 0)
            if (ITS_LEVEL()->FUN_00568180())
                ADD(0x132, "translateCommandMeteorRain", "translateCommandMeteorRainDescription", 0)
            if (ITS_LEVEL()->FUN_00568100())
                ADD(0x134, "translateCommandClearSky", "translateCommandClearSkyDescription", 0)
        }
        if ((field_150 == 0x25 || field_150 == 0x26) && field_1a0 >= 9000) {
            if (ITS_LEVEL()->FUN_00568160())
                ADD(0x12f, "translateCommandRain", "translateCommandRainDescription", 0)
            if (ITS_LEVEL()->FUN_00568150())
                ADD(0x130, "translateCommandSnow", "translateCommandSnowDescription", 0)
            if (ITS_LEVEL()->FUN_005681a0())
                ADD(0x133, "translateCommandWind", "translateCommandWindDescription", 0)
        }
    }
}
