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

extern "C" const WCHAR *__stdcall FUN_006eda90(const char *key);    // a text by its key
extern "C" const WCHAR DAT_00751fb4[];
extern "C" void __stdcall FUN_006d1e20(Stream *stream);             // the stream of the helpers
extern "C" RunningScript *__stdcall FUN_006ce6e0(unsigned size);
extern "C" int __stdcall FUN_006ce790(Stream *stream, Type_006ce730 *script);
extern "C" void __stdcall FUN_006ce770(Stream *stream, Type_006ce730 *script);

// --- the arrays ---------------------------------------------------------------

void Class_00751cb0::FUN_006cff00(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void Class_00751cf0::FUN_006d0af0(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

void Class_00751ce0::LS_006e71b0(int size, int step, int free)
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
    start(&field_8);
    start(&field_1c);
    start(&field_30);
    set_vftable(this, &ScriptImage::vftable);
}

__forceinline void LinkedScriptImage::construct()
{
    start(&field_48);
    start(&field_5c);
    start(&field_70);
    start(&handlers);
    start(&field_98);
    start(&field_ac);
    set_vftable(this, &LinkedScriptImage::vftable);
}

ScriptImage *ScriptImage::FUN_006cf970()
{
    construct();
    array_set_size(&field_8, 0, 0x1000, 1);
    field_1c.FUN_00496090(0, 0x1000, 1);
    return this;
}

LinkedScriptImage *LinkedScriptImage::FUN_006cf3f0()
{
    ScriptImage::construct();
    field_8.FUN_0063acb0(0, 0x1000, 1);
    field_1c.FUN_00496090(0, 0x1000, 1);
    construct();
    array_set_size(&field_48, 0, 0x1000, 1);
    field_30.FUN_006cff00(0, 0x1000, 1);
    return this;
}

static __forceinline void made(LinkedScriptImage *image)
{
    image->ScriptImage::construct();
    image->field_8.FUN_0063acb0(0, 0x1000, 1);
    image->field_1c.FUN_00496090(0, 0x1000, 1);
    image->construct();
    image->field_48.FUN_0063acb0(0, 0x1000, 1);
    image->field_30.FUN_006cff00(0, 0x1000, 1);
}

LoadedScript *LoadedScript::construct()
{
    made(this);
    made(&field_d8);
    set_vftable(this, &LoadedScript::vftable);
    field_c4 = 1;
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
    array_destruct(&field_8);
    set_vftable(this, &ArrayRoot::vftable);
}

__forceinline void LinkedScriptImage::destruct()
{
    array_destruct(&field_ac);
    array_destruct(&field_98);
    array_destruct(&handlers);
    array_destruct(&field_70);
    array_destruct(&field_5c);
    array_destruct(&field_48);
}

void ScriptImage::FUN_006ceeb0()
{
    destruct();
}

ScriptImage *ScriptImage::FUN_006ceb30(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

LinkedScriptImage *LinkedScriptImage::FUN_006cebe0(unsigned flags)
{
    destruct();
    ScriptImage::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

LoadedScript *LoadedScript::FUN_006ced40(unsigned flags)
{
    set_vftable(this, &LoadedScript::vftable);
    field_d8.destruct();
    field_d8.FUN_006ceeb0();
    LinkedScriptImage::destruct();
    FUN_006ceeb0();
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
    file.FUN_006f5780(&id, MODE_READ);
    if (!file.good()) {
        file.FUN_006f5910();
        return 0;
    }
    int read = FUN_006d0520(&file);
    file.FUN_006f5910();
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
    stream->read(&field_c0, 4);
    int count;
    stream->read(&count, 4);
    if (count) {
        array_set_size(&field_48, count);
        stream->read(field_48.elements, count);
    }
    stream->read(&count, 4);
    if (count) {
        array_set_size(&field_70, count);
        stream->read(field_70.elements, count * sizeof *field_70.elements);
    }
    stream->read(&count, 4);
    if (count) {
        field_5c.FUN_0046ae60(count, -1, 1);
        stream->read(field_5c.elements, count * sizeof *field_5c.elements);
    }
    stream->read(&count, 4);
    if (count) {
        field_ac.LS_006e71b0(count, -1, 1);
        stream->read(field_ac.elements, count * sizeof *field_ac.elements);
    }
    stream->read(&count, 4);
    handlers.FUN_006d0af0(count, -1, 1);
    int i;
    for (i = 0; i < count; i++)
        stream->read(&handlers.elements[i], sizeof *handlers.elements);
    stream->read(&count, 4);
    field_98.LS_006e71b0(count, -1, 1);
    for (i = 0; i < count; i++)
        stream->read(&field_98.elements[i], sizeof *field_98.elements);
    stream->read(&count, 4);
    if (count) {
        field_8.FUN_0063acb0(count, -1, 1);
        stream->read(field_8.elements, count);
    }
    return 1;
}

int LinkedScriptImage::FUN_006d0310(Stream *stream)
{
    int magic = IMAGE_MAGIC;
    stream->write(&magic, 4);
    int version = IMAGE_VERSION;
    stream->write(&version, 4);
    stream->write(&field_c0, 4);
    int count = field_48.count;
    stream->write(&count, 4);
    if (count)
        stream->write(field_48.elements, count);
    count = field_70.count;
    stream->write(&count, 4);
    if (count)
        stream->write(field_70.elements, count * sizeof *field_70.elements);
    count = field_5c.count;
    stream->write(&count, 4);
    if (count)
        stream->write(field_5c.elements, count * sizeof *field_5c.elements);
    count = field_ac.count;
    stream->write(&count, 4);
    if (count)
        stream->write(field_ac.elements, count * sizeof *field_ac.elements);
    count = handlers.count;
    stream->write(&count, 4);
    int i;
    for (i = 0; i < count; i++)
        stream->write(&handlers.elements[i], sizeof *handlers.elements);
    count = field_98.count;
    stream->write(&count, 4);
    for (i = 0; i < count; i++)
        stream->write(&field_98.elements[i], sizeof *field_98.elements);
    count = field_8.count;
    stream->write(&count, 4);
    if (count)
        stream->write(field_8.elements, count);
    return 1;
}

LinkedScriptImage *LinkedScriptImage::FUN_006d0920(const LinkedScriptImage *other)
{
    int i;
    field_c0 = other->field_c0;
    field_48.FUN_0063acb0(other->field_48.count, -1, 1);
    for (i = 0; i < other->field_48.count; i++)
        field_48.elements[i] = other->field_48.elements[i];
    field_70.FUN_00496090(other->field_70.count, -1, 1);
    for (i = 0; i < other->field_70.count; i++)
        field_70.elements[i] = other->field_70.elements[i];
    field_5c.FUN_0046ae60(other->field_5c.count, -1, 1);
    for (i = 0; i < other->field_5c.count; i++)
        field_5c.elements[i] = other->field_5c.elements[i];
    field_ac.LS_006e71b0(other->field_ac.count, -1, 1);
    for (i = 0; i < other->field_ac.count; i++)
        field_ac.elements[i] = other->field_ac.elements[i];
    handlers.FUN_006d0af0(other->handlers.count, -1, 1);
    for (i = 0; i < other->handlers.count; i++)
        handlers.elements[i] = other->handlers.elements[i];
    field_98.LS_006e71b0(other->field_98.count, -1, 1);
    for (i = 0; i < other->field_98.count; i++)
        field_98.elements[i] = other->field_98.elements[i];
    field_8.FUN_0063acb0(other->field_8.count, -1, 1);
    for (i = 0; i < other->field_8.count; i++)
        field_8.elements[i] = other->field_8.elements[i];
    return this;
}

// --- the loaded scripts ----------------------------------------------------------

__forceinline void LoadedScript::link()
{
    field_d8.FUN_006d0920(this);
    FUN_006d02d0((void *const *)DAT_00a66ce0.elements);
    int i;
#ifdef PORT
    for (i = 0; i < field_70.count; i++)
        script_text_linked(&field_8, field_70.elements[i]);
#else
    for (i = 0; i < field_70.count; i++)
        *(BYTE **)&field_8.elements[field_70.elements[i]] += (unsigned)field_48.elements;
#endif
    for (i = 0; i < handlers.count; i++) {
        Type_00751cf0 *slot = &handlers.elements[i];
        if (slot->field_0)
            slot->field_0 = FUNCTION_AT(field_8.elements, slot->field_0);
    }
}

static __forceinline LoadedScript *load(const GUID &id)
{
    unsigned hash;
    Type_0073cedc *entry = DAT_00a66cb8.find(id, hash);
    if (entry) {
        entry->field_18->field_c4++;
        return entry->field_18;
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
    DAT_00a66cb8.at(id) = script;
    script->field_c8 = id;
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
int LoadedScript::FUN_006cfc00(Stream *stream)
{
    if (!SavedObject::FUN_006ffb90(stream))
        return 0;
    stream->read(&field_c4, 4);
    stream->read(&field_c8, sizeof field_c8);
    if (!FUN_006d0520(stream))
        return 0;
    link();
    int i;
    for (i = 0; i < field_98.count; i++) {
        Type_006ce670_f *event = &field_98.elements[i];
        if (*event)
            *event = FUNCTION_AT(field_8.elements, *event);
    }
    for (i = 0; i < field_ac.count; i++)
        field_ac.elements[i] = FUNCTION_AT(field_8.elements, field_ac.elements[i]);
    DAT_00a66cb8.at(field_c8) = this;
    return 1;
}

int LoadedScript::FUN_006cfea0(Stream *stream)
{
    if (!SavedObject::FUN_006ffbb0(stream))
        return 0;
    write_value(stream, field_c4);
    stream->write(&field_c8, sizeof field_c8);
    field_d8.FUN_006d0310(stream);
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

extern "C" int __stdcall FUN_006ce550(Stream *stream, RunningScript **copy,
                                      Type_006ce670_0 owner)
{
    int there;
    stream->FUN_00458b80(there);
    if (!there) {
        *copy = 0;
        return 1;
    }
    int size;
    stream->FUN_00458b80(size);
    *copy = FUN_006ce6e0(size);
    FUN_006ce770(stream, &(*copy)->script);
    stream->FUN_00458b80((*copy)->field_4);
    (*copy)->field_0 = owner;
    FUN_006d1e20(stream);
    call_script_handler(*copy, 1);
    return 1;
}

extern "C" int __stdcall FUN_006ce5e0(Stream *stream, RunningScript *copy)
{
    stream->FUN_00458bf0(SAVED_LINK(copy));    // only whether it's 0 is read back
    if (copy) {
        stream->FUN_00458bf0(copy->script.FUN_004a5110()->FUN_006ce650());
        FUN_006ce790(stream, &copy->script);
        stream->FUN_00458bf0(copy->field_4);
        FUN_006d1e20(stream);
        call_script_handler(copy, 1);
    }
    return 1;
}

// A script held read, the one there let go of
extern "C" void __stdcall FUN_006ce770(Stream *stream, Type_006ce730 *script)
{
    stream->read_object((CountedObject **)script->FUN_006ce7b0());
}

// --- a handler slot's descriptor -----------------------------------------------

__forceinline const WCHAR *LinkedScriptImage::text(unsigned key) const
{
    return FUN_006eda90((const char *)field_48.elements + 4 + key);
}

const WCHAR *LinkedScriptImage::FUN_006cfa00(int slot, Type_006ce670_c *variables)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
        return g_empty_wide_text;
    const Type_00751cf0_4 *about = descriptor(handler);
    unsigned state = 0;
    if (about->field_0 || about->field_4) {
        state = *(unsigned *)((BYTE *)variables + about->field_4);
        if (state >= about->field_0)
            return DAT_00751fb4;
    }
    return text(about->field_14[state]);
}

int LinkedScriptImage::FUN_006cfa70(int slot, Type_006ce670_c *variables)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (handler->field_0) {
        const Type_00751cf0_4 *about = descriptor(handler);
        if (!about->field_0 && !about->field_4)
            return 0;
        unsigned state = *(unsigned *)((BYTE *)variables + about->field_4);
        if (state < about->field_0)
            return state;
    }
    return -1;
}

const WCHAR *LinkedScriptImage::FUN_006cfac0(int slot, unsigned state)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
        return g_empty_wide_text;
    const Type_00751cf0_4 *about = descriptor(handler);
    if (!about->field_0 && !about->field_4)
        state = 0;
    else if (state >= about->field_0)
        return 0;
    return text(about->field_14[state]);
}

const WCHAR *LinkedScriptImage::FUN_006cfb20(int slot)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
        return g_empty_wide_text;
    const Type_00751cf0_4 *about = descriptor(handler);
    return text(about->field_14[about->field_0]);
}

const WCHAR *LinkedScriptImage::FUN_006cfb60(int slot)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
        return g_empty_wide_text;
    return text(descriptor(handler)->field_10);
}

int LinkedScriptImage::FUN_006cfba0(int slot)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
        return 0;
    return descriptor(handler)->field_8;
}

int LinkedScriptImage::FUN_006cfbd0(int slot)
{
    const Type_00751cf0 *handler = &handlers.elements[slot];
    if (!handler->field_0)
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
