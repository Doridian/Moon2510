// What the selection's panel says of a building (src/pages.h, SelectionPage;
// SelectionPage::refresh_building_text): what it has of its own by its kind,
// looked at each time and shown again once any of it has changed.
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "window.h"
#include "widgets.h"
#include "building.h"
#include "buildingstate.h"
#include "buildingkind.h"
#include "part.h"
#include "pagestrings.h"

extern "C" CountedObject *g_selected_object;  // the one shown, counted

// The ends of its static texts, which the compiler makes
STATIC_TEXT(g_building_text_line, destruct_building_text_line)
STATIC_TEXT(g_building_text_numbers, destruct_building_text_numbers)
STATIC_TEXT(g_building_state_text, destruct_building_state_text)
STATIC_TEXT(g_building_power_on_long_text, destruct_building_power_on_long_text)
STATIC_TEXT(g_building_power_on_short_text, destruct_building_power_on_short_text)
STATIC_TEXT(g_building_power_off_long_text, destruct_building_power_off_long_text)
STATIC_TEXT(g_building_power_off_short_text, destruct_building_power_off_short_text)
STATIC_TEXT(g_building_units_limit_left_long_text, destruct_building_units_limit_left_long_text)
STATIC_TEXT(g_building_units_limit_left_short_text, destruct_building_units_limit_left_short_text)
STATIC_TEXT(g_building_accumulator_charging_long_text, destruct_building_accumulator_charging_long_text)
STATIC_TEXT(g_building_accumulator_charging_short_text, destruct_building_accumulator_charging_short_text)
STATIC_TEXT(g_building_accumulator_discharging_long_text, destruct_building_accumulator_discharging_long_text)
STATIC_TEXT(g_building_accumulator_discharging_short_text,
            destruct_building_accumulator_discharging_short_text)
STATIC_TEXT(g_building_accumulator_energy_long_text, destruct_building_accumulator_energy_long_text)
STATIC_TEXT(g_building_accumulator_energy_short_text, destruct_building_accumulator_energy_short_text)
STATIC_TEXT(g_building_mine_money_left_long_text, destruct_building_mine_money_left_long_text)
STATIC_TEXT(g_building_mine_money_left_short_text, destruct_building_mine_money_left_short_text)
STATIC_TEXT(g_building_mine_exploited_long_text, destruct_building_mine_exploited_long_text)
STATIC_TEXT(g_building_mine_exploited_short_text, destruct_building_mine_exploited_short_text)
STATIC_TEXT(g_building_transport_base_resources_long_in_buildingtext_1_text,
            destruct_building_transport_base_resources_long_in_buildingtext_1_text)
STATIC_TEXT(g_building_transport_base_resources_short_in_buildingtext_1_text,
            destruct_building_transport_base_resources_short_in_buildingtext_1_text)
STATIC_TEXT(g_building_transport_base_resources_long_in_buildingtext_2_text,
            destruct_building_transport_base_resources_long_in_buildingtext_2_text)
STATIC_TEXT(g_building_transport_base_resources_short_in_buildingtext_2_text,
            destruct_building_transport_base_resources_short_in_buildingtext_2_text)
STATIC_TEXT(g_building_transport_base_resources_long_in_buildingtext_3_text,
            destruct_building_transport_base_resources_long_in_buildingtext_3_text)
STATIC_TEXT(g_building_transport_base_resources_short_in_buildingtext_3_text,
            destruct_building_transport_base_resources_short_in_buildingtext_3_text)
STATIC_TEXT(g_building_space_station_needed_long_text, destruct_building_space_station_needed_long_text)
STATIC_TEXT(g_building_space_station_needed_short_text, destruct_building_space_station_needed_short_text)
STATIC_TEXT(g_building_space_station_from_missions_long_text,
            destruct_building_space_station_from_missions_long_text)
STATIC_TEXT(g_building_space_station_from_missions_short_text,
            destruct_building_space_station_from_missions_short_text)
STATIC_TEXT(g_building_rafinery_containers_long_text, destruct_building_rafinery_containers_long_text)
STATIC_TEXT(g_building_rafinery_containers_short_text, destruct_building_rafinery_containers_short_text)
STATIC_TEXT(g_building_rafinery_resources_long_text, destruct_building_rafinery_resources_long_text)
STATIC_TEXT(g_building_rafinery_resources_short_text, destruct_building_rafinery_resources_short_text)
STATIC_TEXT(g_building_balistic_control_long_text, destruct_building_balistic_control_long_text)
STATIC_TEXT(g_building_balistic_control_short_text, destruct_building_balistic_control_short_text)
STATIC_TEXT(g_building_plasma_control_long_text, destruct_building_plasma_control_long_text)
STATIC_TEXT(g_building_plasma_control_short_text, destruct_building_plasma_control_short_text)
STATIC_TEXT(g_building_silos_ready_long_text, destruct_building_silos_ready_long_text)
STATIC_TEXT(g_building_silos_ready_short_text, destruct_building_silos_ready_short_text)
STATIC_TEXT(g_building_silos_empty_long_text, destruct_building_silos_empty_long_text)
STATIC_TEXT(g_building_silos_empty_short_text, destruct_building_silos_empty_short_text)
STATIC_TEXT(g_building_plasma_ready_long_in_buildingtext_1_text,
            destruct_building_plasma_ready_long_in_buildingtext_1_text)
