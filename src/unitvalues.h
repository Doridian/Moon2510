// What the parameters of a unit say (MapObject::entry_values, one word each):
// the indices of those the code reads. A class has its base's too. What was
// found out about the file they come from is in docs/FORMATS.md, "What the
// values are".
#ifndef E2150_UNITVALUES_H
#define E2150_UNITVALUES_H

// Of everything on the map, and of the units and buildings (CActive)
enum UnitValue {
    VALUE_COST = 4,
    VALUE_DAMAGE_EFFECT = 9,            // the entry of the smoke once half its hit points are gone; -1 none
    VALUE_HIT_POINTS = 14,              // the most
    VALUE_REPAIR = 15,                  // the hit points it gets back every 16 ticks while it's repaired
    VALUE_MAX_TEMPERATURE = 17,
    VALUE_MAX_ELECTRONICS = 18,         // more harm to its electronics than this, and it's disabled
    VALUE_UNIT_BITS = 19,               // UNIT_...
    VALUE_STANDS = 20,                  // STANDS_...
    VALUE_SIGHT = 21,                   // how far it sees by itself
    VALUE_VOICE = 23,                   // the entry of its messages' sounds, -1 none
    VALUE_SHIELD_GROUP = 25,            // the group its shields' entries are in, -1 none
    VALUE_BEST_SHIELD = 26,             // the best one it can take, by its number there
    VALUE_MOUNTS = 27                   // what can go on its four places, by place
};

// VALUE_UNIT_BITS
enum {
    UNIT_HIDES_IN_THE_DARK = 4,         // others don't see it while its lights are off
    UNIT_NOT_AIMED_AT = 8               // no target for a weapon that looks for one
};

// VALUE_STANDS: 0 and 1 on the ground, 3 over it
enum {
    STANDS_LEANING = 1,                 // with the slope; on water it sinks in a little
    STANDS_FLYING = 2
};

// Of a vehicle
enum VehicleValue {
    VALUE_SPEEDS = 31,                  // seven, by g_speed_by_ground, 0 where it can't go
    VALUE_SPEED_1 = 32,
    VALUE_SPEED_2 = 33,
    VALUE_SPEED_3 = 34,
    VALUE_SPEED_ON_WATER = 35,          // on the ground's kind 8, and on the shore (6)
    VALUE_SPEED_ON_WATER_2 = 36,        // on the kinds 9 and 10
    VALUE_SPEED_IN_AIR = 37,
    VALUE_MOVES = 38,                   // how it moves, and where: below
    VALUE_MOVING_EFFECT = 40,           // the entries of effects, -1 none: while it moves,
    VALUE_DUST_EFFECT = 42,             // while it moves on the ground's kinds 1 and 3,
    VALUE_WAKE_EFFECT = 44,             // while it moves on water,
    VALUE_AFLOAT_EFFECT = 46,           // and while it stands there
    VALUE_TRACK_MARKS = 48              // the group of marks it leaves on the kinds 1 and 3
};

// VALUE_MOVES, its lowest three bits: what its mesh does
enum {
    MOVES_MASK = 7,
    MOVES_BY_FRAMES = 1,                // starts and stops by frames of its own
    MOVES_WITH_ROTOR = 2,               // its rotor has to turn fast enough first
    MOVES_ANY_WAY = 3,                  // flies without turning to where it goes
    MOVES_KIND_4 = 4,                   // flies; another row of frames while it's up
    MOVES_CAN_BE_CARRIED = 0x100,       // by a transporter
    MOVES_PUT_ANYWHERE = 0x1000         // can be put down on land and on water alike
};

// And (value >> GOES_SHIFT) & 7: where it can go
enum {
    GOES_SHIFT = 3,
    GOES_ON_LAND = 0,
    GOES_ON_LAND_AND_WATER = 1,
    GOES_ON_WATER = 2,
    GOES_IN_AIR = 3,                    // 4 and 5 fly too
    GOES_IN_AIR_4 = 4,
    GOES_IN_AIR_5 = 5
};

// Of a building, those that the units ask for
enum BuildingValue {
    VALUE_BUILDING_KIND = 31,           // src/buildingkind.h's
    VALUE_DOCKS = 61                    // bits: 0x11 carriers have a place at it, 0x20 harvesters do
};

// Of a minelayer; its frames are those of its mesh's third row
enum MineLayerValue {
    VALUE_MINE_SEARCH_RANGE = 49,       // how far it finds mines, in cells of four tiles
    VALUE_MINE_ENTRY = 51,              // what it lays
    VALUE_MOST_MINES = 52,
    VALUE_FRAME_AT_REST = 53,
    VALUE_FRAME_LOWERED = 54,           // as it lays
    VALUE_FRAME_RAISING = 55,           // from here it comes up again,
    VALUE_FRAME_RAISED = 56,            // to here
    VALUE_LAYING_EFFECT = 58
};

// The harvester's values: how much it carries, how long a load takes, the angle to the
// building it unloads at, the effect as it loads (its entry), and frames of
// its mesh's third row: where lowering and loading begin and end, and lifting
enum HarvesterValue {
    HARVESTER_LOADS = 49,
    HARVESTER_LOAD_TIME = 50,
    UNLOADING_ANGLE = 51,
    FRAME_LIFTED = 52,
    FRAME_LOWERED = 53,
    FRAME_LOADING = 54,
    FRAME_LOADING_END = 55,
    FRAME_LIFTING = 56,
    FRAME_LIFTING_END = 57,
    LOADING_EFFECT = 59
};

// An artefact's values
enum ArtefactValue {
    ARTEFACT_KINDS = 24,                // bits: what it is, below
    ARTEFACT_AMOUNT = 25,               // how much money, which shield, or which layer
    ARTEFACT_TICKS = 26                 // until another is there: 0 it stays, -1 none comes
};

// ARTEFACT_KINDS: what a unit gets that takes it
enum ArtefactKind {
    ARTEFACT_HIT_POINTS = 1,            // these are filled up
    ARTEFACT_TEMPERATURE = 2,
    ARTEFACT_ELECTRONICS = 4,
    ARTEFACT_SHIELD = 8,
    ARTEFACT_AMMUNITION = 0x10,         // of weapons with bit 8 of field_78,
    ARTEFACT_OTHER_AMMUNITION = 0x20,   // and of the others
    ARTEFACT_NEW_SHIELD = 0x40,
    ARTEFACT_MONEY = 0x80,
    ARTEFACT_SHOWS_LAYER = 0x100,       // to its player
    ARTEFACT_FOR_SCRIPT = 0x8000        // the mission's script says whether it's taken
};

#endif
