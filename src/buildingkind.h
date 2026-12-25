// What a building is for (Building::building_kind: its parameters' value 31).
// The names are the developers' from the language table's keys, those of the
// commands that build one (translateShortcutBuild*, by
// GameInterface::do_interface_command with GameInterface::choose_building_of_kind's kind), and else of what a
// building's panel says of it (translateBuilding*, src/buildingtext.cpp).
#ifndef E2150_BUILDINGKIND_H
#define E2150_BUILDINGKIND_H

enum BuildingKind {
    BUILDING_DEFENCE = 0,                       // the towers, and all else that's only armed
    BUILDING_POWER_PLANT = 1,
    BUILDING_SOLAR_POWER_PLANT = 2,             // the third race's, with room for solar batteries
    BUILDING_ENERGY_TRANSMITTER = 3,
    BUILDING_ENERGY_BATTERY = 4,
    BUILDING_BASE = 5,
    BUILDING_FACTORY = 6,
    BUILDING_WATER_BASE = 7,
    BUILDING_SUPPLY_CENTER = 8,
    BUILDING_MINE = 9,
    BUILDING_REFINERY = 0xa,
    BUILDING_RESOURCE_TRANSPORT_BASE = 0xb,
    BUILDING_RESEARCH_CENTER = 0xc,
    BUILDING_HEADQUARTERS = 0xd,
    BUILDING_BALLISTIC_CONTROL = 0xe,           // with room for silos
    BUILDING_PLASMA_CONTROL = 0xf,              // with room for plasma cannons
    BUILDING_TELEPORT = 0x10,
    BUILDING_SDI_DEFENCE = 0x11,
    BUILDING_SHADOW_TOWER = 0x12,
    BUILDING_RADAR = 0x13,
    BUILDING_SILO = 0x14,
    BUILDING_PLASMA_CANNON = 0x15,
    BUILDING_GENERATOR = 0x16,                  // a power plant's
    BUILDING_SOLAR_BATTERY = 0x17,
    BUILDING_WEATHER_CONTROL = 0x18,
    BUILDING_TUNNEL_ENTRANCE = 0x19,
    BUILDING_COPULA = 0x1a,                     // what a building under construction is
    BUILDING_LASER_WALL = 0x1b,
    BUILDING_SPACE_STATION = 0x1c,
    BUILDING_TRANSPORT_CENTER = 0x1d,           // where transports land
    BUILDING_RECYCLE_CENTER = 0x1e,
    BUILDING_MINE_LC = 0x1f,                    // the third race's own mine (its entry is LCBMR),
    BUILDING_MINE_TRANSPORT_LC = 0x20,          // mine that's a transport base too (LCBSR),
    BUILDING_FACTORY_LC = 0x21,                 // and factory (LCBBF)
    BUILDING_OF_ANOTHER_RACE = 0x22,            // taken over by a player of another race: it only
                                                // stands there (Building::kind_before is its own)
    BUILDING_UNDER_COPULA = 0x23,               // one that a copula stands on
    BUILDING_WALL = 0x24
};

#endif
