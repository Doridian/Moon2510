// The index searched (src/index.h): names by a pattern, one after another,
// the name of an id, and what a name's file is stamped with.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "index.h"
#include "names.h"
#include "script.h"
#include "array.h"

// --- searches ---------------------------------------------------------------------

typedef Class_0073d0dc::Element Search;

enum { NO_SEARCH = -2, NO_MORE = -1 };

// MFC's ConstructElements and DestructElements for them
inline void construct_elements(Search *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        elements->field_0.buffer = 0;
        elements->field_0.init();
    }
}
inline void destruct_elements(Search *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.deleting_destructor(0);
}

// A search closed: once those after it are too, its place and theirs go
static __forceinline int close(Class_0073d0dc *searches, int search)
{
    if (search < 0 || search >= searches->count
        || searches->elements[search].field_4 < Class_0073d0dc::FIRST)
        return NO_SEARCH;
    searches->elements[search].field_4 = Class_0073d0dc::CLOSED;
    int count = searches->count;
    for (int i = search; i < count; i++)
        if (searches->elements[i].field_4 != Class_0073d0dc::CLOSED)
            return NO_MORE;
    // MFC's RemoveAt
    count -= search;
    int after = searches->count - count - search;
    Search *closed = &searches->elements[search];
    for (int n = count; n; n--, closed++)
        closed->field_0.destroy();
    if (after)
        memcpy(&searches->elements[search], &searches->elements[search + count],
               after * sizeof(Search));
    searches->count -= count;
    return NO_MORE;
}

int Type_006f6940::find_first(const char *pattern, ByteText *out)
{
    int search = 0;
    for (; search < field_4c.count; search++)
        if (field_4c.elements[search].field_4 == Class_0073d0dc::FIRST)
            break;
    if (search == field_4c.count)
        array_set_size(&field_4c, search + 1);
    field_4c.elements[search].field_0.assign(pattern);
    field_4c.elements[search].field_4 = field_0.field_c ? Class_0073d0dc::FIRST : 0;
    if (!find_next(search, out))
        return search;
    return close(&field_4c, search);
}

int Type_006f6940::find_next(int search, ByteText *out)
{
    ByteText name;
    name.init();
    IndexRecord entry;
    entry.entry_name.buffer = 0;
    entry.entry_name.init();
    entry.archive_id = 0;
    int result = NO_SEARCH;
    if (search >= 0 && search < field_4c.count
        && field_4c.elements[search].field_4 >= Class_0073d0dc::FIRST) {
        for (;;) {
            Search *place = &field_4c.elements[search];
            if (!place->field_4) {
                result = NO_MORE;
                break;
            }
            NameEntry *found = field_0.next((NameEntry **)&place->field_4);
            name.ref(&found->field_8);
            entry.FUN_006f6890(&found->field_c);
            if (FUN_006f8320(name.buffer->text,
                             field_4c.elements[search].field_0.buffer->text)) {
                out->ref(&name);
                result = 0;
                break;
            }
        }
    }
    entry.destruct();
    name.release();
    return result;
}

int Type_006f6940::find_close(int search)
{
    return close(&field_4c, search);
}

// Whether a string is before another, which is the callee's
extern "C" int __stdcall FUN_006fd850(const ByteText *a, ByteText b)
{
    int order = strcmp(a->buffer->text, b.buffer->text);
    b.release();
    return order < 0;
}

// Strings kept sorted (0x18 bytes)
class LSClass_0075abd4 : public ByteTextArray {
public:
    static const Vftable vftable;

    int (__stdcall *field_14)(const ByteText *a, ByteText b);               // whether a is before b
};

