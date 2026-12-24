// What the selection's panel says of a building (src/pages.h, SelectionPage;
// 0x4da780, Lost Souls' 0x4db5d0): what it has of its own by its kind, looked
// at each time and shown again once any of it has changed.
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "window.h"
#include "widgets.h"
#include "building.h"
#include "buildingkind.h"
#include "part.h"
#include "pagestrings.h"

extern "C" CountedObject *g_selected_object;  // the one shown, counted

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
static __forceinline int given_by(Building *building)
{
    if ((building->building_kind == BUILDING_SOLAR_POWER_PLANT
         || building->building_kind == BUILDING_POWER_PLANT || building->carrier)
        && building->is_to_be_on && !(building->flags & 8))
        return building->supply_given;
    return 0;
}

static __forceinline int takes_power(Building *building)
{
    int takes = 0 < building->entry_values[0xd4 / 4];
    return takes;
}

// Kept, and whether it has changed
#define KEEP(index, value)                                                         \
    if (value != page->shown_values[index]) {                                      \
        changed = 1;                                                               \
        page->shown_values[index] = value;                                         \
    }
#define KEEP_BOTH(index, value, index_2, value_2)                                  \
    if (value != page->shown_values[index] || value_2 != page->shown_values[index_2]) { \
        page->shown_values[index] = value;                                         \
        page->shown_values[index_2] = value_2;                                     \
        changed = 1;                                                               \
    }
#define KEEP_THREE(index, value, index_2, value_2, index_3, value_3)               \
    if (value != page->shown_values[index] || value_2 != page->shown_values[index_2] \
        || value_3 != page->shown_values[index_3]) {                               \
        page->shown_values[index] = value;                                         \
        page->shown_values[index_2] = value_2;                                     \
        page->shown_values[index_3] = value_3;                                     \
        changed = 1;                                                               \
    }

// A line added: the text looked up as it is, or with numbers in it
#define ADD_LINE(text_)                                                        \
    LSDAT_007a2520.append(text_.buffer->text);                                 \
    LSDAT_007a2520.append(L"\n");
#define ADD_NUMBER(number)                                                     \
    format_wide(&LSDAT_007a2524, LSDAT_007a2528.buffer->text, number);        \
    ADD_LINE(LSDAT_007a2524)
#define ADD_NUMBERS(number, number_2)                                          \
    format_wide(&LSDAT_007a2524, LSDAT_007a2528.buffer->text, number, number_2);           \
    ADD_LINE(LSDAT_007a2524)

// Whether it gives power
static __forceinline int is_power_plant(Building *building)
{
    return building->building_kind == BUILDING_POWER_PLANT
           || building->building_kind == BUILDING_SOLAR_POWER_PLANT
           || building->building_kind == BUILDING_SOLAR_BATTERY
           || building->building_kind == BUILDING_GENERATOR;
}

// What a power plant gives, and what there is and is needed in all
static __forceinline void keep_power(SelectionPage *page, Building *building, int &changed)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT) {
        int power = given_by(building);
        KEEP(3, power)
        int most = building->entry_values[0xe0 / 4];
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
}

// Whether it's on, which is said of what takes power
static __forceinline void keep_on(SelectionPage *page, Building *building, int &changed)
{
    if (building->is_on != page->shown_values[0]) {
        page->shown_values[0] = building->is_on;
        if (building->building_kind != BUILDING_POWER_PLANT
            && building->building_kind != BUILDING_SOLAR_POWER_PLANT
            && building->building_kind != BUILDING_SOLAR_BATTERY
            && building->building_kind != BUILDING_GENERATOR && takes_power(building)
            && building->building_kind != BUILDING_COPULA
            && building->building_kind != BUILDING_WALL
            && building->building_kind != BUILDING_UNDER_COPULA)
            changed = 1;
    }
}

