// A value read from a stream or written to one: the game has these inline
// in everything that saves itself (the stream's >> and <<).
#ifndef E2150_SERIAL_H
#define E2150_SERIAL_H

#include "position.h"
#include "stream.h"

// An address means nothing in a file, and is as long as the build's
#ifdef PORT
template <class T> struct SavedAddress { static const bool value = false; };
template <class T> struct SavedAddress<T *> { static const bool value = true; };
#define NOT_AN_ADDRESS(T) static_assert(!SavedAddress<T>::value, "an address saved");
#else
#define NOT_AN_ADDRESS(T)
#endif

template <class T>
static __forceinline Class_0073d078 *read_value(Class_0073d078 *stream, T &value)
{
    NOT_AN_ADDRESS(T)
    stream->FUN_006f4590(&value, sizeof value);
    return stream;
}

template <class T>
static __forceinline Class_0073d078 *write_value(Class_0073d078 *stream, T value)
{
    NOT_AN_ADDRESS(T)
    stream->FUN_006f4990(&value, sizeof value);
    return stream;
}

// A block of bytes written, the same way
static __forceinline void write_bytes(Class_0073d078 *stream, const void *data, unsigned size)
{
    stream->FUN_006f4990(data, size);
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
    stream->FUN_006ef240((Class_0073d150 **)&slot);
}

// A word (or a value of another size) read, or a word written, and the
// stream asked whether it's still good, in the two ways the game's inline
// functions ask it. Nobody does anything with the answer, so all that's left
// of the test is what it loads.
static __forceinline bool good_at_once(Class_0073d078 *stream)
{
    return (stream->field_4 & (MODE_READ | MODE_WRITE)) != 0 && stream->field_8 == 0;
}
static __forceinline int read_checked(Class_0073d078 *stream, void *word, unsigned size)
{
    if (!stream->FUN_006f4590(word, size)->good())
        return 0;
    return 1;
}
static __forceinline int read_checked_at_once(Class_0073d078 *stream, void *word)
{
    if (!good_at_once(stream->FUN_006f4590(word, 4)))
        return 0;
    return 1;
}
static __forceinline int write_checked(Class_0073d078 *stream, int word)
{
    if (!good_at_once(stream->FUN_006f4990(&word, 4)))
        return 0;
    return 1;
}
// VC6 warns of the empty statements (C4390), which its code depends on
#pragma warning(disable: 4390)
static __forceinline void read_word(Class_0073d078 *stream, void *word, unsigned size = 4)
{
    if (!read_checked(stream, word, size))
        ;
}
static __forceinline void read_field(Class_0073d078 *stream, void *word)
{
    if (!read_checked_at_once(stream, word))
        ;
}
static __forceinline void write_word(Class_0073d078 *stream, int word)
{
    if (!write_checked(stream, word))
        ;
}

// The objects' classes a stream can make, by kind (src/counted.cpp): the
// object written by its kind, and one made of the kind read
extern "C" int __stdcall FUN_006ffe70(Class_0073d078 *stream, Class_0073d150 *object);
extern "C" Class_0073d150 *__stdcall FUN_006ffee0(Class_0073d078 *stream);
extern "C" Class_0073d150 *__stdcall FUN_006fff30(unsigned kind);

// A string read (src/strings.cpp)
extern "C" Class_0073d078 *__stdcall FUN_006ff0e0(Class_0073d078 *stream, Type_006fe590 *string);
extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string);  // and UTF-16

extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string);

// Whether the save being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// A text, its length first
static __forceinline void write_length_text(Class_0073d078 *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_value(stream, 0);
}

#endif
