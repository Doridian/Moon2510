// The vehicles: Vehicle and the six classes deriving from it
// (0x43a0d0, 0x459380, 0x498c60, 0x52e880, 0x531f70 and 0x54c4f0 make
// them). A vehicle has a destination and an angle to end at, a route to it
// and the step it's in, and what its script asks it for is an action from 2
// to 12 (UnitAction, src/unit.h).
#ifndef E2150_VEHICLE_H
#define E2150_VEHICLE_H

#include "unit.h"
#include "array.h"
#include "region.h"

class Building;
class Weapon;

// The eight ways out of a tile, by number: the step in x and y, the angle
struct TileWay {
    signed char dx;
    signed char dy;
    BYTE angle;
};
extern "C" const TileWay g_tile_ways[8];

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

// A vehicle (0x198 bytes; constructor 0x4a59b0). The slots are written by
// tools/vtable.py (00732688 0073619c).
class Vehicle : public ScriptedUnit {
public:
    virtual void FUN_004b32c0(Position *position, BYTE *facing, PlayerPart *part);
    virtual void LS_004b3bc0(Position *position, BYTE *facing);         // put at a position
                                        // in the air
    virtual int FUN_004b2d20(const Position *position);

    // Its own functions in the base's slots
    int own_make_from_entry(int entry);  // 6: made from a parameter entry
    void own_release_held();            // 5: the base's
    void own_leave_map(int a);          // 16
    void own_release_all();             // 14 and 15: let go of by a level
    void own_leave_level(Level *level);
    int FUN_004a5f90(int x, int y, int z, int facing);  // 290: off its tile, put at another
    int FUN_004a92a0();                 // 45: whether it flies
    int own_is_flier_down();            // 46: whether it flies, and is down
    void own_move_to_point(int x, int y, int z); // 97 to 104: sent to a point by an action, 2
    void own_move_to_exact_point(int x, int y, int z); // (MoveToPoint) to 8
    void own_land_at_point(int x, int y, int z);
    void own_land_at_exact_point(int x, int y, int z);
    void own_fly_to_point(int x, int y, int z);
    void own_fly_to_exact_point(int x, int y, int z);
    void own_move_one_step_towards(int x, int y, int z);
    void own_move_steps_towards(int x, int y, int z, int e);
    void FUN_004b5ca0(CActive *object);         // 105, MoveToObject
    void own_move_to_object(CountedObject *object);  // Lost Souls' in that slot (111 there)
    void own_stop_moving();             // 106 to 109, StopMoving first: actions 10, 11, 9
    void own_land();                    // and 12
    void own_turn_to_angle(int e);
    void own_enter_supply_building();
    int own_is_moving();                // 110, IsMoving: bit 0x1000 of +4
    int own_is_entering_building();     // 111: in states 4 or 6
    int own_next_tile_x();              // 112 to 115: where it is, or steps to: found and
    int own_next_tile_y();              // x returned, then y, the layer and the angle kept
    int own_next_tile_layer();
    int own_next_tile_angle();
    void own_change_light_mode(int a);  // 116: 0 to 2
    int own_can_stand_on_tile(int x, int y, int z);  // 117: whether it can stand on a tile
    void own_ask_for_supply();          // 118
    int own_weapon_count();             // 119: how many weapons it has
    int own_firing_kind_of_weapon(int weapon);  // 120 to 130: its weapons, by number; those that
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
    int FUN_004b6aa0();                 // 131 to 134: whether a mount of the kind 0x802 has
    int FUN_004b6b30();                 // the bit 0, 1, 2 or 3
    int FUN_004b6bc0();
    int FUN_004b6c50();
    void FUN_004b6d10();                // 136: +0xd0 let go of
    void own_set_followed(CountedObject *object);  // 137: +0x194 set
    void own_say_by_number(int a);      // 138: 0 to 6, on to slot 358
    int own_direction_to_object(MapObject *object);  // 139: the angle to an object
    int own_direction_to_tile(int x, int y, int z);  // 140: and to a tile
    int own_weapon_direction_to_object(int weapon, CountedObject *object);  // 141 to 143
    int own_weapon_direction_to_tile(int weapon, int x, int y, int z);
    int FUN_004b72c0(int weapon);
    void own_set_makes_room(int on);    // 146: bit 0x1000000 of +4 cleared or set
    int own_makes_room();               // 147: neither it nor the bit 0x800000
    int own_find_supply_place();        // 148 to 151: where the building of kind 8 it finds
    int own_supply_place_x();           // is, or where it is itself
    int own_supply_place_y();
    int own_supply_place_layer();
    int own_supply_exit_x();            // 152 to 154: the same of the one it stands in
    int own_supply_exit_y();
    int own_supply_exit_layer();
    int own_is_in_supply_building();    // 155: whether that one's +0x114 is set
    int own_is_supply_building_at(int x, int y, int z);  // 156: the same of the one at a tile
    BYTE FUN_004b50b0();                // 293: +0x179
    void own_get_target_point(Position *out);  // 22: its position, by +0x18c higher
    int FUN_004b58d0();                 // 317: its height with twice that
    void own_show_on_tiles(int a);      // 318
    void FUN_004b2de0(Position *position, BYTE *facing, int down); // 327: put at a point
    void FUN_004b3290(CountedObject *building, int in); // 329
    void FUN_004b2c90(Position *position, BYTE *facing);        // 336: the middle of the
                                        // tile it's in, or steps to
    void FUN_004b7b80();                // 337 to 342: its script's events 0 to 5
    void FUN_004b7b90(CountedObject *weapon);
    void FUN_004b7bb0(CountedObject *weapon);
    int FUN_004b7bd0(CountedObject *weapon, CountedObject *target);      // 1 if the script keeps it from shooting
    void FUN_004b7c00(CountedObject *weapon, int a);
    void FUN_004b7c30(int a);
    void own_fill_weapon(MapObject *weapon);    // 343
    void own_set_cursors(class CursorTable *cursors); // 350: what a click on each kind of thing does
    void FUN_004a7db0();                // 355
    int own_tick_fall();                // 363: a tick of its fall, 1 if it isn't falling; the
                                        // first game's is empty
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    void own_take_up_action();          // 365: the action asked for taken up
    void own_stop_action();             // 366: stopped, as its script is
    void own_set_done(int on);          // 367: bit 0x800000 of +4 cleared or set

