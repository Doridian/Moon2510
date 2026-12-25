// The scripts loaded (docs/FORMATS.md, "The compiled scripts"): an image
// made, read, written and linked, the scripts loaded by their file's id, a
// running copy saved, and the texts of a handler slot's descriptor.
#include <string.h>
#include "address.h"
#include "script.h"
#include "names.h"
#include "scripttypes.h"
#include "serial.h"
#include "setsize.h"
#include "stream.h"

extern "C" const WCHAR *__stdcall kept_text(const char *key);       // a text by its key
extern "C" const WCHAR DAT_00751fb4[];
extern "C" void __stdcall FUN_006d1e20(Stream *stream);             // the stream of the helpers
extern "C" RunningScript *__stdcall FUN_006ce6e0(unsigned size);
extern "C" int __stdcall FUN_006ce790(Stream *stream, ScriptReference *script);
extern "C" void __stdcall FUN_006ce770(Stream *stream, ScriptReference *script);

// --- the arrays ---------------------------------------------------------------

void Class_00751cb0::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void ScriptHandlerArray::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void Class_00751ce0::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

// --- an image made and let go of ----------------------------------------------

template <class A>
static __forceinline void start(A *array)
{
    set_vftable(array, &A::vftable);
    array_construct(array);
}

// The room goes up 0x1000 at a time
__forceinline void ScriptImage::construct()
{
    SavedObject::construct();
    start(&code);
    start(&field_1c);
    start(&field_30);
    set_vftable(this, &ScriptImage::vftable);
}

__forceinline void LinkedScriptImage::construct()
{
    start(&data);
    start(&native_calls);
    start(&string_relocations);
    start(&handlers);
    start(&events);
    start(&states);
    set_vftable(this, &LinkedScriptImage::vftable);
}

ScriptImage *ScriptImage::construct_called()
{
    construct();
    array_set_size(&code, 0, 0x1000, 1);
    field_1c.set_size(0, 0x1000, 1);
    return this;
}

LinkedScriptImage *LinkedScriptImage::construct_called()
{
    ScriptImage::construct();
    code.set_size(0, 0x1000, 1);
    field_1c.set_size(0, 0x1000, 1);
    construct();
    array_set_size(&data, 0, 0x1000, 1);
    field_30.set_size(0, 0x1000, 1);
    return this;
}

static __forceinline void made(LinkedScriptImage *image)
{
    image->ScriptImage::construct();
    image->code.set_size(0, 0x1000, 1);
    image->field_1c.set_size(0, 0x1000, 1);
    image->construct();
    image->data.set_size(0, 0x1000, 1);
    image->field_30.set_size(0, 0x1000, 1);
}

LoadedScript *LoadedScript::construct()
{
    made(this);
    made(&unlinked_image);
    set_vftable(this, &LoadedScript::vftable);
    references = 1;
    return this;
}

inline void destruct_elements(Type_00751cb0 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_4)
            elements->field_4->release_reference();
}

__forceinline void ScriptImage::destruct()
{
    set_vftable(&field_30, &Class_00751cb0::vftable);
    if (field_30.elements) {
        destruct_elements(field_30.elements, field_30.count);
        deallocate(field_30.elements);
        field_30.elements = 0;
    }
    set_vftable(&field_30, &ArrayRoot::vftable);
    array_destruct(&field_1c);
    array_destruct(&code);
    set_vftable(this, &ArrayRoot::vftable);
}

__forceinline void LinkedScriptImage::destruct()
{
    array_destruct(&states);
    array_destruct(&events);
    array_destruct(&handlers);
    array_destruct(&string_relocations);
    array_destruct(&native_calls);
    array_destruct(&data);
}

void ScriptImage::destruct_called()
{
    destruct();
}

ScriptImage *ScriptImage::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

LinkedScriptImage *LinkedScriptImage::own_deleting_destructor(unsigned flags)
{
    destruct();
    ScriptImage::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

LoadedScript *LoadedScript::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &LoadedScript::vftable);
    unlinked_image.destruct();
    unlinked_image.destruct_called();
    LinkedScriptImage::destruct();
    destruct_called();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- an image read and written ---------------------------------------------------

// "ECO", and the version
#define IMAGE_MAGIC 0x4f4345
#define IMAGE_VERSION 2

int LinkedScriptImage::FUN_006d04c0(const GUID &id)
{
    IndexedFile file;
    file.construct_by_id(&id, MODE_READ);
    if (!file.good()) {
        file.destruct_called();
        return 0;
    }
    int read = FUN_006d0520(&file);
    file.destruct_called();
    return read;
}