STATIC_TEXT(g_building_plasma_ready_short_in_buildingtext_1_text,
            destruct_building_plasma_ready_short_in_buildingtext_1_text)
STATIC_TEXT(g_building_plasma_charging_long_in_buildingtext_1_text,
            destruct_building_plasma_charging_long_in_buildingtext_1_text)
STATIC_TEXT(g_building_plasma_charging_short_in_buildingtext_1_text,
            destruct_building_plasma_charging_short_in_buildingtext_1_text)
STATIC_TEXT(g_building_plasma_ready_long_in_buildingtext_2_text,
            destruct_building_plasma_ready_long_in_buildingtext_2_text)
STATIC_TEXT(g_building_plasma_ready_short_in_buildingtext_2_text,
            destruct_building_plasma_ready_short_in_buildingtext_2_text)
STATIC_TEXT(g_building_plasma_charging_long_in_buildingtext_2_text,
            destruct_building_plasma_charging_long_in_buildingtext_2_text)
STATIC_TEXT(g_building_plasma_charging_short_in_buildingtext_2_text,
            destruct_building_plasma_charging_short_in_buildingtext_2_text)
STATIC_TEXT(g_building_teleport_connected_long_text, destruct_building_teleport_connected_long_text)
STATIC_TEXT(g_building_teleport_connected_short_text, destruct_building_teleport_connected_short_text)
STATIC_TEXT(g_building_teleport_not_connected_long_text, destruct_building_teleport_not_connected_long_text)
STATIC_TEXT(g_building_teleport_not_connected_short_text, destruct_building_teleport_not_connected_short_text)
STATIC_TEXT(g_building_supply_centers_suppliers_long_text,
            destruct_building_supply_centers_suppliers_long_text)
STATIC_TEXT(g_building_supply_centers_suppliers_short_text,
            destruct_building_supply_centers_suppliers_short_text)
STATIC_TEXT(g_building_supply_centers_requests_long_text, destruct_building_supply_centers_requests_long_text)
STATIC_TEXT(g_building_supply_centers_requests_short_text,
            destruct_building_supply_centers_requests_short_text)
STATIC_TEXT(g_building_wether_control_ready_long_text, destruct_building_wether_control_ready_long_text)
STATIC_TEXT(g_building_wether_control_ready_short_text, destruct_building_wether_control_ready_short_text)
STATIC_TEXT(g_building_wether_control_charging_long_text, destruct_building_wether_control_charging_long_text)
STATIC_TEXT(g_building_wether_control_charging_short_text,
            destruct_building_wether_control_charging_short_text)
STATIC_TEXT(g_building_copula_money_long_text, destruct_building_copula_money_long_text)
STATIC_TEXT(g_building_copula_money_short_in_buildingtext_text,
            destruct_building_copula_money_short_in_buildingtext_text)
STATIC_TEXT(g_building_landing_time_long_text, destruct_building_landing_time_long_text)
STATIC_TEXT(g_building_landing_time_short_text, destruct_building_landing_time_short_text)
STATIC_TEXT(g_building_landing_time_min_text, destruct_building_landing_time_min_text)
STATIC_TEXT(g_building_landing_time_min_sec_text, destruct_building_landing_time_min_sec_text)
STATIC_TEXT(g_building_landing_time_sec_text, destruct_building_landing_time_sec_text)
STATIC_TEXT(g_headquaters_status_researches_text, destruct_headquaters_status_researches_text)
STATIC_TEXT(g_headquaters_status_constructions_text, destruct_headquaters_status_constructions_text)
STATIC_TEXT(g_headquaters_status_cannons_text, destruct_headquaters_status_cannons_text)
STATIC_TEXT(g_headquaters_status_defence_text, destruct_headquaters_status_defence_text)
STATIC_TEXT(g_headquaters_status_nothing_text, destruct_headquaters_status_nothing_text)
STATIC_TEXT(g_building_generator_power_long_text, destruct_building_generator_power_long_text)
STATIC_TEXT(g_building_generator_power_short_text, destruct_building_generator_power_short_text)
STATIC_TEXT(g_building_power_plant_power_long_text, destruct_building_power_plant_power_long_text)
STATIC_TEXT(g_building_power_plant_power_short_text, destruct_building_power_plant_power_short_text)
STATIC_TEXT(g_building_power_plant_generator_long_text, destruct_building_power_plant_generator_long_text)
STATIC_TEXT(g_building_power_plant_generator_short_text, destruct_building_power_plant_generator_short_text)
STATIC_TEXT(g_building_solar_battery_long_text, destruct_building_solar_battery_long_text)
STATIC_TEXT(g_building_solar_battery_short_text, destruct_building_solar_battery_short_text)
STATIC_TEXT(g_building_power_plant_power_sum_long_text, destruct_building_power_plant_power_sum_long_text)
STATIC_TEXT(g_building_power_plant_power_sum_short_text, destruct_building_power_plant_power_sum_short_text)
STATIC_TEXT(g_building_power_plant_available_long_text, destruct_building_power_plant_available_long_text)
STATIC_TEXT(g_building_power_plant_available_short_text, destruct_building_power_plant_available_short_text)
STATIC_TEXT(g_building_power_plant_needed_long_text, destruct_building_power_plant_needed_long_text)
STATIC_TEXT(g_building_power_plant_needed_short_text, destruct_building_power_plant_needed_short_text)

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
    g_building_state_text.append(text_.buffer->text);                          \
    g_building_state_text.append(L"\n");
