// The game's strings (Type_006fe590, src/string.h): the pieces out of line,
// and the hash of the table of strings by key.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "serial.h"

// --- buffers ----------------------------------------------------------------

// A buffer for length characters, one reference, inline. The room is counted
// in characters of UTF-16, twice what these bytes need
static __forceinline Type_006fe590::Buffer *new_buffer(unsigned room, unsigned length)
{
    Type_006fe590::Buffer *buffer =
        (Type_006fe590::Buffer *)FUN_006f32e0(room * sizeof(WCHAR)
                                                      + sizeof(Type_006fe590::Buffer));
    buffer->field_4 = room;
    buffer->field_8 = length;
    buffer->field_0 = 1;
    return buffer;
}

Type_006fe590 *Type_006fe590::FUN_006fe230()
{
    field_0 = 0;
    init();
    return this;
}

Type_006fe590 *Type_006fe590::FUN_006fe1f0(unsigned flags)
{
    release();
    field_0 = 0;
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Type_006fe590::FUN_006fe590(unsigned length)
{
    field_0 = (Buffer *)FUN_006f32e0(length * sizeof(WCHAR) + sizeof(Buffer));
    field_0->field_4 = length;
    field_0->field_8 = length;
    field_0->field_0 = 1;
}

// Lost Souls made its class of bytes from the one of UTF-16: room for twice
// the characters, and as much copied
void Type_006fe590::LS_007170d0(unsigned room)
{
    if (field_0) {
        Buffer *buffer = (Buffer *)FUN_006f32e0(room * sizeof(WCHAR) + sizeof(Buffer));
        buffer->field_4 = room;
        buffer->field_8 = field_0->field_8;
        buffer->field_0 = 1;
        memcpy(buffer->field_c, field_0->field_c, field_0->field_8 * sizeof(WCHAR));
        buffer->field_c[field_0->field_8] = 0;
        Type_006fe590::Buffer *old = field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        field_0 = buffer;
    } else {
        field_0 = (Buffer *)FUN_006f32e0(room * sizeof(WCHAR) + sizeof(Buffer));
        field_0->field_4 = room;
        field_0->field_8 = 0;
        field_0->field_0 = 1;
    }
}

// 0x6fe660, inline in 0x6fe4d0, 0x6fe6e0 and 0x6ff0e0
static __forceinline void new_room(Type_006fe590 *string, unsigned room)
{
    if (string->field_0) {
        Type_006fe590::Buffer *buffer = new_buffer(room, 0);
        Type_006fe590::Buffer *old = string->field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        string->field_0 = buffer;
    } else {
        string->field_0 = (Type_006fe590::Buffer *)FUN_006f32e0(room * sizeof(WCHAR)
                                                      + sizeof(Type_006fe590::Buffer));
        string->field_0->field_4 = room;
        string->field_0->field_8 = 0;
        string->field_0->field_0 = 1;
    }
}

void Type_006fe590::FUN_006fe660(unsigned room)
{
    new_room(this, room);
}

char *Type_006fe590::FUN_006fe460(unsigned length, int clear)
{
    if (field_0->field_0 > 1 || field_0->field_8 < length)
        LS_007170d0(length);
    if (clear)
        field_0->field_c[0] = 0;
    return field_0->field_c;
}

void Type_006fe590::FUN_006fe4a0(int length)
{
    field_0->field_8 = length;
    field_0->field_c[length] = 0;
}

// --- the texts by key -------------------------------------------------------

extern "C" void __stdcall FUN_006fe4c0(int (__stdcall *function)(Type_006fe590 *out, const char *key))
{
    DAT_00757544 = function;
}

// The assignment (Type_006fe590::assign) with the buffers' code inline too
static __forceinline void assign_inline(Type_006fe590 *string, const char *text)
{
    unsigned length = strlen(text);
    if (!string->field_0) {
        string->field_0 = (Type_006fe590::Buffer *)FUN_006f32e0(length * sizeof(WCHAR)
                                                      + sizeof(Type_006fe590::Buffer));
        string->field_0->field_4 = length;
        string->field_0->field_8 = length;
        string->field_0->field_0 = 1;
    } else if (string->field_0->field_0 > 1 || string->field_0->field_4 < length) {
        Type_006fe590::Buffer *buffer = new_buffer(string->field_0->field_8 + length, 0);
        Type_006fe590::Buffer *old = string->field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        string->field_0 = buffer;
    }
    Type_006fe590::Buffer *buffer = string->field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

extern "C" int __stdcall FUN_006fe4d0(LSType_00715ff0 *out, const char *key)
{
    Type_006fe590 bytes;
    unsigned length = strlen(key);
    bytes.field_0 = new_buffer(length, length);
    memcpy(bytes.field_0->field_c, key, length);
    bytes.field_0->field_8 = length;
    bytes.field_0->field_c[length] = 0;
    LSType_00715ff0 text;
    bytes.LS_00717dd0(&text);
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
void Type_006fe590::FUN_006fe6e0(const char *format, va_list arguments)
{
    va_list first = arguments;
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
        case 's': {
            const char *text = va_arg(arguments, const char *);
            if (!text) {
                item = 6;               // "(null)"
            } else {
                item = lstrlenA(text);
                item = max(1, item);
            }
            break;
        }
        case 'S': {
            const wchar_t *text = va_arg(arguments, const wchar_t *);
            if (!text) {
                item = 6;
            } else {
                item = wcslen(text);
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
        case 's' | FORMAT_LONG:
        case 'S' | FORMAT_LONG: {
            const wchar_t *text = va_arg(arguments, const wchar_t *);
            if (!text) {
                item = 6;
            } else {
                item = wcslen(text);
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
    field_0->field_8 = _vsnprintf(field_0->field_c, longest + 1, format, first);
}

// --- in a stream ------------------------------------------------------------

// A string read: its length, then its characters. The stream, for the next.
extern "C" Class_0073d078 *__stdcall FUN_006ff0e0(Class_0073d078 *stream, Type_006fe590 *string)
{
    int length = 0;
    read_value(stream, length);
    new_room(string, length);
    Class_0073d078 *volatile result = stream->FUN_006f4590(string->field_0->field_c, length);
    string->field_0->field_8 = length;
    string->field_0->field_c[length] = 0;
    return stream;
}

// --- parts ------------------------------------------------------------------

void Type_006fe590::FUN_006ff1a0()
{
    if (field_0->field_0 > 1)
        LS_007170d0(field_0->field_8);
    char *spaces = 0;                   // the run of spaces c is in, if any
    for (char *c = field_0->field_c; *c; c++) {
        if (isspace(*c)) {
            if (!spaces)
                spaces = c;
        } else {
            spaces = 0;
        }
    }
    if (spaces) {
        *spaces = 0;
        field_0->field_8 = spaces - field_0->field_c;
    }
}

void Type_006fe590::FUN_006ff200()
{
    if (field_0->field_0 > 1)
        LS_007170d0(field_0->field_8);
    const char *c = field_0->field_c;
    while (isspace(*c))
        c++;
    FUN_0071eb10(field_0->field_c, c,
                 (field_0->field_8 - (c - field_0->field_c) + 1) * sizeof(WCHAR));
    field_0->field_8 -= c - field_0->field_c;
}

// 0x6ff440 inline: the first count characters
static __forceinline void left(Type_006fe590 *out, const Type_006fe590 *string, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)string->field_0->field_8)
        count = string->field_0->field_8;
    Type_006fe590 part;
    part.make(string->field_0->field_c, count);
    part.give(out);
    part.field_0 = 0;
}

Type_006fe590 *Type_006fe590::FUN_006ff270(Type_006fe590 *out, const char *ends)
{
    Type_006fe590 token;
    token.init();
    int length = strcspn(field_0->field_c, ends);
    {
        Type_006fe590 first;
        left(&first, this, length);
        token.ref(&first);
        first.release();
    }
    field_0->field_8 -= length;
    FUN_0071eb10(field_0->field_c, field_0->field_c + length,
                 (field_0->field_8 + 1) * sizeof(WCHAR));
    out->field_0 = token.field_0;
    out->field_0->field_0++;
    if (token.field_0 && --token.field_0->field_0 == 0)
        FUN_0071e2bc(token.field_0);
    return out;
}

Type_006fe590 *Type_006fe590::FUN_006ff390(Type_006fe590 *out, int start)
{
    FUN_006ff3b0(out, start, field_0->field_8 - start);
    return out;
}

// A new string of length characters, 0x6fe590's code inline
static __forceinline void make_inline(Type_006fe590 *string, const char *text, int length)
{
    string->field_0 = (Type_006fe590::Buffer *)FUN_006f32e0(length * sizeof(WCHAR)
                                                      + sizeof(Type_006fe590::Buffer));
    string->field_0->field_4 = length;
    string->field_0->field_8 = length;
    string->field_0->field_0 = 1;
    Type_006fe590::Buffer *buffer = string->field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

Type_006fe590 *Type_006fe590::FUN_006ff3b0(Type_006fe590 *out, int start, int count)
{
    if (start < 0)
        start = 0;
    if (count < 0)
        count = 0;
    if (start + count > (int)field_0->field_8)
        count = field_0->field_8 - start;
    if (start > (int)field_0->field_8)
        count = 0;
    Type_006fe590 part;
    make_inline(&part, field_0->field_c + start, count);
    return part.give_part(out);
}

Type_006fe590 *Type_006fe590::FUN_006ff440(Type_006fe590 *out, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)field_0->field_8)
        count = field_0->field_8;
    Type_006fe590 part;
    make_inline(&part, field_0->field_c, count);
    return part.give_part(out);
}

Type_006fe590 *Type_006fe590::FUN_006ff4c0(Type_006fe590 *out, int count)
{
    int length = field_0->field_8;
    if (count < 0)
        count = 0;
    else if (count > length)
        count = length;
    Type_006fe590 part;
    make_inline(&part, field_0->field_c + length - count, count);
    return part.give_part(out);
}

int Type_006fe590::FUN_006ff540(char c, int start)
{
    char *found = strchr(field_0->field_c + start + 1, (unsigned char)c);
    if (!found)
        return -1;
    return found - field_0->field_c;
}

int Type_006fe590::FUN_006ff580(char c, int start)
{
    char *found = strrchr(field_0->field_c + start + 1, (unsigned char)c);
    if (!found)
        return -1;
    return found - field_0->field_c;
}

// --- joined -----------------------------------------------------------------

extern "C" Type_006fe590 *__stdcall FUN_006ff5c0(Type_006fe590 *out, const Type_006fe590 *a, const Type_006fe590 *b)
{
    Type_006fe590 joined;
    joined.init();
    joined.ref(a);
    joined.append(b->field_0->field_c);
    return joined.give(out);
}

extern "C" Type_006fe590 *__stdcall FUN_006ff6a0(Type_006fe590 *out, const Type_006fe590 *a, const char *b)
{
    Type_006fe590 joined;
    joined.init();
    joined.ref(a);
    joined.append(b);
    return joined.give(out);
}

extern "C" Type_006fe590 *__stdcall FUN_006ff780(Type_006fe590 *out, const char *a, const Type_006fe590 *b)
{
    Type_006fe590 joined;
    joined.init();
    assign_inline(&joined, a);
    joined.append(b->field_0->field_c);
    return joined.give(out);
}

// --- the hash ---------------------------------------------------------------

// A key's hash in the game's table of strings by key (DAT_00a66d2c: the
// language table's texts, 0x6ee0e0, and the strings 0x6eda90 keeps), case
// blind: each character, lowercased, added to 33 times the hash so far.
// __stdcall: the original returns with ret 4.
extern "C" unsigned int __stdcall FUN_006ffde0(const char *key)
{
    unsigned int hash = 0;
    while (*key)
        hash = hash * 33 + tolower(*key++);
    return hash;
}

// And with its arguments one by one (MFC's Format)
extern "C" void __cdecl LS_004675e0(Type_006fe590 *out, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    out->FUN_006fe6e0(format, arguments);
}
