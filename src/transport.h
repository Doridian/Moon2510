// The transports, units (src/unit.h) that fly: the one between a player's
// base and its mission (Transport, 0x154 bytes; constructor 0x556e70),
// which the player holds at +0x158, those between buildings (MoneyTransport)
// and BuildingTransport, on their base FlyingTransport. Their slots are written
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
extern "C" WORD g_heights_taken[256][256];

// Their base (0x108 bytes, kind 0x40101; constructor 0x553f00). The tile one
// is over has bit 15 of g_heights_taken's.
class FlyingTransport : public CActive {
public:
    virtual void move_to(const Position *position, const BYTE *angles);             // moved

    static const Vftable vftable;

    FlyingTransport *construct();       // the constructor
    FlyingTransport *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    void destruct();                    // the destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_put_from_save();           // slot 291
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    void own_leave_map(int a);          // slot 16: off the map
    void own_set_cursors(CursorTable *values);  // slot 350: what's drawn with, as at first
    BYTE FUN_005541a0();                // slot 293: its +0x105
    void FUN_005541b0();                // slot 355: 0x7fff of slot 300's
    void put_at(const Position *position, const BYTE *angles);              // put there,
                                        // its speed its entry's
    void fly_to(const Position *position, const BYTE *angles);              // to go there
    int tick_down();                    // a tick down: whether it isn't there yet
    void rise();                        // to rise 0x1000, to 0x1f00 at most
    int FUN_005543f0();                 // a tick up: whether it isn't there yet
    void animate_landing(int way);      // a tick of its engine: 1 up, 0 on the ground,
                                        // -1 down

    // A tick of +0x68 (tick_down, 0x5543f0): 10 less, to 0
    __forceinline void fade()
    {
        BYTE value = cover;
        if (value > 0) {
            if (value > 10)
                cover = value - 10;
            else
                cover = 0;
        }
    }
    __forceinline void move(const Position &position) { move_to(&position, &heading); }
    __forceinline void set_frame(int animation, int frame)
    {
        if (frame < mesh->frames(animation))
            animation_frames[animation] = (BYTE)frame;
    }

    Position target_position;           // where it's going
    Angles target_angles;               // and its angles there
    BYTE unknown_fd[3];
    int speed;                          // its speed
    BYTE engine_flags;                  // its entry's value 0x80: bit 1 its engine turns
                                        // (+0x105), bit 2 its third animation runs with
                                        // it, and it flies forward as it rises
    BYTE engine_angle;                  // the turn of its engine
    BYTE unknown_106[2];
};

// One between buildings (0x11c bytes, kind 0x2040101): with money or an
// object for one
class MoneyTransport : public FlyingTransport {
public:
    static const Vftable vftable;

    MoneyTransport *construct();        // the constructor
    MoneyTransport *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_leave_map(int a);          // slot 16: off the map
    void own_release_all();             // slot 14
    void own_be_destroyed();            // slot 61
    void FUN_00556660(const Position *position, const BYTE *angles);        // slot 363: moved
    int own_tick(int a);                // slot 40: a tick
    void send_to_building(Building *building);      // sent to a building
    void FUN_00556d00(int ticks);       // to wait
    void FUN_00556d20(Building *building);          // made at a building, with its money
    void FUN_00556e60();                // off now

    int state;                          // its state: 1 and 4 down to the building, 6 and 7
                                        // on it, 2 and 5 up, 3 waiting, 8 as it's made, 9
                                        // and 10 its third animation instead of the flight
    int state_ticks;                    // the ticks left of 3, 6 and 7
    Building *destination_building;     // the building it's sent to, held
    int money;                          // the money it has
    PuffSource *puffs;                  // the puffs behind it, held
};

// One that comes with a building and puts it up (0x14c bytes, kind
// 0x1040101), up to two more like it with it
// The pool of the lights (src/pool.cpp)
extern "C" void *__stdcall FUN_00460b30(unsigned size);

class BuildingTransport : public FlyingTransport {
public:
    static const Vftable vftable;

