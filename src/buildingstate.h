// What a building is doing (Building::state) and how it comes to its end
// (Building::building_flags). The names say what the ticks of the kinds do in
// each (src/buildingticks.cpp, src/building.cpp); the numbers are in the saved
// games. The .cpp files that need it include it, no header does (docs/STYLE.md,
// "Declarations").
#ifndef E2150_BUILDINGSTATE_H
#define E2150_BUILDINGSTATE_H

enum BuildingState {
    STATE_IDLE = 0,

    // What's dug, made and brought
    STATE_WORKING = 1,                  // a mine digs, a factory makes a unit, a recycling building takes one apart
    STATE_MINED_OUT = 2,                // a mine has nothing left within its reach
    STATE_LOAD_MOVES = 3,               // a load is drawn in, or brought out of a mine
    STATE_DOOR_MOVES = 4,               // a refinery's or transport base's, up or down by vehicle_at_door

    // A vehicle let out
    STATE_DOOR_OPENS = 5,
    STATE_DOOR_IS_OPEN = 6,             // the vehicle is told to go
    STATE_VEHICLE_LEAVES = 7,           // and is on its way out
    STATE_DOOR_CLOSES = 8,
    STATE_NEXT_RECORD = 9,              // the next unit of the queue is begun, if there's one

    // Silos and plasma cannons; the space station uses three of them for its transport
    STATE_READY_TO_SHOOT = 0xa,
    STATE_CANNON_CHARGES = 0xc,
    STATE_SILO_EMPTY = 0xd,             // it waits for ammunition from a supply building
    STATE_JOIN_WAITS = 0xe,             // a wall's: something stands where the next piece comes
    STATE_SHOOTS = 0x10,                // or the space station's transport starts
    STATE_STAYS_OPEN = 0x11,            // for a while after that
    STATE_SHUTS = 0x12,

    // A copula puts up the building in it, or takes it down
    STATE_COPULA_OPENS = 0x13,
    STATE_RAISES = 0x14,
    STATE_TAKES_DOWN = 0x15,
    STATE_PUTS_DOWN_RAISED = 0x16,      // the building made is put onto the map
    STATE_COPULA_CLOSES = 0x17,

    // The space station's transport
    STATE_LOAD_COMES_UP = 0x18,
    STATE_LOAD_GOES_DOWN = 0x19,

    // Vehicles let in: passages and recycling buildings
    STATE_VEHICLE_ENTERS = 0x1a,        // on its way from the door's outside to its inside
    STATE_VEHICLE_ARRIVES = 0x1b,       // a passage: one has come from the linked one
    STATE_USED_BY_LINKED = 0x1c,        // a passage: the linked one lets a vehicle in, which comes out here
    STATE_VEHICLE_IS_IN = 0x1d,         // it's handed on to the linked one, or recycled

    // Solar panels
    STATE_PANEL_TURNS = 0x1e,           // to where the sun is
    STATE_PANEL_IN_SUN = 0x1f,
    STATE_PANEL_UNFOLDS = 0x20,
    STATE_PANEL_FOLDS = 0x21,
    STATE_PANEL_FOLDED = 0x22,

    // One that a transport has let go of
    STATE_FALLS = 0x23,
    STATE_NEARLY_DOWN = 0x24,

    // Weather controls
    STATE_WEATHER_CHARGES = 0x25,
    STATE_WEATHER_READY = 0x26,
    STATE_WEATHER_STARTS = 0x27,

    // Batteries
    STATE_BATTERY_CHARGES = 0x28,
    STATE_BATTERY_DISCHARGES = 0x29,

    STATE_SILO_LOADS = 0x2a             // its next shot is put in
};

enum BuildingFlags {
    BUILDING_DESTROYS_ITSELF = 1,       // the player's command: ticks_to_destruction runs
    BUILDING_IS_DOOMED = 2,             // it's destroyed when ticks_to_destruction are over, whatever is said
    BUILDING_COLLAPSES = 4,             // it falls to pieces now
    BUILDING_IS_SOLD = 8,               // the player gets its money back as it goes
    BUILDING_IS_TAKEN_DOWN = 0x10
};

#endif
