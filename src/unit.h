// The units: the map's objects that the Command* script natives give
// commands to, through slot 346 (docs/HOOK.md, "The script natives"). Only
// CActive and the classes deriving from it have that slot: the other
// classes on the counted base stop at 329 slots or fewer.
//
// The comments' slot numbers and offsets, and the numbers in names as _s119,
// are the first game's, as the functions' addresses are; those in LS_ names
// are Lost Souls'.
//
// The slots are written by tools/vtable.py (0072b6fc 0073d150 --base
// 00730aec=0073d150): each class declares the slots it adds, named by the
// function in its own vtable, arguments counted from that function's ret N.
// Most hold default stubs (0x49bd90 fills 121, 0x547ac0 37, 0x5463a0 37),
// named again with _s<slot> where they repeat. Types are ours where our code
// calls the slot; the rest are ints until known. A slot whose function is
// worked out has the name of what it does: the script native that calls it
// and reports that name (GetHP), or the native named from it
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
    virtual int make_from_entry(unsigned a);  // its parameter entry given: 0 if it has no mesh
    virtual int set_up(int a);
    virtual void FUN_004a7da0();
    virtual int set_script(LoadedScript *script);
    virtual int fit_shield(int a);
    virtual int FUN_00547ac0_s11(int a);
    virtual int FUN_004769d0();
    virtual int put_at_tile(int a, int b, int c, int d, int e);
    virtual int release_all();
    virtual int leave_level(Level *level);                // a level going (CActive::own_leave_level)
    virtual void leave_map(int a);
    virtual BYTE answer_shot(CountedObject *object);         // a shot coming at it (0x49cd60)
    virtual int forget_target(CountedObject *object, CountedObject *other);     // 0x410b20's
    virtual int FUN_004a7da0_s19();
    virtual void set_lights(BYTE a);    // its +0x40 set
    virtual void get_position(int a, Position *position);       // its position, four times
    virtual void get_target_point(Position *position);      // a point of it, and
    virtual int nearest_target_point(const Position *from, Position *out);      // the one to
                                        // aim at from another (a weapon's, 0x453580)
    virtual int nearest_exit_point(const Position *from, Position *position);
    virtual CActive *vehicle();                 // the vehicle it is, or is part of (redraw_map_cell
                                        // calls its slot 318)
    virtual PlacedObject *visit_once(int which);        // the same for some of them
                                                        // (PlacedObject::own_visit_once)
    virtual MapObject *child(int index);                // one of what it holds, by its place (a
                                        // unit's weapons, 0 to 3), or 0: 0x4cba20 counts it
    virtual int put_child(MapObject *object, int index, int c);          // one put in its place
    virtual int remove_ammunition_object(int a);
    virtual int remove_child(MapObject *part, int b);       // a part of it (its +0x38) goes: b -1
    virtual int position_of_part(MapObject *part, Position *position);            // where a part is on it
    virtual int place_of_part(MapObject *part, BYTE *a, BYTE *b);
    virtual MapObject *mounted_object(int a);            // another's, taken off it by s35
                                        // and put there by s34 (0x423670)
    virtual int mount_object(MapObject *a, int b);
    virtual int unmount_object(int a);
    virtual int FUN_00630160_s36(MapObject *part, int place);
    virtual int is_on_flier();
    virtual PlayerPart *player_part();       // its player's part: GetNumberOfUnits'
    virtual int set_player_part(PlayerPart *part);      // its player's part set
    virtual int sight_range();
    virtual BYTE FUN_00546c40();        // a vehicle's +0x179
    virtual int tick(int a);
    virtual int move_by(WORD x, WORD y, BYTE a);        // moved by so much
    virtual int place_at(const Position *position, const BYTE *directions,
                         int a);        // put at a position, turned (0x41b270)
    virtual void FUN_004786d0(int a, int b, int c, int d);
    virtual WORD players_seeing();
    virtual int is_wall();
    virtual int is_flier_down();
    virtual DWORD FUN_00477680();
    virtual WORD GetHP();               // GetHP's and GetMaxHP's (+0x44 in PlacedObject)
    WORD FUN_005463b0();                // 49 to 61: none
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
    virtual void destroy(int a, int b);
    virtual void leave_track();
    virtual MapObject *leave_remains(int amount, int kinds);        // gone: what it leaves
    virtual int x_of_position();       // its position's x and y
    virtual int y_of_position();
    virtual CActive *find_unit_in_sight(int a, int b, int c, int d, int e);
    virtual int find_units_around(int a, int b, int c, const Position *position, int d);   // a unit's
                                        // next slot calls it with its own position
    virtual int find_units_around_it(int a, int b, int c, int d);
    virtual int FUN_004a7da0_s69();
    virtual int found_unit_count();
    virtual int start_found_units();
    virtual CountedObject *next_found_unit();
    virtual int clear_found_units();
    virtual CActive *find_nearest_enemy(int a);
    virtual CActive *find_nearest_enemy_of_kinds(int a, int b);
    virtual CountedObject *find_target(int a, int b);        // 0x4b74b0's
    virtual MapObject *find_nearest_artefact(int a, int b);  // an object, or 0
    virtual int Wait(int a);            // so many ticks: ScriptedUnit's action 1 (ScriptedUnit::own_wait)
    virtual int IsWaiting();            // in action 1's state (ScriptedUnit::own_is_waiting)
    virtual int command_done(int a);
    virtual int has_no_asked_action();
    virtual int get_player_number();
    virtual int get_player_colour();
    virtual int is_tile_unexplored(int a, int b, int c);
    virtual int FUN_00667c90_s84(int a, int b, int c);
    virtual int FUN_00667c90_s85(int a, int b, int c);
    virtual int FUN_00667c90_s86(int a, int b, int c);
    virtual int is_object_enemy(CountedObject *a);
    virtual int is_object_neutral(CountedObject *a);
    virtual int is_object_friend(CountedObject *a);
    virtual int is_object_seen(CountedObject *a);
    virtual int level_left();
    virtual int level_top();
    virtual int level_right();
    virtual int level_bottom();
    virtual int DistanceTo(int a, int b);   // to a point (ScriptedUnit::own_distance_to)
    virtual int mark_changed();
    virtual int set_script_name(const char *key);
    virtual const WCHAR *get_script_name();
    virtual int MoveToPoint(int a, int b, int c);   // the vehicles' action 2 (Vehicle::own_move_to_point)
    virtual int move_to_exact_point(int a, int b, int c);
    virtual int land_at_point(int a, int b, int c);
    virtual int land_at_exact_point(int a, int b, int c);
    virtual int fly_to_point(int a, int b, int c);
    virtual int fly_to_exact_point(int a, int b, int c);
    virtual int move_one_step_towards(int a, int b, int c);
    virtual int move_steps_towards(int a, int b, int c, int d);
    virtual int MoveToObject(CountedObject *a);     // its point as action 2, 3 or 5 (0x4b5ca0)
    virtual int StopMoving();           // the vehicles' action 10 (Vehicle::own_stop_moving)
    virtual int Land();                 // the vehicles' action 11 (Vehicle::own_land)
    virtual int turn_to_angle(int a);
    virtual int enter_supply_building();
    virtual int IsMoving();             // the vehicles' +4 bit 0x1000 (Vehicle::own_is_moving)
    virtual int is_entering_building();
    virtual int next_tile_x();         // and in tiles, with its layer
    virtual int next_tile_y();
    virtual int next_tile_layer();
    virtual int next_tile_angle();     // its +0x2e
    virtual int change_light_mode(int a);
    virtual int can_stand_on_tile(int a, int b, int c);
    virtual int is_on_ground();
    virtual int ask_for_supply();
    virtual int LS_00557310_s126();
    virtual int weapon_count();
    virtual int firing_kind_of_weapon(int a);
    virtual int range_of_weapon(int a);
    virtual int FUN_005463a0_s122(int a);
    virtual int fire_weapon_at_object(int a, CountedObject *b, int c);
    virtual void fire_weapon_at_tile(int a, int b, int c, int d, int e);
    virtual int check_shot_at_object(int a, CountedObject *b);
    virtual int check_shot_at_tile(int a, int b, int c, int d);
    virtual int set_weapon_seeks_targets(int a, int b);
    virtual int clear_weapon_target(int a);
    virtual int weapon_waits_for_ammunition(int a);
    virtual int FUN_005463a0_s130(int a);
    virtual int LS_00478fe0_s139(int a);
    virtual int FUN_0049bd90_s131();
    virtual int FUN_0049bd90_s132();
    virtual int FUN_0049bd90_s133();
    virtual int FUN_0049bd90_s134();
    virtual CountedObject *get_last_shooter();
    virtual int forget_last_shooter();
    virtual int set_followed(CountedObject *a);
    virtual int say_by_number(int a);
    virtual int direction_to_object(CountedObject *a);
    virtual int direction_to_tile(int a, int b, int c);
    virtual int weapon_direction_to_object(int a, CountedObject *b);
    virtual int weapon_direction_to_tile(int a, int b, int c, int d);
    virtual int FUN_005463a0_s143(int a);
    virtual int lacks_ammunition();
    virtual int FUN_0049bd90_s145();
    virtual int found_object_x();
    virtual int found_object_y();
    virtual int found_object_layer();
    virtual int set_makes_room(int a);
    virtual int makes_room();
    virtual int find_supply_place();
    virtual int supply_place_x();
    virtual int supply_place_y();
    virtual int supply_place_layer();
    virtual int supply_exit_x();
    virtual int supply_exit_y();
    virtual int supply_exit_layer();
    virtual int is_in_supply_building();
    virtual int is_supply_building_at(int a, int b, int c);
    virtual int start_laying();
    virtual int is_laying();
    virtual int has_mines();
    virtual int mines_left();
    virtual int can_lay_mine_at(int a, int b, int c);
    virtual int FUN_00478730(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00478730_s163(int a, int b, int c, int d, int e, int f);
    virtual int FUN_00478730_s164(int a, int b, int c, int d, int e, int f);
    virtual int lay_along_line(int a, int b, int c, int d, int e, int f);
    virtual int add_tile_to_lay(int a, int b, int c);
    virtual int clear_tiles_to_lay();
    virtual int has_tiles_to_lay();
    virtual int next_laying_x();
    virtual int next_laying_y();
    virtual int next_laying_layer();
    virtual int find_next_laying_tile();
    virtual int is_laying_area();
    virtual int FUN_0049bd90_s174();
    virtual int FUN_0049bd90_s175();
    virtual int FUN_0049bd90_s176();
    virtual int is_laying_tiles();
    virtual int FUN_004a7da0_s178();
    virtual int FUN_004a7da0_s179();
    virtual int FUN_0049bd90_s180();
    virtual int FUN_0049bd90_s181();
    virtual int set_harvest_building(CountedObject *a);
    virtual CountedObject *get_harvest_building();
    virtual int set_harvest_tile(int a, int b, int c);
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
    virtual CountedObject *FUN_0049bd90_s195();
    virtual CountedObject *FUN_0049bd90_s196();
    virtual int take_load();
    virtual int deliver_load();
    virtual int take_load_at_tile(int a, int b, int c);
    virtual int is_taking_load();
    virtual int is_delivering_load();
    virtual int carries_load();
    virtual int set_source_building(CountedObject *a);
    virtual CountedObject *get_source_building();
    virtual int source_place_x();
    virtual int source_place_y();
    virtual int source_place_layer();
    virtual int set_receiving_building(CountedObject *a);
    virtual CountedObject *get_receiving_building();
    virtual int receiving_place_x();
    virtual int receiving_place_y();
    virtual int receiving_place_layer();
    virtual int load_place_x(int a, int b, int c);
    virtual int load_place_y(int a, int b, int c);
    virtual int load_place_layer(int a, int b, int c);
    virtual CountedObject *FUN_0049bd90_s216();
    virtual CountedObject *FUN_0049bd90_s217();
    virtual CountedObject *FUN_0049bd90_s218();
    virtual CountedObject *find_nearest_load();
    virtual int repair_object(CountedObject *a);
    virtual int capture_object(CountedObject *a);
    virtual int paint_object(CountedObject *a, int b);
    virtual int improve_object(CountedObject *a);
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
    virtual int can_repair_object(CountedObject *a);
    virtual int can_capture_object(CountedObject *a);
    virtual int can_paint_object(CountedObject *a);
    virtual int can_improve_object(CountedObject *a);
    virtual int reaches_object(CountedObject *a);
    virtual int reaches_object_from(CountedObject *a, int b, int c, int d);
    virtual int repair_place_x(CountedObject *a);
    virtual int repair_place_y(CountedObject *a);
    virtual int repair_place_layer(CountedObject *a);
    virtual int set_paint_number(int a);
    virtual int set_improves_weapons(int a);
    virtual int set_improves_chassis(int a);
    virtual int set_improves_shield(int a);
    virtual int load_supplies();
    virtual int bring_supplies();
    virtual int is_loading_supplies();
    virtual int is_bringing_supplies();
    virtual int has_units_to_supply();
    virtual int set_loading_building(CountedObject *a);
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
    virtual int set_building_to_put(int a, int b, int c, int d, int e);
    virtual int set_ground_work(int a);
    virtual int get_work();
    virtual int can_work_here();
    virtual int can_work_from(int a, int b, int c);
    virtual int work_tile_x();
    virtual int work_tile_y();
    virtual int work_tile_layer();
    virtual int add_work_line(int a, int b, int c, int d, int e, int f);
    virtual int add_work_point(int a, int b, int c);
    virtual int can_work_at_point(int a, int b, int c);
    virtual int clear_work_points();
    virtual int work_point_x();
    virtual int work_point_y();
    virtual int work_point_layer();
    virtual int has_work_points();
    virtual int next_work_point();
    virtual int take_unit_at(int a, int b, int c);
    virtual int put_unit_at(int a, int b, int c);
    virtual int drop_unit_at(int a, int b, int c);
    virtual int is_taking_unit();
    virtual int is_putting_unit();
    virtual int is_dropping_unit();
    virtual int carries_unit();
    virtual int can_put_unit_at(int a, int b, int c);
    virtual int can_take_unit_at(int a, int b, int c);
    virtual int find_tile_to_put(int a, int b, int c, int d);
    virtual int found_put_tile_x();
    virtual int found_put_tile_y();
    virtual int found_put_tile_layer();
    virtual int set_taking_tile(int a, int b, int c);
    virtual int clear_taking_tile();
    virtual int set_putting_tile(int a, int b, int c);
    virtual int clear_putting_tile();

    int FUN_00536ae0();                 // the bit 0x20 of +0x10's +0x54
    static const Vftable vftable;

    // Made part of an object, unless it's one's already
    __forceinline void set_owner(MapObject *owner)
    {
        if (!owner || !parent)
            parent = owner;
    }
    MapObject *construct();             // the constructor
    void destruct();                    // the destructor
    MapObject *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    void own_release_held();            // its own function in the base's slot 5
    void position_on_map(Position *position);    // its position on the map, with those of
                                        // what it's a part of
    void FUN_00477650(BYTE *a);         // its +0x2e and those of what it's a part of, summed
    void set_flags(BYTE bits);          // bits of +0x1c set, at the tick at +0x24
    // Its position and its three angles, without what slot 42 does more
    void FUN_004a4790(const Position *position, const BYTE *directions);
    BYTE FUN_00477850();                // +0x1c, whose low four bits are read once
    void clear_flags(BYTE bits);        // bits of +0x1c cleared
    void set_timed_flags(BYTE bits);    // bits of +0x1c set, at the tick at +0x20
    void tell_and_destroy(int a, int b);  // slots 61 and 62

    void FUN_00536f20(Position *position);       // its words at +0x28 copied out
    BYTE *get_heading();                // its byte at +0x2e
    void FUN_0045ea60(BYTE direction);  // and set
    int own_read(Stream *stream);               // its own slots 1 and 2: read,
    int own_write(Stream *stream);              // written
    int FUN_00536f50();                 // whether +0x10's +0x7c is 0x10
    int FUN_00536f60();                 // whether +0x10's +0x7c is 0x19
    int LS_005380b0(unsigned bits);     // its +4's bits
    int LS_00537a50();                  // whether it's 0x1e

    unsigned entry_id;                  // its parameter entry: the group's index in the
                                        // high word, the entry's in the low (make_from_entry)
    DWORD *entry_values;                // that entry's values (ParameterEntry's), one a
                                        // field: a word, or a string by the entry's kinds
    Mesh *mesh;                         // its mesh, counted: the entry's value 1 names it
    MessageSoundArray *message_sounds;   // made from the entry's value 7 unless that's -1, counted
    BYTE timed_flags;                   // bits; the low four last 20 ticks from +0x20
                                        // (0x477850); its high four are kept in the unit's
                                        // +0xcf while bit 3 of +4 is set (0x411e50)
    BYTE unknown_1d[3];
    unsigned timed_flags_tick;          // the tick set_timed_flags set bits at
    Position position;                  // its position: cleared by the constructor (0x4767c0)
    BYTE heading;                       // 0x537520 returns it (through 0x537540); the
    BYTE tilt;                          // constructor clears the three
    BYTE roll;
    BYTE unknown_2d[3];
    MapObject *parent;                  // the object it's on or a part of (0x45e1b0), or 0
    union {
        BYTE animation_frames[4];       // the current frames of the mesh's four animations
        DWORD field_34_all;
    };
    BYTE lights_on;                     // the mesh's lights that shine: spots, then omnis, a bit
                                        // each (add_spot_lights, add_omni_lights); slot 20's argument
                                        // (CActive::own_set_lights) sets it: 0 or 0xff; 0xff from the
                                        // constructor
    BYTE unknown_39[3];                 // objects of this class alone are 0x44 bytes
                                        // (UnitPart's)
};

