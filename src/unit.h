// What's on the map: MapObject, everything that has a place and a mesh;
// PlacedObject, what has hit points and stands on tiles; CActive, the units
// and buildings, which have a player, weapons, a shield and commands;
// ScriptedUnit, a unit with a script; and UnitList, units told what to do as
// one. The vehicles are in vehicle.h, the buildings in building.h.
//
// The numbers in names as _s119 are a virtual function's place in the first
// game's vtable.
//
// The virtual functions were listed by tools/vtable.py (0072b6fc 0073d150
// --base 00730aec=0073d150): each class declares those it adds. In most of
// them the base does nothing and returns 0, 1 or -1. Types are ours where our
// code calls the function; the rest are ints until known. The names in
// CamelCase (GetHP) are those the script natives report
// (docs/SCRIPTS.md, "The units' slots").
#ifndef E2150_UNIT_H
#define E2150_UNIT_H

#include "command.h"
#include "position.h"
#include "string.h"

class CActive;
class ScriptedUnit;
class Shot;
class SortedFoundUnitArray;
class Building;
class SelectionCommandArray;
class UnitList;
class PlayerPart;
class UnitPart;
class Level;
class Mesh;
class LoadedScript;
class Stream;
class RunningScript;
class MessageSoundArray;
class PlacedObject;