#define ADD_NUMBER(number)                                                     \
    format_wide(&g_building_text_numbers, g_building_text_line.buffer->text, number); \
    ADD_LINE(g_building_text_numbers)
#define ADD_NUMBERS(number, number_2)                                          \
    format_wide(&g_building_text_numbers, g_building_text_line.buffer->text, number, number_2); \
    ADD_LINE(g_building_text_numbers)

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
            int count = building->carried_count();
            KEEP_BOTH(4, count, 5, most)
        }
        int available = building->power_available();
        int needed = building->network_power_wanted();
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
        int limited = building->player_part()->player->has_units_limit();
        int left = building->player_part()->player->units_limit_left();
        KEEP_BOTH(1, limited, 3, left)
        break;
    }
    case BUILDING_ENERGY_BATTERY: {
        int charging = building->state == STATE_BATTERY_CHARGES;
        int energy = (unsigned)(building->energy * 100) / (unsigned)building->energy_room;
        KEEP_BOTH(1, charging, 3, energy)
        break;
    }
    case BUILDING_MINE:
    case BUILDING_MINE_LC:
    case BUILDING_MINE_TRANSPORT_LC: {
        int left = building->resources_left_in_money();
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
        int needed = building->money_still_needed();
        KEEP(4, needed)
        int sent = building->player_part()->player->sum_money_on_its_way();
        KEEP(5, sent)
        break;
    }
    case BUILDING_REFINERY: {
        int resources = building->resources_brought;
        KEEP(3, resources)
        break;
    }
    case BUILDING_BALLISTIC_CONTROL: {
        int count = building->carried_count();
        int most = building->entry_values[0xe0 / 4];
        KEEP_BOTH(3, count, 4, most)
        break;
    }
    case BUILDING_PLASMA_CONTROL: {
        int count = building->carried_count();
        int most = building->entry_values[0xe0 / 4];
        KEEP_BOTH(3, count, 4, most)
        break;
    }
    case BUILDING_SILO: {
        int carried = building->carrier != 0;
        int ready = building->is_ready_to_shoot();
        KEEP_BOTH(1, carried, 2, ready)
        break;
    }
    case BUILDING_PLASMA_CANNON: {
        int carried = building->carrier != 0;
        int ready = building->is_ready_to_shoot();
        int charge = building->seconds_to_ready();
        KEEP_THREE(1, carried, 2, ready, 3, charge)
        break;
    }
    case BUILDING_SDI_DEFENCE: {
        int ready = building->is_ready_to_shoot();
        int charge = building->seconds_to_ready();
        KEEP_BOTH(1, ready, 3, charge)
        break;
    }
    case BUILDING_TELEPORT: {
        Building *other = building->get_linked_building();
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
        building->count_supply_units(&all, &idle);
        KEEP(3, all)
        KEEP(4, building->waiting_orders.count)
        break;
    }
    case BUILDING_WEATHER_CONTROL: {
        int state = building->get_state();
        KEEP(1, state)
        if (page->shown_values[1] == 0x25) {
            int charge = building->weather_charge_percent();
            KEEP(3, charge)
        }
        break;
    }
    case BUILDING_COPULA: {
        int money = building->money_in_all - building->money_so_far;
        KEEP(3, money)
        break;
    }
    case BUILDING_TRANSPORT_CENTER: {
        int landing = building->is_transport_here_or_coming();
        KEEP(1, landing)
        if (landing) {
            int time = building->seconds_to_transport();
            KEEP(3, time)
        }
        break;
    }
    case BUILDING_HEADQUARTERS: {
        int state = building->get_headquarters_ai();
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
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_accumulator_charging_long_text,
                             0x80, destruct_building_accumulator_charging_long_text,
                             "translateBuildingAccumulatorChargingLong",
                             g_building_accumulator_charging_short_text,
                             g_refresh_building_text_statics_9, 1,
                             destruct_building_accumulator_charging_short_text,
                             "translateBuildingAccumulatorChargingShort", g_refresh_building_text_statics_10)
        } else {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                             g_building_accumulator_discharging_long_text, 2,
                             destruct_building_accumulator_discharging_long_text,
                             "translateBuildingAccumulatorDischargingLong",
                             g_building_accumulator_discharging_short_text,
                             g_refresh_building_text_statics_9, 4,
                             destruct_building_accumulator_discharging_short_text,
                             "translateBuildingAccumulatorDischargingShort",
                             g_refresh_building_text_statics_9)
        }
        ADD_LINE(g_building_text_line)
    }
    LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_accumulator_energy_long_text, 8,
                     destruct_building_accumulator_energy_long_text,
                     "translateBuildingAccumulatorEnergyLong", g_building_accumulator_energy_short_text,
                     g_refresh_building_text_statics_9, 0x10,
                     destruct_building_accumulator_energy_short_text,
                     "translateBuildingAccumulatorEnergyShort", g_refresh_building_text_statics_9)
    ADD_NUMBER(page->shown_values[3])
}

