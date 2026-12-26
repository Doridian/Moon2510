// Four classes on the map's object base (src/unit.h): the puffs one object
// leaves behind another (PuffSource), what blows up as something comes
// near (WatchingScenery), the turn of a unit's weapon into another
// (WeaponChange), and MarkedUnit, a unit that is shown on its own
// tile. src/effects.cpp has their functions; src/kinds.cpp their kinds.
#ifndef E2150_EFFECTS_H
#define E2150_EFFECTS_H

#include "unit.h"
#include "objects.h"
#include "mesh.h"

// A puff (0x14 bytes, from a pool of their own)
struct Puff {
    // A mesh of its owner's, held
    __forceinline void set_mesh(Mesh *mesh)
    {
        Mesh *old = this->mesh;
        this->mesh = mesh;
        if (this->mesh)
            ++this->mesh->references;
        if (old)
            old->release_reference();
    }

    Position place;                     // where it is
    BYTE direction;                     // its heading
    BYTE mesh_index;                    // which of its owner's three meshes it has
    Mesh *mesh;                         // that mesh, held
    WORD ticks_left;                    // the ticks it has left
    WORD ticks;                         // of how many
    Puff *previous;                     // the one before it
};

// One that leaves puffs behind it (0xb4 bytes, kind 0x80401; from a
// pool of their own). Its state goes from 0 to 3, each for so many ticks by its
// entry; in 3, and with the last puff gone, it's over. Its entry's
// values 21 to 23 name the puffs' three meshes, and 24 to 26 say how long each
// lasts.
class PuffSource : public TimedEffect {
public:
    static const Vftable vftable;

    PuffSource *construct();            // the constructor
    PuffSource *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_make_from_entry(unsigned entry);  // made of an entry
    void own_release_all();             // let go of by a level
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_set_seen_by_player(int slow);  // seen by those who see what it follows
    int own_tick(int bits);             // a tick
    void leave_puff();                  // a puff left where it is
    void set_ticks_to_next();           // the ticks to the next
    void follow(MapObject *object);             // an object to follow
    void move_to(const Position *position, int leaves_none);    // moved: a puff left once
                                        // it's far enough from the last, unless a
    void use_second_state();            // these set its bits:
    void keep_puffs_in_place();
    void show_to_seers_of_followed();
    void go_with_followed();
    void turn_with_followed();
    void go_on();                       // to go on for as long as it's told
    void begin_again();                 // and begun again
    void end_with_last_puff();          // to be over with its last puff
    void leave_ground_mark();           // the mark its entry names left on the ground

    __forceinline void finish()
    {
        source_state = 3;
        source_flags &= ~3;
        ticks_in_state = 100000;
        ticks_to_next = 100000;
    }

    Puff *last_puff;                    // its puffs, the last first
    BYTE source_flags;                  // bits: 1 state 2 leads to 0, 2 to 4 (which lasts),
                                        // 4 its puffs stay where they are, 8 it goes with
                                        // what it follows, 0x10 and turns with it, 0x20
                                        // seen by those who see that
    int source_state;                   // its state
    int ticks_in_state;                 // the ticks left in it
    int ticks_to_next;                  // the ticks to the next puff
    Position last_puff_place;           // where the last was left
    MapObject *followed;                // what it follows, held
    int last_mesh_index;                // which of the meshes the last had
    Position followed_place;            // where what it follows was
    BYTE angle_from_followed;           // the angle from that to it, less that one's heading
    WORD distance_from_followed;        // how far that is, and
    WORD height_above_followed;         // how much higher it is
    Mesh *puff_meshes[3];               // the puffs' meshes, held
};

// A unit (0xf4 bytes, kind 0x80101) shown at its tile as 0x50 (PlacedObject::show_on_tile)
class MarkedUnit : public CActive {
public:
    static const Vftable vftable;

    MarkedUnit *construct();            // the constructor
    MarkedUnit *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_put_at_tile(int x, int y, int z, int facing, int how);  // put at a tile
    void own_leave_map(int how);        // off the map
    void own_show_on_tiles(int shown);    
};

// What stands on the map without being a unit, an artefact's base among
// others (0x74 bytes, kind 0x201; src/scenery.cpp)
class Scenery : public PlacedObject {
public:
    static const Vftable vftable;

