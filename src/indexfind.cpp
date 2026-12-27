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

typedef FileSearchArray::Element Search;

enum { NO_SEARCH = -2, NO_MORE = -1 };

// MFC's ConstructElements and DestructElements for them
inline void construct_elements(Search *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        elements->pattern.buffer = 0;
        elements->pattern.init();
    }
}
inline void destruct_elements(Search *elements, int count)
{
    for (; count; count--, elements++)
        elements->pattern.deleting_destructor(0);
}

// A search closed: once those after it are too, its place and theirs go
static inline int close(FileSearchArray *searches, int search)
{
    if (search < 0 || search >= searches->count
        || searches->elements[search].position < FileSearchArray::FIRST)
        return NO_SEARCH;
    searches->elements[search].position = FileSearchArray::CLOSED;
    int count = searches->count;
    for (int i = search; i < count; i++)
        if (searches->elements[i].position != FileSearchArray::CLOSED)
            return NO_MORE;
    // MFC's RemoveAt
    count -= search;
    int after = searches->count - count - search;
    Search *closed = &searches->elements[search];
    for (int n = count; n; n--, closed++)
        closed->pattern.destroy();
    if (after)
        memcpy(&searches->elements[search], &searches->elements[search + count],
               after * sizeof(Search));
    searches->count -= count;
    return NO_MORE;
}

int NameIndex::find_first(const char *pattern, ByteText *out)
{
    int search = 0;
    for (; search < searches.count; search++)
        if (searches.elements[search].position == FileSearchArray::FIRST)
            break;
    if (search == searches.count)
        array_set_size(&searches, search + 1);
    searches.elements[search].pattern.assign(pattern);
    searches.elements[search].position = names.count ? FileSearchArray::FIRST : 0;
    if (!find_next(search, out))
        return search;
    return close(&searches, search);
}

int NameIndex::find_next(int search, ByteText *out)
{
    ByteText name;
    name.init();
    IndexRecord entry;
    entry.entry_name.buffer = 0;
    entry.entry_name.init();
    entry.archive_id = 0;
    int result = NO_SEARCH;
    if (search >= 0 && search < searches.count
        && searches.elements[search].position >= FileSearchArray::FIRST) {
        for (;;) {
            Search *place = &searches.elements[search];
            if (!place->position) {
                result = NO_MORE;
                break;
            }
            NameEntry *found = names.next((NameEntry **)&place->position);
            name.ref(&found->name);
            entry.assign_called(&found->record);
            if (matches(name.buffer->text,
                        searches.elements[search].pattern.buffer->text)) {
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

int NameIndex::find_close(int search)
{
    return close(&searches, search);
}

// Whether a string is before another, which is the callee's
extern "C" int is_name_before(const ByteText *a, ByteText b)
{
    int order = strcmp(a->buffer->text, b.buffer->text);
    b.release();
    return order < 0;
}

// Strings kept sorted (0x18 bytes)
class SortedNameArray : public ByteTextArray {
public:
    static const Vftable vftable;

    int (*is_before)(const ByteText *a, ByteText b);                        // whether a is before b
};

ByteText *NameIndex::next_numbered_name(ByteText *out, const char *pattern)
{
    // the numbers there are, sorted
    SortedNameArray numbers;
    numbers.is_before = is_name_before;
    numbers.elements = 0;
    numbers.grow_by = 0;
    numbers.room = 0;
    numbers.count = 0;
    set_vftable(&numbers, &SortedNameArray::vftable);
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
                    if (numbers.is_before(&numbers.elements[middle], key))
                        low = middle + 1;
                    else
                        high = middle;
                }
                ByteText value;
                value.copy_construct(&text);
                int size = numbers.count;
                if (low < size) {
                    numbers.set_size(size + 1, -1, 1);
                    destruct_strings(&numbers.elements[size], 1);
                    move_bytes(&numbers.elements[low + 1], &numbers.elements[low],
                               (size - low) * sizeof *numbers.elements);
                    construct_strings(&numbers.elements[low], 1);
                } else {
                    numbers.set_size(low + 1, -1, 1);
                }
                numbers.elements[low].ref(&value);
                value.release();
                text.release();
            }
        } while (!find_next(search, &name));
        close(&searches, search);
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
    set_vftable(&numbers, &ByteTextList::vftable);
    if (numbers.elements) {
        destruct_strings(numbers.elements, numbers.count);
        deallocate(numbers.elements);
    }
    return out;
}

// --- names taken out -----------------------------------------------------------------

void NameIndex::remove_file(const char *name)
{
    IndexRecord entry;
    entry.init();
    IndexRecord held;
    held.init();
    ByteTextList names;                 // an archive's
    names.construct();
    ByteText other;
    other.init();
    if (!this->names.lookup(name, &entry)) {
        other.release();
        names.destruct();
        held.destruct();
        entry.destruct();
        return;
    }
    if (entry.value == VALUE_ARCHIVE) {
        names.set_size(0, -1, 1);
        NameEntry *position = this->names.NameTable::count ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *next = this->names.next(&position);
            other.ref(&next->name);
            held.assign_called(&next->record);
            if (held.file_index == entry.file_index) {
                int index = names.count;
                names.set_size(index + 1, -1, 1);
                names.elements[index].assign(other.buffer->text);
                if (held.archive_id)
                    ids.remove(held.archive_id->id);
            }
        }
        for (int i = 0; i < names.count; i++)
            this->names.remove(names.elements[i].buffer->text);
    } else {
        this->names.remove(name);
        if (entry.archive_id)
            ids.remove(entry.archive_id->id);
    }
    other.release();
    names.destruct();
    held.release();
    entry.destruct();
}

