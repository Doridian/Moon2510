// The script language's types, natives, events and state functions made
// (src/scripttypes.h).
#include "scripttypes.h"

#ifdef PORT
#define TYPES_AFTER(result) types
#else
#define TYPES_AFTER(result) (&result + 1)
#endif

// --- a function's description -------------------------------------------------

__forceinline void Class_0073cecc::construct()
{
    Counted::construct();
    field_8.buffer = 0;
    field_8.init();
    field_c.object = 0;
    field_10.construct();
    field_38.object = 0;
}

// What it gives and takes, up to the 0 at the end of the types
__forceinline void Class_0073cecc::take_types(ScriptType *result, ScriptType **types)
{
    if (result) {
        field_c.hold(result);
        for (ScriptType *type = *types; type; type = *++types) {
            int index = field_10.count;
            array_set_size(&field_10, index + 1);
            field_10.elements[index].hold(type);
        }
    }
}

Class_0073cecc *__cdecl Class_0073cecc::FUN_006cdba0(const char *name, ScriptType *result,
                                                         TYPES)
{
    construct();
    set_vftable(this, &Class_0073cecc::vftable);
    field_8.assign(name);
    take_types(result, TYPES_AFTER(result));
    field_2c = 0;
    field_24 = -1;
    return this;
}

Class_0073cecc *__cdecl Class_0073cecc::FUN_006d1010(const char *name, ScriptType *result,
                                                         TYPES)
{
    construct();
    set_vftable(this, &Class_0073cf40::vftable);
    field_8.assign(name);
    take_types(result, TYPES_AFTER(result));
    field_2c = 0;
    field_24 = -1;
    return this;
}