class MapObject : public CountedObject {
public:
    virtual int make_from_entry(unsigned id);  // its parameter entry given: 0 if it has no mesh
    virtual int set_up(int number);
    virtual void after_set_up();
    virtual int set_script(LoadedScript *script);
    virtual int fit_shield(int shield);
    virtual int set_record_id(int a);
    virtual int record_id();
    virtual int put_at_tile(int x, int y, int layer, int direction, int flags);
    virtual int release_all();
    virtual int leave_level(Level *level);                // a level going (CActive::own_leave_level)
    virtual void leave_map(int how);
    virtual BYTE answer_shot(CountedObject *object);         // a shot coming at it
    virtual int forget_target(CountedObject *object, CountedObject *other);     // what it aims at let go of, if it's object
    virtual int mounted_on_changed();
    virtual void set_lights(BYTE lights);  // lights set
    virtual void get_position(int place, Position *position);   // its position, four times
    virtual void get_target_point(Position *position);      // a point of it, and
    virtual int nearest_target_point(const Position *from, Position *out);      // the one to
                                        // aim at from another (a weapon does)
    virtual int nearest_exit_point(const Position *from, Position *position);
    virtual CActive *vehicle();                 // the vehicle it is, or is part of 
    virtual PlacedObject *visit_once(int which);        // the same for some of them
                                                        // (PlacedObject::own_visit_once)
    virtual MapObject *child(int index);                // one of what it holds, by its place (a
                                        // unit's weapons, 0 to 3), or 0
    virtual int put_child(MapObject *object, int index, int on_it);      // one put in its place
    virtual int remove_ammunition_object(int index);
    virtual int remove_child(MapObject *part, int index);   // a part of it goes: b -1
    virtual int position_of_part(MapObject *part, Position *position);            // where a part is on it
    virtual int place_of_part(MapObject *part, BYTE *direction, BYTE *angle);
    virtual MapObject *mounted_object(int place);        // another's, taken off it by s35
                                        // and put there by s34
    virtual int mount_object(MapObject *object, int place);
    virtual int unmount_object(int place);
    virtual int remove_mounted(MapObject *part, int place);
    virtual int is_on_flier();
    virtual PlayerPart *player_part();       // its player's part: GetNumberOfUnits'
    virtual int set_player_part(PlayerPart *part);      // its player's part set
    virtual int sight_range();
    virtual BYTE rotor_angle_drawn();   // a vehicle's rotor's angle
    virtual int tick(int bits);
    virtual int move_by(WORD x, WORD y, BYTE turn);     // moved by so much
    virtual int place_at(const Position *position, const BYTE *directions,
                         int how);      // put at a position, turned
    virtual void FUN_004786d0(int a, int b, int c, int d);
    virtual WORD players_seeing();
    virtual int is_wall();
    virtual int is_flier_down();
    virtual DWORD get_shadow_kind();
    virtual WORD GetHP();               // the hit points, and the most of them
    WORD give_none();                   // none
    virtual WORD max_hp();
    virtual WORD GetShield();           // GetShield's and GetMaxShield's
    virtual WORD get_max_shield();
    virtual int get_rank();
    virtual int max_rank();
    virtual WORD GetTemperature();      // GetTemperature's and GetMaxTemperature's
    virtual int get_max_temperature();
    virtual WORD GetElectronics();      // GetElectronics' and GetMaxElectronics'
    virtual int max_electronics();
    virtual WORD GetAmmo();             // GetAmmo's and GetMaxAmmo's
    virtual int max_ammo();
    // Hit by a shot at a position, on a part of it or -1: so much harm of so
    // many kinds, told what its shield held; 1 if it's destroyed
    virtual int take_shot(Shot *shot, const Position *position, int part,
                          int amount, int kinds, int *held, int now);
    virtual int be_destroyed();
    virtual void destroy(int amount, int kinds);
    virtual void leave_track();
    virtual MapObject *leave_remains(int amount, int kinds);        // gone: what it leaves
    virtual int x_of_position();       // its position's x and y
    virtual int y_of_position();
    virtual CActive *find_unit_in_sight(int kinds, int players, int measure, int layers,
        int radius);
    virtual int find_units_around(int kinds, int players, int layers, const Position *position, int radius);  // a unit's
                                        // next slot calls it with its own position
    virtual int find_units_around_it(int kinds, int players, int layers, int radius);
    virtual int after_finding_units();
    virtual int found_unit_count();
    virtual int start_found_units();
    virtual CountedObject *next_found_unit();
    virtual int clear_found_units();
    virtual CActive *find_nearest_enemy(int radius);
    virtual CActive *find_nearest_enemy_of_kinds(int kinds, int radius);
    virtual CountedObject *find_target(int kinds, int radius);  // what a script finds to fire at
    virtual MapObject *find_nearest_artefact(int kinds, int radius);  // an object, or 0
    virtual int Wait(int ticks);        // so many ticks: ScriptedUnit's action 1 (ScriptedUnit::own_wait)
    virtual int IsWaiting();            // in action 1's state (ScriptedUnit::own_is_waiting)
    virtual int command_done(int done);
    virtual int has_no_asked_action();
    virtual int get_player_number();
    virtual int get_player_colour();
    virtual int is_tile_unexplored(int x, int y, int z);
    virtual int has_resources_at(int x, int y, int layer);
    virtual int resources_seen_at(int x, int y, int layer);
    virtual int has_load_at(int x, int y, int layer);
    virtual int is_object_enemy(CountedObject *object);
    virtual int is_object_neutral(CountedObject *object);
    virtual int is_object_friend(CountedObject *object);
    virtual int is_object_seen(CountedObject *object);
    virtual int level_left();
    virtual int level_top();
    virtual int level_right();
    virtual int level_bottom();
    virtual int DistanceTo(int x, int y);   // to a point (ScriptedUnit::own_distance_to)
    virtual int mark_changed();
    virtual int set_script_name(const char *key);
    virtual const WCHAR *get_script_name();
    virtual int MoveToPoint(int x, int y, int layer);  // the vehicles' action 2 (Vehicle::own_move_to_point)
    virtual int move_to_exact_point(int x, int y, int z);
    virtual int land_at_point(int x, int y, int layer);
    virtual int land_at_exact_point(int x, int y, int z);
    virtual int fly_to_point(int x, int y, int z);
    virtual int fly_to_exact_point(int x, int y, int z);
    virtual int move_one_step_towards(int x, int y, int z);
    virtual int move_steps_towards(int x, int y, int z, int steps);
    virtual int MoveToObject(CountedObject *object);  // its point as action 2, 3 or 5
    virtual int StopMoving();           // the vehicles' action 10 (Vehicle::own_stop_moving)
    virtual int Land();                 // the vehicles' action 11 (Vehicle::own_land)
    virtual int turn_to_angle(int angle);
    virtual int enter_supply_building();
    virtual int IsMoving();             // the vehicles' +4 bit 0x1000 (Vehicle::own_is_moving)
    virtual int is_entering_building();
    virtual int next_tile_x();         // and in tiles, with its layer
    virtual int next_tile_y();
    virtual int next_tile_layer();
    virtual int next_tile_angle();     // and the angle it has there
    virtual int change_light_mode(int mode);
    virtual int can_stand_on_tile(int x, int y, int z);
    virtual int is_on_ground();
    virtual int ask_for_supply();
    virtual int can_be_transported();
    virtual int weapon_count();
    virtual int firing_kind_of_weapon(int weapon);
    virtual int range_of_weapon(int weapon);
    virtual int range_with_rank_of_weapon(int weapon);
    virtual int fire_weapon_at_object(int weapon, CountedObject *object, int shots);
    virtual void fire_weapon_at_tile(int weapon, int x, int y, int z, int shots);
    virtual int check_shot_at_object(int weapon, CountedObject *object);
    virtual int check_shot_at_tile(int weapon, int x, int y, int z);
    virtual int set_weapon_seeks_targets(int weapon, int on);
    virtual int clear_weapon_target(int weapon);
    virtual int weapon_waits_for_ammunition(int weapon);
    virtual int FUN_005463a0_s130(int a);
    virtual int can_weapon_hit_ground(int weapon);
    virtual int raises_ranks();
    virtual int has_radar();
    virtual int jams_enemies();
    virtual int hides_friends();
    virtual CountedObject *get_last_shooter();
    virtual int forget_last_shooter();
    virtual int set_followed(CountedObject *object);
    virtual int say_by_number(int number);
    virtual int direction_to_object(CountedObject *object);
    virtual int direction_to_tile(int x, int y, int z);
    virtual int weapon_direction_to_object(int weapon, CountedObject *object);
    virtual int weapon_direction_to_tile(int weapon, int x, int y, int z);
    virtual int weapon_turns_all_round(int a);
    virtual int lacks_ammunition();
    virtual int FUN_0049bd90_s145();
    virtual int found_object_x();
    virtual int found_object_y();
    virtual int found_object_layer();
    virtual int set_makes_room(int on);
    virtual int makes_room();
    virtual int find_supply_place();
    virtual int supply_place_x();
    virtual int supply_place_y();
    virtual int supply_place_layer();
    virtual int supply_exit_x();
    virtual int supply_exit_y();
    virtual int supply_exit_layer();
    virtual int is_in_supply_building();
    virtual int is_supply_building_at(int x, int y, int z);
    virtual int start_laying();
    virtual int is_laying();
    virtual int has_mines();
    virtual int mines_left();
    virtual int can_lay_mine_at(int x, int y, int z);
    virtual int lay_in_rows(int a, int b, int c, int d, int e, int f);
    virtual int lay_every_other(int a, int b, int c, int d, int e, int f);
    virtual int lay_by_chance(int a, int b, int c, int d, int e, int f);
    virtual int lay_along_line(int x, int y, int z, int to_x, int to_y, int to_z);
    virtual int add_tile_to_lay(int x, int y, int z);
    virtual int clear_tiles_to_lay();
    virtual int has_tiles_to_lay();
    virtual int next_laying_x();
    virtual int next_laying_y();
    virtual int next_laying_layer();
    virtual int find_next_laying_tile();
    virtual int is_laying_area();
    virtual int is_laying_in_rows();
    virtual int is_laying_every_other();
    virtual int is_laying_by_chance();
    virtual int is_laying_tiles();
    virtual int start_loading();
    virtual int start_unloading();
    virtual int is_loading();
    virtual int is_unloading();
    virtual int set_harvest_building(CountedObject *building);
    virtual CountedObject *get_harvest_building();
    virtual int set_harvest_tile(int x, int y, int layer);
    virtual int clear_harvest_tile();
    virtual int harvest_place_x();
    virtual int harvest_place_y();
    virtual int harvest_place_layer();
    virtual int is_harvester_full();
    virtual int has_harvest();
    virtual int find_harvest_tile();
    virtual int found_harvest_x();
    virtual int found_harvest_y();
    virtual int found_harvest_layer();
    virtual CountedObject *nearest_unloading_refinery();
    virtual CountedObject *nearest_unloading_base();
    virtual int take_load();
    virtual int deliver_load();
    virtual int take_load_at_tile(int x, int y, int z);
    virtual int is_taking_load();
    virtual int is_delivering_load();
    virtual int carries_load();
    virtual int set_source_building(CountedObject *building);
    virtual CountedObject *get_source_building();
    virtual int source_place_x();
    virtual int source_place_y();
    virtual int source_place_layer();
    virtual int set_receiving_building(CountedObject *building);
    virtual CountedObject *get_receiving_building();
    virtual int receiving_place_x();
    virtual int receiving_place_y();
    virtual int receiving_place_layer();
    virtual int load_place_x(int x, int y, int z);
    virtual int load_place_y(int x, int y, int z);
    virtual int load_place_layer(int x, int y, int z);
    virtual CountedObject *nearest_mine();
    virtual CountedObject *nearest_refinery();
    virtual CountedObject *nearest_transport_base();
    virtual CountedObject *find_nearest_load();
    virtual int repair_object(CountedObject *object);
    virtual int capture_object(CountedObject *object);
    virtual int paint_object(CountedObject *object, int player);
    virtual int improve_object(CountedObject *object);
    virtual int is_repairing();
    virtual int is_capturing();
    virtual int is_painting();
    virtual int is_improving();
    virtual int can_repair_units();
    virtual int can_repair_buildings();
    virtual int can_capture_disabled_vehicles();
    virtual int can_capture_disabled_buildings();
    virtual int can_capture_vehicles();
    virtual int can_capture_buildings();
    virtual int can_paint();
    virtual int can_improve();
    virtual int can_repair_object(CountedObject *object);
    virtual int can_capture_object(CountedObject *object);
    virtual int can_paint_object(CountedObject *object);
    virtual int can_improve_object(CountedObject *object);
    virtual int reaches_object(CountedObject *object);
    virtual int reaches_object_from(CountedObject *object, int x, int y, int z);
    virtual int repair_place_x(CountedObject *object);
    virtual int repair_place_y(CountedObject *object);
    virtual int repair_place_layer(CountedObject *object);
    virtual int set_paint_number(int player);
    virtual int set_improves_weapons(int off);
    virtual int set_improves_chassis(int off);
    virtual int set_improves_shield(int off);
    virtual int load_supplies();
    virtual int bring_supplies();
    virtual int is_loading_supplies();
    virtual int is_bringing_supplies();
    virtual int has_units_to_supply();
    virtual int set_loading_building(CountedObject *building);
    virtual CountedObject *get_loading_building();
    virtual int loading_place_x();
    virtual int loading_place_y();
    virtual int loading_place_layer();
    virtual int waiting_place_x();
    virtual int waiting_place_y();
    virtual int waiting_place_layer();
    virtual CountedObject *get_unit_to_supply();
    virtual int can_reach_unit_to_supply();
    virtual int is_unit_to_supply_gone();
    virtual int end_unit_to_supply();
    virtual int unit_to_supply_x();
    virtual int unit_to_supply_y();
    virtual int unit_to_supply_layer();
    virtual int is_at_unit_to_supply();
    virtual int hold_unit_to_supply();
    virtual CountedObject *find_supply_building();
    virtual int put_building_down();
    virtual int start_ground_work();
    virtual int is_doing_work();
    virtual int set_building_to_put(int x, int y, int z, int facing, int entry);
    virtual int set_ground_work(int work);
    virtual int get_work();
    virtual int can_work_here();
    virtual int can_work_from(int x, int y, int z);
    virtual int work_tile_x();
    virtual int work_tile_y();
    virtual int work_tile_layer();
    virtual int add_work_line(int x, int y, int z, int to_x, int to_y, int to_z);
    virtual int add_work_point(int x, int y, int z);
    virtual int can_work_at_point(int x, int y, int z);
    virtual int clear_work_points();
    virtual int work_point_x();
    virtual int work_point_y();
    virtual int work_point_layer();
    virtual int has_work_points();
    virtual int next_work_point();
    virtual int take_unit_at(int x, int y, int layer);
    virtual int put_unit_at(int x, int y, int layer);
    virtual int drop_unit_at(int x, int y, int layer);
    virtual int is_taking_unit();
    virtual int is_putting_unit();
    virtual int is_dropping_unit();
    virtual int carries_unit();
    virtual int can_put_unit_at(int x, int y, int layer);
    virtual int can_take_unit_at(int x, int y, int layer);
    virtual int find_tile_to_put(int x, int y, int layer, int distance);
    virtual int found_put_tile_x();
    virtual int found_put_tile_y();
    virtual int found_put_tile_layer();
    virtual int set_taking_tile(int x, int y, int layer);
    virtual int clear_taking_tile();
    virtual int set_putting_tile(int x, int y, int layer);
    virtual int clear_putting_tile();