// The name whose file is the one name is in, all of it
ByteText *NameIndex::name_of_file(ByteText *out, const char *name)
{
    IndexRecord entry;
    entry.init();
    IndexRecord held;
    held.init();
    ByteText whole;
    whole.init();
    if (g_index.find_file(name, &entry) && entry.size != -1) {
        NameEntry *position = names.count ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *next = names.next(&position);
            whole.ref(&next->name);
            held.assign_called(&next->record);
            if (held.file_index == entry.file_index && held.size == -1)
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

GUID *ArchiveId::get_id()
{
    return &id;
}

IndexRecord *IndexRecord::deleting_destructor(unsigned flags)
{
    release();
    entry_name.buffer = 0;
    if (flags & 1)
        deallocate(this);
    return this;
}

NameFile *NameFile::assign(const NameFile *other)
{
    path.ref(&other->path);
    alignment = other->alignment;
    stamp = other->stamp;
    return this;
}

inline void construct_elements(NameFile *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(NameFile));
    for (; count; count--, elements++) {
        if (elements) {
            elements->path.buffer = 0;
            elements->path.init();
        }
    }
}
inline void destruct_elements(NameFile *elements, int count)
{
    for (; count; count--, elements++) {
        elements->path.release();
        elements->path.buffer = 0;
    }
}

void NameFileArray::set_size(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- a name's id and stamp ----------------------------------------------------------

int IdTable::look_up(GUID id, ByteText *name)
{
    IdEntry *entry = find(id);
    if (!entry)
        return 0;
    name->ref(&entry->name);
    return 1;
}

ByteText *NameIndex::name_of_id(ByteText *out, const GUID *id)
{
    ByteText name;
    name.init();
    IdEntry *entry = ids.find(*id);
    if (entry) {
        name.ref(&entry->name);
        return name.give_part(out);
    }
    out->make(g_empty_text);
    name.release();
    return out;
}

// The stamp of the file the name is in: 0 without one
__int64 NameIndex::stamp_of(const char *name, int links)
{
    IndexRecord entry;
    entry.entry_name.buffer = 0;
    entry.entry_name.init();
    entry.archive_id = 0;
    __int64 stamp = 0;
    if (links <= MOST_LINKS && names.lookup(name, &entry)) {
        if (entry.entry_flags & ENTRY_ELSEWHERE) {
            NameFile file;
            file.copy_construct(&files.elements[entry.file_index]);
            bool by_id = file.path.own()[0] == '>';
            file.path.release();
            NameFile held;
            held.copy_construct(&files.elements[entry.file_index]);
            if (by_id) {
                ByteText other;
                GUID id = text_to_guid(held.path.buffer->text + 1);
                other.init();
                if (ids.look_up(id, &other))
                    stamp = stamp_of(other.buffer->text, links + 1);
                other.release();
            } else {
                stamp = stamp_of(held.path.buffer->text, links + 1);
            }
            held.path.release();
        } else {
            const NameFile *holds = &files.elements[entry.file_index];
            NameFile file;
            file.path.copy(&holds->path);
            stamp = holds->stamp;
            file.path.release();
        }
    }
    entry.destruct();
    return stamp;
}

// --- the destructors ------------------------------------------------------------------

// An array's elements and room given back, its vtable the arrays' root's
template <class A>
static inline void destroy_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}
static inline void destroy_array(UnusedNumberArray *array)
{
    set_vftable(array, &UnusedNumberArray::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}
template <class M>
static inline void destroy_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &ArrayRoot::vftable);
}

void NameIndex::destruct()
{
    destroy_array(&unused_numbers);
    data_directory.destroy();
    destroy_array(&searches);
    destroy_array(&files);
    destroy_map(&ids);
    destroy_map(&names);
}

NameTable *NameTable::deleting_destructor(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

IdTable *IdTable::deleting_destructor(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

NameFileArray *NameFileArray::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

FileSearchArray *FileSearchArray::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

UnusedNumberArray *UnusedNumberArray::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