// A point's height, from the ground's under it
typedef int (__stdcall *Type_00547ba0)(Position *position);

class PlacedObject : public MapObject {
public:
    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitroot.cpp)
    int own_make_from_entry(unsigned entry);  // 6: made from a parameter entry
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void own_release_held();            // 5
    int own_put_at_tile(WORD x, WORD y, WORD z, BYTE facing, int a);  // 13: at a tile
    void own_leave_map(int a);          // 16
    PlacedObject *own_vehicle();        // 25: itself, while it's live
    PlacedObject *own_visit_once(int which);    // 26
    int footprint_at(int facing);       // its footprint, at a facing
    void own_move_by(int a, int b, int c);      // 41
    int own_place_at(const Position *position, const BYTE *directions, int how);        // 42
    WORD own_max_hp();                  // 49: +0x46
    void join_numbered_objects();       // in a multiplayer game, put among the objects by
                                        // their number (src/objectmap.cpp), 291's
    void FUN_0054c140();                // and taken out
    void FUN_005474c0();                // its player counted in its cell
    void show_on_tile(BYTE a, int x, int y, int layer, int b);
    // What stands on a tile set, and so high above it; and how far that is
    // over 0x180 (src/unitroot.cpp)
    void set_tile_occupant(int what, int x, int y, int layer, int height);
    void FUN_0054be60(int on, int x, int y, int value);
    int settle_on_ground(Position *position, BYTE *facing, int a, int b);

    PlacedObject *construct();          // the constructor
    PlacedObject *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    void destruct();                    // the destructor
    int FUN_00548560(UnitPart *part, int index);        // one of +0x48 let go of
    int FUN_005485f0(int index);        // one, or with -1 all of them
    int footprint_bits_at(int x, int y, unsigned layer);  // whether it stands on the tile
    int stands_on(int x, int y);        // whether its footprint has the cell
    int FUN_005484b0(int a, int b, int c);  // a part added, at the first free place
    // Which sides of a footprint's tiles a tile is on, by bit
    BYTE FUN_005486d0(DWORD footprint, int x, int y);
    // The function that gives a point's height, by the kind of ground
    Type_00547ba0 FUN_00547ba0(int kind);
    // Its place, and where one of its mesh's slots is, turned as it is
    void own_get_position(int slot, Position *out);     // 21: the slot, from 24 on
    void own_get_target_point(Position *out);           // 22: as high as its mesh there
    int own_nearest_target_point(const Position *from, Position *out);  // 23: the slot 24
    int own_nearest_exit_point(const Position *from, Position *out);    // 24: the slot 28
    // How far a point is from its footprint, turned: the first with its own
    // place and facing put in
    int distance_to_footprint(int a, int b, int c);
    int FUN_0054a420(int x, int y, int layer, BYTE facing, int a, int b, int c);
    int FUN_0054a5c0(const Position *from, int kind, Position *found);
    // a tile of those around it found, for something at a point: 0 for none
    int FUN_0054a610(const Position *from, int kind, int c, int d, int e, int f,
                     Position *found);
    int FUN_0054a660(int x, int y, int layer, BYTE facing, const Position *from,
                     int kind, int c, int d, int e, int f, Position *found);
    BYTE FUN_0054b2a0(int a, int b, int c);
    // where to stand to build it at a place, from a point: 0 for nowhere
    int FUN_0054ad70(int x, int y, int layer, BYTE facing, const Position *from, int kind,
                     int height, int a, int b, int c, int d, Position *found);
    // the way to a point beside its footprint, in 256ths of a turn
    BYTE FUN_0054b2e0(int x, int y, int layer, BYTE facing, int a, int b, int c);
    WORD own_get_hp();                  // 48: the hit points
    WORD own_players_seeing();          // 44: +0x60
    int own_take_shot(Shot *shot, const Position *position, int b, int amount,
                      int kinds, int *held, int now);   // 60: hit by a shot
    void FUN_0054b6b0(WORD hp);         // the hit points set
    virtual int FUN_0054bcc0(int a, int b, int c, int d);
    virtual void put_from_save();
    virtual int FUN_005463a0_s292(int a);
    virtual int FUN_00546c40_s294();
    virtual int is_selected();
    virtual int FUN_00546c50();
    virtual int is_numbered();
    virtual void FUN_00549f90(int slot, Position *out);         // the slot, from 28 on
    virtual void FUN_0054a070(const Position *position, int slot);       // what leaves its
                                        // entry's puffs made there, or on the slot
    virtual int take_hit(const Position *position, int b, int amount, int kinds);
                                        // hit at a position (DamageArea, damage_area)
    virtual int FUN_0054a260(int amount);
    virtual int can_be_hit();
    virtual int set_seen_by_player(int a);
    virtual int is_seen_by(WORD bits);      // whether players with the bits (+0x30) see it
    virtual int FUN_004be0c0(int a);
    virtual int FUN_005463a0_s306(int a);
    virtual int FUN_005463a0_s307(int a);
    virtual int LS_004ede90();
    virtual void set_seen_by(WORD players);     // a building's two objects' (Building::own_seen_by_more)
    virtual int seen_by_more(int a);
    virtual int FUN_00547ac0_s310(int a);
    virtual int FUN_00547ac0_s311(int a);
    virtual int FUN_004a7da0_s312();
    virtual int FUN_00547ac0_s313(int a);
    virtual int FUN_00547ac0_s314(int a);
    virtual int FUN_00547ac0_s315(int a);
    virtual int FUN_0049bd90_s316();
    virtual int FUN_0054b700();
    virtual int show_on_tiles(int a);
    virtual void leave_ways();          // taken off the ways between tiles
    virtual void FUN_00547a70();
    virtual int get_far_end(Position *position);
    virtual int FUN_0054b720_s322(CountedObject *object, const Position *position,
                                  int direction, int d, int e);     // 0x41df00's
    virtual int FUN_0049bd90_s323();
    virtual int FUN_0049bd90_s324();
    virtual int FUN_00547ac0_s325(int a);
    // What stands on its footprint's tiles set; -1 where it stands, or as it
    // faces
    virtual void set_footprint_tiles(int what, int x, int y, int layer, int facing);

    BYTE own_answer_shot(CountedObject *object);  // 17: Lost Souls' own
    void LS_005477a0(const Position *position);         // its position set, nothing else
    int height_on_tile(int x, int y, int layer);  // the height of the ground at a tile
    int LS_0054c0a0();                 // its +0x64

    WORD hit_points;                    // the hit points: slot 48 (own_get_hp), GetHP's
    WORD max_hit_points;                // the most it can have, without its rank's (0x410220)
    UnitPart *parts[3];                 // counted; each one's +0x38 is this object
    int field_4c[2];                    // by own_visit_once: the last value it saw of a counter
    int is_one_tile;                    // whether its footprint is one tile (CActive::own_make_from_entry):
                                        // an order for one takes 1 of the room, else 3
                                        // (OrderedVehicle::construct)
    WORD seen_by;                       // the players who see it, by bit; with +0xc4, a
                                        // building's +0x130 is the two together
    BYTE unknown_5a[2];
    int last_damage_puffs_tick;
    BYTE cover;                         // halved as it turns (0x4233c0)
    BYTE unknown_61[3];
    DWORD object_number;                // -1 from the constructor (0x546520); what the
                                        // multiplayer encoder (GameInterface::encode_command) sends for a
                                        // unit
};

