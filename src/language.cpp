// The texts by key (docs/FORMATS.md, "The language table"): the files that
// hold them read into one map at the start, in the order of their names, a
// key without a text given itself. Lost Souls' texts are UTF-16; the files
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

// --- the map -------------------------------------------------------------------

// An entry (0x10 bytes)
struct LSType_0075aa28 {
    LSType_0075aa28 *field_0;           // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    ByteText field_8;                   // the key
    WideText field_c;                   // the text
};

// The texts (the shape of MFC's CMap: keys compared with case ignored)
class LSClass_0075aa28 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075aa28 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    LSType_0075aa28 *FUN_006a1260();    // a new entry (MFC's NewAssoc)

    // The key's entry, or 0 (MFC's GetAssocAt)
    __forceinline LSType_0075aa28 *find(const char *key, unsigned &hash)
    {
        hash = hash_ignoring_case(key) % field_8;
        if (!field_4)
            return 0;
        for (LSType_0075aa28 *entry = field_4[hash]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &key))
                return entry;
        return 0;
    }

    // Whether the key is there, its text shared (MFC's Lookup)
    __forceinline int lookup(const char *key, WideText *text)
    {
        unsigned hash;
        LSType_0075aa28 *entry = find(key, hash);
        if (!entry)
            return 0;
        text->ref(&entry->field_c);
        return 1;
    }

    // The key's text, made if it isn't there (MFC's operator [])
    __forceinline WideText &at(const char *key)
    {
        unsigned hash;
        LSType_0075aa28 *entry = find(key, hash);
        if (!entry) {
            if (!field_4) {
                unsigned size = field_8;
                field_4 = (LSType_0075aa28 **)allocate_cleared(size * sizeof(LSType_0075aa28 *));
                memset(field_4, 0, size * sizeof(LSType_0075aa28 *));
                field_8 = size;
            }
            entry = FUN_006a1260();
            entry->field_4 = hash;
            entry->field_8.assign(key);
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        return entry->field_c;
    }

    LSType_0075aa28 **field_4;          // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // the entries
    LSType_0075aa28 *field_10;          // the free entries
    BlockLink *field_14;                // the blocks
    int field_18;                       // entries to a block
};

extern "C" LSClass_0075aa28 DAT_00a66d28;

// Made as the program starts, and its end left with atexit
extern "C" BYTE DAT_00a66d20;               // that it's over
extern "C" void FUN_006ed9e0()
{
    if (DAT_00a66d20 & 1)
        return;
    DAT_00a66d20 |= 1;
    set_vftable(&DAT_00a66d28, &LSClass_0075aa28::vftable);
    if (DAT_00a66d28.field_4) {
        for (unsigned i = 0; i < DAT_00a66d28.field_8; i++) {
            for (LSType_0075aa28 *entry = DAT_00a66d28.field_4[i]; entry; entry = entry->field_0) {
                destruct_strings((ByteText *)&entry->field_c, 1);
                destruct_strings(&entry->field_8, 1);
            }
        }
        deallocate(DAT_00a66d28.field_4);
    }
    DAT_00a66d28.field_4 = 0;
    DAT_00a66d28.field_c = 0;
    DAT_00a66d28.field_10 = 0;
    DAT_00a66d28.field_14->free_chain();
    DAT_00a66d28.field_14 = 0;
    set_vftable(&DAT_00a66d28, &ArrayRoot::vftable);
}
extern "C" void FUN_006ed9a0()
{
    set_vftable(&DAT_00a66d28, &LSClass_0075aa28::vftable);
    DAT_00a66d28.field_4 = 0;
    DAT_00a66d28.field_8 = 17;
    DAT_00a66d28.field_c = 0;
    DAT_00a66d28.field_10 = 0;
    DAT_00a66d28.field_14 = 0;
    DAT_00a66d28.field_18 = 10;
    atexit(FUN_006ed9e0);
}

LSType_0075aa28 *LSClass_0075aa28::FUN_006a1260()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(LSType_0075aa28));
        LSType_0075aa28 *entry = (LSType_0075aa28 *)(block + 1) + field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    LSType_0075aa28 *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    construct_strings(&entry->field_8, 1);
    construct_strings(&entry->field_c, 1);
    return entry;
}

LSClass_0075aa28 *LSClass_0075aa28::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        for (unsigned i = 0; i < field_8; i++)
            for (LSType_0075aa28 *entry = field_4[i]; entry; entry = entry->field_0) {
                destruct_strings(&entry->field_c, 1);
                destruct_strings(&entry->field_8, 1);
            }
    }
    if (field_4)
        deallocate(field_4);
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14->free_chain();
    field_14 = 0;
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a text by its key ------------------------------------------------------------

// The key as a text
static __forceinline void widen(WideText *out, const char *key)
{
    ByteText bytes;
    bytes.make(key);
    bytes.to_wide(out);
    bytes.release();
}

