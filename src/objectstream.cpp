// A stream of objects (Class_0073cfb0, src/stream.h) over another stream:
// each object is written once, with its class's number and its own reading
// and writing (slots 1 and 2), and by its number, where the writer had it in
// memory, every time after.
#include <windows.h>
#include <new.h>
#include <string.h>
#include "address.h"
#include "collection.h"
#include "stream.h"
#include "found.h"
#include "serial.h"
#include "setsize.h"

// --- the numbers read ------------------------------------------------------------

Class_0073d004 *Class_0073d004::FUN_006ef060()
{
    field_4 = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

// Lost Souls' order: by the number, unsigned
extern "C" int __stdcall FUN_006ef7e0(const Class_0073d004 *a, const Class_0073d004 *b)
{
    return a->field_4 < b->field_4;
}

// MFC's ConstructElements and DestructElements
inline void construct_elements(Class_0073d004 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        new (elements) Class_0073d004;
}
inline void destruct_elements(Class_0073d004 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_006ef080(0);
}

void LSClass_0075aa7c::FUN_006ef800(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

// The first element that isn't before the key, and the one that is the key:
// -1 without
template <class A, class K>
static __forceinline int lower_bound(A *array, K key)
{
    int low = 0;
    int high = array->field_8;
    while (low < high) {
        int middle = (high + low) / 2;
        if (array->field_14(&array->field_4[middle], key))
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

int LSClass_0075aa7c::FUN_006efa40(const Class_0073d004 *entry)
{
    int at = lower_bound(this, entry);
    int old = field_8;
    if (at < old) {
        FUN_006ef800(old + 1, -1, 1);
        destruct_elements(&field_4[old], 1);
        FUN_0071eb10((void *)&field_4[at + 1], &field_4[at], (old - at) * sizeof *field_4);
        construct_elements(&field_4[at], 1);
    } else {
        FUN_006ef800(at + 1, -1, 1);
    }
    field_4[at] = *entry;
    return at;
}

// Every element destroyed, the room given back
static __forceinline void remove_all(LSClass_0075aa7c *array)
{
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
}

static __forceinline void destruct(LSClass_0075aa7c *array)
{
    set_vftable(array, &LSClass_0075aaac::vftable);
    remove_all(array);
    set_vftable(array, &Class_0072b394::vftable);
}

LSClass_0075aa7c *LSClass_0075aa7c::FUN_006efdb0(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int LSClass_0075aa7c::FUN_006ef660(Class_0073cfb0 *stream)
{
    int count = 0;
    int step = 0;
    stream->FUN_006f4590(&count, 4);
    stream->FUN_006f4590(&step, 4);
    if (step != -1)
        field_10 = step;
    remove_all(this);
    field_c = 0;
    field_8 = 0;
    for (int i = 0; i < count; i++) {
        Class_0073d004 entry;
        if (!((Class_0073d004 *)&entry)->Class_0073d004::FUN_00404120(stream))
            stream->field_8 = STATUS_MISUSE;
        int at = field_8;
        FUN_006ef800(at + 1, -1, 1);
        field_4[at] = entry;
    }
    return 1;
}

int LSClass_0075aa7c::FUN_006ef760(Class_0073cfb0 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_00404120_s2(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

// --- the objects written -----------------------------------------------------------

static __forceinline void destruct(LSClass_0075aa8c *array)
{
    set_vftable(array, &LSClass_0075aa9c::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

LSClass_0075aa8c *LSClass_0075aa8c::FUN_006efd70(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int LSClass_0075aa8c::FUN_006ef3b0(Class_0073cfb0 *stream)
{
    int count = 0;
    int step = 0;
    stream->FUN_006f4590(&count, 4);
    stream->FUN_006f4590(&step, 4);
    if (step != -1)
        field_10 = step;
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_c = 0;
    field_8 = 0;
    for (int i = 0; i < count; i++) {
        Class_0073d150 *object;
        stream->FUN_006ef240(&object);
        int at = field_8;
        FUN_00496090(at + 1, -1, 1);
        field_4[at] = object;
    }
    return 1;
}

// Where the object is among those written, or -1; added in its place
static __forceinline int find(LSClass_0075aa8c *array, Class_0073d150 *object)
{
    int at = lower_bound(array, object);
    if (at < array->field_8 && !array->field_14(&object, array->field_4[at]))
        return at;
    return -1;
}

static __forceinline void add(LSClass_0075aa8c *array, Class_0073d150 *object)
{
    int at = lower_bound(array, object);
    int old = array->field_8;
    if (at < old) {
        array->FUN_00496090(old + 1, -1, 1);
        FUN_0071eb10(&array->field_4[at + 1], &array->field_4[at], (old - at) * sizeof *array->field_4);
        array->field_4[at] = 0;
    } else {
        array->FUN_00496090(at + 1, -1, 1);
    }
    array->field_4[at] = object;
}

// An object written: its number, and the first time its class's and itself
static __forceinline void write_object(Class_0073cfb0 *stream, Class_0073d150 *object)
{
    if (!object) {
        write_value(stream, 0);
        return;
    }
    write_value(stream, ADDRESS_WORD(object));
    if (find(&stream->field_34, object) >= 0)
        return;
    add(&stream->field_34, object);
    if (FUN_006ffe70(stream, object) && !object->FUN_006ffc40(stream))
        stream->field_8 = STATUS_MISUSE;
}

int LSClass_0075aa8c::FUN_006ef460(Class_0073cfb0 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++)
        write_object(stream, field_4[i]);
    return 1;
}

Class_0073d078 *Class_0073d078::FUN_006ef0b0(Class_0073d150 *object)
{
    write_object((Class_0073cfb0 *)this, object);
    return this;
}

// --- an object read ----------------------------------------------------------------

static __forceinline int find(LSClass_0075aa7c *array, const Class_0073d004 &key)
{
    int at = lower_bound(array, &key);
    if (at < array->field_8) {
        Class_0073d004 entry(key.field_4, key.field_8);
        if (!array->field_14(&entry, &array->field_4[at]))
            return at;
    }
    return -1;
}

// One met before is the same object again. The new one is known by its
// number before it's read: what it holds may refer to it.
Class_0073d078 *Class_0073d078::FUN_006ef240(Class_0073d150 **object)
{
    Class_0073cfb0 *stream = (Class_0073cfb0 *)this;
    unsigned number = 0;
    if (!((Class_0073cfb0 *)stream->FUN_006f4590(&number, 4))->good() || !number) {
        *object = 0;
    } else {
        int at;
        {
            Class_0073d004 key(number, 0);
            at = find(&stream->field_4c, key);
            set_vftable(&key, &Class_0072b394::vftable);
        }
        if (at >= 0) {
            *object = stream->field_4c.field_4[at].field_8;
        } else {
            *object = FUN_006ffee0(stream);
            if (*object) {
                Class_0073d004 entry(number, *object);
                stream->field_4c.FUN_006efa40(&entry);
                set_vftable(&entry, &Class_0072b394::vftable);
                if (!(*object)->FUN_006ffc00(stream)) {
                    if (*object) {
                        (*object)->FUN_006ef080(1);
                        *object = 0;
                        stream->field_8 = STATUS_MISUSE;
                        goto read;
                    }
                }
            }
            if (!*object)
                stream->field_8 = STATUS_MISUSE;
        }
    }
read:
    if (!stream->good())
        *object = 0;
    return this;
}

// --- the stream ----------------------------------------------------------------------

__forceinline void Class_0073cfb0::construct()
{
    FUN_006f3db0();
    field_34.field_4 = 0;
    field_34.field_10 = 0;
    field_34.field_c = 0;
    field_34.field_8 = 0;
    field_34.field_14 = FUN_00495f50;
    set_vftable(&field_34, &LSClass_0075aa8c::vftable);
    field_4c.field_4 = 0;
    field_4c.field_10 = 0;
    field_4c.field_c = 0;
    field_4c.field_8 = 0;
    field_4c.field_14 = FUN_006ef7e0;
    set_vftable(&field_4c, &LSClass_0075aa7c::vftable);
    set_vftable(this, &vftable);
}

// Over a stream that is open: at its length and place
__forceinline int Class_0073cfb0::open(Class_0073d078 *stream)
{
    field_30 = stream;
    if (!FUN_006f3e20(stream->field_4, stream->field_24, stream->field_20))
        return 0;
    field_4 = stream->field_4;
    field_8 = stream->field_8;
    return 1;
}

// What's buffered written, the stream under it closed (its compression is
// this one's: it does none) and deleted
__forceinline void Class_0073cfb0::end()
{
    Class_0073d078::FUN_006f3f60();
    if (field_30) {
        field_30->field_4 &= ~MODE_LEVEL;
        field_30->FUN_006f3da0();
        take_state();
        if (field_30)
            field_30->FUN_006f71f0(1);
        field_30 = 0;
    }
}

__forceinline void Class_0073cfb0::destruct()
{
    set_vftable(this, &vftable);
    end();
    ::destruct(&field_4c);
    ::destruct(&field_34);
    FUN_006f3e00();
}

Class_0073cfb0 *Class_0073cfb0::FUN_006eece0()
{
    FUN_006f3db0();
    field_30 = 0;
    field_34.field_4 = 0;
    field_34.field_10 = 0;
    field_34.field_c = 0;
    field_34.field_8 = 0;
    field_34.field_14 = FUN_00495f50;
    set_vftable(&field_34, &LSClass_0075aa8c::vftable);
    field_4c.field_4 = 0;
    field_4c.field_10 = 0;
    field_4c.field_c = 0;
    field_4c.field_8 = 0;
    field_4c.field_14 = FUN_006ef7e0;
    set_vftable(&field_4c, &LSClass_0075aa7c::vftable);
    set_vftable(this, &vftable);
    return this;
}

Class_0073cfb0 *Class_0073cfb0::FUN_006eee00(Class_0073d078 *stream)
{
    construct();
    open(stream);
    return this;
}

int Class_0073cfb0::FUN_006eee80(Class_0073d078 *stream)
{
    return open(stream);
}

void Class_0073cfb0::FUN_006eeed0()
{
    destruct();
}

Class_0073cfb0 *Class_0073cfb0::FUN_006eed30(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073cfb0::FUN_006eef90()
{
    end();
    return 1;
}

int Class_0073cfb0::FUN_006eefe0(void *data, int *size, int offset)
{
    int status = field_30->FUN_0071f1df(data, size, offset);
    take_state();
    return status;
}

int Class_0073cfb0::FUN_006ef010(const void *data, int *size, int offset)
{
    int status = field_30->FUN_0071f1df_s3(data, size, offset);
    take_state();
    return status;
}

int Class_0073cfb0::FUN_006ef040()
{
    int status = field_30->FUN_0071f1df_s4();
    take_state();
    return status;
}
