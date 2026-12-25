// The weapons (src/weapon.cpp): mounts (src/objects.h) with ammunition, a
// target, which is an object or a point, and a state they go through as they
// turn to it, fire and load again. What a script tells a vehicle to fire at,
// the vehicle hands on to them (src/vehicle.cpp).
#ifndef E2150_WEAPON_H
#define E2150_WEAPON_H

#include "effects.h"
#include "mesh.h"
#include "objects.h"
#include "part.h"
#include "shot.h"

class VehicleArray;

// The shots a weapon keeps hold of (0x14 bytes): the
// shape of MFC's CArray, its first three slots ObjectArray's
class ShotArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);           // read
    virtual int FUN_00474150(Stream *stream);           // written
    virtual ShotArray *deleting_destructor(unsigned flags);       // the deleting destructor

    ShotArray *construct();             // the constructor: empty

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // ObjectArray's

    Shot **elements;                    // the elements, held
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The arrays' base, as its destructor leaves it
struct Class_0072dd80 {
    static const Vftable vftable;
};

// A weapon's parameters, what its code reads of them
struct WeaponValues {
    BYTE unknown_00[0x38];
    int range;                          // its range; its unit's rank adds to it
    unsigned options;                   // bit 0: its barrel goes down from level, not up
    BYTE unknown_40[0x4c - 0x40];
    int turn_tolerance;                 // how far past the end of its turn a target can be
    unsigned barrel_tolerance;          // the same of its barrel
    int field_54;                       // it shows its rockets, 2: its barrel stays
    int open_barrel_angle;              // the barrel's angle once it has opened
    int burst_shots;                    // how many shots it fires before it loads
    BYTE unknown_60[4];
    int ammunition_entry;               // its ammunition's entry
    unsigned firing_kind;               // how it fires, 1 to 14 and 17: firing_kind's
    int field_6c;
    int added_distance;                 // what it adds to its ammunition's distance
    int added_damage;                   // what it adds to its ammunition's value 0x84
    int ammunition_to_wait_for;         // how much ammunition it waits for (Weapon::own_make_from_entry)
    int loading_ticks;                  // the ticks it loads for, less by its unit's rank's
    int waits_for_ammunition;           // whether it waits for any
    int shot_ticks;
    int most_ammunition;                // the most ammunition it holds
    BYTE unknown_8c[4];
    int flash_entry;                    // the entry of its shots' flash, or -1
};

// What a path is found to be (Weapon::find_path)
enum {
    PATH_NONE = 0,                      // too far, or on another layer
    PATH_PAST_TURN = 1,                 // further round than the weapon turns,
    PATH_PAST_BARREL = 2,               // or higher or lower than its barrel goes
    PATH_BLOCKED = 3,                   // something's between
    PATH_CLEAR = 4
};

// Which way a weapon points, and its barrel
struct WeaponAngles {
    signed char heading;
    signed char barrel_angle;
    signed char field_2;
};

// A weapon (0x108 bytes): the kind 0x102
class Weapon : public Mount {
public:
    virtual int weapon_range();         // how far its shots go, in 1/256

    static const Vftable vftable;

    Weapon *construct();                // the constructor

    // Its own of what the base has
    Weapon *own_deleting_destructor(unsigned flags);  // 3, the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int own_make_from_entry(int entry);  // made of an entry
    void own_set_up(int number);        // put on a unit, by its number, -1 to ask it
    void own_release_all();             // its objects let go of
    void own_leave_level(Level *level);         // those of a level
    BYTE own_answer_shot(CountedObject *object);  // a shot coming at it
    void own_forget_target(CountedObject *object, MapObject *other);    // a target gone,
                                        // or its player's another
    WORD own_get_ammo();                 // its ammunition, with what's on it
    WORD own_max_ammo();
    int own_tick(int a);                // its tick
    void own_be_destroyed();            // 61
    int own_is_at_rest();               // turned to where it rests: 1 once it is

    // Its ammunition
    void load_ammunition(int entry, int count);  // loaded with so many more
    void set_ammunition(int count);     // left with so many: its unit's script told

    // Its target
    void fire_at_object(CountedObject *object, int a, int b);   // asked to fire at an object
    void fire_at_tile(int x, int y, int z, int a, int b);       // and at a tile
    void set_target_object(CountedObject *object, int a);  // an object its target
    void set_target_point(WORD x, WORD y, WORD z, int a);  // a point its target
    void clear_target();                // none
    void clear_target_and_turn_back();  // none, and it turns back
    void FUN_00455490(CountedObject *object);   // an object its target, unless it has one
    void set_seeks_targets(int a);      // it looks for targets itself
    void look_for_target();             // a target looked for, every so many ticks
    void look_at_target_again();        // its target looked at again, once a burst is over

    // Fired from a point; the ticks its burst takes left in *ticks. 0: it goes
    // on, 1: it's over, 2: it can't
    BYTE fire(const Position *from, int *ticks);