    int is_load();                      // its values' word 21 has the bit 0x20
    static const Vftable vftable;

    // Made part of an object, unless it's one's already
    __forceinline void set_owner(MapObject *owner)
    {
        if (!owner || !parent)
            parent = owner;
    }
    MapObject *construct();             // the constructor
    void destruct();                    // the destructor
    MapObject *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void own_release_held();            // what it holds let go of
    void position_on_map(Position *position);    // its position on the map, with those of
                                        // what it's a part of
    void whole_heading(BYTE *angle);    // its angles and those of what it's a part of, summed
    void begin_sounds(BYTE bits);       // sounds that go on begun
    // Its position and its three angles set, and nothing more
    void set_place(const Position *position, const BYTE *directions);
    BYTE take_sounds();                 // the sounds to play now; those played once then forgotten
    void end_sounds(BYTE bits);         // and ended
    void make_sounds_once(BYTE bits);   // sounds to be played once
    void tell_and_destroy(int amount, int kinds);  // destroyed, and what holds it told

    void copy_position(Position *position);      // its position copied out
    BYTE *get_heading();                // its angles
    void set_heading(BYTE direction);   // and set
    int own_read(Stream *stream);               // read,
    int own_write(Stream *stream);              // written
    int is_teleport();                  // a building: whether it's a teleport,
    int is_tunnel_entrance();           // or a tunnel's entrance
    int flags_among(unsigned bits);     // whether it has some of these flags
    int is_recycle_centre();            // or a recycle center

    unsigned entry_id;                  // its parameter entry: the group's index in the
                                        // high word, the entry's in the low (make_from_entry)
    DWORD *entry_values;                // that entry's values (ParameterEntry's), one a
                                        // field: a word, or a string by the entry's kinds
    Mesh *mesh;                         // its mesh, counted: the entry's value 1 names it
    MessageSoundArray *object_sounds;    // made from the entry's value 7 unless that's -1, counted
    BYTE sounds_made;                   // which of its eight sounds are to be heard, by bit
                                        // (ObjectSound); a unit keeps the high four in
                                        // kept_timed_flags while it's disabled
    BYTE unknown_1d[3];
    unsigned once_sounds_tick;          // the tick set_timed_flags was called at
    Position position;                  // its position: cleared by the constructor
    BYTE heading;                       // the angle it faces, 256 to a turn
    BYTE tilt;                          // how far its front is up or down
    BYTE roll;                          // and how far it leans to a side
    BYTE unknown_2d[3];
    MapObject *parent;                  // the object it's on or a part of, or 0
    union {
        BYTE animation_frames[4];       // the current frames of the mesh's four animations
        DWORD field_34_all;
    };
    BYTE lights_on;                     // the mesh's lights that shine: spots, then omnis, a bit
                                        // each (add_spot_lights, add_omni_lights); set_lights
                                        // gives all or none
    BYTE unknown_39[3];
};

// A point's height, from the ground's under it
typedef int (__stdcall *HeightFunction)(Position *position);