class CActive : public PlacedObject {
public:
    virtual int FUN_004c62b0_s327(Position *position, BYTE *facing, int down);
    virtual int FUN_005e4480_s328(CActive *building, const Position *position);
    virtual int FUN_005e4480_s329(CountedObject *a, int b);
    virtual void FUN_00410c40(Position *position, int *facing);       // 0x536e90's
    virtual int best_weapon_range(Position *position, int *b);
    virtual int FUN_00547ac0_s332(CActive *vehicle);
    virtual int FUN_00547ac0_s333(CActive *vehicle);
    virtual int FUN_00547ac0_s334(CActive *vehicle);
    virtual int FUN_005463a0_s335(ScriptedUnit *vehicle);
    virtual void FUN_004152c0(Position *position, BYTE *facing);
    virtual int FUN_0049bd90_s337();
    virtual int FUN_005463a0_s338(CountedObject *weapon);
    virtual int FUN_005463a0_s339(CountedObject *weapon);
    virtual int FUN_00630160_s340(CountedObject *weapon, CountedObject *target);
    virtual int FUN_00630160_s341(CountedObject *weapon, int b);
    virtual int FUN_005463a0_s342(int a);
    virtual void fill_weapon(MapObject *weapon);
    virtual int set_leader(UnitList *list, int b);           // 0x4c6130's, a unit and 1
    virtual int FUN_0040df50(UnitList *list);
    virtual int give_command(UnitCommand *command);          // a command given: the Command* natives'
    virtual int FUN_0049bd90_s347();
    virtual int take_command(UnitCommand *command);     // a command carried out
    virtual void end_command(UnitCommand *command, int done);
    virtual int set_cursors(class CursorTable *cursors);            // the cursors it has here
    virtual void LS_00415d10(BYTE a);   // its +0xc8 set
    virtual int get_recycle_percent();  // and given
    virtual int FUN_00415120();
    virtual int longest_weapon_range();
    virtual int FUN_00411b00(int a);
    virtual void LS_0040ed90();         // what it sees marked, on the surface or in a tunnel
    virtual int FUN_004a7da0_s354();
    virtual void FUN_00411e50();
    virtual void FUN_00411e70();
    virtual void FUN_00410720(int a, const Position *position);
    virtual void FUN_00410690(int a);
    virtual void set_told(int on, int told);
    virtual int ChangePlayer(PlayerPart *player, int b);       // ChangePlayer's and GiveTo's (b 1)
    virtual int add_script_commands(SelectionCommandArray *commands);  // the commands it can be given added
    virtual int has_command(int a);
    virtual int FUN_00630160_s362(int slot, WideText *out);

