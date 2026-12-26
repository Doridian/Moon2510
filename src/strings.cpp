// The game's strings (ByteText, src/string.h): the pieces out of line,
// and the hash of the table of strings by key.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "serial.h"
#include "port.h"

// --- buffers ----------------------------------------------------------------

// A buffer for length characters, one reference, inline. The room is counted
// in characters of UTF-16, twice what these bytes need
static __forceinline ByteText::Buffer *new_buffer(unsigned room, unsigned length)
{
    ByteText::Buffer *buffer =
        (ByteText::Buffer *)allocate_cleared(room * sizeof(WCHAR)
                                                      + sizeof(ByteText::Buffer));
    buffer->room = room;
    buffer->length = length;
    buffer->references = 1;
    return buffer;
}

ByteText *ByteText::construct()
{
    buffer = 0;
    init();
    return this;
}

ByteText *ByteText::deleting_destructor(unsigned flags)
{
    release();
    buffer = 0;
    if (flags & 1)
        deallocate(this);
    return this;
}

ByteText *ByteText::construct_from_text(const char *text)
{
    make(text);
    return this;
}

void ByteText::make_buffer(unsigned length)
{
    buffer = (Buffer *)allocate_cleared(length * sizeof(WCHAR) + sizeof(Buffer));
    buffer->room = length;
    buffer->length = length;
    buffer->references = 1;
}

// The original's class of bytes is made from the one of UTF-16: room for twice
// the characters, and as much copied
void ByteText::reserve(unsigned room)
{
    if (buffer) {
        Buffer *buffer = (Buffer *)allocate_cleared(room * sizeof(WCHAR) + sizeof(Buffer));
        buffer->room = room;
        buffer->length = this->buffer->length;
        buffer->references = 1;
        memcpy(buffer->text, this->buffer->text, this->buffer->length * sizeof(WCHAR));
        buffer->text[this->buffer->length] = 0;
        ByteText::Buffer *old = this->buffer;
        if (--old->references == 0)
            deallocate(old);
        this->buffer = buffer;
    } else {
        buffer = (Buffer *)allocate_cleared(room * sizeof(WCHAR) + sizeof(Buffer));
        buffer->room = room;
        buffer->length = 0;
        buffer->references = 1;
    }
}

// An empty buffer with this room in place of the one there, inline
static __forceinline void new_room(ByteText *string, unsigned room)
{
    if (string->buffer) {
        ByteText::Buffer *buffer = new_buffer(room, 0);
        ByteText::Buffer *old = string->buffer;
        if (--old->references == 0)
            deallocate(old);
        string->buffer = buffer;
    } else {
        string->buffer = (ByteText::Buffer *)allocate_cleared(room * sizeof(WCHAR)
                                                      + sizeof(ByteText::Buffer));
        string->buffer->room = room;
        string->buffer->length = 0;
        string->buffer->references = 1;
    }
}

void ByteText::reserve_empty(unsigned room)
{
    new_room(this, room);
}

char *ByteText::get_buffer(unsigned length, int clear)
{
    if (buffer->references > 1 || buffer->length < length)
        reserve(length);
    if (clear)
        buffer->text[0] = 0;
    return buffer->text;
}

void ByteText::release_buffer(int length)
{
    buffer->length = length;
    buffer->text[length] = 0;
}

// --- the texts by key -------------------------------------------------------

extern "C" void __stdcall set_look_up_function(int (__stdcall *function)(ByteText *out, const char *key))
{
    g_look_up_function = function;
}

