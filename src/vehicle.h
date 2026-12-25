// The vehicles: Vehicle, and the minelayer. The others that derive from
// Vehicle have headers of their own: builder.h, carrier.h, repair.h,
// transporter.h and vehicle731b44.h (the harvester). A vehicle has a
// destination and an angle to end at, a route to it and the step it's in, and
// what its script asks it for is an action from 2 to 12 (UnitAction, src/unit.h).
//
// Its code is in vehicle.cpp (made, saved, its actions and weapons),
// vehicletick.cpp (a tick), vehiclenext.cpp (the next step chosen),
// vehiclemove.cpp (a tick of the step), vehicleway.cpp and vehicleflight.cpp
// (which way to go, on the ground and in the air), vehicleroom.cpp (making
// room for others), vehicleair.cpp (its height and its place put right) and
// vehiclegone.cpp (taken off the map).
#ifndef E2150_VEHICLE_H
#define E2150_VEHICLE_H

#include "unit.h"
#include "array.h"
#include "region.h"
#include "unitvalues.h"
#include "objectflags.h"

class Building;
class Weapon;

// The eight ways out of a tile, by number: the step in x and y, the angle
struct TileWay {
    signed char dx;
    signed char dy;
    BYTE angle;
};
extern "C" const TileWay g_tile_ways[8];
extern "C" const BYTE g_opposite_ways[8];       // the ways back, by way

// A tile one step on, by the way's number
static __forceinline void step(int &x, int &y, int way)
{
    if (g_tile_ways[way].dx > 0)
        ++x;
    if (g_tile_ways[way].dx < 0)
        --x;
    if (g_tile_ways[way].dy > 0)
        ++y;
    if (g_tile_ways[way].dy < 0)
        --y;
}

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

// What stands on a tile, in a layer
static __forceinline int occupant(int x, int y, int layer)
{
    return g_tiles[y][x] >> (layer * 3 + 12) & 7;
}

static __forceinline void set_occupant(int x, int y, int layer, DWORD what)
{
    g_tiles[y][x] = g_tiles[y][x] & ~(7 << (layer * 3 + 12)) | what << (layer * 3 + 12);
}

// The kind of ground of a tile (0 to 15): in the tunnels, 0 where there's one
// and 15 where there isn't
static inline int ground(DWORD cell, int layer)
{
    return layer ? (cell >> (layer + 18) & 1 ? 0 : 15) : cell & 15;
}

// A route's flags, below its number of steps (the top 5 bits)
const unsigned __int64 ROUTE_ENDS = (unsigned __int64)0x2000000 << 32;      // that's all of it
const unsigned __int64 ROUTE_REGIONS = (unsigned __int64)0x4000000 << 32;   // into another region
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

// Which of a vehicle's speeds a kind of ground takes: 0xff for none
extern "C" const BYTE g_speed_by_ground[16];

// The kinds of ground a vehicle can stand on, by bit: on wheels and tracks,
// and afloat
extern "C" int g_ground_kinds_to_stand;
extern "C" WORD g_water_kinds;

// By tile: the heights that are taken in the air, a bit each of 15
extern "C" WORD g_heights_taken[256][256];

// By tile: the height the terrain has there
extern "C" WORD g_height_halves[256][256];

// A tile's number in g_tile_nibbles (src/array.h)
static __forceinline int top_half(int x, int y)
{
    return g_tile_nibbles[y][x / 2] >> (BYTE)(x % 2 ? 0 : 4) & 15;
}

// What the search for a route (find_route) is given: a unit's speeds, by the
// kinds of ground, each as it is and three times (UnitList::send_to_places fills them in; not
// known by name)
struct RouteSpeeds {
    WORD field_0;
    WORD field_2;
    WORD field_4;                       // three times field_0
    WORD field_6;                       // three times field_2
    WORD field_8;
    WORD field_a;                       // field_0 again
    WORD field_c;
    WORD field_e;                       // field_2 again
    WORD field_10;
    WORD field_12;
    WORD field_14;                      // three times field_10
    WORD field_16;
    WORD field_18;
    WORD field_1a;
    WORD field_1c;
    WORD field_1e;
};

