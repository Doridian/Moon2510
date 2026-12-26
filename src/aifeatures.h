// The computer player's numbers (src/ai.h): the roles it has units for, its own
// kinds of building, and the bits that say what it does. The names are ours, by
// what the code does with each. Only the ai*.cpp files include this.
#ifndef E2150_AIFEATURES_H
#define E2150_AIFEATURES_H

// What a unit is made for. ResearchAi::record_for_role has a production record for
// each; one that's missing isn't used
enum AiRole {
    ROLE_CARRIER = 0,                   // brings loads from the mines to the refineries
    ROLE_HARVESTER = 1,
    ROLE_SHADOW = 2,                    // carries equipment of the kind 8, hides a group
    ROLE_SCREAMER = 3,                  // of the kind 4
    ROLE_RADAR = 4,                     // of the kind 2
    ROLE_MINE_LAYER = 5,
    ROLE_SUPPLY_VEHICLE = 6,
    ROLE_BUILDER = 7,
    ROLE_ARMED_VEHICLE = 8,
    ROLE_ARMED_FLIER = 0xb,
    ROLE_REPAIRER = 0xc,
    ROLE_ARMED_SHIP = 0xd,
    ROLE_CAPTURER = 0xe,                // goes with a group, and repairs too
    ROLE_TRANSPORTER = 0xf,
    ROLE_COUNT = 0x10
};

// The high half of Building::ai_number: which building it is to the computer, whose
// kinds aren't BuildingKind's (PartAi::building_name has the entry of each race's). The
// low half counts those of a kind from 0
enum AiBuilding {
    AI_POWER_PLANT = 1,
    AI_GENERATOR = 2,                   // the UCS's; the ED's come with the plant
    AI_SOLAR_BATTERY = 3,               // the LC's
    AI_ENERGY_TRANSMITTER = 4,          // the UCS's
    AI_ENERGY_BATTERY = 5,              // the LC's
    AI_MINE = 6,                        // the ED's
    AI_REFINERY = 7,                    // the ED's and the UCS's
    AI_MINE_LC = 8,
    AI_RESOURCE_TRANSPORT_BASE = 9,     // the ED's and the UCS's
    AI_MINE_TRANSPORT_LC = 0xa,
    AI_BASE = 0xb,                      // the ED's and the UCS's
    AI_FACTORY = 0xc,                   // the same two's
    AI_FACTORY_LC = 0xd,                // the LC's base and factory in one
    AI_WATER_BASE = 0xe,
    AI_RESEARCH_CENTER = 0xf,
    AI_SUPPLY_CENTER = 0x10,
    AI_FIRST_TOWER = 0x11,              // six towers in all, to 0x16
    AI_TOWER_COUNT = 6,
    AI_SUPERWEAPON_CONTROL = 0x17,      // plasma control, ballistic control, weather control
    AI_SUPERWEAPON = 0x18,              // what's shot from there: a plasma cannon, a silo
    AI_SDI_DEFENCE = 0x19,
    AI_HEADQUARTERS = 0x1a,
    AI_RADAR = 0x1b,
    AI_SHADOW_TOWER = 0x1c,
    AI_TELEPORT = 0x1d,
    AI_TUNNEL_ENTRANCE = 0x1e
};