    // Its other functions
    int own_is_on_ground();             // LS 124: whether it's on the ground
    int LS_004b7150();                  // LS 126: bit 8 of its values' +0x98
    int LS_004b78e0(int weapon);        // LS 139: whether a weapon has bit 0x100 of +0x72,
                                        // or any of them for -1
    CountedObject *own_get_last_shooter();  // 135: +0xd0
    int own_found_object_x();           // LS 155 to 157: x, y and the layer of what
    int own_found_object_y();           // native_find_nearest_artefact found last
    int own_found_object_layer();
    // A place to go to from x, y within as many steps: how many it takes, 0x7fffffff if
    // there's none; the way it goes first left in x and y
    int FUN_004b4c30(int left, __int64 ways, int *x, int *y, int strict);
    int LS_004b2800();                  // whether it can start at once (+0x160)
    void LS_004b2930(int x, int y, int size);   // the heights its route has taken, from a tile
                                        // on, given back, and no more of it left than two steps
    void LS_004b4030();                 // the kind 2: its rotor turning at once
    void LS_004b4050();                 // and a tick of it
    void FUN_004b2fc0(CActive *building, const Position *position);
                                        // sent on to a position, if it was sent to the building
                                        // or to one of those with it
    static const Vftable vftable;
    Vehicle *construct();               // the constructor
    void destruct();                    // the destructor
    Vehicle *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slots 1 and 2: read, written
    int own_write(Stream *stream);
    void own_put_from_save();           // slot 322
    __forceinline void take_route(int x, int y);
    __forceinline int cut_route();
    int own_carry_out_action();         // slot 364: a tick of its action
    __forceinline int shares_air();
    __forceinline void drop();
    void FUN_004a8a40();                // actions 2 to 12 taken up
    void turn_in_place(BYTE angle, WORD height);    // turned to an angle where it is
    void FUN_004a9070(BYTE angle);
    int tick_move();                    // a tick of its move: whether it still moves
    void FUN_004a9150();                // the bit 0x200000 of +4 cleared
    int FUN_004a9330();                 // on the ground: a tick of the step, and the next
    int begin_next_step();              // whether there's one
    int move_on_in_air();               // the kinds 0x18 and 0x20: the same
    int FUN_004ad420();
    int FUN_004b1e30();                 // the kind 0x28: both
    void set_destination(int x, int y, int z, BYTE angle, BYTE flags, int speed);
                                        // the destination set
    void FUN_004b29a0(int *x, int *y, int *z, BYTE *angle);     // the destination made the
                                        // tile it's in, or steps to
    int FUN_004b2a90(int *x, int *y, int *z, BYTE *angle);  // that tile
    int FUN_004b2c10(int x, int y, int z);  // whether it steps to that one
    int FUN_004b5210(int index);        // whether a place in its route is taken up
    Weapon *weapon(int index);                  // a weapon, by number
    int number_for_script(CountedObject *weapon);  // and its number
    CountedObject *get_followed_object();  // its +0x194
    int own_put_at_tile(int x, int y, int z, BYTE facing, int flags);  // slot 13: put on a tile
    void own_set_footprint_tiles(int kind, int x, int y, int layer, int height);  // slot 326: what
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
                                        // 0 to 7; negative, ticks to wait, or 0x80000000
                                        // there, 0x80000001 can't
    int next_way_in_air(int x, int y, int *height, int *after, int next);  // the same in the air,
                                        // with the height to fly at there and after
    // One in the way at a tile told to make room (way 8: the one below, 9: above): 0 or
    // more, negated, the ticks till it has; the route it mustn't get in the way of
    int ask_for_room(int x, int y, int layer, int way, int steps, unsigned __int64 route);
    // How soon it could itself, and by which way (+0x15a), those in its own way included; -1
    // if it can't
    __forceinline int stands_at(int x, int y);
    __forceinline void leave_route(int x, int y, int size);
    int ticks_to_make_room(int steps, unsigned __int64 route, int up);
    int make_room(int ticks, int way);      // and it does
    int ticks_of_steps(int count, int *ways); // the ticks till it's free to go, and those that the
                                        // steps after take
    // Whether nothing on it has to be folded or put back before it goes
    int is_free()
    {
        return step_x == 0 && step_y == 0 && step_turn == 0 && step_frames == 0
            && !(flags & 0x2000);
    }
    // The same for one that flies, where some kinds' don't matter
    int is_free_in_air()
    {
        return step_x == 0 && step_y == 0 && (step_turn == 0 || (entry_values[38] & 7) == 3)
            && (step_frames == 0 || (entry_values[38] & 7) == 2) && step_z == 0 && curve_points == 0;
    }
    // A step along a curve: where it is after a part of it
    void follow_curve();
    __forceinline void roll_on(int before);
    __forceinline void drop_waiting();
    void replace_effects(CountedObject **slot, int a, int b, int c, int d, int e);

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
    WORD destination_flags;             // bits 0 and 1 its layer (a flying one's height), 2
                                        // and 3 and 8 and 9 set_destination's flags, 4 to 7 the
                                        // angle to end at (its high bits; 0xf none), 11 no
                                        // speed given, 12 to 15 the speed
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
    WORD step_ticks_left;               // the ticks left of its step (+0x15e in all), so 1 is the
                                        // last (set_destination); while it falls, how fast
    WORD step_end_x;                    // the position it was put at: x, y, and the height
    WORD step_end_y;                    // in its layer
    WORD step_end_z;
    signed char step_curve;             // -1: none
    BYTE step_end_heading;              // the angle it was put at
    BYTE curve_end_point;
    BYTE step_end_frame;
    WORD step_x;
    WORD step_y;
    WORD step_z;
    BYTE step_turn;
    BYTE curve_points;
    BYTE step_frames;
    signed char step_roll;              // its roll (+0x30) as it turns
    BYTE step_end_tilt;
    BYTE step_tilt;
    BYTE wheel_frame;
    BYTE field_179;
    CountedObject *moving_effects[2];   // objects that go with it (replace_effects sets them)
    CountedObject *ground_effects[2];
    short top_height;                   // how high its top is, a mount's with it
    signed char state_wait_ticks;       // ticks to wait in state 6
    int field_190;
    MapObject *followed_object;         // an object, held (slot 137)
};