// The route from a tile to another: the number of steps in its top 5 bits,
// the ways from the lowest, 3 bits each. kind: its lowest bit is the regions'
// (g_region_numbers); UnitList::send_to_places gives 0, 1 or 2. (Not decompiled.)
extern "C" unsigned __int64 __stdcall find_route(int x, int y, int layer, int to_x, int to_y,
                                                 int to_layer, int kind,
                                                 const RouteSpeeds *speeds, const WORD *limits,
                                                 RegionArray *regions);

// The places of a vehicle's mesh where its effects are made, each with the one
// after it: replace_effects takes the two
enum EffectPlace {
    DUST_PLACE = 0x26,
    SMOKE_PLACE = 0x28,                 // what VALUE_MOVING_EFFECT names
    WAKE_PLACE = 0x2a,
    NO_PLACE = 0x31                     // the first: at its middle; the second: no second one
};

// A vehicle. (Its virtual functions are as tools/vtable.py writes them,
// 00732688 0073619c.)
class Vehicle : public ScriptedUnit {
public:
    virtual void FUN_004b32c0(Position *position, BYTE *facing, PlayerPart *part);
    virtual void LS_004b3bc0(Position *position, BYTE *facing);         // put at a position
                                        // in the air
    virtual int FUN_004b2d20(const Position *position);

    // Its own of what the base has
    int own_make_from_entry(int entry);  // made from a parameter entry
    void own_release_held();            // the base's
    void own_leave_map(int a);          // 16
    void own_release_all();             // let go of by a level
    void own_leave_level(Level *level);
    int FUN_004a5f90(int x, int y, int z, int facing);  // taken off its tile, put on another
    int FUN_004a92a0();                 // whether it flies
    int own_is_flier_down();            // whether it flies, and is down
    void own_move_to_point(int x, int y, int z); // what its script asks for,
    void own_move_to_exact_point(int x, int y, int z); // each an action: 2 to 8
    void own_land_at_point(int x, int y, int z);
    void own_land_at_exact_point(int x, int y, int z);
    void own_fly_to_point(int x, int y, int z);
    void own_fly_to_exact_point(int x, int y, int z);
    void own_move_one_step_towards(int x, int y, int z);
    void own_move_steps_towards(int x, int y, int z, int e);
    void FUN_004b5ca0(CActive *object);         // 105, MoveToObject
    void own_move_to_object(CountedObject *object);
    void own_stop_moving();             // actions 10, 11, 9
    void own_land();                    // and 12
    void own_turn_to_angle(int e);
    void own_enter_supply_building();
    int own_is_moving();                // FLAG_MOVING
    int own_is_entering_building();     // in states 4 or 6
    int own_next_tile_x();              // where it is, or steps to: found and
    int own_next_tile_y();              // x returned, then y, the layer and the angle kept
    int own_next_tile_layer();
    int own_next_tile_angle();
    void own_change_light_mode(int a);  // 0 to 2
    int own_can_stand_on_tile(int x, int y, int z);  // whether it can stand on a tile
    void own_ask_for_supply();          // 118
    int own_weapon_count();             // how many weapons it has
    int own_firing_kind_of_weapon(int weapon);  // its weapons, by number; those that
    int own_range_of_weapon(int weapon);  // do something take -1 for all of them
    int FUN_004b6470(int weapon);
    void own_fire_weapon_at_object(int weapon, CountedObject *object, int a);
    void own_fire_weapon_at_tile(int weapon, int x, int y, int z, int a);
    int own_check_shot_at_object(int weapon, CountedObject *object);
    int own_check_shot_at_tile(int weapon, int x, int y, int z);
    void own_set_weapon_seeks_targets(int weapon, int a);
    void own_clear_weapon_target(int weapon);
    int own_weapon_waits_for_ammunition(int weapon);
    int FUN_004b69e0(int weapon);
    int FUN_004b6aa0();                 // whether a mount of the kind 0x802 has
    int FUN_004b6b30();                 // the bit 0, 1, 2 or 3
    int FUN_004b6bc0();
    int FUN_004b6c50();
    void FUN_004b6d10();                // the last that shot at it forgotten
    void own_set_followed(CountedObject *object);
    void own_say_by_number(int a);      // one of seven messages, 0 to 6
    int own_direction_to_object(MapObject *object);  // the angle to an object
    int own_direction_to_tile(int x, int y, int z);  // and to a tile
    int own_weapon_direction_to_object(int weapon, CountedObject *object);  // 141 to 143
    int own_weapon_direction_to_tile(int weapon, int x, int y, int z);
    int FUN_004b72c0(int weapon);
    void own_set_makes_room(int on);    // FLAG_STAYS_BY_ORDER cleared, or set
    int own_makes_room();               // whether neither of FLAGS_STAYS is set
    int own_find_supply_place();        // where the building of kind 8 it finds
    int own_supply_place_x();           // is, or where it is itself
    int own_supply_place_y();
    int own_supply_place_layer();
    int own_supply_exit_x();            // the same of the one it stands in
    int own_supply_exit_y();
    int own_supply_exit_layer();
    int own_is_in_supply_building();    // whether that one works
    int own_is_supply_building_at(int x, int y, int z);  // the same of the one at a tile
    BYTE FUN_004b50b0();                // field_179
    void own_get_target_point(Position *out);  // its position, by top_height higher
    int FUN_004b58d0();                 // its height with twice that
    void own_show_on_tiles(int a);      // 318
    void FUN_004b2de0(Position *position, BYTE *facing, int down); // put at a point
    void FUN_004b3290(CountedObject *building, int in); // 329
    void FUN_004b2c90(Position *position, BYTE *facing);        // the middle of the
                                        // tile it's in, or steps to
    void FUN_004b7b80();                // its script's events 0 to 5
    void FUN_004b7b90(CountedObject *weapon);
    void FUN_004b7bb0(CountedObject *weapon);
    int FUN_004b7bd0(CountedObject *weapon, CountedObject *target);      // 1 if the script keeps it from shooting
    void FUN_004b7c00(CountedObject *weapon, int a);
    void FUN_004b7c30(int a);
    void own_fill_weapon(MapObject *weapon);    // 343
    void own_set_cursors(class CursorTable *cursors); // what a click on each kind of thing does
    void FUN_004a7db0();                // 355
    int own_tick_fall();                // a tick of its fall, 1 if it isn't falling; the
                                        // first game's is empty
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped, as its script is
    void own_set_done(int on);          // FLAG_STAYS_FOR_ACTION cleared, or set