// What is said of a building, by its kind
static __forceinline void keep_values(SelectionPage *page, Building *building, int &changed)
{
    switch (building->building_kind) {
    case BUILDING_FACTORY:
    case BUILDING_WATER_BASE:
    case BUILDING_FACTORY_LC: {
        int limited = building->player_part()->player->LS_0054c0a0();
        int left = building->player_part()->player->FUN_004734c0();
        KEEP_BOTH(1, limited, 3, left)
        break;
    }
    case BUILDING_ENERGY_BATTERY: {
        int charging = building->state == 0x28;
        int energy = (unsigned)(building->field_19c * 100) / (unsigned)building->field_190;
        KEEP_BOTH(1, charging, 3, energy)
        break;
    }
    case BUILDING_MINE:
    case BUILDING_MINE_LC:
    case BUILDING_MINE_TRANSPORT_LC: {
        int left = building->FUN_00423620();
        KEEP(3, left)
        if (building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building->building_kind == BUILDING_MINE_TRANSPORT_LC) {
            int money = building->money + building->money_to_go;
            KEEP(4, money)
        }
        break;
    }
    case BUILDING_RESOURCE_TRANSPORT_BASE: {
        int money = building->money + building->money_to_go;
        KEEP(3, money)
        break;
    }
    case BUILDING_SPACE_STATION: {
        int money = building->money + building->money_to_go;
        KEEP(3, money)
        int needed = building->FUN_004240e0();
        KEEP(4, needed)
        int sent = building->player_part()->player->FUN_004739b0();
        KEEP(5, sent)
        break;
    }
    case BUILDING_REFINERY: {
        int resources = building->field_20c;
        KEEP(3, resources)
        break;
    }
    case BUILDING_BALLISTIC_CONTROL: {
        int count = building->FUN_0042efe0();
        int most = building->entry_values[0xe0 / 4];
        KEEP_BOTH(3, count, 4, most)
        break;
    }
    case BUILDING_PLASMA_CONTROL: {
        int count = building->FUN_0042efe0();
        int most = building->entry_values[0xe0 / 4];
        KEEP_BOTH(3, count, 4, most)
        break;
    }
    case BUILDING_SILO: {
        int carried = building->carrier != 0;
        int ready = building->FUN_0042eed0();
        KEEP_BOTH(1, carried, 2, ready)
        break;
    }
    case BUILDING_PLASMA_CANNON: {
        int carried = building->carrier != 0;
        int ready = building->FUN_0042eed0();
        int charge = building->FUN_0042ef50();
        KEEP_THREE(1, carried, 2, ready, 3, charge)
        break;
    }
    case BUILDING_SDI_DEFENCE: {
        int ready = building->FUN_0042eed0();
        int charge = building->FUN_0042ef50();
        KEEP_BOTH(1, ready, 3, charge)
        break;
    }
    case BUILDING_TELEPORT: {
        Building *other = building->FUN_00430d00();
        unsigned x = 0, y = 0;
        if (other) {
            Position at(0, 0, 0);
            at.assign(&other->position);
            x = at.x >> 8;
            y = at.y >> 8;
        }
        int connected = other != 0;
        KEEP_THREE(1, connected, 3, x, 4, y)
        break;
    }
    case BUILDING_SUPPLY_CENTER: {
        int all, idle;
        building->FUN_00433000(&all, &idle);
        KEEP(3, all)
        KEEP(4, building->waiting_orders.count)
        break;
    }
    case BUILDING_WEATHER_CONTROL: {
        int state = building->FUN_00434a20();
        KEEP(1, state)
        if (page->shown_values[1] == 0x25) {
            int charge = building->FUN_00434a30();
            KEEP(3, charge)
        }
        break;
    }
    case BUILDING_COPULA: {
        int money = building->field_1f0 - building->field_1ec;
        KEEP(3, money)
        break;
    }
    case BUILDING_TRANSPORT_CENTER: {
        int landing = building->FUN_00434680();
        KEEP(1, landing)
        if (landing) {
            int time = building->FUN_004346a0();
            KEEP(3, time)
        }
        break;
    }
    case BUILDING_HEADQUARTERS: {
        int state = building->FUN_00434b00();
        KEEP(3, state)
        break;
    }
    }
}

