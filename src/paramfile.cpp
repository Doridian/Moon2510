// The parameter database read from its .par file and written back
// (docs/FORMATS.md, "Parameters"; src/params.h): the entries, the groups
// and the items, their arrays, the map of the entries' names, and the
// static objects that register the schema.
#include <windows.h>
#include <string.h>
#include "production.h"
#include "params.h"
#include "player.h"
#include "setsize.h"
#include "names.h"
#include "window.h"
#include "objectkind.h"

// The arrays while they're given back: only the vtables their destructors
// store
class Class_00732d14 {
public:
    static const Vftable vftable;
};
class Class_00732d24 {
public:
    static const Vftable vftable;
};

// What an item's cost and time are divided by
extern "C" int DAT_00748e98;
extern "C" int DAT_00748e9c;

const int PAR_MAGIC = 0x524150;         // "PAR"
const int PAR_VERSION = 0x99;

// A text read, into memory of its own: its length, then its characters.
// None for an empty one.
static __forceinline void read_text(Stream *stream, char *&text)
{
    int length = 0;
    read(stream, length);
    if (length) {
        text = (char *)allocate_cleared(length + 1);
        if (!stream->read(text, length)->good())
            deallocate(text);           // and yet the 0 is written below
        text[length] = 0;
    }
}

// The same into an entry's value
#ifdef ADDRESS_HANDLES
static void read_value_text(Stream *stream, ParameterValue &value)
{
    char *text = 0;
    read_text(stream, text);
    value.text = text;
}
#else
#define read_value_text(stream, value) read_text(stream, (char *&)(value).text)
#endif

// A text copied into memory of its own
static __forceinline void copy_text(char *&to, const char *const &from)
{
    if (to)
        deallocate(to);
    to = 0;
    if (from) {
        to = (char *)allocate_cleared(strlen(from) + 1);
        strcpy(to, from);
    }
}

// --- an entry ---------------------------------------------------------------

ParameterEntry *ParameterEntry::construct()
{
    set_vftable(this, &vftable);
    field_10 = 0;
    field_14 = 0;
    values = 0;
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    return this;
}

void ParameterEntry::destruct()
{
    set_vftable(this, &vftable);
    if (field_4)
        deallocate(field_4);
    if (field_c)
        deallocate(field_c);
    for (int i = 0; i < field_10; i++)
        if (field_14[i] != 0xff && field_14[i] && values[i].text)
            deallocate((char *)values[i].text);
    if (field_14)
        deallocate(field_14);
    if (values)
        deallocate(values);
    set_vftable(this, &ArrayRoot::vftable);
}

int ParameterEntry::FUN_00550230(Stream *stream)
{
    int i;
    read_text(stream, field_4);
    read(stream, field_8);
    if (field_8 > 0) {
        field_c = (unsigned *)allocate_cleared(field_8 * sizeof *field_c);
        for (i = 0; i < field_8; i++)
            read(stream, field_c[i]);
    }
    read(stream, field_10);
    field_14 = (BYTE *)allocate_cleared(field_10);
    for (i = 0; i < field_10; i++)
        read(stream, field_14[i]);
    values = (ParameterValue *)allocate_cleared(field_10 * sizeof *values);
    for (i = 0; i < field_10; i++) {
        if (field_14[i]) {
            values[i].word = 0;
            read_value_text(stream, values[i]);
        } else
            read(stream, values[i].word);
    }
    return 1;
}

int ParameterEntry::FUN_00550400(Stream *stream)
{
    int i;
    write_text(stream, field_4);
    write(stream, field_8);
    if (field_8 > 0)
        for (i = 0; i < field_8; i++)
            write(stream, field_c[i]);
    write(stream, field_10);
    for (i = 0; i < field_10; i++) {
        BYTE kind = field_14[i];
        stream->write(&kind, sizeof kind);
    }
    for (i = 0; i < field_10; i++) {
        if (field_14[i])
            write_text(stream, values[i].text);
        else
            write(stream, values[i].word);
    }
    return 1;
}