// The assignment (ByteText::assign) with the buffers' code inline too
static __forceinline void assign_inline(ByteText *string, const char *text)
{
    unsigned length = strlen(text);
    if (!string->buffer) {
        string->buffer = (ByteText::Buffer *)allocate_cleared(length * sizeof(WCHAR)
                                                      + sizeof(ByteText::Buffer));
        string->buffer->room = length;
        string->buffer->length = length;
        string->buffer->references = 1;
    } else if (string->buffer->references > 1 || string->buffer->room < length) {
        ByteText::Buffer *buffer = new_buffer(string->buffer->length + length, 0);
        ByteText::Buffer *old = string->buffer;
        if (--old->references == 0)
            deallocate(old);
        string->buffer = buffer;
    }
    ByteText::Buffer *buffer = string->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

extern "C" int __stdcall widen_text(WideText *out, const char *key)
{
    ByteText bytes;
    unsigned length = strlen(key);
    bytes.buffer = new_buffer(length, length);
    memcpy(bytes.buffer->text, key, length);
    bytes.buffer->length = length;
    bytes.buffer->text[length] = 0;
    WideText text;
    bytes.to_wide(&text);
    out->ref(&text);
    text.destroy();
    bytes.release();
    return 1;
}

// --- formatting -------------------------------------------------------------

// The size modifiers, over the conversion's character
enum {
    FORMAT_SHORT = 0x10000,             // "h"
    FORMAT_LONG = 0x20000               // "l"
};

// MFC's CString::FormatV, by its code: the longest the text can be, counted
// from the format, then the text printed into a buffer of that size
void ByteText::format_list(const char *format, va_list arguments)
{
    COPY_ARGUMENTS(first, arguments);
    int longest = 0;
    for (const char *c = format; *c; c++) {
        if (*c != '%' || *++c == '%') {
            longest += strlen(c);       // MFC's own mistake: the rest, not a character
            continue;
        }
        int item = 0;
        int width = 0;
        for (; *c; c++) {
            if (*c == '#')
                longest += 2;
            else if (*c == '*')
                width = va_arg(arguments, int);
            else if (*c == '-' || *c == '+' || *c == '0' || *c == ' ')
                ;
            else
                break;
        }
        if (width == 0) {
            width = atoi(c);
            for (; *c && isdigit(*c); c++)
                ;
        }
        int precision = 0;
        if (*c == '.') {
            c++;
            if (*c == '*') {
                precision = va_arg(arguments, int);
                c++;
            } else {
                precision = atoi(c);
                for (; *c && isdigit(*c); c++)
                    ;
            }
        }
        int modifier = 0;
        switch (*c) {
        case 'h':
            modifier = FORMAT_SHORT;
            c++;
            break;
        case 'l':
            modifier = FORMAT_LONG;
            c++;
            break;
        case 'F':
        case 'N':
        case 'L':
            c++;
            break;
        }
        switch (*c | modifier) {
        case 'c':
        case 'C':
            item = 2;
            va_arg(arguments, int);
            break;
        case 'c' | FORMAT_SHORT:
        case 'C' | FORMAT_SHORT:
            item = 2;
            va_arg(arguments, int);
            break;
        case 'c' | FORMAT_LONG:
        case 'C' | FORMAT_LONG:
            item = 2;
            va_arg(arguments, int);
            break;
        // The original measures the wide ones as bytes too, so to their first
        // zero byte
        case 's':
        case 'S':
        case 's' | FORMAT_LONG:
        case 'S' | FORMAT_LONG: {
            const char *text = va_arg(arguments, const char *);
            if (!text) {
                item = 6;               // "(null)"
            } else {
                item = strlen(text);
                item = max(1, item);
            }
            break;
        }
        case 's' | FORMAT_SHORT:
        case 'S' | FORMAT_SHORT: {
            const char *text = va_arg(arguments, const char *);
            if (!text) {
                item = 6;
            } else {
                item = lstrlenA(text);
                item = max(1, item);
            }
            break;
        }
        }
        if (item != 0) {
            item = max(item, width);
            if (precision != 0)
                item = min(item, precision);
        } else {
            switch (*c) {
            case 'd':
            case 'i':
            case 'u':
            case 'x':
            case 'X':
            case 'o':
                va_arg(arguments, int);
                item = 32;
                item = max(item, width + precision);
                break;
            case 'e':
            case 'f':
            case 'g':
            case 'G':
                va_arg(arguments, double);
                item = 128;
                item = max(item, width + precision);
                break;
            case 'p':
                va_arg(arguments, void *);
                item = 32;
                item = max(item, width + precision);
                break;
            case 'n':
                va_arg(arguments, int *);
                break;
            }
        }
        longest += item;
    }
    new_room(this, longest);
    buffer->length = _vsnprintf(buffer->text, longest + 1, format, first);
}

// --- in a stream ------------------------------------------------------------

// A string read: its length, then its characters. The stream, for the next.
extern "C" Stream *__stdcall read_string(Stream *stream, ByteText *string)
{
    int length = 0;
    read_value(stream, length);
    new_room(string, length);
    Stream *volatile result = stream->read(string->buffer->text, length);
    string->buffer->length = length;
    string->buffer->text[length] = 0;
    return stream;
}

// --- parts ------------------------------------------------------------------

void ByteText::trim_right()
{
    if (buffer->references > 1)
        reserve(buffer->length);
    char *spaces = 0;                   // the run of spaces c is in, if any
    for (char *c = buffer->text; *c; c++) {
        if (isspace(*c)) {
            if (!spaces)
                spaces = c;
        } else {
            spaces = 0;
        }
    }
    if (spaces) {
        *spaces = 0;
        buffer->length = spaces - buffer->text;
    }
}

void ByteText::trim_left()
{
    if (buffer->references > 1)
        reserve(buffer->length);
    const char *c = buffer->text;
    while (isspace(*c))
        c++;
    move_bytes(buffer->text, c,
               (buffer->length - (c - buffer->text) + 1) * sizeof(WCHAR));
    buffer->length -= c - buffer->text;
}

// ByteText::left inline: the first count characters
static __forceinline void left(ByteText *out, const ByteText *string, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)string->buffer->length)
        count = string->buffer->length;
    ByteText part;
    part.make(string->buffer->text, count);
    part.give(out);
    part.buffer = 0;
}

