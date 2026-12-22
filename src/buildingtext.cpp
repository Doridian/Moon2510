// What the selection's panel says of a building (src/pages.h, Class_00733ce4;
// 0x4da780, Lost Souls' 0x4db5d0): what it has of its own by its kind, looked
// at each time and shown again once any of it has changed.
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "window.h"
#include "widgets.h"
#include "building.h"
#include "part.h"
#include "pagestrings.h"

extern "C" Class_0073d150 *DAT_00781414;    // the one shown, counted

// The ends of its static texts, which the compiler makes
STATIC_TEXT(LSDAT_007a2528, FUN_004e0970)
STATIC_TEXT(LSDAT_007a2524, FUN_004e0940)
STATIC_TEXT(LSDAT_007a2520, LS_004e02c0)
STATIC_TEXT(DAT_007812fc, FUN_004e0670)
STATIC_TEXT(DAT_007812f8, FUN_004e0640)
STATIC_TEXT(DAT_007812f4, FUN_004e0610)
STATIC_TEXT(DAT_007812f0, FUN_004e05e0)
STATIC_TEXT(DAT_007812ec, FUN_004e05b0)
STATIC_TEXT(DAT_007812e8, FUN_004e0580)
STATIC_TEXT(DAT_007812e4, FUN_004e0550)
STATIC_TEXT(DAT_007812e0, FUN_004e0520)
STATIC_TEXT(DAT_007812d8, FUN_004e04f0)
STATIC_TEXT(DAT_007812d4, FUN_004e04c0)
STATIC_TEXT(DAT_007812d0, FUN_004e0490)
STATIC_TEXT(DAT_007812cc, FUN_004e0460)
STATIC_TEXT(DAT_007812c8, FUN_004e0430)
STATIC_TEXT(DAT_007812c4, FUN_004e0400)
STATIC_TEXT(DAT_007812c0, FUN_004e03d0)
STATIC_TEXT(DAT_007812bc, FUN_004e03a0)
STATIC_TEXT(DAT_007812b4, FUN_004e0370)
STATIC_TEXT(DAT_007812b0, FUN_004e0340)
STATIC_TEXT(DAT_007812ac, FUN_004e0310)
STATIC_TEXT(DAT_007812a8, FUN_004e02e0)
STATIC_TEXT(DAT_007812a4, FUN_004e02b0)
STATIC_TEXT(DAT_007812a0, FUN_004e0280)
STATIC_TEXT(DAT_0078129c, FUN_004e0250)
STATIC_TEXT(DAT_00781298, FUN_004e0220)
STATIC_TEXT(DAT_00781290, FUN_004e01f0)
STATIC_TEXT(DAT_0078128c, FUN_004e01c0)
STATIC_TEXT(DAT_00781288, FUN_004e0190)
STATIC_TEXT(DAT_00781284, FUN_004e0160)
STATIC_TEXT(DAT_00781280, FUN_004e0130)
STATIC_TEXT(DAT_0078127c, FUN_004e0100)
STATIC_TEXT(DAT_00781278, FUN_004e00d0)
STATIC_TEXT(DAT_00781274, FUN_004e00a0)
STATIC_TEXT(DAT_0078126c, FUN_004e0070)
STATIC_TEXT(DAT_00781268, FUN_004e0040)
STATIC_TEXT(DAT_00781264, FUN_004e0010)
STATIC_TEXT(DAT_00781260, FUN_004dffe0)
STATIC_TEXT(DAT_0078125c, FUN_004dffb0)
STATIC_TEXT(DAT_00781258, FUN_004dff80)
STATIC_TEXT(DAT_00781254, FUN_004dff50)
STATIC_TEXT(DAT_00781250, FUN_004dff20)
STATIC_TEXT(DAT_00781248, FUN_004dfef0)
STATIC_TEXT(DAT_00781244, FUN_004dfec0)
STATIC_TEXT(DAT_00781240, FUN_004dfe90)
STATIC_TEXT(DAT_0078123c, FUN_004dfe60)
STATIC_TEXT(DAT_00781238, FUN_004dfe30)
STATIC_TEXT(DAT_00781234, FUN_004dfe00)
STATIC_TEXT(DAT_00781230, FUN_004dfdd0)
STATIC_TEXT(DAT_0078122c, FUN_004dfda0)
STATIC_TEXT(DAT_00781224, FUN_004dfd70)
STATIC_TEXT(DAT_00781220, FUN_004dfd40)
STATIC_TEXT(DAT_0078121c, FUN_004dfd10)
STATIC_TEXT(DAT_00781218, FUN_004dfce0)
STATIC_TEXT(DAT_00781214, FUN_004dfcb0)
STATIC_TEXT(DAT_00781210, FUN_004dfc80)
STATIC_TEXT(DAT_00781200, FUN_004dfbf0)
STATIC_TEXT(DAT_007811fc, FUN_004dfbc0)
STATIC_TEXT(DAT_0078120c, FUN_004dfc50)
STATIC_TEXT(DAT_00781208, FUN_004dfc20)
STATIC_TEXT(DAT_007811f8, FUN_004dfb90)
STATIC_TEXT(DAT_007811f4, FUN_004dfb60)
STATIC_TEXT(DAT_007811f0, FUN_004dfb30)
STATIC_TEXT(DAT_007811ec, FUN_004dfb00)
STATIC_TEXT(DAT_007811e8, FUN_004dfad0)
STATIC_TEXT(DAT_007811e4, FUN_004dfaa0)
STATIC_TEXT(DAT_007811dc, FUN_004dfa70)
STATIC_TEXT(DAT_007811d8, FUN_004dfa40)
STATIC_TEXT(DAT_007811d4, FUN_004dfa10)
STATIC_TEXT(DAT_007811d0, FUN_004df9e0)
STATIC_TEXT(DAT_007811cc, FUN_004df9b0)
STATIC_TEXT(DAT_007811c8, FUN_004df980)
STATIC_TEXT(DAT_00781308, FUN_004e06d0)
STATIC_TEXT(DAT_00781304, FUN_004e06a0)
STATIC_TEXT(DAT_0078133c, FUN_004e0910)
STATIC_TEXT(DAT_00781338, FUN_004e08e0)
STATIC_TEXT(DAT_00781334, FUN_004e08b0)
STATIC_TEXT(DAT_00781330, FUN_004e0880)
STATIC_TEXT(DAT_0078132c, FUN_004e0850)
STATIC_TEXT(DAT_00781328, FUN_004e0820)
STATIC_TEXT(DAT_00781320, FUN_004e07f0)
STATIC_TEXT(DAT_0078131c, FUN_004e07c0)
STATIC_TEXT(DAT_00781318, FUN_004e0790)
STATIC_TEXT(DAT_00781314, FUN_004e0760)
STATIC_TEXT(DAT_00781310, FUN_004e0730)
STATIC_TEXT(DAT_0078130c, FUN_004e0700)