    // Where it is and where it points
    void muzzle_position(int spot, Position *position, WeaponAngles *angles, int turned);
    void firing_place(Position *position, BYTE *facing);        // where it fires from
    int tick_turn(char from, char to);      // a tick of its turn: 1 once it points there

    int aim_at(const Position *to);             // a tick of its turn to a point, its barrel's
                                        // too: 1 once both point there
    // The flash of a shot, unless its parameters have none
    void show_flash(const Position *position, const BYTE *directions);

    // Whether it can hit
    void trace_shot(const Position *from, const Position *to, CountedObject *target,
                    Position *hit, CountedObject **object, int *distance, int a);
    BYTE FUN_00452b90(CountedObject *object);
    BYTE FUN_00452c80(int x, int y, int z);
    BYTE FUN_00453580(MapObject *object, Position *from, BYTE facing);
    BYTE find_path(MapObject *object, Position *to, Position *aim,
                   Position *from, BYTE facing);
    int FUN_00453bf0(CountedObject *object, const Position *to, const Position *from);
    int FUN_00453ce0(PositionArgument to, const Position *from);
    int FUN_00453dd0(const Position *from, CountedObject *object, const Position *to);
    int shot_gets_there(const Position *from, int angle, CountedObject *object,
                        const Position *to);
    int FUN_00454af0(const Position *from, CountedObject *object, const Position *to);

    int way_to_object(CountedObject *object);   // which way an object is, in eighths
    int way_to_point(Position position);        // and a point

    // What it is
    int FUN_0044dc30();                 // whether it's one of the kind 2
    int FUN_00455560();                 // its range
    int harm_in_20_ticks();             // what it does by its ammunition's values in 20
                                        // ticks, or -1
    int firing_kind();                  // how it fires, 0 to 14

    WeaponValues *values() { return (WeaponValues *)entry_values; }
    CActive *unit() { return (CActive *)mounted_on; }

    BYTE state;                         // its state: 0 at rest, 1 out of ammunition, 2 looking
                                        // for a target, 3 and 4 turning to it (3 one that
                                        // doesn't turn), 5 firing, 6 and 7 done with it
    BYTE unknown_69[3];
    int ticks_to_look;                  // ticks until it looks at its target again
    BYTE seeks_targets;                 // it looks for targets itself
    WORD weapon_flags;                  // bits: 0 it waits for ammunition, 1 value 0x6c's bit 1,
                                        // 2 its unit flies, 3 its unit is a building, 4 it
                                        // shows its rockets, 5 it turns, 6 its barrel moves,
                                        // 7 it fires as kinds 2 and 9 do, 8 value 0x6c's bit 0
    BYTE options;
    int idle_ticks;                     // ticks
    int ammunition_entry;               // its ammunition's entry
    int ammunition;                     // how much of it there is
    int loading_ticks;                  // the ticks it loads for (value 0x7c)
    int shot_ticks;                     // value 0x84
    int shots_before_loading;           // the shots before it loads (value 0x5c)
    int ammunition_to_wait_for;         // how much ammunition it waits for: 1, or what it
                                        // fires before it loads or half of that
    int burst_shot_index;               // which shot of the burst is next, from 0
    BYTE number_on_unit;                // its number on its unit
    int shots_to_fire;
    int has_target_point;               // whether its target is a point
    BYTE turning_way;                   // 1 or 2
    CountedObject *target;              // its target, held
    BYTE target_part;                   // the part of it aimed at
    Position weapon_position;           // its position
    Position hit_position;
    int hits_target;
    BYTE traced_heading;
    Position traced_unit_position;      // where its unit was as it got the target
    Position traced_target_position;    // and the target
    int is_in_range;
    int is_turned_to_target;            // whether its barrel points at it, and
    int can_hit;                        // whether it can hit
    ShotArray *shots;                   // its shots, 0 until it fires the first
    CountedObject *weapon_target;       // held
    int had_target;
    int field_e8;
    WORD muzzle_height;                 // how high its muzzle is (the mesh's first spot)
    CountedObject *path_target;         // held
    Position path_end;
    Position path_start;
    BYTE path_facing;
    BYTE path_state;                    // PATH_..., of the way last looked for
};

// A mount that isn't a weapon but does something for its unit (0x7c bytes,
// kind 0x802)
class EquipmentMount : public Mount {
public:
    static const Vftable vftable;

    EquipmentMount *construct();        // the constructor
    // Its own of what the base has
    EquipmentMount *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int own_make_from_entry(int entry);  // made of an entry
    int own_tick(int a);                // a tick
    void FUN_00497a30();                // what it does every 21 ticks

    int ticks_left;                     // the ticks left: 21 at first
    unsigned equipment_kinds;           // what it does for its unit, EQUIPMENT_... bits (src/equipment.h)
    int turn_a_tick;                    // how far it turns in a tick
};

#endif
