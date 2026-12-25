// The parameter database (docs/FORMATS.md, "Parameters"): what the .par
// file loads into, and the schema its entries are checked against.
#ifndef E2150_PARAMS_H
#define E2150_PARAMS_H

#include <windows.h>
#include <string.h>
#ifdef PORT
#include "address.h"
#endif
#include "string.h"
#include "collection.h"
#include "index.h"

class Stream;

// A value of an entry: a word, or a string the file held (ParameterEntry's
// reader, 0x550230, chooses by the value's kind byte). Code reads them by
// byte offset into the values, as the schema gives them: 4 bytes a value.
union ParameterValue {
    unsigned word;
#ifdef PORT
    ADDRESS_FIELD(const char) text;     // src/address.h
#else
    const char *text;
#endif
};
#ifdef PORT
static_assert(sizeof(ParameterValue) == 4, "a value is a word");
#endif

// An entry (0x1c bytes; reader 0x550230): a name, words, and values
class __declspec(novtable) ParameterEntry {
public:
    virtual unsigned class_bits();
    virtual int FUN_00550230(Stream *stream);           // read from a stream
    virtual int FUN_00550400(Stream *stream);           // written to one
    virtual ParameterEntry *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterEntry *construct();                   // the constructor
    void destruct();                    // the destructor
    ParameterEntry *FUN_00550590(const ParameterEntry *other);  // operator =

    char *name;                         // the name
    int needed_item_count;              // how many words
    unsigned *needed_items;             // the words
    int value_count;                    // how many values
    BYTE *value_kinds;                  // each value's kind: 0 a word, else a string
    ParameterValue *values;             // the values; value 0 is the kind of object

    // The value at a byte offset (the schema's offsets are in bytes)
    __forceinline ParameterValue *value_at(unsigned offset)
    {
        return (ParameterValue *)((char *)values + offset);
    }
};

// A group (0x14 bytes; reader 0x47af00): two words, then its entries
class __declspec(novtable) ParameterGroup {
public:
    virtual unsigned class_bits();
    virtual int FUN_0047af00(Stream *stream);           // read from a stream
    virtual int FUN_0047b050(Stream *stream);           // written to one
    virtual ParameterGroup *FUN_0047aea0(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    ParameterGroup *construct();                   // the constructor
    void destruct();                    // the destructor
    ParameterGroup *FUN_0047b0f0(const ParameterGroup *other);  // operator =
    int record_kind(int id);            // which of the player's three kinds of record an
                                        // entry of this group makes: 1, 2 or 3
    int FUN_0047b230(unsigned id);      // three bits of an entry's +0x98 (>> 3), if its
                                        // +0 has 0xc00101; else 0

    int side;                           // the side, 0 to 3, by the entries' names
    int entry_type;                     // the type: 7 to 10 hold data, the others objects
    int entry_count;                    // how many entries
    ParameterEntry *entries;            // the entries

    // An entry, by an index the game takes as a WORD
    __forceinline ParameterEntry *entry(WORD index) { return &entries[index]; }
};

// An item (0x38 bytes; reader 0x531910): what AddResearch looks up by name
class __declspec(novtable) ResearchItem {
public:
    virtual unsigned class_bits();
    virtual int FUN_00531910(Stream *stream);           // read from a stream
    virtual int FUN_00531b00(Stream *stream);           // written to one
    virtual ResearchItem *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ResearchItem *construct();                     // the constructor
    void destruct();                    // the destructor
    ResearchItem *FUN_00531d10(const ResearchItem *other);      // operator =

    // Its cost and its time where fewer than two levels are loaded (a
    // skirmish) and where more are (a campaign's base and a mission)
    int get_cost();                     // its cost: skirmish_cost or campaign_cost, / 0x748e9c
    int FUN_00531ef0();                 // its time as it's written: skirmish_time or campaign_time
    int get_time();                     // its time: skirmish_time or campaign_time, * 1200 /
                                        // g_research_divisor