class PlacedObject : public MapObject {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitroot.cpp)
    int own_make_from_entry(unsigned entry);  // made from a parameter entry
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_release_held();
    int own_put_at_tile(WORD x, WORD y, WORD z, BYTE facing, int how);  // at a tile
    void own_leave_map(int how);
    PlacedObject *own_vehicle();        // itself, while it's live
    PlacedObject *own_visit_once(int which);
    int footprint_at(int facing);       // its footprint, at a facing
    void own_move_by(int x, int y, int turn);
    int own_place_at(const Position *position, const BYTE *directions, int how);
    WORD own_max_hp();                  // the most hit points
    void join_numbered_objects();       // in a multiplayer game, put among the objects by
                                        // their number (src/objectmap.cpp), 291's
    void leave_numbered_objects();      // and taken out
    void count_in_cell();               // its player counted in its cell
    void show_on_tile(BYTE kind, int x, int y, int layer, int shown);
    // What stands on a tile set, and so high above it; and how far that is
    // over 0x180 (src/unitroot.cpp)
    void set_tile_occupant(int what, int x, int y, int layer, int height);
    void set_tile_height_over(int on, int x, int y, int value);
    int settle_on_ground(Position *position, BYTE *facing, int everywhere, int only_height);

    PlacedObject *construct();          // the constructor
    PlacedObject *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void destruct();                    // the destructor
    int remove_part(UnitPart *part, int index);         // one of its parts let go of
    int remove_part_at(int index);      // one, or with -1 all of them
    int footprint_bits_at(int x, int y, unsigned layer);  // whether it stands on the tile
    int stands_on(int x, int y);        // whether its footprint has the cell
    int add_part(int x, int y, int layer);      // a part added, at the first free place
    // Which sides of a footprint's tiles a tile is on, by bit
    BYTE sides_reached(DWORD footprint, int x, int y);
    // The function that gives a point's height, by the kind of ground
    HeightFunction height_function(int kind);
    // Its place, and where one of its mesh's slots is, turned as it is
    void own_get_position(int slot, Position *out);     // the slot, from 24 on
    void own_get_target_point(Position *out);           // as high as its mesh there
    int own_nearest_target_point(const Position *from, Position *out);  // of the mesh's places from 24 on
    int own_nearest_exit_point(const Position *from, Position *out);    // and from 28 on
    // How far a point is from its footprint, turned: the first with its own
    // place and facing put in
    int distance_to_footprint(int to_x, int to_y, int to_layer);
    int is_beside_at(int x, int y, int layer, BYTE facing, int to_x, int to_y, int to_layer);
    int find_tile_beside(const Position *from, int kind, Position *found);
    // a tile of those around it found, for something at a point: 0 for none
    int find_tile_beside_but(const Position *from, int kind, int not_x, int not_y, int nor_x, int nor_y,
                             Position *found);
    int find_tile_beside_at(int x, int y, int layer, BYTE facing, const Position *from,
                            int kind, int not_x, int not_y, int nor_x, int nor_y, Position *found);
    BYTE direction_from(int to_x, int to_y, int to_layer);
    // where to stand to build it at a place, from a point: 0 for nowhere
    int find_flat_tile_beside(int x, int y, int layer, BYTE facing, const Position *from, int kind,
                              int height, int not_x, int not_y, int nor_x, int nor_y, Position *found);
    // the way to a point beside its footprint, in 256ths of a turn
    BYTE direction_from_at(int x, int y, int layer, BYTE facing, int to_x, int to_y, int to_layer);
    WORD own_get_hp();                  // the hit points
    WORD own_players_seeing();          // who sees it, by bit
    int own_take_shot(Shot *shot, const Position *position, int part, int amount,
                      int kinds, int *held, int now);   // hit by a shot
    void set_hp(WORD hp);               // the hit points set
    virtual int move_to_tile(int x, int y, int layer, int facing);
    virtual void put_from_save();
    virtual int FUN_005463a0_s292(int a);
    virtual int weapon_kinds();
    virtual int is_selected();
    virtual int has_bars();
    virtual int is_numbered();
    virtual void exit_point(int slot, Position *out);           // the slot, from 28 on
    virtual void make_damage_puffs(const Position *position, int slot);  // what leaves its
                                        // entry's puffs made there, or on the slot
    virtual int take_hit(const Position *position, int part, int amount, int kinds);
                                        // hit at a position (DamageArea, damage_area)
    virtual int take_plain_hit(int amount);
    virtual int can_be_hit();
    virtual int set_seen_by_player(int slow);
    virtual int is_seen_by(WORD bits);      // whether players with the bits see it
    virtual int is_seen_by_all(int players);
    virtual int is_hidden_from(int players);
    virtual int is_hidden_from_others(int players);
    virtual int LS_004ede90();
    virtual void set_seen_by(WORD players);     // a building's two objects' (Building::own_seen_by_more)
    virtual int seen_by_more(int players);
    virtual int add_seen_by(int a);
    virtual int hide_from(int a);
    virtual int jam();
    virtual int raise_rank(int ranks);
    virtual int speed_up_repair(int times);
    virtual int speed_up_shield(int times);
    virtual int counts_without_player();
    virtual int height_of_top();
    virtual int show_on_tiles(int shown);
    virtual void leave_ways();          // taken off the ways between tiles
    virtual void settle_unless_flying();
    virtual int get_far_end(Position *position);
    virtual int set_planned(CountedObject *object, const Position *position,
                            int direction, int d, int e);           // what's to stand here, for a site
    virtual int is_copula();
    virtual int FUN_0049bd90_s324();
    virtual int daylight_changed(int daylight);
    // What stands on its footprint's tiles set; -1 where it stands, or as it
    // faces
    virtual void set_footprint_tiles(int what, int x, int y, int layer, int facing);

    BYTE own_answer_shot(CountedObject *object);  // Lost Souls' own
    void set_position(const Position *position);        // its position set, nothing else
    int height_on_tile(int x, int y, int layer);  // the height of the ground at a tile
    int get_object_number();           // its object_number

    WORD hit_points;                    // the hit points it has (own_get_hp)
    WORD max_hit_points;                // the most it can have, without its rank's
    UnitPart *parts[3];                 // held; each one's parent is this object
    int last_visits[2];                 // by own_visit_once: the last value it saw of a counter
    int is_one_tile;                    // whether its footprint is one tile (CActive::own_make_from_entry):
                                        // an order for one takes 1 of the room, else 3
                                        // (OrderedVehicle::construct)
    WORD seen_by;                       // the players who see it, by bit; a building keeps those
                                        // that have seen it as well
    BYTE unknown_5a[2];
    int last_damage_puffs_tick;
    BYTE cover;                         // halved as it turns
    BYTE unknown_61[3];
    DWORD object_number;                // what stands for it in a multiplayer game's commands
                                        // (GameInterface::encode_command); -1 at first
};

