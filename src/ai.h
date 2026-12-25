// The computer player. Every player has one, a person's too, whose units can be
// left to it in part (headquarters) and who gets some of its choices.
//
// ResearchAi (Player::get_research_ai) goes on through the whole game: which
// production records are the best for each role, and what to research next.
// PartAi (PlayerPart::get_ai) is there in each level the player has a part in: what
// it builds and orders, and what its units do. Their numbers (roles, features, kinds
// of building) are in src/aifeatures.h.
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
class WeaponResearchArrayBase { public: static const Vftable vftable; };
class AmmunitionResearchArrayBase { public: static const Vftable vftable; };
class ChassisResearchArrayBase { public: static const Vftable vftable; };
class EquipmentResearchArrayBase { public: static const Vftable vftable; };
class MountResearchArrayBase { public: static const Vftable vftable; };
class PlainResearchArrayInUse { public: static const Vftable vftable; };
class OrderedBuildingArrayInUse { public: static const Vftable vftable; };
class OrderedProductArrayInUse { public: static const Vftable vftable; };
class BuildingPlanArrayBase { public: static const Vftable vftable; };
class WantedUnitArrayBase { public: static const Vftable vftable; };
class ObjectPairArrayBase { public: static const Vftable vftable; };
class CountedObjectArrayBase { public: static const Vftable vftable; };

// What ResearchAi knows of the parameter entries it could research
// (ResearchAi::list_entries_to_research): each has its entry's id, the time and the
// cost of what's left to research for it (0 for none, 0x10000 or more for never), and
// some of the entry's values to choose by
struct WeaponResearch {
    // A new element's id is -1
    WeaponResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned fire_rate;                 // how many shots in 1000 ticks
    unsigned lasting_fire_rate;         // the same with the wait between them, or 0 if it
                                        // has to be brought ammunition
    unsigned burst_time;                // how long its ammunition lasts
    unsigned ammunition_kind;           // which AmmunitionResearch goes with it
    unsigned field_18;                  // WeaponValues::added_damage
    unsigned research_cost;             // the cost to research it
    unsigned mount_mask;                // the mounts it fits (masks_match)
    unsigned upper_mount_mask;          // what fits on it in turn (value 0x40)
};
struct AmmunitionResearch {
    AmmunitionResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned ammunition_kind;           // which weapons shoot it
    unsigned damage;
    unsigned field_10;                  // the entry's value 0x74, its distance
    unsigned research_cost;             // the cost to research it
};
struct ChassisResearch {
    ChassisResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned research_cost;             // the cost to research it
    unsigned chassis_kinds;             // bits by its kind (ResearchAi::add_chassis)
    int weapon_mounts;                  // how many of the two masks there are
    unsigned first_mount_mask;          // what fits its mounts: compared with
    unsigned second_mount_mask;         // WeaponResearch's mount_mask
    unsigned hit_points;
    unsigned armour;                    // its armour (value 0x40)
};
struct EquipmentResearch {
    EquipmentResearch() : entry_id(0xffffffff) {}

    unsigned entry_id;                  // the entry's id
    unsigned research_time;             // the time to research it
    unsigned research_cost;             // the cost to research it
    unsigned equipment_kind;            // 0 or 1 by its class, or the bits of what it does
                                        // (ResearchAi::add_equipment)
    unsigned mount_mask;                // the mounts it fits
    unsigned upper_mount_mask;          // what fits on it in turn (value 0x40)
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
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual WeaponResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef WeaponResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Of the ammunition
class AmmunitionResearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual AmmunitionResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef AmmunitionResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Of the chassis
class ChassisResearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual ChassisResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef ChassisResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Of the equipment but the mounts (ResearchAi::add_equipment)
class EquipmentResearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual EquipmentResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef EquipmentResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// And of the mounts
class MountResearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual MountResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef EquipmentResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Of the shields and the buildings
class PlainResearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual PlainResearchArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef PlainResearch Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A player's choices for the whole game: which production record is the best for
// each role, and what to research (0xe0 bytes, counted)
class ResearchAi : public CountedRoot {
public:
    virtual int tick(int unused);          // its tick: what work_to_do says

