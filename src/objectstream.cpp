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

ObjectKey *ObjectKey::construct()
{
    object_number = 0;
    object = 0;
    set_vftable(this, &vftable);
    return this;
}

// The order: by the number, unsigned
extern "C" int is_number_lower(const ObjectKey *a, const ObjectKey *b)
{
    return a->object_number < b->object_number;
}

// MFC's ConstructElements and DestructElements
inline void construct_elements(ObjectKey *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        new (elements) ObjectKey;
}
inline void destruct_elements(ObjectKey *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

void ReadObjectArray::set_size(int size, int step, int free)
{
    array_set_size(this, size, step, free);
}

// The first element that isn't before the key, and the one that is the key:
// -1 without
template <class A, class K>
static inline int lower_bound(A *array, K key)
{
    int low = 0;
    int high = array->count;
    while (low < high) {
        int middle = (high + low) / 2;
        if (array->comes_before(&array->elements[middle], key))
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

int ReadObjectArray::add_in_order(const ObjectKey *entry)
{
    int at = lower_bound(this, entry);
    int old = count;
    if (at < old) {
        set_size(old + 1, -1, 1);
        destruct_elements(&elements[old], 1);
        move_bytes((void *)&elements[at + 1], &elements[at], (old - at) * sizeof *elements);
        construct_elements(&elements[at], 1);
    } else {
        set_size(at + 1, -1, 1);
    }
    elements[at] = *entry;
    return at;
}

// Every element destroyed, the room given back
static inline void remove_all(ReadObjectArray *array)
{
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
}

static inline void destruct(ReadObjectArray *array)
{
    set_vftable(array, &ReadObjectArrayBase::vftable);
    remove_all(array);
    set_vftable(array, &ArrayRoot::vftable);
}

ReadObjectArray *ReadObjectArray::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int ReadObjectArray::read(ObjectStream *stream)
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
        ObjectKey entry;
        if (!((ObjectKey *)&entry)->ObjectKey::read(stream))
            stream->status = STATUS_MISUSE;
        int at = this->count;
        set_size(at + 1, -1, 1);
        elements[at] = entry;
    }
    return 1;
}

int ReadObjectArray::write(ObjectStream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

// --- the objects written -----------------------------------------------------------

static inline void destruct(StreamObjectArray *array)
{
    set_vftable(array, &StreamObjectArrayBase::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

StreamObjectArray *StreamObjectArray::deleting_destructor(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int StreamObjectArray::read(ObjectStream *stream)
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
        set_size(at + 1, -1, 1);
        elements[at] = object;
    }
    return 1;
}

// Where the object is among those written, or -1; added in its place
static inline int find(StreamObjectArray *array, CountedObject *object)
{
    int at = lower_bound(array, object);
    if (at < array->count && !array->comes_before(&object, array->elements[at]))
        return at;
    return -1;
}

static inline void add(StreamObjectArray *array, CountedObject *object)
{
    int at = lower_bound(array, object);
    int old = array->count;
    if (at < old) {
        array->set_size(old + 1, -1, 1);
        move_bytes(&array->elements[at + 1], &array->elements[at], (old - at) * sizeof *array->elements);
        array->elements[at] = 0;
    } else {
        array->set_size(at + 1, -1, 1);
    }
    array->elements[at] = object;
}

// An object written: its number, and the first time its class's and itself
static inline void write_object(ObjectStream *stream, CountedObject *object)
{
    if (!object) {
        write_value(stream, 0);
        return;
    }
    write_value(stream, ADDRESS_WORD(object));
    if (find(&stream->written_objects, object) >= 0)
        return;
    add(&stream->written_objects, object);
    if (write_by_kind(stream, object) && !object->write(stream))
        stream->status = STATUS_MISUSE;
}

int StreamObjectArray::write(ObjectStream *stream)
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

static inline int find(ReadObjectArray *array, const ObjectKey &key)
{
    int at = lower_bound(array, &key);
    if (at < array->count) {
        ObjectKey entry(key.object_number, key.object);
        if (!array->comes_before(&entry, &array->elements[at]))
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
            ObjectKey key(number, 0);
            at = find(&stream->read_objects, key);
            set_vftable(&key, &ArrayRoot::vftable);
        }
        if (at >= 0) {
            *object = stream->read_objects.elements[at].object;
        } else {
            *object = read_by_kind(stream);
            if (*object) {
                ObjectKey entry(number, *object);
                stream->read_objects.add_in_order(&entry);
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

CountedObject *ObjectStream::read_known_object()
{
    unsigned number = 0;
    read(&number, 4);
    if (!good())
        return 0;
    ObjectKey key(number, 0);
    const int at = find(&read_objects, key);
    set_vftable(&key, &ArrayRoot::vftable);
    if (at < 0) {
        status = STATUS_MISUSE;
        return 0;
    }
    return read_objects.elements[at].object;
}

// --- the stream ----------------------------------------------------------------------

inline void ObjectStream::construct()
{
    Stream::construct_called();
    written_objects.elements = 0;
    written_objects.grow_by = 0;
    written_objects.room = 0;
    written_objects.count = 0;
    written_objects.comes_before = is_object_before;
    set_vftable(&written_objects, &StreamObjectArray::vftable);
    read_objects.elements = 0;
    read_objects.grow_by = 0;
    read_objects.room = 0;
    read_objects.count = 0;
    read_objects.comes_before = is_number_lower;
    set_vftable(&read_objects, &ReadObjectArray::vftable);
    set_vftable(this, &vftable);
}

// Over a stream that is open: at its length and place
inline int ObjectStream::open(Stream *stream)
{
    this->stream = stream;
    if (!start(stream->mode, stream->data_start, stream->length))
        return 0;
    mode = stream->mode;
    status = stream->status;
    return 1;
}

// What's buffered written, the stream under it closed (its compression is
// this one's: it does none) and deleted
inline void ObjectStream::end()
{
    // What failed here only: the file under it isn't whole either
    if (!Stream::own_finish() && stream && stream->mode & MODE_WRITE && stream->good())
        stream->status = STATUS_FAILED;
    if (stream) {
        stream->mode &= ~MODE_LEVEL;
        stream->finish();
        take_state();
        if (stream)
            stream->deleting_destructor(1);
        stream = 0;
    }
}

inline void ObjectStream::destruct()
{
    set_vftable(this, &vftable);
    end();
    ::destruct(&read_objects);
    ::destruct(&written_objects);
    Stream::destruct_called();
}

ObjectStream *ObjectStream::construct_called()
{
    Stream::construct_called();
    stream = 0;
    written_objects.elements = 0;
    written_objects.grow_by = 0;
    written_objects.room = 0;
    written_objects.count = 0;
    written_objects.comes_before = is_object_before;
    set_vftable(&written_objects, &StreamObjectArray::vftable);
    read_objects.elements = 0;
    read_objects.grow_by = 0;
    read_objects.room = 0;
    read_objects.count = 0;
    read_objects.comes_before = is_number_lower;
    set_vftable(&read_objects, &ReadObjectArray::vftable);
    set_vftable(this, &vftable);
    return this;
}

ObjectStream *ObjectStream::construct_on(Stream *stream)
{
    construct();
    open(stream);
    return this;
}

int ObjectStream::attach(Stream *stream)
{
    return open(stream);
}

void ObjectStream::destruct_called()
{
    destruct();
}

ObjectStream *ObjectStream::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ObjectStream::own_finish()
{
    end();
    return 1;
}

int ObjectStream::own_read_block(void *data, int *size, int offset)
{
    int status = stream->read_block(data, size, offset);
    take_state();
    return status;
}

int ObjectStream::own_write_block(const void *data, int *size, int offset)
{
    int status = stream->write_block(data, size, offset);
    take_state();
    return status;
}

int ObjectStream::own_flush_file()
{
    int status = stream->flush_file();
    take_state();
    return status;
}
