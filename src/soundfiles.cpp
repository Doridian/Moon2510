// The sounds' files: the sounds and the packs, each read once and found
// again by its name, and what each kind of part says with.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "address.h"
#include "console.h"
#include "counted.h"
#include "setsize.h"
#include "sound.h"
#include "collection.h"
#include "index.h"
#include "params.h"
#include "stream.h"

extern "C" unsigned __int64 game_clock();       // the clock
extern "C" int DAT_00a3e1f4;            // the console has its command

// --- the maps --------------------------------------------------------------

// MFC's CMap by a name, its value T (its elements' destructor empty)
template <class T>
class __declspec(novtable) NameMap {
public:
    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket
        ByteText field_8;               // the name
        T field_c;
    };

    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);

    __forceinline void construct()
    {
        buckets = 0;
        field_8 = 17;
        field_c = 0;
        field_10 = 0;
        field_14 = 0;
        field_18 = 10;
    }

    // MFC's GetAssocAt
    __forceinline Entry *find(const char *name, unsigned &bucket)
    {
        bucket = hash_ignoring_case(name) % field_8;
        if (buckets)
            for (Entry *entry = buckets[bucket]; entry; entry = entry->field_0)
                if (FUN_006ffdb0(&entry->field_8, &name))
                    return entry;
        return 0;
    }

    // MFC's Lookup
    __forceinline T *lookup(const char *name)
    {
        unsigned bucket;
        Entry *entry = find(name, bucket);
        return entry ? &entry->field_c : 0;
    }

    // MFC's operator []
    __forceinline T &at(const char *name)
    {
        unsigned bucket;
        Entry *entry = find(name, bucket);
        if (!entry) {
            if (!buckets) {
                unsigned size = field_8;
                buckets = (Entry **)allocate_cleared(size * sizeof(Entry *));
                memset(buckets, 0, size * sizeof(Entry *));
                field_8 = size;
            }
            if (!field_10) {
                BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
                Entry *free = (Entry *)(block + 1) + field_18 - 1;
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
            entry->field_4 = bucket;
            entry->field_8.assign(name);
            entry->field_0 = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->field_c;
    }

    // MFC's RemoveAll
    __forceinline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->field_0)
                    destruct_strings(&entry->field_8, 1);
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        field_c = 0;
        field_10 = 0;
        field_14->free_chain();
        field_14 = 0;
    }

    // MFC's RemoveKey
    __forceinline void remove(const char *name)
    {
        if (!buckets)
            return;
        Entry **previous = &buckets[hash_ignoring_case(name) % field_8];
        for (Entry *entry = *previous; entry; entry = entry->field_0) {
            if (FUN_006ffdb0(&entry->field_8, &name)) {
                *previous = entry->field_0;
                destruct_strings(&entry->field_8, 1);
                entry->field_0 = field_10;
                field_10 = entry;
                if (--field_c == 0)
                    remove_all();
                return;
            }
            previous = &entry->field_0;
        }
    }

    Entry **buckets;                    // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // the entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // entries to a block
};

// Where a sound goes on, and how far from its end, at 22050 a second
struct Type_0073cc5c {
    int operator=(int) { return 0; }    // made as it is

    int field_0;
    int field_4;
};

// The sounds read, by file (0x1c bytes; vtable 0x73cc4c)
class __declspec(novtable) Class_0073cc4c : public NameMap<Sound *> {
public:
    virtual Class_0073cc4c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// Where they go on (vtable 0x73cc5c)
class __declspec(novtable) Class_0073cc5c : public NameMap<Type_0073cc5c> {
public:
    virtual Class_0073cc5c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// The packs read (vtable 0x73cc6c)
class __declspec(novtable) Class_0073cc6c : public NameMap<Type_00676bd0 *> {
public:
    virtual Class_0073cc6c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// What's been found by the entries of the parameters (vtable 0x73cc2c): the
// same by number
class __declspec(novtable) Class_0073cc2c {
public:
    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket
        int field_8;                    // the parameters' entry
        MessageSoundArray *field_c;
    };

    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073cc2c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline Entry *find(int number, unsigned &bucket)
    {
        bucket = ((unsigned)number >> 4) % field_8;
        if (field_4)
            for (Entry *entry = field_4[bucket]; entry; entry = entry->field_0)
                if (entry->field_8 == number)
                    return entry;
        return 0;
    }