// Whether the battery is charged or used, and how full it is
static __forceinline void add_battery_lines(SelectionPage *page)
{
    if (page->shown_values[0]) {
        if (page->shown_values[1]) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812e4, 0x80, FUN_004e0550,
                             "translateBuildingAccumulatorChargingLong", DAT_007812e0,
                             LSDAT_007a24c0, 1, FUN_004e0520,
                             "translateBuildingAccumulatorChargingShort", LSDAT_007a24e4)
        } else {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812d8, 2, FUN_004e04f0,
                             "translateBuildingAccumulatorDischargingLong", DAT_007812d4,
                             LSDAT_007a24c0, 4, FUN_004e04c0,
                             "translateBuildingAccumulatorDischargingShort", LSDAT_007a24c0)
        }
        ADD_LINE(LSDAT_007a2528)
    }
    LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812d0, 8, FUN_004e0490,
                     "translateBuildingAccumulatorEnergyLong", DAT_007812cc, LSDAT_007a24c0, 0x10,
                     FUN_004e0460, "translateBuildingAccumulatorEnergyShort", LSDAT_007a24c0)
    ADD_NUMBER(page->shown_values[3])
}

// What's left to mine there, and what's there to be carried
static __forceinline void add_mine_lines(SelectionPage *page, Building *building)
{
    if (page->shown_values[3] > 0) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812c8, 0x20, FUN_004e0430,
                         "translateBuildingMineMoneyLeftLong", DAT_007812c4, LSDAT_007a24c0, 0x40,
                         FUN_004e0400, "translateBuildingMineMoneyLeftShort", LSDAT_007a24c0)
        ADD_NUMBER(page->shown_values[3])
    } else {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812c0, 0x80, FUN_004e03d0,
                         "translateBuildingMineExploitedLong", DAT_007812bc, LSDAT_007a249c, 1,
                         FUN_004e03a0, "translateBuildingMineExploitedShort", LSDAT_007a24c0)
        ADD_LINE(LSDAT_007a2528)
    }
    if (building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building->building_kind == BUILDING_MINE_TRANSPORT_LC) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812b4, 2, FUN_004e0370,
                         "translateBuildingTransportBaseResourcesLong", DAT_007812b0,
                         LSDAT_007a249c, 4, FUN_004e0340,
                         "translateBuildingTransportBaseResourcesShort", LSDAT_007a249c)
        ADD_NUMBER(page->shown_values[4])
    }
}

// The money that's there and that's needed, and what was sent
static __forceinline void add_station_lines(SelectionPage *page)
{
    LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812a4, 0x20, FUN_004e02b0,
                     "translateBuildingTransportBaseResourcesLong", DAT_007812a0, LSDAT_007a249c,
                     0x40, FUN_004e0280, "translateBuildingTransportBaseResourcesShort",
                     LSDAT_007a249c)
    ADD_NUMBER(page->shown_values[3])
    LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078129c, 0x80, FUN_004e0250,
                     "translateBuildingSpaceStationNeededLong", DAT_00781298, LSDAT_007a2478, 1,
                     FUN_004e0220, "translateBuildingSpaceStationNeededShort", LSDAT_007a249c)
    ADD_NUMBER(page->shown_values[4])
    if (page->shown_values[5] > 0) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781290, 2, FUN_004e01f0,
                         "translateBuildingSpaceStationFromMissionsLong", DAT_0078128c,
                         LSDAT_007a2478, 4, FUN_004e01c0,
                         "translateBuildingSpaceStationFromMissionsShort", LSDAT_007a2478)
        ADD_NUMBER(page->shown_values[5])
    }
}

// The resources there, by what it makes of them
static __forceinline void add_refinery_line(SelectionPage *page, Building *building)
{
    if (building->entry_values[0xf4 / 4] & 0x11) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781288, 8, FUN_004e0190,
                         "translateBuildingRafineryContainersLong", DAT_00781284, LSDAT_007a2478,
                         0x10, FUN_004e0160, "translateBuildingRafineryContainersShort",
                         LSDAT_007a2478)
    } else {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781280, 0x20, FUN_004e0130,
                         "translateBuildingRafineryResourcesLong", DAT_0078127c, LSDAT_007a2478,
                         0x40, FUN_004e0100, "translateBuildingRafineryResourcesShort",
                         LSDAT_007a2478)
    }
    ADD_NUMBER(page->shown_values[3])
}

