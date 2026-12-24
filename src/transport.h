// The transports, units (src/unit.h) that fly: the one between a player's
// base and its mission (Transport, 0x154 bytes; constructor 0x556e70),
// which the player holds at +0x158, those between buildings (Class_0073933c)
// and BuildingTransport, on their base Class_007387c8. Their slots are written
// by tools/vtable.py (007398f0 0072b6fc); src/transport.cpp has their
// functions.
#ifndef E2150_TRANSPORT_H
#define E2150_TRANSPORT_H

#include "unit.h"
#include "building.h"
#include "effects.h"
#include "objects.h"
#include "part.h"

class UnitCommand;
class Vehicle;

// By tile, y first: bit 15 a transport's over it
extern "C" WORD DAT_007e80a0[256][256];

// Their base (0x108 bytes, kind 0x40101; constructor 0x553f00). The tile one
// is over has bit 15 of DAT_007e80a0's.
class Class_007387c8 : public CActive {
public:
    virtual void FUN_005541d0(const Position *position, const BYTE *angles);        // moved

    static const Vftable vftable;

    Class_007387c8 *construct();        // the constructor
    Class_007387c8 *FUN_00553f50(unsigned flags);   // slot 3, the deleting destructor
    void destruct();                    // the destructor
    int FUN_00553f90(Stream *stream);           // slot 1: read
    int FUN_00554020(Stream *stream);           // slot 2: written
    void FUN_005540c0();                // slot 291
    int FUN_00554100(unsigned entry);   // slot 6: made of an entry
    void FUN_00554140(int a);           // slot 16: off the map
    void FUN_00554180(Class_0072eaac *values);  // slot 350: what's drawn with, as at first
    BYTE FUN_005541a0();                // slot 293: its +0x105
    void FUN_005541b0();                // slot 355: 0x7fff of slot 300's
    void FUN_00554250(const Position *position, const BYTE *angles);        // put there,
                                        // its speed its entry's
    void FUN_005542b0(const Position *position, const BYTE *angles);        // to go there
    int FUN_00554300();                 // a tick down: whether it isn't there yet
    void FUN_005543b0();                // to rise 0x1000, to 0x1f00 at most
    int FUN_005543f0();                 // a tick up: whether it isn't there yet
    void FUN_005545e0(int way);         // a tick of its engine: 1 up, 0 on the ground,
                                        // -1 down

    // A tick of +0x68 (0x554300, 0x5543f0): 10 less, to 0
    __forceinline void fade()
    {
        BYTE value = field_60;
        if (value > 0) {
            if (value > 10)
                field_60 = value - 10;
            else
                field_60 = 0;
        }
    }
    __forceinline void move(const Position &position) { FUN_005541d0(&position, &heading); }
    __forceinline void set_frame(int animation, int frame)
    {
        if (frame < mesh->frames(animation))
            animation_frames[animation] = (BYTE)frame;
    }

    Position field_f4;                  // where it's going
    Angles field_fa;                    // and its angles there
    BYTE unknown_fd[3];
    int field_100;                      // its speed
    BYTE field_104;                     // its entry's value 0x80: bit 1 its engine turns
                                        // (+0x105), bit 2 its third animation runs with
                                        // it, and it flies forward as it rises
    BYTE field_105;                     // the turn of its engine
    BYTE unknown_106[2];
};

// One between buildings (0x11c bytes, kind 0x2040101): with money or an
// object for one
class Class_0073933c : public Class_007387c8 {
public:
    static const Vftable vftable;

    Class_0073933c *construct();        // the constructor
    Class_0073933c *FUN_00556340(unsigned flags);   // slot 3, the deleting destructor
    int FUN_005563d0(Stream *stream);           // slot 1: read
    int FUN_005564b0(Stream *stream);           // slot 2: written
    void FUN_00556540(int a);           // slot 16: off the map
    void FUN_005565b0();                // slot 14
    void FUN_00556640();                // slot 61
    void FUN_00556660(const Position *position, const BYTE *angles);        // slot 363: moved
    int FUN_00556690(int a);            // slot 40: a tick
    void FUN_00556bb0(Building *building);          // sent to a building
    void FUN_00556d00(int ticks);       // to wait
    void FUN_00556d20(Building *building);          // made at a building, with its money
    void FUN_00556e60();                // off now

    int field_108;                      // its state: 1 and 4 down to the building, 6 and 7
                                        // on it, 2 and 5 up, 3 waiting, 8 as it's made, 9
                                        // and 10 its third animation instead of the flight
    int field_10c;                      // the ticks left of 3, 6 and 7
    Building *field_110;                // the building it's sent to, held
    int field_114;                      // the money it has
    PuffSource *field_118;              // the puffs behind it, held
};

// One that comes with a building and puts it up (0x14c bytes, kind
// 0x1040101), up to two more like it with it
// The pool of the lights (src/pool.cpp)
extern "C" void *__stdcall FUN_00460b30(unsigned size);

class BuildingTransport : public Class_007387c8 {
public:
    static const Vftable vftable;