    __forceinline MessageSoundArray *&at(int number)
    {
        unsigned bucket;
        Entry *entry = find(number, bucket);
        if (!entry) {
            if (!field_4) {
                unsigned size = field_8;
                field_4 = (Entry **)allocate_cleared(size * sizeof(Entry *));
                memset(field_4, 0, size * sizeof(Entry *));
                field_8 = size;
            }
            if (!field_10) {
                BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
                Entry *free = (Entry *)(block + 1) + field_18 - 1;
                for (int i = field_18 - 1; i >= 0; i--, free--) {
                    free->field_0 = field_10;
                    field_10 = free;
                }
            }
            entry = field_10;
            field_10 = entry->field_0;
            field_c++;
            entry->field_8 = 0;
            entry->field_c = 0;
            entry->field_4 = bucket;
            entry->field_8 = number;
            entry->field_0 = field_4[bucket];
            field_4[bucket] = entry;
        }
        return entry->field_c;
    }

    __forceinline void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                    ;
        }
        if (field_4)
            deallocate(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->free_chain();
        field_14 = 0;
    }

    __forceinline void remove(int number)
    {
        if (!field_4)
            return;
        Entry **previous = &field_4[((unsigned)number >> 4) % field_8];
        for (Entry *entry = *previous; entry; entry = entry->field_0) {
            if (entry->field_8 == number) {
                *previous = entry->field_0;
                entry->field_0 = field_10;
                field_10 = entry;
                if (--field_c == 0)
                    remove_all();
                return;
            }
            previous = &entry->field_0;
        }
    }

    Entry **field_4;                    // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // the entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // entries to a block
};

extern "C" BYTE DAT_00a3e180;           // bit 0: the messages' map has ended
extern "C" Class_0073cc2c DAT_00a3e188;
extern "C" BYTE DAT_00a3e1a8;           // bit 0: the sounds', bit 1: where they go on
extern "C" Class_0073cc4c DAT_00a3e1d0;
extern "C" Class_0073cc5c DAT_00a3e1b0;
extern "C" BYTE DAT_00a3e1f0;           // bit 0: the packs'
extern "C" Class_0073cc6c DAT_00a3e1f8;

extern "C" void FUN_00675880();
extern "C" void FUN_00675fe0();
extern "C" void FUN_006760d0();
extern "C" void FUN_00676b20();
extern "C" void __stdcall FUN_00677420();

template <class M>
static __forceinline void end_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &ArrayRoot::vftable);
}

void Type_006775f0::construct()
{
    field_0 = 0;
}

// --- a sound's and a pack's ends ---------------------------------------------

static __forceinline void destruct_elements(Type_006775f0 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->release_reference();
}

static __forceinline void destruct_elements(Type_00675f70 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->FUN_00676bd0();
}