// The characters of the key's text, which the map keeps
extern "C" const WCHAR *__stdcall FUN_006eda90(const char *key)
{
    WideText text;
    text.init();
    if (!DAT_00a66d28.lookup(key, &text)) {
        ByteText bytes;
        bytes.make(key);
        WideText wide;
        bytes.to_wide(&wide);
        WideText value;
        value.copy(&wide);
        WideText &there = DAT_00a66d28.at(key);
        there.ref(&value);
        value.release();
        wide.destroy();
        bytes.release();
        DAT_00a66d28.lookup(key, &text);
    }
    text.release();
    return text.buffer->text;
}

// The text, into out: 1 if there's one, else the key is it from now on
extern "C" int __stdcall look_up_text_or_key(WideText *out, const char *key)
{
    if (DAT_00a66d28.lookup(key, out))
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
    DAT_00a66d28.at(bytes.buffer->text).ref(out);
    bytes.release();
    return 0;
}

// The same without that: without a text out is empty
extern "C" int __stdcall FUN_006ee020(WideText *out, const char *key)
{
    if (DAT_00a66d28.lookup(key, out))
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
extern "C" int __stdcall load_language_table(Stream *stream)
{
    ByteText key;
    key.init();
    WideText text;
    text.init();
    ByteText bytes;
    bytes.init();
    int magic;
    stream->read(&magic, 4);
    int read = 0;
    if (magic == LANGUAGE_MAGIC) {
        int version;
        stream->read(&version, 4);
        int count;
        stream->read(&count, 4);
        while (count--) {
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
            WideText none;
            none.init();
            DAT_00a66d28.at(key.buffer->text).ref(&text);
            none.release();
        }
        read = 1;
    }
    bytes.destroy();
    text.destroy();
    key.release();
    return read;
}

// The files' names, sorted (0x18 bytes)
class __declspec(novtable) LSClass_00751168 : public ByteTextArray {
public:
    static const Vftable vftable;

    LSClass_00751168 *construct();      // the constructor
    void LS_00706270(int low, int high);        // from low to high (-1: the last) sorted

    int (__stdcall *field_14)(const ByteText *a, const char *b);        // sorted with this:
                                                                        // whether a is before b
};
class LSClass_0075aa38 {
public:
    static const Vftable vftable;

    void *deleting_destructor(unsigned flags);  // the deleting destructor, of one or (bit 1) an array
};

static __forceinline void destroy_names(LSClass_00751168 *names)
{
    set_vftable(names, &Class_0072b690::vftable);
    if (names->elements) {
        destruct_strings(names->elements, names->count);
        deallocate(names->elements);
        names->elements = 0;
    }
    set_vftable(names, &ArrayRoot::vftable);
}
void *LSClass_0075aa38::deleting_destructor(unsigned flags)
{
    LSClass_00751168 *names = (LSClass_00751168 *)this;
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

extern "C" int __stdcall LS_00706160(const ByteText *a, const char *b)
{
    return _stricmp(a->buffer->text, b) < 0;
}

LSClass_00751168 *LSClass_00751168::construct()
{
    ByteTextArray::construct();
    set_vftable(this, &LSClass_00751168::vftable);
    return this;
}

// A quicksort
void LSClass_00751168::LS_00706270(int low, int high)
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
            while (field_14(&elements[i], middle.buffer->text))
                i++;
            while (field_14(&middle, elements[j].buffer->text))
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
            LS_00706270(low, j);
        if (i < high)
            LS_00706270(i, high);
    }
    middle.release();
}

extern "C" const char DAT_00756938[];   // the pattern of the files' names

// Every language file read: whether the last one was good
extern "C" int __stdcall FUN_006ee3e0()
{
    FUN_006fe4c0((int (__stdcall *)(ByteText *, const char *))look_up_text_or_key);
    ByteText name;
    name.init();
    int read = 0;
    int search = g_index.find_first(DAT_00756938, &name);
    if (search >= 0) {
        LSClass_00751168 names;
        names.construct();
        names.field_14 = LS_00706160;
        set_vftable(&names, &LSClass_0075aa38::vftable);
        do
            names.add(name.buffer->text);
        while (!g_index.find_next(search, &name));
        g_index.find_close(search);
        names.LS_00706270(0, -1);
        for (int i = 0; i < names.count; i++) {
            IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
            if (file)
                file = file->FUN_006f5730(names.elements[i].buffer->text, MODE_READ);
            ObjectStream stream;
            stream.FUN_006eee00(file);
            read = load_language_table(&stream);
            stream.FUN_006eeed0();
        }
        set_vftable(&names, &Class_0072b690::vftable);
        if (names.elements) {
            destruct_strings(names.elements, names.count);
            deallocate(names.elements);
        }
    }
    name.release();
    return read;
}
