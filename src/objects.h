// The small objects on the map, in two families. Mounts are on another object, a
// unit or a building, turn, and carry up to five themselves: weapons and equipment
// (src/weapon.h, WorkingMount). TimedEffects last a number of ticks: the beams of a laser
// wall and of what builds, marks on the ground, debris. A mine is one of its own.
// (src/kinds.cpp makes one by its kind; the kinds in brackets are the numbers there.)
#ifndef E2150_OBJECTS_H
#define E2150_OBJECTS_H

#include "unit.h"

class Level;

class Mount : public MapObject {
public:
    virtual PlayerPart *owner_part();
    virtual int turn_towards(Angles *from, Angles *to);                  // turned towards
    virtual int is_at_rest();

    static const Vftable vftable;

    Mount *construct();
    void destruct();
    Mount *own_deleting_destructor(unsigned flags);
    int own_make_from_entry(int entry);  // slot 6: made of an entry
    void own_set_up(int unused);        // slot 7
    void update_place();                // its place and angles on what it's on
    void own_release_held();            // slot 5: what's on it off it, and let go of
    void own_release_all();             // slots 14 and 15
    void own_leave_level(Level *level);
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    MapObject *own_child(int unused);       // slot 27: the first object on it
    int own_put_child(MapObject *object, int unused, int unused_2); // slot 28: put on it
    int own_remove_ammunition_object(int unused);  // slot 29: taken off it
    void own_remove_child(MapObject *part, int unused);  // slot 30: the same, by slot 29
    MapObject *own_mounted_object(int place);   // slot 33: one of the four more
    int own_mount_object(MapObject *object, int place);     // slot 34: one of them put on it,
                                        // in the first place free with -1
    int own_remove_mounted(MapObject *object, int place);   // slot 36: taken off
    int own_unmount_object(int place);  // slot 35: the same by its place, all with -1
    void own_be_destroyed();            // slot 63
    void own_leave_track();             // slot 65
    BYTE heading_on_map();              // its heading, with what it's on's
    BYTE heading_of_mounted_on();       // the heading of what it's on
    BYTE heading_if_carrier_faces(BYTE heading);  // the same with another for the last
    BYTE heading_on_carrier();
    MapObject *own_leave_remains(int amount, int kinds);    // slot 66: what its entry says it
                                        // leaves, there
    void own_position_of_part(MapObject *part, Position *position);  // 31, 32: the place on it,
    void own_place_of_part(MapObject *part, BYTE *heading, BYTE *tilt);  // and its angles
    int own_sight_range();              // slot 40
    BYTE own_answer_shot(CountedObject *object);  // slot 17
    void own_update_mounted_places();   // slot 19
    int own_tick(int bits);             // slot 42
    WORD own_get_ammo();                // slot 60, the first object's
    WORD own_max_ammo();                // slot 61, likewise
    void own_set_lights(int on);        // slot 20
    WORD own_players_seeing();          // slot 46, of turn_range's

    MapObject *object_on_it;            // the objects on it, held
    MapObject *mounts[4];
    MapObject *mounted_on;              // the unit or building it's on, through what's
                                        // between (own_set_up)
    BYTE turn_speed;                    // how far it turns in a tick
    BYTE barrel_speed;
    BYTE middle_heading;                // the middle of its turn
    BYTE wanted_heading;                // the heading it turns to
    BYTE turn_range;                    // how far it can turn: 0x80 all round
    BYTE unknown_59[3];
    int turns_all_round;                // whether it turns all round
    BYTE highest_tilt;
    BYTE lowest_tilt;
    WORD place_on_parent;               // its place on what it's on
    WORD field_64;
    WORD field_66;
};

template <class T> class Held;

// One that has something of its own to do, step by step (kind 0x402)
class WorkingMount : public Mount {
public:
    static const Vftable vftable;

    WorkingMount *construct();
    WorkingMount *own_deleting_destructor(unsigned flags);
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    // An animation begun, by the frames its entry gives, and a tick of one:
    // 0 once it's over
    void begin_reaching_out();
    void begin_drawing_load_back();
    int play_forward();
    void begin_reaching_out_with_load();
    void begin_drawing_back_empty();
    int play_backward();
    int own_carries_load();             // slot 214: whether there's an object in the first
                                        // of the four places
    Held<MapObject> take_load_off();        // what's in it taken out, held,
    void put_load_on(MapObject *load);          // and put in

    int work_ticks;                     // the ticks left
};

class TimedEffect : public PlacedObject {
public:
    virtual int set_ticks(int ticks);       // how long it lasts, set
    virtual int get_shaking();

    static const Vftable vftable;

    TimedEffect *construct();
    void destruct();
    TimedEffect *own_deleting_destructor(unsigned flags);
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    int own_tick(int bits);             // slot 42, a tick: 0 once its time is up

    int ticks_left;                     // the ticks left
    int all_ticks;                      // of how many
};

// With a position more (kind 0x100401)
class PlacedEffect : public TimedEffect {
public:
    static const Vftable vftable;

    PlacedEffect *construct();
    void destruct();
    PlacedEffect *own_deleting_destructor(unsigned flags);
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    void own_other_end(Position *position); // slot 352: its position more

    Position other_end;
};

// The beam between two buildings that are joined, a laser wall's: seen while both are
// (Building::joined_objects)
class LinkBeam : public PlacedEffect {
public:
    static const Vftable vftable;

    LinkBeam *construct();
    LinkBeam *own_deleting_destructor(unsigned flags);
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    int own_tick(int bits);             // slot 42, a tick: 1, its ticks over and over
    void end_if_live();
    int own_is_seen_by(WORD bits);      // slot 334: whether players see both
    // From a building's place to another's, by their number: turned that way
    void link_buildings(Building *to, Building *from, int slot);

