// A player's research and production: which research items it has and the records of
// what it can produce (PlayerResearch, Player::get_research), and the items it has
// queued to be researched (ResearchQueue, Player::research_queue).
#ifndef E2150_RESEARCH_H
#define E2150_RESEARCH_H

#include "array.h"
#include "collection.h"
#include "production.h"
#include "setsize.h"

class Player;

// A production record as an array's element
static inline void construct_elements(ProductionRecord *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static inline void destruct_elements(ProductionRecord *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// An array of words kept sorted (0x18 bytes; constructor SortedNumberArray::construct_ascending, which
// sets the order to is_less's): NumberArray's slots and fields, and
// the order its binary searches use
class SortedNumberArray : public NumberArray {
public:
    // True while element < value; __stdcall, as its callers don't pop
    // the arguments (is_less, the items', ends ret 8)
    int (__stdcall *is_before)(const int *element, int value);

    static const Vftable vftable;

    // The constructor, given its order; and with is_less's (SortedNumberArray::construct_ascending)
    SortedNumberArray *construct(int (__stdcall *order)(const int *element, int value));
    SortedNumberArray *construct_ascending();
    void destruct();
    int insert_called(int value);       // the value added in its place: its index
    int index_of_called(int value);     // index_of, out of line

    // The first element not less than the value: its index, inline
    __forceinline int place_of(int value)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (is_before(&elements[middle], value))
                low = middle + 1;
            else
                high = middle;
        }
        return low;
    }

    // A value added in its place, inline: MFC's InsertAt with a count of one
    __forceinline void insert(int value)
    {
        int index = place_of(value);
        int count = 1;
        if (index >= this->count)
            set_size_called(index + count, -1, 1);
        else {
            int old = this->count;
            set_size_called(old + count, -1, 1);
            move_bytes(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
            memset(&elements[index], 0, count * sizeof *elements);
        }
        for (; count; count--)
            elements[index++] = value;
    }

    // insert, where the game has SetSize inline for one added at the end:
    // its index
    __forceinline int insert_grown(int value)
    {
        int index = place_of(value);
        int count = 1;
        if (index >= this->count)
            set_size(index + count);
        else {
            int old = this->count;
            set_size_called(old + count, -1, 1);
            move_bytes(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
            memset(&elements[index], 0, count * sizeof *elements);
        }
        int at = index;
        for (; count; count--)
            elements[at++] = value;
        return index;
    }

    // MFC's Copy, inline
    __forceinline void copy(const SortedNumberArray &from)
    {
        set_size_called(from.count, -1, 1);
        copy_elements(elements, from.elements, from.count);
    }
    static __forceinline void copy_elements(int *to, const int *from, int count)
    {
        for (; count; count--)
            *to++ = *from++;
    }

    // Every element out, inline: a RemoveAt of them all, which gives
    // nothing back
    __forceinline void empty()
    {
        if (count > 0) {
            int count = this->count;
            for (; count--;)
                ;
            this->count = 0;
        }
    }

    // The value's index, or -1: a binary search (inline in Player::research_item and
    // PlayerResearch::has_needed_items)
    __forceinline int index_of(int value)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (is_before(&elements[middle], value))
                low = middle + 1;
            else
                high = middle;
        }
        if (low >= count || is_before(&value, elements[low]))
            return -1;
        return low;
    }
};

// Whether two masks of what fits go together: the same bit 0, and another
// bit in common
extern "C" int __stdcall masks_match(unsigned mask, unsigned other);

// The entry of the id's group that one of the sorted arrays has, or -1: an
// entry's id orders by its group (its high word), and a player has at most
// one entry of each. The array's order isn't called.
__forceinline int find_in_group(const SortedNumberArray &array, int id)
{
    int low = 0, high = array.count;
    int group = id & 0xffff0000;
    while (low < high) {
        int middle = (low + high) / 2;
        if (array.elements[middle] < group)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= array.count || (unsigned)group < (array.elements[low] & 0xffff0000))
        return -1;
    return low;
}

// The records' array once it's being given back: only its vtable, which the
// destructors store
class ProductionRecordArrayBase {
public:
    static const Vftable vftable;
};

