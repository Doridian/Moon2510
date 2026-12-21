// The parameter database (docs/FORMATS.md, "Parameters"): what the .par
// file loads into, and the schema its entries are checked against.
#ifndef E2150_PARAMS_H
#define E2150_PARAMS_H

#include <windows.h>
#include <string.h>
#include "string.h"
#include "collection.h"

class Class_0073d078;

// A value of an entry: a word, or a string the file held (Class_00738318's
// reader, 0x550230, chooses by the value's kind byte). Code reads them by
// byte offset into the values, as the schema gives them: 4 bytes a value.
union Type_00550230 {
    unsigned word;
    const char *text;
};

// An entry (0x1c bytes; reader 0x550230): a name, words, and values
class Class_00738318 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00550230(int stream);       // read from a stream
    virtual int FUN_00550400(int a);
    virtual Class_00738318 *FUN_0047afe0(unsigned flags);   // the deleting destructor

    char *field_4;                      // the name
    int field_8;                        // how many words
    unsigned *field_c;                  // the words
    int field_10;                       // how many values
    BYTE *field_14;                     // each value's kind: 0 a word, else a string
    Type_00550230 *field_18;            // the values; value 0 is the kind of object

    // The value at a byte offset (the schema's offsets are in bytes)
    __forceinline Type_00550230 *value_at(unsigned offset)
    {
        return (Type_00550230 *)((char *)field_18 + offset);
    }
};

// A group (0x14 bytes; reader 0x47af00): two words, then its entries
class Class_00730f78 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0047af00(int stream);       // read from a stream
    virtual int FUN_0047b050(int a);
    virtual Class_00730f78 *FUN_0047aea0(unsigned flags);   // the deleting destructor

    int FUN_0047b230(unsigned id);      // three bits of an entry's +0x98 (>> 3), if its
                                        // +0 has 0xc00101; else 0

    int field_4;                        // the side, 0 to 3, by the entries' names
    int field_8;                        // the type: 7 to 10 hold data, the others objects
    int field_c;                        // how many entries
    Class_00738318 *field_10;           // the entries

    // An entry, by an index the game takes as a WORD
    __forceinline Class_00738318 *entry(WORD index) { return &field_10[index]; }
};

// An item (0x38 bytes; reader 0x531910): what AddResearch looks up by name
class Class_00735bb0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00531910(int stream);       // read from a stream
    virtual int FUN_00531b00(int a);
    virtual Class_00735bb0 *FUN_00531840(unsigned flags);   // the deleting destructor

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
    BYTE unknown_20[0x30 - 0x20];
    int field_30;                       // how many items it needs
    int *field_34;                      // the items it needs, by index
};

// The groups (the shape of MFC's CArray, vtable 0x732d04)
class Class_00732d04 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004ba7d0(int stream);       // read from a stream
    virtual int FUN_004ba8c0(int a);
    virtual Class_00732d04 *FUN_004b9b20(unsigned flags);   // the deleting destructor

    Class_00730f78 *field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step

    // A group, by an index the game takes as a short
    __forceinline Class_00730f78 *at(int index) { return &field_4[(short)index]; }
};

// The items (the shape of MFC's CArray, vtable 0x732cf4)
class Class_00732cf4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004ba940(int stream);       // read from a stream
    virtual int FUN_004baa30(int a);
    virtual Class_00732cf4 *FUN_004b9b90(unsigned flags);   // the deleting destructor

    Class_00735bb0 *field_4;            // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// An entry of the names (0x10 bytes)
struct Type_004ba660 {
    Type_004ba660 *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    Type_006fe590 field_8;              // the key: the name
    int field_c;                        // the entry's id: its group's index << 16, its own
};

// The entries' ids by name (the shape of MFC's CMap, vtable 0x732ce4: keys
// compared as text with case ignored, 0x6ffde0's hash), built by 0x4ba3d0
class Class_00732ce4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732ce4 *FUN_004bb000(unsigned flags);   // the deleting destructor

    Type_004ba660 **field_4;            // the buckets
    unsigned field_8;                   // how many (199, the constructor 0x4b9930)
    int field_c;                        // how many entries
    Type_004ba660 *field_10;            // the free ones
    void *field_14;                     // the blocks they come from
    int field_18;                       // entries to a block

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline Type_004ba660 *find(const char *key)
    {
        unsigned hash = FUN_006ffde0(key) % field_8;
        if (!field_4)
            return 0;
        for (Type_004ba660 *entry = field_4[hash]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &key))
                return entry;
        return 0;
    }
};

class Class_0072b690;

// The parameter database, the global at 0x767ac0 (constructor 0x4b9930, a
// static's; 0x4b9d40 loads it, through slot 1, from the .par file)
class Class_00732cd4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004ba160(int a);    // the .par file read from a stream
    virtual int FUN_004ba360(int a);
    virtual Class_00732cd4 *FUN_004b99d0(unsigned flags);   // the deleting destructor

    Class_00732cd4 *FUN_004b9930();     // the constructor
    void FUN_004b9c00();                // the destructor
    void FUN_004b9d40();                // the .par file loaded
    int FUN_004ba660(const char *name); // an entry's id by its name, or -1
    int FUN_004ba710(int number);       // an entry's id by a number (9: the ranks', 0xa to 0xc:
                                        // the voices of the three races), or -1
    int FUN_004ba6b0(const char *name); // an item's index by its name, or -1

    Class_00732d04 field_4;             // the groups
    Class_00732cf4 field_18;            // the items
    BYTE field_2c[0x40 - 0x2c];         // a Class_0072b690 (src/index.h)
    Class_00732ce4 field_40;            // the entries' ids by name
};
extern "C" Class_00732cd4 DAT_00767ac0;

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
class Class_00732d38 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732d38 *FUN_004bcd20(unsigned flags);   // the deleting destructor

    // The size; grow, unless -1, the step; release: given back when 0
    void FUN_004bd970(int size, int grow, int release);

    Type_004bcda0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};
extern "C" Class_00732d38 DAT_0076cec8;

// The names to resolve (the shape of MFC's CArray, vtable 0x732d48; the
// global at 0x76ceb0)
class Class_00732d48 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00732d48 *FUN_004bcd60(unsigned flags);   // the deleting destructor

    Type_004bd150 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};
extern "C" Class_00732d48 DAT_0076ceb0;

extern "C" int DAT_0076cedc;            // the schema checked: it's checked once

// An entry's name read from a stream, as its id (-1 for none), and written
extern "C" void __stdcall FUN_00476ea0(Class_0073d078 *stream, int *id);
extern "C" void __stdcall FUN_00476f40(Class_0073d078 *stream, int id);

#endif