// The rocket: carried or not, ready or not
static __forceinline void add_silo_lines(SelectionPage *page)
{
    if (page->shown_values[1]) {
        if (page->shown_values[2]) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781264, 8, FUN_004e0010,
                             "translateBuildingSilosReadyLong", DAT_00781260, LSDAT_007a2454, 0x10,
                             FUN_004dffe0, "translateBuildingSilosReadyShort", LSDAT_007a2454)
        } else {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078125c, 0x20, FUN_004dffb0,
                             "translateBuildingSilosEmptyLong", DAT_00781258, LSDAT_007a2454, 0x40,
                             FUN_004dff80, "translateBuildingSilosEmptyShort", LSDAT_007a2454)
        }
        ADD_LINE(LSDAT_007a2528)
    }
}

// The cannon: carried or not, ready or charging
static __forceinline void add_cannon_lines(SelectionPage *page)
{
    if (page->shown_values[1]) {
        if (page->shown_values[2]) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781254, 0x80, FUN_004dff50,
                             "translateBuildingPlasmaReadyLong", DAT_00781250, LSDAT_007a2430, 1,
                             FUN_004dff20, "translateBuildingPlasmaReadyShort", LSDAT_007a2454)
            ADD_LINE(LSDAT_007a2528)
        } else {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781248, 2, FUN_004dfef0,
                             "translateBuildingPlasmaChargingLong", DAT_00781244, LSDAT_007a2430,
                             4, FUN_004dfec0, "translateBuildingPlasmaChargingShort",
                             LSDAT_007a2430)
            ADD_NUMBER(page->shown_values[3])
        }
    }
}

// The defence: ready or charging
static __forceinline void add_defence_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781240, 8, FUN_004dfe90,
                         "translateBuildingPlasmaReadyLong", DAT_0078123c, LSDAT_007a2430, 0x10,
                         FUN_004dfe60, "translateBuildingPlasmaReadyShort", LSDAT_007a2430)
        ADD_LINE(LSDAT_007a2528)
    } else {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781238, 0x20, FUN_004dfe30,
                         "translateBuildingPlasmaChargingLong", DAT_00781234, LSDAT_007a2430, 0x40,
                         FUN_004dfe00, "translateBuildingPlasmaChargingShort", LSDAT_007a2430)
        ADD_NUMBER(page->shown_values[3])
    }
}

// The teleport at the other end, and where it is
static __forceinline void add_teleport_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781230, 0x80, FUN_004dfdd0,
                         "translateBuildingTeleportConnectedLong", DAT_0078122c, LSDAT_007a240c, 1,
                         FUN_004dfda0, "translateBuildingTeleportConnectedShort", LSDAT_007a2430)
        ADD_LINE(LSDAT_007a2528)
    } else {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781224, 2, FUN_004dfd70,
                         "translateBuildingTeleportNotConnectedLong", DAT_00781220, LSDAT_007a240c,
                         4, FUN_004dfd40, "translateBuildingTeleportNotConnectedShort",
                         LSDAT_007a240c)
        ADD_NUMBER(page->shown_values[3])
    }
}

// The transporters, and the orders that wait
static __forceinline void add_supply_lines(SelectionPage *page)
{
    LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078121c, 8, FUN_004dfd10,
                     "translateBuildingSupplyCentersSuppliersLong", DAT_00781218, LSDAT_007a240c,
                     0x10, FUN_004dfce0, "translateBuildingSupplyCentersSuppliersShort",
                     LSDAT_007a240c)
    ADD_NUMBER(page->shown_values[3])
    if (page->shown_values[4]) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781214, 0x20, FUN_004dfcb0,
                         "translateBuildingSupplyCentersRequestsLong", DAT_00781210,
                         LSDAT_007a240c, 0x40, FUN_004dfc80,
                         "translateBuildingSupplyCentersRequestsShort", LSDAT_007a240c)
        ADD_NUMBER(page->shown_values[4])
    }
}