    BuildingTransport *construct();     // the constructor
    BuildingTransport *FUN_00554730(unsigned flags);  // slot 3, the deleting destructor
    int FUN_00554840(Stream *stream);           // slot 1: read
    int FUN_00554a90(Stream *stream);           // slot 2: written
    void FUN_00554c30();                // slot 14
    int FUN_00555100(int a);            // slot 40: a tick
    // Sent with a building's entry to stand at a tile, for a building or 0; the four are
    // its own values (0x42d920). How many went: 3 or 1, or 0 where it can't stand
    int FUN_00555b30(int x, int y, int direction, int entry, Building *from,
                     int a, int b, int c, int d);
    void FUN_00554d60();                // slot 61: destroyed: ordered again, the others off
    int FUN_00555a50();                 // whether the building can stand where it's to
    // Sent with an order's vehicle to a place: what 0x472340 counts, none if
    // it's 0 or less
    int FUN_00555b30(int x, int y, int angle, int entry, CountedObject *orderer,
                     int a, int b, int c, int d);
    void FUN_005561f0(const Position *position, const BYTE *angles,
                      Building *building, int how);         // to help another put one up,
                                        // or (how is 2, its +0x10c) take one away
    void FUN_005562e0(const Position *position, const BYTE *angles);        // slot 363: moved

    // Its light let go of; none is the null object
    __forceinline void drop_light(CountedObject *const &none)
    {
        if (field_120)
            field_120->FUN_00417250();
        clear(field_120, none);
    }

    // Moved to this one's height, as this one goes
    __forceinline void level_with(BuildingTransport *other)
    {
        if (other) {
            Position position(other->position.x, other->position.y,
                              this->position.z);
            other->FUN_005541d0(&position, &other->heading);
        }
    }

    // Up again without it, at twice the speed
    __forceinline void go()
    {
        FUN_005543b0();
        field_100 = entry_values[0x7c / 4] * 2;
        field_108 = 3;
    }

    // Its player told: whether the building stands
    __forceinline void told(int stands)
    {
        Building *from = transported_building;
        int entry = building_to_place->entry_id;
        player_part()->FUN_004ce330(stands, field_130, field_134, 0, field_138, entry, from);
    }
    // Whether the one that was to be taken away is
    __forceinline void told_taken(int taken)
    {
        Building *from = transported_building;
        player_part()->FUN_004ce330(taken, field_130, field_134, 0, field_138, -1, from);
    }

    // Whether it has the building it's to take away, still there
    __forceinline int has_load() { return transported_building && (transported_building->flags & 2); }

    // Its light made anew, on a building
    __forceinline void light_on(Building *const &building)
    {
        Class_0072c21c *light = (Class_0072c21c *)FUN_00460b30(sizeof(Class_0072c21c));
        light = light ? light->construct() : 0;
        let_go(field_120);
        field_120 = light;
        field_120->make_from_entry(entry_values[0x88 / 4]);
        field_120->FUN_00416e90(this, building);
    }

    // And the AI
    __forceinline void told_ai()
    {
        Building *from = transported_building;
        int entry = building_to_place->entry_id;
        player_part()->FUN_004cc8e0(field_130, field_134, 0, field_138, entry, from);
    }

    // Off, with another, after a time, with a building to take away or 0
    __forceinline void leave(BuildingTransport *other, int ticks, Building *load,
                             CountedObject *const &none)
    {
        if (other)
            hold(field_118, other);
        field_100 = entry_values[0x7c / 4] * 2;
        FUN_005543b0();
        field_110 = 1;
        field_108 = 3;
        field_12c = ticks;
        hold(transported_building, load);
        clear(building_to_place, none);
    }

    int field_108;                      // its state: 1 down, 2 there, 3 off, 4 helping
                                        // another (0x5561f0)
    int field_10c;                      // whether it was ordered from a building: 1 to bring
                                        // it another, 2 to take it away
    int field_110;                      // 1 the one that has the building's order
    Building *transported_building;     // that building, held
    BuildingTransport *field_118;       // the two others, held
    BuildingTransport *field_11c;
    Class_0072c21c *field_120;          // its light, held
    Building *building_to_place;        // the building it puts up, held
    int field_128;                      // whether that's near enough to the ground
    int field_12c;                      // the height it stands at
    int field_130;                      // where that stands: its tile
    int field_134;
    int field_138;                      // and its heading
    int field_13c;                      // and four values for one of kind 0x1b (0x42d920)
    int field_140;
    int field_144;
    int field_148;
};

class Transport : public Class_007387c8 {
public:
    static const Vftable vftable;