// What's left to mine there, and what's there to be carried
static __forceinline void add_mine_lines(SelectionPage *page, Building *building)
{
    if (page->shown_values[3] > 0) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_mine_money_left_long_text, 0x20,
                         destruct_building_mine_money_left_long_text,
                         "translateBuildingMineMoneyLeftLong", g_building_mine_money_left_short_text,
                         g_refresh_building_text_statics_9, 0x40,
                         destruct_building_mine_money_left_short_text, "translateBuildingMineMoneyLeftShort",
                         g_refresh_building_text_statics_9)
        ADD_NUMBER(page->shown_values[3])
    } else {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_mine_exploited_long_text, 0x80,
                         destruct_building_mine_exploited_long_text,
                         "translateBuildingMineExploitedLong", g_building_mine_exploited_short_text,
                         g_refresh_building_text_statics_8, 1,
                         destruct_building_mine_exploited_short_text, "translateBuildingMineExploitedShort",
                         g_refresh_building_text_statics_9)
        ADD_LINE(g_building_text_line)
    }
    if (building->building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building->building_kind == BUILDING_MINE_TRANSPORT_LC) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                         g_building_transport_base_resources_long_in_buildingtext_1_text, 2,
                         destruct_building_transport_base_resources_long_in_buildingtext_1_text,
                         "translateBuildingTransportBaseResourcesLong",
                         g_building_transport_base_resources_short_in_buildingtext_1_text,
                         g_refresh_building_text_statics_8, 4,
                         destruct_building_transport_base_resources_short_in_buildingtext_1_text,
                         "translateBuildingTransportBaseResourcesShort", g_refresh_building_text_statics_8)
        ADD_NUMBER(page->shown_values[4])
    }
}

// The money that's there and that's needed, and what was sent
static __forceinline void add_station_lines(SelectionPage *page)
{
    LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                     g_building_transport_base_resources_long_in_buildingtext_3_text, 0x20,
                     destruct_building_transport_base_resources_long_in_buildingtext_3_text,
                     "translateBuildingTransportBaseResourcesLong",
                     g_building_transport_base_resources_short_in_buildingtext_3_text,
                     g_refresh_building_text_statics_8,
                     0x40, destruct_building_transport_base_resources_short_in_buildingtext_3_text,
                     "translateBuildingTransportBaseResourcesShort",
                     g_refresh_building_text_statics_8)
    ADD_NUMBER(page->shown_values[3])
    LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_space_station_needed_long_text, 0x80,
                     destruct_building_space_station_needed_long_text,
                     "translateBuildingSpaceStationNeededLong", g_building_space_station_needed_short_text,
                     g_refresh_building_text_statics_7, 1,
                     destruct_building_space_station_needed_short_text,
                     "translateBuildingSpaceStationNeededShort", g_refresh_building_text_statics_8)
    ADD_NUMBER(page->shown_values[4])
    if (page->shown_values[5] > 0) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                         g_building_space_station_from_missions_long_text, 2,
                         destruct_building_space_station_from_missions_long_text,
                         "translateBuildingSpaceStationFromMissionsLong",
                         g_building_space_station_from_missions_short_text,
                         g_refresh_building_text_statics_7, 4,
                         destruct_building_space_station_from_missions_short_text,
                         "translateBuildingSpaceStationFromMissionsShort", g_refresh_building_text_statics_7)
        ADD_NUMBER(page->shown_values[5])
    }
}

