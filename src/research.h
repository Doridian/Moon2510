// A player's research and production (PlayerResearch, the player's +0x54):
// which research items it has, and the records of what it can produce.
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

// An array of words kept sorted (0x18 bytes; constructor 0x4381b0, which
// sets the order to 0x4389c0's): NumberArray's slots and fields, and
// the order its binary searches use (0x529640's, 0x529b80's)
class SortedNumberArray : public NumberArray {
public:
    // True while element < value; __stdcall, as its callers don't pop
    // the arguments (0x4389c0, the items', ends ret 8)
    int (__stdcall *field_14)(const int *element, int value);

    static const Vftable vftable;

    // The constructor, given its order; and with 0x4389c0's (0x4381b0)
    SortedNumberArray *construct(int (__stdcall *order)(const int *element, int value));
    SortedNumberArray *FUN_004381b0();
    void destruct();                    // the destructor
    int FUN_0052e030(int value);        // the value added in its place: its index
    int FUN_0052e210(int value);        // index_of, out of line

    // The first element not less than the value: its index, inline
    __forceinline int place_of(int value)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&elements[middle], value))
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
            FUN_006c5cd0(index + count, -1, 1);
        else {
            int old = this->count;
            FUN_006c5cd0(old + count, -1, 1);
            FUN_0071eb10(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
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
            FUN_006c5cd0(old + count, -1, 1);
            FUN_0071eb10(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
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
        FUN_006c5cd0(from.count, -1, 1);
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

    // The value's index, or -1: a binary search (inline in 0x46e880 and
    // 0x52df60)
    __forceinline int index_of(int value)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&elements[middle], value))
                low = middle + 1;
            else
                high = middle;
        }
        if (low >= count || field_14(&value, elements[low]))
            return -1;
        return low;
    }
};

// Whether two masks of what fits go together: the same bit 0, and another
// bit in common
extern "C" int __stdcall masks_match(unsigned a, unsigned b);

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
class Class_00735120 {
public:
    static const Vftable vftable;
};

