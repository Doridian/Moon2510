// The buildings (Building, 0x2f0 bytes): units (src/unit.h) that stand on the
// ground or in the tunnels, belong to a player's part and do something of
// their own by their kind (src/buildingkind.h) in each tick. Also what goes with
// them: the parameters of a kind (BuildingValues), a supply centre's lists of
// units that wait for ammunition, and its vehicles (SupplyVehicle).
//
// Building adds no virtual functions. Those it overrides are declared as
// own_<the slot's name>, not virtual, and called through the bases' names; the
// number in their comments is the slot's.
#ifndef E2150_BUILDING_H
#define E2150_BUILDING_H

#include "unit.h"
#include "array.h"
#include "mesh.h"
#include "player.h"
#include "objects.h"
#include "effects.h"
#include "unitbase.h"
#include "vehicle.h"

class Building;
class SupplyVehicle;

// Which sides of an area are meant, a bit each (Building::FUN_0042b0e0)
struct Type_0042b000 {
    unsigned bits_0 : 2;
    unsigned sides : 4;
    unsigned bits_6 : 26;
};

// The parameters of one kind of building (docs/FORMATS.md, "Parameters": 82
// words, the first 31 of them every unit's); Building::values gives them. An
// entry's id has its group's index in the high word, its own in the low, and -1
// is none.
struct BuildingValues {
    BYTE unknown_00[8];
    int field_8;                        // which kind of shadow it throws
    BYTE unknown_0c[0x10 - 0xc];
    int cost;                           // what it costs
    int build_ticks;                    // the ticks it takes to put up
    BYTE unknown_18[0x2c - 0x18];
    int field_2c;                       // the entry of the explosions as it falls down
    BYTE unknown_30[0x6c - 0x30];
    unsigned field_6c[4];               // what fits each of its mounts, 0 there's none; bit
                                        // 0x40000000: the player isn't offered it
    int kind;                           // its kind (BuildingKind)
    BYTE unknown_80[0xac - 0x80];
    int base_entry;                     // the entry of what a building it carries stands on
    int field_b0;                       // the look of the tunnel dug under it, or -1
    BYTE unknown_b4[0xb8 - 0xb4];
    int field_b8;                       // Building::FUN_0042f840 gives this one for bit 0x10,
    BYTE unknown_bc[0xc0 - 0xbc];
    int field_c0;                       // and this one for the others: not known what for
    int field_c4;                       // an id: how many supply vehicles it has room for is
                                        // looked up by it (Building::FUN_00431170)
    int field_c8;                       // the entry of what's shown as it's taken down, or -1
                                        // (Building::LS_00434e80)
    BYTE unknown_cc[0xd0 - 0xcc];
    int field_d0;                       // the entry of its puff_sources, or -1
    int power_needed;                   // 0: it needs none to be switched on
    BYTE unknown_d8[0xdc - 0xd8];
    unsigned carried_building_entry;    // the entry of the buildings it carries
    int carried_capacity;               // how many it can carry
    int supply_given;                   // the power a source gives
    unsigned field_e8;                  // how far it supplies others, in tiles
    unsigned field_ec;                  // and how far off a source of its own may be
    int field_f0;                       // how much a battery stores
    unsigned field_f4;                  // how its loads go in and out: 1 its loading animation
                                        // runs for one (Building::FUN_00423850), 0x10 and 0x20 it
                                        // has a door that vehicles drive in by (FUN_004239c0,
                                        // Building::FUN_00423a00)
    int loading_ticks;                  // the ticks between its loads
    BYTE unknown_fc[0x100 - 0xfc];
    int field_100;                      // the entry of the loads it makes or takes
    int field_104;                      // the ticks a load takes to become money
    int money_per_transport;            // how much money goes at a time
    BYTE unknown_10c[0x110 - 0x10c];
    int field_110;                      // the entry of the transport that takes its money
    BYTE unknown_114[0x118 - 0x114];
    int ammunition_entry;               // what a silo or plasma cannon shoots
    int field_11c;                      // added to the range of its shots
    BYTE unknown_120[0x124 - 0x120];
    int effect_entry;                   // the entry of the effect as it shoots or a unit leaves
    int field_128;                      // the ticks a silo or cannon recharges
    BYTE unknown_12c[0x130 - 0x12c];
    int field_130;                      // the entry of the marks along its edges, or -1
    Type_0042b000 sides;                // the sides that have marks
    int door_open_frame;                // the frame its door is open at
    BYTE unknown_13c[0x140 - 0x13c];
    int field_140;                      // the entry of the beams to those it's joined to
    int field_144;                      // 2: a load is taken only while its loading animation is
                                        // at its end (Building::FUN_00423ab0)
};

// A reference to a counted object, held while it lasts, as the game's
// functions return one
template <class T>
class Held {
public:
    __forceinline Held(CountedObject *none, int) : object((T *)none) {}      // a null one
    __forceinline Held(T *object) : object(object)
    {
        if (this->object)
            ++this->object->references;
    }
    __forceinline Held(const Held &other) : object(other.object)
    {
        if (object)
            ++object->references;
    }
    __forceinline Held &operator=(const Held &other)
    {
        hold(object, other.object);
        return *this;
    }
    __forceinline ~Held()
    {
        if (object)
            object->give_up();
    }

    T *object;
};

// A unit and the supply vehicle on its way to it, both held
struct HeldPair {
    __forceinline void destroy()        // as a destructor does, the last first
    {
        if (field_4)
            field_4->give_up();
        if (field_0)
            field_0->give_up();
    }
    __forceinline void let_go()         // the first's by a call
    {
        if (field_4)
            field_4->give_up();
        FUN_00497010(&field_0);
    }

    void deleting_destructor(unsigned flags);