// The weather control: charging or ready
static __forceinline void add_weather_line(SelectionPage *page)
{
    if (page->shown_values[1] == 0x25) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078120c, 0x80, FUN_004dfc50,
                         "translateBuildingWetherControlChargingLong", DAT_00781208,
                         LSDAT_007a23e8, 1, FUN_004dfc20,
                         "translateBuildingWetherControlChargingShort", LSDAT_007a240c)
        ADD_NUMBER(page->shown_values[3])
    } else if (page->shown_values[1] == 0x26) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781200, 2, FUN_004dfbf0,
                         "translateBuildingWetherControlReadyLong", DAT_007811fc, LSDAT_007a23e8,
                         4, FUN_004dfbc0, "translateBuildingWetherControlReadyShort",
                         LSDAT_007a23e8)
        ADD_LINE(LSDAT_007a2528)
    }
}

// How long until the transporter lands
static __forceinline void add_landing_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007811f0, 0x20, FUN_004dfb30,
                         "translateBuildingLandingTimeLong", DAT_007811ec, LSDAT_007a23e8, 0x40,
                         FUN_004dfb00, "translateBuildingLandingTimeShort", LSDAT_007a23e8)
        WideText time;
        time.init();
        if (page->shown_values[3] < 60) {
            FORMAT(DAT_007811dc, LSDAT_007a23c4, 2, FUN_004dfa70,
                   "translateBuildingLandingTimeSec")
            format_wide(&time, DAT_007811dc.buffer->text, page->shown_values[3]);
        } else if (page->shown_values[3] % 60 == 0) {
            FORMAT(DAT_007811e8, LSDAT_007a23e8, 0x80, FUN_004dfad0,
                   "translateBuildingLandingTimeMin")
            format_wide(&time, DAT_007811e8.buffer->text, page->shown_values[3] / 60);
        } else {
            FORMAT(DAT_007811e4, LSDAT_007a23c4, 1, FUN_004dfaa0,
                   "translateBuildingLandingTimeMinSec")
            format_wide(&time, DAT_007811e4.buffer->text, page->shown_values[3] / 60,
                         page->shown_values[3] % 60);
        }
        LSDAT_007a2528.append(time.buffer->text);
        ADD_LINE(LSDAT_007a2528)
        time.release();
    }
}

// What the headquarters do
static __forceinline void add_headquarters_line(SelectionPage *page)
{
    switch (page->shown_values[3]) {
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
}

// The lines of a power plant
static __forceinline void add_power_lines(SelectionPage *page, Building *building)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT) {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078133c, 8, FUN_004e0910,
                         "translateBuildingPowerPlantPowerLong", DAT_00781338, DAT_00781348, 0x10,
                         FUN_004e08e0, "translateBuildingPowerPlantPowerShort", DAT_00781348)
        ADD_NUMBER(page->shown_values[3])
        if (page->shown_values[5] > 0) {
            if (building->building_kind == BUILDING_POWER_PLANT) {
                LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781334, 0x20, FUN_004e08b0,
                                 "translateBuildingPowerPlantGeneratorLong", DAT_00781330,
                                 DAT_00781348, 0x40, FUN_004e0880,
                                 "translateBuildingPowerPlantGeneratorShort", DAT_00781348)
            } else {
                LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078132c, 0x80, FUN_004e0850,
                                 "translateBuildingSolarBatteryLong", DAT_00781328, LSDAT_007a2508,
                                 1, FUN_004e0820, "translateBuildingSolarBatteryShort",
                                 DAT_00781348)
            }
            ADD_NUMBERS(page->shown_values[4], page->shown_values[5])
        }
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781320, 2, FUN_004e07f0,
                         "translateBuildingPowerPlantPowerSumLong", DAT_0078131c, LSDAT_007a2508,
                         4, FUN_004e07c0, "translateBuildingPowerPlantPowerSumShort",
                         LSDAT_007a2508)
        ADD_LINE(LSDAT_007a2528)
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781318, 8, FUN_004e0790,
                         "translateBuildingPowerPlantAvailableLong", DAT_00781314, LSDAT_007a2508,
                         0x10, FUN_004e0760, "translateBuildingPowerPlantAvailableShort",
                         LSDAT_007a2508)
        ADD_NUMBER(page->shown_values[6])
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781310, 0x20, FUN_004e0730,
                         "translateBuildingPowerPlantNeededLong", DAT_0078130c, LSDAT_007a2508,
                         0x40, FUN_004e0700, "translateBuildingPowerPlantNeededShort",
                         LSDAT_007a2508)
        ADD_NUMBER(page->shown_values[7])
    } else {
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781308, 0x80, FUN_004e06d0,
                         "translateBuildingGeneratorPowerLong", DAT_00781304, LSDAT_007a24e4, 1,
                         FUN_004e06a0, "translateBuildingGeneratorPowerShort", LSDAT_007a2508)
        ADD_NUMBER(page->shown_values[3])
    }
}