ByteText *Type_006f6940::next_numbered_name(ByteText *out, const char *pattern)
{
    // the numbers there are, sorted
    LSClass_0075abd4 numbers;
    numbers.field_14 = FUN_006fd850;
    numbers.elements = 0;
    numbers.grow_by = 0;
    numbers.room = 0;
    numbers.count = 0;
    set_vftable(&numbers, &LSClass_0075abd4::vftable);
    ByteText name;
    name.init();
    int digits = 0;
    int i;
    for (i = 0; i < (int)strlen(pattern); i++)
        if (pattern[i] == '?')
            digits++;
    char *number = (char *)allocate_cleared(strlen(pattern) + 1);
    number[digits] = 0;
    int search = find_first(pattern, &name);
    if (search >= 0) {
        do {
            char *digit = number;
            for (i = 0; i < (int)strlen(pattern); i++)
                if (pattern[i] == '?')
                    *digit++ = name.own_char(i);
            if (*number != '!') {
                ByteText text;
                text.make(number);
                int low = 0;
                int high = numbers.count;
                while (low < high) {
                    int middle = (high + low) / 2;
                    ByteText key;
                    key.copy(&text);
                    if (numbers.field_14(&numbers.elements[middle], key))
                        low = middle + 1;
                    else
                        high = middle;
                }
                ByteText value;
                value.FUN_00624a90(&text);
                int size = numbers.count;
                if (low < size) {
                    numbers.FUN_004095a0(size + 1, -1, 1);
                    destruct_strings(&numbers.elements[size], 1);
                    FUN_0071eb10(&numbers.elements[low + 1], &numbers.elements[low],
                                 (size - low) * sizeof *numbers.elements);
                    construct_strings(&numbers.elements[low], 1);
                } else {
                    numbers.FUN_004095a0(low + 1, -1, 1);
                }
                numbers.elements[low].ref(&value);
                value.release();
                text.release();
            }
        } while (!find_next(search, &name));
        close(&field_4c, search);
    }
    if (numbers.count) {
        name.assign(pattern);
        strcpy(number, numbers.elements[numbers.count - 1].buffer->text);
        for (i = digits - 1; i >= 0; i--) {
            if (number[i] != '9') {
                number[i]++;
                break;
            }
            number[i] = '0';
        }
        const char *digit = number;
        for (i = 0; i < (int)name.buffer->length; i++)
            if (name.own_char(i) == '?')
                name.own_char(i) = *digit++;
    } else {
        for (i = 0; i < (int)strlen(pattern) + 1; i++)
            number[i] = pattern[i] == '?' ? '0' : pattern[i];
        name.assign(number);
    }
    deallocate(number);
    out->buffer = name.buffer;
    out->buffer->references++;
    name.release();
    set_vftable(&numbers, &Class_0072b690::vftable);
    if (numbers.elements) {
        destruct_strings(numbers.elements, numbers.count);
        deallocate(numbers.elements);
    }
    return out;
}

// --- names taken out -----------------------------------------------------------------

void Type_006f6940::remove_file(const char *name)
{
    IndexRecord entry;
    entry.init();
    IndexRecord held;
    held.init();
    Class_0072b690 names;               // an archive's
    names.construct();
    ByteText other;
    other.init();
    if (!field_0.lookup(name, &entry)) {
        other.release();
        names.destruct();
        held.destruct();
        entry.destruct();
        return;
    }
    if (entry.field_10 == VALUE_ARCHIVE) {
        names.FUN_004095a0(0, -1, 1);
        NameEntry *position = field_0.field_c ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *next = field_0.next(&position);
            other.ref(&next->field_8);
            held.FUN_006f6890(&next->field_c);
            if (held.field_18 == entry.field_18) {
                int index = names.count;
                names.FUN_004095a0(index + 1, -1, 1);
                names.elements[index].assign(other.buffer->text);
                if (held.archive_id)
                    field_1c.remove(held.archive_id->field_8);
            }
        }
        for (int i = 0; i < names.count; i++)
            field_0.remove(names.elements[i].buffer->text);
    } else {
        field_0.remove(name);
        if (entry.archive_id)
            field_1c.remove(entry.archive_id->field_8);
    }
    other.release();
    names.destruct();
    held.release();
    entry.destruct();
}

// The name whose file is the one name is in, all of it
ByteText *Type_006f6940::FUN_006f7ba0(ByteText *out, const char *name)
{
    IndexRecord entry;
    entry.init();
    IndexRecord held;
    held.init();
    ByteText whole;
    whole.init();
    if (g_index.find_file(name, &entry) && entry.field_8 != -1) {
        NameEntry *position = field_0.field_c ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *next = field_0.next(&position);
            whole.ref(&next->field_8);
            held.FUN_006f6890(&next->field_c);
            if (held.field_18 == entry.field_18 && held.field_8 == -1)
                break;
        }
        whole.give_part(out);
    } else {
        out->make(g_empty_text);
        whole.release();
    }
    held.destruct();
    entry.destruct();
    return out;
}