    // Its other functions
    int own_is_on_ground();             // whether it's on the ground
    int LS_004b7150();                  // MOVES_CAN_BE_CARRIED
    int LS_004b78e0(int weapon);        // whether a weapon has bit 0x100 of field_72,
                                        // or any of them for -1
    CountedObject *own_get_last_shooter();
    int own_found_object_x();           // x, y and the layer of what
    int own_found_object_y();           // native_find_nearest_artefact found last
    int own_found_object_layer();
    // A place to go to from x, y within as many steps: how many it takes, 0x7fffffff if
    // there's none; the way it goes first left in x and y
    int FUN_004b4c30(int left, __int64 ways, int *x, int *y, int strict);
    int LS_004b2800();                  // whether it can start at once
    void LS_004b2930(int x, int y, int size);   // the heights its route has taken, from a tile
                                        // on, given back, and no more of it left than two steps
    void LS_004b4030();                 // its rotor turning at full speed at once
    void LS_004b4050();                 // and a tick of it
    void FUN_004b2fc0(CActive *building, const Position *position);
                                        // sent on to a position, if it was sent to the building
                                        // or to one of those with it
    static const Vftable vftable;
    Vehicle *construct();               // the constructor
    void destruct();                    // the destructor
    Vehicle *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read, written
    int own_write(Stream *stream);
    void own_put_from_save();
    __forceinline void take_route(int x, int y);
    __forceinline int cut_route();
    int own_carry_out_action();         // a tick of its action
    __forceinline int shares_air();
    __forceinline void drop();
    void FUN_004a8a40();                // actions 2 to 12 taken up
    void turn_in_place(BYTE angle, WORD height);    // turned to an angle where it is
    void FUN_004a9070(BYTE angle);
    int tick_move();                    // a tick of its move: whether it still moves
    void FUN_004a9150();                // FLAG_KEEPS_HEIGHT cleared
    int FUN_004a9330();                 // on the ground: a tick of the step, 0 as it ends; and
    int begin_next_step();              // the next one begun, 0 if it takes no time
    int move_on_in_air();               // the same in the air (GOES_IN_AIR and GOES_IN_AIR_4)
    int FUN_004ad420();
    int FUN_004b1e30();                 // and for GOES_IN_AIR_5: a tick, and no next one
    // Where it's to go: -1 for where it is, an angle to end at (0xff none), how
    // many steps at most (-1 as many as it takes). flags: 2, 4 and 8 for
    // DESTINATION_GIVES_WAY, _NEAR_ENOUGH and _CAN_CHANGE; 1 isn't asked for again
    void set_destination(int x, int y, int z, BYTE angle, BYTE flags, int steps);
    void FUN_004b29a0(int *x, int *y, int *z, BYTE *angle);     // the destination made the
                                        // tile it's in, or steps to
    int FUN_004b2a90(int *x, int *y, int *z, BYTE *angle);  // that tile
    int FUN_004b2c10(int x, int y, int z);  // whether it steps to that one
    int FUN_004b5210(int index);        // whether a place in its route is taken up
    Weapon *weapon(int index);                  // a weapon, by number
    int number_for_script(CountedObject *weapon);  // and its number
    CountedObject *get_followed_object();
    int own_put_at_tile(int x, int y, int z, BYTE facing, int flags);  // put on a tile
    void own_set_footprint_tiles(int kind, int x, int y, int layer, int height);  // what
                                        // stands on a tile (3 bits), and how high it is
    WORD speed_on_ground(int ground, int x, int y, int layer); // its speed on a kind of ground
    void leave_track_on(int ground, int x, int y, int layer); // a mark left on kinds 1 and 3
    void occupy_heights(int on, int x, int y, int from, int to, int size);  // heights at a
                                        // tile taken or given back
    WORD FUN_004b23e0(WORD heights, WORD taken, BYTE *flags, int size);     // the heights a
    WORD reachable_heights(WORD heights, WORD taken, int up, int size, int climb);  // vehicle can
    WORD FUN_004b26f0(WORD from, WORD through, WORD to);                    // go to
    int hover_over_tile(int x, int y, int *height);  // flying on the spot: 8 or an error, or
                                        // how far to go up or down, over a tile
    int next_way(int x, int y, int layer, int next);        // the way to go on from a tile:
                                        // 0 to 7; negative, ticks to wait; IS_THERE, LOOK_AGAIN
    int next_way_in_air(int x, int y, int *height, int *after, int next);  // the same in the air,
                                        // with the height to fly at there and after
    // One in the way at a tile told to make room (way 8: the one below, 9: above): 0 or
    // more, negated, the ticks till it has; the route it mustn't get in the way of
    int ask_for_room(int x, int y, int layer, int way, int steps, unsigned __int64 route);
    // How soon it could itself, and by which way (waited_way), those in its own way included; -1
    // if it can't
    __forceinline int stands_at(int x, int y);
    __forceinline void leave_route(int x, int y, int size);
    int ticks_to_make_room(int steps, unsigned __int64 route, int up);
    int make_room(int ticks, int way);      // and it does
    int ticks_of_steps(int count, int *ways); // the ticks till it's free to go, and those that the
                                        // steps after take
    // Whether it's between two steps, and free to begin one
    int is_free()
    {
        return step_x == 0 && step_y == 0 && step_turn == 0 && step_frames == 0
            && !(flags & FLAG_NEXT_TILE_TAKEN);
    }
    // The same for one that flies
    int is_free_in_air()
    {
        return step_x == 0 && step_y == 0
            && (step_turn == 0 || (entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_ANY_WAY)
            && (step_frames == 0 || (entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR)
            && step_z == 0 && curve_points == 0;
    }
    // A step along a curve: where it is after a part of it
    void follow_curve();
    __forceinline void roll_on(int before);
    __forceinline void drop_waiting();
    // A pair of effects ended, and others of an entry (-1 none) made instead at two
    // places of its mesh; whether their puffs go along with it, and whether they turn with it
    void replace_effects(CountedObject **slots, int entry, int first, int second,
                         int puffs_go_along, int turns);

    // Its tile
    int tile_x() { return high_byte(position.x); }
    int tile_y() { return high_byte(position.y); }
    int layer() { return position.z >> 13; }
    // Whether it flies and is down: not moving, and no route
    int is_down()
    {
        return flies() && !IsMoving() && !route;
    }

    BYTE destination_x;                 // the destination: x, y in tiles
    BYTE destination_y;
    WORD destination_flags;             // DESTINATION_...
    WORD destination_height;            // the height to end at (turn_in_place)
    BYTE unknown_122[0x128 - 0x122];
    __int64 way;                        // the way it goes: its low 3 bits a g_tile_ways's
    __int64 kept_way;
    unsigned __int64 route;             // the route: how much of it is left
    RegionArray route_regions;
    BYTE routed_x;
    BYTE routed_y;
    WORD field_156;
    WORD field_158;
    BYTE waited_way;
    WORD way_wait_ticks;
    WORD step_ticks;
    WORD step_ticks_left;               // the ticks left of its step's step_ticks, so 1 is the
                                        // last (set_destination); while it falls, how fast
    WORD step_end_x;                    // where the step ends: x, y, and the height in its
    WORD step_end_y;                    // layer
    WORD step_end_z;
    signed char step_curve;             // g_step_curves' value; -1 none, -2 straight
    BYTE step_end_heading;              // the angle it ends at
    BYTE curve_end_point;               // the point of the curve it ends at, and
    BYTE step_end_frame;
    WORD step_x;                        // how far the step goes, signed: what is still left
    WORD step_y;                        // to go is in proportion to step_ticks_left
    WORD step_z;
    BYTE step_turn;
    BYTE curve_points;                  // how many it goes through
    BYTE step_frames;
    signed char step_roll;              // its roll as it turns
    BYTE step_end_tilt;
    BYTE step_tilt;
    BYTE wheel_frame;                   // how fast its rotor turns, times six (MOVES_WITH_ROTOR)
    BYTE field_179;                     // the angle of its rotor
    CountedObject *moving_effects[2];   // what it leaves behind it as it moves, and what its
                                        // tile's ground does (replace_effects)
    CountedObject *ground_effects[2];
    short top_height;                   // how high its top is, a mount's with it
    signed char state_wait_ticks;       // ticks to wait in state 6
    int field_190;
    MapObject *followed_object;         // held (set_followed)
};

// The states of a minelayer's action, after every vehicle's
enum MineLayerState {
    MINELAYER_COMES_DOWN = 8,           // one that flies, before it lays
    MINELAYER_ENDS_ITS_MOVE = 9,        // told to stop on its way down: that, and no more
    MINELAYER_LOWERS = 10,              // its mesh's frames down to the ground,
    MINELAYER_LAYS = 11,
    MINELAYER_RAISES = 12               // and up again
};

// A minelayer: it lays its ammunition on the ground, a Mine each time
// (src/minelayer.cpp), where it's told to or over a whole area, tile by tile
class MineLayer : public Vehicle {
public:
    static const Vftable vftable;

    MineLayer *construct();             // the constructor
    // Its own of what the base has
    MineLayer *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_make_from_entry(int entry);  // made from a parameter entry
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    int own_carry_out_action();         // a tick of its action
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped, as its script is
    int own_tick_fall();                // every 12th time, it looks around it
    void FUN_00532ca0();                // what's laid around it seen by its players
    WORD FUN_00533da0();                // its ammunition with its weapons',
    WORD FUN_00533dc0();                // and the most
    void own_start_laying();            // told to lay, whether it lays,
    int own_is_laying();                // whether it has any to, and how many
    int own_has_mines();
    int own_mines_left();
    int own_can_lay_mine_at(int x, int y, int z);  // whether it can lay at a tile
    int FUN_00534460(int x, int y, int z, int to_x, int to_y, int to_z);    // an
    int FUN_00534520(int x, int y, int z, int to_x, int to_y, int to_z);    // area to cover, in
    int FUN_005345e0(int x, int y, int z, int to_x, int to_y, int to_z);    // the ways 1 to 3
    int own_lay_along_line(int x, int y, int z, int to_x, int to_y, int to_z);  // a line
    int own_add_tile_to_lay(int x, int y, int z);  // one more tile
    void own_clear_tiles_to_lay();      // nothing left to do
    int own_has_tiles_to_lay();         // whether there is something
    int own_next_laying_x();            // the tile to lay at next
    int own_next_laying_y();
    int own_next_laying_layer();
    int own_find_next_laying_tile();    // on to the one after
    int own_is_laying_area();           // in the ways 1 to 3, 1, 2, 3 and 4
    int FUN_005350f0();
    int FUN_00535120();
    int FUN_00535150();
    int own_is_laying_tiles();

    // Its other functions
    void FUN_005327a0();                // action 13 taken up: it starts to lay
    void FUN_005329e0();                // what's laid in front of it hit
    int FUN_00532f50(WORD x, WORD y, WORD z, WORD to_x, WORD to_y, WORD to_z, int way);
                                        // an area set, and its first tile found
    int FUN_00533200();                 // the next tile: 1, row by row
    int FUN_00533480();                 // 2, every other one of each row
    int FUN_00533880();                 // 3, by chance, at most four on
    int FUN_00533b50();                 // 4, the next in the list
    int can_lay_at(int x, int y, int z);    // whether it can lay at a tile
    void add_ammunition(int id, int count);  // ammunition put in; the entry isn't used
    int FUN_00533e00(PositionArray *points);    // the list copied out, in the way 4
    int FUN_00534050(Position *point);          // the next tile, in the way 4
    int FUN_005340a0(Position *point, int *direction); // and in the others
    void FUN_00534100();                // two effects, at two places of its mesh

    // The mesh's third animation back from the tile, frame by frame
    __forceinline void raise()
    {
        if (entry_values[VALUE_FRAME_RAISED] > entry_values[VALUE_FRAME_RAISING]) {
            animation_step = 1;
            animation_frames_left = entry_values[VALUE_FRAME_RAISED] - animation_frames[2];
        } else {
            animation_step = -1;
            animation_frames_left = animation_frames[2] - entry_values[VALUE_FRAME_RAISED];
        }
    }

    int ammunition;                     // its mines; VALUE_MOST_MINES at most
    int laying_order;                   // the way it goes from tile to tile (1 to 3 over an
                                        // area, 4 a list), 0 none
    int ticks_to_look_around;           // how many times until it looks around it
    int animation_frames_left;          // how many frames are left, and which way they go
    int animation_step;
    Position area_least;                // the area, in tiles: its least and its greatest x
    Position area_most;                 // and y
    Position next_tile;                 // the tile to lay at next
    BYTE laying_way;                    // which way it goes on: along the rows from the left
                                        // (0, 1) or the right (2, 3), or along the columns
                                        // from the top (4, 5) or the bottom (6, 7); on down
                                        // or up, or to the right or the left
    PositionArray tile_list;            // the list
};

// The heights its route has taken, from a tile, but for the first
__forceinline void Vehicle::leave_route(int x, int y, int size)
{
    int left = 8;
    int ways = 0;
    unsigned __int64 route = this->route >> 8;
    while (route) {
        step(x, y, (int)((unsigned __int64)way >> ways) & 7);
        occupy_heights(0, x, y, ((int)route & 15) - 1, ((int)(this->route >> (left + 4)) & 15) - 1,
                       size);
        ways += 3;
        left += 8;
        route = this->route >> left;
    }
    this->route &= 0xff;
}

#endif