    BuildingTransport *construct();     // the constructor
    BuildingTransport *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_release_all();             // slot 14
    int own_tick(int a);                // slot 40: a tick
    // Sent with a building's entry to stand at a tile, for a building or 0; the four are
    // its own values (0x42d920). How many went: 3 or 1, or 0 where it can't stand
    int FUN_00555b30(int x, int y, int direction, int entry, Building *from,
                     int a, int b, int c, int d);
    void own_be_destroyed();            // slot 61: destroyed: ordered again, the others off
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
        if (beam)
            beam->FUN_00417250();
        clear(beam, none);
    }

    // Moved to this one's height, as this one goes
    __forceinline void level_with(BuildingTransport *other)
    {
        if (other) {
            Position position(other->position.x, other->position.y,
                              this->position.z);
            other->move_to(&position, &other->heading);
        }
    }

    // Up again without it, at twice the speed
    __forceinline void go()
    {
        rise();
        speed = entry_values[0x7c / 4] * 2;
        state = 3;
    }

    // Its player told: whether the building stands
    __forceinline void told(int stands)
    {
        Building *from = transported_building;
        int entry = building_to_place->entry_id;
        player_part()->FUN_004ce330(stands, building_x, building_y, 0, building_heading, entry, from);
    }
    // Whether the one that was to be taken away is
    __forceinline void told_taken(int taken)
    {
        Building *from = transported_building;
        player_part()->FUN_004ce330(taken, building_x, building_y, 0, building_heading, -1, from);
    }

    // Whether it has the building it's to take away, still there
    __forceinline int has_load() { return transported_building && (transported_building->flags & 2); }

    // Its light made anew, on a building
    __forceinline void light_on(Building *const &building)
    {
        BuildingBeam *light = (BuildingBeam *)FUN_00460b30(sizeof(BuildingBeam));
        light = light ? light->construct() : 0;
        let_go(beam);
        beam = light;
        beam->make_from_entry(entry_values[0x88 / 4]);
        beam->FUN_00416e90(this, building);
    }

    // And the AI
    __forceinline void told_ai()
    {
        Building *from = transported_building;
        int entry = building_to_place->entry_id;
        player_part()->FUN_004cc8e0(building_x, building_y, 0, building_heading, entry, from);
    }

    // Off, with another, after a time, with a building to take away or 0
    __forceinline void leave(BuildingTransport *other, int ticks, Building *load,
                             CountedObject *const &none)
    {
        if (other)
            hold(first_helper, other);
        speed = entry_values[0x7c / 4] * 2;
        rise();
        has_order = 1;
        state = 3;
        height = ticks;
        hold(transported_building, load);
        clear(building_to_place, none);
    }

    int state;                          // its state: 1 down, 2 there, 3 off, 4 helping
                                        // another (0x5561f0)
    int order_kind;                     // whether it was ordered from a building: 1 to bring
                                        // it another, 2 to take it away
    int has_order;                      // 1 the one that has the building's order
    Building *transported_building;     // that building, held
    BuildingTransport *first_helper;    // the two others, held
    BuildingTransport *second_helper;
    BuildingBeam *beam;                 // its light, held
    Building *building_to_place;        // the building it puts up, held
    int is_near_ground;                 // whether that's near enough to the ground
    int height;                         // the height it stands at
    int building_x;                     // where that stands: its tile
    int building_y;
    int building_heading;               // and its heading
    int field_13c;                      // and four values for one of kind 0x1b (0x42d920)
    int field_140;
    int field_144;
    int field_148;
};

class Transport : public FlyingTransport {
public:
    static const Vftable vftable;

