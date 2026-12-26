// The shots in flight (src/shot.cpp): what they were shot at, how they go
// there by their kind, and what they do where they hit.
#ifndef E2150_SHOT_H
#define E2150_SHOT_H

#include "objects.h"
#include "effects.h"

// An ammunition's parameters, what its shots' code reads of them
struct AmmunitionValues {
    BYTE unknown_00[0x24];
    int trail_effect_entry;             // the entry of the effect it goes with, -1 for none
    BYTE unknown_28[0x54 - 0x28];
    int shot_kind;                      // its kind (Shot::choose_tick_function has what each does in a tick)
    int field_58;
    BYTE unknown_5c[0x68 - 0x5c];
    int is_told;                        // whether what it's shot at is told (answer_shot)
    unsigned speed;                     // how fast it goes, 0 for at once
    int burst_ticks;                    // the ticks a burst of it takes
    int more_distance;                  // more of how far it goes
    int harms_area;                     // whether it hits all around it (Shot::hit_in_reach), as far as
    int area_tiles;                     // so many tiles
    int harm_kinds;                     // the kinds of harm it does
    int damage_by_rank;                 // more of it by the unit's rank: Shot::set_shooter adds it to
                                        // what the weapon says
    BYTE unknown_88[4];
    int hit_effect_entry;               // the entry of what it leaves where it hits, -1 for none
};

// An object held, and how far it is
struct ObjectDistance {
    ObjectDistance() : object(0), distance(0) {}
    ObjectDistance(const ObjectDistance &other)
    {
        object = other.object;
        if (object)
            object->references++;
        distance = other.distance;
    }
    __forceinline ObjectDistance &operator=(const ObjectDistance &other)
    {
        set(other.object);
        distance = other.distance;
        return *this;
    }
    // Its object set, the one before let go of
    __forceinline void set(CountedObject *object)
    {
        CountedObject *old = this->object;
        this->object = object;
        if (object)
            object->references++;
        ::let_go(old);
    }
    ObjectDistance *assign(const ObjectDistance *other);       // the same, out of line
    ~ObjectDistance()
    {
        ::let_go(object);
    }

    CountedObject *object;
    int distance;
};

// Objects held by how far they are, the farthest first (0x18 bytes)
class __declspec(novtable) ObjectDistanceArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written (FoundUnitArray's)
    virtual ObjectDistanceArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ObjectDistanceArray *construct_empty();  // the base's constructor: empty
    ObjectDistanceArray *deleting_destructor_of_base(unsigned flags);  // and its deleting destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize
    void sort(int first, int last);             // sorted (quicksort); last -1: all

    ObjectDistance *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int (__stdcall *is_before)(const ObjectDistance *a, const ObjectDistance *b);  // whether a
                                        // is before b
};
// The vtable its destructors store
class ObjectDistanceArrayDestroyed {
public:
    static const Vftable vftable;
};
extern "C" int __stdcall is_farther(const ObjectDistance *a, const ObjectDistance *b);

// A shot (0x13c bytes): the kind 0x10401
class Shot : public TimedEffect {
public:
    static const Vftable vftable;

    virtual int aim_at_object(CountedObject *object, int part);     // shot at an object
    virtual int aim_at_position(const Position *position);          // and at a point