// --- the entries' and files' own ---------------------------------------------------------

GUID *ArchiveId::FUN_006fc3c0()
{
    return &field_8;
}

IndexRecord *IndexRecord::FUN_006fe2c0(unsigned flags)
{
    release();
    entry_name.buffer = 0;
    if (flags & 1)
        deallocate(this);
    return this;
}

Type_0073d0ec *Type_0073d0ec::LS_007153b0(const Type_0073d0ec *other)
{
    path.ref(&other->path);
    field_4 = other->field_4;
    field_8 = other->field_8;
    return this;
}

inline void construct_elements(Type_0073d0ec *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(Type_0073d0ec));
    for (; count; count--, elements++) {
        if (elements) {
            elements->path.buffer = 0;
            elements->path.init();
        }
    }
}
inline void destruct_elements(Type_0073d0ec *elements, int count)
{
    for (; count; count--, elements++) {
        elements->path.release();
        elements->path.buffer = 0;
    }
}

void Class_0073d0ec::LS_00715520(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- a name's id and stamp ----------------------------------------------------------

int Class_0073d0fc::FUN_006fdb10(GUID id, ByteText *name)
{
    Type_0073d0fc *entry = find(id);
    if (!entry)
        return 0;
    name->ref(&entry->field_18);
    return 1;
}

ByteText *Type_006f6940::name_of_id(ByteText *out, const GUID *id)
{
    ByteText name;
    name.init();
    Type_0073d0fc *entry = field_1c.find(*id);
    if (entry) {
        name.ref(&entry->field_18);
        return name.give_part(out);
    }
    out->make(g_empty_text);
    name.release();
    return out;
}

// The stamp of the file the name is in: 0 without one
__int64 Type_006f6940::stamp_of(const char *name)
{
    IndexRecord entry;
    entry.entry_name.buffer = 0;
    entry.entry_name.init();
    entry.archive_id = 0;
    __int64 stamp = 0;
    if (field_0.lookup(name, &entry)) {
        if (entry.field_0 & ENTRY_ELSEWHERE) {
            Type_0073d0ec file;
            file.FUN_006f7790(&files.elements[entry.field_18]);
            bool by_id = file.path.own()[0] == '>';
            file.path.release();
            Type_0073d0ec held;
            held.FUN_006f7790(&files.elements[entry.field_18]);
            if (by_id) {
                ByteText other;
                GUID id = FUN_006fcc20(held.path.buffer->text + 1);
                other.init();
                if (field_1c.FUN_006fdb10(id, &other))
                    stamp = stamp_of(other.buffer->text);
                other.release();
            } else {
                stamp = stamp_of(held.path.buffer->text);
            }
            held.path.release();
        } else {
            const Type_0073d0ec *holds = &files.elements[entry.field_18];
            Type_0073d0ec file;
            file.path.copy(&holds->path);
            stamp = holds->field_8;
            file.path.release();
        }
    }
    entry.destruct();
    return stamp;
}

// --- the destructors ------------------------------------------------------------------

// An array's elements and room given back, its vtable the arrays' root's
template <class A>
static __forceinline void destroy_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}
static __forceinline void destroy_array(Class_0073d0cc *array)
{
    set_vftable(array, &Class_0073d0cc::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}
template <class M>
static __forceinline void destroy_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &ArrayRoot::vftable);
}

void Type_006f6940::destruct()
{
    destroy_array(&field_64);
    field_60.destroy();
    destroy_array(&field_4c);
    destroy_array(&files);
    destroy_map(&field_1c);
    destroy_map(&field_0);
}

Class_0073d10c *Class_0073d10c::deleting_destructor(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073d0fc *Class_0073d0fc::deleting_destructor(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073d0ec *Class_0073d0ec::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073d0dc *Class_0073d0dc::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073d0cc *Class_0073d0cc::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