class CActive : public PlacedObject {
public:
    virtual int put_at_door(Position *position, BYTE *facing, int down);
    virtual int send_on_from_building(CActive *building, const Position *position);
    virtual int has_left_building(CountedObject *building, int is_new);
    virtual void place_and_facing(Position *position, int *facing);   // where it stands, for who comes to it
    virtual int place_outside_door(Position *position, int *direction);
    virtual int vehicle_has_left(CActive *vehicle);
    virtual int vehicle_has_entered(CActive *vehicle);
    virtual int forget_leaving_vehicle(CActive *vehicle);
    virtual int let_vehicle_in(ScriptedUnit *vehicle);
    virtual void next_position(Position *position, BYTE *facing);
    virtual int tell_attacked();
    virtual int tell_ammunition_low(CountedObject *weapon);
    virtual int tell_ammunition_short(CountedObject *weapon);
    virtual int tell_enemy_found(CountedObject *weapon, CountedObject *target);
    virtual int tell_target_gone(CountedObject *weapon, int why);
    virtual int tell_served(int ticks);
    virtual void fill_weapon(MapObject *weapon);
    virtual int set_leader(UnitList *list, int leaves_first);  // the group it's in
    virtual int own_keep_leader(UnitList *list);
    virtual int give_command(UnitCommand *command);          // a command given: the Command* natives'
    virtual int has_command_in_hand();
    virtual int take_command(UnitCommand *command);     // a command carried out
    virtual void end_command(UnitCommand *command, int done);
    virtual int set_cursors(class CursorTable *cursors);            // the cursors it has here
    virtual void set_recycle_percent(BYTE percent);  // how much of its cost comes back when it's recycled
                                                     // set,
    virtual int get_recycle_percent();  // and given
    virtual int harm_in_20_ticks();
    virtual int longest_weapon_range();
    virtual int weapon_change_entry(int a);
    virtual void look_around();         // what it sees marked, on the surface or in a tunnel
    virtual int find_mines_around();
    virtual void disable();
    virtual void end_disabling();
    virtual void say_voice_at(int message, const Position *position);
    virtual void say_voice(int message);
    virtual void set_told(int on, int told);
    virtual int ChangePlayer(PlayerPart *player, int given);   // ChangePlayer's and GiveTo's (b 1)
    virtual int add_script_commands(SelectionCommandArray *commands);  // the commands it can be given added
    virtual int has_command(int command);
    virtual int command_state_text(int slot, WideText *out);

    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitbase.cpp)
    // The nearest of its player's buildings of a kind (BUILDING_...), one
    // that works sooner than one that doesn't
    Building *nearest_building_of_kind(int kind);
    // The same, but in turn one of those not half as far again as that one
    Building *next_building_of_kind(int kind);
    // The unit or object around it (cells within a radius) that's the best by
    // one measure, of the kinds and players wanted
    CActive *own_find_unit_in_sight(int kinds, unsigned players, int measure, int layers, int radius);
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    CActive *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void own_release_held();
    int own_make_from_entry(int entry);  // made from a parameter entry
    void own_set_up(int number);
    void own_fit_shield(int shield);    // its shield's entry chosen
    void own_set_record_id(int id);
    int own_record_id();
    void own_release_all();
    void own_leave_map(int how);
    BYTE own_answer_shot(CountedObject *object);
    void own_mounted_on_changed();
    void own_set_lights(int lights);
    MapObject *own_child(int index);            // a weapon
    int own_put_child(MapObject *weapon, int index, int on_it);     // one put in place
    int own_remove_ammunition_object(int index);  // one let go of, or with -1 all of them
    int own_remove_child(MapObject *weapon, int index);     // that one
    void own_position_of_part(MapObject *weapon, Position *out);
    void own_place_of_part(MapObject *weapon, BYTE *direction, BYTE *angle);
    MapObject *own_mounted_object(int index);   // the same for what's mounted on it
    int own_mount_object(MapObject *object, int index);
    int own_unmount_object(int index);
    int own_remove_mounted(MapObject *object, int index);
    int own_set_player_part(PlayerPart *part);  // its player's part set
    int own_sight_range();
    WORD own_players_seeing();
    WORD own_max_hp();                  // the most hit points, with its rank's
    WORD own_get_shield();              // the shield
    WORD own_max_shield();              // the most shield
    WORD own_rank();                    // the rank
    WORD own_max_rank();                // the highest rank
    WORD own_get_temperature();         // the temperature
    WORD own_max_temperature();         // the most
    WORD own_get_electronics();         // the electronics
    WORD own_max_electronics();         // the most
    WORD own_get_ammo();                // the ammunition
    WORD own_max_ammo();                // the most
    void own_be_destroyed();
    void own_leave_track();
    MapObject *own_leave_remains(int amount, int kinds);
    int paint_colour();                 // paint_number, or its player's colour
    void set_changed();                 // FLAG_CHANGED set
    CountedObject *own_get_last_shooter();
    void own_forget_last_shooter();     // let go of
    int own_lacks_ammunition();
    void own_put_from_save();
    BYTE own_weapon_kinds();
    int own_is_selected();              // whether it's selected
    int Hit(const Position *position, int part, int amount, unsigned kinds);       // hit
    int HitByLaserWall(int amount);       // hit by a laser wall
    void own_set_seen_by_player(int slow);
    int own_is_seen_by(WORD bits);
    int own_is_hidden_from(WORD bits);
    int own_is_hidden_from_others(WORD bits);
    void own_seen_by_more(WORD bits);
    void mark_seen_by(WORD bits);
    void own_hide_from(WORD bits);
    void own_jam();
    void own_raise_rank(BYTE ranks);
    void own_speed_up_repair(BYTE times);
    void own_speed_up_shield(BYTE times);
    void own_daylight_changed(int daylight);  // the temperature around it changed

    // Its other functions
    CActive *construct();               // the constructor
    void destruct();                    // the destructor
    void own_leave_level(Level *level);         // a level going
    int number_of_weapon(MapObject *weapon);    // a weapon's number: twice its index,
                                        // one more for the weapon's own; -1 not its
    void switch_lights_by_time();       // its lights by the time of day
    BYTE repaired_by();
    void cool();                        // the parts of the ticks, inline in both
    void move_with(int bits);
    int recover(int bits);
    void recharge();
    // uncover_around's: for the players with the first bits, and those with the others
    void uncover_around(WORD players, WORD others, int told);  // on the surface
    void uncover_around_in_tunnel(WORD players, WORD others, int told);  // and in a tunnel
    // Whether each tile it samples on the straight line between two points has
    // the bit 19: is dug
    static int __stdcall is_dug_between(int x, int y, int to_x, int to_y);
    int repair_by(WORD hp, int electronics, int both);      // repaired by so much
    void restore_electronics();         // the electronics whole again
    void say_message_at(int message, Position *position, int wait);
    void say_short_of_money();          // short of money: message 5 in the base, 4 in the mission
    void say_no_power();                // the messages 7 and 6, the same way
    void say_resources_found(int x, int y);  // told at a cell that it was hit, its allies too
    void count_destroyed(CActive *other);       // it has destroyed the other
    // The weapon with that number told to forget a target
    void forget_weapon_target(int number, CountedObject *object, CountedObject *other);
    int rank_value(int column);         // a value of its rank's (g_rank_values)
    int get_light_mode();               // light_mode
    int find_better_shield();           // whether its player has a better shield for it
    int better_shield_entry();          // that shield's entry, or -1
    int has_better_weapon();            // whether its player has a better weapon for it
    int has_better_kind();              // whether its player has a better one of it
    int is_changing_weapon();           // whether it has a weapon of the kind 0x1002
    void buy_better_shield();           // the better shield bought
    void buy_shield(int shield);        // a shield bought, or with -1 taken off
    void improve_weapons();             // its weapons made the best its player has
    void become_better_kind();          // made the better one of its player's
    void own_change_player(PlayerPart *part, int given);  // ChangePlayer's
    void look_around_called();
    void uncover(int x, int y, int layer, unsigned players, int told);
    void meet(CActive *object, const Position *at);
    CActive *own_find_nearest_artefact(unsigned kinds, int radius);  // the nearest artefact of
                                        // the kinds
    CActive *own_find_target(BYTE kinds, int radius);       // what to fire at
    void own_find_units_around(int kinds, int players, int layers, const Position *position,
                     int radius);       // g_found_units filled
    int own_find_units_around_it(int kinds, int players, int layers, int radius);  // the same from its own position
    void tell_of_resources(int x, int y, int layer);
    int get_last_hit_tick();            // last_hit_tick
    int is_seen_without_lights();       // whether it's seen with its lights off too
    int has_weapon_firing_as_10();      // whether it has a weapon that fires as 10
    int is_in_level(int x, int y, int layer);   // whether a point is in its level
    int is_weapon_place(int place);     // whether it's 0 to 3
    int is_building_of_its_race(int id);  // whether an entry is one of its race's kind 4
    void supply_point(Position *position, int *facing);
    int can_be_supplied();              // whether it can fire at once (Vehicle::own_ask_for_supply)
    int own_found_unit_count();         // those found (g_found_units), one by one,
    int own_start_found_units();        // the first again, and all dropped
    CountedObject *own_next_found_unit();
    void own_clear_found_units();
    SortedFoundUnitArray *get_found_units();  // the array find_nearest_... look in
    CActive *own_find_nearest_enemy(int radius);    // of any kind
    CActive *own_find_nearest_enemy_of_kinds(int kinds, int radius);
    int has_weapon_to_aim();
    int fill_waiting_weapons();         // ammunition filled up: weapons with bit 8 of field_78
    int fill_other_weapons();           // and those without it
    CountedObject *nearest_thing_to_take(int radius);  // the nearest thing on the ground that can be
                                        // taken by a carrier, in the cells around it
    int give_shield(int shield);        // a shield given, up to the best it takes
    UnitList *get_leader();             // the group it's in
    int flies_called();
    // Whether it flies
    int flies()
    {
        // VALUE_MOVES, GOES_IN_AIR to GOES_IN_AIR_5 (src/unitvalues.h, which isn't
        // included here: see src/unitactions.h)
        DWORD kind = entry_values[38] >> 3 & 7;
        return kind == 3 || kind == 4 || kind == 5;
    }
    void set_light_mode(BYTE mode);
    void paint_as(int player);          // painted as that player's
    int restore_hp();                   // its hit points all given back: whether any lacked
    int cool_down();                    // the same of its temperature,
    int recover_electronics();          // its electronics,
    int restore_shield();               // its shield,
    int restore_ammo();                 // and its ammunition
    void say_message(int message, int wait);  // its part's message (PlayerPart::say)
    int change_script(GUID script);     // another script given to a vehicle
    void change_weapon(int what, int place, int entry, int upper);  // the weapon on a place changed for another
    void own_after_set_up_called();
    int own_take_shot(Shot *shot, const Position *position, int part, int amount,
                      int kinds, int *held, int now);   // hit by a shot; 1 if it's gone
    int own_tick(int bits);             // its tick; 0 while it's stopped
    int tick_working_building(int bits);  // the tick of an artefact's carrier: without its
                                        // base's, its command and its weapons

    PlayerPart *owner_part;             // its player's part in the level (own_set_player_part); while 0,
                                        // a building looks for no source (Building::next_source_reaching)
    UnitList *leader;                   // the unit whose list it's in, or 0 (set_leader)
    MapObject *children[4];             // what is mounted on its four places: weapons and
                                        // equipment, held, 0 none
    MapObject *mounts[4];               // held the same way
    int record_id_made_from;
    MessageSoundArray *voice;            // how its messages sound, held; 0 if it isn't the
                                        // shown player's (own_set_up)
    BYTE paint_number;                  // the number of the player whose colour it has
    BYTE unknown_99;
    WORD electronics;                   // the harm done to its electronics, up to 0x400
    WORD max_temperature;               // the most temperature it takes
    WORD temperature;                   // the temperature (own_get_temperature)
    WORD surrounding_temperature;       // the temperature around it, which it cools down to
    BYTE overheat_ticks;                // 10 as it's hotter than that; 0 not
    BYTE unknown_a3;
    int is_shield_on;                   // while 0, get_shield gives 0
    int shield_entry;                   // its shield, by its number in the group
                                        // VALUE_SHIELD_GROUP names, or -1 (own_fit_shield)
    WORD shield;                        // the shield it has
    WORD max_shield;                    // the most shield it has
    signed char shield_flash;           // how long its shield still shows that it was hit
    signed char shield_ticks;           // 0 while the shield is whole
    BYTE unknown_b2[2];
    int shield_cost;                    // what its shields have cost
    WORD destroyed_count;               // how many enemies it has destroyed (count_destroyed)
    BYTE rank;                          // its rank by them, 0 to 8 (g_rank_values)
    BYTE unknown_bb;
    WORD seen_by_before;                // seen_by as it was before (own_set_seen_by_player)
    WORD hidden_from;                   // players it's hidden from, by bit
    WORD hidden_from_before;            // hidden_from as it was before
    BYTE weapon_flags;                  // bit 0: it has a weapon
    BYTE influences;                    // bits 0 to 3: what friends near it do for it now, 4 to
                                        // 7 the same as of the turn before; with 0 or 4,
                                        // commands are ignored (ScriptedUnit::own_give_command)
    WORD influence_amounts;             // how much of it, four bits each: the ranks they add,
                                        // and by how much it's repaired faster, and its shield
    BYTE light_mode;                    // 0 its lights go by the time of day, 1 on, 2 off
    BYTE kept_sounds;                   // what goes on of timed_flags, while it's disabled
    BYTE recycle_percent;               // how much of its cost recycling it gives back
    BYTE unknown_c9[3];
    CountedObject *last_shooter;        // the last that shot at it, held (get_last_shooter)
    unsigned last_hit_tick;             // the tick it was last hit by someone
    UnitCommand *command;               // the command it's carrying out, held: end_command
                                        // takes the next of commands
    unsigned command_flags;             // bit 2: carrying out commands; bit 3: they
                                        // repeat, each kept once done (end_command)
    CommandArray commands;              // its commands, in turn (end_command)
    int command_index;                  // the one of them being carried out: -1 none, -2
                                        // the first next (end_command)
};

