// The game's index of the names in its archives and data directory
// (docs/FORMATS.md, "The index"): one object, g_index, built by
// NameIndex::construct at start-up. Every file the search finds is added to it by
// NameIndex::add_file, an archive's members as names of their own; NameIndex::find_file looks a
// name up for the streams (src/stream.h, IndexedFile).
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
class ArchiveId : public Counted {
public:
    static const Vftable vftable;

    // The constructor, inline: the base's out of line (0x6ffc90)
    __forceinline void construct(const GUID &id)
    {
        Counted::construct();
        set_vftable(this, &vftable);
        this->id = id;
    }
    ArchiveId *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 0)
    GUID *FUN_006fc3c0();               // the id (out of line)

    GUID id;                            // the id (docs/FORMATS.md, ".wd")
};

// The null id, which an entry's reference is set to when it's let go of
// (a constant of the reference's class, 0)
static ArchiveId *const g_null_archive_id = 0;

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

// An archive's header value (value): "WD", 0, 2
#define VALUE_ARCHIVE 0x2004457

// What the index holds for a name (0x1c bytes): where its data is, and the
// header's or directory entry's fields. Constructor inline, construct out
// of line; copy constructor 0x6f67f0, assignment assign_called, destructor
// 0x408670 (0x6fe2c0 deleting): all out of line, and inline elsewhere.
struct IndexRecord {
    BYTE entry_flags;                   // the flags (ENTRY_*)
    int offset;                         // the offset in the file (0 for a file of its own)
    int size;                           // the size (-1: all of a file of its own)
    ByteText entry_name;                // the name (ENTRY_NAME), or empty
    int value;                          // the value (ENTRY_VALUE), or 0
    ArchiveId *archive_id;              // the id (ENTRY_ID), a reference held, or 0
    int file_index;                     // the file holding it, in the index's (+0x38)

    __forceinline void init()
    {
        entry_name.buffer = 0;
        entry_name.init();
        archive_id = 0;
    }
    __forceinline void release()
    {
        if (archive_id)
            archive_id->less();
        entry_name.release();
    }

    // The id set to a new one, whose reference it takes over (the old let
    // go of out of line)
    __forceinline void set_id(ArchiveId *id)
    {
        if (archive_id)
            archive_id->release_reference();
        archive_id = id;
    }

    // The assignment (assign_called inline)
    __forceinline void assign(const IndexRecord *other)
    {
        entry_flags = other->entry_flags;
        offset = other->offset;
        size = other->size;
        entry_name.release();
        entry_name.buffer = other->entry_name.buffer;
        entry_name.buffer->references++;
        value = other->value;
        file_index = other->file_index;
        if (ArchiveId *id = other->archive_id) {
            ArchiveId *old = archive_id;
            archive_id = id;
            id->more();
            if (old)
                old->release_reference();
        } else {
            if (archive_id)
                archive_id->release_reference();
            archive_id = 0;
        }
    }

    // The copy constructor's body, inline (copy_construct): a reference to the
    // other's name and id
    __forceinline void copy(const IndexRecord *other)
    {
        init();
        entry_flags = other->entry_flags;
        offset = other->offset;
        size = other->size;
        entry_name.release();
        entry_name.buffer = other->entry_name.buffer;
        entry_name.buffer->references++;
        value = other->value;
        file_index = other->file_index;
        if (ArchiveId *id = other->archive_id) {
            ArchiveId *old = archive_id;
            archive_id = id;
            id->more();
            if (old && --old->references == 0)
                old->deleting_destructor(1);
        }
    }

    IndexRecord *construct();           // the constructor, out of line
    IndexRecord *copy_construct(const IndexRecord *other);      // the copy constructor
    IndexRecord *assign_called(const IndexRecord *other);       // assignment
    void destruct();                    // the destructor, out of line
    IndexRecord *FUN_006fe2c0(unsigned flags);          // the deleting one
};

// --- the names --------------------------------------------------------------

// An entry of the names (0x28 bytes)
struct NameEntry {
    NameEntry *next;                    // the next in its bucket, or in the free list
    unsigned hash;                      // its hash
    ByteText name;                      // the key: the name
    IndexRecord record;                 // what the index holds for it
};