    static const Vftable vftable;

    // Its own functions in the base's slots
    int own_class_bits();
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    ResearchAi *own_deleting_destructor(unsigned flags);

    ResearchAi *construct(Player *player);                  // the constructor
    ResearchAi *construct_to_read();    // the same, for a stream to fill

    // What to research
    // The best damage of the ammunition of that kind it can research, in id's group
    unsigned best_ammunition_damage(unsigned ammunition_kind, unsigned id);
    int choose_weapon_to_research();    // which of weapons_to_research's, by its worth, or -1
    int choose_ammunition_to_research();  // which of ammunition_to_research's, or -1
    int quickest_weapon_for_mask(unsigned mask);  // the quickest to research that fits, or -1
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

    // Its production records by role (AiRole)
    void forget_record(int id);         // a production record gone: the ones that name it
                                        // set to -1
    int record_for_role(int role, int update);  // the role's record, chosen again first
    // Each of these: the best record the player can make now for its role, put in
    // place of the one with the id, or added; gives its id
    int choose_builder_record(int id);  // ROLE_BUILDER
    int choose_harvester_record(int id);  // ROLE_HARVESTER
    int choose_minelayer_record(int id);  // ROLE_MINE_LAYER
    int choose_supply_vehicle_record(int id);  // ROLE_SUPPLY_VEHICLE
    int choose_carrier_record(int id);  // ROLE_CARRIER
    int choose_repairer_record(int id, int role); // ROLE_REPAIRER, ROLE_CAPTURER
    int choose_transporter_record(int id);  // ROLE_TRANSPORTER
    int choose_record_of_kinds(int id, unsigned kinds);
    int choose_weapon_for_mask(unsigned mask, unsigned *worth, int chance, int wanted_targets);
    int choose_armed_record(int id, int role);
    void choose_all_records();          // record_for_role for each of its 16
    void item_researched(int item);     // a research item the player now has
    int accepts_alliance_with(int player);  // whether it takes the player's offer of an
                                        // alliance (offer_alliance, SetAlly's)
    // The parts for a unit's slot (PartAi::improve_mounts), or -1
    void choose_parts_for_slot(CActive *unit, int slot, unsigned *first, unsigned *second,
                               int wanted_targets);
    int role_record_flies(int role);    // whether the role's record makes a flier

    Player *player;                     // its player
    unsigned work_to_do;                // for the next tick, both set at first: bit 0, the
                                        // records chosen again; bit 1, the entries listed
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

// A building ordered (PartAi::add_building_order) or a thing asked for of one
// (PartAi::order_building_part), until it's done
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

    CountedObject *builder;             // who builds it, held, or 0
    ClearedPosition tile;               // where: x and y in tiles, and 0
    int building_number;                // its Building::ai_number to be
};

// A unit ordered of a building (PartAi::order_unit), until it's made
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
    OrderedProduct *deleting_destructor(unsigned flags);
    OrderedProduct &assign_called(const OrderedProduct &other);  // operator =
    __forceinline OrderedProduct &operator=(const OrderedProduct &other)
    {
        assign_held(maker, other.maker);
        role = other.role;
        record_id = other.record_id;
        field_c = other.field_c;
        assign_held(field_10, other.field_10);
        building_number = other.building_number;
        return *this;
    }

    CountedObject *maker;               // the building, held
    int role;                           // AiRole
    int record_id;                      // its production record's id
    int field_c;                        // not known: always 0
    CountedObject *field_10;            // not known: nothing sets it. Held
    int building_number;                // WantedUnit's
};