    Transport *construct();             // the constructor
    Transport *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_put_from_save();           // slot 291: on the map: its tile's bits
    void own_leave_map(int a);          // slot 16: off the map
    void own_release_all();             // slot 14
    void own_leave_level(Level *level);         // slot 15: a level going
    void own_be_destroyed();            // slot 61: destroyed, with its vehicles
    int own_give_command(UnitCommand *command);  // slot 346: a command given
    void FUN_005588d0(Position *position, int *heading);        // slot 330: where it is
    void come_down_to(Building *building);          // put at a building of kind 0x1d
    int FUN_005589d0();                 // whether it can take another vehicle on
    int FUN_00558a00();                 // its entry's values 0x8c and 0x90 apart
    void FUN_00558a20(Vehicle *vehicle); // one of its vehicles put down and
                                        // sent to +0x144
    int FUN_00558b70();                 // on its way (its slot 40 having returned 1)
    void carry_out_command(UnitCommand *command);   // the commands 0x111 (off, with its
                                        // vehicles) and 0x112 (to another level)

    void FUN_0055a0a0(PlayerPart *part);        // given to another part, its vehicles too
    void find_unloading_place();        // +0x144 found again: a building's beside it, or a
                                        // free tile
    int take_heights(int height);       // the bits of its tile's heights moved to a height:
                                        // 0 if it's taken
    int own_tick(int a);                // slot 40: a tick
    void own_add_script_commands(SelectionCommandArray *menu);  // slot 361: its commands added to a menu
    MenuCommand LS_0055cd60(int level);         // the command that sends it to a level
    int FUN_0055a150();                 // a tick down to its place: whether it isn't there yet
    int FUN_0055a2b0();                 // and up and away
    int FUN_0055a4a0(CountedObject **object);   // the next vehicle waiting for it, held:
                                        // whether there's one
    void move_aside();                  // to another tile, as others wait lower here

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
            animation_step = 1;
            animation_frames_left = to - from;
        } else {
            animation_step = -1;
            animation_frames_left = from - to;
        }
        set_frame(3, from);
    }
    // A frame of it
    __forceinline void step()
    {
        --animation_frames_left;
        set_frame(3, animation_step + animation_frames[3]);
    }
    // Its tile's bits under its lowest (+0x108) set, and cleared
    __forceinline void take_tile()
    {
        if (lowest_height_bit != -1) {
            highest_height_bit = lowest_height_bit - 1;
            if (highest_height_bit != -1) {
                for (int bit = highest_height_bit; bit >= 0; bit--) {
                    int y = position.tile_y();
                    int x = position.tile_x();
                    g_heights_taken[y][x] |= 1 << bit;
                }
            }
        }
    }
    __forceinline void leave_tile()
    {
        if (highest_height_bit != -1) {
            for (int bit = highest_height_bit; bit >= 0; bit--) {
                int y = position.tile_y();
                int x = position.tile_x();
                g_heights_taken[y][x] &= ~(1 << bit);
            }
            highest_height_bit = -1;
        }
        highest_height_bit = -1;
    }
    // Both of what it holds under it taken off
    __forceinline void take_off()
    {
        if (mounted_object(0))
            unmount_object(0);
        if (mounted_object(1))
            unmount_object(1);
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

    int lowest_height_bit;              // of its tile's bits in g_heights_taken, the lowest
                                        // that's set, up to 14; -1 none
    int highest_height_bit;             // the highest set, from 0; -1 none
    int transport_state;                // its state: 1 waiting in a level, 2 to 5 on its
                                        // way (carry_out_command, the commands 0x111 and 0x112)
    int state_ticks;                    // the ticks left of states 0 and 5
    int animation_frames_left;          // the frames its fourth animation has to run
    signed char animation_step;         // and which way: 1 or -1
    BYTE unknown_11d[3];
    int loading_step;                   // what it does in state 3: 0 and 1 its third animation
                                        // on and back, 2 full, 3 looking for a vehicle, 4 to
                                        // 6 taking it on; and in state 4: 7 to 10 one out
    UnitCommand *following_command;     // a command to follow then, held
    PlayerPart *destination_part;       // the part whose level it's going to (0x558cf0)
    VehicleArray carried_vehicles;      // its vehicles
    MapObject *carried_object;          // held
    Position unloading_place;           // where its vehicles go (Building::get_exit_target at a building)
    BYTE unknown_14a[2];
    int is_landed;                      // whether it's on the ground, on its tile
    int money;                          // the money it has, 5000 at most
};

#endif