    CountedObject *field_0;
    CountedObject *field_4;
};

// Those of a supply centre (Building::object_pairs)
class HeldPairArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00438510(Stream *stream);           // read
    virtual int FUN_00438710(Stream *stream);           // written
    virtual HeldPairArray *deleting_destructor(unsigned flags);   // the deleting destructor

    // The index of the pair with the unit, and with the supply vehicle if it isn't
    // 0, or -1
    int FUN_00438150(CountedObject *object, CountedObject *other);
    static const Vftable vftable;

    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

    // MFC's RemoveAt with a count of one
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        HeldPair *gone = &elements[index];
        for (int n = 1; n; n--, gone++)
            gone->destroy();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    __forceinline void let_go_at(int index)
    {
        int move = count - (index + 1);
        HeldPair *gone = &elements[index];
        for (int n = 1; n; n--, gone++)
            gone->let_go();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    HeldPair *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A unit that waits at a supply centre: the first words of an ObjectWithOrders,
// which Building::cost_to_reach weighs
struct Type_00433130 {
    CActive *object;
    int field_4;                        // it goes before all those without
    int field_8;                        // 0 to 2: each is worth 300 ticks of waiting
};

// Called with words about to go: does nothing
extern "C" void __stdcall FUN_005f0340(int *words, int count);

// What a unit's distance costs it in the order of those that wait, in ticks
// (Building::cost_to_reach): base_cost within ten tiles, and past them
// cost_when_far more, and cost_by_distance over the map's length
struct DistanceCost {
    int base_cost;
    int cost_by_distance;
    int cost_when_far;
};

// Room for a class's object that's constructed and destroyed by hand, so that it
// has the original's vtable
template <class T>
struct Room {
    DWORD words[sizeof(T) / 4];

    __forceinline T *operator->() { return (T *)words; }
};

// An array of buildings, held (Building::joined_objects), of ObjectArray's shape
class BuildingArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);           // read
    virtual int FUN_00474150(Stream *stream);           // written
    virtual BuildingArray *deleting_destructor(unsigned flags);   // the deleting destructor

    BuildingArray *construct();         // the constructor: empty
    void set_size(int size, int grow, int release);         // ObjectArray's

    static const Vftable vftable;

    Building **elements;                // the elements, held
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The same of units (Building::supply_units)
class UnitArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);           // read
    virtual int FUN_00474150(Stream *stream);           // written
    virtual UnitArray *deleting_destructor(unsigned flags);       // the deleting destructor

    UnitArray *construct();             // the constructor: empty
    __forceinline UnitArray *empty()        // the same inline
    {
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        set_vftable(this, &vftable);
        return this;
    }
    void set_size(int size, int grow, int release);         // ObjectArray's

    static const Vftable vftable;

    CActive **elements;                  // the elements, held
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// How src/lists.h's remove gives back one that has become empty
static __forceinline void delete_array(BuildingArray *array)
{
    array->deleting_destructor(1);
}
static __forceinline void delete_array(UnitArray *array)
{
    array->deleting_destructor(1);
}

// A building's entry on the ground (layer 0), or the same kind's for the tunnels:
// the next of its group
extern "C" unsigned __stdcall FUN_0042ff60(unsigned entry, int layer);

// The order of a SortedNumberArray of its shorter constructor: ascending
extern "C" int __stdcall is_less(const int *element, int value);

// The base of the arrays of words: its vtable is what their destructors leave
class NumberArrayBase {
public:
    void FUN_00431d00();                // the root's destructor

    static const Vftable vftable;
};

// An array of words whose destructor leaves AmmunitionLoadArray's base's vtable
// (locals of Building::FUN_00431d10 and SupplyVehicle::own_deleting_destructor)
struct Type_00438a80 {
    void destruct();                    // the destructor

    const Vftable *vftable;
    int *elements;                      // the elements
    int count;                          // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A unit that waits for ammunition at a supply centre, or an object with the orders
// for it (0x28 bytes): Building::waiting_orders and field_2c0 list them
class ObjectWithOrders {
public:
    ObjectWithOrders *construct_called();  // the constructor
    ObjectWithOrders *FUN_00437b60(const ObjectWithOrders *from);  // the copy constructor

    __forceinline void construct();     // the same inline (src/building.cpp)
    __forceinline void construct(CountedObject *object);    // with an object, held
    __forceinline void destroy();
    __forceinline void let_go();        // an element's, by its words' array's functions
    void destruct();                    // the destructor
    ObjectWithOrders *deleting_destructor(unsigned flags);  // the deleting destructor

    CountedObject *object;              // held
    int field_4;                        // it goes before all those without
    int field_8;                        // 0 to 2: each is worth 300 ticks of waiting
    int since_tick;                     // the tick it has waited from
    SortedNumberArray field_10;         // the weapons that a vehicle has been loaded for
};

// Those in an array, in the order they're to be supplied in
class ObjectWithOrdersArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004381d0(Stream *stream);           // read
    virtual int FUN_00438420(Stream *stream);           // written
    virtual ObjectWithOrdersArray *deleting_destructor(unsigned flags);  // the deleting destructor

    // The index of the object's, or -1
    __forceinline int find(CountedObject *object)
    {
        for (int i = 0; i < count; i++)
            if (elements[i].object == object)
                return i;
        return -1;
    }
    void FUN_00437d20(const ObjectWithOrders *element);  // one added, in its place
    typedef ObjectWithOrders Element;
    void set_size(int size, int grow, int release);         // MFC's SetSize
    static const Vftable vftable;

    void destruct();                    // the destructor
    ObjectWithOrdersArray *FUN_00439010(unsigned flags);  // its base's deleting destructor