// The names (the shape of MFC's CMap: keys compared as text with case
// ignored, hash_ignoring_case's hash)
class NameTable {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual NameTable *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        buckets = 0;
        bucket_count = 17;
        count = 0;
        free_entries = 0;
        blocks = 0;
        block_size = 10;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline NameEntry *find(const char *key)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        if (!buckets)
            return 0;
        for (NameEntry *entry = buckets[hash]; entry; entry = entry->next)
            if (is_same_text(&entry->name, &key))
                return entry;
        return 0;
    }

    // Whether the key is there, its value copied out (MFC's Lookup)
    __forceinline bool lookup(const char *key, IndexRecord *value)
    {
        NameEntry *entry = find(key);
        if (!entry)
            return false;
        value->assign_called(&entry->record);
        return true;
    }

    // The buckets made anew, empty (MFC's InitHashTable)
    __forceinline void init_table(unsigned size)
    {
        if (buckets) {
            deallocate(buckets);
            buckets = 0;
        }
        buckets = (NameEntry **)allocate_cleared(size * sizeof(NameEntry *));
        memset(buckets, 0, size * sizeof(NameEntry *));
        bucket_count = size;
    }

    // An entry let go of: its value and key, onto the free list
    __forceinline void free_entry(NameEntry *entry)
    {
        entry->record.release();
        entry->record.entry_name.buffer = 0;
        destruct_strings(&entry->name, 1);
        entry->next = free_entries;
        free_entries = entry;
        if (--count == 0)
            remove_all();
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    __forceinline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (NameEntry *entry = buckets[i]; entry; entry = entry->next) {
                    entry->record.release();
                    entry->record.entry_name.buffer = 0;
                    destruct_strings(&entry->name, 1);
                }
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    // The key's entry taken out (MFC's RemoveKey)
    __forceinline void remove(const char *key)
    {
        if (!buckets)
            return;
        NameEntry **previous = &buckets[hash_ignoring_case(key) % bucket_count];
        for (NameEntry *entry = *previous; entry; entry = entry->next) {
            if (is_same_text(&entry->name, &key)) {
                *previous = entry->next;
                free_entry(entry);
                return;
            }
            previous = &entry->next;
        }
    }

    // The next entry from position (0: the first), or 0 after the last
    // (MFC's GetNextAssoc: the position is the entry after it)
    __forceinline NameEntry *next(NameEntry **position)
    {
        NameEntry *entry = *position;
        if (entry == (NameEntry *)-1) {
            for (unsigned i = 0; i < bucket_count; i++)
                if ((entry = buckets[i]) != 0)
                    break;
        }
        NameEntry *following = entry->next;
        if (!following) {
            for (unsigned i = entry->hash + 1; i < bucket_count; i++)
                if ((following = buckets[i]) != 0)
                    break;
        }
        *position = following;
        return entry;
    }

    // A new entry, its key and value made empty (MFC's NewAssoc)
    NameEntry *new_entry();

    // The key set to the value, which is the callee's (MFC's SetAt, the
    // value by value)
    __forceinline void set(const char *key, IndexRecord *value, bool called = false)
    {
        unsigned hash = hash_ignoring_case(key) % bucket_count;
        NameEntry *entry = 0;
        if (buckets) {
            for (entry = buckets[hash]; entry; entry = entry->next)
                if (is_same_text(&entry->name, &key))
                    break;
        }
        if (!entry) {
            if (!buckets)
                init_table(bucket_count);
            entry = new_entry();
            entry->hash = hash;
            entry->name.assign(key);
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        if (called)                     // (the assignment not inline)
            entry->record.assign_called(value);
        else
            entry->record.assign(value);
        value->destruct();
    }

    NameEntry **buckets;                // the buckets
    unsigned bucket_count;              // how many: 503 once built
    int count;                          // the entries
    NameEntry *free_entries;            // the free entries
    BlockLink *blocks;                  // the blocks
    int block_size;                     // entries to a block: 10
};

// --- the ids ----------------------------------------------------------------

// An entry of the ids (0x1c bytes)
struct IdEntry {
    IdEntry *next;                      // the next in its bucket, or in the free list
    unsigned hash;                      // its hash
    GUID id;                            // the key: an id
    ByteText name;                      // the name that has it
};

// The ids, each to the name that has it (the shape of MFC's CMap, hash_guid's
// hash)
class IdTable {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual IdTable *deleting_destructor(unsigned flags);         // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        buckets = 0;
        bucket_count = 17;
        count = 0;
        free_entries = 0;
        blocks = 0;
        block_size = 10;
    }

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline IdEntry *find(GUID key)
    {
        unsigned hash = hash_guid(key) % bucket_count;
        if (!buckets)
            return 0;
        for (IdEntry *entry = buckets[hash]; entry; entry = entry->next)
            if (!memcmp(&entry->id, &key, sizeof key))
                return entry;
        return 0;
    }

    __forceinline void init_table(unsigned size)
    {
        if (buckets) {
            deallocate(buckets);
            buckets = 0;
        }
        buckets = (IdEntry **)allocate_cleared(size * sizeof(IdEntry *));
        memset(buckets, 0, size * sizeof(IdEntry *));
        bucket_count = size;
    }

    // The key's name, made if it isn't there (MFC's operator [])
    __forceinline ByteText *at(const GUID &id)
    {
        GUID key = id;
        unsigned hash = hash_guid(key) % bucket_count;
        IdEntry *entry = 0;
        if (buckets) {
            for (entry = buckets[hash]; entry; entry = entry->next)
                if (!memcmp(&entry->id, &key, sizeof key))
                    break;
        }
        if (!entry) {
            if (!buckets)
                init_table(bucket_count);
            entry = new_entry();
            entry->hash = hash;
            entry->id = key;
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return &entry->name;
    }

    __forceinline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (IdEntry *entry = buckets[i]; entry; entry = entry->next)
                    destruct_strings(&entry->name, 1);
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    // The key's entry taken out (MFC's RemoveKey)
    __forceinline void remove(const GUID &id)
    {
        GUID key = id;
        if (!buckets)
            return;
        IdEntry **previous = &buckets[hash_guid(key) % bucket_count];
        for (IdEntry *entry = *previous; entry; entry = entry->next) {
            if (!memcmp(&entry->id, &key, sizeof key)) {
                *previous = entry->next;
                destruct_strings(&entry->name, 1);
                entry->next = free_entries;
                free_entries = entry;
                if (--count == 0)
                    remove_all();
                return;
            }
            previous = &entry->next;
        }
    }

    int look_up(GUID id, ByteText *name);               // whether an id is there, its name shared
                                        // (MFC's Lookup)
    IdEntry *new_entry();               // a new entry, its name empty (MFC's NewAssoc)

    IdEntry **buckets;                  // the buckets
    unsigned bucket_count;              // how many: 199 once built
    int count;                          // the entries
    IdEntry *free_entries;              // the free entries
    BlockLink *blocks;                  // the blocks
    int block_size;                     // entries to a block: 10
};

// --- the files --------------------------------------------------------------

// A file that holds names (0x10 bytes): an archive, or a file on its own
struct NameFile {
    ByteText path;                      // its full path; an archive held elsewhere's
                                        // name (ENTRY_ELSEWHERE), or ">" and an id
    int alignment;                      // the stamp's alignment, copied with it
    unsigned __int64 stamp;             // the stamp: the directory's for an archive, the
                                        // last-write time for a file (a FILETIME)

    NameFile *copy_construct(const NameFile *other);            // the copy constructor
    NameFile *assign(const NameFile *other);                    // the assignment
};

// The files (the shape of MFC's CArray)
class NameFileArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual NameFileArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        room = 0;
        count = 0;
        grow_by = 0;
    }

    // The file's index, by its path with case ignored (_stricmp), or the
    // count when it isn't there
    __forceinline int find(const char *path)
    {
        int i = 0;
        for (; i < count; i++)
            if (!_stricmp(elements[i].path.buffer->text, path))
                break;
        return i;
    }

    // The last one taken out (MFC's RemoveAt)
    __forceinline void remove_last()
    {
        int index = count - 1;
        int move = count - (index + 1);
        for (int n = 1; n--; ) {
            elements[index].path.release();
            elements[index].path.buffer = 0;
        }
        if (move)
            move_bytes(&elements[index], &elements[index + 1], move * sizeof(NameFile));
        count--;
    }

    typedef NameFile Element;
    void set_size(int size, int step, int free);        // MFC's SetSize

    // One added at the end, which is the callee's (MFC's Add)
    __forceinline void add(NameFile *file)
    {
        int index = count;
        if (index >= count)
            set_size(index + 1, -1, 1);
        elements[index].assign(file);
        file->path.release();
        file->path.buffer = 0;
    }

    NameFile *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// The searches under way (the shape of MFC's CArray; NameIndex::find_first)
class FileSearchArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual FileSearchArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        room = 0;
        count = 0;
        grow_by = 0;
    }

    // The next name's entry: -1 before the first, 0 after the last, and
    enum { FIRST = -1, CLOSED = -2 };   // CLOSED in a place that's free

    struct Element {
        ByteText pattern;               // the pattern
        INT_PTR position;               // where it is: an entry of the names (MFC's POSITION)
    } *elements;                        // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// The array at +0x64 (the shape of MFC's CArray), of elements with no
// destructor, which no code of the game's adds; only made and destroyed
class Class_0073d0cc {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Class_0073d0cc *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        room = 0;
        count = 0;
        grow_by = 0;
    }

    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// An array of strings (the shape of MFC's CStringArray; vtable 0x72b690):
// the reader's list of names to take out
class ByteTextList {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual ByteTextList *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        count = 0;
        room = 0;
        grow_by = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_strings(elements, count);
            deallocate(elements);
        }
    }

    // The size; grow, unless -1, the step it grows by; release: all given
    // back when the size is 0 (out of line, shared with the other string
    // arrays)
    void set_size(int size, int grow, int release);
    __forceinline void add(const char *text)    // MFC's Add, of a string made of the text
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index].assign(text);
    }

    ByteText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

__forceinline void ByteTextArray::destruct()
{
    set_vftable(this, &ByteTextList::vftable);
    if (elements) {
        destruct_strings(elements, count);
        deallocate(elements);
    }
}

