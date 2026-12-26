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
extern "C" const WCHAR g_nameless_script_title[];
extern "C" void __stdcall set_script_state_stream(Stream *stream);  // the stream of the helpers
#ifdef PORT
extern "C" Stream *g_script_state_stream;
#endif
extern "C" RunningScript *__stdcall make_empty_script_copy(unsigned size);
extern "C" int __stdcall write_held_object(Stream *stream, ScriptReference *script);
extern "C" void __stdcall read_script_reference(Stream *stream, ScriptReference *script);

// --- the arrays ---------------------------------------------------------------

void NumberedObjectArray::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void ScriptHandlerArray::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void ScriptEventArray::set_size(int size, int step, int free)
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

inline void destruct_elements(NumberedObject *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->object)
            elements->object->release_reference();
}

__forceinline void ScriptImage::destruct()
{
    set_vftable(&field_30, &NumberedObjectArray::vftable);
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

int LinkedScriptImage::read_file(const GUID &id)
{
    IndexedFile file;
    file.construct_by_id(&id, MODE_READ);
    if (!file.good()) {
        file.destruct_called();
        return 0;
    }
    int read = read_image(&file);
    file.destruct_called();
    return read;
}

// The port takes only an image whose counts are possible and whose places are
// in it (script_image_sound, port/runtime/scripts.cpp): a player's mod can
// have an empty or a damaged one
#ifdef PORT
#define READ_COUNT(count) \
    count = 0; \
    stream->read(&count, 4); \
    if ((unsigned)count > LARGEST_SCRIPT_BLOCK) \
        return 0
#define NOTHING_READ = 0
// The game asks for a slot or an event without looking how many this kind of
// script has: room for the most there are, empty
enum { MOST_HANDLERS = 139, MOST_EVENTS = 22 };
#define ROOM_FOR(array, most) array.set_size(most, -1, 1)
#else
#define READ_COUNT(count) stream->read(&count, 4)
#define NOTHING_READ
#define ROOM_FOR(array, most)
#endif

// The next block's count, which the array gets as its size when there's any,
// and its elements
int LinkedScriptImage::read_image(Stream *stream)
{
    int magic NOTHING_READ;
    stream->read(&magic, 4);
    if (magic != IMAGE_MAGIC)
        return 0;
    int version NOTHING_READ;
    stream->read(&version, 4);
    if (version != IMAGE_VERSION)
        return 0;
    stream->read(&variables_size, 4);
    int count;
    READ_COUNT(count);
    if (count) {
        array_set_size(&data, count);
        stream->read(data.elements, count);
    }
    READ_COUNT(count);
    if (count) {
        array_set_size(&string_relocations, count);
        stream->read(string_relocations.elements, count * sizeof *string_relocations.elements);
    }
    READ_COUNT(count);
    if (count) {
        native_calls.set_size(count, -1, 1);
        stream->read(native_calls.elements, count * sizeof *native_calls.elements);
    }
    READ_COUNT(count);
    if (count) {
        states.set_size(count, -1, 1);
        stream->read(states.elements, count * sizeof *states.elements);
    }
    READ_COUNT(count);
    ROOM_FOR(handlers, MOST_HANDLERS);
    handlers.set_size(count, -1, 1);
    int i;
    for (i = 0; i < count; i++)
        stream->read(&handlers.elements[i], sizeof *handlers.elements);
    READ_COUNT(count);
    ROOM_FOR(events, MOST_EVENTS);
    events.set_size(count, -1, 1);
    for (i = 0; i < count; i++)
        stream->read(&events.elements[i], sizeof *events.elements);
    READ_COUNT(count);
    if (count) {
        code.set_size(count, -1, 1);
        stream->read(code.elements, count);
    }
#ifdef PORT
    if (!script_image_sound(this))
        return 0;
#endif
    return 1;
}

int LinkedScriptImage::write_image(Stream *stream)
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

LinkedScriptImage *LinkedScriptImage::assign(const LinkedScriptImage *other)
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
    unlinked_image.assign(this);
    link_natives((void *const *)g_natives.elements);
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
    if (!script->read_file(id)) {
        if (script)
            script->deleting_destructor(1);
        return 0;
    }
    script->link();
    script->link_events();
    script->link_states();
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
    if (!read_image(stream))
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
    unlinked_image.write_image(stream);
    return 1;
}

// --- a running copy saved ------------------------------------------------------

// A slot's deleting destructor
NumberedObject *NumberedObject::deleting_destructor(unsigned flags)
{
    if (object)
        object->release_reference();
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
    *copy = make_empty_script_copy(size);
    read_script_reference(stream, &(*copy)->script);
    stream->read_number((*copy)->wait_ticks);
    (*copy)->owner = owner;
#ifdef PORT
    // Only while it's read, as a script can ask for it at any time. What one holds can
    // have a script of its own, which is read meanwhile
    Stream *before = g_script_state_stream;
#endif
    set_script_state_stream(stream);
    call_script_handler(*copy, 1);
#ifdef PORT
    set_script_state_stream(before);
#endif
    return 1;
}

extern "C" int __stdcall write_running_script(Stream *stream, RunningScript *copy)
{
    stream->write_number(SAVED_LINK(copy));    // only whether it's 0 is read back
    if (copy) {
        stream->write_number(copy->script.get_script()->get_variables_size());
        write_held_object(stream, &copy->script);
        stream->write_number(copy->wait_ticks);
#ifdef PORT
        Stream *before = g_script_state_stream;
#endif
        set_script_state_stream(stream);
        call_script_handler(copy, 1);
#ifdef PORT
        set_script_state_stream(before);
#endif
    }
    return 1;
}

// A script held read, the one there let go of
extern "C" void __stdcall read_script_reference(Stream *stream, ScriptReference *script)
{
    stream->read_object((CountedObject **)script->let_go());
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
            return g_nameless_script_title;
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

const WCHAR *LinkedScriptImage::handler_second_name(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    const HandlerDescriptor *about = descriptor(handler);
    return text(about->text_keys[about->state_count]);
}

const WCHAR *LinkedScriptImage::handler_description(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return g_empty_wide_text;
    return text(descriptor(handler)->description_key);
}

int LinkedScriptImage::handler_key(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return 0;
    return descriptor(handler)->key;
}

int LinkedScriptImage::get_handler_flags(int slot)
{
    const ScriptHandler *handler = &handlers.elements[slot];
    if (!handler->function)
        return 0;
    return descriptor(handler)->handler_flags;
}

// The entries' map gone with the program
LoadedScriptTable *LoadedScriptTable::deleting_destructor(unsigned flags)
{
    set_vftable(this, &LoadedScriptTable::vftable);
    remove_all();
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}
