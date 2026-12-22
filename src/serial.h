// A value read from a stream or written to one: the game has these inline
// in everything that saves itself (the stream's >> and <<). They leave the
// stream the call returns in a local nobody reads; volatile keeps ours from
// dropping it, as the original's compiler didn't.
#ifndef E2150_SERIAL_H
#define E2150_SERIAL_H

#include "position.h"
#include "stream.h"

template <class T>
static __forceinline Class_0073d078 *read_value(Class_0073d078 *stream, T &value)
{
    Class_0073d078 *volatile result = stream->FUN_006f4590(&value, sizeof value);
    return stream;
}

template <class T>
static __forceinline Class_0073d078 *write_value(Class_0073d078 *stream, T value)
{
    Class_0073d078 *volatile result = stream->FUN_006f4990(&value, sizeof value);
    return stream;
}

// A block of bytes written, the same way
static __forceinline void write_bytes(Class_0073d078 *stream, const void *data, unsigned size)
{
    Class_0073d078 *volatile result = stream->FUN_006f4990(data, size);
}

// A position read or written; where it can't be, the stream's status says so
static __forceinline void read_position(Class_0073d078 *stream, Type_004127b0 &position)
{
    if (!position.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
}

static __forceinline void write_position(Class_0073d078 *stream, Type_004127b0 &position)
{
    if (!position.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
}

// A held object read: the one there let go of
template <class T>
static __forceinline void read_object(Class_0073d078 *stream, T *&slot)
{
    let_go(slot);
    slot = 0;
    Class_0073d078 *volatile result =
        (Class_0073d078 *)stream->FUN_006ef240((Class_0073d150 **)&slot);
}

// The objects' classes a stream can make, by kind (src/counted.cpp): the
// object written by its kind, and one made of the kind read
extern "C" int __stdcall FUN_006ffe70(Class_0073d078 *stream, Class_0073d150 *object);
extern "C" Class_0073d150 *__stdcall FUN_006ffee0(Class_0073d078 *stream);
extern "C" Class_0073d150 *__stdcall FUN_006fff30(unsigned kind);

// A string read (src/strings.cpp)
extern "C" Class_0073d078 *__stdcall FUN_006ff0e0(Class_0073d078 *stream, Type_006fe590 *string);

// Whether the save being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

#endif
