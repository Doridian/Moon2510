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
#include "state.h"

// The arrays while they're given back: only the vtables their destructors
// store
class ParameterGroupArrayBase {
public:
    static const Vftable vftable;
};
class ResearchItemArrayBase {
public:
    static const Vftable vftable;
};

// What an item's cost and time are divided by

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
    value_count = 0;
    value_kinds = 0;
    values = 0;
    name = 0;
    needed_item_count = 0;
    needed_items = 0;
    return this;
}

void ParameterEntry::destruct()
{
    set_vftable(this, &vftable);
    if (name)
        deallocate(name);
    if (needed_items)
        deallocate(needed_items);
    for (int i = 0; i < value_count; i++)
        if (value_kinds[i] != 0xff && value_kinds[i] && values[i].text)
            deallocate((char *)values[i].text);
    if (value_kinds)
        deallocate(value_kinds);
    if (values)
        deallocate(values);
    set_vftable(this, &ArrayRoot::vftable);
}

int ParameterEntry::read(Stream *stream)
{
    int i;
    read_text(stream, name);
    ::read(stream, needed_item_count);
    if (needed_item_count > 0) {
        needed_items = (unsigned *)allocate_cleared(needed_item_count * sizeof *needed_items);
        for (i = 0; i < needed_item_count; i++)
            ::read(stream, needed_items[i]);
    }
    ::read(stream, value_count);
    value_kinds = (BYTE *)allocate_cleared(value_count);
    for (i = 0; i < value_count; i++)
        ::read(stream, value_kinds[i]);
    values = (ParameterValue *)allocate_cleared(value_count * sizeof *values);
    for (i = 0; i < value_count; i++) {
        if (value_kinds[i]) {
            values[i].word = 0;
            read_value_text(stream, values[i]);
        } else
            ::read(stream, values[i].word);
    }
    return 1;
}

int ParameterEntry::write(Stream *stream)
{
    int i;
    write_text(stream, name);
    ::write(stream, needed_item_count);
    if (needed_item_count > 0)
        for (i = 0; i < needed_item_count; i++)
            ::write(stream, needed_items[i]);
    ::write(stream, value_count);
    for (i = 0; i < value_count; i++) {
        BYTE kind = value_kinds[i];
        stream->write(&kind, sizeof kind);
    }
    for (i = 0; i < value_count; i++) {
        if (value_kinds[i])
            write_text(stream, values[i].text);
        else
            ::write(stream, values[i].word);
    }
    return 1;
}