    static const Vftable vftable;

    // Its own functions in the base's slots (src/unitbase.cpp)
    // The nearest of its player's buildings of a kind (their +0xfc), one
    // whose +0x114 is set sooner than one whose isn't
    Building *nearest_building_of_kind(int kind);
    // The same, but in turn one of those not half as far again as that one
    Building *FUN_00413240(int kind);
    // The unit or object around it (cells within a radius) that's the best by
    // one measure, of the kinds and players wanted
    CActive *own_find_unit_in_sight(int kinds, unsigned players, int measure, int layers, int radius);
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    CActive *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    void own_release_held();            // 5
    int own_make_from_entry(int a);     // 6: made from a parameter entry
    void own_set_up(int a);             // 7
    void own_fit_shield(int shield);    // 10: its shield's entry chosen
    void FUN_0040d860(int a);           // 11
    int FUN_0040d870();                 // 12
    void own_release_all();             // 14
    void own_leave_map(int a);          // 16
    BYTE own_answer_shot(CountedObject *object);  // 17
    void FUN_00411e20();                // 19
    void own_set_lights(int a);         // 20
    MapObject *own_child(int index);            // 27: a weapon
    int own_put_child(MapObject *weapon, int index, int b);         // 28: one put in place
    int own_remove_ammunition_object(int index);  // 29: one let go of, or with -1 all of them
    int own_remove_child(MapObject *weapon, int index);     // 30: that one
    void own_position_of_part(MapObject *weapon, Position *out);    // 31
    void own_place_of_part(MapObject *weapon, BYTE *a, BYTE *b);    // 32
    MapObject *own_mounted_object(int index);   // 33 to 36: the same for +0x88
    int own_mount_object(MapObject *object, int index);
    int own_unmount_object(int index);
    int FUN_0040d4a0(MapObject *object, int index);
    int own_set_player_part(PlayerPart *part);  // 38: its player's part set
    int own_sight_range();              // 39
    WORD own_players_seeing();          // 44
    WORD own_max_hp();                  // 49: the most hit points, with its rank's
    WORD own_get_shield();              // 50: the shield
    WORD own_max_shield();              // 51: the most shield
    WORD own_rank();                    // 52: the rank, with slot 313's
    WORD own_max_rank();                // 53: the highest rank
    WORD own_get_temperature();         // 54: the temperature
    WORD own_max_temperature();         // 55: the most
    WORD own_get_electronics();         // 56: the electronics
    WORD own_max_electronics();         // 57: the most
    WORD own_get_ammo();                // 58: the ammunition
    WORD own_max_ammo();                // 59: the most
    void own_be_destroyed();            // 61
    void own_leave_track();             // 63
    MapObject *own_leave_remains(int a, int b);     // 64
    int FUN_0040d2f0();                 // 81: +0x98, or its player's colour
    void set_changed();                 // 96: bit 8 of +4 set
    CountedObject *own_get_last_shooter();  // 135: +0xd0
    void own_forget_last_shooter();     // 136: let go of
    int own_lacks_ammunition();         // 144
    void own_put_from_save();           // 291
    BYTE FUN_0040d2e0();                // 294: +0xca
    int FUN_00410680();                 // 295: bit 7 of +4
    int Hit(const Position *position, int b, int amount, unsigned kinds);          // 300: hit
    int HitByLaserWall(int amount);       // 301: hit by a laser wall
    void own_set_seen_by_player(int a);  // 303
    int own_is_seen_by(WORD bits);     // 304
    int FUN_00410490(WORD bits);       // 306
    int FUN_004104c0(WORD bits);        // 307
    void own_seen_by_more(WORD bits);   // 309
    void FUN_00410560(WORD bits);       // 310
    void FUN_00410570(WORD bits);       // 311
    void FUN_00410590();                // 312
    void FUN_004105a0(BYTE a);          // 313
    void FUN_004105d0(BYTE a);          // 314
    void FUN_00410610(BYTE a);          // 315
    void FUN_00410380(int a);           // 325: the temperature around it changed

