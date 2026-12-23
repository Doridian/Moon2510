// The game's index of the names in its archives and data directory
// (docs/FORMATS.md, "The index"): one object, DAT_00759f58, built by
// 0x6f6940 at start-up. Every file the search finds is added to it by
// 0x6f8570, an archive's members as names of their own; 0x6f7530 looks a
// name up for the streams (src/stream.h, Class_0073d0b4).
//
// Its maps and arrays have MFC's shapes (src/collection.h): their code is
// inline in the index's functions, as the game has it, apart from a few
// pieces out of line.
#ifndef E2150_INDEX_H
#define E2150_INDEX_H

#include <windows.h>
#include <string.h>
#include "counted.h"
#include "string.h"
#include "collection.h"

// An archive's id (0x18 bytes; vtable 0x73d0c8, its one slot the deleting
// destructor 0x6f7220), counted: an entry holds a reference
class Class_0073d0c8 : public Class_0073d168 {
public:
    static const Vftable vftable;

    // The constructor, inline: the base's out of line (0x6ffc90)
    __forceinline void construct(const GUID &id)
    {
        FUN_006ffc90();
        set_vftable(this, &vftable);
        field_8 = id;
    }
    Class_0073d0c8 *FUN_006f7220(unsigned flags);   // the deleting destructor (slot 0)
    GUID *FUN_006fc3c0();               // the id (out of line)

    GUID field_8;                       // the id (docs/FORMATS.md, ".wd")
};

// The null id, which an entry's reference is set to when it's let go of
// (a constant of the reference's class, 0)
static Class_0073d0c8 *const DAT_0073d06c = 0;

// The entry flags (an archive header's and directory entry's, docs/FORMATS.md)
enum {
    ENTRY_COMPRESSED = 0x01,            // zlib
    ENTRY_DEFLATE = 0x02,               // a copy is to be compressed
    ENTRY_TEXT = 0x04,                  // a copy is a text file's
    ENTRY_NAME = 0x08,                  // a name follows
    ENTRY_VALUE = 0x10,                 // a value follows
    ENTRY_ID = 0x20,                    // an id follows
    ENTRY_ELSEWHERE = 0x40              // another archive holds the data: its name follows
};

// An archive's header value (field_10): "WD", 0, 2
#define VALUE_ARCHIVE 0x2004457

// What the index holds for a name (0x1c bytes): where its data is, and the
// header's or directory entry's fields. Constructor inline, 0x6f67d0 out
// of line; copy constructor 0x6f67f0, assignment 0x6f6890, destructor
// 0x408670 (0x6fe2c0 deleting): all out of line, and inline elsewhere.
struct Type_006f67d0 {
    BYTE field_0;                       // the flags (ENTRY_*)
    int field_4;                        // the offset in the file (0 for a file of its own)
    int field_8;                        // the size (-1: all of a file of its own)
    Type_006fe590 field_c;              // the name (ENTRY_NAME), or empty
    int field_10;                       // the value (ENTRY_VALUE), or 0
    Class_0073d0c8 *field_14;           // the id (ENTRY_ID), a reference held, or 0
    int field_18;                       // the file holding it, in the index's (+0x38)

    __forceinline void init()
    {
        field_c.field_0 = 0;
        field_c.init();
        field_14 = 0;
    }
    __forceinline void release()
    {
        if (field_14)
            field_14->less();
        field_c.release();
    }

    // The id set to a new one, whose reference it takes over (the old let
    // go of out of line)
    __forceinline void set_id(Class_0073d0c8 *id)
    {
        if (field_14)
            field_14->FUN_00462c20();
        field_14 = id;
    }

    // The assignment (0x6f6890 inline)
    __forceinline void assign(const Type_006f67d0 *other)
    {
        field_0 = other->field_0;
        field_4 = other->field_4;
        field_8 = other->field_8;
        field_c.release();
        field_c.field_0 = other->field_c.field_0;
        field_c.field_0->field_0++;
        field_10 = other->field_10;
        field_18 = other->field_18;
        if (Class_0073d0c8 *id = other->field_14) {
            Class_0073d0c8 *old = field_14;
            field_14 = id;
            id->more();
            if (old)
                old->FUN_00462c20();
        } else {
            if (field_14)
                field_14->FUN_00462c20();
            field_14 = 0;
        }
    }

