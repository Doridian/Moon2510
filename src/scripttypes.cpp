// The script language's types, natives, events and state functions made
// (src/scripttypes.h).
#include "scripttypes.h"

#ifdef PORT
#define TYPES_AFTER(result) types
#else
#define TYPES_AFTER(result) (&result + 1)
#endif

// --- a function's description -------------------------------------------------

__forceinline void ScriptFunctionType::construct()
{
    Counted::construct();
    name.buffer = 0;
    name.init();
    result_type.object = 0;
    argument_types.construct();
    field_38.object = 0;
}

// What it gives and takes, up to the 0 at the end of the types
__forceinline void ScriptFunctionType::take_types(ScriptType *result, ScriptType **types)
{
    if (result) {
        result_type.hold(result);
        for (ScriptType *type = *types; type; type = *++types) {
            int index = argument_types.count;
            array_set_size(&argument_types, index + 1);
            argument_types.elements[index].hold(type);
        }
    }
}

ScriptFunctionType *__cdecl ScriptFunctionType::construct_event(const char *name, ScriptType *result,
                                                         TYPES)
{
    construct();
    set_vftable(this, &ScriptFunctionType::vftable);
    this->name.assign(name);
    take_types(result, TYPES_AFTER(result));
    native_flag = 0;
    native_index = -1;
    return this;
}

ScriptFunctionType *__cdecl ScriptFunctionType::construct_state_function(const char *name, ScriptType *result,
                                                         TYPES)
{
    construct();
    set_vftable(this, &StateFunctionVtable::vftable);
    this->name.assign(name);
    take_types(result, TYPES_AFTER(result));
    native_flag = 0;
    native_index = -1;
    return this;
}

ScriptFunctionType *ScriptFunctionType::own_deleting_destructor(unsigned flags)
{
    ((NativeFunction *)this)->destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

NativeFunction *__cdecl NativeFunction::construct_native(const void *native, int flag,
                                                         const char *name, ScriptType *result, TYPES)
{
    construct();
    set_vftable(this, &NativeFunction::vftable);
    field_30 = 0;
    field_34 = 0;
    this->name.assign(name);
    if (result) {
        result_type.hold(result);
        ScriptType **type_at = TYPES_AFTER(result);
        for (ScriptType *type = *type_at; type; type = *++type_at)
            argument_types.add(type);
    }
    int index = g_natives.count;
    if (index >= g_natives.count)
        array_set_size(&g_natives, index + 1);
    g_natives.elements[index] = native;
    native_index = index;
    native_flag = flag;
    return this;
}

void NativeFunction::destruct()
{
    set_vftable(this, &NativeFunction::vftable);
    field_38.destroy();
    set_vftable(&argument_types, &LSClass_00770c30::vftable);
    if (argument_types.elements) {
        HeldObject<ScriptType> *types = argument_types.elements;
        for (int count = argument_types.count; count; count--, types++)
            if (types->object)
                types->object->release_reference();
        deallocate(argument_types.elements);
        argument_types.elements = 0;
    }
    set_vftable(&argument_types, &ArrayRoot::vftable);
    result_type.destroy();
    name.destroy();
    Counted::destruct();
}

NativeFunction *NativeFunction::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &NativeFunction::vftable);
    field_38.destroy();
    set_vftable(&argument_types, &LSClass_00770c30::vftable);
    if (argument_types.elements) {
        HeldObject<ScriptType> *types = argument_types.elements;
        for (int count = argument_types.count; count; count--, types++)
            if (types->object)
                types->object->release_reference();
        deallocate(argument_types.elements);
        argument_types.elements = 0;
    }
    set_vftable(&argument_types, &ArrayRoot::vftable);
    result_type.destroy();
    name.destroy();
    Counted::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

NativeFunction *NativeFunction::LS_007051d0()
{
    field_30 = 1;
    return this;
}

// --- a list of them -----------------------------------------------------------

FunctionList *FunctionList::construct()
{
    Counted::construct();
    functions.construct();
    set_vftable(this, &FunctionList::vftable);
    return this;
}

FunctionList *FunctionList::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &FunctionList::vftable);
    functions.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a type -------------------------------------------------------------------