// The records (the shape of MFC's CArray)
class __declspec(novtable) ProductionRecordArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual ProductionRecordArray *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    typedef ProductionRecord Element;

    void set_size(int size, int grow, int release);
    void destruct_called();

    // A record's index by its id, or -1
    __forceinline int index_of(int id)
    {
        for (int i = 0; i < count; i++)
            if (elements[i].record_id == id)
                return i;
        return -1;
    }
    // The record by its id, or 0
    __forceinline ProductionRecord *find(int id)
    {
        int i = index_of(id);
        if (i != -1)
            return &elements[i];
        return 0;
    }
    // MFC's Add and RemoveAt with a count of one, inline
    __forceinline void add(const ProductionRecord &record)
    {
        int n = count;
        set_size(n + 1, -1, 1);
        elements[n] = record;
    }
    __forceinline void add_called(const ProductionRecord &record)  // operator= called
    {
        int n = count;
        set_size(n + 1, -1, 1);
        elements[n].assign_called(&record);
    }
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        destruct_elements(&elements[index], 1);
        if (move)
            memcpy((void *)&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    // MFC's InsertAt, inline
    __forceinline void insert_at(int index, const ProductionRecord &record)
    {
        int count = 1;
        make_room(index, count);
        for (; count; count--)
            elements[index++] = record;
    }
    __forceinline void insert_at_grown(int index, const ProductionRecord &record)
    {
        int count = 1;                  // the same, SetSize inline at the end
        if (index >= this->count)
            array_set_size(this, index + count, -1, 1);
        else
            make_room(index, count);
        for (; count; count--)
            elements[index++] = record;
    }
    __forceinline void insert_at_called(int index, const ProductionRecord &record)
    {
        int count = 1;                  // the same, operator= called
        make_room(index, count);
        for (; count; count--)
            elements[index++].assign_called(&record);
    }
    __forceinline void make_room(int index, int count)
    {
        if (index >= this->count)
            set_size(index + count, -1, 1);
        else {
            int old = this->count;
            set_size(old + count, -1, 1);
            destruct_elements(&elements[old], count);
            move_bytes((void *)&elements[index + count], &elements[index],
                       (old - index) * sizeof *elements);
            construct_elements(&elements[index], count);
        }
    }
    // Every record given back, and the elements
    __forceinline void remove_all()
    {
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    }
    // The constructor and the destructor, inline
    __forceinline void construct()
    {
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        set_vftable(this, &vftable);
    }
    __forceinline void destruct();

    ProductionRecord *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A player's research and production, for the whole game (0x2b0 bytes)
class PlayerResearch {
public:
    virtual unsigned class_bits();
    virtual int own_read(Stream *stream);
    virtual int own_write(Stream *stream);
    virtual PlayerResearch *deleting_destructor(unsigned flags);

    PlayerResearch *construct();
    void destruct();
    void begin_level(int level);        // the level's buildings begun: building_entries's, none
                                        // held back
    void end_level(int level);          // the level's emptied, or every level's (-1)
    void FUN_00479fc0();                // does nothing
    void finish_item(int item);         // the item into researched_items, what it needed for
    void open_group_entries(int item);  // and what it makes possible
    // An entry into one of the best_entries: the first of its group is
    // added, a later one takes the place of the one before it
    static void __stdcall replace_by_next_level(SortedNumberArray *array, unsigned id);
    // What a record's weapons are good for, -1 for nothing: the harm they do, how far
    // they shoot, whether they can hit what flies, and the ammunition they hold; and
    // the mines it carries
    void get_record_weapon_values(const ProductionRecord *record, int *hits, int *distance, int *flying,
                                  int *ammunition, int *mines);
    // A record as a player can make it, with its own entries of the same
    // groups: 0 if it lacks one
    static int __stdcall improve_record(PlayerResearch *player, const ProductionRecord *from,
                                        ProductionRecord *to);
    static void __stdcall make_design_name(VehicleDesign *design);  // its name, from its entries
    static void __stdcall add_up_costs(ProductionRecord *record);   // its cost and build_ticks
    static unsigned __stdcall list_flags_of_record(const ProductionRecord *record);  // its
                                        // kind_flags
    // The player's best entry of the id's group, or -1: of the ammunition, the shields,
    // the weapons and equipment, and what units are built on
    int best_entry_of_group(int id);
    int best_shield(int id);
    int best_part(int id);
    int best_chassis(int id);
    int add_record(ProductionRecord *record);    // a record there's none like added: its id
    ProductionRecord *record_like(const ProductionRecord *record);   // the one like it, or 0
    ProductionRecord *record_like_design(const VehicleDesign *design);  // the one like a design
    // A record by its id, or 0: in the first list, the second, the third,
    // and in any of them
    ProductionRecord *find_armed_record(int id);
    ProductionRecord *find_unarmed_record(int id);
    ProductionRecord *find_ship_record(int id);
    ProductionRecord *record_by_id(int id);
    // The equipment the player has that fits a place, by its mask
    void list_fitting_equipment(unsigned fits, NumberArray *out);
    unsigned best_shield_for(int id);   // the shield a unit's entry can have, or -1
    int has_needed_items(int item);     // whether it has every item the item needs
    void research_item(int item);       // the item researched: into researched_items
    void start_research(Player *player, int race);          // its player set
    // The records changed for a new entry of a group: 1 what they make,
    // 7 their shields, else what's in their places
    void bring_designs_up_to_level(ProductionRecordArray *records, unsigned id, int kind);
    void take_over_research(Player *other);     // the other player's too
    // The four by what a unit has: a shield's and ammunition's by its own
    // and its weapon's values, a part's, a kind's
    __forceinline int better_shield(DWORD *values) { return best_shield(values[0x64 / 4]); }
    __forceinline int better_ammunition(DWORD *values) { return best_entry_of_group(values[0x64 / 4]); }
    __forceinline int better_part(unsigned id) { return best_part(id); }
    __forceinline int better_kind(unsigned id) { return best_chassis(id); }
    int add_or_find_record(ProductionRecord *record);  // a production record added: its id, or
                                        // the id of the one like it there is
    int change_record(ProductionRecord *record);  // one changed
    void remove_record(int id);         // one gone: moved to records[3]
    void move_record(int id, int other);    // one moved to the other's place
    void enable_building(int level, const char *name, int enabled);
    void enable_research(const char *name, int enabled);

    static const Vftable vftable;

    Player *player;                     // its player, held by none
    int race;                           // its player's race: finish_item and open_group_entries take
                                        // the items and groups of it, or of none
    // Research items, by their index (g_parameters's)
    SortedNumberArray researched_items;  // those it has
    SortedNumberArray open_items;       // those it could research now
    SortedNumberArray held_back_open_items;  // and could but for a script's EnableResearch
    SortedNumberArray held_back_items;  // all that one holds back
    // Buildings, by their entry's id
    SortedNumberArray building_entries;  // those it can build by its research
    int level_begun[4];                 // for each level: whether the player is in it,
    SortedNumberArray buildings_by_level[4];  // and what it can build there
    SortedNumberArray held_back_buildings_by_level[4];
    SortedNumberArray disabled_buildings_by_level[4];
    // The best entry it has of each group, by what the group is for (BestEntries,
    // src/researchlists.h)
    SortedNumberArray best_entries[7];
    int next_record_id;
    // The production records (RecordLists, src/researchlists.h): those armed, the others,
    // ships', and those that are gone
    ProductionRecordArray records[4];
};

class Stream;

// An entry of a player's research queue (0x2c bytes)
struct ResearchQueueEntry {
    int item_index;                     // the research item, by its index
    BYTE queue_state;                   // ResearchQueueState (src/researchlists.h)
    BYTE unknown_05[3];
    int paid;                           // what's been paid for it
    int paid_by_part[4];                // and by each of the player's parts, which gets it
                                        // back if it's taken out
    int cost;
    int time_left;                      // its time at the rate of the player's laboratories,
                                        // and scaled as that changes
    int whole_time;                     // the same from its beginning
    int queue_number;                   // its number in the queue from 1, or -1 if held

    ResearchQueueEntry()
    {
        item_index = -1;
        queue_state = 0;
        paid = 0;
        for (int i = 0; i < 4; i++)
            paid_by_part[i] = 0;
        cost = 0;
        time_left = 0;
        whole_time = 0;
        queue_number = -1;
    }
    ResearchQueueEntry *construct();    // the constructor, out of line: every field
};

// A player's research queue (the shape of MFC's CArray). Player's functions in
// src/research.cpp add an item with the ones it needs, and take one out
class ResearchQueue {
public:
    typedef ResearchQueueEntry Element;

    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ResearchQueue *deleting_destructor(unsigned flags);

    static const Vftable vftable;

    void destruct();
    void set_size(int size, int grow, int release);
    // MFC's Add, inline
    __forceinline void add(const ResearchQueueEntry &entry)
    {
        int n = count;
        set_size(n + 1, -1, 1);
        elements[n] = entry;
    }
    // MFC's Copy, inline
    __forceinline void copy(const ResearchQueue *other)
    {
        set_size(other->count, -1, 1);
        ResearchQueueEntry *to = elements;
        const ResearchQueueEntry *from = other->elements;
        for (int n = other->count; n; n--)
            *to++ = *from++;
    }
    // The same with its SetSize inline too, as LabPage::list_items has it
    __forceinline void copy_inline(const ResearchQueue *other)
    {
        array_set_size(this, other->count);
        ResearchQueueEntry *to = elements;
        const ResearchQueueEntry *from = other->elements;
        for (int n = other->count; n; n--)
            *to++ = *from++;
    }
    // MFC's RemoveAt with a count of one, inline; its DestructElements
    // loop does nothing for these elements, but VC6 still takes the
    // element's address before the copy, as the original does
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        ResearchQueueEntry *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count -= 1;
    }

    ResearchQueueEntry *elements;
    int count;
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The races' production records by race, from 1: 1 to 3 are g_race_production_records's
// (src/profiles.cpp). At 0 is another array, the videos seen (g_film_names)
extern "C" ProductionRecordArray g_kept_records[4];

// Whether two records are of the same groups, with the same shield, id and
// name; whether one of g_kept_records's is like the record; and whether an
// entry's id is in the record, by the group type: its own entry, one in a
// place, or its shield's
extern "C" int __stdcall are_records_alike(const ProductionRecord *a, const ProductionRecord *b);
extern "C" int __stdcall is_record_kept(int index, const ProductionRecord *record);
extern "C" int __stdcall record_uses_entry(int id, int type, const ProductionRecord *record);

#endif
