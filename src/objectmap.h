// The live objects by their number (+0x6c, src/unit.h): what the
// multiplayer game's messages call them by (FUN_0054c2a0 finds one).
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
    unsigned field_4;                   // its hash: a sixteenth of the number
    unsigned field_8;                   // the number
    CountedObject *field_c;             // the object, held
};

// The map (the shape of MFC's CMap; the static at g_objects_by_number, made by
// FUN_005463c0 with 17 buckets and blocks of 10)
class ObjectNumberTable {
public:
    static const Vftable vftable;

    ObjectNumberTable *FUN_0054c310(unsigned flags);  // slot 3, the deleting destructor
    ObjectNumberEntry *FUN_0054c3f0();  // an entry, empty (MFC's NewAssoc)

    // MFC's Lookup
    __forceinline bool find(unsigned number, CountedObject *&object)
    {
        unsigned bucket;
        ObjectNumberEntry *entry = find_or_bucket(number, bucket);
        if (!entry)
            return false;
        object = entry->field_c;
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
            entry = FUN_0054c3f0();
            entry->field_4 = bucket;
            entry->field_8 = number;
            entry->next = buckets[bucket];
            buckets[bucket] = entry;
        }
        return entry->field_c;
    }
    __forceinline ObjectNumberEntry *find_or_bucket(unsigned number, unsigned &bucket)
    {
        bucket = (number >> 4) % bucket_count;
        if (!buckets)
            return 0;
        for (ObjectNumberEntry *entry = buckets[bucket]; entry; entry = entry->next)
            if (entry->field_8 == number)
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
            if (entry->field_8 == number) {
                *previous = entry->next;
                CountedObject **value = &entry->field_c;
                for (int count = 1; count; count--, value++)
                    Release::let_go(value);
                entry->next = free_entries;
                free_entries = entry;
                if (--field_c == 0)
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
                    CountedObject **value = &entry->field_c;
                    for (int count = 1; count; count--, value++)
                        Release::let_go(value);
                }
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        field_c = 0;
        free_entries = 0;
        field_14->free_chain();
        field_14 = 0;
    }

    Vftable *field_0;                   // the vtable
    ObjectNumberEntry **buckets;        // the buckets
    unsigned bucket_count;              // how many
    int field_c;                        // the entries
    ObjectNumberEntry *free_entries;    // the free entries
    BlockLink *field_14;                // the blocks
    int field_18;                       // entries to a block
};
extern "C" ObjectNumberTable g_objects_by_number;

#endif