// The null object the game stores in a HeldCounted it clears: 0, in .rdata
static CountedObject *const g_null_object_unit = 0;

// What a unit with a script is asked to do next: an action, by its number,
// and what it needs (ScriptedUnit::start_action and those after it). Action 1
// is taken up by ScriptedUnit::take_up_action, 2 to 12 by Vehicle's, and the
// others by the vehicle they're for.
struct UnitAction {
    UnitAction *construct();            // the constructor: no object, the rest not set
    void destruct();                    // the destructor
    UnitAction &copy(const UnitAction &other);                  // copied, its object held

    WORD action;                        // ACTION_...
    WORD x;                             // a point: x, y and z (tiles; z the layer,
    WORD y;                             // 0 or 1), as CActive::is_in_level checks them; the
    WORD z;                             // vehicles' destination
    WORD field_8;
    WORD field_a;
    WORD field_c;
    WORD value;                         // how many ticks or steps, or which angle
    HeldCounted action_object;          // the object it's about, held
};

// A unit with a script: the base of the vehicles.
class ScriptedUnit : public CActive {
public:
    virtual int tick_fall();
    void after_set_up();                        // Vehicle's in that slot: nothing
    virtual int carry_out_action();     // its action's tick: 1 while it waits (state 1)
                                        // or does nothing (0); the vehicles' Vehicle::own_carry_out_action
                                        // carries out the rest
    virtual void take_up_action();       // the action asked for taken up
    virtual void stop_action();
    virtual void set_gives_way(int done);  // whether it's done, so that it may go aside for
                                        // others: FLAG_STAYS_FOR_ACTION cleared, or set

