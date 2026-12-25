// What a unit is told to do, what a vehicle is doing about it, and the sounds
// it makes meanwhile: MapObject's and ScriptedUnit's numbers (src/unit.h).
//
// A header of its own, for those who use them: VC6 compiles some functions of
// other files differently when the headers they include declare more, and
// nearly everything includes unit.h.
#ifndef E2150_UNITACTIONS_H
#define E2150_UNITACTIONS_H

// MapObject::timed_flags: a bit for each sound of its entry's
// (play_object_sounds, src/sound.cpp). The first four are played once and
// forgotten, at the latest after 20 ticks; the others go on while they're set
enum ObjectSound {
    SOUNDS_ONCE = 0xf,
    SOUND_RUNS = 0x10,                  // it moves, or a building is on
    SOUND_WORKS = 0x20                  // it does what it's made for
};

// UnitAction::action
enum ActionNumber {
    ACTION_NONE = 0,
    ACTION_WAIT = 1,
    ACTION_MOVE = 2,                    // to a tile, or one near it that's free
    ACTION_MOVE_EXACTLY = 3,            // to that very tile
    ACTION_LAND_AT = 4,                 // the same for one that flies: it's to be down there,
    ACTION_LAND_EXACTLY_AT = 5,
    ACTION_FLY_TO = 6,                  // or up. On the ground they're as 2 and 3
    ACTION_FLY_EXACTLY_TO = 7,
    ACTION_MOVE_STEPS = 8,              // so many steps towards a tile
    ACTION_TURN = 9,
    ACTION_STOP = 10,
    ACTION_LAND = 11,
    ACTION_ENTER_SUPPLY = 12,           // down into the supply center it's over
    ACTION_LAY_MINES = 13,
    ACTION_LOAD = 0xe,                  // a harvester's
    ACTION_UNLOAD = 0xf,
    ACTION_BUILD = 0x19,                // a builder's
    ACTION_WORK_GROUND = 0x1a
};

// ScriptedUnit::action_state, those of every vehicle. The ones after them are
// its class's own
enum VehicleState {
    VEHICLE_IDLE = 0,
    VEHICLE_WAITS = 1,                  // some ticks
    VEHICLE_MOVES = 2,
    VEHICLE_TURNS = 3,
    VEHICLE_ENTERS_SUPPLY = 4,          // it turns, over a supply center
    VEHICLE_LEAVES_SUPPLY = 5,          // it was to go in, but ends its turn and is done
    VEHICLE_WAITS_FOR_SUPPLY = 6,       // for the center to work
    VEHICLE_ENDS_WAITING = 7            // done at the next tick
};

#endif