    // Its other functions
    CActive *construct();               // the constructor
    void destruct();                    // the destructor
    void own_leave_level(Level *level);         // its slot 15
    int number_of_weapon(MapObject *weapon);    // a weapon's number: twice its index,
                                        // one more for the weapon's own; -1 not its
    void switch_lights_by_time();       // its lights by the time of day
    BYTE repaired_by();
    void cool();                        // the parts of the ticks, inline in both
    void move_with(int a);
    int recover(int a);
    void recharge();
    // uncover_around's: for the players with the first bits, and those with the others
    void uncover_around(WORD players, WORD others, int a);  // on the surface
    void FUN_0040f650(WORD players, WORD others, int a);    // and in a tunnel
    // Whether each tile it samples on the straight line between two points has
    // the bit 19: is dug
    static int __stdcall FUN_0040fc20(int x, int y, int to_x, int to_y);
    int FUN_0040ff20(WORD hp, int electronics, int both);   // repaired by so much
    void FUN_00410200();                // the electronics whole again
    void say_message_at(int message, Position *position, int a);
    void FUN_00410800();                // short of money: message 5 in the base, 4 in the mission
    void FUN_00410840();                // the messages 7 and 6, the same way
    void FUN_00410890(int x, int y);    // the message 0x15 at a cell, to its allies too
    void count_destroyed(CActive *other);       // it has destroyed the other
    // A weapon's slot 18, by number
    void FUN_00410b20(int number, CountedObject *object, CountedObject *other);
    int rank_value(int column);         // a value of its rank's (g_rank_values)
    int FUN_00410c30();                 // +0xce: 0, 1 or 2, a command 7's kind (0x4ca340)
    int find_better_shield();           // whether its player has a better shield for it
    int FUN_00410cf0();                 // that shield's entry, or -1
    int FUN_00411280();                 // whether its player has a better weapon for it
    int FUN_00411330();                 // whether its player has a better one of it
    int FUN_00411370();                 // whether it has a weapon of the kind 0x1002
    void buy_better_shield();           // the better shield bought
    void FUN_00411b30(int shield);      // a shield bought, or with -1 taken off
    void FUN_004113b0();                // what 0x52ee90 has done for bit 0 of +0x19c
    void FUN_00411ce0();                // made the better one of its player's
    void own_change_player(PlayerPart *part, int b);    // 360: ChangePlayer's
    void FUN_00414ec0();
    void uncover(int x, int y, int layer, unsigned players, int told);
    void meet(CActive *object, const Position *at);
    CActive *own_find_nearest_artefact(unsigned kinds, int radius);  // 80: the nearest artefact of
                                        // the kinds, by its values' +0x60
    CActive *own_find_target(BYTE kinds, int radius);       // 79: what to fire at
    void own_find_units_around(int kinds, int players, int layers, const Position *position,
                     int radius);       // 70: g_found_units filled
    int own_find_units_around_it(int a, int b, int c, int d);  // 71: slot 70 from its own position
    void FUN_0040fd00(int x, int y, int a);
    int LS_0040e020();                  // +0xd0
    int LS_004104a0();                  // 338: bit 2 of its values' +0x4c clear
    int LS_00415740();                  // whether it has a weapon that fires as 10
    int is_in_level(int x, int y, int layer);   // whether a point is in its level
    int FUN_00414e20(int a);            // whether it's 0 to 3
    int FUN_00414e40(int id);           // whether an entry is one of its race's kind 4
    void FUN_00414f00(Position *position, int *facing);
    int FUN_00414fe0();                 // whether it can fire at once (Vehicle::own_ask_for_supply)
    int own_found_unit_count();         // 69 to 74: those found (g_found_units), one by one,
    int own_start_found_units();        // the first again, and all dropped
    CountedObject *own_next_found_unit();
    void own_clear_found_units();
    SortedFoundUnitArray *FUN_00413fa0();  // the array 74 to 78 find others in
    CActive *own_find_nearest_enemy(int a);         // 74 and 75: slot 67, with 1, 1, 15
    CActive *own_find_nearest_enemy_of_kinds(int a, int b);
    int FUN_00415240();
    int FUN_004154f0();                 // RegenerateAmmo's, for weapons with bit 8 of +0x78
    int FUN_00415640();                 // and for those without it
    CountedObject *FUN_00414990(int radius);    // the nearest thing on the ground that can be
                                        // taken (its values' bit 5 of +0x54), cells around it
    int FUN_00415750(int shield);       // a shield given, up to the best it takes
    UnitList *get_leader();             // its +0x74 (0x537480)
    int FUN_00537280();                 // 0x5372f0's
    // Whether it flies, inline: its parameters' bits 3 to 5 are 3, 4 or 5
    int flies()
    {
        DWORD kind = entry_values[38] >> 3 & 7;
        return kind == 3 || kind == 4 || kind == 5;
    }
    void set_light_mode(BYTE a);        // its +0xce set (0x4c5bf0's)
    void FUN_0040deb0(int player);      // Repaint's, with a player's number
    int FUN_004152f0();                 // RegenerateHP's
    int FUN_00415310();                 // RegenerateTemperature's
    int FUN_00415340();                 // RegenerateElectronics'
    int FUN_00415370();                 // RegenerateShield's
    int FUN_004153b0();                 // RegenerateAmmo's
    void say_message(int message, int a);   // its part's message (PlayerPart::say)
    int FUN_00535fa0(GUID script);      // the command 0x123's, for a vehicle
    void FUN_00410d60(int a, int b, int c, int d);     // the command 0x11b's
    void FUN_0040c7a0();                 // its slot 8 (the base's own call of it)
    int own_take_shot(Shot *shot, const Position *position, int b, int amount,
                      int kinds, int *held, int now);   // 60: hit by a shot; 1 if it's gone
    int own_tick(int a);                // 40: its tick; 0 while it's stopped
    int FUN_0040eaf0(int a);            // the tick of an artefact's carrier: without its
                                        // base's, its command and its weapons