// Whether it's on
static __forceinline void add_on_line(SelectionPage *page, Building *building)
{
    if (takes_power(building) && building->building_kind != BUILDING_WALL
        && building->building_kind != BUILDING_UNDER_COPULA) {
        if (page->shown_values[0]) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812fc, 2, FUN_004e0670,
                             "translateBuildingPowerOnLong", DAT_007812f8, LSDAT_007a24e4, 4,
                             FUN_004e0640, "translateBuildingPowerOnShort", LSDAT_007a24e4)
        } else {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812f4, 8, FUN_004e0610,
                             "translateBuildingPowerOffLong", DAT_007812f0, LSDAT_007a24e4, 0x10,
                             FUN_004e05e0, "translateBuildingPowerOffShort", LSDAT_007a24e4)
        }
        ADD_LINE(LSDAT_007a2528)
    }
}

// The lines of a building, by its kind
static __forceinline void add_lines(SelectionPage *page, Building *building)
{
    switch (building->building_kind) {
    case BUILDING_FACTORY:
    case BUILDING_WATER_BASE:
    case BUILDING_FACTORY_LC:
        if (page->shown_values[1]) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812ec, 0x20, FUN_004e05b0,
                             "translateBuildingUnitsLimitLeftLong", DAT_007812e8, LSDAT_007a24e4,
                             0x40, FUN_004e0580, "translateBuildingUnitsLimitLeftShort",
                             LSDAT_007a24e4)
            ADD_NUMBER(page->shown_values[3])
        }
        break;
    case BUILDING_ENERGY_BATTERY:
        add_battery_lines(page);
        break;
    case BUILDING_MINE:
    case BUILDING_MINE_LC:
    case BUILDING_MINE_TRANSPORT_LC:
        add_mine_lines(page, building);
        break;
    case BUILDING_RESOURCE_TRANSPORT_BASE:
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007812ac, 8, FUN_004e0310,
                         "translateBuildingTransportBaseResourcesLong", DAT_007812a8,
                         LSDAT_007a249c, 0x10, FUN_004e02e0,
                         "translateBuildingTransportBaseResourcesShort", LSDAT_007a249c)
        ADD_NUMBER(page->shown_values[3])
        break;
    case BUILDING_SPACE_STATION:
        add_station_lines(page);
        break;
    case BUILDING_REFINERY:
        add_refinery_line(page, building);
        break;
    case BUILDING_BALLISTIC_CONTROL:
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_00781278, 0x80, FUN_004e00d0,
                         "translateBuildingBalisticControlLong", DAT_00781274, LSDAT_007a2454, 1,
                         FUN_004e00a0, "translateBuildingBalisticControlShort", LSDAT_007a2478)
        ADD_NUMBERS(page->shown_values[3], page->shown_values[4])
        break;
    case BUILDING_PLASMA_CONTROL:
        LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_0078126c, 2, FUN_004e0070,
                         "translateBuildingPlasmaControlLong", DAT_00781268, LSDAT_007a2454, 4,
                         FUN_004e0040, "translateBuildingPlasmaControlShort", LSDAT_007a2454)
        ADD_NUMBERS(page->shown_values[3], page->shown_values[4])
        break;
    case BUILDING_SILO:
        add_silo_lines(page);
        break;
    case BUILDING_PLASMA_CANNON:
        add_cannon_lines(page);
        break;
    case BUILDING_SDI_DEFENCE:
        add_defence_line(page);
        break;
    case BUILDING_TELEPORT:
        add_teleport_line(page);
        break;
    case BUILDING_SUPPLY_CENTER:
        add_supply_lines(page);
        break;
    case BUILDING_WEATHER_CONTROL:
        add_weather_line(page);
        break;
    case BUILDING_COPULA:
        if (!(building->building_kind == BUILDING_COPULA && building->field_25c == -1)) {
            LONG_OR_SHORT_OF(page->field_19c, LSDAT_007a2528, DAT_007811f8, 8, FUN_004dfb90,
                             "translateBuildingCopulaMoneyLong", DAT_007811f4, LSDAT_007a23e8,
                             0x10, FUN_004dfb60, "translateBuildingCopulaMoneyShort",
                             LSDAT_007a23e8)
            ADD_NUMBER(page->shown_values[3])
        }
        break;
    case BUILDING_TRANSPORT_CENTER:
        add_landing_line(page);
        break;
    case BUILDING_HEADQUARTERS:
        add_headquarters_line(page);
        break;
    }
}