    static const Vftable vftable;

    ScriptedUnit *construct();          // the constructor
    void destruct();                    // the destructor
    ScriptedUnit *own_deleting_destructor(unsigned flags);  // the deleting destructor

    // Read, written, let go of by a level
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    void own_release_held();
    void own_release_all();
    void own_leave_level(Level *level);

    // Its player changed, a command given, whether it's carrying one out, and
    // the command done
    void own_change_player(PlayerPart *player, int given);
    int own_give_command(UnitCommand *command);
    int ignores_commands();             // whether commands are ignored (field_c3)
    int own_has_command_in_hand();
    void carry_out_command(UnitCommand *command);
    void own_command_done(int done);

    // The script, another by its file's id
    int change_script(GUID id);
    void script_id_of(GUID *id);        // the script's id, or 0
    int own_command_name(int slot, WideText *out);        // a command's name

    // For scripts: its player's number, what its player sees
    // of a point, whose side an object is on, the level's edges, a distance
    int own_get_player_colour();
    int own_is_tile_unexplored(int x, int y, int z);
    int own_has_resources_at(int x, int y, int z);
    int own_resources_seen_at(int x, int y, int z);
    int own_has_load_at(int x, int y, int z);
    int own_is_object_enemy(MapObject *object);
    int own_is_object_neutral(MapObject *object);
    int own_is_object_friend(MapObject *object);
    int own_is_object_seen(PlacedObject *object);
    int own_level_left();
    int own_level_top();
    int own_level_right();
    int own_level_bottom();
    int own_distance_to(int x, int y);

    void own_put_from_save();           // made: its name its production record's, or its
                                        // entries' names together
    const WCHAR *own_get_script_name();  // its name
    void own_add_script_commands(SelectionCommandArray *commands);  // its script's commands added
    void own_set_script_name(const char *key);  // its name given, by its key
    int own_has_command(int command);   // whether its script has one, 5 to 0x8a
    int own_recycle_percent();          // recycle_percent, its part's if that's none

    // Its script given, started and ticked, and its script's events with 0 to
    // 2 arguments
    void own_set_script(LoadedScript *script);
    void own_after_set_up();
    int own_tick(int bits);
    void call_script_event(int event);
    void call_script_event_with(int event, int value);
    int ask_script_event(int event, int a, int b);
    void call_script_event_with_two(int event, int a, int b);

    // Told to wait, whether it does, and whether no action is asked for
    void own_wait(int ticks);
    int own_is_waiting();
    int own_has_no_asked_action();

    // Its action: one asked for with what it needs, the state it's in
    void start_action(WORD action);
    void start_action_with(WORD action, WORD value);
    void start_action_at_point(WORD action, WORD x, WORD y, WORD z);
    void start_action_at_point_with(WORD action, WORD x, WORD y, WORD z, WORD value);
    void ask_for_action_on(WORD action, CountedObject *object);  // with an object
    void ask_for_action_on_with(WORD action, CountedObject *object, WORD value);  // and one word
    void take_up_when_idle();           // taken up at once while it's in state 0
    void start_waiting();               // action 1 taken up: the ticks, state 1
    void take_asked_action(UnitAction *out);  // the action copied out, and none asked for
    void set_action_state(int state);   // the state set, and the action asked for taken up
    int has_asked_action();             // whether one is asked for
    void set_state(int state);
    void set_flags(DWORD bits, int on);     // bits of flags set or cleared

    int get_state();                    // the state
    int get_asked_action();             // the action asked for

    RunningScript *script;              // its script, running
    int action_state;                   // its action's state: VEHICLE_..., or its class's own
    HeldCounted command_in_hand;        // the command it's carrying out for its script; the AI gives
                                        // new work only while it's none
    UnitAction asked_action;            // the action asked for, until it's taken up
    int wait_ticks;                     // ticks left to wait
    WideText unit_name;                 // its name (own_put_from_save takes the parameters')
};

// An element of UnitList's list (UnitList::let_go_of_unit adds one): a
// unit, counted, and what goes with it
struct UnitListEntry {
    UnitListEntry() : listed_unit(0) {}
    // Copied and assigned with its unit held, and released when done, as
    // the game has it inline
    UnitListEntry(const UnitListEntry &other)
    {
        listed_unit = other.listed_unit;
        if (listed_unit)
            ++listed_unit->references;
        place_offset.copy(other.place_offset);
        occupant_here = other.occupant_here;
        occupant_ahead = other.occupant_ahead;
        state_bits = other.state_bits;
    }
    UnitListEntry &operator=(const UnitListEntry &other)
    {
        CActive *old = listed_unit;
        listed_unit = other.listed_unit;
        if (listed_unit)
            ++listed_unit->references;
        release(old);
        place_offset.copy(other.place_offset);
        occupant_here = other.occupant_here;
        occupant_ahead = other.occupant_ahead;
        state_bits = other.state_bits;
        return *this;
    }
    ~UnitListEntry()
    {
        let_go(listed_unit);
    }
    UnitListEntry *copy(const UnitListEntry *other);            // the same out of line

    CActive *listed_unit;               // the unit, held
    SavedPosition place_offset;         // its place in the group, in tiles from the first's
    int occupant_here;                  // what stood on its tile, and on the one it steps
    int occupant_ahead;                 // to, while UnitList::put_occupants_back has them cleared
    int state_bits;                     // bits: 0 its place is kept, 2 it's where it was sent,
                                        // 3 it may take the first one's route, 4 one of the
                                        // group was in its way, 5 its tile's occupant is
                                        // taken off, 6 to be let go of once it stops
};