    Shot *construct();                  // the constructor
    // What it's shot by: its unit, the weapon's number and the shot's
    void set_shooter(int more, int distance, MapObject *unit, BYTE weapon, BYTE number);
    // Shot at a point of an object's part
    int aim_at_part(CountedObject *object, const Position *position, BYTE part, int begins);
    void move_to(const Position *position, const BYTE *angles);             // moved
    void aim_again();                   // where its target is looked up again
    int effect_kind();                  // its kind: 1 heats what it hits, 3 and 12 take its
                                        // electronics (CActive::own_take_shot)
    // Its own of what the base has
    Shot *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_make_from_entry(unsigned entry);  // made of an entry
    void own_release_all();             // let go of by a level
    void own_leave_map(int how);        // taken away
    int own_tick(int bits);             // 40, a tick: what its kind does
    void own_other_end(Position *out);      // where it's shot at
    // 60, hit by a shot: gone, and 1
    int own_take_shot(Shot *shot, const Position *position, int part, int amount,
                      int kinds, int *held, int now);
    // What the kinds do in a tick
    void tick_as_beam();                // 1, 3 and 15
    void hit_target_when_over();        // 2
    void tick_rocket_to_point();        // 6, with one of its values 1,
    void tick_rocket_to_object();       // and else
    void tick_as_missile();             // 7 and 14
    void burst_where_it_is();           // 8
    void tick_kind_9();                 // 9
    void tick_thrown();                 // 10
    void tick_straight();               // 12 and 13
    void tick_kind_16();                // 16
    void tick_falling_away();           // 17
    void spread_blast();                // 18
    void tick_dropped();                // the others
    void choose_tick_function(int kind);  // the function chosen by the kind
    void hold_in_silo();                // a word of its own set
    void release_from_silo();           // and cleared
    // Shot at a point of an object's part, from where it is
    int aim_at_given_point(CountedObject *object, const Position *position, BYTE part, int a);
    int hit_object(CountedObject *object, const Position *position);            // an object hit
    int hit_ground(const Position *position);           // the ground, and what lies there
    int hit_in_reach(const Position *position);         // all around: those found hit, tick
                                        // by tick, by spread_blast
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int harm_target(int amount);        // some of its harm done to its target: 1 if that's gone
    // What it leaves where it hits, on an object if it hits one and not its shield
    void leave_hit_effect(CountedObject *object, PositionArgument position, int shield);
    // The mark on an object, or on the ground
    void put_hit_mark(CountedObject *object, Position *position, const BYTE *angles);
    void make_trail_effect();           // the effect it goes with made
    // Set going to the point it's shot at, by its kind: how far it goes in a tick each way
    void begin_straight();              // 12 and 13
    void begin_kind_16();               // 16
    void begin_rocket_to_point();       // 6 and 9, and
    void begin_rocket_to_object();      // at an object
    void begin_thrown();                // 10
    void begin_missile();               // up first
    void turn_and_go_on();              // how it goes on from where it is, for the kinds that turn
    void warn_interceptors();           // those that shoot rockets down told of it
    void end_soon();                   // with bit 2 of +4, over by the next tick

    AmmunitionValues *values() { return (AmmunitionValues *)entry_values; }

    void (Shot::*tick_function)(); // what it does in a tick, by its kind
    int shot_kind;                      // its kind,
    int shot_subkind;                   // and of the kind 6 which
    int ticks_to_look_at_target;        // the ticks until it looks where its target is again
    BYTE number_in_weapon;              // its number among the weapon's
    BYTE ticks_to_harm;
    BYTE unknown_82[2];
    int harm_done;
    int damage;                         // how much it does each time
    ObjectDistanceArray objects_by_distance;  // objects, held
    int distance_covered;               // how far the kind 18 has come, in 1/256 of a tile
    Position target_position;           // where it's shot at,
    CountedObject *target;              // the object there, held,
    BYTE target_part;                   // and which part of it
    MapObject *shooter;                 // who shot it
    int field_bc;
    BYTE weapon_number;                 // the weapon's number
    BYTE unknown_c1[3];
    // How it flies: the angles in 1/65536 of a 256th of a turn, the lengths
    // in 1/256 of a position's
    int flight_heading;                 // its heading,
    int flight_slope;                   // and how steeply it goes up
    int turning_speed;                  // how fast it can turn in a tick, and
    int slope_speed;                    // that up and down
    int exact_x;                        // where it is
    int exact_y;
    int exact_z;
    int speed_x;                        // how far it goes in a tick, each way
    int speed_y;
    int speed_z;
    int ground_speed;                   // on the ground,
    int speed;                          // and in all
    int is_vertical;                    // whether it goes straight up or down to its target
    int slope_change;                  // how it turns in a tick up or down,
    int heading_change;                // and around
    int aim_kind;                       // 1 shot at an object, 2 at a point of its part
    int distance_left;                  // how far it is from there
    int whole_distance;                 // and was when it was shot
    int harm;                           // how much it does where it hits
    int range;                          // how far it goes
    int field_114;
    Position fall_start;
    BYTE unknown_11e[2];
    int flight_ticks;
    WORD climb_height;                  // how high the kinds 7 and 14 go first
    BYTE unknown_126[2];
    int is_held_in_silo;
    int is_near_something;
    PuffSource *trail_effect;           // an effect, held
    BYTE target_answer;                 // saved
};

#endif