// The records (the shape of MFC's CArray, vtable 0x735110)
class __declspec(novtable) ProductionRecordArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00527d10(Stream *stream);           // read from a stream
    virtual int FUN_00527e90(Stream *stream);           // written to one
    virtual ProductionRecordArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ProductionRecord Element;

    void FUN_00527f10(int size, int grow, int release);     // MFC's SetSize
    void FUN_0052e290();                // the destructor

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
        FUN_00527f10(n + 1, -1, 1);
        elements[n] = record;
    }
    __forceinline void add_called(const ProductionRecord &record)  // operator= called
    {
        int n = count;
        FUN_00527f10(n + 1, -1, 1);
        elements[n].FUN_004d1fd0(&record);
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
            elements[index++].FUN_004d1fd0(&record);
    }
    __forceinline void make_room(int index, int count)
    {
        if (index >= this->count)
            FUN_00527f10(index + count, -1, 1);
        else {
            int old = this->count;
            FUN_00527f10(old + count, -1, 1);
            destruct_elements(&elements[old], count);
            FUN_0071eb10((void *)&elements[index + count], &elements[index],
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

    ProductionRecord *elements;          // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A player's research and production (0x2b0 bytes; constructor 0x5281c0,
// the player's 0x46b990 makes it)
class PlayerResearch {
public:
    virtual unsigned class_bits();
    virtual int FUN_005285e0(Stream *stream);           // read from a stream
    virtual int FUN_005287c0(Stream *stream);           // written to one
    virtual PlayerResearch *deleting_destructor(unsigned flags);  // the deleting destructor

    PlayerResearch *construct();        // the constructor
    void destruct();                    // the destructor
    void FUN_005289b0(int level);       // the level's buildings begun: field_6c's, none
                                        // held back (0x46d030)
    void FUN_00528a30(int level);       // the level's emptied, or every level's (-1)
    void FUN_005294e0();                // does nothing (0x46df20 calls it)
    void finish_item(int item);         // the item into field_c, what it needed for
    void open_group_entries(int item);  // and what it makes possible
    // An entry into one of field_1b4's arrays: the first of its group is
    // added, a later one takes the place of the one before it
    static void __stdcall replace_by_next_level(SortedNumberArray *array, unsigned id);
    // What a record's equipment adds up to by 0x455750 (each -1 for
    // nothing): the first and last sums, the others the most of any; the
    // last starts from the entry's own value 52
    void FUN_0052b390(const ProductionRecord *record, int *a, int *b, int *c, int *d, int *e);
    // A record as a player can make it, with its own entries of the same
    // groups: 0 if it lacks one
    static int __stdcall FUN_005277b0(PlayerResearch *player, const ProductionRecord *from,
                                      ProductionRecord *to);
    static void __stdcall FUN_0052bf90(VehicleDesign *design);      // its name, from its entries
    static void __stdcall FUN_0052b1d0(ProductionRecord *record);   // its field_10 and field_14
    static unsigned __stdcall FUN_0052b570(const ProductionRecord *record);  // its field_c
    // The player's best entry of the id's group, or -1, in field_1b4: the
    // one of 5, the one of 6, 3 then 4, and 0, 2 then 1
    int FUN_0052bff0(int id);
    int FUN_0052c060(int id);
    int FUN_0052c0d0(int id);
    int FUN_0052c1a0(int id);
    int FUN_0052ab30(ProductionRecord *record);  // a record there's none like added: its id
    ProductionRecord *FUN_0052d190(const ProductionRecord *record);  // the one like it, or 0
    ProductionRecord *FUN_0052d280(const VehicleDesign *design);  // the one like a design
    // A record by its id, or 0: in the first list, the second, the third,
    // and in any of them
    ProductionRecord *FUN_0052d2b0(int id);
    ProductionRecord *FUN_0052d300(int id);
    ProductionRecord *FUN_0052d350(int id);
    ProductionRecord *FUN_0052d3a0(int id);
    // The equipment the player has that fits a place, by its mask
    void FUN_0052d460(unsigned fits, NumberArray *out);
    unsigned FUN_0052d690(int id);      // the shield a unit's entry can have, or -1
    int FUN_0052df60(int item);         // whether it has every item the item needs
    void FUN_00529640(int item);        // the item researched: into field_c
    void start_research(Player *player, int race);          // its player set (0x46ce50)
    // The records changed for a new entry of a group: 1 what they make,
    // 7 their shields, else what's in their places
    void bring_designs_up_to_level(ProductionRecordArray *records, unsigned id, int kind);
    void FUN_005296d0(Player *other);           // the other player's (0x46f960)
    // The four by what a unit has: a shield's and ammunition's by its own
    // and its weapon's values, a part's, a kind's
    __forceinline int better_shield(DWORD *values) { return FUN_0052c060(values[0x64 / 4]); }
    __forceinline int better_ammunition(DWORD *values) { return FUN_0052bff0(values[0x64 / 4]); }
    __forceinline int better_part(unsigned id) { return FUN_0052c0d0(id); }
    __forceinline int better_kind(unsigned id) { return FUN_0052c1a0(id); }
    int FUN_0052c2f0(ProductionRecord *record);  // a production record added: its id, or
                                        // the id of the one like it there is
    int FUN_0052c320(ProductionRecord *record);  // one changed: what 0x4cda70 is told
    void FUN_0052c9e0(int id);          // one gone: moved to field_260[3]
    void FUN_0052cd30(int id, int other);   // one moved to the other's place
    void FUN_0052d750(int level, const char *name, int enabled);    // EnableBuilding's
    void FUN_0052db90(const char *name, int enabled);   // EnableResearch's

    static const Vftable vftable;

    Player *field_4;                    // its player, held by none
    int field_8;                        // its player's race: 0x529b80 and 0x529f70 take
                                        // the items and groups of it, or of none
    // The research items it has, by their index (0x767ac0's items):
    // AddResearch's 0x529640 adds one here, taking it out of field_24 or
    // field_3c (0x529b80)
    SortedNumberArray field_c;
    SortedNumberArray field_24;
    SortedNumberArray field_3c;
    SortedNumberArray field_54;
    SortedNumberArray field_6c;
    int field_84[4];
    SortedNumberArray field_94[4];
    SortedNumberArray field_f4[4];
    SortedNumberArray field_154[4];
    SortedNumberArray best_entries[7];
    int field_25c;
    ProductionRecordArray records[4];   // the production records (0x52d3a0 searches them)
};

class Stream;

// An entry of a player's research queue (0x2c bytes; 0x46e880 makes one)
struct ResearchQueueEntry {
    int field_0;                        // the research item, by its index
    BYTE field_4;                       // 0 waiting, 1 held (0x46ec50 toggles it; not
                                        // numbered), 2 being researched (0x46f0f0)
    BYTE unknown_05[3];
    int field_8;                        // what's been paid for it: its cost less this is
                                        // what's left (0x46f0f0)
    int field_c[4];                     // what each of the player's parts paid: 0x46ea90
                                        // gives it back to each part there is
    int field_1c;                       // its cost (the item's 0x531eb0)
    int field_20;                       // its time at the player's rate (0x46f0d0); the
                                        // rate's change scales it (0x46ef20)
    int field_24;                       // the same, scaled the same
    int field_28;                       // its number in the queue from 1, or -1 if held

    // Inline in 0x46e880, which then clears field_c again itself
    ResearchQueueEntry()
    {
        field_0 = -1;
        field_4 = 0;
        field_8 = 0;
        for (int i = 0; i < 4; i++)
            field_c[i] = 0;
        field_1c = 0;
        field_20 = 0;
        field_24 = 0;
        field_28 = -1;
    }
    ResearchQueueEntry *construct();    // the constructor, out of line: every field
};

// A player's research queue (the shape of MFC's CArray, vtable 0x730a48;
// the player's +0x114): 0x46e880 adds an item and the ones it needs,
// AddResearch's 0x46e170 takes one out
class ResearchQueue {
public:
    typedef ResearchQueueEntry Element;

    virtual unsigned class_bits();
    virtual int FUN_00473dc0(Stream *stream);           // read from a stream
    virtual int FUN_00473f60(Stream *stream);           // written to one
    virtual ResearchQueue *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor
    void FUN_00474800(int size, int grow, int a);   // MFC's SetSize
    // MFC's Add, inline
    __forceinline void add(const ResearchQueueEntry &entry)
    {
        int n = count;
        FUN_00474800(n + 1, -1, 1);
        elements[n] = entry;
    }
    // MFC's Copy, inline
    __forceinline void copy(const ResearchQueue *other)
    {
        FUN_00474800(other->count, -1, 1);
        ResearchQueueEntry *to = elements;
        const ResearchQueueEntry *from = other->elements;
        for (int n = other->count; n; n--)
            *to++ = *from++;
    }
    // The same with its SetSize inline too, as 0x50e360 has it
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

    ResearchQueueEntry *elements;       // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The races' production records by race, from 1: 1 to 3 are DAT_00789d68's
// (src/profiles.cpp). At 0 is another array, the videos seen (DAT_00789d50)
extern "C" ProductionRecordArray DAT_00789d54[4];

// Whether two records are of the same groups, with the same shield, id and
// name; whether one of DAT_00789d54's is like the record; and whether an
// entry's id is in the record, by the group type: its own entry, one in a
// place, or its shield's
extern "C" int __stdcall FUN_00527460(const ProductionRecord *a, const ProductionRecord *b);
extern "C" int __stdcall FUN_005273f0(int index, const ProductionRecord *record);
extern "C" int __stdcall FUN_005279e0(int id, int type, const ProductionRecord *record);

#endif