// The next block's count, which the array gets as its size when there's any,
// and its elements
int LinkedScriptImage::FUN_006d0520(Stream *stream)
{
    int magic;
    stream->read(&magic, 4);
    if (magic != IMAGE_MAGIC)
        return 0;
    int version;
    stream->read(&version, 4);
    if (version != IMAGE_VERSION)
        return 0;
    stream->read(&variables_size, 4);
    int count;
    stream->read(&count, 4);
    if (count) {
        array_set_size(&data, count);
        stream->read(data.elements, count);
    }
    stream->read(&count, 4);
    if (count) {
        array_set_size(&string_relocations, count);
        stream->read(string_relocations.elements, count * sizeof *string_relocations.elements);
    }
    stream->read(&count, 4);
    if (count) {
        native_calls.set_size(count, -1, 1);
        stream->read(native_calls.elements, count * sizeof *native_calls.elements);
    }
    stream->read(&count, 4);
    if (count) {
        states.set_size(count, -1, 1);
        stream->read(states.elements, count * sizeof *states.elements);
    }
    stream->read(&count, 4);
    handlers.set_size(count, -1, 1);
    int i;
    for (i = 0; i < count; i++)
        stream->read(&handlers.elements[i], sizeof *handlers.elements);
    stream->read(&count, 4);
    events.set_size(count, -1, 1);
    for (i = 0; i < count; i++)
        stream->read(&events.elements[i], sizeof *events.elements);
    stream->read(&count, 4);
    if (count) {
        code.set_size(count, -1, 1);
        stream->read(code.elements, count);
    }
    return 1;
}

int LinkedScriptImage::FUN_006d0310(Stream *stream)
{
    int magic = IMAGE_MAGIC;
    stream->write(&magic, 4);
    int version = IMAGE_VERSION;
    stream->write(&version, 4);
    stream->write(&variables_size, 4);
    int count = data.count;
    stream->write(&count, 4);
    if (count)
        stream->write(data.elements, count);
    count = string_relocations.count;
    stream->write(&count, 4);
    if (count)
        stream->write(string_relocations.elements, count * sizeof *string_relocations.elements);
    count = native_calls.count;
    stream->write(&count, 4);
    if (count)
        stream->write(native_calls.elements, count * sizeof *native_calls.elements);
    count = states.count;
    stream->write(&count, 4);
    if (count)
        stream->write(states.elements, count * sizeof *states.elements);
    count = handlers.count;
    stream->write(&count, 4);
    int i;
    for (i = 0; i < count; i++)
        stream->write(&handlers.elements[i], sizeof *handlers.elements);
    count = events.count;
    stream->write(&count, 4);
    for (i = 0; i < count; i++)
        stream->write(&events.elements[i], sizeof *events.elements);
    count = code.count;
    stream->write(&count, 4);
    if (count)
        stream->write(code.elements, count);
    return 1;
}

LinkedScriptImage *LinkedScriptImage::FUN_006d0920(const LinkedScriptImage *other)
{
    int i;
    variables_size = other->variables_size;
    data.set_size(other->data.count, -1, 1);
    for (i = 0; i < other->data.count; i++)
        data.elements[i] = other->data.elements[i];
    string_relocations.set_size(other->string_relocations.count, -1, 1);
    for (i = 0; i < other->string_relocations.count; i++)
        string_relocations.elements[i] = other->string_relocations.elements[i];
    native_calls.set_size(other->native_calls.count, -1, 1);
    for (i = 0; i < other->native_calls.count; i++)
        native_calls.elements[i] = other->native_calls.elements[i];
    states.set_size(other->states.count, -1, 1);
    for (i = 0; i < other->states.count; i++)
        states.elements[i] = other->states.elements[i];
    handlers.set_size(other->handlers.count, -1, 1);
    for (i = 0; i < other->handlers.count; i++)
        handlers.elements[i] = other->handlers.elements[i];
    events.set_size(other->events.count, -1, 1);
    for (i = 0; i < other->events.count; i++)
        events.elements[i] = other->events.elements[i];
    code.set_size(other->code.count, -1, 1);
    for (i = 0; i < other->code.count; i++)
        code.elements[i] = other->code.elements[i];
    return this;
}

// --- the loaded scripts ----------------------------------------------------------

__forceinline void LoadedScript::link()
{
    unlinked_image.FUN_006d0920(this);
    FUN_006d02d0((void *const *)g_natives.elements);
    int i;
#ifdef PORT
    for (i = 0; i < string_relocations.count; i++)
        script_text_linked(&code, string_relocations.elements[i]);
#else
    for (i = 0; i < string_relocations.count; i++)
        *(BYTE **)&code.elements[string_relocations.elements[i]] += (unsigned)data.elements;
#endif
    for (i = 0; i < handlers.count; i++) {
        ScriptHandler *slot = &handlers.elements[i];
        if (slot->function)
            slot->function = FUNCTION_AT(code.elements, slot->function);
    }
}