ParameterEntry *ParameterEntry::assign(const ParameterEntry *other)
{
    int i;
    copy_text(name, other->name);
    needed_item_count = other->needed_item_count;
    if (needed_items)
        deallocate(needed_items);
    needed_items = 0;
    if (needed_item_count > 0) {
        needed_items = (unsigned *)allocate_cleared(needed_item_count * sizeof *needed_items);
        for (i = 0; i < needed_item_count; i++)
            needed_items[i] = other->needed_items[i];
    }
    if (values && value_kinds)
        for (i = 0; i < value_count; i++)
            if (value_kinds[i] && values[i].text)
                deallocate((char *)values[i].text);
    value_count = other->value_count;
    if (value_kinds)
        deallocate(value_kinds);
    value_kinds = 0;
    if (value_count > 0) {
        value_kinds = (BYTE *)allocate_cleared(value_count);
        for (i = 0; i < value_count; i++)
            value_kinds[i] = other->value_kinds[i];
    }
    if (values)
        deallocate(values);
    values = 0;
    if (value_count > 0) {
        values = (ParameterValue *)allocate_cleared(value_count * sizeof *values);
        for (i = 0; i < value_count; i++) {
            if (value_kinds[i] && other->values[i].text) {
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

int ParameterGroup::read(Stream *stream)
{
    ::read(stream, side);
    ::read(stream, entry_type);
    ::read(stream, entry_count);
    entries = new_entries(entry_count);
    for (int i = 0; i < entry_count; i++)
        if (!entries[i].read(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

int ParameterGroup::write(Stream *stream)
{
    ::write(stream, side);
    ::write(stream, entry_type);
    ::write(stream, entry_count);
    for (int i = 0; i < entry_count; i++) {
        ParameterEntry *entry = &entries[i];
        if (!entry->write(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

ParameterGroup *ParameterGroup::assign(const ParameterGroup *other)
{
    side = other->side;
    entry_type = other->entry_type;
    entry_count = other->entry_count;
    if (entries)
        entries->deleting_destructor(3);
    entries = 0;
    if (entry_count > 0) {
        entries = new_entries(entry_count);
        for (int i = 0; i < entry_count; i++)
            entries[i].assign(&other->entries[i]);
    }
    return this;
}

int ParameterGroup::record_kind(int id)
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
    name = 0;
    field_20 = 0;
    mesh_name = 0;
    needed_item_count = 0;
    needed_items = 0;
    return this;
}

void ResearchItem::destruct()
{
    set_vftable(this, &vftable);
    if (name)
        deallocate(name);
    if (field_20)
        deallocate(field_20);
    if (mesh_name)
        deallocate(mesh_name);
    if (needed_items)
        deallocate(needed_items);
    set_vftable(this, &ArrayRoot::vftable);
}

ResearchItem *ResearchItem::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (name)
        deallocate(name);
    if (field_20)
        deallocate(field_20);
    if (mesh_name)
        deallocate(mesh_name);
    if (needed_items)
        deallocate(needed_items);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchItem::read(Stream *stream)
{
    ::read(stream, item_index);
    ::read(stream, race);
    ::read(stream, campaign_cost);
    ::read(stream, skirmish_cost);
    ::read(stream, campaign_time);
    ::read(stream, skirmish_time);
    read_text(stream, name);
    read_text(stream, field_20);
    ::read(stream, research_kind);
    read_text(stream, mesh_name);
    ::read(stream, mesh_pose);
    ::read(stream, needed_item_count);
    if (needed_item_count > 0) {
        needed_items = (int *)allocate_cleared(needed_item_count * sizeof *needed_items);
        for (int i = 0; i < needed_item_count; i++)
            ::read(stream, needed_items[i]);
    }
    return 1;
}

int ResearchItem::write(Stream *stream)
{
    ::write(stream, item_index);
    ::write(stream, race);
    ::write(stream, campaign_cost);
    ::write(stream, skirmish_cost);
    ::write(stream, campaign_time);
    ::write(stream, skirmish_time);
    write_text(stream, name);
    write_text(stream, field_20);
    ::write(stream, research_kind);
    write_text(stream, mesh_name);
    ::write(stream, mesh_pose);
    ::write(stream, needed_item_count);
    if (needed_item_count > 0)
        for (int i = 0; i < needed_item_count; i++)
            ::write(stream, needed_items[i]);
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

ResearchItem *ResearchItem::assign(const ResearchItem *other)
{
    item_index = other->item_index;
    race = other->race;
    campaign_cost = other->campaign_cost;
    skirmish_cost = other->skirmish_cost;
    campaign_time = other->campaign_time;
    skirmish_time = other->skirmish_time;
    COPY_TEXT(name);
    COPY_TEXT(field_20);
    research_kind = other->research_kind;
    COPY_TEXT(mesh_name);
    mesh_pose = other->mesh_pose;
    needed_item_count = other->needed_item_count;
    if (needed_items)
        deallocate(needed_items);
    needed_items = 0;
    if (needed_item_count > 0) {
        needed_items = (int *)allocate_cleared(needed_item_count * sizeof *needed_items);
        for (int i = 0; i < needed_item_count; i++)
            needed_items[i] = other->needed_items[i];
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

int ResearchItem::get_cost()
{
    if (levels() > 1)
        return campaign_cost / g_research_cost_divisor;
    return skirmish_cost / g_research_cost_divisor;
}

int ResearchItem::written_time()
{
    if (levels() > 1)
        return campaign_time;
    return skirmish_time;
}

int ResearchItem::get_time()
{
    if (levels() > 1)
        return campaign_time * 1200 / g_research_divisor;
    return skirmish_time * 1200 / g_research_divisor;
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
        elements->deleting_destructor(0);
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
static __forceinline void construct_elements(SizeRule *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(SizeRule *, int)
{
}
static __forceinline void construct_elements(NameRule *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(NameRule *, int)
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

__forceinline void ParameterGroupArray::destruct()
{
    set_vftable(this, &ParameterGroupArrayBase::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
}

__forceinline void ResearchItemArray::destruct()
{
    set_vftable(this, &ResearchItemArrayBase::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
}

int ParameterGroupArray::read(Stream *stream)
{
    int count = 0, grow = 0;
    ::read(stream, count);
    ::read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this);
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        ParameterGroup group;
        ParameterGroup *it = &group;
        group.construct();
        if (!it->read(stream))
            stream->status = STATUS_MISUSE;
        int n = this->count;
        set_size(n + 1, -1, 1);
        elements[n].assign(&group);
        group.destruct();
    }
    return 1;
}

int ParameterGroupArray::write(Stream *stream)
{
    ::write(stream, count);
    ::write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void ParameterGroupArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void ParameterGroupArray::destruct_called()
{
    destruct();
}

ParameterGroupArray *ParameterGroupArray::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchItemArray::read(Stream *stream)
{
    int count = 0, grow = 0;
    ::read(stream, count);
    ::read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this);
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        ResearchItem item;
        ResearchItem *it = &item;
        item.construct();
        if (!it->read(stream))
            stream->status = STATUS_MISUSE;
        int n = this->count;
        set_size(n + 1, -1, 1);
        elements[n].assign(&item);
        item.destruct();
    }
    return 1;
}

int ResearchItemArray::write(Stream *stream)
{
    ::write(stream, count);
    ::write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void ResearchItemArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void ResearchItemArray::destruct_called()
{
    destruct();
}

ResearchItemArray *ResearchItemArray::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

SizeRuleArray *SizeRuleArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &SizeRuleArray::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

NameRuleArray *NameRuleArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &NameRuleArray::vftable);
    remove_all(this);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void SizeRuleArray::FUN_004bd970(int size, int grow, int release)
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

__forceinline void ParameterNameTable::destruct()
{
    set_vftable(this, &vftable);
    if (buckets) {
        for (unsigned bucket = 0; bucket < bucket_count; bucket++)
            for (ParameterName *entry = buckets[bucket]; entry; entry = entry->next)
                destruct_strings(&entry->name, 1);
    }
    if (buckets)
        deallocate(buckets);
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks->free_chain();
    blocks = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

ParameterNameTable *ParameterNameTable::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

ParameterDatabase *ParameterDatabase::construct()
{
    empty_array(&groups);
    empty_array(&items);
    loaded_files.construct();
    set_vftable(&ids_by_name, &ParameterNameTable::vftable);
    ids_by_name.buckets = 0;
    ids_by_name.bucket_count = 17;
    ids_by_name.count = 0;
    ids_by_name.free_entries = 0;
    ids_by_name.blocks = 0;
    ids_by_name.block_size = 10;
    set_vftable(this, &vftable);
    ids_by_name.init_buckets(199);
    return this;
}

__forceinline void ParameterDatabase::destruct()
{
    set_vftable(this, &vftable);
    ids_by_name.destruct();
    set_vftable(&loaded_files, &ByteTextList::vftable);
    if (loaded_files.elements) {
        destruct_strings(loaded_files.elements, loaded_files.count);
        deallocate(loaded_files.elements);
        loaded_files.elements = 0;
    }
    set_vftable(&loaded_files, &ArrayRoot::vftable);
    items.destruct();
    groups.destruct();
    set_vftable(this, &ArrayRoot::vftable);
}

void ParameterDatabase::destruct_called()
{
    destruct();
}

ParameterDatabase *ParameterDatabase::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" HINSTANCE g_instance;        // the program's module, for its resources

extern "C" BOOL __stdcall check_schema(ParameterDatabase *database);  // checked (src/params.cpp)

// The .par file, whose name is a resource string, read in the place of what's
// here and checked. Then where the special updates' group is, and the two
// groups its next two entries name.
int ParameterDatabase::load_file()
{
    ObjectStream stream;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof *file);
    stream.construct_on(file ? file->construct_by_resource(0x1403) : 0);
    if (!stream.good()) {
        stream.destruct_called();
        return 0;
    }
    loaded_files.set_size(0, -1, 1);
    items.set_size(0, -1, 1);
    groups.set_size(0, -1, 1);
    if (!this->read(&stream)) {
        stream.destruct_called();
        return 0;
    }
    char text[256];
    unsigned length = LoadStringA(g_instance, 0x1403, text, 255);
    ByteText name;
    name.make(text, length);
    loaded_files.add(name.buffer->text);
    name.release();
    index_entry_names();
    check_schema(this);
    ParameterName *entry = ids_by_name.find("__SPECIAL_UPDATES_FIRST__");
    first_special_update = entry ? entry->entry_id : -1;
    first_special_mesh = values((first_special_update & 0xffff0000) + 1)[1].word;
    first_special_name = values((first_special_update & 0xffff0000) + 2)[1].word;
    stream.destruct_called();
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
    int value = entry.value;
    ((HeldReference &)entry.archive_id).let_go_called();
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
        return g_null_id;
    }
    const GUID &id = entry.archive_id ? entry.archive_id->id : g_null_id;
    if (entry.archive_id)
        entry.archive_id->less();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
    return id;
}

// The value and the id the index has for a .par file, which a saved game keeps;
// whether it has a value
extern "C" int __stdcall find_parameter_file(const ByteText *file, GUID *id, int *value)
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
int ParameterDatabase::read(Stream *stream)
{
    int magic, version;
    ParameterGroupArray groups;
    ResearchItemArray items;
    ParameterGroupArray *new_groups = &groups;
    ResearchItemArray *new_items = &items;
    int i;
    empty_array(&groups);
    empty_array(&items);
    ::read(stream, magic);
    if (magic != PAR_MAGIC) {
        items.destruct_called();
        groups.destruct_called();
        return 0;
    }
    ::read(stream, version);
    if (this->groups.count == 0) {
        ParameterGroupArray *own = &this->groups;
        if (!own->read(stream))
            stream->status = STATUS_MISUSE;
    } else {
        if (!new_groups->read(stream))
            stream->status = STATUS_MISUSE;
        int old = this->groups.count;
        this->groups.set_size(old + groups.count, -1, 1);
        ParameterGroup *to = &this->groups.elements[old];
        const ParameterGroup *from = groups.elements;
        for (i = groups.count; i; i--)
            (to++)->assign(from++);
    }
    if (this->items.count == 0) {
        ResearchItemArray *own = &this->items;
        if (!own->read(stream))
            stream->status = STATUS_MISUSE;
    } else {
        if (!new_items->read(stream))
            stream->status = STATUS_MISUSE;
        int old = this->items.count;
        this->items.set_size(old + items.count, -1, 1);
        ResearchItem *to = &this->items.elements[old];
        const ResearchItem *from = items.elements;
        for (i = items.count; i; i--)
            (to++)->assign(from++);
    }
    items.destruct();
    groups.destruct();
    return 1;
}

int ParameterDatabase::write(Stream *stream)
{
    ::write(stream, PAR_MAGIC);
    ::write(stream, PAR_VERSION);
    ParameterGroupArray *groups = &this->groups;
    if (!groups->write(stream))
        stream->status = STATUS_MISUSE;
    ResearchItemArray *items = &this->items;
    if (!items->write(stream))
        stream->status = STATUS_MISUSE;
    return 1;
}

// Every entry's name, with its id
int ParameterDatabase::index_entry_names()
{
    ByteText name;
    name.init();
    int groups = this->groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = &this->groups.elements[i];
        int entries = group->entry_count;
        for (int j = 0; j < entries; j++) {
            ParameterEntry *entry = group->entry((WORD)j);
            if (ids_by_name.find(entry->name)) {
                name.release();
                return 0;
            }
            int id = (i << 16) + j;
            ids_by_name.at(entry->name) = id;
        }
    }
    name.release();
    return 1;
}

int ParameterDatabase::special_entry_id(int index)
{
    return values((first_special_update & 0xffff0000) + index)[1].word;
}

ParameterValue *ParameterDatabase::special_mesh_values(int index)
{
    return values((first_special_mesh & 0xffff0000) + index);
}

unsigned ParameterDatabase::special_name(int index)
{
    return values((first_special_name & 0xffff0000) + index)->word;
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

ParameterRule *ParameterRule::construct_kind_size(unsigned kind, unsigned size)
{
    SizeRule element;
    set_vftable(this, &vftable);
    element.is_for_type = 0;
    element.kind_or_type = kind;
    element.struct_size = size;
    set_at_grow(&g_size_rules, g_size_rules.count, element);
    return this;
}

ParameterRule *ParameterRule::construct_type_size(const char *name, unsigned type, unsigned size)
{
    SizeRule element;
    set_vftable(this, &vftable);
    element.is_for_type = 1;
    element.kind_or_type = type;
    element.struct_size = size;
    set_at_grow(&g_size_rules, g_size_rules.count, element);
    return this;
}

ParameterRule *ParameterRule::construct_kind_name(unsigned kind, unsigned name, unsigned id)
{
    NameRule element;
    set_vftable(this, &vftable);
    element.is_for_type = 0;
    element.kind_or_type = kind;
    element.name_offset = name;
    element.id_offset = id;
    set_at_grow(&g_name_rules, g_name_rules.count, element);
    return this;
}

ParameterRule *ParameterRule::construct_type_name(const char *of, unsigned type, unsigned name, unsigned id)
{
    NameRule element;
    set_vftable(this, &vftable);
    element.is_for_type = 1;
    element.kind_or_type = type;
    element.name_offset = name;
    element.id_offset = id;
    set_at_grow(&g_name_rules, g_name_rules.count, element);
    return this;
}

void ParameterRule::destruct()
{
    set_vftable(this, &vftable);
}

ParameterRule *ParameterRule::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The deleting destructors, a group's and its entries', one or a whole array
ParameterGroup *ParameterGroup::deleting_destructor(unsigned flags)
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

int ParameterGroup::chassis_kind(unsigned id)
{
    const ParameterValue *values = entries[id & 0xffff].values;
    if ((values[0].word & OBJECT_VEHICLE) == OBJECT_VEHICLE)
        return values[38].word >> 3 & 7;
    return 0;
}