    Transport *construct();             // the constructor
    Transport *FUN_00556f10(unsigned flags);        // slot 3, the deleting destructor
    int FUN_00557020(Stream *stream);           // slot 1: read
    int FUN_005571e0(Stream *stream);           // slot 2: written
    void FUN_00557350();                // slot 291: on the map: its tile's bits
    void FUN_00557420(int a);           // slot 16: off the map
    void FUN_00557520();                // slot 14
    void FUN_005575b0(Level *level);            // slot 15: a level going
    void FUN_00557840();                // slot 61: destroyed, with its vehicles
    int FUN_00557920(UnitCommand *command);     // slot 346: a command given
    void FUN_005588d0(Position *position, int *heading);        // slot 330: where it is
    void FUN_00558900(Building *building);          // put at a building of kind 0x1d
    int FUN_005589d0();                 // whether it can take another vehicle on
    int FUN_00558a00();                 // its entry's values 0x8c and 0x90 apart
    void FUN_00558a20(Vehicle *vehicle); // one of its vehicles put down and
                                        // sent to +0x144
    int FUN_00558b70();                 // on its way (its slot 40 having returned 1)
    void FUN_00558cf0(UnitCommand *command);        // the commands 0x111 (off, with its
                                        // vehicles) and 0x112 (to another level)

    void FUN_0055a0a0(PlayerPart *part);        // given to another part, its vehicles too
    void FUN_0055ac10();                // +0x144 found again: a building's beside it, or a
                                        // free tile
    int FUN_0055a380(int height);       // the bits of its tile's heights moved to a height:
                                        // 0 if it's taken
    int FUN_00557ac0(int a);            // slot 40: a tick
    void FUN_00558ef0(SelectionCommandArray *menu);  // slot 361: its commands added to a menu
    MenuCommand LS_0055cd60(int level);         // the command that sends it to a level
    int FUN_0055a150();                 // a tick down to its place: whether it isn't there yet
    int FUN_0055a2b0();                 // and up and away
    int FUN_0055a4a0(CountedObject **object);   // the next vehicle waiting for it, held:
                                        // whether there's one
    void FUN_0055a720();                // to another tile, as others wait lower here

    // The next vehicle waiting for it, or 0
    __forceinline CountedObject *waiting_one()
    {
        CountedObject *found = 0;
        if (FUN_0055a4a0(&found)) {
            CountedObject *object = found;
            let_go(found);
            return object;
        }
        FUN_00497010(&found);
        return 0;
    }
    // Its fourth animation from one frame to another, a frame a tick: by the
    // first's place among its parameters, with the other after it
    __forceinline void run(int first)
    {
        int from = entry_values[first];
        int to = entry_values[first + 1];
        if (to > from) {
            field_11c = 1;
            field_118 = to - from;
        } else {
            field_11c = -1;
            field_118 = from - to;
        }
        set_frame(3, from);
    }
    // A frame of it
    __forceinline void step()
    {
        --field_118;
        set_frame(3, field_11c + animation_frames[3]);
    }
    // Its tile's bits under its lowest (+0x108) set, and cleared
    __forceinline void take_tile()
    {
        if (field_108 != -1) {
            field_10c = field_108 - 1;
            if (field_10c != -1) {
                for (int bit = field_10c; bit >= 0; bit--) {
                    int y = position.tile_y();
                    int x = position.tile_x();
                    DAT_007e80a0[y][x] |= 1 << bit;
                }
            }
        }
    }
    __forceinline void leave_tile()
    {
        if (field_10c != -1) {
            for (int bit = field_10c; bit >= 0; bit--) {
                int y = position.tile_y();
                int x = position.tile_x();
                DAT_007e80a0[y][x] &= ~(1 << bit);
            }
            field_10c = -1;
        }
        field_10c = -1;
    }
    // Both of what it holds under it taken off
    __forceinline void take_off()
    {
        if (FUN_005463a0_s33(0))
            FUN_005463a0_s35(0);
        if (FUN_005463a0_s33(1))
            FUN_005463a0_s35(1);
    }

    // Whether another is its player's, and its part's
    __forceinline int same_players(MapObject *other)
    {
        WORD players = player_part()->player->player_bit;
        return players == other->player_part()->player->player_bit;
    }
    __forceinline int same_part(MapObject *other)
    {
        PlayerPart *part = player_part();
        return other->player_part() == part;
    }

    int waiting() { return transport_state == 1 || transport_state == 4; }
    int leaving() { return transport_state == 3 || transport_state == 5; }

    int field_108;                      // of its tile's bits in DAT_007e80a0, the lowest
                                        // that's set, up to 14; -1 none
    int field_10c;                      // the highest set, from 0; -1 none
    int transport_state;                // its state: 1 waiting in a level, 2 to 5 on its
                                        // way (0x558cf0, the commands 0x111 and 0x112)
    int field_114;                      // the ticks left of states 0 and 5
    int field_118;                      // the frames its fourth animation has to run
    signed char field_11c;              // and which way: 1 or -1
    BYTE unknown_11d[3];
    int field_120;                      // what it does in state 3: 0 and 1 its third animation
                                        // on and back, 2 full, 3 looking for a vehicle, 4 to
                                        // 6 taking it on; and in state 4: 7 to 10 one out
    UnitCommand *field_124;             // a command to follow then, held
    PlayerPart *field_128;              // the part whose level it's going to (0x558cf0)
    VehicleArray carried_vehicles;      // its vehicles
    MapObject *field_140;               // held
    Position field_144;                 // where its vehicles go (0x4346e0 at a building)
    BYTE unknown_14a[2];
    int field_14c;                      // whether it's on the ground, on its tile
    int field_150;                      // the money it has, 5000 at most
};

#endif
