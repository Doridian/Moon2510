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
extern "C" void __stdcall FUN_006d1e20(Class_0073d078 *stream);     // the stream of the helpers
extern "C" Type_006ce670 *__stdcall FUN_006ce6e0(unsigned size);
extern "C" int __stdcall FUN_006ce790(Class_0073d078 *stream, Type_006ce730 *script);
extern "C" void __stdcall FUN_006ce770(Class_0073d078 *stream, Type_006ce730 *script);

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
__forceinline void Class_0073cf1c::construct()
{
    FUN_006ffb60();
    start(&field_8);
    start(&field_1c);
    start(&field_30);
    set_vftable(this, &Class_0073cf1c::vftable);
}

__forceinline void Class_0073cf04::construct()
{
    start(&field_48);
    start(&field_5c);
    start(&field_70);
    start(&field_84);
    start(&field_98);
    start(&field_ac);
    set_vftable(this, &Class_0073cf04::vftable);
}

Class_0073cf1c *Class_0073cf1c::FUN_006cf970()
{
    construct();
    array_set_size(&field_8, 0, 0x1000, 1);
    field_1c.FUN_00496090(0, 0x1000, 1);
    return this;
}

Class_0073cf04 *Class_0073cf04::FUN_006cf3f0()
{
    Class_0073cf1c::construct();
    field_8.FUN_0063acb0(0, 0x1000, 1);
    field_1c.FUN_00496090(0, 0x1000, 1);
    construct();
    array_set_size(&field_48, 0, 0x1000, 1);
    field_30.FUN_006cff00(0, 0x1000, 1);
    return this;
}

static __forceinline void made(Class_0073cf04 *image)
{
    image->Class_0073cf1c::construct();
    image->field_8.FUN_0063acb0(0, 0x1000, 1);
    image->field_1c.FUN_00496090(0, 0x1000, 1);
    image->construct();
    image->field_48.FUN_0063acb0(0, 0x1000, 1);
    image->field_30.FUN_006cff00(0, 0x1000, 1);
}

Class_0073ceec *Class_0073ceec::FUN_006ce8a0()
{
    made(this);
    made(&field_d8);
    set_vftable(this, &Class_0073ceec::vftable);
    field_c4 = 1;
    return this;
}

inline void destruct_elements(Type_00751cb0 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_4)
            elements->field_4->FUN_00462c20();
}

__forceinline void Class_0073cf1c::destruct()
{
    set_vftable(&field_30, &Class_00751cb0::vftable);
    if (field_30.field_4) {
        destruct_elements(field_30.field_4, field_30.field_8);
        FUN_0071e2bc(field_30.field_4);
        field_30.field_4 = 0;
    }
    set_vftable(&field_30, &Class_0072b394::vftable);
    array_destruct(&field_1c);
    array_destruct(&field_8);
    set_vftable(this, &Class_0072b394::vftable);
}

__forceinline void Class_0073cf04::destruct()
{
    array_destruct(&field_ac);
    array_destruct(&field_98);
    array_destruct(&field_84);
    array_destruct(&field_70);
    array_destruct(&field_5c);
    array_destruct(&field_48);
}

void Class_0073cf1c::FUN_006ceeb0()
{
    destruct();
}