    // SetSize to none
    __forceinline void remove_all()
    {
        if (elements) {
            ObjectWithOrders *element = elements;
            for (int n = count; n; n--, element++)
                element->destruct();
            deallocate(elements);
            elements = 0;
        }
        room = 0;
        count = 0;
    }

    // MFC's RemoveAt with a count of one
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        ObjectWithOrders *gone = &elements[index];
        for (int n = 1; n; n--, gone++)
            gone->let_go();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    ObjectWithOrders *elements;         // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A RECT whose constructor is called, not inline (Building::switch_power's)
struct Type_0041dee0 : public RECT {
    Type_0041dee0 *FUN_0041dee0(int left, int top, int right, int bottom);
};

// The building beside a tile that carries the building's kind and has room
// for one more, or 0
extern "C" Building *__stdcall find_carrier_beside(Building *building, int x, int y,
                                                   int layer);

// A tile a vehicle that comes out at a door can go to: the first free one ahead
// within length and wide tiles of it, or the door's own
extern "C" void __stdcall FUN_00433cb0(int x, int y, int layer, int direction, int length,
                                       int wide, const RECT *edges,
                                       const Position *position);

// Ammunition for one of a unit's weapons (12 bytes)
struct AmmunitionLoad {
    int weapon_number;                  // the weapon: twice its mount's number, and whether
                                        // it's the mount's second; -1 the unit's own
    int ammunition_entry;               // the ammunition's parameter entry
    int amount;                         // how much
};

// What a unit is brought
class __declspec(novtable) AmmunitionLoadArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0054f070(Stream *stream);           // read from a stream
    virtual int FUN_0054f160(Stream *stream);           // written to one
    virtual AmmunitionLoadArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef AmmunitionLoad Element;

    void destruct();                    // the destructor, out of line
    void set_size(int size, int grow, int release);         // MFC's SetSize

    AmmunitionLoad *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Their base's vtable, which the destructors store
class Class_0072cd80 { public: static const Vftable vftable; };

// A unit to bring ammunition to (0x20 bytes)
struct SupplyRequest {
    SupplyRequest *construct();         // the constructor
    void destruct();                    // the destructor
    SupplyRequest *deleting_destructor(unsigned flags);  // the deleting destructor

    CActive *supplied_unit;             // the unit, held
    int urgency;                        // each is worth three tiles of distance
    int asked_tick;                     // the tick it was asked at
    AmmunitionLoadArray ammunition;     // what
};

class __declspec(novtable) SupplyRequestArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0054f220(Stream *stream);           // read from a stream
    virtual int FUN_0054f430(Stream *stream);           // written to one
    virtual SupplyRequestArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef SupplyRequest Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    SupplyRequest *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Their base's vtable, which the destructors store
class Class_00737dd0 { public: static const Vftable vftable; };

// The vehicles of a supply centre (0x1e0 bytes; src/supply.cpp), which bring its
// ammunition to units
class SupplyVehicle : public Vehicle {
public:
    static const Vftable vftable;

    SupplyVehicle *construct();         // the constructor
    // Its own functions in the bases' slots
    SupplyVehicle *own_deleting_destructor(unsigned flags);  // 3: the deleting destructor
    int own_read(Stream *stream);               // 1: read
    int own_write(Stream *stream);              // 2: written
    void own_put_from_save();           // 322
    void own_release_all();             // 14 and 15: let go of by a level
    void own_leave_level(Level *level);
    void FUN_0054cce0();                // 8
    void own_set_cursors(CursorTable *cursors);  // 381: what a click on each kind of thing does
    void own_leave_map(int a);           // 16
    void own_change_player(PlayerPart *part, int b);    // 394, ChangePlayer
    int own_carry_out_action();         // 399: a tick of its action
    void own_take_up_action();          // 400: the action asked for taken up
    void own_stop_action();             // 401: stopped, as its script is
    void own_load_supplies();           // 261, 262: told to load, and to bring
    void own_bring_supplies();
    int own_is_loading_supplies();      // 263: whether it's loading
    int own_is_bringing_supplies();     // 264: whether it's bringing some
    int own_has_units_to_supply();      // 265: whether it has any units to go to
    int own_set_loading_building(Building *building);  // 266: another building to load at
    int own_loading_place_x();         // 268 to 270: where it loads
    int own_loading_place_y();
    int own_loading_place_layer();
    int own_waiting_place_x();         // 271 to 273: where it waits
    int own_waiting_place_y();
    int own_waiting_place_layer();
    CActive *own_get_unit_to_supply();  // 274: the unit it's going to
    int own_can_reach_unit_to_supply();  // 275: whether it can be reached
    int own_is_unit_to_supply_gone();   // 276: whether it's gone
    int own_end_unit_to_supply();       // 277: that one done with; the next
    int own_unit_to_supply_x();        // 278 to 281: where that is
    int own_unit_to_supply_y();
    int own_unit_to_supply_layer();
    int own_is_at_unit_to_supply();     // 282: whether it's there
    void own_hold_unit_to_supply();     // 283: that one made to wait for it
    CountedObject *own_find_supply_building();  // 284

    // Its other functions
    void FUN_0054d430();                // actions 0x17 and 0x18 taken up
    void give_back_units();             // its units given back
    int is_at_unit(WORD *height);       // whether it's where its unit is
    int FUN_0054db40(Building *building);           // another building to load at
    void FUN_0054dd60(Building *building);  // a building gone that it loaded at
    void FUN_0054ddb0(int *room);       // unloaded: how much there's room for
    int FUN_0054df50(const SupplyRequest *what, int count, int *room);  // a unit added
    void FUN_0054e070();                // its units in order, and the first set out to
    void FUN_0054e0c0();
    void FUN_0054e490();                // its unit's weapons loaded
    __forceinline SupplyRequest *current();
    __forceinline void lower();
    __forceinline void give_back();