ParameterEntry *ParameterEntry::FUN_00550590(const ParameterEntry *other)
{
    int i;
    copy_text(field_4, other->field_4);
    field_8 = other->field_8;
    if (field_c)
        deallocate(field_c);
    field_c = 0;
    if (field_8 > 0) {
        field_c = (unsigned *)allocate_cleared(field_8 * sizeof *field_c);
        for (i = 0; i < field_8; i++)
            field_c[i] = other->field_c[i];
    }
    if (values && field_14)
        for (i = 0; i < field_10; i++)
            if (field_14[i] && values[i].text)
                deallocate((char *)values[i].text);
    field_10 = other->field_10;
    if (field_14)
        deallocate(field_14);
    field_14 = 0;
    if (field_10 > 0) {
        field_14 = (BYTE *)allocate_cleared(field_10);
        for (i = 0; i < field_10; i++)
            field_14[i] = other->field_14[i];
    }
    if (values)
        deallocate(values);
    values = 0;
    if (field_10 > 0) {
        values = (ParameterValue *)allocate_cleared(field_10 * sizeof *values);
        for (i = 0; i < field_10; i++) {
            if (field_14[i] && other->values[i].text) {
                values[i].text = (char *)allocate_cleared(strlen(other->values[i].text) + 1);
                strcpy((char *)values[i].text, other->values[i].text);
            } else
                values[i] = other->values[i];
        }
    }
    return this;
}

// --- a group ----------------------------------------------------------------

// Entries made, count of them, as the compiler's new[] does: their number
// goes ahead of them, for the deleting destructor (its flag 2)
static __forceinline ParameterEntry *new_entries(int count)
{
    int *block = (int *)allocate_cleared(count * sizeof(ParameterEntry) + sizeof(int));
    if (!block)
        return 0;
    *block = count;
    ParameterEntry *entries = (ParameterEntry *)(block + 1);
    ParameterEntry *entry = entries;
    for (int i = count - 1; i >= 0; i--)
        (entry++)->construct();
    return entries;
}

ParameterGroup *ParameterGroup::construct()
{
    set_vftable(this, &vftable);
    entry_count = 0;
    entries = 0;
    return this;
}

void ParameterGroup::destruct()
{
    set_vftable(this, &vftable);
    if (entries)
        entries->deleting_destructor(3);
    set_vftable(this, &ArrayRoot::vftable);
}