Class_0073cf1c *Class_0073cf1c::FUN_006ceb30(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073cf04 *Class_0073cf04::FUN_006cebe0(unsigned flags)
{
    destruct();
    Class_0073cf1c::destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073ceec *Class_0073ceec::FUN_006ced40(unsigned flags)
{
    set_vftable(this, &Class_0073ceec::vftable);
    field_d8.destruct();
    field_d8.FUN_006ceeb0();
    Class_0073cf04::destruct();
    FUN_006ceeb0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- an image read and written ---------------------------------------------------

// "ECO", and the version
#define IMAGE_MAGIC 0x4f4345
#define IMAGE_VERSION 2

int Class_0073cf04::FUN_006d04c0(const GUID &id)
{
    Class_0073d0b4 file;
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
int Class_0073cf04::FUN_006d0520(Class_0073d078 *stream)
{
    int magic;
    stream->FUN_006f4590(&magic, 4);
    if (magic != IMAGE_MAGIC)
        return 0;
    int version;
    stream->FUN_006f4590(&version, 4);
    if (version != IMAGE_VERSION)
        return 0;
    stream->FUN_006f4590(&field_c0, 4);
    int count;
    stream->FUN_006f4590(&count, 4);
    if (count) {
        array_set_size(&field_48, count);
        stream->FUN_006f4590(field_48.field_4, count);
    }
    stream->FUN_006f4590(&count, 4);
    if (count) {
        array_set_size(&field_70, count);
        stream->FUN_006f4590(field_70.field_4, count * sizeof *field_70.field_4);
    }
    stream->FUN_006f4590(&count, 4);
    if (count) {
        field_5c.FUN_0046ae60(count, -1, 1);
        stream->FUN_006f4590(field_5c.field_4, count * sizeof *field_5c.field_4);
    }
    stream->FUN_006f4590(&count, 4);
    if (count) {
        field_ac.LS_006e71b0(count, -1, 1);
        stream->FUN_006f4590(field_ac.field_4, count * sizeof *field_ac.field_4);
    }
    stream->FUN_006f4590(&count, 4);
    field_84.FUN_006d0af0(count, -1, 1);
    int i;
    for (i = 0; i < count; i++)
        stream->FUN_006f4590(&field_84.field_4[i], sizeof *field_84.field_4);
    stream->FUN_006f4590(&count, 4);
    field_98.LS_006e71b0(count, -1, 1);
    for (i = 0; i < count; i++)
        stream->FUN_006f4590(&field_98.field_4[i], sizeof *field_98.field_4);
    stream->FUN_006f4590(&count, 4);
    if (count) {
        field_8.FUN_0063acb0(count, -1, 1);
        stream->FUN_006f4590(field_8.field_4, count);
    }
    return 1;
}

int Class_0073cf04::FUN_006d0310(Class_0073d078 *stream)
{
    int magic = IMAGE_MAGIC;
    stream->FUN_006f4990(&magic, 4);
    int version = IMAGE_VERSION;
    stream->FUN_006f4990(&version, 4);
    stream->FUN_006f4990(&field_c0, 4);
    int count = field_48.field_8;
    stream->FUN_006f4990(&count, 4);
    if (count)
        stream->FUN_006f4990(field_48.field_4, count);
    count = field_70.field_8;
    stream->FUN_006f4990(&count, 4);
    if (count)
        stream->FUN_006f4990(field_70.field_4, count * sizeof *field_70.field_4);
    count = field_5c.field_8;
    stream->FUN_006f4990(&count, 4);
    if (count)
        stream->FUN_006f4990(field_5c.field_4, count * sizeof *field_5c.field_4);
    count = field_ac.field_8;
    stream->FUN_006f4990(&count, 4);
    if (count)
        stream->FUN_006f4990(field_ac.field_4, count * sizeof *field_ac.field_4);
    count = field_84.field_8;
    stream->FUN_006f4990(&count, 4);
    int i;
    for (i = 0; i < count; i++)
        stream->FUN_006f4990(&field_84.field_4[i], sizeof *field_84.field_4);
    count = field_98.field_8;
    stream->FUN_006f4990(&count, 4);
    for (i = 0; i < count; i++)
        stream->FUN_006f4990(&field_98.field_4[i], sizeof *field_98.field_4);
    count = field_8.field_8;
    stream->FUN_006f4990(&count, 4);
    if (count)
        stream->FUN_006f4990(field_8.field_4, count);
    return 1;
}

Class_0073cf04 *Class_0073cf04::FUN_006d0920(const Class_0073cf04 *other)
{
    int i;
    field_c0 = other->field_c0;
    field_48.FUN_0063acb0(other->field_48.field_8, -1, 1);
    for (i = 0; i < other->field_48.field_8; i++)
        field_48.field_4[i] = other->field_48.field_4[i];
    field_70.FUN_00496090(other->field_70.field_8, -1, 1);
    for (i = 0; i < other->field_70.field_8; i++)
        field_70.field_4[i] = other->field_70.field_4[i];
    field_5c.FUN_0046ae60(other->field_5c.field_8, -1, 1);
    for (i = 0; i < other->field_5c.field_8; i++)
        field_5c.field_4[i] = other->field_5c.field_4[i];
    field_ac.LS_006e71b0(other->field_ac.field_8, -1, 1);
    for (i = 0; i < other->field_ac.field_8; i++)
        field_ac.field_4[i] = other->field_ac.field_4[i];
    field_84.FUN_006d0af0(other->field_84.field_8, -1, 1);
    for (i = 0; i < other->field_84.field_8; i++)
        field_84.field_4[i] = other->field_84.field_4[i];
    field_98.LS_006e71b0(other->field_98.field_8, -1, 1);
    for (i = 0; i < other->field_98.field_8; i++)
        field_98.field_4[i] = other->field_98.field_4[i];
    field_8.FUN_0063acb0(other->field_8.field_8, -1, 1);
    for (i = 0; i < other->field_8.field_8; i++)
        field_8.field_4[i] = other->field_8.field_4[i];
    return this;
}

// --- the loaded scripts ----------------------------------------------------------

__forceinline void Class_0073ceec::link()
{
    field_d8.FUN_006d0920(this);
    FUN_006d02d0((void *const *)DAT_00a66ce0.field_4);
    int i;
#ifdef PORT
    for (i = 0; i < field_70.field_8; i++)
        script_text_linked(&field_8, field_70.field_4[i]);
#else
    for (i = 0; i < field_70.field_8; i++)
        *(BYTE **)&field_8.field_4[field_70.field_4[i]] += (unsigned)field_48.field_4;
#endif
    for (i = 0; i < field_84.field_8; i++) {
        Type_00751cf0 *slot = &field_84.field_4[i];
        if (slot->field_0)
            slot->field_0 = FUNCTION_AT(field_8.field_4, slot->field_0);
    }
}

static __forceinline Class_0073ceec *load(const GUID &id)
{
    unsigned hash;
    Type_0073cedc *entry = DAT_00a66cb8.find(id, hash);
    if (entry) {
        entry->field_18->field_c4++;
        return entry->field_18;
    }
    Class_0073ceec *script = (Class_0073ceec *)FUN_006f32e0(sizeof(Class_0073ceec));
    if (script)
        script->FUN_006ce8a0();
    if (!script->FUN_006d04c0(id)) {
        if (script)
            script->FUN_006ef080(1);
        return 0;
    }
    script->link();
    script->FUN_006cf540();
    script->FUN_006cf580();
    DAT_00a66cb8.at(id) = script;
    script->field_c8 = id;
    return script;
}

extern "C" Class_0073ceec *__stdcall FUN_006cf060(const char *path)
{
    return load(file_id(path, true));
}

extern "C" Class_0073ceec *__stdcall FUN_006cf5b0(const GUID &id)
{
    return load(id);
}

// Read from a save: the references, the id and the image as the file had it
int Class_0073ceec::FUN_006cfc00(Class_0073d078 *stream)
{
    if (!Class_0073d138::FUN_006ffb90(stream))
        return 0;
    stream->FUN_006f4590(&field_c4, 4);
    stream->FUN_006f4590(&field_c8, sizeof field_c8);
    if (!FUN_006d0520(stream))
        return 0;
    link();
    int i;
    for (i = 0; i < field_98.field_8; i++) {
        Type_006ce670_f *event = &field_98.field_4[i];
        if (*event)
            *event = FUNCTION_AT(field_8.field_4, *event);
    }
    for (i = 0; i < field_ac.field_8; i++)
        field_ac.field_4[i] = FUNCTION_AT(field_8.field_4, field_ac.field_4[i]);
    DAT_00a66cb8.at(field_c8) = this;
    return 1;
}

int Class_0073ceec::FUN_006cfea0(Class_0073d078 *stream)
{
    if (!Class_0073d138::FUN_006ffbb0(stream))
        return 0;
    write_value(stream, field_c4);
    stream->FUN_006f4990(&field_c8, sizeof field_c8);
    field_d8.FUN_006d0310(stream);
    return 1;
}

// --- a running copy saved ------------------------------------------------------

// A slot's deleting destructor
Type_00751cb0 *Type_00751cb0::FUN_006d01e0(unsigned flags)
{
    if (field_4)
        field_4->FUN_00462c20();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_006ce550(Class_0073d078 *stream, Type_006ce670 **copy,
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
    FUN_006ce770(stream, &(*copy)->field_8);
    stream->FUN_00458b80((*copy)->field_4);
    (*copy)->field_0 = owner;
    FUN_006d1e20(stream);
    FUN_006ce230(*copy, 1);
    return 1;
}

extern "C" int __stdcall FUN_006ce5e0(Class_0073d078 *stream, Type_006ce670 *copy)
{
    stream->FUN_00458bf0(SAVED_LINK(copy));    // only whether it's 0 is read back
    if (copy) {
        stream->FUN_00458bf0(copy->field_8.FUN_004a5110()->FUN_006ce650());
        FUN_006ce790(stream, &copy->field_8);
        stream->FUN_00458bf0(copy->field_4);
        FUN_006d1e20(stream);
        FUN_006ce230(copy, 1);
    }
    return 1;
}

// A script held read, the one there let go of
extern "C" void __stdcall FUN_006ce770(Class_0073d078 *stream, Type_006ce730 *script)
{
    stream->FUN_006ef240((Class_0073d150 **)script->FUN_006ce7b0());
}

// --- a handler slot's descriptor -----------------------------------------------

__forceinline const WCHAR *Class_0073cf04::text(unsigned key) const
{
    return FUN_006eda90((const char *)field_48.field_4 + 4 + key);
}

const WCHAR *Class_0073cf04::FUN_006cfa00(int slot, Type_006ce670_c *variables)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return LSDAT_0077ae2c;
    const Type_00751cf0_4 *about = descriptor(handler);
    unsigned state = 0;
    if (about->field_0 || about->field_4) {
        state = *(unsigned *)((BYTE *)variables + about->field_4);
        if (state >= about->field_0)
            return DAT_00751fb4;
    }
    return text(about->field_14[state]);
}

int Class_0073cf04::FUN_006cfa70(int slot, Type_006ce670_c *variables)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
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

const WCHAR *Class_0073cf04::FUN_006cfac0(int slot, unsigned state)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return LSDAT_0077ae2c;
    const Type_00751cf0_4 *about = descriptor(handler);
    if (!about->field_0 && !about->field_4)
        state = 0;
    else if (state >= about->field_0)
        return 0;
    return text(about->field_14[state]);
}

const WCHAR *Class_0073cf04::FUN_006cfb20(int slot)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return LSDAT_0077ae2c;
    const Type_00751cf0_4 *about = descriptor(handler);
    return text(about->field_14[about->field_0]);
}

const WCHAR *Class_0073cf04::FUN_006cfb60(int slot)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return LSDAT_0077ae2c;
    return text(descriptor(handler)->field_10);
}

int Class_0073cf04::FUN_006cfba0(int slot)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return 0;
    return descriptor(handler)->field_8;
}

int Class_0073cf04::FUN_006cfbd0(int slot)
{
    const Type_00751cf0 *handler = &field_84.field_4[slot];
    if (!handler->field_0)
        return 0;
    return descriptor(handler)->field_c;
}

// The entries' map gone with the program
Class_0073cedc *Class_0073cedc::FUN_006d0160(unsigned flags)
{
    set_vftable(this, &Class_0073cedc::vftable);
    remove_all();
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
