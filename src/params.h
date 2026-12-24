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

    char *field_4;                      // the name
    int field_8;                        // how many words
    unsigned *field_c;                  // the words
    int field_10;                       // how many values
    BYTE *field_14;                     // each value's kind: 0 a word, else a string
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
    int FUN_0047b1b0(int id);           // which of the player's three kinds of record an
                                        // entry of this group makes: 1, 2 or 3
    int FUN_0047b230(unsigned id);      // three bits of an entry's +0x98 (>> 3), if its
                                        // +0 has 0xc00101; else 0

    int field_4;                        // the side, 0 to 3, by the entries' names
    int field_8;                        // the type: 7 to 10 hold data, the others objects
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
    int FUN_00531eb0();                 // its cost: field_10 or field_c, / 0x748e9c
    int FUN_00531ef0();                 // its time as it's written: field_18 or field_14
    int FUN_00531f20();                 // its time: field_18 or field_14, * 1200 / 0x748e98

    int field_4;                        // its own index
    int field_8;                        // the race whose it is, or 0 for any: 0x46ee30
                                        // compares it with the player's (+0x2c)
    int field_c;                        // its cost in a campaign (0x531eb0)
    int field_10;                       // its cost in a skirmish
    int field_14;                       // its time in a campaign (0x531f20)
    int field_18;                       // its time in a skirmish
    char *field_1c;                     // the name
    char *field_20;                     // another text
    int field_24;                       // which of the research's four kinds it's of: the
                                        // tree is laid out by it (0x5154e0)
    char *field_28;                     // the mesh shown for it, or 0 (0x513f50)
    int field_2c;                       // and which way it's shown
    int field_30;                       // how many items it needs
    int *field_34;                      // the items it needs, by index
};

// The groups (the shape of MFC's CArray, vtable 0x732d04)
class __declspec(novtable) Class_00732d04 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba7d0(Stream *stream);           // read from a stream
    virtual int FUN_004ba8c0(Stream *stream);           // written to one
    virtual Class_00732d04 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ParameterGroup Element;

    void FUN_004baab0(int size, int grow, int release);     // MFC's SetSize
    void FUN_004bacf0();                // the destructor
    __forceinline void destruct();      // and inline

    ParameterGroup *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step

    // A group, by an index the game takes as a short
    __forceinline ParameterGroup *at(int index) { return &elements[(short)index]; }
};

// The items (the shape of MFC's CArray, vtable 0x732cf4)
class __declspec(novtable) Class_00732cf4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba940(Stream *stream);           // read from a stream
    virtual int FUN_004baa30(Stream *stream);           // written to one
    virtual Class_00732cf4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef ResearchItem Element;

    void FUN_004bad40(int size, int grow, int release);     // MFC's SetSize
    void FUN_004bafb0();                // the destructor
    __forceinline void destruct();      // and inline

    ResearchItem *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// An entry of the names (0x10 bytes)
struct Type_004ba660 {
    Type_004ba660 *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    ByteText field_8;                   // the key: the name
    int field_c;                        // the entry's id: its group's index << 16, its own
};

// The entries' ids by name (the shape of MFC's CMap, vtable 0x732ce4: keys
// compared as text with case ignored, 0x6ffde0's hash), built by 0x4ba3d0
class __declspec(novtable) Class_00732ce4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732ce4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_004ba660 **field_4;            // the buckets
    unsigned field_8;                   // how many (199, the constructor 0x4b9930)
    int field_c;                        // how many entries
    Type_004ba660 *field_10;            // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // entries to a block

    // The buckets made, count of them (MFC's InitHashTable)
    __forceinline void init_buckets(unsigned count)
    {
        if (field_4) {
            deallocate(field_4);
            field_4 = 0;
        }
        field_4 = (Type_004ba660 **)allocate_cleared(count * sizeof *field_4);
        memset(field_4, 0, count * sizeof *field_4);
        field_8 = count;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline Type_004ba660 *find(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % field_8;
        if (!field_4)
            return 0;
        for (Type_004ba660 *entry = field_4[hash]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &key))
                return entry;
        return 0;
    }

    // The key's id, to be set: a new entry with 0 if there's none (MFC's
    // operator [], with NewAssoc)
    __forceinline int &at(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % field_8;
        Type_004ba660 *entry = 0;
        if (field_4) {
            for (entry = field_4[hash]; entry; entry = entry->field_0)
                if (FUN_006ffdb0(&entry->field_8, &key))
                    break;
        }
        if (!entry) {
            if (!field_4) {
                unsigned count = field_8;
                field_4 = (Type_004ba660 **)allocate_cleared(count * sizeof *field_4);
                memset(field_4, 0, count * sizeof *field_4);
                field_8 = count;
            }
            if (!field_10) {
                BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Type_004ba660));
                Type_004ba660 *free = (Type_004ba660 *)(block + 1) + field_18 - 1;
                for (int i = field_18 - 1; i >= 0; i--, free--) {
                    free->field_0 = field_10;
                    field_10 = free;
                }
            }
            entry = field_10;
            field_10 = entry->field_0;
            field_c++;
            construct_strings(&entry->field_8, 1);
            entry->field_c = 0;
            entry->field_4 = hash;
            entry->field_8.assign(key);
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        return entry->field_c;
    }

    // Every entry's name let go, and the blocks: the destructor, inline
    __forceinline void destruct();
};