// The resources there, by what it makes of them
static __forceinline void add_refinery_line(SelectionPage *page, Building *building)
{
    if (building->entry_values[0xf4 / 4] & 0x11) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_rafinery_containers_long_text, 8,
                         destruct_building_rafinery_containers_long_text,
                         "translateBuildingRafineryContainersLong", g_building_rafinery_containers_short_text,
                         g_refresh_building_text_statics_7,
                         0x10, destruct_building_rafinery_containers_short_text,
                         "translateBuildingRafineryContainersShort",
                         g_refresh_building_text_statics_7)
    } else {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_rafinery_resources_long_text, 0x20,
                         destruct_building_rafinery_resources_long_text,
                         "translateBuildingRafineryResourcesLong", g_building_rafinery_resources_short_text,
                         g_refresh_building_text_statics_7,
                         0x40, destruct_building_rafinery_resources_short_text,
                         "translateBuildingRafineryResourcesShort",
                         g_refresh_building_text_statics_7)
    }
    ADD_NUMBER(page->shown_values[3])
}

// The rocket: carried or not, ready or not
static __forceinline void add_silo_lines(SelectionPage *page)
{
    if (page->shown_values[1]) {
        if (page->shown_values[2]) {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_silos_ready_long_text, 8,
                             destruct_building_silos_ready_long_text,
                             "translateBuildingSilosReadyLong", g_building_silos_ready_short_text,
                             g_refresh_building_text_statics_6, 0x10,
                             destruct_building_silos_ready_short_text, "translateBuildingSilosReadyShort",
                             g_refresh_building_text_statics_6)
        } else {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_silos_empty_long_text, 0x20,
                             destruct_building_silos_empty_long_text,
                             "translateBuildingSilosEmptyLong", g_building_silos_empty_short_text,
                             g_refresh_building_text_statics_6, 0x40,
                             destruct_building_silos_empty_short_text, "translateBuildingSilosEmptyShort",
                             g_refresh_building_text_statics_6)
        }
        ADD_LINE(g_building_text_line)
    }
}

// The cannon: carried or not, ready or charging
static __forceinline void add_cannon_lines(SelectionPage *page)
{
    if (page->shown_values[1]) {
        if (page->shown_values[2]) {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                             g_building_plasma_ready_long_in_buildingtext_1_text, 0x80,
                             destruct_building_plasma_ready_long_in_buildingtext_1_text,
                             "translateBuildingPlasmaReadyLong",
                             g_building_plasma_ready_short_in_buildingtext_1_text,
                             g_refresh_building_text_statics_5, 1,
                             destruct_building_plasma_ready_short_in_buildingtext_1_text,
                             "translateBuildingPlasmaReadyShort", g_refresh_building_text_statics_6)
            ADD_LINE(g_building_text_line)
        } else {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                             g_building_plasma_charging_long_in_buildingtext_1_text, 2,
                             destruct_building_plasma_charging_long_in_buildingtext_1_text,
                             "translateBuildingPlasmaChargingLong",
                             g_building_plasma_charging_short_in_buildingtext_1_text,
                             g_refresh_building_text_statics_5,
                             4, destruct_building_plasma_charging_short_in_buildingtext_1_text,
                             "translateBuildingPlasmaChargingShort",
                             g_refresh_building_text_statics_5)
            ADD_NUMBER(page->shown_values[3])
        }
    }
}

// The defence: ready or charging
static __forceinline void add_defence_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                         g_building_plasma_ready_long_in_buildingtext_2_text, 8,
                         destruct_building_plasma_ready_long_in_buildingtext_2_text,
                         "translateBuildingPlasmaReadyLong",
                         g_building_plasma_ready_short_in_buildingtext_2_text,
                         g_refresh_building_text_statics_5, 0x10,
                         destruct_building_plasma_ready_short_in_buildingtext_2_text,
                         "translateBuildingPlasmaReadyShort", g_refresh_building_text_statics_5)
        ADD_LINE(g_building_text_line)
    } else {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                         g_building_plasma_charging_long_in_buildingtext_2_text, 0x20,
                         destruct_building_plasma_charging_long_in_buildingtext_2_text,
                         "translateBuildingPlasmaChargingLong",
                         g_building_plasma_charging_short_in_buildingtext_2_text,
                         g_refresh_building_text_statics_5, 0x40,
                         destruct_building_plasma_charging_short_in_buildingtext_2_text,
                         "translateBuildingPlasmaChargingShort", g_refresh_building_text_statics_5)
        ADD_NUMBER(page->shown_values[3])
    }
}

// The teleport at the other end, and where it is
static __forceinline void add_teleport_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_teleport_connected_long_text, 0x80,
                         destruct_building_teleport_connected_long_text,
                         "translateBuildingTeleportConnectedLong", g_building_teleport_connected_short_text,
                         g_refresh_building_text_statics_4, 1,
                         destruct_building_teleport_connected_short_text,
                         "translateBuildingTeleportConnectedShort", g_refresh_building_text_statics_5)
        ADD_LINE(g_building_text_line)
    } else {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_teleport_not_connected_long_text, 2,
                         destruct_building_teleport_not_connected_long_text,
                         "translateBuildingTeleportNotConnectedLong",
                         g_building_teleport_not_connected_short_text, g_refresh_building_text_statics_4,
                         4, destruct_building_teleport_not_connected_short_text,
                         "translateBuildingTeleportNotConnectedShort",
                         g_refresh_building_text_statics_4)
        ADD_NUMBER(page->shown_values[3])
    }
}