    PlayerPart *owner_part;             // its player's part (slot 38, own_set_player_part); while 0,
                                        // a building looks for no source (Building::next_source_reaching)
    UnitList *leader;                   // the unit whose list it's in, or 0 (set_leader)
    MapObject *ammunition_objects[4];   // counted (the constructor 0x40bb80 sets each to
                                        // 0x72b6d8's): the ammunition, slot 58 (own_get_ammo),
                                        // is the sum of their slot 58s
    MapObject *mounts[4];               // set and counted the same way
    int field_90;                       // slots 11 and 12's
    MessageSoundArray *voice;            // counted: by its values' +0x5c, if its player
                                        // has any (+0x50, own_set_up)
    BYTE paint_number;                  // a player's number, as its part's +0x20 gives it
                                        // (Repaint's, 0x40deb0)
    BYTE unknown_99;
    WORD electronics;                   // the electronics: slot 56 (0x410300), GetElectronics'
    WORD max_temperature;               // the most temperature it takes (its values' +0x44)
    WORD temperature;                   // the temperature: slot 54 (own_get_temperature), GetTemperature's
    WORD surrounding_temperature;       // the temperature around it, which +0xa6 is set to
    BYTE overheat_ticks;                // 10 as it's hotter than that; 0 not
    BYTE unknown_a3;
    int is_shield_on;                   // while 0, the shield (slot 50, own_get_shield) reads 0
    int shield_entry;                   // its shield's entry in the group its values' +0x64
                                        // names, or -1 (own_fit_shield)
    WORD shield;                        // the shield, while +0xac isn't 0: GetShield's
    WORD max_shield;                    // the most shield it has
    signed char shield_flash;           // +0xb9 as the shield is hit, from its entry's +8
    signed char shield_ticks;           // 0 while the shield is whole
    BYTE unknown_b2[2];
    int shield_cost;                    // what its shields have cost (0x411b30); 0x4cba20
                                        // takes it off its entry's value 0
    WORD destroyed_count;               // how many enemies it has destroyed (count_destroyed)
    BYTE rank;                          // its rank by them, 0 to 8 (0x740fd0's)
    BYTE unknown_bb;
    WORD seen_by_before;                // +0x60 as it was before (own_set_seen_by_player)
    WORD field_be;                      // players by bit: slot 311 sets them
    WORD field_c0;                      // +0xc6 as it was before
    BYTE weapon_flags;                  // bit 0: it has a weapon (a 0x102 at +0x78)
    BYTE field_c3;                      // bits 0 to 3 set by slots 312 to 315, moved to
                                        // 4 to 7 by slot 303; with 0 or 4, commands
                                        // are ignored (ScriptedUnit::own_give_command)
    WORD field_c4;                      // four bits each: slots 313, 314 and 315's
    BYTE light_mode;                    // 1 or 2: slot 20 called with 0xff or 0 (set_light_mode)
    BYTE kept_timed_flags;              // +0x1c's high bits, kept (0x411e50)
    BYTE recycle_percent;                  // slots 382 and 383 set and give it; saved
    BYTE unknown_c9[3];
    CountedObject *held_target;         // an object, held (slots 135 and 136)
    unsigned last_hit_tick;             // the tick it was last hit by someone (0x40da00)
    UnitCommand *command;               // the command it's carrying out, held: end_command
                                        // takes the next from +0xdc's
    unsigned command_flags;             // bit 2: carrying out +0xdc's commands; bit 3: they
                                        // repeat, each kept once done (end_command)
    CommandArray commands;              // its commands, in turn (end_command)
    int command_index;                  // the one of them being carried out: -1 none, -2
                                        // the first next (end_command)
};

// The null object the game stores in a HeldCounted it clears: 0, in .rdata
static CountedObject *const g_null_object_unit = 0;