    // The copy constructor's body, inline (0x6f67f0): a reference to the
    // other's name and id
    __forceinline void copy(const Type_006f67d0 *other)
    {
        init();
        field_0 = other->field_0;
        field_4 = other->field_4;
        field_8 = other->field_8;
        field_c.release();
        field_c.field_0 = other->field_c.field_0;
        field_c.field_0->field_0++;
        field_10 = other->field_10;
        field_18 = other->field_18;
        if (Class_0073d0c8 *id = other->field_14) {
            Class_0073d0c8 *old = field_14;
            field_14 = id;
            id->more();
            if (old && --old->field_4 == 0)
                old->FUN_006ffca0(1);
        }
    }

    Type_006f67d0 *FUN_006f67d0();      // the constructor, out of line
    Type_006f67d0 *FUN_006f67f0(const Type_006f67d0 *other);    // the copy constructor
    Type_006f67d0 *FUN_006f6890(const Type_006f67d0 *other);    // assignment
    void FUN_00408670();                // the destructor, out of line
    Type_006f67d0 *FUN_006fe2c0(unsigned flags);        // the deleting one
};

// --- the names --------------------------------------------------------------

// An entry of the names (0x28 bytes)
struct Type_0073d10c {
    Type_0073d10c *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    Type_006fe590 field_8;              // the key: the name
    Type_006f67d0 field_c;              // what the index holds for it
};

// The names (the shape of MFC's CMap: keys compared as text with case
// ignored, 0x6ffde0's hash)
class Class_0073d10c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d10c *FUN_006fdcb0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_8 = 17;
        field_c = 0;
        field_10 = 0;
        field_14 = 0;
        field_18 = 10;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline Type_0073d10c *find(const char *key)
    {
        unsigned hash = FUN_006ffde0(key) % field_8;
        if (!field_4)
            return 0;
        for (Type_0073d10c *entry = field_4[hash]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &key))
                return entry;
        return 0;
    }

    // Whether the key is there, its value copied out (MFC's Lookup)
    __forceinline bool lookup(const char *key, Type_006f67d0 *value)
    {
        Type_0073d10c *entry = find(key);
        if (!entry)
            return false;
        value->FUN_006f6890(&entry->field_c);
        return true;
    }

    // The buckets made anew, empty (MFC's InitHashTable)
    __forceinline void init_table(unsigned size)
    {
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_4 = (Type_0073d10c **)FUN_006f32e0(size * sizeof(Type_0073d10c *));
        memset(field_4, 0, size * sizeof(Type_0073d10c *));
        field_8 = size;
    }

    // An entry let go of: its value and key, onto the free list
    __forceinline void free_entry(Type_0073d10c *entry)
    {
        entry->field_c.release();
        entry->field_c.field_c.field_0 = 0;
        FUN_006ffd10(&entry->field_8, 1);
        entry->field_0 = field_10;
        field_10 = entry;
        if (--field_c == 0)
            remove_all();
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    __forceinline void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Type_0073d10c *entry = field_4[i]; entry; entry = entry->field_0) {
                    entry->field_c.release();
                    entry->field_c.field_c.field_0 = 0;
                    FUN_006ffd10(&entry->field_8, 1);
                }
            FUN_0071e2bc(field_4);
        }
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }

    // The key's entry taken out (MFC's RemoveKey)
    __forceinline void remove(const char *key)
    {
        if (!field_4)
            return;
        Type_0073d10c **previous = &field_4[FUN_006ffde0(key) % field_8];
        for (Type_0073d10c *entry = *previous; entry; entry = entry->field_0) {
            if (FUN_006ffdb0(&entry->field_8, &key)) {
                *previous = entry->field_0;
                free_entry(entry);
                return;
            }
            previous = &entry->field_0;
        }
    }

    // The next entry from position (0: the first), or 0 after the last
    // (MFC's GetNextAssoc: the position is the entry after it)
    __forceinline Type_0073d10c *next(Type_0073d10c **position)
    {
        Type_0073d10c *entry = *position;
        if (entry == (Type_0073d10c *)-1) {
            for (unsigned i = 0; i < field_8; i++)
                if ((entry = field_4[i]) != 0)
                    break;
        }
        Type_0073d10c *following = entry->field_0;
        if (!following) {
            for (unsigned i = entry->field_4 + 1; i < field_8; i++)
                if ((following = field_4[i]) != 0)
                    break;
        }
        *position = following;
        return entry;
    }

    // A new entry, its key and value made empty (MFC's NewAssoc)
    Type_0073d10c *LS_00715420();

    // The key set to the value, which is the callee's (MFC's SetAt, the
    // value by value)
    __forceinline void set(const char *key, Type_006f67d0 *value, bool called = false)
    {
        unsigned hash = FUN_006ffde0(key) % field_8;
        Type_0073d10c *entry = 0;
        if (field_4) {
            for (entry = field_4[hash]; entry; entry = entry->field_0)
                if (FUN_006ffdb0(&entry->field_8, &key))
                    break;
        }
        if (!entry) {
            if (!field_4)
                init_table(field_8);
            entry = LS_00715420();
            entry->field_4 = hash;
            entry->field_8.assign(key);
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        if (called)                     // (the assignment not inline)
            entry->field_c.FUN_006f6890(value);
        else
            entry->field_c.assign(value);
        value->FUN_00408670();
    }

    Type_0073d10c **field_4;            // the buckets
    unsigned field_8;                   // how many: 503 once built
    int field_c;                        // the entries
    Type_0073d10c *field_10;            // the free entries
    Type_006ffe20 *field_14;            // the blocks
    int field_18;                       // entries to a block: 10
};

