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
static __forceinline Stream *read_value(Stream *stream, T &value)
{
    NOT_AN_ADDRESS(T)
    stream->read(&value, sizeof value);
    return stream;
}

template <class T>
static __forceinline Stream *write_value(Stream *stream, T value)
{
    NOT_AN_ADDRESS(T)
    stream->write(&value, sizeof value);
    return stream;
}

// A block of bytes written, the same way
static __forceinline void write_bytes(Stream *stream, const void *data, unsigned size)
{
    stream->write(data, size);
}

// A position read or written; where it can't be, the stream's status says so
static __forceinline void read_position(Stream *stream, Position &position)
{
    if (!position.read(stream))
        stream->status = STATUS_MISUSE;
}

static __forceinline void write_position(Stream *stream, Position &position)
{
    if (!position.write(stream))
        stream->status = STATUS_MISUSE;
}

// A held object read: the one there let go of
template <class T>
static __forceinline void read_object(Stream *stream, T *&slot)
{
    let_go(slot);
    slot = 0;
    stream->read_object((CountedObject **)&slot);
}

// A word (or a value of another size) read, or a word written, and the
// stream asked whether it's still good, in the two ways the game's inline
// functions ask it. Nobody does anything with the answer, so all that's left
// of the test is what it loads.
static __forceinline bool good_at_once(Stream *stream)
{
    return (stream->mode & (MODE_READ | MODE_WRITE)) != 0 && stream->status == 0;
}
static __forceinline int read_checked(Stream *stream, void *word, unsigned size)
{
    if (!stream->read(word, size)->good())
        return 0;
    return 1;
}
static __forceinline int read_checked_at_once(Stream *stream, void *word)
{
    if (!good_at_once(stream->read(word, 4)))
        return 0;
    return 1;
}
static __forceinline int write_checked(Stream *stream, int word)
{
    if (!good_at_once(stream->write(&word, 4)))
        return 0;
    return 1;
}
// VC6 warns of the empty statements (C4390), which its code depends on
#pragma warning(disable: 4390)
static __forceinline void read_word(Stream *stream, void *word, unsigned size = 4)
{
    if (!read_checked(stream, word, size))
        ;
}
static __forceinline void read_field(Stream *stream, void *word)
{
    if (!read_checked_at_once(stream, word))
        ;
}
static __forceinline void write_word(Stream *stream, int word)
{
    if (!write_checked(stream, word))
        ;
}

// The objects' classes a stream can make, by kind (src/counted.cpp): the
// object written by its kind, and one made of the kind read
extern "C" int __stdcall write_by_kind(Stream *stream, CountedObject *object);
extern "C" CountedObject *__stdcall read_by_kind(Stream *stream);
extern "C" CountedObject *__stdcall make_by_kind(unsigned kind);

// A string read (src/strings.cpp)
extern "C" Stream *__stdcall read_string(Stream *stream, ByteText *string);
extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);                    // and UTF-16

extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

// Whether the save being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall save_is_at_least(int major, int minor);

// A text, its length first
static __forceinline void write_length_text(Stream *stream, const WCHAR *text)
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