// What it gives: a generator, or one that others carry, while it's on
static __forceinline int given_by(Class_0072c744 *building)
{
    if ((building->field_fc == 2 || building->field_fc == 1 || building->field_154)
        && building->field_110 && !(building->field_4 & 8))
        return building->field_16c;
    return 0;
}

static __forceinline int takes_power(Class_0072c744 *building)
{
    int takes = 0 < building->field_10[0xd4 / 4];
    return takes;
}

// Kept, and whether it has changed
#define KEEP(index, value)                                                     \
    if (value != field_24c[index]) {                                           \
        changed = 1;                                                           \
        field_24c[index] = value;                                              \
    }
#define KEEP_BOTH(index, value, index_2, value_2)                              \
    if (value != field_24c[index] || value_2 != field_24c[index_2]) {          \
        field_24c[index] = value;                                              \
        field_24c[index_2] = value_2;                                          \
        changed = 1;                                                           \
    }
#define KEEP_THREE(index, value, index_2, value_2, index_3, value_3)           \
    if (value != field_24c[index] || value_2 != field_24c[index_2]             \
        || value_3 != field_24c[index_3]) {                                    \
        field_24c[index] = value;                                              \
        field_24c[index_2] = value_2;                                          \
        field_24c[index_3] = value_3;                                          \
        changed = 1;                                                           \
    }