// The transporters, and the orders that wait
static __forceinline void add_supply_lines(SelectionPage *page)
{
    LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_supply_centers_suppliers_long_text, 8,
                     destruct_building_supply_centers_suppliers_long_text,
                     "translateBuildingSupplyCentersSuppliersLong",
                     g_building_supply_centers_suppliers_short_text, g_refresh_building_text_statics_4,
                     0x10, destruct_building_supply_centers_suppliers_short_text,
                     "translateBuildingSupplyCentersSuppliersShort",
                     g_refresh_building_text_statics_4)
    ADD_NUMBER(page->shown_values[3])
    if (page->shown_values[4]) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_supply_centers_requests_long_text,
                         0x20, destruct_building_supply_centers_requests_long_text,
                         "translateBuildingSupplyCentersRequestsLong",
                         g_building_supply_centers_requests_short_text,
                         g_refresh_building_text_statics_4, 0x40,
                         destruct_building_supply_centers_requests_short_text,
                         "translateBuildingSupplyCentersRequestsShort", g_refresh_building_text_statics_4)
        ADD_NUMBER(page->shown_values[4])
    }
}

// The weather control: charging or ready
static __forceinline void add_weather_line(SelectionPage *page)
{
    if (page->shown_values[1] == 0x25) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_wether_control_charging_long_text,
                         0x80, destruct_building_wether_control_charging_long_text,
                         "translateBuildingWetherControlChargingLong",
                         g_building_wether_control_charging_short_text,
                         g_refresh_building_text_statics_3, 1,
                         destruct_building_wether_control_charging_short_text,
                         "translateBuildingWetherControlChargingShort", g_refresh_building_text_statics_4)
        ADD_NUMBER(page->shown_values[3])
    } else if (page->shown_values[1] == 0x26) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_wether_control_ready_long_text, 2,
                         destruct_building_wether_control_ready_long_text,
                         "translateBuildingWetherControlReadyLong",
                         g_building_wether_control_ready_short_text, g_refresh_building_text_statics_3,
                         4, destruct_building_wether_control_ready_short_text,
                         "translateBuildingWetherControlReadyShort",
                         g_refresh_building_text_statics_3)
        ADD_LINE(g_building_text_line)
    }
}

// How long until the transporter lands
static __forceinline void add_landing_line(SelectionPage *page)
{
    if (page->shown_values[1]) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_landing_time_long_text, 0x20,
                         destruct_building_landing_time_long_text,
                         "translateBuildingLandingTimeLong", g_building_landing_time_short_text,
                         g_refresh_building_text_statics_3, 0x40,
                         destruct_building_landing_time_short_text, "translateBuildingLandingTimeShort",
                         g_refresh_building_text_statics_3)
        WideText time;
        time.init();
        if (page->shown_values[3] < 60) {
            FORMAT(g_building_landing_time_sec_text, g_refresh_building_text_statics_2, 2,
                   destruct_building_landing_time_sec_text,
                   "translateBuildingLandingTimeSec")
            format_wide(&time, g_building_landing_time_sec_text.buffer->text, page->shown_values[3]);
        } else if (page->shown_values[3] % 60 == 0) {
            FORMAT(g_building_landing_time_min_text, g_refresh_building_text_statics_3, 0x80,
                   destruct_building_landing_time_min_text,
                   "translateBuildingLandingTimeMin")
            format_wide(&time, g_building_landing_time_min_text.buffer->text, page->shown_values[3] / 60);
        } else {
            FORMAT(g_building_landing_time_min_sec_text, g_refresh_building_text_statics_2, 1,
                   destruct_building_landing_time_min_sec_text,
                   "translateBuildingLandingTimeMinSec")
            format_wide(&time, g_building_landing_time_min_sec_text.buffer->text, page->shown_values[3] / 60,
                         page->shown_values[3] % 60);
        }
        g_building_text_line.append(time.buffer->text);
        ADD_LINE(g_building_text_line)
        time.release();
    }
}

