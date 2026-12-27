// The sounds' files (src/sound.h). Three things are read once and found again
// for as long as somebody holds them: a sound (load_sound: a .wav), a pack of them
// (load_sound_pack: a .wpk, docs/FORMATS.md), and the packs an entry of the
// parameters has its messages said with (load_message_sounds). A sound's samples
// are only in memory while it plays.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "fixedtext.h"
#include "address.h"
#include "console.h"
#include "counted.h"
#include "setsize.h"
#include "sound.h"
#include "collection.h"
#include "index.h"
#include "params.h"
#include "stream.h"
#include "../port/runtime/filefaults.h"

extern "C" unsigned __int64 game_clock();
extern "C" int g_wavepack_reload_added;  // the console has Wavepack.ReloadAll

// --- the maps --------------------------------------------------------------

// MFC's CMap by a name, its value T (its elements' destructor empty)
template <class T>
class NameMap {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket;                // which bucket it's in
        ByteText name;
        T value;
    };

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);

    inline void construct()
    {
        buckets = 0;
        bucket_count = 17;
        count = 0;
        free_entries = 0;
        blocks = 0;
        block_size = 10;
    }

    // MFC's GetAssocAt
    inline Entry *find(const char *name, unsigned &bucket)
    {
        bucket = hash_ignoring_case(name) % bucket_count;
        if (buckets)
            for (Entry *entry = buckets[bucket]; entry; entry = entry->next)
                if (is_same_text(&entry->name, &name))
                    return entry;
        return 0;
    }

    // MFC's Lookup
    inline T *lookup(const char *name)
    {
        unsigned bucket;
        Entry *entry = find(name, bucket);
        return entry ? &entry->value : 0;
    }

    // MFC's operator []
    inline T &at(const char *name)
    {
        unsigned bucket;
        Entry *entry = find(name, bucket);
        if (!entry) {
            if (!buckets) {
                unsigned size = bucket_count;
                buckets = (Entry **)allocate_cleared(size * sizeof(Entry *));
                memset(buckets, 0, size * sizeof(Entry *));
                bucket_count = size;
            }
            if (!free_entries) {
                BlockLink *block = add_pool_block(&blocks, block_size, sizeof(Entry));
                Entry *free = (Entry *)(block + 1) + block_size - 1;
                for (int i = block_size - 1; i >= 0; i--, free--) {
                    free->next = free_entries;
                    free_entries = free;
                }
            }
            entry = free_entries;
            free_entries = entry->next;
            count++;
            construct_strings(&entry->name, 1);
            entry->value = 0;
            entry->bucket = bucket;
            entry->name.assign(name);
            entry->next = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->value;
    }

    // MFC's RemoveAll
    inline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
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

    // MFC's RemoveKey
    inline void remove(const char *name)
    {
        if (!buckets)
            return;
        Entry **previous = &buckets[hash_ignoring_case(name) % bucket_count];
        for (Entry *entry = *previous; entry; entry = entry->next) {
            if (is_same_text(&entry->name, &name)) {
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

    Entry **buckets;                    // the first entry of each
    unsigned bucket_count;
    int count;                          // how many entries
    Entry *free_entries;
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // entries to a block
};

// How a sound is played again and again, at 22050 samples a second
struct SoundLoop {
    int operator=(int) { return 0; }    // made as it is

    int start;                          // the sample it goes on from,
    int margin;                         // and how many before its end it does
};

// The sounds read, by file (0x1c bytes; vtable 0x75a6d4)
class SoundMap : public NameMap<Sound *> {
public:
    virtual SoundMap *deleting_destructor(unsigned flags);        // the deleting destructor

    static const Vftable vftable;
};

// Where those go on that are played again and again (vtable 0x75a6e4)
class SoundLoopMap : public NameMap<SoundLoop> {
public:
    virtual SoundLoopMap *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;
};

// The packs read (vtable 0x75a6f4)
class SoundPackMap : public NameMap<SoundPack *> {
public:
    virtual SoundPackMap *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;
};

// What's been found by the entries of the parameters (vtable 0x75a6b4): the
// same by number
class EntrySoundMap {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket;                // which bucket it's in
        int entry_id;                   // the parameters' entry
        MessageSoundArray *sounds;
    };

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual EntrySoundMap *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    inline Entry *find(int number, unsigned &bucket)
    {
        bucket = ((unsigned)number >> 4) % bucket_count;
        if (buckets)
            for (Entry *entry = buckets[bucket]; entry; entry = entry->next)
                if (entry->entry_id == number)
                    return entry;
        return 0;
    }

    inline MessageSoundArray *&at(int number)
    {
        unsigned bucket;
        Entry *entry = find(number, bucket);
        if (!entry) {
            if (!buckets) {
                unsigned size = bucket_count;
                buckets = (Entry **)allocate_cleared(size * sizeof(Entry *));
                memset(buckets, 0, size * sizeof(Entry *));
                bucket_count = size;
            }
            if (!free_entries) {
                BlockLink *block = add_pool_block(&blocks, block_size, sizeof(Entry));
                Entry *free = (Entry *)(block + 1) + block_size - 1;
                for (int i = block_size - 1; i >= 0; i--, free--) {
                    free->next = free_entries;
                    free_entries = free;
                }
            }
            entry = free_entries;
            free_entries = entry->next;
            count++;
            entry->entry_id = 0;
            entry->sounds = 0;
            entry->bucket = bucket;
            entry->entry_id = number;
            entry->next = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->sounds;
    }

    inline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
                    ;
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    inline void remove(int number)
    {
        if (!buckets)
            return;
        Entry **previous = &buckets[((unsigned)number >> 4) % bucket_count];
        for (Entry *entry = *previous; entry; entry = entry->next) {
            if (entry->entry_id == number) {
                *previous = entry->next;
                entry->next = free_entries;
                free_entries = entry;
                if (--count == 0)
                    remove_all();
                return;
            }
            previous = &entry->next;
        }
    }

    Entry **buckets;                    // the first entry of each
    unsigned bucket_count;
    int count;                          // how many entries
    Entry *free_entries;
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // entries to a block
};

// Which of the statics here have been let go of already, a bit for each
extern "C" BYTE g_ended_entry_sounds_static;  // bit 0: g_entry_sounds
extern "C" EntrySoundMap g_entry_sounds;
extern "C" BYTE g_ended_sound_file_statics;  // bit 0: g_sounds, bit 1: g_sound_loops
extern "C" SoundMap g_sounds;
extern "C" SoundLoopMap g_sound_loops;
extern "C" BYTE g_ended_sound_packs_static;  // bit 0: g_sound_packs
extern "C" SoundPackMap g_sound_packs;

extern "C" void destruct_entry_sounds();
extern "C" void destruct_sounds();
extern "C" void destruct_sound_loops();
extern "C" void destruct_sound_packs();
extern "C" void wavepack_reload_command();

template <class M>
static inline void end_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &ArrayRoot::vftable);
}

void PackSound::construct()
{
    sound = 0;
}

// --- a sound's and a pack's ends ---------------------------------------------

static inline void destruct_elements(PackSound *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->sound)
            elements->sound->release_reference();
}