// A line added: the text looked up as it is, or with numbers in it
#define ADD_LINE(text)                                                         \
    LSDAT_007a2520.append(text.field_0->field_c);                              \
    LSDAT_007a2520.append(L"\n");
#define ADD_NUMBER(number)                                                     \
    FUN_00408c50(&LSDAT_007a2524, LSDAT_007a2528.field_0->field_c, number);    \
    ADD_LINE(LSDAT_007a2524)
#define ADD_NUMBERS(number, number_2)                                          \
    FUN_00408c50(&LSDAT_007a2524, LSDAT_007a2528.field_0->field_c, number, number_2);       \
    ADD_LINE(LSDAT_007a2524)

void Class_00733ce4::FUN_004da780()
{
    int changed = 0;
    Class_0072c744 *building = (Class_0072c744 *)DAT_00781414;
    if (!building || building->field_fc == 0x24)
        return;
    if (building->field_fc == 1 || building->field_fc == 2 || building->field_fc == 0x17
        || building->field_fc == 0x16) {
        if (building->field_fc == 1 || building->field_fc == 2) {
            int power = given_by(building);
            KEEP(3, power)
            int most = building->field_10[0xe0 / 4];
            if (most > 0) {
                int count = building->FUN_0042efe0();
                KEEP_BOTH(4, count, 5, most)
            }
            int available = building->FUN_00422d30();
            int needed = building->FUN_00422db0();
            KEEP_BOTH(6, available, 7, needed)
        } else {
            int power = given_by(building);
            KEEP(3, power)
        }
    } else {
        if (building->field_114 != field_24c[0]) {
            field_24c[0] = building->field_114;
            if (building->field_fc != 1 && building->field_fc != 2 && building->field_fc != 0x17
                && building->field_fc != 0x16 && takes_power(building) && building->field_fc != 0x1a
                && building->field_fc != 0x24 && building->field_fc != 0x23)
                changed = 1;
        }
        switch (building->field_fc) {
        case 6:
        case 7:
        case 0x21: {
            int limited = building->FUN_00477690()->field_8->LS_0054c0a0();
            int left = building->FUN_00477690()->field_8->FUN_004734c0();
            KEEP_BOTH(1, limited, 3, left)
            break;
        }
        case 4: {
            int charging = building->field_150 == 0x28;
            int energy = (unsigned)(building->field_19c * 100) / (unsigned)building->field_190;
            KEEP_BOTH(1, charging, 3, energy)
            break;
        }
        case 9:
        case 0x1f:
        case 0x20: {
            int left = building->FUN_00423620();
            KEEP(3, left)
            if (building->field_fc == 0xb || building->field_fc == 0x20) {
                int money = building->field_21c + building->field_218;
                KEEP(4, money)
            }
            break;
        }
        case 0xb: {
            int money = building->field_21c + building->field_218;
            KEEP(3, money)
            break;
        }
        case 0x1c: {
            int money = building->field_21c + building->field_218;
            KEEP(3, money)
            int needed = building->FUN_004240e0();
            KEEP(4, needed)
            int sent = building->FUN_00477690()->field_8->FUN_004739b0();
            KEEP(5, sent)
            break;
        }
        case 0xa: {
            int resources = building->field_20c;
            KEEP(3, resources)
            break;
        }
        case 0xe: {
            int count = building->FUN_0042efe0();
            int most = building->field_10[0xe0 / 4];
            KEEP_BOTH(3, count, 4, most)
            break;
        }
        case 0xf: {
            int count = building->FUN_0042efe0();
            int most = building->field_10[0xe0 / 4];
            KEEP_BOTH(3, count, 4, most)
            break;
        }
        case 0x14: {
            int carried = building->field_154 != 0;
            int ready = building->FUN_0042eed0();
            KEEP_BOTH(1, carried, 2, ready)
            break;
        }
        case 0x15: {
            int carried = building->field_154 != 0;
            int ready = building->FUN_0042eed0();
            int charge = building->FUN_0042ef50();
            KEEP_THREE(1, carried, 2, ready, 3, charge)
            break;
        }
        case 0x11: {
            int ready = building->FUN_0042eed0();
            int charge = building->FUN_0042ef50();
            KEEP_BOTH(1, ready, 3, charge)
            break;
        }
        case 0x10: {
            Class_0072c744 *other = building->FUN_00430d00();
            unsigned x = 0, y = 0;
            if (other) {
                Type_004127b0 at(0, 0, 0);
                at.FUN_00413220(&other->field_24);
                x = at.field_0 >> 8;
                y = at.field_2 >> 8;
            }
            int connected = other != 0;
            KEEP_THREE(1, connected, 3, x, 4, y)
            break;
        }
        case 8: {
            int all, idle;
            building->FUN_00433000(&all, &idle);
            KEEP(3, all)
            KEEP(4, building->field_2ac.field_8)
            break;
        }
        case 0x18: {
            int state = building->FUN_00434a20();
            KEEP(1, state)
            if (field_24c[1] == 0x25) {
                int charge = building->FUN_00434a30();
                KEEP(3, charge)
            }
            break;
        }
        case 0x1a: {
            int money = building->field_1f0 - building->field_1ec;
            KEEP(3, money)
            break;
        }
        case 0x1d: {
            int landing = building->FUN_00434680();
            KEEP(1, landing)
            if (landing) {
                int time = building->FUN_004346a0();
                KEEP(3, time)
            }
            break;
        }
        case 0xd: {
            int state = building->FUN_00434b00();
            KEEP(3, state)
            break;
        }
        }
    }
    if (!(building->field_120 & 0x10) && !changed)
        return;

    START_STATIC(LSDAT_007a2528, DAT_00781348, 1, FUN_004e0970)
    START_STATIC(LSDAT_007a2524, DAT_00781348, 2, FUN_004e0940)
    START_STATIC(LSDAT_007a2520, DAT_00781348, 4, LS_004e02c0)
    LSDAT_007a2520.assign(LSDAT_0077ae2c);
    if (building->field_fc == 1 || building->field_fc == 2 || building->field_fc == 0x17
        || building->field_fc == 0x16) {
        if (building->field_fc == 1 || building->field_fc == 2) {
            LONG_OR_SHORT(LSDAT_007a2528, DAT_0078133c, 8, FUN_004e0910,
                          "translateBuildingPowerPlantPowerLong", DAT_00781338, DAT_00781348, 0x10,
                          FUN_004e08e0, "translateBuildingPowerPlantPowerShort", DAT_00781348)
            ADD_NUMBER(field_24c[3])
            if (field_24c[5] > 0) {
                if (building->field_fc == 1) {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_00781334, 0x20, FUN_004e08b0,
                                  "translateBuildingPowerPlantGeneratorLong", DAT_00781330, DAT_00781348, 0x40,
                                  FUN_004e0880, "translateBuildingPowerPlantGeneratorShort", DAT_00781348)
                } else {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_0078132c, 0x80, FUN_004e0850,
                                  "translateBuildingSolarBatteryLong", DAT_00781328, LSDAT_007a2508, 1,
                                  FUN_004e0820, "translateBuildingSolarBatteryShort", DAT_00781348)
                }
                ADD_NUMBERS(field_24c[4], field_24c[5])
            }
            LONG_OR_SHORT(LSDAT_007a2528, DAT_00781320, 2, FUN_004e07f0,
                          "translateBuildingPowerPlantPowerSumLong", DAT_0078131c, LSDAT_007a2508, 4,
                          FUN_004e07c0, "translateBuildingPowerPlantPowerSumShort", LSDAT_007a2508)
            ADD_LINE(LSDAT_007a2528)
            LONG_OR_SHORT(LSDAT_007a2528, DAT_00781318, 8, FUN_004e0790,
                          "translateBuildingPowerPlantAvailableLong", DAT_00781314, LSDAT_007a2508, 0x10,
                          FUN_004e0760, "translateBuildingPowerPlantAvailableShort", LSDAT_007a2508)
            ADD_NUMBER(field_24c[6])
            LONG_OR_SHORT(LSDAT_007a2528, DAT_00781310, 0x20, FUN_004e0730,
                          "translateBuildingPowerPlantNeededLong", DAT_0078130c, LSDAT_007a2508, 0x40,
                          FUN_004e0700, "translateBuildingPowerPlantNeededShort", LSDAT_007a2508)
            ADD_NUMBER(field_24c[7])
        } else {
            LONG_OR_SHORT(LSDAT_007a2528, DAT_00781308, 0x80, FUN_004e06d0,
                          "translateBuildingGeneratorPowerLong", DAT_00781304, LSDAT_007a24e4, 1,
                          FUN_004e06a0, "translateBuildingGeneratorPowerShort", LSDAT_007a2508)
            ADD_NUMBER(field_24c[3])
        }
    } else {
        if (takes_power(building) && building->field_fc != 0x24 && building->field_fc != 0x23) {
            if (field_24c[0]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812fc, 2, FUN_004e0670,
                              "translateBuildingPowerOnLong", DAT_007812f8, LSDAT_007a24e4, 4,
                              FUN_004e0640, "translateBuildingPowerOnShort", LSDAT_007a24e4)
            } else {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812f4, 8, FUN_004e0610,
                              "translateBuildingPowerOffLong", DAT_007812f0, LSDAT_007a24e4, 0x10,
                              FUN_004e05e0, "translateBuildingPowerOffShort", LSDAT_007a24e4)
            }
            ADD_LINE(LSDAT_007a2528)
        }
        switch (building->field_fc) {
        case 6:
        case 7:
        case 0x21:
            if (field_24c[1]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812ec, 0x20, FUN_004e05b0,
                              "translateBuildingUnitsLimitLeftLong", DAT_007812e8, LSDAT_007a24e4, 0x40,
                              FUN_004e0580, "translateBuildingUnitsLimitLeftShort", LSDAT_007a24e4)
                ADD_NUMBER(field_24c[3])
            }
            break;
        case 4:
            if (field_24c[0]) {
                if (field_24c[1]) {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_007812e4, 0x80, FUN_004e0550,
                                  "translateBuildingAccumulatorChargingLong", DAT_007812e0, LSDAT_007a24c0, 1,
                                  FUN_004e0520, "translateBuildingAccumulatorChargingShort", LSDAT_007a24e4)
                } else {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_007812d8, 2, FUN_004e04f0,
                                  "translateBuildingAccumulatorDischargingLong", DAT_007812d4, LSDAT_007a24c0, 4,
                                  FUN_004e04c0, "translateBuildingAccumulatorDischargingShort", LSDAT_007a24c0)
                }
                ADD_LINE(LSDAT_007a2528)
            }
            LONG_OR_SHORT(LSDAT_007a2528, DAT_007812d0, 8, FUN_004e0490,
                          "translateBuildingAccumulatorEnergyLong", DAT_007812cc, LSDAT_007a24c0, 0x10,
                          FUN_004e0460, "translateBuildingAccumulatorEnergyShort", LSDAT_007a24c0)
            ADD_NUMBER(field_24c[3])
            break;
        case 9:
        case 0x1f:
        case 0x20:
            if (field_24c[3] > 0) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812c8, 0x20, FUN_004e0430,
                              "translateBuildingMineMoneyLeftLong", DAT_007812c4, LSDAT_007a24c0, 0x40,
                              FUN_004e0400, "translateBuildingMineMoneyLeftShort", LSDAT_007a24c0)
                ADD_NUMBER(field_24c[3])
            } else {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812c0, 0x80, FUN_004e03d0,
                              "translateBuildingMineExploitedLong", DAT_007812bc, LSDAT_007a249c, 1,
                              FUN_004e03a0, "translateBuildingMineExploitedShort", LSDAT_007a24c0)
                ADD_LINE(LSDAT_007a2528)
            }
            if (building->field_fc == 0xb || building->field_fc == 0x20) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007812b4, 2, FUN_004e0370,
                              "translateBuildingTransportBaseResourcesLong", DAT_007812b0, LSDAT_007a249c, 4,
                              FUN_004e0340, "translateBuildingTransportBaseResourcesShort", LSDAT_007a249c)
                ADD_NUMBER(field_24c[4])
            }
            break;
        case 0xb:
            LONG_OR_SHORT(LSDAT_007a2528, DAT_007812ac, 8, FUN_004e0310,
                          "translateBuildingTransportBaseResourcesLong", DAT_007812a8, LSDAT_007a249c, 0x10,
                          FUN_004e02e0, "translateBuildingTransportBaseResourcesShort", LSDAT_007a249c)
            ADD_NUMBER(field_24c[3])
            break;
        case 0x1c:
            LONG_OR_SHORT(LSDAT_007a2528, DAT_007812a4, 0x20, FUN_004e02b0,
                          "translateBuildingTransportBaseResourcesLong", DAT_007812a0, LSDAT_007a249c, 0x40,
                          FUN_004e0280, "translateBuildingTransportBaseResourcesShort", LSDAT_007a249c)
            ADD_NUMBER(field_24c[3])
            LONG_OR_SHORT(LSDAT_007a2528, DAT_0078129c, 0x80, FUN_004e0250,
                          "translateBuildingSpaceStationNeededLong", DAT_00781298, LSDAT_007a2478, 1,
                          FUN_004e0220, "translateBuildingSpaceStationNeededShort", LSDAT_007a249c)
            ADD_NUMBER(field_24c[4])
            if (field_24c[5] > 0) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781290, 2, FUN_004e01f0,
                              "translateBuildingSpaceStationFromMissionsLong", DAT_0078128c, LSDAT_007a2478, 4,
                              FUN_004e01c0, "translateBuildingSpaceStationFromMissionsShort", LSDAT_007a2478)
                ADD_NUMBER(field_24c[5])
            }
            break;
        case 0xa:
            if (building->field_10[0xf4 / 4] & 0x11) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781288, 8, FUN_004e0190,
                              "translateBuildingRafineryContainersLong", DAT_00781284, LSDAT_007a2478, 0x10,
                              FUN_004e0160, "translateBuildingRafineryContainersShort", LSDAT_007a2478)
            } else {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781280, 0x20, FUN_004e0130,
                              "translateBuildingRafineryResourcesLong", DAT_0078127c, LSDAT_007a2478, 0x40,
                              FUN_004e0100, "translateBuildingRafineryResourcesShort", LSDAT_007a2478)
            }
            ADD_NUMBER(field_24c[3])
            break;
        case 0xe:
            LONG_OR_SHORT(LSDAT_007a2528, DAT_00781278, 0x80, FUN_004e00d0,
                          "translateBuildingBalisticControlLong", DAT_00781274, LSDAT_007a2454, 1,
                          FUN_004e00a0, "translateBuildingBalisticControlShort", LSDAT_007a2478)
            ADD_NUMBERS(field_24c[3], field_24c[4])
            break;
        case 0xf:
            LONG_OR_SHORT(LSDAT_007a2528, DAT_0078126c, 2, FUN_004e0070,
                          "translateBuildingPlasmaControlLong", DAT_00781268, LSDAT_007a2454, 4,
                          FUN_004e0040, "translateBuildingPlasmaControlShort", LSDAT_007a2454)
            ADD_NUMBERS(field_24c[3], field_24c[4])
            break;
        case 0x14:
            if (field_24c[1]) {
                if (field_24c[2]) {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_00781264, 8, FUN_004e0010,
                                  "translateBuildingSilosReadyLong", DAT_00781260, LSDAT_007a2454, 0x10,
                                  FUN_004dffe0, "translateBuildingSilosReadyShort", LSDAT_007a2454)
                } else {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_0078125c, 0x20, FUN_004dffb0,
                                  "translateBuildingSilosEmptyLong", DAT_00781258, LSDAT_007a2454, 0x40,
                                  FUN_004dff80, "translateBuildingSilosEmptyShort", LSDAT_007a2454)
                }
                ADD_LINE(LSDAT_007a2528)
            }
            break;
        case 0x15:
            if (field_24c[1]) {
                if (field_24c[2]) {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_00781254, 0x80, FUN_004dff50,
                                  "translateBuildingPlasmaReadyLong", DAT_00781250, LSDAT_007a2430, 1,
                                  FUN_004dff20, "translateBuildingPlasmaReadyShort", LSDAT_007a2454)
                    ADD_LINE(LSDAT_007a2528)
                } else {
                    LONG_OR_SHORT(LSDAT_007a2528, DAT_00781248, 2, FUN_004dfef0,
                                  "translateBuildingPlasmaChargingLong", DAT_00781244, LSDAT_007a2430, 4,
                                  FUN_004dfec0, "translateBuildingPlasmaChargingShort", LSDAT_007a2430)
                    ADD_NUMBER(field_24c[3])
                }
            }
            break;
        case 0x11:
            if (field_24c[1]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781240, 8, FUN_004dfe90,
                              "translateBuildingPlasmaReadyLong", DAT_0078123c, LSDAT_007a2430, 0x10,
                              FUN_004dfe60, "translateBuildingPlasmaReadyShort", LSDAT_007a2430)
                ADD_LINE(LSDAT_007a2528)
            } else {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781238, 0x20, FUN_004dfe30,
                              "translateBuildingPlasmaChargingLong", DAT_00781234, LSDAT_007a2430, 0x40,
                              FUN_004dfe00, "translateBuildingPlasmaChargingShort", LSDAT_007a2430)
                ADD_NUMBER(field_24c[3])
            }
            break;
        case 0x10:
            if (field_24c[1]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781230, 0x80, FUN_004dfdd0,
                              "translateBuildingTeleportConnectedLong", DAT_0078122c, LSDAT_007a240c, 1,
                              FUN_004dfda0, "translateBuildingTeleportConnectedShort", LSDAT_007a2430)
                ADD_LINE(LSDAT_007a2528)
            } else {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781224, 2, FUN_004dfd70,
                              "translateBuildingTeleportNotConnectedLong", DAT_00781220, LSDAT_007a240c, 4,
                              FUN_004dfd40, "translateBuildingTeleportNotConnectedShort", LSDAT_007a240c)
                ADD_NUMBER(field_24c[3])
            }
            break;
        case 8:
            LONG_OR_SHORT(LSDAT_007a2528, DAT_0078121c, 8, FUN_004dfd10,
                          "translateBuildingSupplyCentersSuppliersLong", DAT_00781218, LSDAT_007a240c, 0x10,
                          FUN_004dfce0, "translateBuildingSupplyCentersSuppliersShort", LSDAT_007a240c)
            ADD_NUMBER(field_24c[3])
            if (field_24c[4]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781214, 0x20, FUN_004dfcb0,
                              "translateBuildingSupplyCentersRequestsLong", DAT_00781210, LSDAT_007a240c, 0x40,
                              FUN_004dfc80, "translateBuildingSupplyCentersRequestsShort", LSDAT_007a240c)
                ADD_NUMBER(field_24c[4])
            }
            break;
        case 0x18:
            if (field_24c[1] == 0x25) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_0078120c, 0x80, FUN_004dfc50,
                              "translateBuildingWetherControlChargingLong", DAT_00781208, LSDAT_007a23e8, 1,
                              FUN_004dfc20, "translateBuildingWetherControlChargingShort", LSDAT_007a240c)
                ADD_NUMBER(field_24c[3])
            } else if (field_24c[1] == 0x26) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_00781200, 2, FUN_004dfbf0,
                              "translateBuildingWetherControlReadyLong", DAT_007811fc, LSDAT_007a23e8, 4,
                              FUN_004dfbc0, "translateBuildingWetherControlReadyShort", LSDAT_007a23e8)
                ADD_LINE(LSDAT_007a2528)
            }
            break;
        case 0x1a:
            if (!(building->field_fc == 0x1a && building->field_25c == -1)) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007811f8, 8, FUN_004dfb90,
                              "translateBuildingCopulaMoneyLong", DAT_007811f4, LSDAT_007a23e8, 0x10,
                              FUN_004dfb60, "translateBuildingCopulaMoneyShort", LSDAT_007a23e8)
                ADD_NUMBER(field_24c[3])
            }
            break;
        case 0x1d:
            if (field_24c[1]) {
                LONG_OR_SHORT(LSDAT_007a2528, DAT_007811f0, 0x20, FUN_004dfb30,
                              "translateBuildingLandingTimeLong", DAT_007811ec, LSDAT_007a23e8, 0x40,
                              FUN_004dfb00, "translateBuildingLandingTimeShort", LSDAT_007a23e8)
                LSType_00715ff0 time;
                time.init();
                if (field_24c[3] < 60) {
                    FORMAT(DAT_007811dc, LSDAT_007a23c4, 2, FUN_004dfa70,
                           "translateBuildingLandingTimeSec")
                    FUN_00408c50(&time, DAT_007811dc.field_0->field_c, field_24c[3]);
                } else if (field_24c[3] % 60 == 0) {
                    FORMAT(DAT_007811e8, LSDAT_007a23e8, 0x80, FUN_004dfad0,
                           "translateBuildingLandingTimeMin")
                    FUN_00408c50(&time, DAT_007811e8.field_0->field_c, field_24c[3] / 60);
                } else {
                    FORMAT(DAT_007811e4, LSDAT_007a23c4, 1, FUN_004dfaa0,
                           "translateBuildingLandingTimeMinSec")
                    FUN_00408c50(&time, DAT_007811e4.field_0->field_c, field_24c[3] / 60,
                                 field_24c[3] % 60);
                }
                LSDAT_007a2528.append(time.field_0->field_c);
                ADD_LINE(LSDAT_007a2528)
                time.release();
            }
            break;
        case 0xd:
            switch (field_24c[3]) {
            case 1:
                FORMAT(DAT_007811d8, LSDAT_007a23c4, 4, FUN_004dfa40,
                       "translateHeadquatersStatusResearches")
                LSDAT_007a2528.ref(&DAT_007811d8);
                break;
            case 2:
                FORMAT(DAT_007811d4, LSDAT_007a23c4, 8, FUN_004dfa10,
                       "translateHeadquatersStatusConstructions")
                LSDAT_007a2528.ref(&DAT_007811d4);
                break;
            case 4:
                FORMAT(DAT_007811d0, LSDAT_007a23c4, 0x10, FUN_004df9e0,
                       "translateHeadquatersStatusCannons")
                LSDAT_007a2528.ref(&DAT_007811d0);
                break;
            case 8:
                FORMAT(DAT_007811cc, LSDAT_007a23c4, 0x20, FUN_004df9b0,
                       "translateHeadquatersStatusDefence")
                LSDAT_007a2528.ref(&DAT_007811cc);
                break;
            default:
                FORMAT(DAT_007811c8, LSDAT_007a23c4, 0x40, FUN_004df980,
                       "translateHeadquatersStatusNothing")
                LSDAT_007a2528.ref(&DAT_007811c8);
            }
            ADD_LINE(LSDAT_007a2528)
            break;
        }
    }
    if (building->field_120 & 0x10)
        empty_text(LSDAT_007a2520);

    RECT room = { 0, 0, 0, 0 };
    RECT all = { 0, 0, 0, 0 };
    RECT place = { 0, 0, 0, 0 };
    tabs()->FUN_00667850(&all);
    int margin = (int)(DAT_00a3d2e0 * -2.0f);
    room.left = field_214 - margin + all.left;
    room.right = field_204.right - (int)(DAT_00a3d2e0 * 2.0f) - field_204.left + room.left;
    room.top = field_218 - margin + all.top;
    room.bottom = field_204.bottom - field_204.top + margin + room.top;
    unsigned length = LSDAT_007a2520.field_0->field_8;
    if (length > 0 && LSDAT_007a2520.own_char(length - 1) == '\n')
        LSDAT_007a2520.own_char(LSDAT_007a2520.field_0->field_8 - 1) = 0;
    SIZE size = FUN_00665980(LSDAT_007a2520.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font(0), -1, 0);
    place.left = room.left;
    place.top = room.top;
    place.right = place.left + size.cx;
    if (place.right > room.right) {
        place.right = room.right;
        place.bottom = room.bottom;
    } else {
        place.bottom = place.top + size.cy;
        if (place.bottom > room.bottom)
            place.bottom = room.bottom;
    }
    Class_0073badc *old = (Class_0073badc *)FUN_0062a140(0x600f);
    if (old)
        old->FUN_0062b190();
    new_label()->FUN_0062baf0(LSDAT_007a2520.field_0->field_c, 0x90000000, &place, this, 0x600f,
                              DAT_00a3d2ec[2]);
}