// Something to build, when it can be (PartAi::want_building, carry_out_plans)
struct BuildingPlan {
    BuildingPlan() : field_c(0) {}
    __forceinline BuildingPlan(const BuildingPlan &other)
        : plan_kind(other.plan_kind), building_kind(other.building_kind),
          building_number(other.building_number), field_c(other.field_c)
    {
        if (field_c)
            ++field_c->references;
        near_x = other.near_x;
        near_y = other.near_y;
        wanted_parts = other.wanted_parts;
        field_1c = other.field_1c;
    }
    BuildingPlan *construct();          // the same, out of line
    ~BuildingPlan()
    {
        if (field_c)
            field_c->give_up();
    }
    BuildingPlan *deleting_destructor(unsigned flags);
    BuildingPlan &assign_called(const BuildingPlan &other);     // operator =
    __forceinline BuildingPlan &operator=(const BuildingPlan &other)
    {
        plan_kind = other.plan_kind;
        building_kind = other.building_kind;
        building_number = other.building_number;
        assign_held(field_c, other.field_c);
        near_x = other.near_x;
        near_y = other.near_y;
        wanted_parts = other.wanted_parts;
        field_1c = other.field_1c;
        return *this;
    }

    int plan_kind;
    int building_kind;
    int building_number;
    CountedObject *field_c;
    int near_x;
    int near_y;
    int wanted_parts;
    int field_1c;
};

// A unit wanted, not ordered yet
struct WantedUnit {
    int building_number;                // the AiBuilding it's for, or -1
    int role;                           // AiRole
};

// A command to be given at the next tick, and whom to (PartAi::waiting_commands)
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
    void destruct();
    ObjectPair *deleting_destructor(unsigned flags);

    CountedObject *commanded;           // both held
    CountedObject *command;
};

