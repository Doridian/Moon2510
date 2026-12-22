// The live objects by their number (+0x6c, src/unit.h): what the
// multiplayer game's messages call them by (0x54c2a0 finds one).
#ifndef E2150_OBJECTMAP_H
#define E2150_OBJECTMAP_H

#include <string.h>
#include "counted.h"
#include "collection.h"
#include "string.h"

class Class_007372b8;

// How the map's functions let go of its values: inline, and in two forms
// out of line (src/lists.h)
struct Type_007372a8 {
    Type_007372a8 *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash: a sixteenth of the number
    unsigned field_8;                   // the number
    Class_0073d150 *field_c;            // the object, held
};

// The map (the shape of MFC's CMap; the static at 0x789cd0, made by
// 0x5463c0 with 17 buckets and blocks of 10)
class Class_007372a8 {
public:
    static const Vftable vftable;

    Class_007372a8 *FUN_0054c310(unsigned flags);   // slot 3, the deleting destructor
    Type_007372a8 *FUN_0054c3f0();      // an entry, empty (MFC's NewAssoc)

    // MFC's Lookup
    __forceinline bool find(unsigned number, Class_0073d150 *&object)
    {
        unsigned bucket;
        Type_007372a8 *entry = find_or_bucket(number, bucket);
        if (!entry)
            return false;
        object = entry->field_c;
        return true;
    }

    // MFC's operator[]
    __forceinline Class_0073d150 *&at(unsigned number)
    {
        unsigned bucket;
        Type_007372a8 *entry = find_or_bucket(number, bucket);
        if (!entry) {
            if (!field_4)
                init_table(field_8);
            entry = FUN_0054c3f0();
            entry->field_4 = bucket;
            entry->field_8 = number;
            entry->field_0 = field_4[bucket];
            field_4[bucket] = entry;
        }
        return entry->field_c;
    }
    __forceinline Type_007372a8 *find_or_bucket(unsigned number, unsigned &bucket)
    {
        bucket = (number >> 4) % field_8;
        if (!field_4)
            return 0;
        for (Type_007372a8 *entry = field_4[bucket]; entry; entry = entry->field_0)
            if (entry->field_8 == number)
                return entry;
        return 0;
    }
    __forceinline void init_table(unsigned size)
    {
        field_4 = (Type_007372a8 **)FUN_006f32e0(size * sizeof *field_4);
        memset(field_4, 0, size * sizeof *field_4);
        field_8 = size;
    }

    // An entry taken out (MFC's RemoveKey)
    template <class Release, class ReleaseAll>
    __forceinline void remove(unsigned number, Release *, ReleaseAll *all)
    {
        if (!field_4)
            return;
        Type_007372a8 **previous = &field_4[(number >> 4) % field_8];
        for (Type_007372a8 *entry = *previous; entry; entry = entry->field_0) {
            if (entry->field_8 == number) {
                *previous = entry->field_0;
                Class_0073d150 **value = &entry->field_c;
                for (int count = 1; count; count--, value++)
                    Release::let_go(value);
                entry->field_0 = field_10;
                field_10 = entry;
                if (--field_c == 0)
                    remove_all(all);
                return;
            }
            previous = &entry->field_0;
        }
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    template <class Release>
    __forceinline void remove_all(Release *)
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Type_007372a8 *entry = field_4[i]; entry; entry = entry->field_0) {
                    Class_0073d150 **value = &entry->field_c;
                    for (int count = 1; count; count--, value++)
                        Release::let_go(value);
                }
        }
        if (field_4)
            FUN_0071e2bc(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }

    Vftable *field_0;                   // the vtable
    Type_007372a8 **field_4;            // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // the entries
    Type_007372a8 *field_10;            // the free entries
    Type_006ffe20 *field_14;            // the blocks
    int field_18;                       // entries to a block
};
extern "C" Class_007372a8 DAT_00789cd0;

#endif