    Building *loading_building;         // the building it loads at, held
    Position loading_place;             // where
    BYTE loading_angle;                 // and at which angle
    WORD field_1a4;
    Position waiting_tile;              // where it waits, in tiles
    Building *last_loading_building;    // the building it loaded at last, held
    SupplyRequestArray units_to_supply;  // the units it goes to
    int next_unit;                      // which one is next, or -1
    int ammunition_count;               // how much ammunition it carries
    BYTE journey;                       // 1: it goes to load; 2: to a unit
    int supply_wait_ticks;              // ticks left to wait
    int animation_frames_left;          // frames of its mesh's third animation left
    signed char animation_step;         // and which way they go
    WORD end_height;                    // the height to end at
};

class MoneyTransport;

class LinkBeam;
class Building : public CActive {
public:
    static const Vftable vftable;

    int FUN_005374f0();                 // its kind (+0xfc)

    // Its own functions in the bases' slots
    int own_make_from_entry(int id);    // 6
    void own_get_position(int number, Position *point);  // 21: one of the four
                                        // points of its mesh it's shot at
    void own_get_target_point(Position *point);         // 22
    int own_nearest_target_point(const Position *from, Position *point);  // 23: the
                                        // nearest of those, and which
    void FUN_0041d2f0(int number, Position *point);     // 298: one of the
                                        // four of its mesh that vehicles come out at
    int own_nearest_exit_point(const Position *from, Position *point);  // 24
    int own_is_wall();                  // 45
    int FUN_0041a3f0();                 // 47
    int FUN_0041d1b0();                 // 317
    void own_set_seen_by_player(int now);  // 303
    void own_seen_by_more(int players);  // 309
    void FUN_0041b4b0(int players);     // 310
    MapObject *own_leave_remains(int amount, int kinds);  // 64
    int FUN_0042aff0();                 // 323: whether it's a copula
    void FUN_0042ffd0(Position *point, int *direction);        // 330
    void own_best_weapon_range(Position *point, int *direction);  // 331
    void FUN_004303b0(CActive *vehicle);                  // 333
    int FUN_0042eff0();                 // 351
    int FUN_0042f060();                 // 352
    int FUN_0042f840(int bits);         // 353: not known what for: one of two
                                        // values of its kind, field_b8 for bit 0x10
    int FUN_00434b10(CountedObject *weapon);   // 338
    void own_destroy(int amount, int kinds);  // 62
    void FUN_00430150(CActive *vehicle);            // 332: a vehicle it let out has gone

