// The live objects by their number (PlacedObject::object_number, src/unit.h): what the
// multiplayer game's messages call them by.
#ifndef E2150_OBJECTMAP_H
#define E2150_OBJECTMAP_H

#include <string.h>
#include "counted.h"
#include "collection.h"
#include "string.h"

class PlacedObject;

// How the map's functions let go of its values: inline, and in two forms
// out of line (src/lists.h)
struct ObjectNumberEntry {
    ObjectNumberEntry *next;            // the next in its bucket, or in the free list
    unsigned bucket_number;             // the number of its bucket
    unsigned object_number;             // the number
    CountedObject *object;              // the object, held
};

// The map, in the shape of MFC's CMap; the only one is g_objects_by_number
class ObjectNumberTable {
public:
    static const Vftable vftable;

    ObjectNumberTable *deleting_destructor(unsigned flags);  // the deleting destructor
    ObjectNumberEntry *new_entry();     // an entry, empty (MFC's NewAssoc)

    // MFC's Lookup
    __forceinline bool find(unsigned number, CountedObject *&object)
    {
        unsigned bucket;
        ObjectNumberEntry *entry = find_or_bucket(number, bucket);
        if (!entry)
            return false;
        object = entry->object;
        return true;
    }

    // MFC's operator[]
    __forceinline CountedObject *&at(unsigned number)
    {
        unsigned bucket;
        ObjectNumberEntry *entry = find_or_bucket(number, bucket);
        if (!entry) {
            if (!buckets)
                init_table(bucket_count);
            entry = new_entry();
            entry->bucket_number = bucket;
            entry->object_number = number;
            entry->next = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->object;
    }
    __forceinline ObjectNumberEntry *find_or_bucket(unsigned number, unsigned &bucket)
    {
        bucket = (number >> 4) % bucket_count;
        if (!buckets)
            return 0;
        for (ObjectNumberEntry *entry = buckets[bucket]; entry; entry = entry->next)
            if (entry->object_number == number)
                return entry;
        return 0;
    }
    __forceinline void init_table(unsigned size)
    {
        buckets = (ObjectNumberEntry **)allocate_cleared(size * sizeof *buckets);
        memset(buckets, 0, size * sizeof *buckets);
        bucket_count = size;
    }

    // An entry taken out (MFC's RemoveKey)
    template <class Release, class ReleaseAll>
    __forceinline void remove(unsigned number, Release *, ReleaseAll *all)
    {
        if (!buckets)
            return;
        ObjectNumberEntry **previous = &buckets[(number >> 4) % bucket_count];
        for (ObjectNumberEntry *entry = *previous; entry; entry = entry->next) {
            if (entry->object_number == number) {
                *previous = entry->next;
                CountedObject **value = &entry->object;
                for (int count = 1; count; count--, value++)
                    Release::let_go(value);
                entry->next = free_entries;
                free_entries = entry;
                if (--entry_count == 0)
                    remove_all(all);
                return;
            }
            previous = &entry->next;
        }
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    template <class Release>
    __forceinline void remove_all(Release *)
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (ObjectNumberEntry *entry = buckets[i]; entry; entry = entry->next) {
                    CountedObject **value = &entry->object;
                    for (int count = 1; count; count--, value++)
                        Release::let_go(value);
                }
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        entry_count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    Vftable *field_0;                   // the vtable
    ObjectNumberEntry **buckets;        // the buckets
    unsigned bucket_count;              // how many
    int entry_count;                    // the entries
    ObjectNumberEntry *free_entries;    // the free entries
    BlockLink *blocks;                  // the blocks
    int block_entries;                  // entries to a block
};
extern "C" ObjectNumberTable g_objects_by_number;

#endif
