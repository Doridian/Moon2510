// The numbers and bits that a vehicle's code goes by: who is on a tile, where
// it's sent, what its next step is, where its effects are made, and what a
// mine layer is doing.
//
// Not in vehicle.h, for the reason src/unitactions.h gives.
#ifndef E2150_VEHICLEBITS_H
#define E2150_VEHICLEBITS_H

// The ways back, by way (g_tile_ways, src/vehicle.h)
extern "C" const BYTE g_opposite_ways[8];

// What a tile says of who is on it: three bits a layer, the surface's lowest
enum TileOccupant {
    OCCUPANT_NONE = 0,
    OCCUPANT_MOVES = 1,                 // one that goes over it, or is on its way there
    OCCUPANT_GIVES_WAY = 2,             // one that stands there, and goes aside if it's asked
    OCCUPANT_STAYS = 3,                 // one that stands there, and doesn't
    OCCUPANT_BUILDING = 4,
    OCCUPANT_SHIFT = 12,                // where the surface's bits are in g_tiles
    OCCUPANT_MASK = 7 << OCCUPANT_SHIFT
};

// A route's number of steps: the top 5 bits (its flags are in src/vehicle.h)
const unsigned __int64 ROUTE_STEPS = (unsigned __int64)0xf8000000 << 32;    // the number itself

// What next_way and next_way_in_air return besides a way (0 to 7) and the
// ticks to wait (below 0)
const int IS_THERE = 0x80000000;        // it's where it was to go
const int LOOK_AGAIN = 0x80000001;      // no step now: it turns, lets another through, or
                                        // goes up or down first

// Vehicle::destination_flags
enum DestinationFlags {
    DESTINATION_ROUTED_LAYER = 1,       // on the ground: the layer the route it has leads to,
    DESTINATION_LAYER = 2,              // and the one it was sent to
    DESTINATION_HEIGHT = 3,             // one that flies: 1 it lands there, 2 and 3 it stays in
                                        // the air (3 as high as it can), 0 neither was said
    DESTINATION_NEAR_ENOUGH = 4,        // a tile near it will do if others stand there
    DESTINATION_CAN_CHANGE = 8,         // once it made room there it stays where it went
    DESTINATION_NO_ANGLE = 0x10,        // it isn't told how to face at the end,
    DESTINATION_ANGLE = 0xe0,           // or it is: a multiple of an eighth of a turn
    DESTINATION_GIVES_WAY = 0x100,      // it goes aside for others once it's there
    DESTINATION_ANY_STEPS = 0x800,      // as many steps as it takes,
    DESTINATION_STEPS = 0xf000          // or how many are left, in these bits
};

// The places of a vehicle's mesh where its effects are made, each with the one
// after it: replace_effects takes the two
enum EffectPlace {
    DUST_PLACE = 0x26,
    SMOKE_PLACE = 0x28,                 // what VALUE_MOVING_EFFECT names
    WAKE_PLACE = 0x2a,
    NO_PLACE = 0x31                     // the first: at its middle; the second: no second one
};

// The states of a minelayer's action, after every vehicle's
enum MineLayerState {
    MINELAYER_COMES_DOWN = 8,           // one that flies, before it lays
    MINELAYER_ENDS_ITS_MOVE = 9,        // told to stop on its way down: that, and no more
    MINELAYER_LOWERS = 10,              // its mesh's frames down to the ground,
    MINELAYER_LAYS = 11,
    MINELAYER_RAISES = 12               // and up again
};

#endif