    void choose_tick_function();
    void FUN_00417d00();
    void level_ground_at(int x, int y, int layer, int direction, int makes_objects);
    void FUN_0041a4c0(int x, int y, int direction, Position *point);  // a tile's middle
    int FUN_0041a4f0(int x, int y, int direction);  // the height it would stand at there
    void FUN_0041a5c0(const Position *position, const BYTE *angles, int height);
                                        // hung from a transport, to stand at the height
    void FUN_0041a7a0(int height);
    void FUN_0041ad80(int x, int y, int direction);      // set down there
    int FUN_00419e10(int x, int y, int layer, int direction);   // 321: put at a tile without
                                        // asking whether it can stand there; the ground levelled
    void FUN_0041a9a0(int x, int y, int layer, int direction);  // a mark on each of its tiles
    void make_side_panel(int x, int y, int layer, int side, int entry);  // and at a tile's side
    void FUN_0041df00(int x, int y, int direction);     // the next it's to carry put there
    int FUN_0041e210(int x, int y, Type_0042b000 sides); // the direction it's to have there
    int FUN_0041e6e0(int x, int y, int layer, int height);
    int FUN_0041e870(int x, int y, int layer, int height);
    BYTE supply_reaches(const Position *position, int needed);
    int FUN_0042a640(int x, int y, int layer);
    void FUN_0041aef0(int is_put, int by);
    void own_leave_map(int keeps_number);  // 16
    int own_put_at_tile(int x, int y, int layer, int direction, int flags);  // 13
    int own_give_command(UnitCommand *command);    // 377
    __forceinline void forget(Building *other);         // no longer joined to it
    void occupy_tiles(int what, int x, int y, int layer, int direction);     // 357: on its
                                        // tiles, or off them
    void FUN_0041b270(const Position *position, const BYTE *directions);
    void FUN_0041b8b0();                // put on the map: switched on if it can be
    void FUN_0041b990(int quietly);     // added to its player's part, by its kind
    void FUN_0041baa0(int unused);      // and removed
    void switch_off();
    void FUN_0041d550();                // switched on if it can be
    void switch_power(int on);
    Building *construct();              // the constructor
    void destruct();                    // the destructor
    Building *own_deleting_destructor(unsigned flags);  // 3
    void own_set_up(int number);        // 7: with the weapons its entry names
    void own_leave_ways();              // 350: gone from where it stood
    void FUN_0042cba0();                // and from the lines of its joins
    void own_release_all();             // 14: what it holds let go of
    void own_leave_level(Level *level);         // 15: a level going
    void own_be_destroyed();            // 61
    int own_tick(int bits);             // 40
    __forceinline void go_with(int flags);
    __forceinline void both_go(Building *next);
    int own_read(Stream *stream);               // 1: src/buildingsaved.cpp
    int own_write(Stream *stream);              // 2
    // What the kinds do in a tick: tick_function is one of these
    int FUN_00546c50_s0();              // a power plant, a research centre: nothing
    int LS_00557310();                  // most others: nothing either
    int FUN_00425750();                 // units made and let out
    int FUN_00425da0();                 // the factories and bases: that
    int FUN_004260a0();                 // a mine that fills containers
    int FUN_004262c0();                 // the LC's, which sells what it mines itself
    int FUN_00426580();                 // a refinery: containers sold
    int FUN_00426750();                 // a transport base: and the money kept, to be sent away
    int FUN_004268c0();                 // the LC's mine that keeps its money so
    int FUN_00426ac0();                 // a silo: rockets shot at a point
    int FUN_00426f50();                 // a plasma cannon
    int FUN_004272a0();                 // a solar battery: its panel turned and folded
    int FUN_004274d0();                 // a teleport, a tunnel's entrance: vehicles let through
    int FUN_004274e0();
    int FUN_00427d80();                  // a copula: a building put up or taken down
    int FUN_00428190();                 // a space station: its transport's door
    int LS_00428830();                  // a recycle centre: vehicles recycled
    void door_tile(int facing, int *x, int *y, unsigned *side);     // its door's tile, of
                                        // its own 4 by 4, and the side
    void FUN_0042ad00(CountedObject *object, const Position *position, int direction,
                      int levels_ground, int second);  // 322: another building to put up
    int FUN_0042b470();                 // more of it up; whether it's done
    int FUN_004255d0();                 // a battery: its stock filled or used
    int FUN_00428430();                 // a wall: going down
    int FUN_004280d0();                 // a laser wall
    void FUN_0042bc20(Building *other, int close);          // another joined to it; close:
                                        // known to be within 5 tiles
    void switch_join(Building *other, int on, int flags_only);  // what joins them switched
                                        // on or off
    int FUN_0042d020(int index);
    void toggle_join(Building *other);              // joined if it isn't, or no more
    void FUN_0042d920(int x, int y, int other_x, int other_y);  // those on two tiles
    int FUN_0042dab0(Building *other);
    int FUN_0042dcf0(Building *other);              // whether something stands between them
    BYTE FUN_00429c40(const Position *position);        // a tile; whether one beside it
                                        // carries it
    void FUN_00433ad0(const Position *position);
    void find_exit(int x, int y, int layer, int direction, const RECT *edges,
                   const Position *position);
    void FUN_00431740(CountedObject *other, CActive *object, int asked_tick);   // a pair out
                                        // of its object_pairs, its unit waiting again
    void FUN_00432ea0();                // those that wait and aren't its player's any more
                                        // dropped
    // Inline in src/buildingticks.cpp
    __forceinline void mount(Held<CActive> &weapon, int entry, int place);
    __forceinline void start_money();
    __forceinline int sell();
    __forceinline void add_load();
    __forceinline void keep();
    __forceinline void send_kept();
    __forceinline void move_door();
    __forceinline void set_money(int money);
    __forceinline int pay(int amount, int reason);
    __forceinline void make_next(int index);
    __forceinline void point_at(int slot, Position *position);
    __forceinline Shot *make_rocket();
    __forceinline void aim(Shot *shot);
    __forceinline Shot *shot() { return (Shot *)shot_in_silo; }
    __forceinline void flash_door(int index);
    __forceinline void take_off_map();
    __forceinline void turn_work();
    __forceinline void level_ground();
    __forceinline void show_stock();
    __forceinline void mark_door(int on);
    __forceinline void unjoin(Building *other);
    __forceinline int free_place();
    __forceinline int is_joined(Building *other);
    __forceinline int distance_to(Building *other);
    __forceinline int shares_with(CActive *other);
    __forceinline int keeps_apart(CActive *object);
    __forceinline UnitCommand *send_away(CActive *vehicle);
    int has_room_to_carry();            // whether there's room for one more carried
    BYTE can_carry_at(Building *building, int x, int y, int layer, int any, int occupied);
    void forget_building_to_carry(int x, int y);  // what it was to carry at a tile
                                        // isn't to come
    void start_carrying(Building *building);        // one carried
    void stop_carrying(Building *building);         // and no more
    int FUN_0041ef80();                 // whether it carries all it can
    // The next of its part's sources that reaches the position, or it
    Held<Building> next_source_reaching(int *index, const Position *position);
    Held<Building> FUN_0041f150(int *index);
    void balance_supply();              // what it lacks or has over shared among those of kind
                                        // 4 it supplies, or some of the others let go
    int FUN_0041f9e0(int amount);
    int find_power_source(int unless_on);  // a source found, unless told not to when it's on:
                                        // whether it's on
    int find_source();
    void lose_source();
    void add_supplied_building(Building *building);  // one it now supplies
    void FUN_004200e0(Building *source);            // another source takes it, and those it
                                        // supplied
    int FUN_004203c0();
    void FUN_00420420(int percent);
    int FUN_004204b0(const Position *position);
    int FUN_00420680(const Position *position);
    void leave_supply();
    void remove_supplied_building(Building *building);
    void share_supply(int is_going, int off_list);
    void FUN_00423020(int percent, int inner);      // what it gives by the light on it
    int FUN_00422d30();                 // the power it has to give
    int FUN_00422d70();
    void FUN_00423250(int angle, int from_source);
    void FUN_004233c0(int angle);
    int find_resource_tile(Position *point);    // the first tile with resources within
                                        // 3 of it
    int FUN_00423530(int x, int y);     // the resources within 3 of a tile
    int FUN_00423600();
    int FUN_00423620();                 // those within 3 of it, in money
    Held<MapObject> FUN_00423670();         // what it holds in slot 33's 0,
                                        // taken
    int FUN_004236e0();                 // whether there's something to take
    void FUN_00423730();                // the next load
    void FUN_004237b0(MapObject *object);
    int FUN_004237e0();                 // whether it can take one
    void FUN_00423820();                // reserved now
    void give_up_reservation();         // and no more
    void FUN_00423850(int loads);
    int FUN_004239b0(int place);
    void door_points(int x, int y, int facing, int *inside_x, int *inside_y,
                     int *outside_x, int *outside_y);
    void FUN_004239c0(BYTE place);
    void FUN_004239f0(int place);
    int FUN_00423a00(int place);
    int get_is_on();
    int FUN_00423ab0();
    void FUN_00423af0();
    void FUN_00423b40(Position *point, int *direction);
    int take_money_to_send();           // the money for a load out, and counted as sent
    void FUN_00423d00(int enabled);     // EnableSendingToBase's
    void FUN_00423d90(Position *point, int *direction);
    Held<MapObject> FUN_00423e10(int *amount);
    int take_money_to_go();
    void receive_money(int amount);
    int FUN_00422db0();                 // what its source gives, and what more is needed
    int FUN_0042eed0();
    int FUN_0042ef50();
    void FUN_0042be60(CountedObject *object, Building *other);
    int FUN_0042a790(int x, int y, int layer, const Position *position, int direction);
    void FUN_0042ea30(int id, int on);
    void LS_0042b930(MapObject *object);
    void own_set_cursors(CursorTable *values);  // 381
    void FUN_004285a0(Shot *shot);              // the weapon that's ready shoots at a shot
    BYTE can_stand_at(const Position *position, int direction, int any);
    BYTE FUN_00428630(const Position *position, int direction, int any, int one,
                      Position *out);
    BYTE FUN_004292d0(const Position *position, int direction, int any, int one,
                      Position *out);
                                        // whether it can stand there
    void send_money();
    int FUN_004240e0();
    void FUN_00425590();
    void FUN_0041a7d0(int x, int y, int layer, int direction);
    void FUN_0042b000();
    void FUN_0042b080();
    void FUN_0042b0e0(int later, int side);
    void FUN_0042d630(Position *point, int slot);
    void FUN_0042be60(LinkBeam *beam, Building *other);              // one between it and
                                        // another, kept by the other's place among its two
    void FUN_0042e7a0(Position *point, int *direction, int slot);
    void next_exit_point(Position *point, int *direction, int slot);    // the same; -1: the
                                        // next of two, or the other where it can't be stood on
    int get_makes_units();              // whether it makes units
    __forceinline int makes_units()     // and inline
    {
        // A factory, the LC's, a base or a water base: by number, as not all that
        // include this have src/buildingkind.h
        if (building_kind == 6 || building_kind == 0x21 || building_kind == 5 || building_kind == 7)
            return 1;
        return 0;
    }
    ProductionRecord *record_in_production(int id);  // a record of its production, by its id
    int FUN_0042ed10();
    void FUN_0042ed20();
    CountedObject *FUN_0042ed70();      // the vehicle it's letting out, or 0
    int FUN_0042edb0(int id);           // how many of a record are still to be made
    int FUN_0042ee00(int id);           // and how many were asked for
    int FUN_0042ee30();                 // the record it's making, or -1
    int FUN_0042ee40();                 // how long that takes in all
    int FUN_0042ee60();                 // how far it is
    int FUN_0042ee80();                 // whether the units limit holds it
    int carried_count();                // how many it carries
    int FUN_0042f3b0(int x, int y, int layer);
    void FUN_0042f0c0(int x, int y, int layer);  // told to shoot at a tile: the one of those
                                        // it carries whose turn it is
    void FUN_0042f250(Building *building);          // one it carries moved to the end
    void FUN_0042f5b0(int entry);
    void item_researched(int item);     // its player now has it
    void FUN_0042f650(int id, int other, BYTE change);   // a production record changed
    void link_to(Building *building);               // its linked_building set
    Building *get_linked_building();    // and returned
    void FUN_00430d10(ObjectArray *out);  // the other ends a vehicle can go in to
                                        // come out here
    void mark_exit_tiles();
    void FUN_004310b0(Position *point, int *direction);
    void link_and_mark_tile(Building *building);    // the same, and its tile's
                                        // bit 18 (g_tiles) with it
    void FUN_00431170(CActive *object);
    void remove_waiting_unit(CActive *object);      // out of its supply_units
    void FUN_00431d10(SupplyVehicle *vehicle);      // one that brings ammunition loaded
    void FUN_00431650(CountedObject *other, CountedObject *object);     // a pair out of
                                        // its object_pairs
    int FUN_00431940(CountedObject *object);
    __forceinline int ammunition(int id);
    void own_fill_weapon(Weapon *weapon);
    void own_ask_for_supply();
    void FUN_00433760(CActive *unit);
    __forceinline void fill(Weapon *weapon);
    __forceinline void refill(Weapon *weapon);
    void set_tile_bits(int on, int x, int y, int direction);    // its tiles' bits 12 to 14
                                        // set to 4, or cleared
    void own_show_on_tiles(int shown);  // PlacedObject::show_on_tile for each of its tiles
    WORD players_who_see(Position position);
    void own_put_from_save();           // put on the map from a saved game
    void FUN_0042f870();                // 363
    void own_change_player(PlayerPart *part, int b);    // 360: given to another player
    void FUN_00422170();                // those that go with it destroyed soon after it
    int FUN_00425db0();
    int FUN_00432bd0(CActive *unit);            // whether it can reach one that waits
    int FUN_00433270();                 // whether those that wait need a load's worth
    void FUN_0041b520();
    __forceinline void destroy_wall(PlayerPart *part);
    __forceinline void doom(int ticks);
    __forceinline void drop_source();   // its supplier let go of
    CActive *FUN_00432d30();            // the nearest of its idle units
    int cost_to_reach(const Type_00433130 *unit);   // what its distance costs
    // A unit that waits for ammunition, for a supply centre (tick -1: from now)
    void add_waiting_unit(CountedObject *object, unsigned tick, int goes_first);
    int FUN_004315d0(CountedObject *object);
    void FUN_004318f0(int id, int count);
    void FUN_00431a80();
    void FUN_00433000(int *all, int *idle);
    void FUN_00434580(const Position *position, int direction, Position *point,
                      int *out);
    void transport_waiting_place(Position *point, int *direction);  // where the transport
                                        // waits by it (Player::FUN_00473090)
    int FUN_00434680();
    int FUN_004346a0();
    void set_transport_centre_active(int active);  // whether transports come to it
    int FUN_004346d0();
    void get_exit_target(Position *position);
    __forceinline void tile_at(int slot, Position *point, int *direction);
    __forceinline int nearest(int first, const Position *from, Position *point);
    __forceinline void count_sent(int amount);      // money sent to base
    int FUN_00434710();
    int FUN_00434a10();
    int FUN_00434a20();
    int FUN_00434a30();
    void FUN_00434770(int x, int y, int kind);      // rain, snow, a storm, meteors or
                                        // wind there
    int FUN_004273f0();
    void FUN_0042fab0();                // 356
    int FUN_0042d460(const Position *point, int x, int y); // whether a tile isn't on its
                                        // way to a point
    void FUN_00430400(CActive *vehicle);                  // 334
    void FUN_00434a60(int number);
    int FUN_00434b00();
    // What a unit that waits is brought, and what it weighs and costs: 0 there
    // isn't room or money for any, 1 it needs none, 2 for a part, 3 all of it
    // (src/buildingloads.cpp)
    BYTE FUN_004324b0(ObjectWithOrders *waiting, int room, int money, SupplyRequest *what,
                      int *weight, int *cost);
    // Only in Lost Souls (src/buildinglater.cpp)
    int LS_00430bf0(ScriptedUnit *vehicle);     // 366: whether a vehicle can come in
    int FUN_00437920(CActive *vehicle, int from_x, int from_y);  // its next step, or what to do
    int own_recycle_percent();          // its recycle percent
    void LS_00434e80();                 // taken down, with those it carries
    void LS_00435120();                 // left where a transport hung it
    void let_fall();                    // let fall to the ground
    void LS_004353b0();
    void LS_004353d0(BYTE how);         // its weapons of the kind 10 told to look for targets
    int LS_00435480();                  // themselves; whether they do
    void list_commands(SelectionCommandArray *commands);  // 395: those it can be given now added
    int own_has_command(int command);   // whether it can be given a command