// The lines shown in the page's place for them, as wide and high as they are
static __forceinline void show_lines(SelectionPage *page)
{
    RECT room = { 0, 0, 0, 0 };
    RECT all = { 0, 0, 0, 0 };
    RECT place = { 0, 0, 0, 0 };
    page->tabs()->place_inside_frame(&all);
    int margin = (int)(g_screen_scale * -2.0f);
    room.left = page->field_214 - margin + all.left;
    room.right = page->field_204.right - (int)(g_screen_scale * 2.0f) - page->field_204.left
                 + room.left;
    room.top = page->field_218 - margin + all.top;
    room.bottom = page->field_204.bottom - page->field_204.top + margin + room.top;
    unsigned length = LSDAT_007a2520.buffer->length;
    if (length > 0 && LSDAT_007a2520.own_char(length - 1) == '\n')
        LSDAT_007a2520.own_char(LSDAT_007a2520.buffer->length - 1) = 0;
    SIZE size = measure_text(LSDAT_007a2520.buffer->text, 0, g_looks[2]->found_font(0), -1, 0);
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
    Control *old = (Control *)page->control(0x600f);
    if (old)
        old->close();
    new_label()->make_text(LSDAT_007a2520.buffer->text, 0x90000000, &place, page, 0x600f,
                           g_looks[2]);
}

void SelectionPage::FUN_004da780()
{
    int changed = 0;
    Building *building = (Building *)g_selected_object;
    if (!building || building->building_kind == BUILDING_WALL)
        return;
    if (is_power_plant(building)) {
        keep_power(this, building, changed);
    } else {
        keep_on(this, building, changed);
        keep_values(this, building, changed);
    }
    if (!(building->building_flags & 0x10) && !changed)
        return;

    START_STATIC(LSDAT_007a2528, DAT_00781348, 1, FUN_004e0970)
    START_STATIC(LSDAT_007a2524, DAT_00781348, 2, FUN_004e0940)
    START_STATIC(LSDAT_007a2520, DAT_00781348, 4, LS_004e02c0)
    LSDAT_007a2520.assign(g_empty_wide_text);
    if (is_power_plant(building)) {
        add_power_lines(this, building);
    } else {
        add_on_line(this, building);
        add_lines(this, building);
    }
    if (building->building_flags & 0x10)
        empty_text(LSDAT_007a2520);
    show_lines(this);
}