    int item_index;                     // its own index
    int race;                           // the race whose it is, or 0 for any: 0x46ee30
                                        // compares it with the player's (+0x2c)
    int campaign_cost;                  // its cost in a campaign (get_cost)
    int skirmish_cost;                  // its cost in a skirmish
    int campaign_time;                  // its time in a campaign (get_time)
    int skirmish_time;                  // its time in a skirmish
    char *name;                         // the name
    char *field_20;                     // another text
    int research_kind;                  // which of the research's four kinds it's of: the
                                        // tree is laid out by it (ResearchTree::lay_out_tree)
    char *mesh_name;                    // the mesh shown for it, or 0 (ResearchTree::draw_node)
    int field_2c;                       // and which way it's shown
    int needed_item_count;              // how many items it needs
    int *needed_items;                  // the items it needs, by index
};

// The groups (the shape of MFC's CArray, vtable 0x732d04)
class __declspec(novtable) ParameterGroupArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba7d0(Stream *stream);           // read from a stream
    virtual int FUN_004ba8c0(Stream *stream);           // written to one
    virtual ParameterGroupArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ParameterGroup Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct_called();             // the destructor
    __forceinline void destruct();      // and inline

    ParameterGroup *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step

    // A group, by an index the game takes as a short
    __forceinline ParameterGroup *at(int index) { return &elements[(short)index]; }
};

// The items (the shape of MFC's CArray, vtable 0x732cf4)
class __declspec(novtable) ResearchItemArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba940(Stream *stream);           // read from a stream
    virtual int FUN_004baa30(Stream *stream);           // written to one
    virtual ResearchItemArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ResearchItem Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct_called();             // the destructor
    __forceinline void destruct();      // and inline

    ResearchItem *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// An entry of the names (0x10 bytes)
struct ParameterName {
    ParameterName *next;                // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    ByteText field_8;                   // the key: the name
    int field_c;                        // the entry's id: its group's index << 16, its own
};

// The entries' ids by name (the shape of MFC's CMap, vtable 0x732ce4: keys
// compared as text with case ignored, hash_ignoring_case's hash), built by 0x4ba3d0
class __declspec(novtable) Class_00732ce4 {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Class_00732ce4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterName **buckets;            // the buckets
    unsigned bucket_count;              // how many (199, the constructor 0x4b9930)
    int field_c;                        // how many entries
    ParameterName *free_entries;        // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int field_18;                       // entries to a block