// What a unit with a script is asked to do next (0x14 bytes; constructor
// 0x535210, destructor 0x535270): an action, by its number. The base's
// setters (ScriptedUnit::start_action, 0x535e40, ScriptedUnit::start_action_at_point,
// ScriptedUnit::start_action_at_point_with) take the number and the words each needs; the vehicles' slot 365
// (Vehicle::own_take_up_action) takes up actions 2 to 12 and the base's (ScriptedUnit::take_up_action) action
// 1.
struct UnitAction {
    UnitAction *construct();            // the constructor: no object, the rest not set
    void destruct();                    // the destructor
    UnitAction &FUN_0043bc50(const UnitAction &other);          // copied, its object held

    WORD action;                        // the action; 0 none
    WORD x;                             // a point: x, y and z (tiles; z the layer,
    WORD y;                             // 0 or 1), as CActive::is_in_level checks them; the
    WORD z;                             // vehicles' destination (0x4a8a40)
    WORD field_8;
    WORD field_a;
    WORD field_c;
    WORD value;                         // action 1's ticks; action 9's one word
    HeldCounted action_object;          // an object (0x535cf0 holds it)
};

// A unit with a script (0x11c bytes; constructor 0x535190): the base of the
// vehicles' classes (Vehicle and the five deriving from it). The
// slots are written by tools/vtable.py (0073619c 0072b6fc).
class ScriptedUnit : public CActive {
public:
    virtual int tick_fall();
    void FUN_004a7da0();                        // Vehicle's in that slot: nothing
    virtual int carry_out_action();     // its action's tick: 1 while it waits (state 1)
                                        // or does nothing (0); the vehicles' Vehicle::own_carry_out_action
                                        // carries out the rest
    virtual void take_up_action();       // the action asked for taken up (0x535db0)
    virtual void stop_action();
    virtual void set_done(int a);        // 0 as it starts waiting, 1 as it's done: the
                                        // bit 0x800000 of +4 set and cleared

    static const Vftable vftable;

    ScriptedUnit *construct();          // the constructor
    void destruct();                    // the destructor
    ScriptedUnit *own_deleting_destructor(unsigned flags);  // the deleting destructor, slot 3

    // Read, written (slots 1 and 2), let go of by a level (slots 5, 14, 15)
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    void own_release_held();
    void own_release_all();
    void own_leave_level(Level *level);

    // The base's slots 360 (ChangePlayer), 346 (a command given), 347
    // (whether it's carrying one out) and 79 (the command done)
    void own_change_player(PlayerPart *player, int b);
    int own_give_command(UnitCommand *command);
    int FUN_00535940();                 // +0xcb's bits 0 and 4: whether commands are ignored
    int FUN_00535950();
    void FUN_005359e0(UnitCommand *command);
    void own_command_done(int a);

    // The script, another by its file's id
    int FUN_00535fa0(GUID id);
    void FUN_00536110(GUID *id);        // the script's id, or 0
    int FUN_00536560(int slot, WideText *out);            // slot 362: a command's name

    // The base's slots 82 to 95: its player's number, what its player sees
    // of a point, whose side an object is on, the level's edges, a distance
    int own_get_player_colour();
    int own_is_tile_unexplored(int x, int y, int z);
    int FUN_005368a0(int x, int y, int z);
    int FUN_00536950(int x, int y, int z);
    int FUN_005369e0(int x, int y, int z);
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
    void own_add_script_commands(SelectionCommandArray *commands);  // slot 361: its script's commands added
    void own_set_script_name(const char *key);  // LS 101: its name given, by its key
    int own_has_command(int command);   // whether its script has one, 5 to 0x8a
    int own_recycle_percent();          // slot 383: its +0xc8, its part's if that's none

    // Its own functions in the base's slots 9 (its script given), 8 and 40
    // (its tick), and its script's events with 0 to 2 arguments
    void own_set_script(LoadedScript *script);
    void FUN_005358a0();
    int own_tick(int a);
    void call_script_event(int event);
    void call_script_event_with(int event, int a);
    int FUN_005359a0(int event, int a, int b);
    void FUN_005359c0(int event, int a, int b);

    // Its own functions in the base's slots 77 (Wait), 78 (IsWaiting) and
    // 80 (whether no action is asked for)
    void own_wait(int ticks);
    int own_is_waiting();
    int own_has_no_asked_action();

    // Its action: one asked for with what it needs, the state it's in
    void start_action(WORD action);
    void FUN_00535e40(WORD action, WORD e);
    void start_action_at_point(WORD action, WORD x, WORD y, WORD z);
    void start_action_at_point_with(WORD action, WORD x, WORD y, WORD z, WORD e);
    void FUN_00535e80(WORD action, CountedObject *object);      // with an object
    void FUN_00535eb0(WORD action, CountedObject *object, WORD e);      // and one word
    void take_up_when_idle();           // taken up at once while it's in state 0
    void FUN_00535ca0();                // action 1 taken up: the ticks, state 1
    void FUN_00535cf0(UnitAction *out);     // the action copied out, and none asked for
    void set_action_state(int state);   // the state set, and the action asked for taken up
    int FUN_00535be0();                 // whether one is asked for
    void set_state(int state);
    void set_flags(DWORD bits, int on);     // bits of +4 set or cleared

    int get_state();                    // the state
    int FUN_00535c90();                 // the action asked for

    RunningScript *script;              // its script, running
    int action_state;                   // its action's state: 0 none, 1 waiting
                                        // (action 1), 2 to 7 the vehicles' (Vehicle::own_carry_out_action)
    HeldCounted command_in_hand;        // the command it's carrying out for its script; the AI gives
                                        // new work only while it's none (0x580070)
    UnitAction asked_action;            // the action asked for, until it's taken up
    int wait_ticks;                     // ticks left to wait (0x535c00)
    WideText unit_name;                 // its name (own_put_from_save takes the parameters')
};

// An element of UnitList's list (0x18 bytes; UnitList::let_go_of_unit adds one): a
// unit, counted, and what goes with it
struct UnitListEntry {
    UnitListEntry() : listed_unit(0) {}
    // Copied and assigned with its unit held, and released when done, as
    // the game has it inline (0x4c6970 swaps two)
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
    UnitListEntry *FUN_004c71f0(const UnitListEntry *other);    // the same out of line

    CActive *listed_unit;               // the unit, held
    Type_006ff990 place_offset;         // its place in the list, in tiles from the first's
                                        // (0x4c6830 and 0x4c6870 give x and y, 0x4c67e0
                                        // sets them)
    int occupant_here;                  // what stood on its tile, and on the one it steps
    int occupant_ahead;                 // to, while UnitList::put_occupants_back has them cleared
    int state_bits;                     // bits: 2 it's where it was sent, 4 0x4c5b40's, 5
                                        // 0x4c59f0's, 6 to be let go of once it stops
};

// The array of them (MFC's CArray, 0x14 bytes; vtable 0x733b48)
class UnitListEntryArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004c6bf0(Stream *stream);           // read
    virtual int FUN_004c6dc0(Stream *stream);           // written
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

// The class it's of as it's let go of (vtable 0x733b58)
struct UnitListEntryArrayInUse {
    static const Vftable vftable;
};

