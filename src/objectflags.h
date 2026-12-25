// The bits of an object's flags (CountedObject::flags, src/counted.h). The
// first ones are any object's, those from FLAG_MOVING on a vehicle's; a
// building has the bits of FLAG_REPAIRING and FLAG_TO_BE_RECYCLED too.
// Not to be confused with MapObject::timed_flags.
#ifndef E2150_OBJECTFLAGS_H
#define E2150_OBJECTFLAGS_H

enum ObjectFlags {
    FLAG_LIVE = 1,                      // made and not let go of yet: the lists leave out those without
    FLAG_EXISTS = 2,                    // not destroyed or gone for good (MapObject::leave_map)
    FLAG_ON_MAP = 4,                    // it stands somewhere (PlacedObject::own_place_at)

    // Units and buildings
    FLAG_DISABLED = 8,                  // more electronics harmed than it takes: it does nothing
    FLAG_REPAIRING = 0x10,              // it repairs itself now, every 16 ticks; not while it moves
    FLAG_REPAIRS_ITSELF = 0x20,         // it can (its values' +0x3c)
    FLAG_ELECTRONICS_RECOVER = 0x40,    // even once they're harmed altogether (its values' +0x4c, bit 0)
    FLAG_SELECTED = 0x80,               // the player has selected it
    FLAG_CHANGED = 0x100,               // what the interface shows of it has to be made again

    // How a vehicle moves
    FLAG_MOVING = 0x1000,               // what IsMoving says
    FLAG_NEXT_TILE_TAKEN = 0x2000,      // its next tile is chosen and kept free for it, until it's there
    FLAG_WAITS_FOR_ROOM = 0x4000,       // it has asked another to make room, and waits
    FLAG_LETS_ANOTHER_GO = 0x8000,      // it has let another go first: it waits way_wait_ticks
    FLAG_MAKES_ROOM = 0x10000,          // another waits for it to go
    FLAGS_ROOM = FLAG_WAITS_FOR_ROOM | FLAG_LETS_ANOTHER_GO | FLAG_MAKES_ROOM,
    FLAG_THROUGH_BUILDING = 0x20000,    // on its way into a building or out of it, whose tiles it may cross
    FLAG_IN_GROUP = 0x400000,           // it goes with its leader's others, at their speed
    FLAG_STAYS_FOR_ACTION = 0x800000,   // it doesn't make room, as what it does needs it there (own_set_done)
    FLAG_STAYS_BY_ORDER = 0x1000000,    // nor as its script said so (own_set_makes_room)
    FLAGS_STAYS = FLAG_STAYS_FOR_ACTION | FLAG_STAYS_BY_ORDER,

    // One that flies
    FLAG_ON_GROUND = 0x40000,           // it stands on the ground
    FLAG_JUST_ABOVE_GROUND = 0x80000,   // lifted a little, to turn there and come down again
    FLAGS_DOWN = FLAG_ON_GROUND | FLAG_JUST_ABOVE_GROUND,
    FLAG_TAKES_OFF = 0x100000,          // on the ground still, but about to leave it
    FLAG_KEEPS_HEIGHT = 0x200000,       // it goes to destination_height where it is, and turns (turn_in_place)

    FLAG_TO_BE_RECYCLED = 0x2000000,    // sent to a recycling building; a building: it's recycling one
    FLAG_CARRIED = 0x4000000,           // a transporter carries it
    FLAG_FALLING = 0x8000000            // dropped from the air, and not down yet
};

#endif
