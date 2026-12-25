// The vehicles that build (BuilderVehicle): put down buildings, and change
// the ground, along a list of points
#ifndef E2150_BUILDER_H
#define E2150_BUILDER_H

#include "vehicle.h"
#include "array.h"
#include "effects.h"

// What its second array holds: a tile's corner, and the height it's to have
// (0x10 bytes)
struct CornerHeight {
    CornerHeight()
    {
        x = y = 0;
        corner_kind = 0;
        step = 0;
        to_rise = risen = 0;
        wanted_height = 0;
    }
    CornerHeight(BYTE x, BYTE y, BYTE kind)
    {
        this->x = x;
        this->y = y;
        corner_kind = kind;
        step = 0;
        to_rise = risen = 0;
        wanted_height = 0;
    }
    CornerHeight *construct();          // the same, out of line

    BYTE x;                             // x and
    BYTE y;                             // y, in tiles
    BYTE corner_kind;                   // its kind: up to 5 by the ground about the tiles
    BYTE step;                          // what a step changes, a signed byte
    int to_rise;                        // how much higher it's to be
    int risen;
    int wanted_height;                  // the height it's to have
};

// That array (0x14 bytes)
class GroundPointArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual GroundPointArray *deleting_destructor(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release: its room
    // given back at 0
    void set_size(int size, int grow, int release);

    static const Vftable vftable;

    typedef CornerHeight Element;

    CornerHeight *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A builder's parameters, what its code reads of them. The pairs of frames
// are the first and last of its mesh's third row: as it begins, goes on and
// ends, for buildings, walls and bridges, for tunnels, and for the ground
struct BuilderValues {
    BYTE unknown_00[0xc8];
    int wall_entry;                     // the entry of the walls it builds, -1 none
    BYTE unknown_cc[4];
    int bridge_entry;                   // an entry: what its commands 0x21 and 0x22 build
    int tunnel_look;                    // the look of the tunnels it digs, the first of four
    unsigned ground_4_ticks;            // whether it can do what its command 0x24 asks
                                        // (BuilderVehicle::own_add_script_commands)
    int flatten_ticks;                  // how much a step of the work 4 levels, in 256ths
    int ditch_ticks;                    // how much a step changes a corner by
    unsigned tunnel_ticks;              // and 0x27 and 0x28
    int building_heading;               // which way it faces a building, a bridge, a tile
    int working_heading;                // or what it digs, off its heading;
    int ditch_heading;                  // which way it faces a tile it changes, off its heading
    int build_begin_first;
    int build_begin_last;
    int build_go_on_first;
    int build_go_on_last;
    int build_end_first;
    int build_end_last;
    int tunnel_begin_first;
    int tunnel_begin_last;
    int tunnel_go_on_first;
    int tunnel_go_on_last;
    int tunnel_end_first;
    int tunnel_end_last;
    int ground_begin_first;
    int ground_begin_last;
    int ground_go_on_first;
    int ground_go_on_last;
    int ground_end_first;
    int ground_end_last;
    BYTE unknown_13c[4];
    int work_effect;                    // the entry of the effects as it works, -1 none
};

// A vehicle that builds (0x238 bytes)
class BuilderVehicle : public Vehicle {
public:
    static const Vftable vftable;

    // Its own of what the base has
    int own_read(Stream *stream);               // read, written
    int own_write(Stream *stream);
    int own_make_from_entry(int entry) ;  // made from a parameter entry
    void own_release_all();             // let go of by a level
    void own_leave_level(Level *level);
    void own_leave_map(int how);
    void own_set_cursors(class CursorTable *cursors);
    void own_change_player(PlayerPart *part, int given);  // ChangePlayer
    void own_disable();
    void own_end_disabling();
    void own_take_up_action();          // the action asked for taken up
    void own_stop_action();             // stopped
    void own_put_building_down();       // the actions 0x19 and 0x1a
    void own_start_ground_work();
    int own_is_doing_work();            // whether it's at work
    void own_set_building_to_put(int x, int y, int z, int facing, int entry);  // a building to
                                        // put at a tile
    void own_set_ground_work(int work);  // a work to do, 2 to 9
    int own_get_work();                 // which
    int own_can_work_here();            // the same for the tile it's on
    int own_can_work_from(int x, int y, int z);  // whether it can do it from a tile
    int own_work_tile_y();
    int own_work_tile_layer();
    int own_add_work_line(int x, int y, int z, int to_x, int to_y, int to_z);  // the points
                                        // from one to another added
    int own_add_work_point(int x, int y, int z);  // a point added to its list
    int own_can_work_at_point(int x, int y, int z);  // whether it's one that can be
    void own_clear_work_points();       // the list and the rest cleared, the work kept
    int own_work_point_x();             // the point it's at in the list, or the
    int own_work_point_y();             // tile it's on
    int own_work_point_layer();
    int own_has_work_points();          // whether there's a point left
    int own_next_work_point();          // on to the next

    void own_add_script_commands(SelectionCommandArray *commands);  // the script's commands that it can
                                                                    // be
    int own_has_command(int command);   // given added; 396: whether one is (src/unitcommands.cpp)

    // Its other functions
    BuilderVehicle *construct();        // the constructor
    BuilderVehicle *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_carry_out_action();         // a tick of its action
    int own_work_tile_x();              // the tile to go to for its work, its x
    int start_action();                 // whether its work can begin
    BYTE begin_work();                  // begun: 0 it can't be, 1 not yet, 2 it is
    int go_on_with_work();              // a tick of it: 0 once it's done
    int find_place_for_point(int index, Position *out);  // where to stand for a point
    int copy_points_left(PositionArray *list);  // the points left copied: 0 for none
    void take_up_building();            // the actions 0x19 and 0x1a taken up
    void stop_work(int all);            // its work stopped, and with all forgotten
    void show_work_beginning();         // the frames as its work starts,
    void show_working();                // as it goes on,
    void end_work();                    // and as it ends
    int is_next_to_work_point(int x, int y, int z);  // whether a tile is beside the point it's at
    void redraw_changed_ground();       // the ground it was changing shown
    void plan_line(PositionArray *list, int x, int y, int z, int to_x, int to_y, int to_z);
                                        // the points from one to another listed
    int has_point_left();               // whether there's a point left, from the one it's at on
    int find_corners_left();            // its points done, the tiles between them flattened
    int price_of_command(WORD command);  // the price of what a command builds
    int begin_wide_bridge(int x, int y, int z, int to_x, int to_y, int to_z);  // own_add_work_line's for
    int begin_narrow_bridge(int x, int y, int z, int to_x, int to_y, int to_z);  // the works 5, 6
    int is_building_on_map();           // 0 if what it works on, held for a work of type 1, has bit 2 clear
    int get_work_point(Position *out);      // the point it's at in the list
    void make_work_effects();           // its two effects made
    int nearest_tunnel_beside(int index, Position *out);  // where to stand for a point in the
                                        // tunnels
    int will_be_flat(int x, int y, int layer);  // whether a tile isn't too steep as it's to be
    int place_beside_tile(int x, int y, int layer, Position *out);  // where to stand for a tile
    int find_work_place(int work, Position *out, int distance);     // where to stand for the
                                        // first of its points
    void find_corners_to_change();      // the corners to change at it listed in its second array
    void make_way_off();                // a way made off the tile it's on, if it has none
    void set_corner_heights();          // its second array's heights set

    BuilderValues *values() { return (BuilderValues *)entry_values; }

    // The point it's at, by index; -1 none
    __forceinline int current()
    {
        // Walls, ditches, flat ground and ground 4 (BUILDS_..., src/builderwork.h)
        if (work == 2 || work == 3 || work == 4 || work == 9)
            return 0;
        // Bridges and tunnels
        if (work == 5 || work == 6 || work == 7 || work == 8) {
            if (point_index != -1)
                return point_index;
        }
        return -1;
    }

    WORD work;                          // its work: BUILDS_...
    MapObject *building_made;           // the building to put down, made, held;
    MapObject *building_or_site;        // and the one that stands there until it's built, or the same
    BYTE building_x;                    // where: x, y and z in tiles, and the facing (its
    BYTE building_y;                    // high bits)
    BYTE building_layer;
    BYTE building_direction;
    BYTE work_x;                        // the tile a bridge's end is levelled from:
    BYTE work_y;                        // x, y
    BYTE work_layer;
    BYTE work_heading;
    int animation_frames_left;          // frames left of the animation
    signed char animation_step;         // and the way it goes, 1 or -1
    int work_ticks;                     // -1: none
    BYTE walls_are_buildings;           // whether the walls it builds are buildings
    PositionArray points;               // the points, in tiles; the third word whether one
                                        // is any good
    Position last_point;                // the last point it did,
    Position point_before_last;         // and the one before
    GroundPointArray corners_to_change;
    MapObject *last_wall;               // held
    MapObject *new_wall;
    int corners_left;
    int level_height;
    int height_step;
    int levels_bridge_start;            // with either, a bridge's work is at work_x: the
    int levels_bridge_end;              // ground at its start or its end is levelled
    int corner_count;
    int bridge_end_built;
    SavedRect changed_area;             // the tiles a bridge's ends change
    int point_index;                    // the point it's at, by index; -1 none
    int bridge_height;
    BYTE bridge_start_way;
    BYTE bridge_end_way;
    PuffSource *work_effects[2];        // the effects as it works, held
};

#endif