    PlacedObject *first_object;
    PlacedObject *second_object;
};

// The beam a BuildingTransport builds with, between it and what it builds (kind
// 0x2100401). Its position is one end, the one that PlacedEffect adds the other
class BuildingBeam : public PlacedEffect {
public:
    static const Vftable vftable;

    BuildingBeam *construct();
    BuildingBeam *own_deleting_destructor(unsigned flags);
    void own_release_all();             // slot 14
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    int own_is_seen_by(WORD players);   // slot 334: whether both are seen
    void link_objects(MapObject *from, MapObject *to);
    void follow_objects();              // moved with them
    void end_beam();                    // both let go of

    MapObject *from_object;             // the one it comes from, held
    Position from_place;                // where on it, by its mesh's slot 0x2d
    BYTE unknown_82[2];
    MapObject *to_object;               // the one it goes to, held
    Position to_place;                  // and where on that
    BYTE unknown_8e[2];
};

class PuffSource;

// A mark left on the ground (kind 0x20401); its tile has a bit for it in
// g_tiles_with_mines
class GroundMark : public TimedEffect {
public:
    unsigned FUN_00461280();            // slot 359: the low four bits of its entry's flags

    static const Vftable vftable;

    GroundMark *construct();
    void destruct();
    GroundMark *own_deleting_destructor(unsigned flags);
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    void mark_cell();                   // its cell marked
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    void own_put_from_save();           // slot 322
    int own_tick(int bits);             // slot 42: a tick
    __forceinline int end();

    int animation_frame;
};

// The same on another object, held (kind 0x1020401)
class HeldGroundMark : public GroundMark {
public:
    static const Vftable vftable;

    HeldGroundMark *construct();
    HeldGroundMark *own_deleting_destructor(unsigned flags);
    int own_read(Stream *stream);               // slots 1 and 2: read, written
    int own_write(Stream *stream);
    void own_release_all();             // slot 14
    int own_tick(int bits);             // slot 42: a tick, moved and turned with its object
    void attach_to(MapObject *object, int turns_with_object);           // its object set

    MapObject *marked_object;           // the object
    Position last_position;             // where it was
    BYTE unknown_7e[2];
    int turns_with_object;
    BYTE object_heading;
    BYTE angle_from_object;
    WORD distance_from_object;
    WORD height_over_object;
};

// A piece thrown off, which may break into others (kind 0x40401)
class Debris : public TimedEffect {
public:
    static const Vftable vftable;

    Debris *construct_called();
    Debris *own_deleting_destructor(unsigned flags);
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    void own_release_all();             // slot 14
    void own_leave_map(int keeps_number);  // slot 16: taken away
    int own_tick(int bits);             // slot 42: a tick
    void send_off(const Position *position, const Angles *facing);
                                        // put on the map and sent off, somewhat at random
    void leave_mark();                  // the mark it leaves where it comes down, and
    void break_up();                    // the pieces it breaks into
    Debris *construct();                // the same inline

    int speed_x;                        // how far it goes in a tick, along
    int speed_y;                        // and down the map,
    int speed;                          // and in all
    int slope;                          // its slope, in 1/65536 of a 256th of a turn, and
    int slope_change;                   // what's taken off it each tick
    int ticks_to_ground;                // the ticks until what's on the ground stops it too
    PuffSource *puffs;                  // the puffs it leaves behind it, held
};

// Which cursor is shown over each of 63 kinds of target, by what the selected units
// can do: each an index of g_cursor_ranks
class CursorTable {
public:
    static const Vftable vftable;

    CursorTable *construct();           // the constructor: as g_no_cursors has them
    int read(Stream *stream);                   // slot 1: read
    int write(Stream *stream);                  // slot 2: written
    void take_higher_ranked(const CursorTable *other); // another's where they're higher by
                                                    // the table
    void set_all(int value);            // all set
    void destruct();

    struct Values {
        int cursor_by_target[63];
    };

    Vftable *field_0;                   // the vtable
    Values cursors;
};

// What a mine layer lays on the ground (0x7c bytes; src/minelayer.cpp)
class Mine : public PlacedObject {
public:
    static const Vftable vftable;

    Mine *construct();
    int own_set_player_part(PlayerPart *part);  // whose it is, set; 1
    PlayerPart *own_player_part();      // and returned
    // Its own functions in the base's slots
    Mine *own_deleting_destructor(unsigned flags);
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    int own_put_at_tile(int x, int y, int layer, BYTE facing, int flags);  // 13: at a tile
    void own_leave_map(int keeps_number);          // 16: taken away
    int own_nearest_exit_point(const Position *from, Position *out);    // 24: its place
    int own_tick(int bits);             // 40, a tick: what's on it hit, and it's gone
    WORD own_players_seeing();          // 44: the players who can see it
    void own_put_from_save();           // 291
    void own_set_seen_by_player(int now);  // 303
    int own_is_seen_by(WORD players);   // 304: whether one of these can
    void own_seen_by_more(WORD players);  // 309: these see it

    PlayerPart *owner_part;             // its player's part
    int ticks_to_look;                  // the ticks until it looks what's on it: 6 at first
    WORD seen_before;
};

// The pools' room for one of its size (src/pool.cpp)
extern "C" void *__stdcall allocate_mine(unsigned size);
extern "C" void *__stdcall allocate_ground_mark(unsigned size);
extern "C" void *__stdcall allocate_puff_source(unsigned size);

#endif