    Scenery *construct();               // the constructor
    void destruct();                    // the destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    Scenery *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void own_release_held();          
    int own_make_from_entry(unsigned entry);  // made of an entry
    int put_on_map(int x, int y, unsigned layer, int facing, int a);    // at a tile
    void own_leave_map(int how);        // taken away
    int own_nearest_target_point(const Position *from, Position *out);  // the
    int own_nearest_exit_point(const Position *from, Position *out);    // nearest
                                        // of its mesh's slots from 24, and from 28, and which
    MapObject *own_leave_remains(int amount, int kinds);    // what it leaves, there
    int own_move_to_tile(int x, int y, int layer, int facing);  // moved to a tile
    void own_put_from_save();
    int own_is_numbered();               
    void own_show_on_tiles(int shown);  // its tiles shown
    void own_leave_ways();            
    void occupy_tiles(int what, int x, int y, int layer, int facing);   // what
                                        // stands on its tiles set
    int shown_kind();                   // what it's shown as, by its entry's value 21

    // Of a bridge (its entry's bit 0x100), of a broken one (0x200)
    int put_bridge_part(int x, int y, int facing, WORD height, BYTE kind);  // put at a tile
    void mark_bridge_tile(int what, int x, int y, int facing);
    void mark_broken_bridge_tile(int what, int x, int y, int facing);
    int FUN_004c09f0();                 // whether it's a bridge, a wall or another of the kinds
                                        // that join
    void own_seen_by_more(WORD layers);  // seen by more players: shown, if the one here's among them
    void write_as_text(ByteText *out);      // as the text the console makes it of
    void set_way(BYTE direction);       // its way set
    void lower_tile_corners(int x, int y, int height, int way);  // the corners of its tile no higher
                                        // than under it, but at an end, by its way
    void tell_bridges_beside();         // the bridges beside it, each told
    void bridge_beside(int side);       // one to be beside it, on a side: its piece chosen again
    void join_bridge_ways();
    // Of a wall (bit 2)
    void choose_wall_piece();           // its piece chosen again, by the walls beside it
    void choose_wall_pieces_beside();   // and theirs, of each beside it

    // Whether a place is where a vehicle docks, and which way it turns
    int is_docking_place(const Position *place, int on, int *facing, int *height);
    int docking_way_out(Position *place, int on, int *facing);      // where one goes to

    BYTE way;                           // 0xff at first
    BYTE unknown_69[3];
};

// One that looks every 11 ticks for something on its tile (0x78 bytes, kind
// 0x10201), which destroy_object is told of
class WatchingScenery : public Scenery {
public:
    virtual int destroy_object(CActive *object);        // destroys it

    static const Vftable vftable;

    WatchingScenery *construct();       // the constructor
    void destruct();                    // the destructor
    WatchingScenery *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    void own_set_footprint_tiles(int what, unsigned x, unsigned y, unsigned layer, unsigned facing);
                                        // shown on its footprint's tiles
    int own_tick(int bits);             // a tick
    int find_near(int x, int y, unsigned layer, CActive **found);               // whether
                                        // something is there, held: on the ground, and on
                                        // the tile or within 0xc0 of this one

    BYTE ticks_to_look;                 // the ticks to the next look
    BYTE unknown_6d[3];
};

// A weapon turned into another (0x88 bytes, kind 0x1002): in the weapon's
// place while its mesh's animation runs, half before the change (state 0)
// and half after it (2), with the new one's time between (1)
class WeaponChange : public Mount {
public:
    static const Vftable vftable;

    WeaponChange *construct();          // the constructor
    WeaponChange *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int own_tick(int bits);             // a tick
    void put_on_unit(CActive *unit, int which, int place, int entry, int other);
                                        // put on a unit in the place of one of its weapons
    int first_entry();                  // the entry of the first thing it holds, or -1
    int second_entry();                 // and of the second (both in src/production.cpp)
    void own_place_of_part(MapObject *part, BYTE *direction, BYTE *angle);  // of itself, by
    void own_position_of_part(MapObject *part, Position *position);     // what
                                        // it's on

    int change_state;                   // its state; -1 at first
    int unit_place;                     // its place on the unit
    unsigned changed_parts;             // what changes: 1 the weapon, 2 the one on it
    int weapon_entry;                   // the new weapon's entry, or -1
    int second_weapon_entry;            // and the one's on it
    int ticks_in_first_state;           // the ticks in state 1: the two's values 0x14
};

#endif