int ParameterGroup::FUN_0047af00(Stream *stream)
{
    read(stream, field_4);
    read(stream, field_8);
    read(stream, entry_count);
    entries = new_entries(entry_count);
    for (int i = 0; i < entry_count; i++)
        if (!entries[i].FUN_00550230(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

int ParameterGroup::FUN_0047b050(Stream *stream)
{
    write(stream, field_4);
    write(stream, field_8);
    write(stream, entry_count);
    for (int i = 0; i < entry_count; i++) {
        ParameterEntry *entry = &entries[i];
        if (!entry->FUN_00550400(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

ParameterGroup *ParameterGroup::FUN_0047b0f0(const ParameterGroup *other)
{
    field_4 = other->field_4;
    field_8 = other->field_8;
    entry_count = other->entry_count;
    if (entries)
        entries->deleting_destructor(3);
    entries = 0;
    if (entry_count > 0) {
        entries = new_entries(entry_count);
        for (int i = 0; i < entry_count; i++)
            entries[i].FUN_00550590(&other->entries[i]);
    }
    return this;
}

int ParameterGroup::FUN_0047b1b0(int id)
{
    const ParameterValue *values = entries[id & 0xffff].values;
    if ((values[0].word & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        switch (values[38].word >> 3 & 7) {
        case 0:
        case 1:
            return 1;
        case 2:
            return 2;
        case 3:
        case 4:
        case 5:
            return 3;
        }
    }
    return 1;
}

// --- an item ----------------------------------------------------------------

ResearchItem *ResearchItem::construct()
{
    set_vftable(this, &vftable);
    field_1c = 0;
    field_20 = 0;
    field_28 = 0;
    field_30 = 0;
    field_34 = 0;
    return this;
}

void ResearchItem::destruct()
{
    set_vftable(this, &vftable);
    if (field_1c)
        deallocate(field_1c);
    if (field_20)
        deallocate(field_20);
    if (field_28)
        deallocate(field_28);
    if (field_34)
        deallocate(field_34);
    set_vftable(this, &ArrayRoot::vftable);
}

ResearchItem *ResearchItem::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_1c)
        deallocate(field_1c);
    if (field_20)
        deallocate(field_20);
    if (field_28)
        deallocate(field_28);
    if (field_34)
        deallocate(field_34);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchItem::FUN_00531910(Stream *stream)
{
    read(stream, field_4);
    read(stream, field_8);
    read(stream, field_c);
    read(stream, field_10);
    read(stream, field_14);
    read(stream, field_18);
    read_text(stream, field_1c);
    read_text(stream, field_20);
    read(stream, field_24);
    read_text(stream, field_28);
    read(stream, field_2c);
    read(stream, field_30);
    if (field_30 > 0) {
        field_34 = (int *)allocate_cleared(field_30 * sizeof *field_34);
        for (int i = 0; i < field_30; i++)
            read(stream, field_34[i]);
    }
    return 1;
}

int ResearchItem::FUN_00531b00(Stream *stream)
{
    write(stream, field_4);
    write(stream, field_8);
    write(stream, field_c);
    write(stream, field_10);
    write(stream, field_14);
    write(stream, field_18);
    write_text(stream, field_1c);
    write_text(stream, field_20);
    write(stream, field_24);
    write_text(stream, field_28);
    write(stream, field_2c);
    write(stream, field_30);
    if (field_30 > 0)
        for (int i = 0; i < field_30; i++)
            write(stream, field_34[i]);
    return 1;
}

// copy_text of a member, which VC6 knows the other members aren't
#define COPY_TEXT(field) \
    if (field) \
        deallocate(field);   \
    field = 0; \
    if (other->field) { \
        field = (char *)allocate_cleared(strlen(other->field) + 1); \
        strcpy(field, other->field); \
    }

ResearchItem *ResearchItem::FUN_00531d10(const ResearchItem *other)
{
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    field_10 = other->field_10;
    field_14 = other->field_14;
    field_18 = other->field_18;
    COPY_TEXT(field_1c);
    COPY_TEXT(field_20);
    field_24 = other->field_24;
    COPY_TEXT(field_28);
    field_2c = other->field_2c;
    field_30 = other->field_30;
    if (field_34)
        deallocate(field_34);
    field_34 = 0;
    if (field_30 > 0) {
        field_34 = (int *)allocate_cleared(field_30 * sizeof *field_34);
        for (int i = 0; i < field_30; i++)
            field_34[i] = other->field_34[i];
    }
    return this;
}

// How many levels are loaded
static __forceinline int levels()
{
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (g_levels[i])
            count++;
    return count;
}

int ResearchItem::FUN_00531eb0()
{
    if (levels() > 1)
        return field_c / DAT_00748e9c;
    return field_10 / DAT_00748e9c;
}

int ResearchItem::FUN_00531ef0()
{
    if (levels() > 1)
        return field_14;
    return field_18;
}

int ResearchItem::FUN_00531f20()
{
    if (levels() > 1)
        return field_14 * 1200 / DAT_00748e98;
    return field_18 * 1200 / DAT_00748e98;
}

// --- the arrays -------------------------------------------------------------

// The groups' and the items' elements made and given back
static __forceinline void construct_elements(ParameterGroup *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}
static __forceinline void destruct_elements(ParameterGroup *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0047aea0(0);
}
static __forceinline void construct_elements(ResearchItem *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}
static __forceinline void destruct_elements(ResearchItem *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// The schema's, plain words: MFC's loop of constructors is there, empty
template <class T>
static __forceinline void construct_words(T *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count--; elements++)
        ;
}
static __forceinline void construct_elements(Type_004bcda0 *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(Type_004bcda0 *, int)
{
}
static __forceinline void construct_elements(Type_004bd150 *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(Type_004bd150 *, int)
{
}

// An array's elements given back, and their memory
template <class A>
static __forceinline void remove_all(A *array)
{
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
}

__forceinline void Class_00732d04::destruct()
{
    set_vftable(this, &Class_00732d14::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
}

__forceinline void Class_00732cf4::destruct()
{
    set_vftable(this, &Class_00732d24::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
}

int Class_00732d04::FUN_004ba7d0(Stream *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this);
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        ParameterGroup group;
        ParameterGroup *it = &group;
        group.construct();
        if (!it->FUN_0047af00(stream))
            stream->status = STATUS_MISUSE;
        int n = this->count;
        FUN_004baab0(n + 1, -1, 1);
        elements[n].FUN_0047b0f0(&group);
        group.destruct();
    }
    return 1;
}

int Class_00732d04::FUN_004ba8c0(Stream *stream)
{
    write(stream, count);
    write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].FUN_0047b050(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void Class_00732d04::FUN_004baab0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00732d04::FUN_004bacf0()
{
    destruct();
}

Class_00732d04 *Class_00732d04::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00732cf4::FUN_004ba940(Stream *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this);
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        ResearchItem item;
        ResearchItem *it = &item;
        item.construct();
        if (!it->FUN_00531910(stream))
            stream->status = STATUS_MISUSE;
        int n = this->count;
        FUN_004bad40(n + 1, -1, 1);
        elements[n].FUN_00531d10(&item);
        item.destruct();
    }
    return 1;
}

int Class_00732cf4::FUN_004baa30(Stream *stream)
{
    write(stream, count);
    write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].FUN_00531b00(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void Class_00732cf4::FUN_004bad40(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00732cf4::FUN_004bafb0()
{
    destruct();
}

Class_00732cf4 *Class_00732cf4::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00732d38 *Class_00732d38::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00732d38::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00732d48 *Class_00732d48::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00732d48::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_00732d38::FUN_004bd970(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// --- the database -----------------------------------------------------------

// An array's constructor, inline
template <class A>
static __forceinline void empty_array(A *array)
{
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
    set_vftable(array, &A::vftable);
}

__forceinline void Class_00732ce4::destruct()
{
    set_vftable(this, &vftable);
    if (field_4) {
        for (unsigned bucket = 0; bucket < field_8; bucket++)
            for (Type_004ba660 *entry = field_4[bucket]; entry; entry = entry->field_0)
                destruct_strings(&entry->field_8, 1);
    }
    if (field_4)
        deallocate(field_4);
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14->free_chain();
    field_14 = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

Class_00732ce4 *Class_00732ce4::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00732cd4 *Class_00732cd4::construct()
{
    empty_array(&groups);
    empty_array(&items);
    field_2c.construct();
    set_vftable(&field_40, &Class_00732ce4::vftable);
    field_40.field_4 = 0;
    field_40.field_8 = 17;
    field_40.field_c = 0;
    field_40.field_10 = 0;
    field_40.field_14 = 0;
    field_40.field_18 = 10;
    set_vftable(this, &vftable);
    field_40.init_buckets(199);
    return this;
}

__forceinline void Class_00732cd4::destruct()
{
    set_vftable(this, &vftable);
    field_40.destruct();
    set_vftable(&field_2c, &Class_0072b690::vftable);
    if (field_2c.elements) {
        destruct_strings(field_2c.elements, field_2c.count);
        deallocate(field_2c.elements);
        field_2c.elements = 0;
    }
    set_vftable(&field_2c, &ArrayRoot::vftable);
    items.destruct();
    groups.destruct();
    set_vftable(this, &ArrayRoot::vftable);
}

void Class_00732cd4::FUN_004b9c00()
{
    destruct();
}

Class_00732cd4 *Class_00732cd4::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" HINSTANCE g_instance;        // the program's module, for its resources

extern "C" BOOL __stdcall FUN_004bd4e0(Class_00732cd4 *database);  // checked (src/params.cpp)

// The .par file, whose name is a resource string, read in the place of what's
// here and checked. Then where the special updates' group is, and the two
// groups its next two entries name.
int Class_00732cd4::FUN_004b9d40()
{
    ObjectStream stream;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof *file);
    stream.FUN_006eee00(file ? file->FUN_006f55b0(0x1403) : 0);
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    field_2c.FUN_004095a0(0, -1, 1);
    items.FUN_004bad40(0, -1, 1);
    groups.FUN_004baab0(0, -1, 1);
    if (!this->FUN_004ba160(&stream)) {
        stream.FUN_006eeed0();
        return 0;
    }
    char text[256];
    unsigned length = LoadStringA(g_instance, 0x1403, text, 255);
    ByteText name;
    name.make(text, length);
    field_2c.add(name.buffer->text);
    name.release();
    FUN_004ba3d0();
    FUN_004bd4e0(this);
    Type_004ba660 *entry = field_40.find("__SPECIAL_UPDATES_FIRST__");
    field_5c = entry ? entry->field_c : -1;
    field_60 = values((field_5c & 0xffff0000) + 1)[1].word;
    field_64 = values((field_5c & 0xffff0000) + 2)[1].word;
    stream.FUN_006eeed0();
    return 1;
}

// What the index holds for a file: its value and its id, or 0 and the null
// one
static __forceinline int value_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        return 0;
    }
    int value = entry.field_10;
    ((HeldReference &)entry.archive_id).FUN_006cde90();
    entry.entry_name.release();
    return value;
}

static __forceinline const GUID &id_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        entry.entry_name.buffer = 0;
        return DAT_00730960;
    }
    const GUID &id = entry.archive_id ? entry.archive_id->field_8 : DAT_00730960;
    if (entry.archive_id)
        entry.archive_id->less();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
    return id;
}

// The two of a .par file loaded, for a saved game (0x466e10); whether it has
// a value
extern "C" int __stdcall FUN_004b9f90(const ByteText *file, GUID *id, int *value)
{
    ByteText name;
    *value = value_of(resource_name(&name, 0x1401, g_empty_text, file->buffer->text)
                          ->buffer->text);
    name.release();
    *id = id_of(resource_name(&name, 0x1401, g_empty_text, file->buffer->text)
                    ->buffer->text);
    name.release();
    return *value != 0;
}

// A file after the first is read into arrays of its own, whose elements
// are added
int Class_00732cd4::FUN_004ba160(Stream *stream)
{
    int magic, version;
    Class_00732d04 groups;
    Class_00732cf4 items;
    Class_00732d04 *new_groups = &groups;
    Class_00732cf4 *new_items = &items;
    int i;
    empty_array(&groups);
    empty_array(&items);
    read(stream, magic);
    if (magic != PAR_MAGIC) {
        items.FUN_004bafb0();
        groups.FUN_004bacf0();
        return 0;
    }
    read(stream, version);
    if (this->groups.count == 0) {
        Class_00732d04 *own = &this->groups;
        if (!own->FUN_004ba7d0(stream))
            stream->status = STATUS_MISUSE;
    } else {
        if (!new_groups->FUN_004ba7d0(stream))
            stream->status = STATUS_MISUSE;
        int old = this->groups.count;
        this->groups.FUN_004baab0(old + groups.count, -1, 1);
        ParameterGroup *to = &this->groups.elements[old];
        const ParameterGroup *from = groups.elements;
        for (i = groups.count; i; i--)
            (to++)->FUN_0047b0f0(from++);
    }
    if (this->items.count == 0) {
        Class_00732cf4 *own = &this->items;
        if (!own->FUN_004ba940(stream))
            stream->status = STATUS_MISUSE;
    } else {
        if (!new_items->FUN_004ba940(stream))
            stream->status = STATUS_MISUSE;
        int old = this->items.count;
        this->items.FUN_004bad40(old + items.count, -1, 1);
        ResearchItem *to = &this->items.elements[old];
        const ResearchItem *from = items.elements;
        for (i = items.count; i; i--)
            (to++)->FUN_00531d10(from++);
    }
    items.destruct();
    groups.destruct();
    return 1;
}

int Class_00732cd4::FUN_004ba360(Stream *stream)
{
    write(stream, PAR_MAGIC);
    write(stream, PAR_VERSION);
    Class_00732d04 *groups = &this->groups;
    if (!groups->FUN_004ba8c0(stream))
        stream->status = STATUS_MISUSE;
    Class_00732cf4 *items = &this->items;
    if (!items->FUN_004baa30(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

// Every entry's name, with its id
int Class_00732cd4::FUN_004ba3d0()
{
    ByteText name;
    name.init();
    int groups = this->groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = &this->groups.elements[i];
        int entries = group->entry_count;
        for (int j = 0; j < entries; j++) {
            ParameterEntry *entry = group->entry((WORD)j);
            if (field_40.find(entry->field_4)) {
                name.release();
                return 0;
            }
            int id = (i << 16) + j;
            field_40.at(entry->field_4) = id;
        }
    }
    name.release();
    return 1;
}

int Class_00732cd4::FUN_004ba710(int index)
{
    return values((field_5c & 0xffff0000) + index)[1].word;
}

ParameterValue *Class_00732cd4::FUN_004ba750(int index)
{
    return values((field_60 & 0xffff0000) + index);
}

unsigned Class_00732cd4::FUN_004ba790(int index)
{
    return values((field_64 & 0xffff0000) + index)->word;
}

// --- the schema's static objects --------------------------------------------

// MFC's SetAtGrow, inline
template <class A, class T>
static __forceinline void set_at_grow(A *array, int index, const T &element)
{
    if (index >= array->count)
        array_set_size(array, index + 1, -1, 1);
    array->elements[index] = element;
}

Class_00732d58 *Class_00732d58::FUN_004bcda0(unsigned kind, unsigned size)
{
    Type_004bcda0 element;
    set_vftable(this, &vftable);
    element.field_0 = 0;
    element.field_4 = kind;
    element.field_8 = size;
    set_at_grow(&DAT_0076cec8, DAT_0076cec8.count, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bcf90(const char *name, unsigned type, unsigned size)
{
    Type_004bcda0 element;
    set_vftable(this, &vftable);
    element.field_0 = 1;
    element.field_4 = type;
    element.field_8 = size;
    set_at_grow(&DAT_0076cec8, DAT_0076cec8.count, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bd150(unsigned kind, unsigned name, unsigned id)
{
    Type_004bd150 element;
    set_vftable(this, &vftable);
    element.field_0 = 0;
    element.field_4 = kind;
    element.field_8 = name;
    element.field_c = id;
    set_at_grow(&DAT_0076ceb0, DAT_0076ceb0.count, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bd310(const char *of, unsigned type, unsigned name, unsigned id)
{
    Type_004bd150 element;
    set_vftable(this, &vftable);
    element.field_0 = 1;
    element.field_4 = type;
    element.field_8 = name;
    element.field_c = id;
    set_at_grow(&DAT_0076ceb0, DAT_0076ceb0.count, element);
    return this;
}

void Class_00732d58::destruct()
{
    set_vftable(this, &vftable);
}

Class_00732d58 *Class_00732d58::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The deleting destructors, a group's and its entries', one or a whole array
ParameterGroup *ParameterGroup::FUN_0047aea0(unsigned flags)
{
    set_vftable(this, &vftable);
    if (entries)
        entries->deleting_destructor(3);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

ParameterEntry *ParameterEntry::deleting_destructor(unsigned flags)
{
    if (flags & 2) {
        int *start = (int *)this - 1;
        int count = *start;
        ParameterEntry *entry = this + count;
        while (--count >= 0)
            (--entry)->destruct();
        if (flags & 1)
            deallocate(start);
        return (ParameterEntry *)start;
    }
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ParameterGroup::FUN_0047b230(unsigned id)
{
    const ParameterValue *values = entries[id & 0xffff].values;
    if ((values[0].word & OBJECT_VEHICLE) == OBJECT_VEHICLE)
        return values[38].word >> 3 & 7;
    return 0;
}