static __forceinline LoadedScript *load(const GUID &id)
{
    unsigned hash;
    LoadedScriptEntry *entry = g_loaded_scripts.find(id, hash);
    if (entry) {
        entry->script->references++;
        return entry->script;
    }
    LoadedScript *script = (LoadedScript *)allocate_cleared(sizeof(LoadedScript));
    if (script)
        script->construct();
    if (!script->FUN_006d04c0(id)) {
        if (script)
            script->deleting_destructor(1);
        return 0;
    }
    script->link();
    script->FUN_006cf540();
    script->FUN_006cf580();
    g_loaded_scripts.at(id) = script;
    script->script_id = id;
    return script;
}

extern "C" LoadedScript *__stdcall load_script_by_path(const char *path)
{
    return load(file_id(path, true));
}

extern "C" LoadedScript *__stdcall load_script_by_id(const GUID &id)
{
    return load(id);
}

// Read from a save: the references, the id and the image as the file had it
int LoadedScript::own_read(Stream *stream)
{
    if (!SavedObject::read(stream))
        return 0;
    stream->read(&references, 4);
    stream->read(&script_id, sizeof script_id);
    if (!FUN_006d0520(stream))
        return 0;
    link();
    int i;
    for (i = 0; i < events.count; i++) {
        ScriptFunction *event = &events.elements[i];
        if (*event)
            *event = FUNCTION_AT(code.elements, *event);
    }
    for (i = 0; i < states.count; i++)
        states.elements[i] = FUNCTION_AT(code.elements, states.elements[i]);
    g_loaded_scripts.at(script_id) = this;
    return 1;
}

int LoadedScript::own_write(Stream *stream)
{
    if (!SavedObject::write(stream))
        return 0;
    write_value(stream, references);
    stream->write(&script_id, sizeof script_id);
    unlinked_image.FUN_006d0310(stream);
    return 1;
}

// --- a running copy saved ------------------------------------------------------

// A slot's deleting destructor
Type_00751cb0 *Type_00751cb0::deleting_destructor(unsigned flags)
{
    if (field_4)
        field_4->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall read_running_script(Stream *stream, RunningScript **copy,
                                             ScriptOwner owner)
{
    int there;
    stream->read_number(there);
    if (!there) {
        *copy = 0;
        return 1;
    }
    int size;
    stream->read_number(size);
    *copy = FUN_006ce6e0(size);
    FUN_006ce770(stream, &(*copy)->script);
    stream->read_number((*copy)->wait_ticks);
    (*copy)->owner = owner;
    FUN_006d1e20(stream);
    call_script_handler(*copy, 1);
    return 1;
}

extern "C" int __stdcall write_running_script(Stream *stream, RunningScript *copy)
{
    stream->write_number(SAVED_LINK(copy));    // only whether it's 0 is read back
    if (copy) {
        stream->write_number(copy->script.get_script()->get_variables_size());
        FUN_006ce790(stream, &copy->script);
        stream->write_number(copy->wait_ticks);
        FUN_006d1e20(stream);
        call_script_handler(copy, 1);
    }
    return 1;
}

// A script held read, the one there let go of
extern "C" void __stdcall FUN_006ce770(Stream *stream, ScriptReference *script)
{
    stream->read_object((CountedObject **)script->FUN_006ce7b0());
}

// --- a handler slot's descriptor -----------------------------------------------

__forceinline const WCHAR *LinkedScriptImage::text(unsigned key) const
{
    return kept_text((const char *)data.elements + 4 + key);
}

const WCHAR *LinkedScriptImage::present_state_text(int slot, ScriptVariables *variables)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    const HandlerDescriptor *about = descriptor(handler);
    unsigned state = 0;
    if (about->state_count || about->state_variable) {
        state = *(unsigned *)((BYTE *)variables + about->state_variable);
        if (state >= about->state_count)
            return DAT_00751fb4;
    }
    return text(about->text_keys[state]);
}

int LinkedScriptImage::state_number(int slot, ScriptVariables *variables)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (handler->function) {
        const HandlerDescriptor *about = descriptor(handler);
        if (!about->state_count && !about->state_variable)
            return 0;
        unsigned state = *(unsigned *)((BYTE *)variables + about->state_variable);
        if (state < about->state_count)
            return state;
    }
    return -1;
}

const WCHAR *LinkedScriptImage::state_text(int slot, unsigned state)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    const HandlerDescriptor *about = descriptor(handler);
    if (!about->state_count && !about->state_variable)
        state = 0;
    else if (state >= about->state_count)
        return 0;
    return text(about->text_keys[state]);
}

const WCHAR *LinkedScriptImage::FUN_006cfb20(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    const HandlerDescriptor *about = descriptor(handler);
    return text(about->text_keys[about->state_count]);
}

const WCHAR *LinkedScriptImage::FUN_006cfb60(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    return text(descriptor(handler)->field_10);
}

int LinkedScriptImage::FUN_006cfba0(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return 0;
    return descriptor(handler)->field_8;
}

int LinkedScriptImage::get_handler_flags(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return 0;
    return descriptor(handler)->field_c;
}

// The entries' map gone with the program
Class_0073cedc *Class_0073cedc::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0073cedc::vftable);
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}