// --- the ids ----------------------------------------------------------------

// An entry of the ids (0x1c bytes)
struct Type_0073d0fc {
    Type_0073d0fc *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    GUID field_8;                       // the key: an id
    Type_006fe590 field_18;             // the name that has it
};

// The ids, each to the name that has it (the shape of MFC's CMap, 0x700500's
// hash)
class Class_0073d0fc {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d0fc *FUN_006fdd90(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_8 = 17;
        field_c = 0;
        field_10 = 0;
        field_14 = 0;
        field_18 = 10;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline Type_0073d0fc *find(GUID key)
    {
        unsigned hash = FUN_00700500(key) % field_8;
        if (!field_4)
            return 0;
        for (Type_0073d0fc *entry = field_4[hash]; entry; entry = entry->field_0)
            if (!memcmp(&entry->field_8, &key, sizeof key))
                return entry;
        return 0;
    }

    __forceinline void init_table(unsigned size)
    {
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_4 = (Type_0073d0fc **)FUN_006f32e0(size * sizeof(Type_0073d0fc *));
        memset(field_4, 0, size * sizeof(Type_0073d0fc *));
        field_8 = size;
    }

    // The key's name, made if it isn't there (MFC's operator [])
    __forceinline Type_006fe590 *at(const GUID &id)
    {
        GUID key = id;
        unsigned hash = FUN_00700500(key) % field_8;
        Type_0073d0fc *entry = 0;
        if (field_4) {
            for (entry = field_4[hash]; entry; entry = entry->field_0)
                if (!memcmp(&entry->field_8, &key, sizeof key))
                    break;
        }
        if (!entry) {
            if (!field_4)
                init_table(field_8);
            entry = FUN_006fe250();
            entry->field_4 = hash;
            entry->field_8 = key;
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        return &entry->field_18;
    }

    __forceinline void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Type_0073d0fc *entry = field_4[i]; entry; entry = entry->field_0)
                    FUN_006ffd10(&entry->field_18, 1);
            FUN_0071e2bc(field_4);
        }
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }

    // The key's entry taken out (MFC's RemoveKey)
    __forceinline void remove(const GUID &id)
    {
        GUID key = id;
        if (!field_4)
            return;
        Type_0073d0fc **previous = &field_4[FUN_00700500(key) % field_8];
        for (Type_0073d0fc *entry = *previous; entry; entry = entry->field_0) {
            if (!memcmp(&entry->field_8, &key, sizeof key)) {
                *previous = entry->field_0;
                FUN_006ffd10(&entry->field_18, 1);
                entry->field_0 = field_10;
                field_10 = entry;
                if (--field_c == 0)
                    remove_all();
                return;
            }
            previous = &entry->field_0;
        }
    }

    int FUN_006fdb10(GUID id, Type_006fe590 *name);     // whether an id is there, its name shared
                                        // (MFC's Lookup)
    Type_0073d0fc *FUN_006fe250();      // a new entry, its name empty (MFC's NewAssoc)

    Type_0073d0fc **field_4;            // the buckets
    unsigned field_8;                   // how many: 199 once built
    int field_c;                        // the entries
    Type_0073d0fc *field_10;            // the free entries
    Type_006ffe20 *field_14;            // the blocks
    int field_18;                       // entries to a block: 10
};