__forceinline void ScriptType::construct()
{
    Counted::construct();
    name.buffer = 0;
    name.init();
    field_14.object = 0;
    natives.object = 0;
    state_functions.object = 0;
    events.object = 0;
    base_type.object = 0;
    element_type.object = 0;
    field_30.construct();
    field_4c.construct();
}

ScriptType *ScriptType::construct_unnamed(int kind)
{
    construct();
    field_44 = 0;
    field_48 = 0;
    set_vftable(this, &ScriptType::vftable);
    value_kind = kind;
    value_size = 4;
    type_index = -1;
    return this;
}

ScriptType *ScriptType::construct_named(const char *name, int kind)
{
    construct();
    set_vftable(this, &ScriptType::vftable);
    value_kind = kind;
    value_size = 4;
    this->name.assign(name);
    field_44 = 0;
    field_48 = 0;
    type_index = -1;
    return this;
}

ScriptType *ScriptType::construct_array(int, ScriptType *of)
{
    construct();
    set_vftable(this, &ScriptType::vftable);
    value_kind = 5;
    element_type.hold(of);
    field_44 = 0;
    field_48 = 0;
    value_size = 4;
    type_index = -1;
    return this;
}

void ScriptType::destruct()
{
    set_vftable(this, &ScriptType::vftable);
    field_4c.destroy();
    field_30.destroy();
    element_type.destroy();
    base_type.destroy();
    events.destroy();
    state_functions.destroy();
    natives.destroy();
    field_14.destroy();
    name.destroy();
    Counted::destruct();
}

ScriptType *ScriptType::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// Everything it holds let go of, and its base's the same way: they hold each
// other
void ScriptType::let_go_of_all()
{
    field_14.let_go();
    natives.let_go();
    state_functions.let_go();
    events.let_go();
    if (base_type)
        base_type->let_go_of_all();
    base_type.let_go();
    if (field_30.elements) {
        destruct_elements(field_30.elements, field_30.count);
        deallocate(field_30.elements);
        field_30.elements = 0;
    }
    field_30.count = field_30.room = 0;
}

ScriptType *ScriptType::set_base(ScriptType *base)
{
    base_type.hold(base);
    return this;
}

// One more in a list, made with the first, which takes over its reference
static __forceinline void add(HeldObject<FunctionList> &list, ScriptFunctionType *function)
{
    if (!list) {
        FunctionList *made = (FunctionList *)allocate_cleared(sizeof(FunctionList));
        list.take(made ? made->construct() : 0);
    }
    list->functions.add(function);
    function->less();
}

ScriptType *ScriptType::add_state(ScriptFunctionType *state)
{
    add(state_functions, state);
    return this;
}

ScriptType *ScriptType::add_event(ScriptFunctionType *event)
{
    add(events, event);
    return this;
}

ScriptType *ScriptType::add_native(ScriptFunctionType *native)
{
    add(natives, native);
    return this;
}

void ScriptType::set_type_index(int index)
{
    type_index = index;
}

int ScriptType::add_reference()
{
    return ++references;
}

// The types let go of: what each holds first, since they hold each other
extern "C" void let_go_of_script_types()
{
    for (int i = 0; i < g_script_types.count; i++) {
        ScriptType *type = g_script_types.elements[i];
        if (type->field_14)
            type->field_14->release_reference();
        type->field_14.object = 0;
        if (type->natives)
            type->natives->release_reference();
        type->natives.object = 0;
        type->state_functions.let_go();
        type->events.let_go();
        if (type->base_type)
            type->base_type->let_go_of_all();
        type->base_type.let_go();
        type->field_30.set_size(0, -1, 1);
    }
    if (g_script_types.elements) {
        HeldObject<ScriptType> *types = g_script_types.elements;
        for (int count = g_script_types.count; count; count--, types++)
            types->destruct();
        deallocate(g_script_types.elements);
        g_script_types.elements = 0;
    }
    g_script_types.count = g_script_types.room = 0;
}

// The stream the script natives read and write a running copy's variables
// through (src/natives_runtime.cpp)
extern "C" Stream *g_script_state_stream;

extern "C" void __stdcall set_script_state_stream(Stream *stream)
{
    g_script_state_stream = stream;
}
