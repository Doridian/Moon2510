// The texts by key (docs/FORMATS.md, "The language table"): the files that
// hold them read into one map at the start, in the order of their names, a
// key without a text given itself. The texts are UTF-16; the files
// hold them so too, from version 2 on.
#include <stdlib.h>
#include <windows.h>
#include <string.h>
#include "collection.h"
#include "script.h"
#include "index.h"
#include "serial.h"
#include "stream.h"
#include "string.h"
#include "../port/runtime/filefaults.h"

// --- the map -------------------------------------------------------------------

// An entry (0x10 bytes)
struct LanguageEntry {
    LanguageEntry *next;                // the next in its bucket, or in the free list
    unsigned hash;                      // its hash
    ByteText key;                       // the key
    WideText text;                      // the text
};

// The texts (the shape of MFC's CMap: keys compared with case ignored)
class LanguageTable {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual LanguageTable *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    LanguageEntry *new_entry();         // a new entry (MFC's NewAssoc)

    // The key's entry, or 0 (MFC's GetAssocAt)
    inline LanguageEntry *find(const char *key, unsigned &hash)
    {
        hash = hash_ignoring_case(key) % bucket_count;
        if (!buckets)
            return 0;
        for (LanguageEntry *entry = buckets[hash]; entry; entry = entry->next)
            if (is_same_text(&entry->key, &key))
                return entry;
        return 0;
    }

    // Whether the key is there, its text shared (MFC's Lookup)
    inline int lookup(const char *key, WideText *text)
    {
        unsigned hash;
        LanguageEntry *entry = find(key, hash);
        if (!entry)
            return 0;
        text->ref(&entry->text);
        return 1;
    }

    // The key's text, made if it isn't there (MFC's operator [])
    inline WideText &at(const char *key)
    {
        unsigned hash;
        LanguageEntry *entry = find(key, hash);
        if (!entry) {
            if (!buckets) {
                unsigned size = bucket_count;
                buckets = (LanguageEntry **)allocate_cleared(size * sizeof(LanguageEntry *));
                memset(buckets, 0, size * sizeof(LanguageEntry *));
                bucket_count = size;
            }
            entry = new_entry();
            entry->hash = hash;
            entry->key.assign(key);
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->text;
    }

    LanguageEntry **buckets;            // the buckets
    unsigned bucket_count;              // how many
    int count;                          // the entries
    LanguageEntry *free_entries;        // the free entries
    BlockLink *blocks;                  // the blocks
    int block_size;                     // entries to a block
};

extern "C" LanguageTable g_texts_by_key;

// Made as the program starts, and its end left with atexit
extern "C" BYTE g_texts_by_key_gone;        // that it's over
extern "C" void destruct_texts_by_key()
{
    if (g_texts_by_key_gone & 1)
        return;
    g_texts_by_key_gone |= 1;
    set_vftable(&g_texts_by_key, &LanguageTable::vftable);
    if (g_texts_by_key.buckets) {
        for (unsigned i = 0; i < g_texts_by_key.bucket_count; i++) {
            for (LanguageEntry *entry = g_texts_by_key.buckets[i]; entry; entry = entry->next) {
                destruct_strings((ByteText *)&entry->text, 1);
                destruct_strings(&entry->key, 1);
            }
        }
        deallocate(g_texts_by_key.buckets);
    }
    g_texts_by_key.buckets = 0;
    g_texts_by_key.count = 0;
    g_texts_by_key.free_entries = 0;
    g_texts_by_key.blocks->free_chain();
    g_texts_by_key.blocks = 0;
    set_vftable(&g_texts_by_key, &ArrayRoot::vftable);
}
extern "C" void make_texts_by_key()
{
    set_vftable(&g_texts_by_key, &LanguageTable::vftable);
    g_texts_by_key.buckets = 0;
    g_texts_by_key.bucket_count = 17;
    g_texts_by_key.count = 0;
    g_texts_by_key.free_entries = 0;
    g_texts_by_key.blocks = 0;
    g_texts_by_key.block_size = 10;
    atexit(destruct_texts_by_key);
}

LanguageEntry *LanguageTable::new_entry()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_size, sizeof(LanguageEntry));
        LanguageEntry *entry = (LanguageEntry *)(block + 1) + block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    LanguageEntry *entry = free_entries;
    free_entries = entry->next;
    count++;
    construct_strings(&entry->key, 1);
    construct_strings(&entry->text, 1);
    return entry;
}

LanguageTable *LanguageTable::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (buckets) {
        for (unsigned i = 0; i < bucket_count; i++)
            for (LanguageEntry *entry = buckets[i]; entry; entry = entry->next) {
                destruct_strings(&entry->text, 1);
                destruct_strings(&entry->key, 1);
            }
    }
    if (buckets)
        deallocate(buckets);
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks->free_chain();
    blocks = 0;
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a text by its key ------------------------------------------------------------

// The key as a text
static inline void widen(WideText *out, const char *key)
{
    ByteText bytes;
    bytes.make(key);
    bytes.to_wide(out);
    bytes.release();
}

// The characters of the key's text, which the map keeps
extern "C" const WCHAR *kept_text(const char *key)
{
    WideText text;
    text.init();
    if (!g_texts_by_key.lookup(key, &text)) {
        ByteText bytes;
        bytes.make(key);
        WideText wide;
        bytes.to_wide(&wide);
        WideText value;
        value.copy(&wide);
        WideText &there = g_texts_by_key.at(key);
        there.ref(&value);
        value.release();
        wide.destroy();
        bytes.release();
        g_texts_by_key.lookup(key, &text);
    }
    text.release();
    return text.buffer->text;
}

