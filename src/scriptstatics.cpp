// The scripts' objects that are there from the program's start to its end:
// the scripts loaded, the natives' functions, the types. Each is made by a
// function of its own that leaves its end with atexit, as the compiler does
// for a static; a bit says that it's over.
#include <stdlib.h>
#include <windows.h>
#include "script.h"
#include "scripttypes.h"

extern "C" BYTE DAT_00a66cb0;           // the scripts loaded are over
extern "C" BYTE DAT_00a66cd8;           // the natives' functions
extern "C" BYTE DAT_00a66d14;           // the types, a bit each

extern "C" void FUN_006ce810()
{
    if (DAT_00a66cb0 & 1)
        return;
    DAT_00a66cb0 |= 1;
    set_vftable(&DAT_00a66cb8, &Class_0073cedc::vftable);
    DAT_00a66cb8.remove_all();
    set_vftable(&DAT_00a66cb8, &ArrayRoot::vftable);
}
extern "C" void FUN_006ce7d0()
{
    set_vftable(&DAT_00a66cb8, &Class_0073cedc::vftable);
    DAT_00a66cb8.field_4 = 0;
    DAT_00a66cb8.field_8 = 17;
    DAT_00a66cb8.field_c = 0;
    DAT_00a66cb8.field_10 = 0;
    DAT_00a66cb8.field_14 = 0;
    DAT_00a66cb8.field_18 = 10;
    atexit(FUN_006ce810);
}

// --- the natives' functions -------------------------------------------------

static __forceinline void destroy(NativeTable *table)
{
    set_vftable(table, &LSClass_0075a9e4::vftable);
    if (table->elements) {
        deallocate(table->elements);
        table->elements = 0;
    }
    set_vftable(table, &ArrayRoot::vftable);
}
NativeTable *NativeTable::deleting_destructor(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
extern "C" void FUN_006d1360()
{
    if (DAT_00a66cd8 & 1)
        return;
    DAT_00a66cd8 |= 1;
    destroy(&DAT_00a66ce0);
}
extern "C" void FUN_006d1330()
{
    set_vftable(&DAT_00a66ce0, &LSClass_0075a9e4::vftable);
    DAT_00a66ce0.elements = 0;
    DAT_00a66ce0.grow_by = 0;
    DAT_00a66ce0.room = 0;
    DAT_00a66ce0.count = 0;
    atexit(FUN_006d1360);
}

// --- the types --------------------------------------------------------------

typedef HeldObjects<ScriptType, LSClass_00770c30> Types;

template <class Array>
static __forceinline void destroy_held_array(Array *array, const Vftable *table)
{
    set_vftable(array, table);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

LSClass_0075aa00 *LSClass_0075aa00::deleting_destructor(unsigned flags)
{
    destroy_held_array((HeldObjects<ScriptType, LSClass_0075aa00> *)this, &vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The other arrays' deleting destructors, which give nothing back
#define ARRAY_DELETED(type, as, deleting)                                       \
    void type::deleting(unsigned flags)                                         \
    {                                                                           \
        ((as *)this)->destroy();                                                \
        if (flags & 1)                                                          \
            deallocate(this);                                                   \
    }

typedef HeldObjects<ScriptType, LSClass_00770c30> HeldTypes;
ARRAY_DELETED(LSClass_00770c10, LSClass_00770c10, FUN_0061b400)
ARRAY_DELETED(LSClass_00770c20, LSClass_00770c20, FUN_0061b440)
ARRAY_DELETED(LSClass_00770c30, HeldTypes, deleting_destructor)

// A type that's kept, 0 at first
#define TYPE_KEPT(type, bit, made, destroyed)                                   \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        if (DAT_00a66d14 & bit)                                                 \
            return;                                                             \
        DAT_00a66d14 |= bit;                                                    \
        if (type.object)                                                        \
            type.object->less();                                                \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        type.object = 0;                                                        \
        atexit(destroyed);                                                      \
    }

TYPE_KEPT(DAT_00a66d18, 1, FUN_006d1940, FUN_006d1960)
TYPE_KEPT(DAT_00a66d10, 2, FUN_006d19a0, FUN_006d19c0)
TYPE_KEPT(DAT_00a66d0c, 4, FUN_006d1a00, FUN_006d1a20)

extern "C" void FUN_006d1a90()
{
    if (DAT_00a66d14 & 8)
        return;
    DAT_00a66d14 |= 8;
    destroy_held_array(&DAT_00a66cf8, &LSClass_00770c30::vftable);
}
extern "C" void FUN_006d1a60()
{
    set_vftable(&DAT_00a66cf8, &LSClass_00770c30::vftable);
    DAT_00a66cf8.elements = 0;
    DAT_00a66cf8.grow_by = 0;
    DAT_00a66cf8.room = 0;
    DAT_00a66cf8.count = 0;
    atexit(FUN_006d1a90);
}