    // CActive's own (src/unit.h), called past the slots
    void FUN_00410520(int a);           // 309
    void FUN_00410560(int a);           // 310
    void set_changed();                 // to be shown again
    int FUN_0040c020(int id);           // 6
    MapObject *FUN_0040d780(int a, int b);          // 64
    int rank_value(int a);
    int find_better_shield();
    int FUN_00411280();
    void FUN_00410840();
    void say_message_at(int message, const Position *position, int a);      // its player told

    __forceinline BuildingValues *values() { return (BuildingValues *)entry_values; }
    // An animation's frame set, unless it's past the last
    __forceinline void set_frame(int animation, int frame)
    {
        if (frame < (int)mesh->frames(animation))
            animation_frames[animation] = frame;
    }
    __forceinline void exit_at(const Position *position, int direction,
                               Position *point, int *out);          // the same inline
    // The same where it's known to have some
    __forceinline int has_charge()
    {
        if ((unsigned)energy_room > 0)
            return (unsigned)(energy * 100) / (unsigned)energy_room > 1;
        return 0;
    }
    // Whether it has something to give: over 1% of what it can store
    __forceinline int has_stock()
    {
        if (energy > 0 && (unsigned)energy_room > 0)
            return (unsigned)(energy * 100) / (unsigned)energy_room > 1;
        return 0;
    }
    __forceinline int has_parts();      // whether it has a mount, or can have a shield
    // The players that see it changed: its two objects told
    __forceinline void show()
    {
        if (has_puff_sources) {
            WORD players = seen_by | seen_by_before;
            if (players != puff_players) {
                puff_players = players;
                for (int i = 0; i < 2; i++)
                    if (puff_sources[i])
                        puff_sources[i]->set_seen_by(puff_players);
            }
        }
    }