// --- the index --------------------------------------------------------------

// The index (0x78 bytes)
class NameIndex {
public:
    // Built (the constructor): name, the program's own entry, with title,
    // id (as text) and value, held by the executable; the data directory
    // from the registry value data_value under key, and every file the
    // search list in its value search_value finds (docs/FORMATS.md)
    void destruct();                    // the destructor
    NameIndex *construct(const char *name, const char *title, const char *id,
                         int value, const char *key, const char *search_value,
                         const char *data_value);

    // The file holding a name (an archive, or the file itself) and where in
    // it, or 0. A name held in another archive is looked up by the
    // archive's name; one held under an id, through the ids.
    const char *find_file(const char *name, IndexRecord *entry);

    // The name held under an id, into out; and what stamp_of finds for a
    // name: 64 bits, 0 when there's none
    ByteText *name_of_id(ByteText *out, const GUID *id);
    __int64 stamp_of(const char *name);
    // A search for the names matching a pattern: its number, or less than 0
    // if none does, with the first in out; the next, 0 if there was one; and
    // its end
    int find_first(const char *pattern, ByteText *out);
    int find_next(int search, ByteText *out);
    int find_close(int search);
    // A name no file has yet: the pattern with a number for its "?"s, one
    // more than the highest there is, into out
    ByteText *next_numbered_name(ByteText *out, const char *pattern);
    // The name that is all of the file of name (an archive's own), or "". The
    // file is looked up in the one index there is, the name in this one.
    ByteText *name_of_file(ByteText *out, const char *name);
    // Told of a device's coming or going (src/window.cpp); does nothing: 1,
    // the same code as other functions'
    int device_changed(int event, int data);

    // The files matching pattern under directory, each added (add_file):
    // "*", "?" and ">", which matches any path, across directories
    void add_matching_files(const char *directory, const char *pattern);
    // The search in one directory: each entry matching name (">" in it is
    // "*"), followed by rest (add_matching_files again)
    void add_matching_in_directory(const char *directory, const char *prefix, const char *name,
                                   const char *rest);

    // Whether name matches pattern: "?" any character but a separator, "*"
    // any run within a directory, ">" any run across them; case ignored,
    // apart from the character after a ">"
    int matches(const char *name, const char *pattern);

    // A file of the directory added: an archive's members, or the file
    void add_file(const char *directory, const char *name);

    // A name and everything it holds taken out
    void remove_file(const char *name);

    NameTable names;                    // the names
    IdTable ids;                        // the ids
    NameFileArray files;                // the files that hold them
    FileSearchArray searches;
    ByteText data_directory;            // the data directory, which files are written to,
                                        // with a "\\" after it
    Class_0073d0cc field_64;
};
extern "C" NameIndex g_index;

// The index's data directory (g_index's field_60)
extern "C" ByteText g_data_directory;

// The path of the file a name is, or empty: also when an archive holds it
extern "C" ByteText *__stdcall find_file_path(ByteText *out, const char *name);
// A name's file deleted, if it's one of its own, and the name taken out of
// the index; 0 if there's no such name
extern "C" int __stdcall delete_file_called(const char *name);
// A name formatted: the directory, a "\\" and the name, or the one that
// isn't empty
extern "C" ByteText *__stdcall join_path(ByteText *out, const char *directory,
                                         const char *name, va_list arguments);
// The same with the arguments themselves (src/statistics.cpp)
extern "C" ByteText *__cdecl join_path_called(ByteText *out, const char *directory,
                                              const char *name, ...);
// The stream opened for reading by such a name, formatted
class IndexedFile;
extern "C" int __cdecl FUN_006f5980(IndexedFile *stream, const char *directory,
                                    const char *name, ...);

// A GUID as text, lowercase, 8-4-4-4-12 digits (into out)
extern "C" ByteText *__stdcall guid_to_text(ByteText *out, const GUID *id);
// Text as a GUID, or the null GUID
extern "C" GUID __stdcall text_to_guid(const char *text);

// The null GUID
extern "C" const GUID g_no_guid;

#endif