// What the headquarters do
static __forceinline void add_headquarters_line(SelectionPage *page)
{
    switch (page->shown_values[3]) {
    case 1:
        FORMAT(g_headquaters_status_researches_text, g_refresh_building_text_statics_2, 4,
               destruct_headquaters_status_researches_text,
               "translateHeadquatersStatusResearches")
        g_building_text_line.ref(&g_headquaters_status_researches_text);
        break;
    case 2:
        FORMAT(g_headquaters_status_constructions_text, g_refresh_building_text_statics_2, 8,
               destruct_headquaters_status_constructions_text,
               "translateHeadquatersStatusConstructions")
        g_building_text_line.ref(&g_headquaters_status_constructions_text);
        break;
    case 4:
        FORMAT(g_headquaters_status_cannons_text, g_refresh_building_text_statics_2, 0x10,
               destruct_headquaters_status_cannons_text,
               "translateHeadquatersStatusCannons")
        g_building_text_line.ref(&g_headquaters_status_cannons_text);
        break;
    case 8:
        FORMAT(g_headquaters_status_defence_text, g_refresh_building_text_statics_2, 0x20,
               destruct_headquaters_status_defence_text,
               "translateHeadquatersStatusDefence")
        g_building_text_line.ref(&g_headquaters_status_defence_text);
        break;
    default:
        FORMAT(g_headquaters_status_nothing_text, g_refresh_building_text_statics_2, 0x40,
               destruct_headquaters_status_nothing_text,
               "translateHeadquatersStatusNothing")
        g_building_text_line.ref(&g_headquaters_status_nothing_text);
    }
    ADD_LINE(g_building_text_line)
}

// The lines of a power plant
static __forceinline void add_power_lines(SelectionPage *page, Building *building)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT) {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_plant_power_long_text, 8,
                         destruct_building_power_plant_power_long_text,
                         "translateBuildingPowerPlantPowerLong", g_building_power_plant_power_short_text,
                         g_refresh_building_text_statics, 0x10,
                         destruct_building_power_plant_power_short_text,
                         "translateBuildingPowerPlantPowerShort", g_refresh_building_text_statics)
        ADD_NUMBER(page->shown_values[3])
        if (page->shown_values[5] > 0) {
            if (building->building_kind == BUILDING_POWER_PLANT) {
                LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                                 g_building_power_plant_generator_long_text, 0x20,
                                 destruct_building_power_plant_generator_long_text,
                                 "translateBuildingPowerPlantGeneratorLong",
                                 g_building_power_plant_generator_short_text,
                                 g_refresh_building_text_statics, 0x40,
                                 destruct_building_power_plant_generator_short_text,
                                 "translateBuildingPowerPlantGeneratorShort", g_refresh_building_text_statics)
            } else {
                LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_solar_battery_long_text,
                                 0x80, destruct_building_solar_battery_long_text,
                                 "translateBuildingSolarBatteryLong", g_building_solar_battery_short_text,
                                 g_refresh_building_text_statics_11,
                                 1, destruct_building_solar_battery_short_text,
                                 "translateBuildingSolarBatteryShort",
                                 g_refresh_building_text_statics)
            }
            ADD_NUMBERS(page->shown_values[4], page->shown_values[5])
        }
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_plant_power_sum_long_text, 2,
                         destruct_building_power_plant_power_sum_long_text,
                         "translateBuildingPowerPlantPowerSumLong",
                         g_building_power_plant_power_sum_short_text, g_refresh_building_text_statics_11,
                         4, destruct_building_power_plant_power_sum_short_text,
                         "translateBuildingPowerPlantPowerSumShort",
                         g_refresh_building_text_statics_11)
        ADD_LINE(g_building_text_line)
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_plant_available_long_text, 8,
                         destruct_building_power_plant_available_long_text,
                         "translateBuildingPowerPlantAvailableLong",
                         g_building_power_plant_available_short_text, g_refresh_building_text_statics_11,
                         0x10, destruct_building_power_plant_available_short_text,
                         "translateBuildingPowerPlantAvailableShort",
                         g_refresh_building_text_statics_11)
        ADD_NUMBER(page->shown_values[6])
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_plant_needed_long_text, 0x20,
                         destruct_building_power_plant_needed_long_text,
                         "translateBuildingPowerPlantNeededLong", g_building_power_plant_needed_short_text,
                         g_refresh_building_text_statics_11,
                         0x40, destruct_building_power_plant_needed_short_text,
                         "translateBuildingPowerPlantNeededShort",
                         g_refresh_building_text_statics_11)
        ADD_NUMBER(page->shown_values[7])
    } else {
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_generator_power_long_text, 0x80,
                         destruct_building_generator_power_long_text,
                         "translateBuildingGeneratorPowerLong", g_building_generator_power_short_text,
                         g_refresh_building_text_statics_10, 1,
                         destruct_building_generator_power_short_text, "translateBuildingGeneratorPowerShort",
                         g_refresh_building_text_statics_11)
        ADD_NUMBER(page->shown_values[3])
    }
}

