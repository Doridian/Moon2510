// The scripts' objects that are there from the program's start to its end:
// the scripts loaded, the natives' functions, the types. Each is made by a
// function of its own that leaves its end with atexit, as the compiler does
// for a static; a bit says that it's over.
#include <stdlib.h>
#include <windows.h>
#include "script.h"
#include "scripttypes.h"

extern "C" BYTE g_ended_loaded_scripts;  // the scripts loaded are over
extern "C" BYTE g_ended_natives;        // the natives' functions
extern "C" BYTE g_ended_script_types;   // the types, a bit each

extern "C" void destruct_loaded_scripts()
{
    if (g_ended_loaded_scripts & 1)
        return;
    g_ended_loaded_scripts |= 1;
    set_vftable(&g_loaded_scripts, &LoadedScriptTable::vftable);
    g_loaded_scripts.remove_all();
    set_vftable(&g_loaded_scripts, &ArrayRoot::vftable);
}
extern "C" void construct_loaded_scripts()
{
    set_vftable(&g_loaded_scripts, &LoadedScriptTable::vftable);
    g_loaded_scripts.buckets = 0;
    g_loaded_scripts.bucket_count = 17;
    g_loaded_scripts.count = 0;
    g_loaded_scripts.free_entries = 0;
    g_loaded_scripts.blocks = 0;
    g_loaded_scripts.block_size = 10;
    atexit(destruct_loaded_scripts);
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
extern "C" void destruct_natives()
{
    if (g_ended_natives & 1)
        return;
    g_ended_natives |= 1;
    destroy(&g_natives);
}
extern "C" void construct_natives()
{
    set_vftable(&g_natives, &LSClass_0075a9e4::vftable);
    g_natives.elements = 0;
    g_natives.grow_by = 0;
    g_natives.room = 0;
    g_natives.count = 0;
    atexit(destruct_natives);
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
ARRAY_DELETED(LSClass_00770c10, LSClass_00770c10, own_deleting)
ARRAY_DELETED(LSClass_00770c20, LSClass_00770c20, own_deleting)
ARRAY_DELETED(LSClass_00770c30, HeldTypes, deleting_destructor)

// A type that's kept, 0 at first
#define TYPE_KEPT(type, bit, made, destroyed)                                   \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        if (g_ended_script_types & bit)                                         \
            return;                                                             \
        g_ended_script_types |= bit;                                            \
        if (type.object)                                                        \
            type.object->less();                                                \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        type.object = 0;                                                        \
        atexit(destroyed);                                                      \
    }

TYPE_KEPT(g_integer_type, 1, construct_integer_type, destruct_integer_type)
TYPE_KEPT(g_integer_array_type, 2, construct_integer_array_type, destruct_integer_array_type)
TYPE_KEPT(g_string_type, 4, construct_string_type, destruct_string_type)

extern "C" void destruct_script_types()
{
    if (g_ended_script_types & 8)
        return;
    g_ended_script_types |= 8;
    destroy_held_array(&g_script_types, &LSClass_00770c30::vftable);
}
extern "C" void construct_script_types()
{
    set_vftable(&g_script_types, &LSClass_00770c30::vftable);
    g_script_types.elements = 0;
    g_script_types.grow_by = 0;
    g_script_types.room = 0;
    g_script_types.count = 0;
    atexit(destruct_script_types);
}