    int (Building::*tick_function)();   // what it does in a tick, by its kind
    int number;                         // its number in its part, or -1
    int building_kind;                  // BuildingKind: its parameters', unless a player of
                                        // another race has it
    int kind_before;                    // and what it was then
    Position target_point;              // the point it's shot at, unless it's a wall
    BYTE unknown_10a[2];
    Building *supplier;                 // the building it's supplied by, held
    int is_to_be_on;                    // whether it's to be on
    int is_on;                          // whether it is
    int seeks_source;                   // 1 while it looks for a source again,
    int source_search_ticks;            // in so many ticks
    BYTE building_flags;                // BuildingFlags (src/buildingstate.h)
    BYTE unknown_121;
    WORD ticks_to_destruction;
    PuffSource *puff_sources[2];        // the smoke over it as it works, held
    int has_puff_sources;
    WORD puff_players;                  // the players it's shown to
    BYTE puff_look_ticks;               // ticks to the next look at who sees it, from 30
    BYTE unknown_133;
    Building *field_134;                // the building being put onto it, held
    BYTE left_to_carry;                 // how many more it's to carry
    BYTE unknown_139[3];
    PositionArray places_to_carry;      // where they are to be
    int state;                          // BuildingState (src/buildingstate.h)
    Building *carrier;                  // the building that carries it, held
    ObjectArray carried;                // the buildings it carries
    int supply_given;                   // the power it gives
    int supply_percent;                 // and how much of its best that is
    int is_source;                      // whether it's a source itself
    ObjectArray *supplied;              // while it is: the power plants, transmitters and
                                        // batteries it supplies
    ObjectArray *other_supplied;        // and the others
    int source_power;                   // as a source: the power it has,
    int source_power_taken;             // and how much of it others take;
    int source_stock;                   // the same of what the batteries have stored
    int source_stock_taken;
    int energy_room;                    // how much energy it can store,
    BYTE unknown_194[4];
    int field_198;                      // how much it stores a tick
    int energy;                         // and has stored
    int state_ticks;                    // its state's ticks
    int ticks_of_record;                // how long what it makes takes in all
    NumberArray production_queue;       // the records it's to make, in turn
    int record_being_made;              // the one it's making, or -1
    int needs_units_limit;              // whether what it makes counts against the units limit
    int production_money;               // the part of the limit kept free for it
    int production_index;               // its place in production_queue, or -1
    BYTE production_mode;
    BYTE unknown_1cd[3];
    CActive *leaving_vehicle;           // the vehicle it's letting out, held
    int exit_target_to_send;            // whether that's to be sent to exit_target
    Position exit_target;               // where its units go
    BYTE unknown_1de[2];
    int ticks_to_payment;               // the ticks to the next piece of money
    int payment_failed;                 // whether the last couldn't be paid
    int money_step;                     // what goes, or comes, at a time,
    int money_so_far;                   // has so far,
    int money_in_all;                   // and will in all
    BYTE next_exit_slot;                // which of its two exits is next
    BYTE unknown_1f5[3];
    int is_reserved;                    // a load is kept for a vehicle on its way, for 400
    unsigned reserved_tick;             // ticks from this one
    Position mined_tile;                // the tile it mines
    BYTE unknown_206[2];
    int field_208;                      // whether it works on a load brought to it
    int resources_brought;
    int field_210;                      // the ticks until that's money
    BYTE field_214;                     // the vehicle that has its door: 1 or 2, 0 none
    BYTE unknown_215[3];
    int money_to_go;                    // money to go
    int money;                          // money it holds: counted with the player's
    int field_220;                      // not known: only read from and written to a save
    int ammunition_entry;               // the entry of what a silo or plasma cannon shoots
    CountedObject *shot_in_silo;        // held
    int has_shot_target;                // whether it has a point to shoot at,
    Position shot_target;               // which is this
    BYTE unknown_236[2];
    MapObject *raised_building;         // the building a copula puts up or takes down, held
    Position raised_position;           // where, in tiles
    BYTE unknown_242[2];
    int raised_direction;               // its direction
    int field_248;                      // whether the ground under it is made level
    RECT levelled_area;                 // the tiles that are
    int raising_ticks;                  // the ticks it takes to put up, -1 to take down; for
                                        // one that falls, how long that takes
    int levelled_height;                // the height the ground gets, or the building goes
                                        // down to
    DWORD raising_step;                 // how much of it a tick does; for one that falls, what
                                        // it leaves (own_destroy's two parameters)
    BuildingArray *joined_objects[2];   // the beams between it and each of the next two
    Building *joined_buildings[2];      // the walls it's joined to, held
    int joins_on[2];                    // whether each join is on
    BYTE held_up_joins;                 // a bit each: the join waits until what stands on its
                                        // line has gone (STATE_JOIN_WAITS)
    BYTE unknown_281[3];
    int field_284;                      // whether what stands there is looked at in this tick
    MoneyTransport *money_transport;    // the transport for its money, held
    int field_28c;                      // the money that one is to take
    int field_290;                      // the money it's to have, by the player's command
    Building *linked_building;          // the other end of a tunnel or teleport, held
    int field_298;                      // whether a vehicle comes through from that
    int is_paired;                      // 1 for both of a pair just set down
    BYTE suppliers_response;            // how soon a unit is supplied, 0 to 2: the player's
    BYTE unknown_2a1[3];
    UnitArray *supply_units;            // a supply centre's vehicles, while it has any
    int field_2a8;                      // how many it has room for, or -1: not asked yet
    ObjectWithOrdersArray waiting_orders;  // the units that wait for ammunition,
    ObjectWithOrdersArray field_2c0;    // and those that wait for some it can't make now
    HeldPairArray object_pairs;         // the units that a vehicle is on its way to
    int is_transport_centre_active;     // whether transports come to this transport centre
    BYTE field_2ec[3];                  // what a weather control is to make: a tile, and which
                                        // weather
    signed char field_2ef;              // what the headquarters' computer does, or -1
    int ai_number;                      // the computer player's number for it: AiBuilding in the
                                        // high half (src/aifeatures.h), a count in the low
};

// Whether the building's player and the other's owner are friends, by the bits of
// this one's part
__forceinline int Building::shares_with(CActive *other)
{
    PlayerPart *theirs = other->player_part();
    PlayerPart *part = player_part();
    if (!theirs)
        return 0;
    int shared = theirs->player->player_bit & part->friends;
    return shared;
}

extern "C" const int g_arc_tangents[257];       // arctangents

// The direction of a line, 256 a turn: 0 up the map, 0x40 along it
static __forceinline int direction_of(int x, int y)
{
    if (y == 0)
        return x < 0 ? 0xc0 : 0x40;
    if (x == 0)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[(y << 8) / x] + 0x40;
            return 0x80 - g_arc_tangents[(x << 8) / y];
        }
        if (x > -y)
            return (0x40 - g_arc_tangents[-((y << 8) / x)]) & 0xff;
        return g_arc_tangents[-((x << 8) / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-((y << 8) / x)];
        return g_arc_tangents[-((x << 8) / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[(y << 8) / x] + 0xc0;
    return 0x100 - g_arc_tangents[(x << 8) / y];
}

#endif
