// The index searched (src/index.h): names by a pattern, one after another,
// the name of an id, and what a name's file is stamped with.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "index.h"
#include "names.h"
#include "script.h"

// --- searches ---------------------------------------------------------------------

typedef Class_0073d0dc::Element Search;

enum { NO_SEARCH = -2, NO_MORE = -1 };

// MFC's ConstructElements and DestructElements for them
inline void construct_elements(Search *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        elements->field_0.field_0 = 0;
        elements->field_0.init();
    }
}
inline void destruct_elements(Search *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.FUN_006fe1f0(0);
}

// A search closed: once those after it are too, its place and theirs go
static __forceinline int close(Class_0073d0dc *searches, int search)
{
    if (search < 0 || search >= searches->field_8
        || searches->field_4[search].field_4 < Class_0073d0dc::FIRST)
        return NO_SEARCH;
    searches->field_4[search].field_4 = Class_0073d0dc::CLOSED;
    int count = searches->field_8;
    for (int i = search; i < count; i++)
        if (searches->field_4[i].field_4 != Class_0073d0dc::CLOSED)
            return NO_MORE;
    // MFC's RemoveAt
    count -= search;
    int after = searches->field_8 - count - search;
    Search *closed = &searches->field_4[search];
    for (int n = count; n; n--, closed++)
        closed->field_0.destroy();
    if (after)
        memcpy(&searches->field_4[search], &searches->field_4[search + count],
               after * sizeof(Search));
    searches->field_8 -= count;
    return NO_MORE;
}

int Type_006f6940::FUN_006fcd00(const char *pattern, Type_006fe590 *out)
{
    int search = 0;
    for (; search < field_4c.field_8; search++)
        if (field_4c.field_4[search].field_4 == Class_0073d0dc::FIRST)
            break;
    if (search == field_4c.field_8)
        array_set_size(&field_4c, search + 1);
    field_4c.field_4[search].field_0.assign(pattern);
    field_4c.field_4[search].field_4 = field_0.field_c ? Class_0073d0dc::FIRST : 0;
    if (!FUN_006fd0b0(search, out))
        return search;
    return close(&field_4c, search);
}

int Type_006f6940::FUN_006fd0b0(int search, Type_006fe590 *out)
{
    Type_006fe590 name;
    name.init();
    Type_006f67d0 entry;
    entry.field_c.field_0 = 0;
    entry.field_c.init();
    entry.field_14 = 0;
    int result = NO_SEARCH;
    if (search >= 0 && search < field_4c.field_8
        && field_4c.field_4[search].field_4 >= Class_0073d0dc::FIRST) {
        for (;;) {
            Search *place = &field_4c.field_4[search];
            if (!place->field_4) {
                result = NO_MORE;
                break;
            }
            Type_0073d10c *found = field_0.next((Type_0073d10c **)&place->field_4);
            name.ref(&found->field_8);
            entry.FUN_006f6890(&found->field_c);
            if (FUN_006f8320(name.field_0->field_c,
                             field_4c.field_4[search].field_0.field_0->field_c)) {
                out->ref(&name);
                result = 0;
                break;
            }
        }
    }
    entry.FUN_00408670();
    name.release();
    return result;
}

int Type_006f6940::FUN_006fd2d0(int search)
{
    return close(&field_4c, search);
}

// --- a name's id and stamp ----------------------------------------------------------

int Class_0073d0fc::FUN_006fdb10(GUID id, Type_006fe590 *name)
{
    Type_0073d0fc *entry = find(id);
    if (!entry)
        return 0;
    name->ref(&entry->field_18);
    return 1;
}

Type_006fe590 *Type_006f6940::FUN_006f7a70(Type_006fe590 *out, const GUID *id)
{
    Type_006fe590 name;
    name.init();
    Type_0073d0fc *entry = field_1c.find(*id);
    if (entry) {
        name.ref(&entry->field_18);
        return name.give_part(out);
    }
    out->make(DAT_00759e7c);
    name.release();
    return out;
}

// The stamp of the file the name is in: 0 without one
__int64 Type_006f6940::FUN_006f77c0(const char *name)
{
    Type_006f67d0 entry;
    entry.field_c.field_0 = 0;
    entry.field_c.init();
    entry.field_14 = 0;
    __int64 stamp = 0;
    if (field_0.lookup(name, &entry)) {
        if (entry.field_0 & ENTRY_ELSEWHERE) {
            Type_0073d0ec file;
            file.FUN_006f7790(&field_38.field_4[entry.field_18]);
            bool by_id = file.field_0.own()[0] == '>';
            file.field_0.release();
            Type_0073d0ec held;
            held.FUN_006f7790(&field_38.field_4[entry.field_18]);
            if (by_id) {
                Type_006fe590 other;
                GUID id = FUN_006fcc20(held.field_0.field_0->field_c + 1);
                other.init();
                if (field_1c.FUN_006fdb10(id, &other))
                    stamp = FUN_006f77c0(other.field_0->field_c);
                other.release();
            } else {
                stamp = FUN_006f77c0(held.field_0.field_0->field_c);
            }
            held.field_0.release();
        } else {
            const Type_0073d0ec *holds = &field_38.field_4[entry.field_18];
            Type_0073d0ec file;
            file.field_0.copy(&holds->field_0);
            stamp = holds->field_8;
            file.field_0.release();
        }
    }
    entry.FUN_00408670();
    return stamp;
}

// --- the destructors ------------------------------------------------------------------

inline void destruct_elements(Type_0073d0ec *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.destroy();
}

// An array's elements and room given back, its vtable the arrays' root's
template <class A>
static __forceinline void destroy_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}
static __forceinline void destroy_array(Class_0073d0cc *array)
{
    set_vftable(array, &Class_0073d0cc::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}
template <class M>
static __forceinline void destroy_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &Class_0072b394::vftable);
}

void Type_006f6940::FUN_006f7300()
{
    destroy_array(&field_64);
    field_60.destroy();
    destroy_array(&field_4c);
    destroy_array(&field_38);
    destroy_map(&field_1c);
    destroy_map(&field_0);
}

Class_0073d10c *Class_0073d10c::FUN_006fdcb0(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0fc *Class_0073d0fc::FUN_006fdd90(unsigned flags)
{
    destroy_map(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0ec *Class_0073d0ec::FUN_006fde20(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0dc *Class_0073d0dc::FUN_006fdea0(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0cc *Class_0073d0cc::FUN_006fdf20(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
