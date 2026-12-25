// What a builder builds and what it is doing about it (BuilderVehicle::work and
// its state). Not in builder.h, for the reason src/unitactions.h gives.
#ifndef E2150_BUILDERWORK_H
#define E2150_BUILDERWORK_H

// BuilderVehicle::work
enum BuilderWork {
    BUILDS_NOTHING = 0,
    BUILDS_BUILDING = 1,
    BUILDS_WALL = 2,
    BUILDS_DITCH = 3,
    BUILDS_FLAT_GROUND = 4,
    BUILDS_WIDE_BRIDGE = 5,             // two tiles wide
    BUILDS_NARROW_BRIDGE = 6,
    BUILDS_WIDE_TUNNEL = 7,
    BUILDS_NARROW_TUNNEL = 8,
    BUILDS_GROUND_4 = 9                 // the ground's kind made 4; no name for it was found
};

// Its action's states (action_state)
enum BuilderState {
    BUILDER_LOOKS = 0x3f,               // for what's next, and turns to it
    BUILDER_TURNS = 0x40,
    BUILDER_TURNS_AND_STOPS = 0x41,
    BUILDER_BEGINS = 0x42,              // its mesh's frames before the work
    BUILDER_WAITS = 0x43,               // for money, or for the place to be free
    BUILDER_WORKS = 0x44,
    BUILDER_ENDS = 0x45,                // the frames after it, and then it's done,
    BUILDER_ENDS_TO_GO_ON = 0x46,       // or it looks for what's next
    BUILDER_STOPS = 0x47
};

#endif
