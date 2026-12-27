// The parameter database (docs/FORMATS.md, "Parameters"): what the .par
// file loads into, and the schema its entries are checked against.
#ifndef E2150_PARAMS_H
#define E2150_PARAMS_H

#include <windows.h>
#include <string.h>
#include "address.h"
#include "string.h"
#include "collection.h"
#include "index.h"

class Stream;

// A text among the values, 0 where a file has a number in its place: small ones stand for
// themselves among the address words, and others are of no address
struct ParameterText : AddressWord<const char> {
    operator const char *() const { return (unsigned)word < 0x10000 ? 0 : (const char *)address_of_word(word); }
    explicit operator char *() const { return (char *)(const char *)*this; }
    ParameterText &operator=(const char *text)
    {
        word = word_of_address(text);
        return *this;
    }
};

// A value of an entry: a word, or a string the file held (ParameterEntry::read
// chooses by the value's kind byte). Code reads them by
// byte offset into the values, as the schema gives them: 4 bytes a value.
union ParameterValue {
    unsigned word;
    ParameterText text;
};
static_assert(sizeof(ParameterValue) == 4, "a value is a word");

// An entry (0x1c bytes): a name, words, and values
class ParameterEntry {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ParameterEntry *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterEntry *construct();                   // the constructor
    void destruct();                    // the destructor
    ParameterEntry *assign(const ParameterEntry *other);        // operator =

    char *name;                         // the name
    int needed_item_count;              // how many words
    unsigned *needed_items;             // the words
    int value_count;                    // how many values
    BYTE *value_kinds;                  // each value's kind: 0 a word, else a string
    ParameterValue *values;             // the values; value 0 is the kind of object

    // The value at a byte offset (the schema's offsets are in bytes)
    inline ParameterValue *value_at(unsigned offset)
    {
        return (ParameterValue *)((char *)values + offset);
    }
};

// A group (0x14 bytes): two words, then its entries
class ParameterGroup {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ParameterGroup *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterGroup *construct();                   // the constructor
    void destruct();                    // the destructor
    ParameterGroup *assign(const ParameterGroup *other);        // operator =
    int record_kind(int id);            // which of the player's three kinds of record an
                                        // entry of this group makes: 1, 2 or 3
    int chassis_kind(unsigned id);      // which of the computer's kinds of chassis an entry is
                                        // (bits 3 to 5 of its value 38), 0 if it's no vehicle's

    int side;                           // the side, 0 to 3, by the entries' names
    int entry_type;                     // the type: 7 to 10 hold data, the others objects
    int entry_count;                    // how many entries
    ParameterEntry *entries;            // the entries

    // An entry, by an index the game takes as a WORD
    inline ParameterEntry *entry(WORD index) { return &entries[index]; }
};

// An item (0x38 bytes): what AddResearch looks up by name
class ResearchItem {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ResearchItem *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ResearchItem *construct();                     // the constructor
    void destruct();                    // the destructor
    ResearchItem *assign(const ResearchItem *other);            // operator =

    // Its cost and its time where fewer than two levels are loaded (a
    // skirmish) and where more are (a campaign's base and a mission)
    int get_cost();                     // its cost: skirmish_cost or campaign_cost, /
                                        // g_research_cost_divisor
    int written_time();                 // its time as it's written: skirmish_time or campaign_time
    int get_time();                     // its time: skirmish_time or campaign_time, * 1200 /
                                        // g_research_divisor

    int item_index;                     // its own index
    int race;                           // the race whose it is, or 0 for any
    int campaign_cost;                  // its cost in a campaign (get_cost)
    int skirmish_cost;                  // its cost in a skirmish
    int campaign_time;                  // its time in a campaign (get_time)
    int skirmish_time;                  // its time in a skirmish
    char *name;                         // the name
    char *field_20;                     // another text
    int research_kind;                  // which of the research's four kinds it's of: the
                                        // tree is laid out by it (ResearchTree::lay_out_tree)
    char *mesh_name;                    // the mesh shown for it, or 0 (ResearchTree::draw_node)
    int mesh_pose;                      // and in which of its poses
    int needed_item_count;              // how many items it needs
    int *needed_items;                  // the items it needs, by index
};

// The groups (the shape of MFC's CArray)
class ParameterGroupArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ParameterGroupArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ParameterGroup Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct_called();             // the destructor
    inline void destruct();             // and inline

    ParameterGroup *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step

    // A group, by an index the game takes as a short
    inline ParameterGroup *at(int index) { return &elements[(short)index]; }
};

// The items (the shape of MFC's CArray)
class ResearchItemArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ResearchItemArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ResearchItem Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct_called();             // the destructor
    inline void destruct();             // and inline

    ResearchItem *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// An entry of the names (0x10 bytes)
struct ParameterName {
    ParameterName *next;                // the next in its bucket, or in the free list
    unsigned hash;                      // its hash
    ByteText name;                      // the key: the name
    int entry_id;                       // the entry's id: its group's index << 16, its own
};

// The entries' ids by name (the shape of MFC's CMap: keys compared as text with
// case ignored, hash_ignoring_case's hash), filled by index_entry_names
class ParameterNameTable {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual ParameterNameTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterName **buckets;            // the buckets
    unsigned bucket_count;              // how many (the database makes 199)
    int count;                          // how many entries
    ParameterName *free_entries;        // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // entries to a block