// A kind of unit with a list of others (0x160 bytes; constructor 0x4c12d0).
// The natives registered after the type at -0x21c get one (285 to 310).
// The slots are written by tools/vtable.py (00733594 0072b6fc).
class RegionArray;

class UnitList : public CActive {
public:
    virtual int FUN_004c1520(int a, int b);
    virtual int FUN_004c14c0(int a);

    static const Vftable vftable;
    UnitList *construct();              // the constructor
    void FUN_004c6b00(int bits);        // 0x4c40e0 hands it bits 5 to 7
    void make_first(int index);         // native_list_make_first's
    void send_to_places(int x, int y, int layer);   // sent to a point, in their places
    int let_go_of_unit(CountedObject *unit, int a, int b, int c);   // a unit added to the list
    void FUN_004c4150(CActive *unit);           // CActive::own_leave_map's, as a unit in it goes
    int FUN_004c2a70(CActive *unit);            // CActive::set_leader's, as the unit joins it
    void FUN_004c54b0(int on);          // 0x4c5540's: bit 0 of each one's +0x14, its place
                                        // in the list 0, 0 as it's set
    int FUN_004c1880(GUID script);      // the command 0x123's
    // What it is by the values of its units (src/unitlist.cpp)
    void FUN_004c1560(int entry, int number);
    void FUN_004c15a0(WideText *out);           // its title: its entry's, and its number
    void FUN_004c1820(int which);       // one of the two scripts of its own
    void FUN_004c19a0(GUID *id);        // the script's id, or 0
    void FUN_004c2820(UnitCommand *command);        // each one's slot 346
    CActive *FUN_004c2f70();            // the unit at +0x128
    void FUN_004c2eb0(int *hp, int *max_hp, int *count, int *ammo);
    __forceinline void send(int i, const int &x, const int &y, const int &layer);
    int is_in_place(int index);         // whether a unit is in its place
    void LS_004c36d0();                 // those that don't move out of it, and it gone if none is
                                        // left
    void own_add_script_commands(SelectionCommandArray *commands);  // slot 361: its script's commands added
    int own_has_command(int slot);      // whether its script has a name for a command
    int LS_004c4970();                  // bit 2 of +0x154
    int LS_004c50f0();                  // bit 0
    int has_repair_vehicle();           // whether one of them is of the kind 0x20c00101
    void FUN_004c5160();                // places given, four a row
    const int *FUN_004c5400(CActive *unit);             // its speeds, by the kinds of ground
    void FUN_004c5ae0(CActive *);
    void FUN_004c3680();
    void FUN_004c5af0(CountedObject *unit);     // a unit's bits 2 set and 4 cleared
    int FUN_004c5b40(CActive *unit, CActive *other);                // bit 4 set, unless
                                        // the other has bit 2: 0 then, or if it isn't
                                        // in the same list
    int first_unit_x();                 // the first one's tile
    int first_unit_y();
    int first_unit_layer();
    void destruct();                    // the destructor
    void find_slowest_speeds();         // the slowest speeds found
    int FUN_004c32c0(int slot, WideText *out);            // a handler's text, if it has one
    void put_occupants_back(int found);  // the units no longer live dropped, what stands on
                                        // the others' tiles kept (if asked) and cleared
    int can_take_route(int index, unsigned __int64 route, int x, int y, int layer);  // whether
                                        // a unit can take a route from a tile
    int list_route_regions(RegionArray *regions, unsigned __int64 route, CActive *unit);
                                        // the regions a route goes through
    __int64 FUN_004c59f0(CActive *unit, RegionArray *regions);              // the first one's
                                        // route, for one that can take it

    // Its own functions in the base's slots
    int own_read(Stream *stream);               // 1 and 2: read, written
    int own_write(Stream *stream);
    UnitList *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    void own_release_all();             // 14
    void own_leave_level(Level *level);         // 15
    int own_x_of_position();            // 65 and 66: the middle of its units, x and y
    int own_y_of_position();
    void own_command_done(int a);       // 79: its command done
    int own_is_object_enemy(MapObject *object);  // 87 to 90, as ScriptedUnit::own_is_object_enemy and the
                                                 // three
    int own_is_object_neutral(MapObject *object);  // after it
    int own_is_object_friend(MapObject *object);
    int own_is_object_seen(PlacedObject *object);
    int own_level_left();               // 91 to 94: its level's edges
    int own_level_top();
    int own_level_right();
    int own_level_bottom();
    int own_distance_to(int x, int y);  // 95, DistanceTo: from the first one
    void own_stop_moving();             // 106, StopMoving
    int own_is_moving();                // 110, IsMoving: whether one of them is
    int FUN_004c4d90();                 // 131 to 134: whether one of them has
    int FUN_004c4de0();
    int FUN_004c4e30();
    int FUN_004c4e80();
    int own_set_leader(UnitList *list, int b);          // 344: its units into another
    int own_give_command(UnitCommand *command);  // 346
    int own_tick(int a);                // 40: a tick: 0 once it has no units left
    void own_end_command(UnitCommand *command, int b);  // 349
    void own_set_cursors(class CursorTable *cursors); // 350: as a vehicle's (Vehicle::own_set_cursors)
    void FUN_004c2310(int message, const Position *position);       // 357 and 358
    void FUN_004c2250(int message);
    void own_set_told(int on, int told);    // 359: each one's too
    void own_change_player(PlayerPart *part, int b);    // 360, ChangePlayer

    RunningScript *script;              // its script, running
    DWORD speeds[7];                    // its slowest units' speeds, by the kinds of ground
                                        // (0x4c5400)
    UnitListEntryArray units;           // the list
    int given_index;                    // which one 0x4c2f70 gives
    BYTE unknown_12c[4];
    __int64 first_unit_route;           // the first one's route, as a vehicle's +0x138
    int first_x;                        // with an empty list, what 0x4c62c0,
    int first_y;                        // 0x4c6300 and 0x4c6340 return in place
    int first_layer;                    // of the first unit's position
    int sent_x;                         // where it has been sent last, as +0x138
    int sent_y;
    int sent_layer;
    UnitCommand *list_command;          // its command, held (own_command_done)
    unsigned native_flags;              // bits 0 to 2 and 28 to 30 read and set by natives;
                                        // 8 at first
    int list_number;                    // -1 at first; slot 363's second argument; a part
                                        // sorts them by it (PlayerPart::add_group)
    BYTE unknown_15c[4];
};

// The object at a tile, held, or none
extern "C" void __stdcall first_object_on(int x, int y, int layer, CountedObject **out);

// The same by other tests (none of the three is decompiled)
extern "C" void __stdcall find_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall FUN_00548d30(int x, int y, int layer, CountedObject **out);

// An object made of an entry, held; its part given (slot 38) unless it's 0,
// and slot 7 called if a is set. 0 if it couldn't be
extern "C" MapObject *__stdcall make_map_object(int entry, PlayerPart *part, int a);

// Whether the script with the id is one for this kind of unit
extern "C" int __stdcall is_script_for_unit(CActive *unit, GUID id);

#endif