ByteText *ByteText::take_until(ByteText *out, const char *ends)
{
    ByteText token;
    token.init();
    int length = strcspn(buffer->text, ends);
    {
        ByteText first;
        ::left(&first, this, length);
        token.ref(&first);
        first.release();
    }
    buffer->length -= length;
    move_bytes(buffer->text, buffer->text + length,
               (buffer->length + 1) * sizeof(WCHAR));
    out->buffer = token.buffer;
    out->buffer->references++;
    if (token.buffer && --token.buffer->references == 0)
        deallocate(token.buffer);
    return out;
}

ByteText *ByteText::from(ByteText *out, int start)
{
    middle(out, start, buffer->length - start);
    return out;
}

// A new string of length characters, make_buffer's code inline
static __forceinline void make_inline(ByteText *string, const char *text, int length)
{
    string->buffer = (ByteText::Buffer *)allocate_cleared(length * sizeof(WCHAR)
                                                      + sizeof(ByteText::Buffer));
    string->buffer->room = length;
    string->buffer->length = length;
    string->buffer->references = 1;
    ByteText::Buffer *buffer = string->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

ByteText *ByteText::middle(ByteText *out, int start, int count)
{
    if (start < 0)
        start = 0;
    if (count < 0)
        count = 0;
    if (start + count > (int)buffer->length)
        count = buffer->length - start;
    if (start > (int)buffer->length)
        count = 0;
    ByteText part;
    make_inline(&part, buffer->text + start, count);
    return part.give_part(out);
}

ByteText *ByteText::left(ByteText *out, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)buffer->length)
        count = buffer->length;
    ByteText part;
    make_inline(&part, buffer->text, count);
    return part.give_part(out);
}

ByteText *ByteText::right(ByteText *out, int count)
{
    int length = buffer->length;
    if (count < 0)
        count = 0;
    else if (count > length)
        count = length;
    ByteText part;
    make_inline(&part, buffer->text + length - count, count);
    return part.give_part(out);
}

int ByteText::find(char character, int start)
{
    char *found = strchr(buffer->text + start + 1, character);
    if (!found)
        return -1;
    return found - buffer->text;
}

int ByteText::find_last(char character, int start)
{
    char *found = strrchr(buffer->text + start + 1, character);
    if (!found)
        return -1;
    return found - buffer->text;
}

// --- joined -----------------------------------------------------------------

extern "C" ByteText *__stdcall join_strings(ByteText *out, const ByteText *first, const ByteText *second)
{
    ByteText joined;
    joined.init();
    joined.ref(first);
    joined.append(second->buffer->text);
    return joined.give(out);
}

extern "C" ByteText *__stdcall join_byte_texts(ByteText *out, const ByteText *first, const char *second)
{
    ByteText joined;
    joined.init();
    joined.ref(first);
    joined.append(second);
    return joined.give(out);
}

// --- the hash ---------------------------------------------------------------

// A key's hash in the game's table of strings by key (DAT_00a89d4c: the
// language table's texts, load_language_table, and the strings kept_text keeps), case
// blind: each character, lowercased, added to 33 times the hash so far.
// __stdcall: the original returns with ret 4.
extern "C" unsigned int __stdcall hash_ignoring_case(const char *key)
{
    unsigned int hash = 0;
    while (*key)
        hash = hash * 33 + tolower(*key++);
    return hash;
}

// And with its arguments one by one (MFC's Format)
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    out->format_list(format, arguments);
}