// The parameter database, the global at 0x767ac0 (constructor 0x4b9930, a
// static's; 0x4b9d40 loads it, through slot 1, from the .par file)
class __declspec(novtable) Class_00732cd4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004ba160(Stream *stream);           // the .par file read from a stream
    virtual int FUN_004ba360(Stream *stream);           // and written to one
    virtual Class_00732cd4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_00732cd4 *construct();        // the constructor
    void FUN_004b9c00();                // the destructor
    __forceinline void destruct();      // and inline
    int FUN_004b9d40();                 // the .par file loaded

    int FUN_004ba3d0();                 // field_40 made: 0 if a name is there twice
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

    Class_00732d04 groups;              // the groups
    Class_00732cf4 items;               // the items
    Class_0072b690 field_2c;            // the names of the .par files loaded (0x4b9d40)
    Class_00732ce4 field_40;            // the entries' ids by name
    int field_5c;                       // the id of the entry 0x4b9d40 looks up, the
                                        // first of a group of special ones
    int field_60;                       // the ids its next two entries name, in value 1
    int field_64;
};
extern "C" Class_00732cd4 g_parameters;

// --- the schema -------------------------------------------------------------
//
// Static objects register it before WinMain (their initializers are at
// 0x4bb180-0x4bccf0), and 0x4bd4e0 checks the loaded entries against it
// once. tools/par.py has the same tables.

// A struct's size (0xc bytes; added by 0x4bcda0 and 0x4bcf90)
struct Type_004bcda0 {
    BYTE field_0;                       // 0: for a kind (0x4bcda0); else a group type
    unsigned field_4;                   // the kind, or the group type
    unsigned field_8;                   // the struct's size in bytes
};

// A name to resolve (0x10 bytes; added by 0x4bd150 and 0x4bd310)
struct Type_004bd150 {
    BYTE field_0;                       // 0: for a kind (0x4bd150); else a group type
    unsigned field_4;                   // the kind, or the group type
    unsigned field_8;                   // the name's offset in the values
    unsigned field_c;                   // the offset its entry's id goes to
};

// The sizes (the shape of MFC's CArray, vtable 0x732d38; the global at
// 0x76cec8)
class __declspec(novtable) Class_00732d38 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732d38 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef Type_004bcda0 Element;

    // The size; grow, unless -1, the step; release: given back when 0
    void FUN_004bd970(int size, int grow, int release);

    Type_004bcda0 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" Class_00732d38 DAT_0076cec8;

// The names to resolve (the shape of MFC's CArray, vtable 0x732d48; the
// global at 0x76ceb0)
class __declspec(novtable) Class_00732d48 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732d48 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    typedef Type_004bd150 Element;

    Type_004bd150 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};
extern "C" Class_00732d48 DAT_0076ceb0;

// One of the static objects (only a vtable, 0x732d58): each constructor
// adds an element to one of the two arrays
class __declspec(novtable) Class_00732d58 {
public:
    virtual Class_00732d58 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // a struct's size, for a kind and for a group type (with the struct's
    // name, which isn't kept)
    Class_00732d58 *FUN_004bcda0(unsigned kind, unsigned size);
    Class_00732d58 *FUN_004bcf90(const char *name, unsigned type, unsigned size);
    // a name's offset and its id's, for a kind and for a group type
    Class_00732d58 *FUN_004bd150(unsigned kind, unsigned name, unsigned id);
    Class_00732d58 *FUN_004bd310(const char *of, unsigned type, unsigned name, unsigned id);
    void destruct();                    // the destructor
};

extern "C" int DAT_0076cedc;            // the schema checked: it's checked once

// A name read from a stream and looked up in the parameter database: the
// entry's id, or -1; and an entry's name written
extern "C" void __stdcall read_entry_id(Stream *stream, int *id);
extern "C" void __stdcall write_entry_id(Stream *stream, int id);

#endif