// Whether it's on
static __forceinline void add_on_line(SelectionPage *page, Building *building)
{
    if (takes_power(building) && building->building_kind != BUILDING_WALL
        && building->building_kind != BUILDING_UNDER_COPULA) {
        if (page->shown_values[0]) {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_on_long_text, 2,
                             destruct_building_power_on_long_text,
                             "translateBuildingPowerOnLong", g_building_power_on_short_text,
                             g_refresh_building_text_statics_10,
                             4,
                             destruct_building_power_on_short_text, "translateBuildingPowerOnShort",
                             g_refresh_building_text_statics_10)
        } else {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_power_off_long_text, 8,
                             destruct_building_power_off_long_text,
                             "translateBuildingPowerOffLong", g_building_power_off_short_text,
                             g_refresh_building_text_statics_10,
                             0x10,
                             destruct_building_power_off_short_text, "translateBuildingPowerOffShort",
                             g_refresh_building_text_statics_10)
        }
        ADD_LINE(g_building_text_line)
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
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_units_limit_left_long_text, 0x20,
                             destruct_building_units_limit_left_long_text,
                             "translateBuildingUnitsLimitLeftLong", g_building_units_limit_left_short_text,
                             g_refresh_building_text_statics_10,
                             0x40, destruct_building_units_limit_left_short_text,
                             "translateBuildingUnitsLimitLeftShort",
                             g_refresh_building_text_statics_10)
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
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line,
                         g_building_transport_base_resources_long_in_buildingtext_2_text, 8,
                         destruct_building_transport_base_resources_long_in_buildingtext_2_text,
                         "translateBuildingTransportBaseResourcesLong",
                         g_building_transport_base_resources_short_in_buildingtext_2_text,
                         g_refresh_building_text_statics_8, 0x10,
                         destruct_building_transport_base_resources_short_in_buildingtext_2_text,
                         "translateBuildingTransportBaseResourcesShort", g_refresh_building_text_statics_8)
        ADD_NUMBER(page->shown_values[3])
        break;
    case BUILDING_SPACE_STATION:
        add_station_lines(page);
        break;
    case BUILDING_REFINERY:
        add_refinery_line(page, building);
        break;
    case BUILDING_BALLISTIC_CONTROL:
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_balistic_control_long_text, 0x80,
                         destruct_building_balistic_control_long_text,
                         "translateBuildingBalisticControlLong", g_building_balistic_control_short_text,
                         g_refresh_building_text_statics_6, 1,
                         destruct_building_balistic_control_short_text,
                         "translateBuildingBalisticControlShort", g_refresh_building_text_statics_7)
        ADD_NUMBERS(page->shown_values[3], page->shown_values[4])
        break;
    case BUILDING_PLASMA_CONTROL:
        LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_plasma_control_long_text, 2,
                         destruct_building_plasma_control_long_text,
                         "translateBuildingPlasmaControlLong", g_building_plasma_control_short_text,
                         g_refresh_building_text_statics_6, 4,
                         destruct_building_plasma_control_short_text, "translateBuildingPlasmaControlShort",
                         g_refresh_building_text_statics_6)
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
        if (!(building->building_kind == BUILDING_COPULA && building->raising_ticks == -1)) {
            LONG_OR_SHORT_OF(page->is_wide, g_building_text_line, g_building_copula_money_long_text, 8,
                             destruct_building_copula_money_long_text,
                             "translateBuildingCopulaMoneyLong",
                             g_building_copula_money_short_in_buildingtext_text,
                             g_refresh_building_text_statics_3,
                             0x10, destruct_building_copula_money_short_in_buildingtext_text,
                             "translateBuildingCopulaMoneyShort",
                             g_refresh_building_text_statics_3)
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
    room.left = page->texts_left - margin + all.left;
    room.right = page->texts_room.right - (int)(g_screen_scale * 2.0f) - page->texts_room.left
                 + room.left;
    room.top = page->texts_top - margin + all.top;
    room.bottom = page->texts_room.bottom - page->texts_room.top + margin + room.top;
    unsigned length = g_building_state_text.buffer->length;
    if (length > 0 && g_building_state_text.own_char(length - 1) == '\n')
        g_building_state_text.own_char(g_building_state_text.buffer->length - 1) = 0;
    SIZE size = measure_text(g_building_state_text.buffer->text, 0, g_looks[2]->found_font(0), -1, 0);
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
    new_label()->make_text(g_building_state_text.buffer->text, 0x90000000, &place, page, 0x600f,
                           g_looks[2]);
}

void SelectionPage::refresh_building_text()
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
    if (!(building->building_flags & BUILDING_IS_TAKEN_DOWN) && !changed)
        return;

    START_STATIC(g_building_text_line, g_refresh_building_text_statics, 1, destruct_building_text_line)
    START_STATIC(g_building_text_numbers, g_refresh_building_text_statics, 2, destruct_building_text_numbers)
    START_STATIC(g_building_state_text, g_refresh_building_text_statics, 4, destruct_building_state_text)
    g_building_state_text.assign(g_empty_wide_text);
    if (is_power_plant(building)) {
        add_power_lines(this, building);
    } else {
        add_on_line(this, building);
        add_lines(this, building);
    }
    if (building->building_flags & BUILDING_IS_TAKEN_DOWN)
        empty_text(g_building_state_text);
    show_lines(this);
}