    // The buckets made, count of them (MFC's InitHashTable)
    inline void init_buckets(unsigned count)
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
    inline ParameterName *find(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        if (!buckets)
            return 0;
        for (ParameterName *entry = buckets[hash]; entry; entry = entry->next)
            if (is_same_text(&entry->name, &key))
                return entry;
        return 0;
    }

    // The key's id, to be set: a new entry with 0 if there's none (MFC's
    // operator [], with NewAssoc)
    inline int &at(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        ParameterName *entry = 0;
        if (buckets) {
            for (entry = buckets[hash]; entry; entry = entry->next)
                if (is_same_text(&entry->name, &key))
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
                BlockLink *block = add_pool_block(&blocks, block_size, sizeof(ParameterName));
                ParameterName *free = (ParameterName *)(block + 1) + block_size - 1;
                for (int i = block_size - 1; i >= 0; i--, free--) {
                    free->next = free_entries;
                    free_entries = free;
                }
            }
            entry = free_entries;
            free_entries = entry->next;
            count++;
            construct_strings(&entry->name, 1);
            entry->entry_id = 0;
            entry->hash = hash;
            entry->name.assign(key);
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->entry_id;
    }

    // Every entry's name let go, and the blocks: the destructor, inline
    inline void destruct();
};

// The parameter database: one, g_parameters, which load_file fills from the .par file
class ParameterDatabase {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // the .par file read from a stream
    virtual int write(Stream *stream);                  // and written to one
    virtual ParameterDatabase *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ParameterDatabase *construct();     // the constructor
    void destruct_called();             // the destructor
    inline void destruct();             // and inline
    int load_file();                    // the .par file loaded

    int index_entry_names();            // ids_by_name made: 0 if a name is there twice
    int find_entry(const char *name); // an entry's id by its name, or -1
    int find_item(const char *name); // an item's index by its name, or -1
    // What an entry of one of the three groups of special ones says, by its
    // index: the id of the entry it's a link to, or -1 (9: the ranks', 0xa to
    // 0xc: the voices of the three races); a mesh's name and pose; a name
    int special_entry_id(int index);
    ParameterValue *special_mesh_values(int index);

    inline ParameterValue *values(int id)
    {
        return groups.elements[id >> 16].entries[id & 0xffff].values;
    }

    // An entry by its id: its group's index << 16, its own
    inline ParameterEntry *entry_by_id(int id)
    {
        return &groups.elements[id >> 16].entries[id & 0xffff];
    }
    inline ParameterValue *values_by_id(int id)
    {
        return groups.elements[id >> 16].entries[id & 0xffff].values;
    }

    ParameterGroupArray groups;         // the groups
    ResearchItemArray items;            // the items
    ByteTextList loaded_files;          // the names of the .par files loaded
    ParameterNameTable ids_by_name;     // the entries' ids by name
    int first_special_update;           // the id of the first of the links, which load_file
                                        // looks up; the links 1 and 2 are to the first
    int first_special_mesh;             // of the special meshes
    int first_special_name;             // and of the special names
};
extern "C" ParameterDatabase g_parameters;

// --- the schema -------------------------------------------------------------
//
// Static objects register it before WinMain (src/schema.cpp), and check_schema
// checks the loaded entries against it once. tools/par.py has the same tables.

// A struct's size (0xc bytes)
struct SizeRule {
    BYTE is_for_type;                   // 0: for a kind; else a group type
    unsigned kind_or_type;              // the kind, or the group type
    unsigned struct_size;               // the struct's size in bytes
};

// A name to resolve (0x10 bytes)
struct NameRule {
    BYTE is_for_type;                   // 0: for a kind; else a group type
    unsigned kind_or_type;              // the kind, or the group type
    unsigned name_offset;               // the name's offset in the values
    unsigned id_offset;                 // the offset its entry's id goes to
};

// The sizes (the shape of MFC's CArray): g_size_rules
class SizeRuleArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual SizeRuleArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef SizeRule Element;

    // The size; grow, unless -1, the step; release: given back when 0
    void FUN_0057a080(int size, int grow, int release);

    SizeRule *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" SizeRuleArray g_size_rules;

// The names to resolve (the shape of MFC's CArray): g_name_rules
class NameRuleArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual NameRuleArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
    typedef NameRule Element;

    NameRule *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" NameRuleArray g_name_rules;

// One of the static objects (only a vtable): each constructor adds an element
// to one of the two arrays
class ParameterRule {
public:
    virtual ParameterRule *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    // a struct's size, for a kind and for a group type (with the struct's
    // name, which isn't kept)
    ParameterRule *construct_kind_size(unsigned kind, unsigned size);
    ParameterRule *construct_type_size(const char *name, unsigned type, unsigned size);
    // a name's offset and its id's, for a kind and for a group type
    ParameterRule *construct_kind_name(unsigned kind, unsigned name, unsigned id);
    ParameterRule *construct_type_name(const char *of, unsigned type, unsigned name, unsigned id);
    void destruct();                    // the destructor
};

extern "C" int g_schema_checked;        // the schema checked: it's checked once

// A name read from a stream and looked up in the parameter database: the
// entry's id, or -1; and an entry's name written
extern "C" void read_entry_id(Stream *stream, int *id);
extern "C" void write_entry_id(Stream *stream, int id);

#endif