// --- the files --------------------------------------------------------------

// A file that holds names (0x10 bytes): an archive, or a file on its own
struct Type_0073d0ec {
    Type_006fe590 field_0;              // its full path; an archive held elsewhere's
                                        // name (ENTRY_ELSEWHERE), or ">" and an id
    int field_4;                        // the stamp's alignment, copied with it
    unsigned __int64 field_8;           // the stamp: the directory's for an archive, the
                                        // last-write time for a file (a FILETIME)

    Type_0073d0ec *FUN_006f7790(const Type_0073d0ec *other);    // the copy constructor
    Type_0073d0ec *LS_007153b0(const Type_0073d0ec *other);     // the assignment
};

// The files (the shape of MFC's CArray)
class Class_0073d0ec {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d0ec *FUN_006fde20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_c = 0;
        field_8 = 0;
        field_10 = 0;
    }

    // The file's index, by its path with case ignored (_stricmp), or the
    // count when it isn't there
    __forceinline int find(const char *path)
    {
        int i = 0;
        for (; i < field_8; i++)
            if (!_stricmp(field_4[i].field_0.field_0->field_c, path))
                break;
        return i;
    }

    // The last one taken out (MFC's RemoveAt)
    __forceinline void remove_last()
    {
        int index = field_8 - 1;
        int move = field_8 - (index + 1);
        for (int n = 1; n--; ) {
            field_4[index].field_0.release();
            field_4[index].field_0.field_0 = 0;
        }
        if (move)
            FUN_0071eb10(&field_4[index], &field_4[index + 1], move * sizeof(Type_0073d0ec));
        field_8--;
    }

    typedef Type_0073d0ec Element;
    void LS_00715520(int size, int step, int free);     // MFC's SetSize

    // One added at the end, which is the callee's (MFC's Add)
    __forceinline void add(Type_0073d0ec *file)
    {
        int index = field_8;
        if (index >= field_8)
            LS_00715520(index + 1, -1, 1);
        field_4[index].LS_007153b0(file);
        file->field_0.release();
        file->field_0.field_0 = 0;
    }

    Type_0073d0ec *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// The searches under way (the shape of MFC's CArray; 0x6fcd00)
class Class_0073d0dc {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d0dc *FUN_006fdea0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_c = 0;
        field_8 = 0;
        field_10 = 0;
    }

    // The next name's entry: -1 before the first, 0 after the last, and
    enum { FIRST = -1, CLOSED = -2 };   // CLOSED in a place that's free

    struct Element {
        Type_006fe590 field_0;          // the pattern
        int field_4;                    // where it is: an entry of the names (MFC's POSITION)
    } *field_4;                         // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// The array at +0x64 (the shape of MFC's CArray), of elements with no
// destructor, which no code of the game's adds; only made and destroyed
class Class_0073d0cc {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d0cc *FUN_006fdf20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_c = 0;
        field_8 = 0;
        field_10 = 0;
    }

    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// An array of strings (the shape of MFC's CStringArray; vtable 0x72b690):
// the reader's list of names to take out
class Class_0072b690 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0072b690 *FUN_00520900(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_8 = 0;
        field_c = 0;
        field_10 = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_006ffd10(field_4, field_8);
            FUN_0071e2bc(field_4);
        }
    }

    // The size; grow, unless -1, the step it grows by; release: all given
    // back when the size is 0 (out of line, shared with the other string
    // arrays)
    void FUN_004095a0(int size, int grow, int release);
    __forceinline void add(const char *text)    // MFC's Add, of a string made of the text
    {
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].assign(text);
    }

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

__forceinline void Class_0073d17c::destruct()
{
    set_vftable(this, &Class_0072b690::vftable);
    if (field_4) {
        FUN_006ffd10(field_4, field_8);
        FUN_0071e2bc(field_4);
    }
}

// --- the index --------------------------------------------------------------

// The index (0x78 bytes)
class Type_006f6940 {
public:
    // Built (the constructor): name, the program's own entry, with title,
    // id (as text) and value, held by the executable; the data directory
    // from the registry value data_value under key, and every file the
    // search list in its value search_value finds (docs/FORMATS.md)
    Type_006f6940 *FUN_006f6940(const char *name, const char *title, const char *id,
                                int value, const char *key, const char *search_value,
                                const char *data_value);