static __forceinline void construct_elements(Type_006775f0 *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static __forceinline void construct_elements(Type_00675f70 *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->field_0 = 0;
}

template <class A>
static __forceinline void end_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

static __forceinline void end_pack(Type_00676bd0 *pack)
{
    end_array(&pack->field_8);
    pack->field_4.release();
    pack->field_4.buffer = 0;
    deallocate(pack);
}

static __forceinline void end_messages(MessageSoundArray *messages)
{
    end_array(messages);
    deallocate(messages);
}

// --- what's said, by the parameters' entry --------------------------------------

extern "C" void FUN_00675840()
{
    set_vftable(&DAT_00a3e188, &Class_0073cc2c::vftable);
    DAT_00a3e188.field_4 = 0;
    DAT_00a3e188.field_8 = 17;
    DAT_00a3e188.field_c = 0;
    DAT_00a3e188.field_10 = 0;
    DAT_00a3e188.field_14 = 0;
    DAT_00a3e188.field_18 = 10;
    atexit(FUN_00675880);
}

extern "C" void FUN_00675880()
{
    if (!(DAT_00a3e180 & 1)) {
        DAT_00a3e180 |= 1;
        end_map(&DAT_00a3e188);
    }
}

int MessageSoundArray::release_reference()
{
    if (--field_14)
        return field_14;
    DAT_00a3e188.remove(field_18);
    end_messages(this);
    return 0;
}

extern "C" MessageSoundArray *__stdcall FUN_00675a30(int entry)
{
    unsigned bucket;
    if (Class_0073cc2c::Entry *known = DAT_00a3e188.find(entry, bucket)) {
        known->field_c->field_14++;
        return known->field_c;
    }
    MessageSoundArray *made = (MessageSoundArray *)allocate_cleared(sizeof(MessageSoundArray));
    if (made) {
        made->elements = 0;
        made->grow_by = 0;
        made->room = 0;
        made->count = 0;
        set_vftable(made, &MessageSoundArray::vftable);
        made->field_14 = 1;
    }
    if (made->FUN_00675c20(entry)) {
        DAT_00a3e188.at(entry) = made;
        return made;
    }
    if (made)
        end_messages(made);
    return 0;
}

int MessageSoundArray::FUN_00675c20(int entry)
{
    field_18 = entry;
    ParameterEntry *values = g_parameters.entry_by_id(field_18);
    int count = values->field_10;
    ADDRESS_FIELD(const char) *names = (ADDRESS_FIELD(const char) *)values->values;
    array_set_size(this, count, -1, 1);
    for (int i = 0; i < count; i++)
        if (names[i]) {
            Type_00676bd0 *pack = FUN_00676d50(names[i]);
            Type_00675f70 *slot = &elements[i];
            if (slot->field_0)
                slot->field_0->FUN_00676bd0();
            slot->field_0 = pack;
        }
    return 1;
}

Class_0073cc2c *Class_0073cc2c::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

MessageSoundArray *MessageSoundArray::deleting_destructor(unsigned flags)
{
    end_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Type_00675f70 *Type_00675f70::deleting_destructor(unsigned flags)
{
    if (field_0)
        field_0->FUN_00676bd0();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the sounds ------------------------------------------------------------------

extern "C" void FUN_00675fa0()
{
    set_vftable(&DAT_00a3e1d0, &Class_0073cc4c::vftable);
    DAT_00a3e1d0.construct();
    atexit(FUN_00675fe0);
}

extern "C" void FUN_00675fe0()
{
    if (!(DAT_00a3e1a8 & 1)) {
        DAT_00a3e1a8 |= 1;
        end_map(&DAT_00a3e1d0);
    }
}

extern "C" void FUN_00676090()
{
    set_vftable(&DAT_00a3e1b0, &Class_0073cc5c::vftable);
    DAT_00a3e1b0.construct();
    atexit(FUN_006760d0);
}

extern "C" void FUN_006760d0()
{
    if (!(DAT_00a3e1a8 & 2)) {
        DAT_00a3e1a8 |= 2;
        end_map(&DAT_00a3e1b0);
    }
}

int Class_0073cbd4::release_reference()
{
    if (--field_4)
        return field_4;
    DAT_00a3e1d0.remove(field_8.chars());
    deleting_destructor(1);
    return 0;
}

extern "C" Sound *__stdcall FUN_006762a0(const char *name)
{
    if (Sound **known = DAT_00a3e1d0.lookup(name)) {
        (*known)->field_4++;
        return *known;
    }
    Sound *made = (Sound *)allocate_cleared(sizeof(Sound));
    if (made) {
        made->field_4 = 1;
        made->field_8.buffer = 0;
        made->field_8.init();
        made->field_20 = 0;
        set_vftable(made, &Class_0073cbd4::vftable);
        made->field_c = 0;
        made->field_10 = 0;
        made->field_18 = 0;
        made->field_14 = 0;
        made->field_28 = 0;
        made->field_1c = 0;
    }
    made->field_8.assign(name);
    made->field_24 = 0;
    DAT_00a3e1d0.at(name) = made;
    if (Type_0073cc5c *loop = DAT_00a3e1b0.lookup(name)) {
        int from = loop->field_0;
        int before = loop->field_4;
        if (DAT_00a3e158 == 22050) {
            made->field_14 = from;
            made->field_18 = before;
        } else {
            made->field_14 = from * 2;
            made->field_18 = before * 2;
        }
    }
    return made->FUN_006765b0() ? made : 0;
}

// How a file of samples starts, and each of its parts
struct RiffFormat {
    WORD field_0;                       // the coding: 1, plain samples
    WORD field_2;                       // the channels
    DWORD field_4;                      // samples a second
    DWORD field_8;
    WORD field_c;                       // the bytes of all the channels' samples
    WORD field_e;
};

const DWORD RIFF_MARK = 0x46464952;     // four characters, the first lowest
const DWORD WAVE_MARK = 0x45564157;
const DWORD FORMAT_MARK = 0x20746d66;
const DWORD DATA_MARK = 0x61746164;

#define READ(value)                                                             \
    if (!stream.read(&value, sizeof value)->good())                             \
        break;

int Class_0073cbd4::FUN_006765b0()
{
    char path[260];
    if (DAT_00a3e158 == 22050)
        strcpy(path, "Wave22KH\\");
    else if (DAT_00a3e158 == 44100)
        strcpy(path, "Wave44KH\\");
    else
        return 0;
    strcat(path, field_8.chars());
    IndexedFile stream;
    stream.FUN_006f54f0();
    do {
        DWORD mark, size;
        RiffFormat format;
        if (!stream.open(path, 1))
            break;
        READ(mark)
        if (mark != RIFF_MARK)
            break;
        READ(size)
        DWORD kind;
        READ(kind)
        if (kind != WAVE_MARK)
            break;
        DWORD part;
        READ(part)
        if (part != FORMAT_MARK)
            break;
        field_24 = 1;
        READ(size)
        if (size != sizeof format)
            break;
        READ(format)
        DWORD next;
        READ(next)
        while (next != DATA_MARK) {
            if (!stream.read(&size, sizeof size)->good())
                goto failed;
            for (unsigned i = 0; i < size; i++) {
                BYTE skipped;
                if (!stream.read(&skipped, sizeof skipped)->good())
                    goto failed;
            }
            if (!stream.read(&next, sizeof next)->good())
                goto failed;
        }
        READ(size)
        if (format.field_0 != 1 || format.field_2 != 1 || format.field_4 != (DWORD)DAT_00a3e158
            || format.field_c != 2)
            break;
        short *samples = (short *)allocate_cleared(size + 7 & ~7);
        if (field_20)
            deallocate(field_20);
        field_20 = samples;
        if (!stream.read(samples, size)->good())
            break;
        field_c = size + 7 & ~7;
        field_10 = field_c >> 1;
        for (; size < field_c; size++)
            ((BYTE *)field_20)[size] = ((BYTE *)field_20)[field_c - 1];
        stream.FUN_006f5910();
        return 1;
    } while (0);
failed:
    stream.FUN_006f5910();
    return 0;
}

void Class_0073cbd4::FUN_00676910()
{
    if (field_20)
        deallocate(field_20);
    field_20 = 0;
    field_24 = 0;
}

Class_0073cc4c *Class_0073cc4c::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073cc5c *Class_0073cc5c::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the packs -------------------------------------------------------------------

static __forceinline int add_command()
{
    if (!Command().FUN_006f0600("Wavepack.ReloadAll", FUN_00677420)->add())
        return 0;
    return 1;
}

extern "C" void FUN_00676a60()
{
    DAT_00a3e1f4 = add_command();
}

extern "C" void FUN_00676ae0()
{
    set_vftable(&DAT_00a3e1f8, &Class_0073cc6c::vftable);
    DAT_00a3e1f8.construct();
    atexit(FUN_00676b20);
}

extern "C" void FUN_00676b20()
{
    if (!(DAT_00a3e1f0 & 1)) {
        DAT_00a3e1f0 |= 1;
        end_map(&DAT_00a3e1f8);
    }
}

int Type_00676bd0::FUN_00676bd0()
{
    if (--field_0)
        return field_0;
    DAT_00a3e1f8.remove(field_4.chars());
    end_pack(this);
    return 0;
}

extern "C" Type_00676bd0 *__stdcall FUN_00676d50(const char *name)
{
    if (Type_00676bd0 **known = DAT_00a3e1f8.lookup(name)) {
        (*known)->field_0++;
        return *known;
    }
    Type_00676bd0 *made = (Type_00676bd0 *)allocate_cleared(sizeof(Type_00676bd0));
    if (made) {
        made->field_0 = 1;
        made->field_4.buffer = 0;
        made->field_4.init();
        made->field_8.elements = 0;
        made->field_8.grow_by = 0;
        made->field_8.room = 0;
        made->field_8.count = 0;
        set_vftable(&made->field_8, &Class_0073cc7c::vftable);
    }
    if (!made->FUN_00677000(name)) {
        if (made)
            end_pack(made);
        return 0;
    }
    DAT_00a3e1f8.at(name) = made;
    return made;
}

// How a pack's file starts (0x18 bytes)
struct PackHeader {
    DWORD field_0;                      // "WPK\0"
    int field_4;                        // 0
    int field_8;                        // the sounds of the first lot,
    int field_c;                        // the second
    int field_10;                       // and the third
    int field_14;                       // the bytes that follow: for each its volume (4
                                        // bytes) and its file's name, ended by a 0
};

const DWORD PACK_MARK = 0x4b5057;

int Type_00676bd0::FUN_00677000(const char *name)
{
    field_4.assign(name);
    IndexedFile stream;
    stream.FUN_006f54f0();
    PackHeader header;
    if (FUN_006f5980(&stream, "sounds", "%s.wpk", name)
        && stream.read(&header, sizeof header)->good()
        && header.field_0 == PACK_MARK && header.field_4 == 0) {
        field_1c = header.field_8;
        field_20 = header.field_c;
        field_24 = header.field_10;
        array_set_size(&field_8, header.field_8 + header.field_c + header.field_10, -1, 1);
        char *text = (char *)allocate_cleared(header.field_14 + 1);
        if (stream.read(text, header.field_14)->good()) {
            char *from = text;
            for (int i = 0; i < field_8.count; i++) {
                int volume;
                memcpy(&volume, from, sizeof volume);
                from += sizeof volume;
                field_8.elements[i].field_4 = volume;
                Type_006775f0 *slot = &field_8.elements[i];
                Sound *sound = FUN_006762a0(from);
                if (slot->field_0)
                    slot->field_0->release_reference();
                slot->field_0 = sound;
                while (*from)
                    from++;
                from++;
            }
            if (text)
                deallocate(text);
            stream.FUN_006f5910();
            return 1;
        }
    }
    stream.FUN_006f5910();
    return 0;
}

Sound *Type_00676bd0::FUN_006773b0(unsigned *volume, int lot)
{
    srand((unsigned)game_clock());
    unsigned index = 0;
    switch (lot) {
    case 0:
        index = (unsigned)rand() % (unsigned)field_1c;
        break;
    case 1:
        index = (unsigned)rand() % (unsigned)field_20 + field_1c;
        break;
    case 2:
        index = (unsigned)rand() % (unsigned)field_24 + field_1c + field_20;
        break;
    }
    *volume = field_8.elements[index].field_4;
    return field_8.elements[index].field_0;
}

// Every pack read again
extern "C" void __stdcall FUN_00677420()
{
    typedef Class_0073cc6c::Entry Entry;
    Entry *position = DAT_00a3e1f8.field_c ? (Entry *)-1 : 0;
    while (position) {
        ByteText name;
        name.init();
        Entry *entry = position;
        if (entry == (Entry *)-1) {
            for (unsigned i = 0; i < DAT_00a3e1f8.field_8; i++)
                if ((entry = DAT_00a3e1f8.buckets[i]) != 0)
                    break;
        }
        Entry *following = entry->field_0;
        if (!following) {
            for (unsigned i = entry->field_4 + 1; i < DAT_00a3e1f8.field_8; i++)
                if ((following = DAT_00a3e1f8.buckets[i]) != 0)
                    break;
        }
        position = following;
        name.ref(&entry->field_8);
        Type_00676bd0 *pack = entry->field_c;
        pack->FUN_00677000(pack->field_4.chars());
        name.release();
    }
}

Class_0073cc6c *Class_0073cc6c::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073cc7c *Class_0073cc7c::deleting_destructor(unsigned flags)
{
    end_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