Class_0073cecc *Class_0073cecc::LS_006e4490(unsigned flags)
{
    ((Class_0073cf5c *)this)->destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073cf5c *__cdecl Class_0073cf5c::FUN_006d13b0(const void *native, int flag,
                                                     const char *name, ScriptType *result, TYPES)
{
    construct();
    set_vftable(this, &Class_0073cf5c::vftable);
    field_30 = 0;
    field_34 = 0;
    field_8.assign(name);
    if (result) {
        field_c.hold(result);
        ScriptType **type_at = TYPES_AFTER(result);
        for (ScriptType *type = *type_at; type; type = *++type_at)
            field_10.add(type);
    }
    int index = DAT_00a66ce0.count;
    if (index >= DAT_00a66ce0.count)
        array_set_size(&DAT_00a66ce0, index + 1);
    DAT_00a66ce0.elements[index] = native;
    field_24 = index;
    field_2c = flag;
    return this;
}

void Class_0073cf5c::destruct()
{
    set_vftable(this, &Class_0073cf5c::vftable);
    field_38.destroy();
    set_vftable(&field_10, &LSClass_00770c30::vftable);
    if (field_10.elements) {
        HeldObject<ScriptType> *types = field_10.elements;
        for (int count = field_10.count; count; count--, types++)
            if (types->object)
                types->object->release_reference();
        deallocate(field_10.elements);
        field_10.elements = 0;
    }
    set_vftable(&field_10, &ArrayRoot::vftable);
    field_c.destroy();
    field_8.destroy();
    Counted::destruct();
}

Class_0073cf5c *Class_0073cf5c::FUN_006d1640(unsigned flags)
{
    set_vftable(this, &Class_0073cf5c::vftable);
    field_38.destroy();
    set_vftable(&field_10, &LSClass_00770c30::vftable);
    if (field_10.elements) {
        HeldObject<ScriptType> *types = field_10.elements;
        for (int count = field_10.count; count; count--, types++)
            if (types->object)
                types->object->release_reference();
        deallocate(field_10.elements);
        field_10.elements = 0;
    }
    set_vftable(&field_10, &ArrayRoot::vftable);
    field_c.destroy();
    field_8.destroy();
    Counted::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073cf5c *Class_0073cf5c::LS_007051d0()
{
    field_30 = 1;
    return this;
}

// --- a list of them -----------------------------------------------------------

Class_0073cf64 *Class_0073cf64::construct()
{
    Counted::construct();
    field_8.construct();
    set_vftable(this, &Class_0073cf64::vftable);
    return this;
}

Class_0073cf64 *Class_0073cf64::FUN_006d1830(unsigned flags)
{
    set_vftable(this, &Class_0073cf64::vftable);
    field_8.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a type -------------------------------------------------------------------

__forceinline void ScriptType::construct()
{
    Counted::construct();
    field_10.buffer = 0;
    field_10.init();
    field_14.object = 0;
    field_18.object = 0;
    field_1c.object = 0;
    field_20.object = 0;
    field_24.object = 0;
    field_28.object = 0;
    field_30.construct();
    field_4c.construct();
}

ScriptType *ScriptType::FUN_006d0250(int kind)
{
    construct();
    field_44 = 0;
    field_48 = 0;
    set_vftable(this, &ScriptType::vftable);
    field_8 = kind;
    field_c = 4;
    field_2c = -1;
    return this;
}

ScriptType *ScriptType::FUN_006ed670(const char *name, int kind)
{
    construct();
    set_vftable(this, &ScriptType::vftable);
    field_8 = kind;
    field_c = 4;
    field_10.assign(name);
    field_44 = 0;
    field_48 = 0;
    field_2c = -1;
    return this;
}

ScriptType *ScriptType::FUN_006ee9c0(int, ScriptType *of)
{
    construct();
    set_vftable(this, &ScriptType::vftable);
    field_8 = 5;
    field_28.hold(of);
    field_44 = 0;
    field_48 = 0;
    field_c = 4;
    field_2c = -1;
    return this;
}

void ScriptType::destruct()
{
    set_vftable(this, &ScriptType::vftable);
    field_4c.destroy();
    field_30.destroy();
    field_28.destroy();
    field_24.destroy();
    field_20.destroy();
    field_1c.destroy();
    field_18.destroy();
    field_14.destroy();
    field_10.destroy();
    Counted::destruct();
}

ScriptType *ScriptType::FUN_006d0220(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// Everything it holds let go of, and its base's the same way: they hold each
// other
void ScriptType::FUN_006ed880()
{
    field_14.let_go();
    field_18.let_go();
    field_1c.let_go();
    field_20.let_go();
    if (field_24)
        field_24->FUN_006ed880();
    field_24.let_go();
    if (field_30.elements) {
        destruct_elements(field_30.elements, field_30.count);
        deallocate(field_30.elements);
        field_30.elements = 0;
    }
    field_30.count = field_30.room = 0;
}

ScriptType *ScriptType::LS_007050b0(ScriptType *base)
{
    field_24.hold(base);
    return this;
}

// One more in a list, made with the first, which takes over its reference
static __forceinline void add(HeldObject<Class_0073cf64> &list, Class_0073cecc *function)
{
    if (!list) {
        Class_0073cf64 *made = (Class_0073cf64 *)allocate_cleared(sizeof(Class_0073cf64));
        list.take(made ? made->construct() : 0);
    }
    list->field_8.add(function);
    function->less();
}

ScriptType *ScriptType::FUN_006ee6e0(Class_0073cecc *state)
{
    add(field_1c, state);
    return this;
}

ScriptType *ScriptType::FUN_006ee790(Class_0073cecc *event)
{
    add(field_20, event);
    return this;
}

ScriptType *ScriptType::FUN_006ee630(Class_0073cecc *native)
{
    add(field_18, native);
    return this;
}

void ScriptType::LS_007051c0(int index)
{
    field_2c = index;
}

int ScriptType::LS_007051e0()
{
    return ++references;
}

// The types let go of: what each holds first, since they hold each other
extern "C" void FUN_006ed750()
{
    for (int i = 0; i < DAT_00a66cf8.count; i++) {
        ScriptType *type = DAT_00a66cf8.elements[i];
        if (type->field_14)
            type->field_14->release_reference();
        type->field_14.object = 0;
        if (type->field_18)
            type->field_18->release_reference();
        type->field_18.object = 0;
        type->field_1c.let_go();
        type->field_20.let_go();
        if (type->field_24)
            type->field_24->FUN_006ed880();
        type->field_24.let_go();
        type->field_30.FUN_006d1b10(0, -1, 1);
    }
    if (DAT_00a66cf8.elements) {
        HeldObject<ScriptType> *types = DAT_00a66cf8.elements;
        for (int count = DAT_00a66cf8.count; count; count--, types++)
            types->destruct();
        deallocate(DAT_00a66cf8.elements);
        DAT_00a66cf8.elements = 0;
    }
    DAT_00a66cf8.count = DAT_00a66cf8.room = 0;
}

// The stream the script natives read and write a running copy's variables
// through (src/natives_runtime.cpp)
extern "C" Stream *DAT_00a66d1c;

extern "C" void __stdcall FUN_006d1e20(Stream *stream)
{
    DAT_00a66d1c = stream;
}
