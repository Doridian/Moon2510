// A stream of objects (ObjectStream, src/stream.h) over another stream:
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
        elements->deleting_destructor(0);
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
    int high = array->count;
    while (low < high) {
        int middle = (high + low) / 2;
        if (array->field_14(&array->elements[middle], key))
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

int LSClass_0075aa7c::FUN_006efa40(const Class_0073d004 *entry)
{
    int at = lower_bound(this, entry);
    int old = count;
    if (at < old) {
        FUN_006ef800(old + 1, -1, 1);
        destruct_elements(&elements[old], 1);
        FUN_0071eb10((void *)&elements[at + 1], &elements[at], (old - at) * sizeof *elements);
        construct_elements(&elements[at], 1);
    } else {
        FUN_006ef800(at + 1, -1, 1);
    }
    elements[at] = *entry;
    return at;
}

// Every element destroyed, the room given back
static __forceinline void remove_all(LSClass_0075aa7c *array)
{
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
}

static __forceinline void destruct(LSClass_0075aa7c *array)
{
    set_vftable(array, &LSClass_0075aaac::vftable);
    remove_all(array);
    set_vftable(array, &ArrayRoot::vftable);
}

LSClass_0075aa7c *LSClass_0075aa7c::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int LSClass_0075aa7c::FUN_006ef660(ObjectStream *stream)
{
    int count = 0;
    int step = 0;
    stream->read(&count, 4);
    stream->read(&step, 4);
    if (step != -1)
        grow_by = step;
    remove_all(this);
    room = 0;
    this->count = 0;
    for (int i = 0; i < count; i++) {
        Class_0073d004 entry;
        if (!((Class_0073d004 *)&entry)->Class_0073d004::FUN_00404120(stream))
            stream->status = STATUS_MISUSE;
        int at = this->count;
        FUN_006ef800(at + 1, -1, 1);
        elements[at] = entry;
    }
    return 1;
}

int LSClass_0075aa7c::FUN_006ef760(ObjectStream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].FUN_00404120_s2(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

// --- the objects written -----------------------------------------------------------

static __forceinline void destruct(LSClass_0075aa8c *array)
{
    set_vftable(array, &LSClass_0075aa9c::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

LSClass_0075aa8c *LSClass_0075aa8c::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int LSClass_0075aa8c::FUN_006ef3b0(ObjectStream *stream)
{
    int count = 0;
    int step = 0;
    stream->read(&count, 4);
    stream->read(&step, 4);
    if (step != -1)
        grow_by = step;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    room = 0;
    this->count = 0;
    for (int i = 0; i < count; i++) {
        CountedObject *object;
        stream->read_object(&object);
        int at = this->count;
        FUN_00496090(at + 1, -1, 1);
        elements[at] = object;
    }
    return 1;
}

// Where the object is among those written, or -1; added in its place
static __forceinline int find(LSClass_0075aa8c *array, CountedObject *object)
{
    int at = lower_bound(array, object);
    if (at < array->count && !array->field_14(&object, array->elements[at]))
        return at;
    return -1;
}

static __forceinline void add(LSClass_0075aa8c *array, CountedObject *object)
{
    int at = lower_bound(array, object);
    int old = array->count;
    if (at < old) {
        array->FUN_00496090(old + 1, -1, 1);
        FUN_0071eb10(&array->elements[at + 1], &array->elements[at], (old - at) * sizeof *array->elements);
        array->elements[at] = 0;
    } else {
        array->FUN_00496090(at + 1, -1, 1);
    }
    array->elements[at] = object;
}

// An object written: its number, and the first time its class's and itself
static __forceinline void write_object(ObjectStream *stream, CountedObject *object)
{
    if (!object) {
        write_value(stream, 0);
        return;
    }
    write_value(stream, ADDRESS_WORD(object));
    if (find(&stream->field_34, object) >= 0)
        return;
    add(&stream->field_34, object);
    if (write_by_kind(stream, object) && !object->write(stream))
        stream->status = STATUS_MISUSE;
}

int LSClass_0075aa8c::FUN_006ef460(ObjectStream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        write_object(stream, elements[i]);
    return 1;
}

Stream *Stream::write_object(CountedObject *object)
{
    ::write_object((ObjectStream *)this, object);
    return this;
}

// --- an object read ----------------------------------------------------------------

static __forceinline int find(LSClass_0075aa7c *array, const Class_0073d004 &key)
{
    int at = lower_bound(array, &key);
    if (at < array->count) {
        Class_0073d004 entry(key.field_4, key.field_8);
        if (!array->field_14(&entry, &array->elements[at]))
            return at;
    }
    return -1;
}

// One met before is the same object again. The new one is known by its
// number before it's read: what it holds may refer to it.
Stream *Stream::read_object(CountedObject **object)
{
    ObjectStream *stream = (ObjectStream *)this;
    unsigned number = 0;
    if (!((ObjectStream *)stream->read(&number, 4))->good() || !number) {
        *object = 0;
    } else {
        int at;
        {
            Class_0073d004 key(number, 0);
            at = find(&stream->field_4c, key);
            set_vftable(&key, &ArrayRoot::vftable);
        }
        if (at >= 0) {
            *object = stream->field_4c.elements[at].field_8;
        } else {
            *object = read_by_kind(stream);
            if (*object) {
                Class_0073d004 entry(number, *object);
                stream->field_4c.FUN_006efa40(&entry);
                set_vftable(&entry, &ArrayRoot::vftable);
                if (!(*object)->read(stream)) {
                    if (*object) {
                        (*object)->deleting_destructor(1);
                        *object = 0;
                        stream->status = STATUS_MISUSE;
                        goto read;
                    }
                }
            }
            if (!*object)
                stream->status = STATUS_MISUSE;
        }
    }
read:
    if (!stream->good())
        *object = 0;
    return this;
}

// --- the stream ----------------------------------------------------------------------

__forceinline void ObjectStream::construct()
{
    FUN_006f3db0();
    field_34.elements = 0;
    field_34.grow_by = 0;
    field_34.room = 0;
    field_34.count = 0;
    field_34.field_14 = FUN_00495f50;
    set_vftable(&field_34, &LSClass_0075aa8c::vftable);
    field_4c.elements = 0;
    field_4c.grow_by = 0;
    field_4c.room = 0;
    field_4c.count = 0;
    field_4c.field_14 = FUN_006ef7e0;
    set_vftable(&field_4c, &LSClass_0075aa7c::vftable);
    set_vftable(this, &vftable);
}

// Over a stream that is open: at its length and place
__forceinline int ObjectStream::open(Stream *stream)
{
    field_30 = stream;
    if (!start(stream->mode, stream->field_24, stream->length))
        return 0;
    mode = stream->mode;
    status = stream->status;
    return 1;
}

// What's buffered written, the stream under it closed (its compression is
// this one's: it does none) and deleted
__forceinline void ObjectStream::end()
{
#ifdef PORT
    // What failed here only: the file under it isn't whole either
    if (!Stream::FUN_006f3f60() && field_30 && field_30->mode & MODE_WRITE && field_30->good())
        field_30->status = STATUS_FAILED;
#else
    Stream::FUN_006f3f60();
#endif
    if (field_30) {
        field_30->mode &= ~MODE_LEVEL;
        field_30->FUN_006f3da0();
        take_state();
        if (field_30)
            field_30->deleting_destructor(1);
        field_30 = 0;
    }
}

__forceinline void ObjectStream::destruct()
{
    set_vftable(this, &vftable);
    end();
    ::destruct(&field_4c);
    ::destruct(&field_34);
    FUN_006f3e00();
}

ObjectStream *ObjectStream::FUN_006eece0()
{
    FUN_006f3db0();
    field_30 = 0;
    field_34.elements = 0;
    field_34.grow_by = 0;
    field_34.room = 0;
    field_34.count = 0;
    field_34.field_14 = FUN_00495f50;
    set_vftable(&field_34, &LSClass_0075aa8c::vftable);
    field_4c.elements = 0;
    field_4c.grow_by = 0;
    field_4c.room = 0;
    field_4c.count = 0;
    field_4c.field_14 = FUN_006ef7e0;
    set_vftable(&field_4c, &LSClass_0075aa7c::vftable);
    set_vftable(this, &vftable);
    return this;
}

ObjectStream *ObjectStream::FUN_006eee00(Stream *stream)
{
    construct();
    open(stream);
    return this;
}

int ObjectStream::FUN_006eee80(Stream *stream)
{
    return open(stream);
}

void ObjectStream::FUN_006eeed0()
{
    destruct();
}

ObjectStream *ObjectStream::FUN_006eed30(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ObjectStream::FUN_006eef90()
{
    end();
    return 1;
}

int ObjectStream::FUN_006eefe0(void *data, int *size, int offset)
{
    int status = field_30->FUN_0071f1df(data, size, offset);
    take_state();
    return status;
}

int ObjectStream::FUN_006ef010(const void *data, int *size, int offset)
{
    int status = field_30->FUN_0071f1df_s3(data, size, offset);
    take_state();
    return status;
}

int ObjectStream::FUN_006ef040()
{
    int status = field_30->FUN_0071f1df_s4();
    take_state();
    return status;
}