// A vehicle of the kind 0x8c00101 (0x1d8 bytes; constructor 0x531f70): it
// lays its ammunition on the ground, an object of the kind 0x801 each time
// (src/minelayer.cpp), where it's told to or over a whole area, tile by tile
class MineLayer : public Vehicle {
public:
    static const Vftable vftable;

    MineLayer *construct();             // the constructor
    // Its own functions in the base's slots
    MineLayer *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_make_from_entry(int entry);  // 6: made from a parameter entry
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer
    int own_carry_out_action();         // 364: a tick of its action
    void own_take_up_action();          // 365: the action asked for taken up
    void own_stop_action();             // 366: stopped, as its script is
    int own_tick_fall();                // 363: every 12th time, it looks around it
    void FUN_00532ca0();                // 354: what's laid around it seen by its players
    WORD FUN_00533da0();                // 58 and 59: its ammunition with its weapons',
    WORD FUN_00533dc0();                // and the most
    void own_start_laying();            // 157 to 160: told to lay, whether it lays,
    int own_is_laying();                // whether it has any to, and how many
    int own_has_mines();
    int own_mines_left();
    int own_can_lay_mine_at(int x, int y, int z);  // 161: whether it can lay at a tile
    int FUN_00534460(int x, int y, int z, int to_x, int to_y, int to_z);    // 162 to 164: an
    int FUN_00534520(int x, int y, int z, int to_x, int to_y, int to_z);    // area to cover, in
    int FUN_005345e0(int x, int y, int z, int to_x, int to_y, int to_z);    // the ways 1 to 3
    int own_lay_along_line(int x, int y, int z, int to_x, int to_y, int to_z);  // 165: a line
    int own_add_tile_to_lay(int x, int y, int z);  // 166: one more tile
    void own_clear_tiles_to_lay();      // 167: nothing left to do
    int own_has_tiles_to_lay();         // 168: whether there is something
    int own_next_laying_x();            // 169 to 171: the tile to lay at next
    int own_next_laying_y();
    int own_next_laying_layer();
    int own_find_next_laying_tile();    // 172: on to the one after
    int own_is_laying_area();           // 173 to 177: in the ways 1 to 3, 1, 2, 3 and 4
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
    void FUN_00534100();                // two effects, at its mesh's slots 36 and 37

    // The mesh's third animation back from the tile, frame by frame
    __forceinline void raise()
    {
        if (entry_values[0xe0 / 4] > entry_values[0xdc / 4]) {
            animation_step = 1;
            animation_frames_left = entry_values[0xe0 / 4] - animation_frames[2];
        } else {
            animation_step = -1;
            animation_frames_left = animation_frames[2] - entry_values[0xe0 / 4];
        }
    }

    int ammunition;                     // its ammunition; its values' +0xd0 the most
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