// The text, into out: 1 if there's one, else the key is it from now on
extern "C" int look_up_text_or_key(WideText *out, const char *key)
{
    if (g_texts_by_key.lookup(key, out))
        return 1;
    ByteText bytes;
    bytes.make(key);
    WideText wide;
    bytes.to_wide(&wide);
    WideText value;
    value.copy(&wide);
    out->ref(&value);
    value.release();
    wide.release();
    g_texts_by_key.at(bytes.buffer->text).ref(out);
    bytes.release();
    return 0;
}

// The same without that: without a text out is empty
extern "C" int look_up_text_or_empty(WideText *out, const char *key)
{
    if (g_texts_by_key.lookup(key, out))
        return 1;
    WideText none;
    none.init();
    out->ref(&none);
    none.release();
    return 0;
}

// --- the files -------------------------------------------------------------------

// "LAN"
#define LANGUAGE_MAGIC 0x4e414c
#define LANGUAGE_WIDE 2                 // the version whose texts are UTF-16

// A file's keys and texts put into the map: 1 if it's one
extern "C" int load_language_table(Stream *stream)
{
    ByteText key;
    key.init();
    WideText text;
    text.init();
    ByteText bytes;
    bytes.init();
    int magic = 0;
    stream->read(&magic, 4);
    int read = 0;
    if (magic == LANGUAGE_MAGIC) {
        int version = 0;
        stream->read(&version, 4);
        int count = 0;
        stream->read(&count, 4);
        while (count-- && stream->good()) {
            read_string(stream, &key);
            if (version == LANGUAGE_WIDE) {
                read_wide_string(stream, &text);
            } else {
                read_string(stream, &bytes);
                WideText wide;
                bytes.to_wide(&wide);
                text.ref(&wide);
                wide.destroy();
            }
            if (!stream->good())
                break;                  // what was whole of it is kept
            WideText none;
            none.init();
            g_texts_by_key.at(key.buffer->text).ref(&text);
            none.release();
        }
        read = stream->good();
    }
    bytes.destroy();
    text.destroy();
    key.release();
    return read;
}

// The files' names, sorted (0x18 bytes)
class FileNameList : public ByteTextArray {
public:
    static const Vftable vftable;

    FileNameList *construct();          // the constructor
    void sort_part(int low, int high);          // from low to high (-1: the last) sorted

    int (*is_before)(const ByteText *a, const char *b);                 // sorted with this:
                                                                        // whether a is before b
};
class Class_0075aa38 {
public:
    static const Vftable vftable;

    void *deleting_destructor(unsigned flags);  // the deleting destructor, of one or (bit 1) an array
};

static inline void destroy_names(FileNameList *names)
{
    set_vftable(names, &ByteTextList::vftable);
    if (names->elements) {
        destruct_strings(names->elements, names->count);
        deallocate(names->elements);
        names->elements = 0;
    }
    set_vftable(names, &ArrayRoot::vftable);
}
void *Class_0075aa38::deleting_destructor(unsigned flags)
{
    FileNameList *names = (FileNameList *)this;
    if (flags & 2) {
        // How many there are is kept before them
        int *count = (int *)names - 1;
        for (int i = *count - 1; i >= 0; i--)
            destroy_names(&names[i]);
        if (flags & 1)
            deallocate(count);
        return count;
    }
    destroy_names(names);
    if (flags & 1)
        deallocate(names);
    return names;
}

extern "C" int is_file_name_before(const ByteText *a, const char *b)
{
    return _stricmp(a->buffer->text, b) < 0;
}

FileNameList *FileNameList::construct()
{
    ByteTextArray::construct();
    set_vftable(this, &FileNameList::vftable);
    return this;
}

// A quicksort
void FileNameList::sort_part(int low, int high)
{
    if (high == -1) {
        high = count - 1;
        if (!count)
            return;
    }
    ByteText middle;
    middle.copy(&elements[(low + high) / 2]);
    int i = low;
    int j = high;
    if (i < j) {
        do {
            while (is_before(&elements[i], middle.buffer->text))
                i++;
            while (is_before(&middle, elements[j].buffer->text))
                j--;
            if (j < i)
                break;
            ByteText swapped;
            swapped.copy(&elements[i]);
            elements[i].ref(&elements[j]);
            elements[j].release();
            swapped.give_part(&elements[j]);
            i++;
            j--;
        } while (i < j);
        if (low < j)
            sort_part(low, j);
        if (i < high)
            sort_part(i, high);
    }
    middle.release();
}

extern "C" const char g_language_files_pattern[];  // the pattern of the files' names

// Every language file read: whether the last one was good
extern "C" int load_language_files()
{
    set_look_up_function((int (*)(ByteText *, const char *))look_up_text_or_key);
    ByteText name;
    name.init();
    int read = 0;
    int search = g_index.find_first(g_language_files_pattern, &name);
    if (search >= 0) {
        FileNameList names;
        names.construct();
        names.is_before = is_file_name_before;
        set_vftable(&names, &Class_0075aa38::vftable);
        do
            names.add(name.buffer->text);
        while (!g_index.find_next(search, &name));
        g_index.find_close(search);
        names.sort_part(0, -1);
        for (int i = 0; i < names.count; i++) {
            IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
            if (file)
                file = file->construct_opened(names.elements[i].buffer->text, MODE_READ);
            ObjectStream stream;
            stream.construct_on(file);
            moon_no_fault();
            read = load_language_table(&stream);
            if (!read)
                moon_file_refused(names.elements[i].buffer->text);
            stream.destruct_called();
        }
        set_vftable(&names, &ByteTextList::vftable);
        if (names.elements) {
            destruct_strings(names.elements, names.count);
            deallocate(names.elements);
        }
    }
    name.release();
    return read;
}