static inline void destruct_elements(HeldSoundPack *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->pack)
            elements->pack->release_reference();
}

static inline void construct_elements(PackSound *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static inline void construct_elements(HeldSoundPack *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->pack = 0;
}

template <class A>
static inline void end_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

static inline void end_pack(SoundPack *pack)
{
    end_array(&pack->sounds);
    pack->name.release();
    pack->name.buffer = 0;
    deallocate(pack);
}

static inline void end_messages(MessageSoundArray *messages)
{
    end_array(messages);
    deallocate(messages);
}

// --- what's said, by the parameters' entry --------------------------------------

extern "C" void construct_entry_sounds()
{
    set_vftable(&g_entry_sounds, &EntrySoundMap::vftable);
    g_entry_sounds.buckets = 0;
    g_entry_sounds.bucket_count = 17;
    g_entry_sounds.count = 0;
    g_entry_sounds.free_entries = 0;
    g_entry_sounds.blocks = 0;
    g_entry_sounds.block_size = 10;
    atexit(destruct_entry_sounds);
}

extern "C" void destruct_entry_sounds()
{
    if (!(g_ended_entry_sounds_static & 1)) {
        g_ended_entry_sounds_static |= 1;
        end_map(&g_entry_sounds);
    }
}

int MessageSoundArray::release_reference()
{
    if (--references)
        return references;
    g_entry_sounds.remove(entry);
    end_messages(this);
    return 0;
}

extern "C" MessageSoundArray *load_message_sounds(int entry)
{
    unsigned bucket;
    if (EntrySoundMap::Entry *known = g_entry_sounds.find(entry, bucket)) {
        known->sounds->references++;
        return known->sounds;
    }
    MessageSoundArray *made = (MessageSoundArray *)allocate_cleared(sizeof(MessageSoundArray));
    if (made) {
        made->elements = 0;
        made->grow_by = 0;
        made->room = 0;
        made->count = 0;
        set_vftable(made, &MessageSoundArray::vftable);
        made->references = 1;
    }
    if (made->find_packs(entry)) {
        g_entry_sounds.at(entry) = made;
        return made;
    }
    if (made)
        end_messages(made);
    return 0;
}

// The entry's values are the packs' names, by message
int MessageSoundArray::find_packs(int entry)
{
    this->entry = entry;
    ParameterEntry *values = g_parameters.entry_by_id(this->entry);
    int count = values->value_count;
    array_set_size(this, count, -1, 1);
    for (int i = 0; i < count; i++)
        if (const char *name = values->values[i].text) {
            SoundPack *pack = load_sound_pack(name);
            HeldSoundPack *slot = &elements[i];
            if (slot->pack)
                slot->pack->release_reference();
            slot->pack = pack;
        }
    return 1;
}

EntrySoundMap *EntrySoundMap::deleting_destructor(unsigned flags)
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

HeldSoundPack *HeldSoundPack::deleting_destructor(unsigned flags)
{
    if (pack)
        pack->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the sounds ------------------------------------------------------------------

extern "C" void construct_sounds()
{
    set_vftable(&g_sounds, &SoundMap::vftable);
    g_sounds.construct();
    atexit(destruct_sounds);
}

extern "C" void destruct_sounds()
{
    if (!(g_ended_sound_file_statics & 1)) {
        g_ended_sound_file_statics |= 1;
        end_map(&g_sounds);
    }
}

extern "C" void construct_sound_loops()
{
    set_vftable(&g_sound_loops, &SoundLoopMap::vftable);
    g_sound_loops.construct();
    atexit(destruct_sound_loops);
}

extern "C" void destruct_sound_loops()
{
    if (!(g_ended_sound_file_statics & 2)) {
        g_ended_sound_file_statics |= 2;
        end_map(&g_sound_loops);
    }
}

int SoundSamples::release_reference()
{
    if (--references)
        return references;
    g_sounds.remove(file_name.chars());
    deleting_destructor(1);
    return 0;
}

extern "C" Sound *load_sound(const char *name)
{
    if (Sound **known = g_sounds.lookup(name)) {
        (*known)->references++;
        return *known;
    }
    Sound *made = (Sound *)allocate_cleared(sizeof(Sound));
    if (made) {
        made->references = 1;
        made->file_name.buffer = 0;
        made->file_name.init();
        made->samples = 0;
        set_vftable(made, &SoundSamples::vftable);
        made->byte_count = 0;
        made->sample_count = 0;
        made->loop_margin = 0;
        made->loop_start = 0;
        made->playing_count = 0;
        made->is_track = 0;
    }
    made->file_name.assign(name);
    made->is_loaded = 0;
    g_sounds.at(name) = made;
    if (SoundLoop *loop = g_sound_loops.lookup(name)) {
        int from = loop->start;
        int before = loop->margin;
        if (g_sample_rate == 22050) {
            made->loop_start = from;
            made->loop_margin = before;
        } else {
            made->loop_start = from * 2;
            made->loop_margin = before * 2;
        }
    }
    return made->load_file() ? made : 0;
}

// The format a .wav file has its samples in, WAVEFORMATEX' first 16 bytes. Those the
// game has must be plain samples of 16 bits, one channel, at g_sample_rate
struct RiffFormat {
    WORD coding;                        // 1: plain samples
    WORD channel_count;
    DWORD sample_rate;                  // samples a second
    DWORD bytes_a_second;
    WORD block_size;                    // the bytes of a sample, of all channels
    WORD sample_bits;
};

const DWORD RIFF_MARK = 0x46464952;     // four characters each, the first lowest
const DWORD WAVE_MARK = 0x45564157;
const DWORD FORMAT_MARK = 0x20746d66;
const DWORD DATA_MARK = 0x61746164;

// A value read, or the reading given up
#define READ(value)                                                             \
    if (!stream.read(&value, sizeof value)->good())                             \
        break;

// Its samples read, from the directory for the speed they're played at, and made up
// to a whole number of 8 bytes for the mixers
int SoundSamples::load_file()
{
    FixedText<260> path;
    if (g_sample_rate == 22050)
        path.add("Wave22KH\\");
    else if (g_sample_rate == 44100)
        path.add("Wave44KH\\");
    else
        return 0;
    // a text's mark may name any (Window::lay_out_text)
    path.add(file_name.chars());
    if (!path.is_whole())
        return 0;
    IndexedFile stream;
    stream.construct_called();
    bool is_there = false;
    do {
        DWORD mark, size;
        RiffFormat format;
        if (!stream.open(path.chars(), 1))
            break;
        is_there = true;
        moon_no_fault();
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
        is_loaded = 1;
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
        if (format.coding != 1 || format.channel_count != 1 || format.sample_rate != (DWORD)g_sample_rate
            || format.block_size != 2) {
            moon_fault("its samples aren't plain ones of 16 bits, one channel, at the game's rate");
            break;
        }
        if (!stream.holds(size, 1)) {
            moon_fault("it has fewer samples than it says");
            break;
        }
        short *samples = (short *)allocate_cleared(size + 7 & ~7);
        if (this->samples)
            deallocate(this->samples);
        this->samples = samples;
        if (!stream.read(samples, size)->good())
            break;
        byte_count = size + 7 & ~7;
        sample_count = byte_count >> 1;
        for (; size < byte_count; size++)
            ((BYTE *)this->samples)[size] = ((BYTE *)this->samples)[byte_count - 1];
        stream.destruct_called();
        return 1;
    } while (0);
failed:
    if (is_there) {
        moon_file_refused(path.chars());
        is_loaded = 1;                  // as much as it can be: it isn't read again each time
    }
    if (samples)
        deallocate(samples);
    samples = 0;
    byte_count = sample_count = 0;
    stream.destruct_called();
    return 0;
}

void SoundSamples::free_samples()
{
    if (samples)
        deallocate(samples);
    samples = 0;
    is_loaded = 0;
}

SoundMap *SoundMap::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

SoundLoopMap *SoundLoopMap::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the packs -------------------------------------------------------------------

static inline int add_command()
{
    if (!Command().set_function("Wavepack.ReloadAll", wavepack_reload_command)->add())
        return 0;
    return 1;
}

extern "C" void add_wavepack_reload_command()
{
    g_wavepack_reload_added = add_command();
}

extern "C" void construct_sound_packs()
{
    set_vftable(&g_sound_packs, &SoundPackMap::vftable);
    g_sound_packs.construct();
    atexit(destruct_sound_packs);
}

extern "C" void destruct_sound_packs()
{
    if (!(g_ended_sound_packs_static & 1)) {
        g_ended_sound_packs_static |= 1;
        end_map(&g_sound_packs);
    }
}

int SoundPack::release_reference()
{
    if (--references)
        return references;
    g_sound_packs.remove(name.chars());
    end_pack(this);
    return 0;
}

extern "C" SoundPack *load_sound_pack(const char *name)
{
    if (SoundPack **known = g_sound_packs.lookup(name)) {
        (*known)->references++;
        return *known;
    }
    SoundPack *made = (SoundPack *)allocate_cleared(sizeof(SoundPack));
    if (made) {
        made->references = 1;
        made->name.buffer = 0;
        made->name.init();
        made->sounds.elements = 0;
        made->sounds.grow_by = 0;
        made->sounds.room = 0;
        made->sounds.count = 0;
        set_vftable(&made->sounds, &PackSoundArray::vftable);
    }
    if (!made->read_pack(name)) {
        if (made)
            end_pack(made);
        return 0;
    }
    g_sound_packs.at(name) = made;
    return made;
}

// How a pack's file starts (0x18 bytes)
struct PackHeader {
    DWORD mark;                         // PACK_MARK
    int version;                        // 0
    int first_lot_count;                // how many sounds the first lot has,
    int second_lot_count;               // the second
    int third_lot_count;                // and the third
    int names_size;                     // the bytes that follow: for each its volume (4
                                        // bytes) and its file's name, ended by a 0
};

const DWORD PACK_MARK = 0x4b5057;       // "WPK\0"

int SoundPack::read_pack(const char *name)
{
    this->name.assign(name);
    IndexedFile stream;
    stream.construct_called();
    PackHeader header;
    moon_no_fault();
    bool is_there = open_formatted_name(&stream, "sounds", "%s.wpk", name);
    // Each sound has 5 bytes of the names at least, so there aren't more than that
    const int MOST = 0x10000;
    if (is_there
        && stream.read(&header, sizeof header)->good()
        && (header.mark == PACK_MARK && header.version == 0 || moon_fault("it isn't a sound pack"))
        && (header.names_size >= 0 && stream.holds((unsigned)header.names_size, 1)
            && header.first_lot_count >= 0 && header.first_lot_count < MOST
            && header.second_lot_count >= 0 && header.second_lot_count < MOST
            && header.third_lot_count >= 0 && header.third_lot_count < MOST
            && header.first_lot_count + header.second_lot_count + header.third_lot_count <= header.names_size / 5
            || moon_fault("it has fewer sounds than it says"))) {
        first_lot_count = header.first_lot_count;
        second_lot_count = header.second_lot_count;
        third_lot_count = header.third_lot_count;
        array_set_size(&sounds, header.first_lot_count + header.second_lot_count + header.third_lot_count, -1,
                       1);
        char *text = (char *)allocate_cleared(header.names_size + 1);
        if (stream.read(text, header.names_size)->good()) {
            char *from = text;
            for (int i = 0; i < sounds.count; i++) {
                if (text + header.names_size - from < 5)
                    break;              // (the others stay without a sound)
                int volume;
                memcpy(&volume, from, sizeof volume);
                from += sizeof volume;
                sounds.elements[i].volume = volume;
                PackSound *slot = &sounds.elements[i];
                Sound *sound = load_sound(from);
                if (slot->sound)
                    slot->sound->release_reference();
                slot->sound = sound;
                while (*from)
                    from++;
                from++;
            }
            if (text)
                deallocate(text);
            stream.destruct_called();
            return 1;
        }
        first_lot_count = second_lot_count = third_lot_count = 0;
        deallocate(text);
    }
    if (is_there)
        moon_file_refused(name);
    stream.destruct_called();
    return 0;
}

// (srand is the C library's: the simulation has random numbers of its own)
Sound *SoundPack::choose_sound(unsigned *volume, int lot)
{
    srand((unsigned)game_clock());
    // a lot without sounds: the original divides by 0
    if (!(lot == 0 ? first_lot_count : lot == 1 ? second_lot_count : lot == 2 ? third_lot_count : 1))
        return 0;
    unsigned index = 0;
    switch (lot) {
    case 0:
        index = (unsigned)rand() % (unsigned)first_lot_count;
        break;
    case 1:
        index = (unsigned)rand() % (unsigned)second_lot_count + first_lot_count;
        break;
    case 2:
        index = (unsigned)rand() % (unsigned)third_lot_count + first_lot_count + second_lot_count;
        break;
    }
    *volume = sounds.elements[index].volume;
    return sounds.elements[index].sound;
}

// Every pack read again from its file, for who changes them while the game runs
extern "C" void wavepack_reload_command()
{
    typedef SoundPackMap::Entry Entry;
    Entry *position = g_sound_packs.count ? (Entry *)-1 : 0;
    while (position) {
        ByteText name;
        name.init();
        Entry *entry = position;
        if (entry == (Entry *)-1) {
            for (unsigned i = 0; i < g_sound_packs.bucket_count; i++)
                if ((entry = g_sound_packs.buckets[i]) != 0)
                    break;
        }
        Entry *following = entry->next;
        if (!following) {
            for (unsigned i = entry->bucket + 1; i < g_sound_packs.bucket_count; i++)
                if ((following = g_sound_packs.buckets[i]) != 0)
                    break;
        }
        position = following;
        name.ref(&entry->name);
        SoundPack *pack = entry->value;
        pack->read_pack(pack->name.chars());
        name.release();
    }
}

SoundPackMap *SoundPackMap::deleting_destructor(unsigned flags)
{
    end_map(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

PackSoundArray *PackSoundArray::deleting_destructor(unsigned flags)
{
    end_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
