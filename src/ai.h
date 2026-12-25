// The computer player. ResearchAi is what a player makes at +0x58, for
// the whole game: which production records it orders by role, and what to
// research. PartAi is what the player's part in a level makes at
// +0x12c: what it builds, orders and does with its units there. Only what
// our code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_AI_H
#define E2150_AI_H

#include "array.h"
#include "counted.h"
#include "part.h"
#include "collection.h"
#include "command.h"
#include "research.h"
#include "params.h"

class Player;
class MapObject;
class UnitList;
class PlayerPart;
class CActive;
class Building;
class UnitCommand;
class Stream;
class PlacedObject;
class RunningScript;

// The vtables the arrays' destructors start with, the array template's by its
// element (they end with their root's, ArrayRoot's): the array classes
// themselves derive from it and add the streams' slots
class Class_0073aad8 { public: static const Vftable vftable; };
class Class_0073aae8 { public: static const Vftable vftable; };
class Class_0073aaf8 { public: static const Vftable vftable; };
class Class_0073ab08 { public: static const Vftable vftable; };
class Class_0073ab18 { public: static const Vftable vftable; };
class PlainResearchArrayInUse { public: static const Vftable vftable; };
class OrderedBuildingArrayInUse { public: static const Vftable vftable; };
class OrderedProductArrayInUse { public: static const Vftable vftable; };
class Class_0073abd0 { public: static const Vftable vftable; };
class Class_0073abe0 { public: static const Vftable vftable; };
class Class_0073abf0 { public: static const Vftable vftable; };
class Class_0073ac00 { public: static const Vftable vftable; };

// What ResearchAi knows of the parameter entries it could research
// (ResearchAi::list_entries_to_research goes through the groups by type: ResearchAi::add_weapon,
// ResearchAi::add_ammunition, ResearchAi::add_chassis, ResearchAi::add_equipment): each its entry's id, the
// time (ResearchAi::research_time_of_entry) and cost of what's left to research for it, 0 for none and
// 0x10000 or more for never, and some of the entry's values, by their offsets
struct WeaponResearch {
    // A new element's id is -1
    WeaponResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned fire_rate;                 // from +0x78, +0x7c and +0x5c (ResearchAi::add_weapon)
    unsigned lasting_fire_rate;         // from those and +0x84, or 0 with +0x80
    unsigned burst_time;                // from those and +0x88
    unsigned ammunition_kind;           // the entry's +0x68: what AmmunitionResearch's
                                        // ammunition_kind is compared with
                                        // (ResearchAi::choose_weapon_to_research)
    unsigned field_18;                  // its +0x74
    unsigned research_cost;             // the cost to research it
    unsigned mount_mask;                // its +0x3c, a mask masks_match matches
    unsigned field_24;                  // its +0x40
};
struct AmmunitionResearch {
    AmmunitionResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned ammunition_kind;           // its +0x54
    unsigned damage;                    // its +0x84
    unsigned field_10;                  // its +0x74
    unsigned research_cost;             // the cost to research it
};
struct ChassisResearch {
    ChassisResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned research_cost;             // the cost to research it
    unsigned chassis_kinds;             // bits by its kind (ResearchAi::add_chassis): 1, 2, 4 and 8 by
                                        // ParameterGroup::FUN_0047b230, 0x100 to 0x1000
    int weapon_mounts;                  // how many of first_mount_mask and second_mount_mask there are
    unsigned first_mount_mask;          // its +0x6c and +0x70, masks masks_match matches
    unsigned second_mount_mask;         // with WeaponResearch's mount_mask
    unsigned hit_points;                // its +0x38
    unsigned field_20;                  // its +0x40
};
struct EquipmentResearch {
    EquipmentResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned research_cost;             // the cost to research it
    unsigned equipment_kind;            // 0 or 1 by its kind, or its +0x4c (ResearchAi::add_equipment)
    unsigned mount_mask;                // its +0x3c
    unsigned field_14;                  // its +0x40
};
struct PlainResearch {
    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned research_cost;             // the cost to research it
};

// Their arrays (0x14 bytes each; the shape of MFC's CArray)
class WeaponResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577060(Stream *stream);
    virtual int FUN_005771e0(Stream *stream);
    virtual WeaponResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef WeaponResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The groups of type 3's
class AmmunitionResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577340(Stream *stream);
    virtual int FUN_00577470(Stream *stream);
    virtual AmmunitionResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef AmmunitionResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Type 1's
class ChassisResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577580(Stream *stream);
    virtual int FUN_005776f0(Stream *stream);
    virtual ChassisResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef ChassisResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Type 6's that aren't of the kind 0x802 (ResearchAi::add_equipment)
class EquipmentResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577840(Stream *stream);
    virtual int FUN_00577970(Stream *stream);
    virtual EquipmentResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef EquipmentResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// And those that are
class MountResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577840(Stream *stream);
    virtual int FUN_00577970(Stream *stream);
    virtual MountResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef EquipmentResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Types 7's and 4's
class PlainResearchArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00577a80(Stream *stream);
    virtual int FUN_00577b70(Stream *stream);
    virtual PlainResearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef PlainResearch Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What a player makes at +0x58 (0xe0 bytes; constructor ResearchAi::construct, given
// the player): counted, references at +4. AddResearch and FUN_0058db40 call
// choose_all_records on it after a change.
class ResearchAi : public CountedRoot {
public:
    virtual int FUN_00573a20(int unused);  // its tick: work_to_do's bits carried out

    static const Vftable vftable;

    // The slots before are the base's: its own functions in them (its kind;
    // read from a stream, written to one; the deleting destructor)
    int own_class_bits();
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    ResearchAi *own_deleting_destructor(unsigned flags);

    ResearchAi *construct(Player *player);                  // the constructor
    ResearchAi *FUN_005735f0();         // the same, for a stream to fill

    // What to research
    // The best damage of the ammunition of that kind it can research, in id's group
    unsigned best_ammunition_damage(unsigned ammunition_kind, unsigned id);
    int choose_weapon_to_research();    // which of weapons_to_research's, by its worth, or -1
    int choose_ammunition_to_research();  // which of ammunition_to_research's, or -1
    int quickest_weapon_for_mask(unsigned mask);  // the quickest of weapons_to_research's for the mask, or -1
    int quickest_weapon_needed();       // the quickest for a chassis_to_research there's none for
    void research_the_best();           // the best of all queued, while the queue's empty
    int research_time_of_item(int item, int *cost);  // the time to research the item and what it
                                        // needs, 0x10000 if it can't be; its cost added
    int research_time_of_entry(unsigned id, int *cost);  // the same for an entry, with those
                                        // before it in its group
    int first_item_for_item(int item);  // the item to research first for the item, -1
                                        // if the player has it, -2 if it needs itself
    int first_item_for_entry(unsigned id);  // the same for an entry
    void add_equipment(ParameterGroup *group, unsigned id);  // an entry added, by the
    void add_chassis(ParameterGroup *group, unsigned id);   // group's type: 6, 1, 2, 3
    void add_weapon(ParameterGroup *group, unsigned id);
    void add_ammunition(ParameterGroup *group, unsigned id);
    void list_entries_to_research();    // all of them again

    // Its production records by role, 0 to 15 (field_10)
    void forget_record(int id);         // a production record gone: the ones that name it
                                        // set to -1
    int record_for_role(int role, int update);  // the role's record, chosen again first
    int FUN_00575b40(int id);           // each chosen again: the record changed to the
    int FUN_00575ca0(int id);           // best the player has now, or added; its id
    int FUN_00575e10(int id);
    int FUN_00575f80(int id);
    int FUN_005760e0(int id);
    int FUN_005762b0(int id, int role); // roles 12 and 14
    int LS_00578170(int id);            // role 15
    int choose_record_of_kinds(int id, unsigned kinds);
    int choose_weapon_for_mask(unsigned mask, unsigned *worth, int chance, int wanted_targets);
    int choose_armed_record(int id, int role);
    void choose_all_records();          // record_for_role for each of its 16
    void item_researched(int item);     // a research item the player now has
    int accepts_alliance_with(int player);  // whether it takes the player's offer of an
                                        // alliance (FUN_00470000, SetAlly's)
    // The parts for a unit's slot (PartAi::improve_mounts), or -1
    void choose_parts_for_slot(CActive *unit, int slot, unsigned *first, unsigned *second,
                               int wanted_targets);
    int FUN_00577000(int role);         // whether the role's record's entry has its +0x94

    Player *player;                     // its player
    unsigned work_to_do;                // bit 0: field_10 chosen again at the next tick;
                                        // bit 1: list_entries_to_research's; both at first
    int record_by_role[16];             // its production records' ids by role, or -1
    WeaponResearchArray weapons_to_research;
    AmmunitionResearchArray ammunition_to_research;
    ChassisResearchArray chassis_to_research;
    EquipmentResearchArray equipment_to_research;
    MountResearchArray mounts_to_research;
    PlainResearchArray shields_to_research;
    PlainResearchArray buildings_to_research;
    unsigned research_allowed;          // bits: what research_the_best may research; all at first
};

// --- the computer player in a level ------------------------------------------

// The references an array holds given up, as MFC's DestructElements
template <class T>
__forceinline void give_up_elements(T **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->give_up();
}

// Position where its constructors are inline: cleared, or a copy
struct ClearedPosition {
    ClearedPosition() : x(0), y(0), z(0) {}
    ClearedPosition(const Position &other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
    }

    WORD x;
    WORD y;
    WORD z;
};

// A counted object held, as an array's element
struct HeldElement {
    HeldElement() : object(0) {}
    ~HeldElement()
    {
        if (object)
            object->give_up();
    }

    CountedObject *object;
};

// A held slot assigned another's object: read from the other slot twice, as
// an inline operator = of the holders has it
__forceinline void assign_held(CountedObject *&slot, CountedObject *const &other)
{
    CountedObject *old = slot;
    slot = other;
    if (slot)
        ++slot->references;
    release(old);
}

// A building ordered (PartAi::FUN_005855a0) or a thing asked for of one (PartAi::FUN_0057ae90),
// until it's done: who builds it, held, or 0; where; its kind and number,
// as Building's field_2ec
struct OrderedBuilding {
    OrderedBuilding() : builder(0) {}
    ~OrderedBuilding()
    {
        if (builder)
            builder->give_up();
    }
    __forceinline OrderedBuilding &operator=(const OrderedBuilding &other)
    {
        assign_held(builder, other.builder);
        tile.x = other.tile.x;
        tile.y = other.tile.y;
        tile.z = other.tile.z;
        building_number = other.building_number;
        return *this;
    }

    CountedObject *builder;
    ClearedPosition tile;               // x and y in tiles, and 0
    int building_number;
};

// A unit ordered of a building (PartAi::FUN_0057b690): the building and field_10 held
struct OrderedProduct {
    OrderedProduct() : maker(0), field_10(0) {}
    OrderedProduct(CountedObject *building) : maker(building), field_10(0)
    {
        if (maker)
            ++maker->references;
    }
    ~OrderedProduct()
    {
        if (field_10)
            field_10->give_up();
        if (maker)
            maker->give_up();
    }
    OrderedProduct *deleting_destructor(unsigned flags);  // the deleting destructor
    OrderedProduct &FUN_0058fff0(const OrderedProduct &other);  // operator =
    __forceinline OrderedProduct &operator=(const OrderedProduct &other)
    {
        assign_held(maker, other.maker);
        role = other.role;
        field_8 = other.field_8;
        field_c = other.field_c;
        assign_held(field_10, other.field_10);
        building_number = other.building_number;
        return *this;
    }

    CountedObject *maker;
    int role;                           // its role (ResearchAi's record_by_role)
    int field_8;                        // its production record's id
    int field_c;                        // 0
    CountedObject *field_10;            // 0 at first
    int building_number;
};

// What PartAi::want_building adds: something to build
struct BuildingPlan {
    BuildingPlan() : field_c(0) {}
    __forceinline BuildingPlan(const BuildingPlan &other)
        : field_0(other.field_0), building_kind(other.building_kind), building_number(other.building_number),
          field_c(other.field_c)
    {
        if (field_c)
            ++field_c->references;
        near_x = other.near_x;
        near_y = other.near_y;
        field_18 = other.field_18;
        field_1c = other.field_1c;
    }
    BuildingPlan *FUN_0057d380();       // the same, out of line
    ~BuildingPlan()
    {
        if (field_c)
            field_c->give_up();
    }
    BuildingPlan *deleting_destructor(unsigned flags);   // the deleting destructor
    BuildingPlan &FUN_0058fda0(const BuildingPlan &other);      // operator =
    __forceinline BuildingPlan &operator=(const BuildingPlan &other)
    {
        field_0 = other.field_0;
        building_kind = other.building_kind;
        building_number = other.building_number;
        assign_held(field_c, other.field_c);
        near_x = other.near_x;
        near_y = other.near_y;
        field_18 = other.field_18;
        field_1c = other.field_1c;
        return *this;
    }

    int field_0;
    int building_kind;
    int building_number;
    CountedObject *field_c;
    int near_x;
    int near_y;
    int field_18;
    int field_1c;
};

// A unit wanted (PartAi::FUN_00580070 adds one)
struct WantedUnit {
    int field_0;                        // -1, or 0x10 for role 6 (PartAi::plan_transporters)
    int role;                           // its role
};

struct ObjectPair {
    ObjectPair() : commanded(0), command(0) {}
    ~ObjectPair()
    {
        if (command)
            command->give_up();
        if (commanded)
            commanded->give_up();
    }
    __forceinline ObjectPair &operator=(const ObjectPair &other)
    {
        assign_held(commanded, other.commanded);
        assign_held(command, other.command);
        return *this;
    }
    void destruct();                    // the destructor, out of line
    ObjectPair *deleting_destructor(unsigned flags);     // the deleting destructor

    CountedObject *commanded;
    CountedObject *command;
};

// The arrays of those
class OrderedBuildingArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0058e2d0(Stream *stream);
    virtual int FUN_0058e470(Stream *stream);
    virtual OrderedBuildingArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderedBuildingArray *FUN_0058fbc0(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef OrderedBuilding Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class OrderedProductArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0058e530(Stream *stream);
    virtual int FUN_0058e780(Stream *stream);
    virtual OrderedProductArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    OrderedProductArray *FUN_0058fc50(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef OrderedProduct Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class BuildingPlanArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0058e880(Stream *stream);
    virtual int FUN_0058eaa0(Stream *stream);
    virtual BuildingPlanArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor, out of line
    BuildingPlanArray *FUN_0058fd10(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef BuildingPlan Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class WantedUnitArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0058ebd0(Stream *stream);
    virtual int FUN_0058eca0(Stream *stream);
    virtual WantedUnitArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor, out of line
    WantedUnitArray *FUN_0058fe10(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef WantedUnit Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class ObjectPairArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00438510(Stream *stream);
    virtual int FUN_00438710(Stream *stream);
    virtual ObjectPairArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor, out of line
    ObjectPairArray *FUN_0058fe50(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);       // MFC's SetSize
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef ObjectPair Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Two more of the arrays of counted references (src/array.h): vehicles, a
// part's +0x40 too, which PlayerPart::add_vehicle adds one to
class VehicleArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual VehicleArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor, out of line

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);         // ObjectArray's

    typedef CountedObject *Element;
    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The regions seen by a search (0x1c bytes; vtable 0x73ac10): MFC's CMap by
// the region's address, inline in is_region_reached_from_building. The only one is at 0x9d0950.
class RegionSet {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual RegionSet *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned field_4;               // the bucket's number
        Counted *field_8;               // the region
        int field_c;                    // 0
    };

    Entry **buckets;                    // the buckets, or 0
    unsigned bucket_count;              // how many: 17
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_entries;                  // how many a block has: 10

    static __forceinline unsigned hash(const Counted *key)
    {
        return (unsigned)(size_t)key >> 4;
    }

    __forceinline Entry *find(const Counted *key, unsigned &bucket)
    {
        bucket = hash(key) % bucket_count;
        if (!buckets)
            return 0;
        for (Entry *entry = buckets[bucket]; entry; entry = entry->next)
            if (entry->field_8 == key)
                return entry;
        return 0;
    }

    // MFC's Lookup
    __forceinline int lookup(const Counted *key)
    {
        unsigned bucket;
        return find(key, bucket) != 0;
    }

    // MFC's InitHashTable
    __forceinline void init_table(unsigned size)
    {
        buckets = (Entry **)allocate_cleared(size * sizeof(Entry *));
        memset(buckets, 0, size * sizeof(Entry *));
        bucket_count = size;
    }

    // MFC's NewAssoc
    __forceinline Entry *new_entry()
    {
        if (!free_entries) {
            // the entries start 8 bytes into a block
            Entry *entry = (Entry *)(add_pool_block(&blocks, block_entries, sizeof(Entry)) + 1);
            entry += block_entries - 1;
            for (int i = block_entries - 1; i >= 0; i--, entry--) {
                entry->next = free_entries;
                free_entries = entry;
            }
        }
        Entry *entry = free_entries;
        free_entries = entry->next;
        count++;
        entry->field_8 = 0;
        entry->field_c = 0;
        return entry;
    }

    // MFC's operator []
    __forceinline int &at(Counted *key)
    {
        unsigned bucket;
        Entry *entry = find(key, bucket);
        if (!entry) {
            if (!buckets)
                init_table(bucket_count);
            entry = new_entry();
            entry->field_4 = bucket;
            entry->field_8 = key;
            entry->next = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->field_c;
    }

    // MFC's RemoveAll, its elements' destructors empty
    __forceinline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
                    ;
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        remove_all();
        set_vftable(this, &ArrayRoot::vftable);
    }
};

// The tiles to try, round and round
struct TileQueue {
    __forceinline void clear()
    {
        write_at = 0;
        read_at = 0x800;
    }
    __forceinline void put(int tile)
    {
        int at = write_at;
        write_at = (write_at + 1) % 0x801;
        field_0[at] = tile;
    }
    __forceinline int take()
    {
        int at = read_at;
        read_at = (read_at + 1) % 0x801;
        return field_0[at];
    }

    int field_0[0x801];                 // x and y << 16
    int read_at;                        // the next to try
    int write_at;                       // where the next goes
};

// A bit a tile: put there already
struct Type_009d8988 {
    __forceinline int has(int tile) { return field_0[tile >> 5] & 1 << (tile & 31); }
    __forceinline void add(int tile) { field_0[tile >> 5] |= 1 << (tile & 31); }

    unsigned field_0[256 * 256 / 32];
};

extern "C" TileQueue g_tiles_to_search;
extern "C" Type_009d8988 g_tiles_searched;

// What a player's part in a level makes at +0x12c (0x2cc bytes;
// constructor PartAi::construct, given the part)
class PartAi : public CountedRoot {
public:
    virtual int FUN_0057a430(int unused);  // its tick

    static const Vftable vftable;

    // The slots before are the base's: its own functions in them
    int own_class_bits();
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    PartAi *own_deleting_destructor(unsigned flags);
    void destruct();                    // the destructor

    PartAi *construct(PlayerPart *part); // the constructor
    PartAi *FUN_00578b10();             // the same, for a stream to fill
    void FUN_00579c80(RunningScript *script);   // its script set, and told its part
    void FUN_00579ca0(Level *level);            // a level gone
    int is_idle();                      // whether the computer doesn't play it

    // Buildings
    Building *FUN_005784a0(int number);         // the one with the number
                                        // (Building's field_2ec), or 0
    int count_of_kind(unsigned kind);   // how many there are of the number's kind
    void FUN_005786b0();                // the tiles near some of them, into g_tiles_near_buildings
    const char *building_name(int kind); // the parameter entry's name of a building's kind,
                                        // for the player's race, or 0
    // A builder that's free (builders's first alone is tried), or 0; for
    // race 3, 1 if there's room to order the building, else 0
    CountedObject *find_free_builder(const PlacedObject *building);
    void FUN_0057adf0(CActive *unit, int x, int y, int entry, int number);         // the
                                        // unit told to build it (0x1c)
    void order_building(int x, int y, int entry, int number); // the same by a builder that's
                                        // free, or by 0x124 for race 3
    void FUN_0057ae90(int number, WORD x, WORD y);  // a building told 0xf9 for the point
    // The role's record ordered of a building free to make it; whether one was
    int FUN_0057b690(int unused, int building_number, int role);
    void defend(int attackers_too);     // its enemies found, and its units told of them
    // The place nearest a point that a function says is right for an
    // object, with a way there from a builder's if it's asked for: 0 without
    // one. First only from tiles that can be come to, then any
    int find_place(Building *object, int x, int y, int *out_x, int *out_y,
                   int (__stdcall *right)(Building *object, const int *x, const int *y),
                   int reached);
    int want_building(int kind, int number, int near_x, int near_y, int priority);  // a building to
                                        // be built, if the player may; whether it may
    BuildingPlan *add_plan(int priority);       // one added to building_plans: at the end for
                                        // 0, else after the first
    void mark_taken_tiles(int for_kind);  // the tiles the part's buildings and what's ordered
                                        // take marked (g_tiles_taken)
    void mark_building_tiles(Building *building, int x, int y, int kind);  // those one takes
    void look_for_enemies_near(Building *building);  // enemies near one of its buildings:
                                        // kept in enemies_near, and a tower meant to be built
    void FUN_0057c160();                // a tower meant to be built if there are few
    void FUN_0057fc50();                // its builders without a region counted out
    void plan_transporters();           // its transporters: wanted, and matched with the kind 0x10
    void plan_defences();               // the kinds 0xb to 0xe meant to be built as the enemy has
    void FUN_00586280();                // power for the buildings without: what makes it
    void FUN_00580b30();                // the kind 0x17 told to fire at its enemy's buildings
    void FUN_00580830();                // the same for the kind 0x17
    void find_middle(Position *point);          // its middle: a building, a builder, its
                                        // starting point or the level's middle, in tiles
    void give_waiting_commands();       // waiting_commands's commands given, and it emptied
    void FUN_005855a0(CountedObject *unit, WORD x, WORD y, int entry, int number);
    void FUN_005856a0(unsigned x, unsigned y);  // the building ordered at the point
                                        // taken off its orders
    void FUN_005857b0(unsigned x, unsigned y, Building *building);
    void FUN_00585110(Building *building);          // a building added
    void FUN_00585ab0(Building *building);          // and removed
    // The point's order given again by a chance of 13 in 17, else given up;
    // with a building, something asked for of it (0xf9); without, a building
    // to be built (0x1c, or 0x124 for race 3)
    void FUN_00585140(unsigned x, unsigned y, int layer, int direction, int entry,
                      CountedObject *building);
    void FUN_00586120(Building *carrier, Building *building);          // one of ordered_units's
                                        // added

    // Units
    void set_group_count(UnitListArray *groups, int count);  // how many groups there are
    void FUN_00580070();
    void plan_builders();               // builders wanted while there are few
    void FUN_00582160();
    void find_reachable_start(int *x, int *y);  // the tile nearest its starting point that can
                                        // be driven on
    int carry_out_plans();              // the first it can of what's to be built, or asked
                                        // for of a building, ordered; 0 if there was none
    void plan_income();                 // what brings money in, by its race: the buildings and
                                        // the units wanted, and those units sent to them
    void FUN_0057f040();                // its groups sent at the enemy: something of it chosen,
                                        // or out of a fight that goes on too far from home
    int LS_00580da0(MapObject *unit);           // whether a unit is by its starting point
    int send_hero_guards(int player);   // its units of role 15 sent for the player's hero, or
                                        // back home: 0 if there's none to fetch
    void want_hero_guards();            // four units of role 15 wanted
    void LS_00583d10();                 // its transporters shared out between the kind 0x10
    // A vehicle put into a group without one of the kind 0x20c00101
    int put_in_group_without_repairer(CActive *vehicle, UnitListArray *first, UnitListArray *second);
    void improve_mounts(Building *unit);        // its mounts' parts changed for better ones
    void choose_enemy();                // its enemy chosen again
    PlayerPart *enemy_part();           // its enemy's part in the level
    int FUN_005806b0();
    int FUN_00583aa0(UnitListArray *groups, int most);      // the last group of fewer units
                                        // that's not empty or is the only one, or -1
    void join_group(UnitList *group, CActive *vehicle, int index);
    void put_in_smaller_group(UnitListArray *first, UnitListArray *second, CActive *vehicle,
                              int most);
    int FUN_00583ca0(CActive *vehicle, UnitListArray *first, UnitListArray *second);
    int FUN_00583e10(CActive *vehicle, UnitListArray *first, UnitListArray *second);
                                        // into the first group without one of its kind
    int units_in_groups(UnitListArray *groups);  // how many units the groups have
    void FUN_00585be0(CountedObject *unit);     // taken out of vehicles_to_take_up
    void assign_made_unit(CActive *vehicle, CountedObject *maker);      // one added
    void FUN_00585ed0(CActive *vehicle); // and removed
    void set_features(int bits, int set);   // field_1c4's (AIEnableFeatures')
    void FUN_005881b0();                // its bit 0 cleared, and the others told by a text
    // The object put on the map at a point, for the AI's player; 0 if it
    // couldn't be (FUN_00588630 tries twice)
    int FUN_00583620(CountedObject *object, int layer, int x, int y, int *at_x, int *at_y);

    int FUN_00580320(int player);       // whether bit 31 of field_1c4 is clear

    OrderedBuildingArray ordered_buildings;  // the buildings ordered
    OrderedBuildingArray asked_buildings;  // what PartAi::FUN_0057ae90 asked for
    OrderedProductArray ordered_units;  // the units ordered
    PlayerPart *part;                   // its part (the constructor's argument)
    VehicleArray builders;              // its builders (find_free_builder)
    VehicleArray resource_vehicles;
    VehicleArray mine_layers;
    VehicleArray supply_vehicles;
    VehicleArray transporters;
    OrderArray enemies_near;
    VehicleArray repair_vehicles;
    VehicleArray vehicles_to_take_up;
    int field_e8;                       // for race 3, what's on order: 3 for a building with
                                        // +0x5c 0, 1 for others; find_free_builder keeps it under 7
    int chosen_enemy;                   // a player's number, ChooseEnemy's; -1 at first
    PositionArray assembly_points;      // SetPointToAssemble's points
    PositionArray points_to_guard;      // SetPointToGuard's
    PositionArray quarter_points;       // SetPointToQuarter's
    PositionArray points_to_avoid;      // SetPointToAvoid's
    int attack_group_units;             // 0 to 31: FUN_0058d2b0 sets it
    int air_attack_group_units;         // 0 to 31: FUN_0058d2e0 sets it
    int ship_attack_group_units;        // 0 to 31: FUN_0058d310 sets it
    UnitListArray attack_groups;        // FUN_0058d340 hands one to PartAi::set_group_count
    UnitListArray air_attack_groups;    // FUN_0058d3c0's
    UnitListArray ship_attack_groups;   // FUN_0058d380's
    UnitListArray defence_groups;       // FUN_0058d400 hands one to PartAi::set_group_count
    UnitListArray air_defence_groups;   // FUN_0058d480's
    UnitListArray ship_defence_groups;  // FUN_0058d440's
    unsigned features;                  // features: AIEnableFeatures sets and clears its bits
                                        // but 0, 2 and 3
    unsigned features_2;                // bit 31: Defeat clears it, and calls send_game_line
    unsigned ai_flags;                  // bits: 1, PartAi::FUN_0057a430's and PartAi::FUN_00580070's; 0 at first
    BuildingPlanArray building_plans;   // what to build
    WantedUnitArray wanted_units;       // the units wanted
    ObjectPairArray waiting_commands;
    CountedObjectArray buildings_to_attack;  // FUN_0058d8f0 empties it
    int plan_failures[33];              // 0 at first
    int build_interval;                 // FUN_0058dfc0 sets it, above 200 only
    Position attack_point;              // 0x8000 each at first
    BYTE unknown_2ae[2];
    NumberArray building_kinds_to_attack;  // FUN_0058d980 adds to it, FUN_0058dad0 empties it
    BYTE unknown_2c4[4];                // not set by the constructor
    RunningScript *ai_script;           // its script, running: SetAIScript sets it
};

extern "C" int g_next_building_direction;  // what the next building is turned by, 0 to 3
                                           // (can_building_stand_turned)
extern "C" int g_ai_natives_work;       // whether the AI's natives work
extern "C" const char g_ai_enable_features_name[];  // AIEnableFeatures
extern "C" const char DAT_007498c8[];   // the AI players' scripts' directory
extern "C" const char DAT_00745498[];   // the scripts' extension
extern "C" const char g_eliminated_message_key[];  // the key of the text Defeat shows the others

#endif