    // The buckets made, count of them (MFC's InitHashTable)
    __forceinline void init_buckets(unsigned count)
    {
        if (buckets) {
            deallocate(buckets);
            buckets = 0;
        }
        buckets = (ParameterName **)allocate_cleared(count * sizeof *buckets);
        memset(buckets, 0, count * sizeof *buckets);
        bucket_count = count;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline ParameterName *find(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        if (!buckets)
            return 0;
        for (ParameterName *entry = buckets[hash]; entry; entry = entry->next)
            if (is_same_text(&entry->field_8, &key))
                return entry;
        return 0;
    }

    // The key's id, to be set: a new entry with 0 if there's none (MFC's
    // operator [], with NewAssoc)
    __forceinline int &at(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        ParameterName *entry = 0;
        if (buckets) {
            for (entry = buckets[hash]; entry; entry = entry->next)
                if (is_same_text(&entry->field_8, &key))
                    break;
        }
        if (!entry) {
            if (!buckets) {
                unsigned count = bucket_count;
                buckets = (ParameterName **)allocate_cleared(count * sizeof *buckets);
                memset(buckets, 0, count * sizeof *buckets);
                bucket_count = count;
            }
            if (!free_entries) {
                BlockLink *block = add_pool_block(&blocks, field_18, sizeof(ParameterName));
                ParameterName *free = (ParameterName *)(block + 1) + field_18 - 1;
                for (int i = field_18 - 1; i >= 0; i--, free--) {
                    free->next = free_entries;
                    free_entries = free;
                }
            }
            entry = free_entries;
            free_entries = entry->next;
            field_c++;
            construct_strings(&entry->field_8, 1);
            entry->field_c = 0;
            entry->field_4 = hash;
            entry->field_8.assign(key);
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->field_c;
    }

    // Every entry's name let go, and the blocks: the destructor, inline
    __forceinline void destruct();
};

// The parameter database, the global at g_parameters (constructor 0x4b9930, a
// static's; 0x4b9d40 loads it, through slot 1, from the .par file)
class __declspec(novtable) ParameterDatabase {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba160(Stream *stream);           // the .par file read from a stream
    virtual int FUN_004ba360(Stream *stream);           // and written to one
    virtual ParameterDatabase *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterDatabase *construct();     // the constructor
    void destruct_called();             // the destructor
    __forceinline void destruct();      // and inline
    int FUN_004b9d40();                 // the .par file loaded

    int FUN_004ba3d0();                 // ids_by_name made: 0 if a name is there twice
    int find_entry(const char *name); // an entry's id by its name, or -1
    int FUN_004ba6b0(const char *name); // an item's index by its name, or -1
    // A value of the special groups' entries, by the entry's index: value 1
    // of field_5c's (an entry's id, or -1; 9: the ranks', 0xa to 0xc: the
    // voices of the three races), the values themselves of field_60's, value 0 of
    // field_64's
    int FUN_004ba710(int index);
    ParameterValue *FUN_004ba750(int index);
    unsigned FUN_004ba790(int index);

    __forceinline ParameterValue *values(int id)
    {
        return groups.elements[id >> 16].entries[id & 0xffff].values;
    }

    // An entry by its id: its group's index << 16, its own
    __forceinline ParameterEntry *entry_by_id(int id)
    {
        return &groups.elements[id >> 16].entries[id & 0xffff];
    }
    __forceinline ParameterValue *values_by_id(int id)
    {
        return groups.elements[id >> 16].entries[id & 0xffff].values;
    }

    ParameterGroupArray groups;         // the groups
    ResearchItemArray items;            // the items
    ByteTextList loaded_files;          // the names of the .par files loaded (0x4b9d40)
    Class_00732ce4 ids_by_name;         // the entries' ids by name
    int field_5c;                       // the id of the entry 0x4b9d40 looks up, the
                                        // first of a group of special ones
    int field_60;                       // the ids its next two entries name, in value 1
    int field_64;
};
extern "C" ParameterDatabase g_parameters;

// --- the schema -------------------------------------------------------------
//
// Static objects register it before WinMain (their initializers are at
// 0x4bb180-0x4bccf0), and 0x4bd4e0 checks the loaded entries against it
// once. tools/par.py has the same tables.

// A struct's size (0xc bytes; added by 0x4bcda0 and 0x4bcf90)
struct SizeRule {
    BYTE is_for_type;                   // 0: for a kind (0x4bcda0); else a group type
    unsigned kind_or_type;              // the kind, or the group type
    unsigned struct_size;               // the struct's size in bytes
};

// A name to resolve (0x10 bytes; added by 0x4bd150 and 0x4bd310)
struct NameRule {
    BYTE field_0;                       // 0: for a kind (0x4bd150); else a group type
    unsigned field_4;                   // the kind, or the group type
    unsigned field_8;                   // the name's offset in the values
    unsigned field_c;                   // the offset its entry's id goes to
};

// The sizes (the shape of MFC's CArray, vtable 0x732d38; the global at
// g_size_rules)
class __declspec(novtable) SizeRuleArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual SizeRuleArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef SizeRule Element;

    // The size; grow, unless -1, the step; release: given back when 0
    void FUN_004bd970(int size, int grow, int release);

    SizeRule *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" SizeRuleArray g_size_rules;

// The names to resolve (the shape of MFC's CArray, vtable 0x732d48; the
// global at g_name_rules)
class __declspec(novtable) NameRuleArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual NameRuleArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef NameRule Element;

    NameRule *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" NameRuleArray g_name_rules;

// One of the static objects (only a vtable, 0x732d58): each constructor
// adds an element to one of the two arrays
class __declspec(novtable) ParameterRule {
public:
    virtual ParameterRule *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    // a struct's size, for a kind and for a group type (with the struct's
    // name, which isn't kept)
    ParameterRule *FUN_004bcda0(unsigned kind, unsigned size);
    ParameterRule *FUN_004bcf90(const char *name, unsigned type, unsigned size);
    // a name's offset and its id's, for a kind and for a group type
    ParameterRule *FUN_004bd150(unsigned kind, unsigned name, unsigned id);
    ParameterRule *FUN_004bd310(const char *of, unsigned type, unsigned name, unsigned id);
    void destruct();                    // the destructor
};

extern "C" int DAT_0076cedc;            // the schema checked: it's checked once

// A name read from a stream and looked up in the parameter database: the
// entry's id, or -1; and an entry's name written
extern "C" void __stdcall read_entry_id(Stream *stream, int *id);
extern "C" void __stdcall write_entry_id(Stream *stream, int id);

#endif