// The array of them (MFC's CArray, 0x14 bytes)
class UnitListEntryArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read
    virtual int write(Stream *stream);                  // written
    virtual UnitListEntryArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    __forceinline void add(const UnitListEntry &element);   // MFC's Add
    int size() const { return count; }                      // GetSize
    UnitListEntry &operator[](int index) { return elements[index]; }

    typedef UnitListEntry Element;
    UnitListEntry *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The class it's of as it's let go of 
struct UnitListEntryArrayInUse {
    static const Vftable vftable;
};

// Units told what to do as one: a player's group, or those a script put
// together. It's a unit itself, and hands on what it's told.
class RegionArray;

class UnitList : public CActive {
public:
    virtual int make_numbered(int entry, int number);
    virtual int is_any_unit_seen_by(int players);

    static const Vftable vftable;
    UnitList *construct();              // the constructor
    void turn_places(int bits);         // all of its units let go of
    void make_first(int index);         // native_list_make_first's
    void send_to_places(int x, int y, int layer);   // sent to a point, in their places
    int let_go_of_unit(CountedObject *unit, int force, int told, int mark);  // a unit added to the list
    void let_go_and_tell(CActive *unit);        // CActive::own_leave_map's, as a unit in it goes
    int add_unit(CActive *unit);                // CActive::set_leader's, as the unit joins it
    void set_places_kept(int on);       // whether its units keep the places they have
    int change_script(GUID script);     // another script given to it
    // What it is by the values of its units (src/unitlist.cpp)
    void make_again(int entry, int number);
    void get_title(WideText *out);              // its title: its entry's, and its number
    void start_own_script(int which);   // one of the two scripts of its own
    void get_script_id(GUID *id);       // the script's id, or 0
    void give_command_to_each(UnitCommand *command);  // a command given to each one
    CActive *get_given_unit();          // the one given_index says
    void add_up(int *hp, int *max_hp, int *count, int *ammo);
    __forceinline void send(int i, const int &x, const int &y, const int &layer);
    int is_in_place(int index);         // whether a unit is in its place
    void let_go_of_those_standing();    // those that don't move out of it, and it gone if none is
                                        // left
    void own_add_script_commands(SelectionCommandArray *commands);  // its script's commands added
    int own_has_command(int slot);      // whether its script has a name for a command
    int is_afloat();                    // bit 2 of native_flags
    int is_flying();                    // and bit 0
    int has_repair_vehicle();           // whether one of them is a repair vehicle
    void place_in_rows();               // places given, four a row
    const int *slowest_speeds(CActive *unit);           // its speeds, by the kinds of ground
    void restore_occupants_for(CActive *);
    void restore_occupants();
    void unit_arrived(CountedObject *unit);     // told that a unit of it stands: it's there
    int asks_to_go_first(CActive *unit, CActive *other);            // whether another of the
                                        // group is only in its way for now: not one that has
                                        // arrived already
    int first_unit_x();                 // the first one's tile
    int first_unit_y();
    int first_unit_layer();
    void destruct();                    // the destructor
    void find_slowest_speeds();         // the slowest speeds found
    int own_command_state_text(int slot, WideText *out);  // a handler's text, if it has one
    void take_occupants_off(int found);  // the units no longer live dropped, what stands on
                                        // the others' tiles kept (if asked) and cleared
    int can_take_route(int index, unsigned __int64 route, int x, int y, int layer);  // whether
                                        // a unit can take a route from a tile
    int list_route_regions(RegionArray *regions, unsigned __int64 route, CActive *unit);
                                        // the regions a route goes through
    __int64 route_for(CActive *unit, RegionArray *regions);                 // the first one's
                                        // route, for one that can take it

    // Its own functions in the base's slots
    int own_read(Stream *stream);               // read, written
    int own_write(Stream *stream);
    UnitList *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void own_release_all();
    void own_leave_level(Level *level);
    int own_x_of_position();            // the middle of its units, x and y
    int own_y_of_position();
    void own_command_done(int done);    // its command done
    int own_is_object_enemy(MapObject *object);  // 87 to 90, as ScriptedUnit::own_is_object_enemy and the
                                                 // three
    int own_is_object_neutral(MapObject *object);  // after it
    int own_is_object_friend(MapObject *object);
    int own_is_object_seen(PlacedObject *object);
    int own_level_left();               // its level's edges
    int own_level_top();
    int own_level_right();
    int own_level_bottom();
    int own_distance_to(int x, int y);  // DistanceTo: from the first one
    void own_stop_moving();             // StopMoving
    int own_is_moving();                // IsMoving: whether one of them is
    int own_raises_ranks();             // whether one of them has
    int own_has_radar();
    int own_jams_enemies();
    int own_hides_friends();
    int own_set_leader(UnitList *list, int leaves_first);  // its units into another
    int own_give_command(UnitCommand *command);
    int own_tick(int bits);             // a tick: 0 once it has no units left
    void own_end_command(UnitCommand *command, int done);
    void own_set_cursors(class CursorTable *cursors); // as a vehicle's (Vehicle::own_set_cursors)
    void own_say_voice_at(int message, const Position *position);
    void own_say_voice(int message);
    void own_set_told(int on, int told);    // each one's too
    void own_change_player(PlayerPart *part, int given);  // ChangePlayer

    RunningScript *script;              // its script, running
    DWORD speeds[7];                    // its slowest units' speeds, by the kinds of ground
    UnitListEntryArray units;           // the list
    int given_index;                    // which one get_given_unit gives
    BYTE unknown_12c[4];
    __int64 first_unit_route;           // the first one's route
    int first_x;                        // where the first one is; still given once the list
    int first_y;                        // is empty (first_unit_x and those after it)
    int first_layer;
    int sent_x;                         // where it has been sent last
    int sent_y;
    int sent_layer;
    UnitCommand *list_command;          // its command, held (own_command_done)
    unsigned native_flags;              // bits 0 to 2 and 28 to 30 read and set by natives;
                                        // 8 at first
    int list_number;                    // its number, by which its part keeps the groups in
                                        // order (PlayerPart::add_group); -1 at first
    BYTE unknown_15c[4];
};

// The object at a tile, held, or none
extern "C" void __stdcall first_object_on(int x, int y, int layer, CountedObject **out);

// The same by other tests
extern "C" void __stdcall find_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall hittable_object_at(int x, int y, int layer, CountedObject **out);

// An object made of an entry, held; its part given unless it's 0,
// and set up if a is set. 0 if it couldn't be
extern "C" MapObject *__stdcall make_map_object(int entry, PlayerPart *part, int sets_up);

// Whether the script with the id is one for this kind of unit
extern "C" int __stdcall is_script_for_unit(CActive *unit, GUID id);

#endif