// PartAi::features: what the computer does; the script native AIEnableFeatures sets
// them, but for three that are the code's own
enum AiFeature {
    FEATURE_PLAYS = 1,                          // anything at all
    FEATURE_CHOOSES_RECORDS = 2,                // what it makes chosen again now and then
    FEATURE_NEEDS_GROUPS = 4,                   // set at first: its groups are still to be made
    FEATURE_FIRST_TICK = 8,                     // set at first: its first tick is to come
    FEATURE_MINES = 0x10,                       // builds mines and refineries
    FEATURE_RESOURCE_VEHICLES = 0x20,           // makes what brings the loads
    FEATURE_SENDS_RESOURCE_VEHICLES = 0x40,
    FEATURE_SUPPLY_CENTERS = 0x80,
    FEATURE_SUPPLY_VEHICLES = 0x100,
    FEATURE_SHARES_SUPPLY_VEHICLES = 0x200,     // among its supply centres
    FEATURE_POWER = 0x400,                      // builds what gives power
    FEATURE_RESEARCH_CENTERS = 0x800,
    FEATURE_RESEARCH = 0x1000,
    FEATURE_DEFENDS = 0x2000,
    FEATURE_ATTACKS = 0x4000,
    FEATURE_BUILDERS = 0x8000,
    FEATURE_REPAIRERS = 0x10000,
    FEATURE_SHADOWS = 0x20000,
    FEATURE_SCREAMERS_AND_RADARS = 0x40000,
    FEATURE_SUPERWEAPON = 0x80000,
    FEATURE_WHOLE_TICK = 0x100000,              // PartAi::tick_computer_player runs
    FEATURE_VEHICLES = 0x200000,                // makes armed vehicles,
    FEATURE_SHIPS = 0x400000,                   // ships
    FEATURE_FLIERS = 0x800000,                  // and fliers for its groups
    FEATURE_BASES = 0x1000000,
    FEATURE_FACTORIES = 0x2000000,
    FEATURE_WATER_BASES = 0x4000000,
    FEATURE_AS_MANY_AS_ENEMY = 0x8000000,       // as many of those as its enemy has
    FEATURE_ALL_OUT_ATTACK = 0x10000000,        // attacks once with half its groups full, and
                                                // with those that defend; cleared then
    FEATURE_IMPROVES_UNITS = 0x20000000,        // better weapons put on what it has
    FEATURE_TOWERS = 0x40000000,
    FEATURE_NO_ALLIANCES = 0x80000000           // takes no offer of one
};

// PartAi::features_2: more of them
enum AiFeature2 {
    FEATURE_2_STARTS = 1,                       // set at first: the units it began with are
                                                // still to be taken up
    FEATURE_2_TOWERS_NEAR_ENEMIES = 2,          // a tower where enemies came near a building
    FEATURE_2_BUILDS_AT_START = 4,              // by its starting point
    FEATURE_2_MINE_LAYERS = 8,
    FEATURE_2_CHOOSES_ENEMY = 0x10,             // if the scripts haven't
    FEATURE_2_NEUTRAL_TO_COMPUTERS = 0x20,      // to those it hasn't chosen as its enemy
    FEATURE_2_BUILDING_SHIELDS = 0x40,          // its buildings under fire get a better shield
    FEATURE_2_UNIT_SHIELDS = 0x80,              // and so do its units
    FEATURE_2_CAPTURERS = 0x100,
    FEATURE_2_TRANSPORTERS = 0x200,
    FEATURE_2_FETCHES_HEROES = 0x400            // with its transporters
};

// PartAi::ai_flags: how far it has come
enum AiFlags {
    AI_HAS_INCOME = 1,                          // the mines and refineries it wants stand
    AI_MAY_MAKE_UNITS = 2,                      // and those that bring the loads are there: now
                                                // it makes the rest
    AI_HAS_SUPPLY_CENTERS = 4,                  // enough of each
    AI_HAS_SUPPLY_VEHICLES = 8,
    AI_HAS_POWER = 0x10
};

// g_ai_parts_running: which parts of PartAi::tick_computer_player's tick run, all of them unless
// the console's command says otherwise
enum AiPart {
    AI_PART_DEFENCE = 1,
    AI_PART_ATTACK = 2,
    AI_PART_IMPROVING = 4,
    AI_PART_INCOME = 8,
    AI_PART_ORDERS = 0x10,                      // the units it wants ordered
    AI_PART_SUPPLY = 0x20,
    AI_PART_RESEARCH = 0x40,
    AI_PART_PLANNING = 0x80,                    // builders, repairers, power, superweapons
    AI_PART_FACTORIES = 0x100,
    AI_PART_BUILDING = 0x200,
    AI_PART_TOWERS = 0x400,
    AI_PART_VEHICLES = 0x800,
    AI_PART_SHIPS = 0x1000,
    AI_PART_FLIERS = 0x2000,
    AI_PART_SHADOWS = 0x4000,
    AI_PART_ESCORTS = 0x8000                    // screamers, radars and capturers
};

#endif