    // The file holding a name (an archive, or the file itself) and where in
    // it, or 0. A name held in another archive is looked up by the
    // archive's name; one held under an id, through the ids.
    const char *FUN_006f7530(const char *name, Type_006f67d0 *entry);

    // The name held under an id, into out; and what 0x6f77c0 finds for a
    // name: 64 bits, 0 when there's none
    Type_006fe590 *FUN_006f7a70(Type_006fe590 *out, const GUID *id);
    __int64 FUN_006f77c0(const char *name);
    // A search for the names matching a pattern: its number, or less than 0
    // if none does, with the first in out; the next, 0 if there was one; and
    // its end
    int FUN_006fcd00(const char *pattern, Type_006fe590 *out);
    int FUN_006fd0b0(int search, Type_006fe590 *out);
    int FUN_006fd2d0(int search);
    // A name no file has yet: the pattern with a number for its "?"s, one
    // more than the highest there is, into out
    Type_006fe590 *FUN_006fd3c0(Type_006fe590 *out, const char *pattern);
    // The name that is all of the file of name (an archive's own), or "". The
    // file is looked up in the one index there is, the name in this one.
    Type_006fe590 *FUN_006f7ba0(Type_006fe590 *out, const char *name);
    void FUN_006f7300();                // the destructor
    // Told of a device's coming or going (src/window.cpp); does nothing: 1,
    // the same code as other functions'
    int FUN_00488420(int event, int data);

    // The files matching pattern under directory, each added (0x6f8570):
    // "*", "?" and ">", which matches any path, across directories
    void FUN_006f7e70(const char *directory, const char *pattern);
    // The search in one directory: each entry matching name (">" in it is
    // "*"), followed by rest (0x6f7e70 again)
    void FUN_006f8120(const char *directory, const char *prefix, const char *name,
                      const char *rest);

    // Whether name matches pattern: "?" any character but a separator, "*"
    // any run within a directory, ">" any run across them; case ignored,
    // apart from the character after a ">"
    int FUN_006f8320(const char *name, const char *pattern);

    // A file of the directory added: an archive's members, or the file
    void FUN_006f8570(const char *directory, const char *name);

    // A name and everything it holds taken out
    void FUN_006fc3d0(const char *name);

    Class_0073d10c field_0;             // the names
    Class_0073d0fc field_1c;            // the ids
    Class_0073d0ec field_38;            // the files that hold them
    Class_0073d0dc field_4c;
    Type_006fe590 field_60;             // the data directory, which files are written to,
                                        // with a "\\" after it
    Class_0073d0cc field_64;
};
extern "C" Type_006f6940 DAT_00759f58;

// The index's data directory (DAT_00759f58's field_60)
extern "C" Type_006fe590 DAT_00759fb8;

// The path of the file a name is, or empty: also when an archive holds it
extern "C" Type_006fe590 *__stdcall FUN_006f5fb0(Type_006fe590 *out, const char *name);
// A name's file deleted, if it's one of its own, and the name taken out of
// the index; 0 if there's no such name
extern "C" int __stdcall FUN_006f6150(const char *name);
// A name formatted: the directory, a "\\" and the name, or the one that
// isn't empty
extern "C" Type_006fe590 *__stdcall FUN_006f5e50(Type_006fe590 *out, const char *directory,
                                                 const char *name, va_list arguments);
// The same with the arguments themselves (src/statistics.cpp)
extern "C" Type_006fe590 *__cdecl FUN_0051b160(Type_006fe590 *out, const char *directory,
                                               const char *name, ...);
// The stream opened for reading by such a name, formatted
class Class_0073d0b4;
extern "C" int __cdecl FUN_006f5980(Class_0073d0b4 *stream, const char *directory,
                                    const char *name, ...);

// A GUID as text, lowercase, 8-4-4-4-12 digits (into out)
extern "C" Type_006fe590 *__stdcall FUN_006fcb80(Type_006fe590 *out, const GUID *id);
// Text as a GUID, or the null GUID
extern "C" GUID __stdcall FUN_006fcc20(const char *text);

// The null GUID
extern "C" const GUID DAT_0073ded8;

#endif