// The arrays of those
class OrderedBuildingArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual OrderedBuildingArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    OrderedBuildingArray *base_deleting_destructor(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef OrderedBuilding Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class OrderedProductArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual OrderedProductArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    OrderedProductArray *base_deleting_destructor(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef OrderedProduct Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class BuildingPlanArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual BuildingPlanArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    void destruct();
    BuildingPlanArray *base_deleting_destructor(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef BuildingPlan Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class WantedUnitArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual WantedUnitArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    void destruct();
    WantedUnitArray *base_deleting_destructor(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef WantedUnit Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class ObjectPairArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual ObjectPairArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    void destruct();
    ObjectPairArray *base_deleting_destructor(unsigned flags);  // the template's deleting destructor

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);
    __forceinline void resize(int size)
    {
        set_size(size, -1, 1);
    }

    typedef ObjectPair Element;
    Element *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An array of vehicles, held: a part's own is one too (PlayerPart::add_vehicle)
class VehicleArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual VehicleArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    void destruct();

    __forceinline void construct()
    {
        construct_array(this);
    }

    void set_size(int size, int grow, int release);         // ObjectArray's

    typedef CountedObject *Element;
    CountedObject **elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The regions a search has seen, by their address, in the shape of MFC's CMap. The
// only one is g_searched_regions
class RegionSet {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual RegionSet *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket_number;         // the bucket's number
        Counted *region;                // the region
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
            if (entry->region == key)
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
        entry->region = 0;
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
            entry->bucket_number = bucket;
            entry->region = key;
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
        tiles[at] = tile;
    }
    __forceinline int take()
    {
        int at = read_at;
        read_at = (read_at + 1) % 0x801;
        return tiles[at];
    }

    int tiles[0x801];                   // x and y << 16
    int read_at;                        // the next to try
    int write_at;                       // where the next goes
};

// A bit a tile: put there already
struct TileBits {
    __forceinline int has(int tile) { return words[tile >> 5] & 1 << (tile & 31); }
    __forceinline void add(int tile) { words[tile >> 5] |= 1 << (tile & 31); }

    unsigned words[256 * 256 / 32];
};

extern "C" TileQueue g_tiles_to_search;
extern "C" TileBits g_tiles_searched;

// What the computer builds, orders and does with its units in one level, for a
// player's part there (0x2cc bytes)
class PartAi : public CountedRoot {
public:
    virtual int tick(int unused);          // its tick

    static const Vftable vftable;

    // Its own functions in the base's slots
    int own_class_bits();
    int own_read(Stream *stream);
    int own_write(Stream *stream);
    PartAi *own_deleting_destructor(unsigned flags);
    void destruct();

    PartAi *construct(PlayerPart *part); // the constructor
    PartAi *construct_to_read();        // the same, for a stream to fill
    void set_script(RunningScript *script);     // its script set, and told its part
    void forget_level(Level *level);            // a level gone
    int is_idle();                      // whether the computer doesn't play it

    // Buildings
    Building *building_by_number(int number);   // the one with the ai_number, or 0
    int count_of_kind(unsigned kind);   // how many there are of the number's kind
    void mark_tiles_near_buildings();   // the tiles near some of them, into g_tiles_near_buildings
    const char *building_name(int kind); // the parameter entry's name of a building's kind,
                                        // for the player's race, or 0
    // A builder that's free (only the first of its builders is tried), or 0; for the LC,
    // which has none, 1 if there's room to order the building, else 0
    CountedObject *find_free_builder(const PlacedObject *building);
    void send_builder(CActive *unit, int x, int y, int entry, int number);         // the
                                        // unit told to build it
    void order_building(int x, int y, int entry, int number); // the same by a builder that's
                                        // free, or from orbit for the LC
    void order_building_part(int number, WORD x, WORD y);  // a building told to
                                        // make a building of its own for the point
    // The role's record ordered of a building free to make it; whether one was
    int order_unit(int unused, int building_number, int role);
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
    void plan_towers();                 // a tower meant to be built if there are few
    void plan_construction_vehicles();  // its builders without a region counted out
    void plan_supply();                 // supply centres and vehicles, by its units
    void plan_factories();              // bases and factories, as many as its enemy has
    void plan_power();                  // power for the buildings without: what makes it
    void fire_superweapons();           // its superweapons told to fire at its enemy's
                                        // buildings
    void plan_superweapon();            // and more of them meant to be built
    void find_middle(Position *point);          // its middle: a building, a builder, its
                                        // starting point or the level's middle, in tiles
    void give_waiting_commands();       // waiting_commands's commands given, and it emptied
    void add_building_order(CountedObject *unit, WORD x, WORD y, int entry, int number);
    void remove_building_order(unsigned x, unsigned y);  // the building ordered at the point
                                        // taken off its orders
    void building_added_at(unsigned x, unsigned y, Building *building);
    void building_added(Building *building);        // a building added
    void building_removed(Building *building);      // and removed
    // An order for the point that couldn't be carried out: given again by a chance of
    // 13 in 17, else given up. With a building, something asked for of it; without, a
    // building to be built
    void order_failed(unsigned x, unsigned y, int layer, int direction, int entry,
                      CountedObject *building);
    void building_part_added(Building *carrier, Building *building);   // a building of its that
                                        // carries others has one more

    // Units
    void set_group_count(UnitListArray *groups, int count);  // how many groups there are
    void plan_mine_layers();
    void plan_repairers();              // what repairs, wanted while there are few
    void tick_computer_player();
    void find_reachable_start(int *x, int *y);  // the tile nearest its starting point that can
                                        // be driven on
    int carry_out_plans();              // the first it can of what's to be built, or asked
                                        // for of a building, ordered; 0 if there was none
    void plan_income();                 // what brings money in, by its race: the buildings and
                                        // the units wanted, and those units sent to them
    void send_attack();                 // its groups sent at the enemy: something of it chosen,
                                        // or out of a fight that goes on too far from home
    int is_at_starting_point(MapObject *unit);  // whether a unit is by its starting point
    int send_transporters_for_heroes(int player);  // its transporters sent for the player's hero, or
                                        // back home: 0 if there's none to fetch
    void want_transporters();           // four transporters wanted
    void share_out_supply_vehicles();   // its supply vehicles shared out among its centres
    // A vehicle put into a group that has none that repairs
    int put_in_group_without_repairer(CActive *vehicle, UnitListArray *first,
                                      UnitListArray *second);
    void improve_mounts(Building *unit);        // its mounts' parts changed for better ones
    void choose_enemy();                // its enemy chosen again
    PlayerPart *enemy_part();           // its enemy's part in the level
    int wanted_research_centres();
    int group_with_room(UnitListArray *groups, int most);   // the last group of fewer units
                                        // that's not empty or is the only one, or -1
    void join_group(UnitList *group, CActive *vehicle, int index);
    void put_in_smaller_group(UnitListArray *first, UnitListArray *second, CActive *vehicle,
                              int most);
    int add_hiding_vehicle_to_group(CActive *vehicle, UnitListArray *first, UnitListArray *second);
    int add_radar_or_jammer_to_group(CActive *vehicle, UnitListArray *first, UnitListArray *second);
                                        // into the first group without one of its kind
    int units_in_groups(UnitListArray *groups);  // how many units the groups have
    void forget_vehicle_to_take_up(CountedObject *unit);  // taken out of vehicles_to_take_up
    void assign_made_unit(CActive *vehicle, CountedObject *maker);      // one added
    void vehicle_removed(CActive *vehicle); // and removed
    void set_features(int bits, int set);   // AIEnableFeatures'
    void be_eliminated();               // it plays no more, and the others are told by a text
    // The object put on the map at a point, for the AI's player; 0 if it
    // couldn't be
    int put_on_map_near(CountedObject *object, int layer, int x, int y, int *at_x, int *at_y);

    int accepts_alliance(int player);   // whether it takes an offer of an alliance

    OrderedBuildingArray ordered_buildings;  // the buildings ordered
    OrderedBuildingArray asked_buildings;  // and those asked for of a building
    OrderedProductArray ordered_units;  // the units ordered
    PlayerPart *part;                   // its part
    // Its units by what they're for, but those in the groups
    VehicleArray builders;
    VehicleArray resource_vehicles;
    VehicleArray mine_layers;
    VehicleArray supply_vehicles;
    VehicleArray transporters;
    OrderArray enemies_near;
    VehicleArray repair_vehicles;
    VehicleArray vehicles_to_take_up;
    int orbital_orders_load;            // for the LC, how much it has on order: 3 for a
                                        // building, 1 for one of a single tile or one asked
                                        // for of a building; no more is ordered from 7 on
    int chosen_enemy;                   // a player's number, ChooseEnemy's; -1 at first
    PositionArray assembly_points;      // SetPointToAssemble's points
    PositionArray points_to_guard;      // SetPointToGuard's
    PositionArray quarter_points;       // SetPointToQuarter's
    PositionArray points_to_avoid;      // SetPointToAvoid's
    int attack_group_units;             // how many units a group is to have, 0 to 31
    int air_attack_group_units;
    int ship_attack_group_units;
    UnitListArray attack_groups;        // its armed units, in groups: those that go to the
    UnitListArray air_attack_groups;    // enemy,
    UnitListArray ship_attack_groups;
    UnitListArray defence_groups;       // and those that stay
    UnitListArray air_defence_groups;
    UnitListArray ship_defence_groups;
    unsigned features;                  // AiFeature: what it does
    unsigned features_2;                // AiFeature2, and bit 31, which Defeat clears
    unsigned ai_flags;                  // AiFlags: how far it has come
    BuildingPlanArray building_plans;   // what to build
    WantedUnitArray wanted_units;       // the units wanted
    ObjectPairArray waiting_commands;
    CountedObjectArray buildings_to_attack;  // by the scripts: these first
    int plans_to_skip[33];              // by AiBuilding: once there's been no place for one,
                                        // how many more of them aren't looked at
    int attack_interval;                // the ticks between its attacks, above 200
    Position attack_point;              // where they go to; 0x8000 each at first
    BYTE unknown_2ae[2];
    NumberArray building_kinds_to_attack;  // by the scripts
    BYTE unknown_2c4[4];                // not set by the constructor
    RunningScript *ai_script;           // its script, running
};

extern "C" int g_next_building_direction;  // what the next building is turned by, 0 to 3
                                           // (can_building_stand_turned)
extern "C" int g_ai_natives_work;       // whether the AI's natives work
extern "C" const char g_ai_enable_features_name[];  // AIEnableFeatures
extern "C" const char g_ai_scripts_directory[];  // the AI players' scripts' directory
extern "C" const char g_eco_ending[];   // the scripts' extension
extern "C" const char g_eliminated_message_key[];  // the key of the text Defeat shows the others

#endif
