// The small map objects (src/kinds.cpp has their kinds): two families on
// the map object. Mount (kind 2) is on another object, and carries
// up to five itself; TimedEffect (kind 0x401) lasts a number of ticks.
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

    Mount *construct();                 // the constructor
    void destruct();                    // the destructor
    Mount *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_make_from_entry(int entry);  // slot 6: made of an entry
    void own_set_up(int unused);        // slot 7
    void update_place();                // its place and angles on what it's on
    void own_release_held();            // slot 5: what's on it off it, and let go of
    void own_release_all();             // slots 14 and 15
    void own_leave_level(Level *level);
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    MapObject *own_child(int unused);       // slot 27: the first object on it
    int own_put_child(MapObject *object, int unused, int unused_2); // slot 28: put on it
    int own_remove_ammunition_object(int unused);  // slot 29: taken off it
    void own_remove_child(MapObject *part, int unused);  // slot 30: the same, by slot 29
    MapObject *own_mounted_object(int place);   // slot 33: one of the four more
    int own_mount_object(MapObject *object, int place);     // slot 34: one of them put on it,
                                        // in the first place free with -1
    int FUN_0045e320(MapObject *object, int place);         // slot 36: taken off
    int own_unmount_object(int place);  // slot 35: the same by its place, all with -1
    void own_be_destroyed();            // slot 61
    void own_leave_track();             // slot 63
    BYTE FUN_0045e640();                // its heading, with what it's on's
    BYTE heading_of_mounted_on();       // the heading of what it's on
    BYTE FUN_0045e680(BYTE heading);    // the same with another for the last
    BYTE FUN_0045e6b0();
    MapObject *own_leave_remains(int a, int b);     // slot 66: what its entry says it leaves, there
    void own_position_of_part(MapObject *part, Position *position);      // slots 31 and 32: the
    void own_place_of_part(MapObject *part, BYTE *a, BYTE *b);   // place on it, and its angles
    int own_sight_range();              // slot 39
    BYTE own_answer_shot(CountedObject *object);  // slot 17
    void FUN_0045e7b0();                // slot 19
    int own_tick(int bits);             // slot 40
    WORD own_get_ammo();                // slot 58, the first object's
    WORD own_max_ammo();                // slot 59, likewise
    void own_set_lights(int on);        // slot 20
    WORD own_players_seeing();          // slot 44, of turn_range's

    MapObject *object_on_it;            // the objects on it, held
    MapObject *mounts[4];
    MapObject *mounted_on;              // the unit or building it's on, through what's
                                        // between (own_set_up)
    BYTE turn_speed;                    // how far it turns in a tick (is_at_rest)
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

    WorkingMount *construct();          // the constructor
    WorkingMount *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    // An animation begun, by the frames its entry gives, and a tick of one:
    // 0 once it's over
    void FUN_0045bfc0();
    void FUN_0045c000();
    int FUN_0045c030();
    void FUN_0045c070();
    void FUN_0045c0b0();
    int FUN_0045c0e0();
    int own_carries_load();             // slot 202: whether there's an object in the first
                                        // of the four places
    Held<MapObject> FUN_0045c140();         // what's in it taken out, held,
    void FUN_0045c1c0(MapObject *load);         // and put in

    int work_ticks;                     // the ticks left
};

class TimedEffect : public PlacedObject {
public:
    virtual int set_ticks(int ticks);       // how long it lasts, set
    virtual int FUN_0049bd90_s328();

    static const Vftable vftable;

    TimedEffect *construct();           // the constructor
    void destruct();                    // the destructor
    TimedEffect *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    int own_tick(int bits);             // slot 40, a tick: 0 once its time is up

    int ticks_left;                     // the ticks left
    int all_ticks;                      // of how many
};

// With a position more (kind 0x100401)
class PlacedEffect : public TimedEffect {
public:
    static const Vftable vftable;

    PlacedEffect *construct();          // the constructor
    void destruct();                    // the destructor
    PlacedEffect *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void FUN_0045c540(Position *position); // slot 321: its position more

    Position field_70;
};

// Between two others, held: seen while both are (vtable 0x73a350; a
// building's +0x26c, Building::switch_join)
class LinkBeam : public PlacedEffect {
public:
    static const Vftable vftable;

    LinkBeam *construct();              // the constructor
    LinkBeam *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    int own_tick(int a);                // slot 40, a tick: 1, its ticks over and over
    void FUN_0055b3f0();
    int own_is_seen_by(WORD bits);      // slot 304: whether players see both
    // From a building's place to another's, by their number: turned that way
    void FUN_0055b1e0(Building *to, Building *from, int slot);

    PlacedObject *first_object;
    PlacedObject *second_object;
};

// The light between two objects (0x98 bytes, kind 0x2100401, from the pool
// FUN_00460b30): what BuildingTransport builds with. Its position is one end, the
// position more the other.
class BuildingBeam : public PlacedEffect {
public:
    static const Vftable vftable;

