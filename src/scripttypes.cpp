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
    FUN_006ffc90();
    field_8.field_0 = 0;
    field_8.init();
    field_c.field_0 = 0;
    field_10.construct();
    field_38.field_0 = 0;
}

// What it gives and takes, up to the 0 at the end of the types
__forceinline void Class_0073cecc::take_types(Class_0073cf38 *result, Class_0073cf38 **types)
{
    if (result) {
        field_c.hold(result);
        for (Class_0073cf38 *type = *types; type; type = *++types) {
            int index = field_10.field_8;
            array_set_size(&field_10, index + 1);
            field_10.field_4[index].hold(type);
        }
    }
}

Class_0073cecc *__cdecl Class_0073cecc::FUN_006cdba0(const char *name, Class_0073cf38 *result,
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

Class_0073cecc *__cdecl Class_0073cecc::FUN_006d1010(const char *name, Class_0073cf38 *result,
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
    ((Class_0073cf5c *)this)->FUN_006d1710();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073cf5c *__cdecl Class_0073cf5c::FUN_006d13b0(const void *native, int flag,
                                                     const char *name, Class_0073cf38 *result, TYPES)
{
    construct();
    set_vftable(this, &Class_0073cf5c::vftable);
    field_30 = 0;
    field_34 = 0;
    field_8.assign(name);
    if (result) {
        field_c.hold(result);
        Class_0073cf38 **type_at = TYPES_AFTER(result);
        for (Class_0073cf38 *type = *type_at; type; type = *++type_at)
            field_10.add(type);
    }
    int index = DAT_00a66ce0.field_8;
    if (index >= DAT_00a66ce0.field_8)
        array_set_size(&DAT_00a66ce0, index + 1);
    DAT_00a66ce0.field_4[index] = native;
    field_24 = index;
    field_2c = flag;
    return this;
}

void Class_0073cf5c::FUN_006d1710()
{
    set_vftable(this, &Class_0073cf5c::vftable);
    field_38.destroy();
    set_vftable(&field_10, &LSClass_00770c30::vftable);
    if (field_10.field_4) {
        HeldObject<Class_0073cf38> *types = field_10.field_4;
        for (int count = field_10.field_8; count; count--, types++)
            if (types->field_0)
                types->field_0->FUN_00462c20();
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    set_vftable(&field_10, &Class_0072b394::vftable);
    field_c.destroy();
    field_8.destroy();
    FUN_006ffcd0();
}

Class_0073cf5c *Class_0073cf5c::FUN_006d1640(unsigned flags)
{
    set_vftable(this, &Class_0073cf5c::vftable);
    field_38.destroy();
    set_vftable(&field_10, &LSClass_00770c30::vftable);
    if (field_10.field_4) {
        HeldObject<Class_0073cf38> *types = field_10.field_4;
        for (int count = field_10.field_8; count; count--, types++)
            if (types->field_0)
                types->field_0->FUN_00462c20();
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    set_vftable(&field_10, &Class_0072b394::vftable);
    field_c.destroy();
    field_8.destroy();
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073cf5c *Class_0073cf5c::LS_007051d0()
{
    field_30 = 1;
    return this;
}

// --- a list of them -----------------------------------------------------------

Class_0073cf64 *Class_0073cf64::FUN_006d1800()
{
    FUN_006ffc90();
    field_8.construct();
    set_vftable(this, &Class_0073cf64::vftable);
    return this;
}

Class_0073cf64 *Class_0073cf64::FUN_006d1830(unsigned flags)
{
    set_vftable(this, &Class_0073cf64::vftable);
    field_8.destroy();
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- a type -------------------------------------------------------------------

__forceinline void Class_0073cf38::construct()
{
    FUN_006ffc90();
    field_10.field_0 = 0;
    field_10.init();
    field_14.field_0 = 0;
    field_18.field_0 = 0;
    field_1c.field_0 = 0;
    field_20.field_0 = 0;
    field_24.field_0 = 0;
    field_28.field_0 = 0;
    field_30.construct();
    field_4c.construct();
}

Class_0073cf38 *Class_0073cf38::FUN_006d0250(int kind)
{
    construct();
    field_44 = 0;
    field_48 = 0;
    set_vftable(this, &Class_0073cf38::vftable);
    field_8 = kind;
    field_c = 4;
    field_2c = -1;
    return this;
}

Class_0073cf38 *Class_0073cf38::FUN_006ed670(const char *name, int kind)
{
    construct();
    set_vftable(this, &Class_0073cf38::vftable);
    field_8 = kind;
    field_c = 4;
    field_10.assign(name);
    field_44 = 0;
    field_48 = 0;
    field_2c = -1;
    return this;
}

Class_0073cf38 *Class_0073cf38::FUN_006ee9c0(int, Class_0073cf38 *of)
{
    construct();
    set_vftable(this, &Class_0073cf38::vftable);
    field_8 = 5;
    field_28.hold(of);
    field_44 = 0;
    field_48 = 0;
    field_c = 4;
    field_2c = -1;
    return this;
}

void Class_0073cf38::FUN_006ee4a0()
{
    set_vftable(this, &Class_0073cf38::vftable);
    field_4c.destroy();
    field_30.destroy();
    field_28.destroy();
    field_24.destroy();
    field_20.destroy();
    field_1c.destroy();
    field_18.destroy();
    field_14.destroy();
    field_10.destroy();
    FUN_006ffcd0();
}

Class_0073cf38 *Class_0073cf38::FUN_006d0220(unsigned flags)
{
    FUN_006ee4a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// Everything it holds let go of, and its base's the same way: they hold each
// other
void Class_0073cf38::FUN_006ed880()
{
    field_14.let_go();
    field_18.let_go();
    field_1c.let_go();
    field_20.let_go();
    if (field_24)
        field_24->FUN_006ed880();
    field_24.let_go();
    if (field_30.field_4) {
        destruct_elements(field_30.field_4, field_30.field_8);
        FUN_0071e2bc(field_30.field_4);
        field_30.field_4 = 0;
    }
    field_30.field_8 = field_30.field_c = 0;
}

Class_0073cf38 *Class_0073cf38::LS_007050b0(Class_0073cf38 *base)
{
    field_24.hold(base);
    return this;
}

// One more in a list, made with the first, which takes over its reference
static __forceinline void add(HeldObject<Class_0073cf64> &list, Class_0073cecc *function)
{
    if (!list) {
        Class_0073cf64 *made = (Class_0073cf64 *)FUN_006f32e0(sizeof(Class_0073cf64));
        list.take(made ? made->FUN_006d1800() : 0);
    }
    list->field_8.add(function);
    function->less();
}

Class_0073cf38 *Class_0073cf38::FUN_006ee6e0(Class_0073cecc *state)
{
    add(field_1c, state);
    return this;
}

Class_0073cf38 *Class_0073cf38::FUN_006ee790(Class_0073cecc *event)
{
    add(field_20, event);
    return this;
}

Class_0073cf38 *Class_0073cf38::FUN_006ee630(Class_0073cecc *native)
{
    add(field_18, native);
    return this;
}

void Class_0073cf38::LS_007051c0(int index)
{
    field_2c = index;
}

int Class_0073cf38::LS_007051e0()
{
    return ++field_4;
}

// The types let go of: what each holds first, since they hold each other
extern "C" void FUN_006ed750()
{
    for (int i = 0; i < DAT_00a66cf8.field_8; i++) {
        Class_0073cf38 *type = DAT_00a66cf8.field_4[i];
        if (type->field_14)
            type->field_14->FUN_00462c20();
        type->field_14.field_0 = 0;
        if (type->field_18)
            type->field_18->FUN_00462c20();
        type->field_18.field_0 = 0;
        type->field_1c.let_go();
        type->field_20.let_go();
        if (type->field_24)
            type->field_24->FUN_006ed880();
        type->field_24.let_go();
        type->field_30.FUN_006d1b10(0, -1, 1);
    }
    if (DAT_00a66cf8.field_4) {
        HeldObject<Class_0073cf38> *types = DAT_00a66cf8.field_4;
        for (int count = DAT_00a66cf8.field_8; count; count--, types++)
            types->FUN_006cde90();
        FUN_0071e2bc(DAT_00a66cf8.field_4);
        DAT_00a66cf8.field_4 = 0;
    }
    DAT_00a66cf8.field_8 = DAT_00a66cf8.field_c = 0;
}

// The stream the script natives read and write a running copy's variables
// through (src/natives_runtime.cpp)
extern "C" Class_0073d078 *DAT_00a66d1c;

extern "C" void __stdcall FUN_006d1e20(Class_0073d078 *stream)
{
    DAT_00a66d1c = stream;
}