    BuildingBeam *construct();          // the constructor
    BuildingBeam *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    void own_release_all();             // slot 14
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    int own_is_seen_by(WORD players);   // slot 304: whether both are seen
    void FUN_00416e90(MapObject *from, MapObject *to);
    void FUN_004171a0();                // moved with them
    void FUN_00417250();                // both let go of

    MapObject *from_object;             // the one it comes from, held
    Position from_place;                // where on it, by its mesh's slot 0x2d
    BYTE unknown_82[2];
    MapObject *to_object;               // the one it goes to, held
    Position to_place;                  // and where on that
    BYTE unknown_8e[2];
};

class PuffSource;

// Those from a pool (src/pool.cpp), kind 0x20401: a mark left on the ground
// (the bits of g_tiles_with_mines)
class GroundMark : public TimedEffect {
public:
    virtual unsigned FUN_0045f590();    // the low four bits of its entry's flags

    static const Vftable vftable;

    GroundMark *construct();            // the constructor
    void destruct();                    // the destructor
    GroundMark *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    void mark_cell();                   // its cell marked
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_put_from_save();           // slot 291
    int own_tick(int a);                // slot 40: a tick
    __forceinline int end();

    int field_70;
};

// The same on another object, held (kind 0x1020401)
class HeldGroundMark : public GroundMark {
public:
    static const Vftable vftable;

    HeldGroundMark *construct();        // the constructor
    HeldGroundMark *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slots 1 and 2: read, written
    int own_write(Stream *stream);
    void own_release_all();             // slot 14
    int own_tick(int a);                // slot 40: a tick, moved and turned with its object
    void FUN_0045f830(MapObject *object, int a);        // its object set

    MapObject *marked_object;           // the object
    Position last_position;             // where it was
    BYTE unknown_7e[2];
    int field_80;
    BYTE field_84;
    BYTE field_85;
    WORD field_86;
    WORD field_88;
};

// A piece thrown off, which may break into others (kind 0x40401)
class Debris : public TimedEffect {
public:
    static const Vftable vftable;

    Debris *construct_called();         // the constructor
    Debris *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_make_from_entry(unsigned entry);  // slot 6: made of an entry
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    void own_release_all();             // slot 14
    void own_leave_map(int keeps_number);  // slot 16: taken away
    int own_tick(int bits);             // slot 40: a tick
    void send_off(const Position *position, const Angles *facing);
                                        // put on the map and sent off, somewhat at random
    void leave_mark();                  // the mark it leaves where it comes down, and
    void break_up();                    // the pieces it breaks into
    Debris *construct();                // 0x4620e0, inline

    int speed_x;                        // how far it goes in a tick, along
    int speed_y;                        // and down the map,
    int speed;                          // and in all
    int slope;                          // its slope, in 1/65536 of a 256th of a turn, and
    int slope_change;                   // what's taken off it each tick
    int ticks_to_ground;                // the ticks until what's on the ground stops it too
    PuffSource *puffs;                  // the puffs it leaves behind it, held
};

// 63 numbers (vtable 0x72eaac, 0x100 bytes; two of the game's own, FUN_0047b4b0):
// each an index of g_cursor_ranks
class CursorTable {
public:
    static const Vftable vftable;

    CursorTable *construct();           // the constructor: as DAT_0072e9e0 has them
    int FUN_0045c200(Stream *stream);           // slot 1: read
    int FUN_0045c230(Stream *stream);           // slot 2: written
    void FUN_0045c270(const CursorTable *other); // another's where they're higher by
                                                    // the table
    void set_all(int value);            // all set
    void destruct();                    // the destructor

    struct Values {
        int cursor_by_target[63];
    };

    Vftable *field_0;                   // the vtable
    Values cursors;
};

// An object of the kind 0x801 (0x7c bytes), which a vehicle lays on the
// ground (src/minelayer.cpp)
class Mine : public PlacedObject {
public:
    static const Vftable vftable;

    Mine *construct();                  // the constructor
    int FUN_00498110(PlayerPart *part);         // whose it is, set; 1
    PlayerPart *FUN_00498130();         // and returned
    // Its own functions in the base's slots
    Mine *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    int own_put_at_tile(int x, int y, int z, BYTE facing, int a);  // 13: at a tile
    void own_leave_map(int a);          // 16: taken away
    int FUN_00498140(const Position *from, Position *out);              // 24: its place
    int own_tick(int a);                // 40, a tick: what's on it hit, and it's gone
    WORD own_players_seeing();          // 44: the players who can see it
    void own_put_from_save();           // 291
    void own_set_seen_by_player(int a);  // 303
    int own_is_seen_by(WORD players);   // 304: whether one of these can
    void own_seen_by_more(WORD players);  // 309: these see it

    PlayerPart *owner_part;             // its player's part
    int ticks_to_look;                  // the ticks until it looks what's on it: 6 at first
    WORD seen_before;
};

// The pools' room for one of its size (src/pool.cpp)
extern "C" void *__stdcall allocate_object(unsigned size);
extern "C" void *__stdcall allocate_flash(unsigned size);
extern "C" void *__stdcall allocate_effect(unsigned size);

#endif
