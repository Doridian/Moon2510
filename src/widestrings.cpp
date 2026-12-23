// Lost Souls' strings of what is shown (LSType_00715ff0, src/string.h), in
// UTF-16: the pieces out of line, which are those of the strings of bytes
// (src/strings.cpp) again, and the two kinds made from each other.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "collection.h"
#include "serial.h"
#include "string.h"
#include "port.h"

// --- buffers ----------------------------------------------------------------

typedef LSType_00715ff0::Buffer WideBuffer;

// A buffer for length characters, one reference, inline
static __forceinline WideBuffer *new_buffer(unsigned room, unsigned length)
{
    WideBuffer *buffer = (WideBuffer *)FUN_006f32e0(room * sizeof(WCHAR) + 0x10);
    buffer->field_4 = room;
    buffer->field_8 = length;
    buffer->field_0 = 1;
    return buffer;
}

void LSType_00715ff0::LS_00716020(unsigned room)
{
    if (field_0) {
        WideBuffer *buffer = (WideBuffer *)FUN_006f32e0(room * sizeof(WCHAR) + 0x10);
        buffer->field_4 = room;
        buffer->field_8 = field_0->field_8;
        buffer->field_0 = 1;
        memcpy(buffer->field_c, field_0->field_c, field_0->field_8 * sizeof(WCHAR));
        buffer->field_c[field_0->field_8] = 0;
        WideBuffer *old = field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        field_0 = buffer;
    } else {
        field_0 = (WideBuffer *)FUN_006f32e0(room * sizeof(WCHAR) + 0x10);
        field_0->field_4 = room;
        field_0->field_8 = 0;
        field_0->field_0 = 1;
    }
}

// An empty buffer with this room in place of the one there (0x6fe660), inline
template <class T>
static __forceinline void new_room(T *string, unsigned room)
{
    typedef typename T::Buffer Buffer;
    if (string->field_0) {
        Buffer *buffer = (Buffer *)new_buffer(room, 0);
        Buffer *old = string->field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        string->field_0 = buffer;
    } else {
        string->field_0 = (Buffer *)FUN_006f32e0(room * sizeof(WCHAR) + 0x10);
        string->field_0->field_4 = room;
        string->field_0->field_8 = 0;
        string->field_0->field_0 = 1;
    }
}

// A new string of length characters, 0x6fe590's code inline (as large for
// bytes as for UTF-16)
static __forceinline void make_inline(LSType_00715ff0 *string, const WCHAR *text, int length)
{
    string->field_0 = new_buffer(length, length);
    WideBuffer *buffer = string->field_0;
    memcpy(buffer->field_c, text, length * sizeof(WCHAR));
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}
static __forceinline void make_inline(Type_006fe590 *string, const char *text, int length)
{
    string->field_0 = (Type_006fe590::Buffer *)new_buffer(length, length);
    Type_006fe590::Buffer *buffer = string->field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// --- formatting -------------------------------------------------------------

// The size modifiers, over the conversion's character
enum {
    FORMAT_SHORT = 0x10000,             // "h"
    FORMAT_LONG = 0x20000               // "l"
};

// MFC's CString::FormatV (Type_006fe590::FUN_006fe6e0) for UTF-16. Every
// character of the format counts as all that follow it: what MFC's _tclen
// comes to there.
void LSType_00715ff0::LS_00716140(const WCHAR *format, va_list arguments)
{
    COPY_ARGUMENTS(first, arguments);
    int longest = 0;
    for (const WCHAR *c = format; *c; c++) {
        if (*c != '%' || *++c == '%') {
            longest += wcslen(c);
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
            width = _wtoi(c);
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
                precision = _wtoi(c);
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
        case 'c' | FORMAT_SHORT:
        case 'C' | FORMAT_SHORT:
        case 'c' | FORMAT_LONG:
        case 'C' | FORMAT_LONG:
            item = 2;
            va_arg(arguments, int);
            break;
        case 's':
        case 'S':
        case 's' | FORMAT_LONG:
        case 'S' | FORMAT_LONG: {
            const WCHAR *text = va_arg(arguments, const WCHAR *);
            if (!text) {
                item = 6;               // "(null)"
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
    field_0->field_8 = _vsnwprintf(field_0->field_c, longest + 1, format, first);
}

// What stands where a text asks for an argument there isn't
extern "C" const WCHAR DAT_0075759c[];

// A text by its key with the arguments in it: "<%0>" is the first of them,
// "<%1>" the second. After the last argument comes a 0.
extern "C" void __cdecl FUN_006fead0(LSType_00715ff0 *out, const char *key, ...)
{
    enum { PLAIN, OPENED, PERCENT, NUMBER };

    LSType_00715ff0 text;
    text.init();
    look_up_text(&text, key);
    int length = text.field_0->field_8;
    int longest = length + 1;
    const WCHAR *argument;
    va_list arguments;
    va_start(arguments, key);
    while ((argument = va_arg(arguments, const WCHAR *)) != 0)
        longest += lstrlenW(argument);
    new_room(out, longest);
    int state = PLAIN;
    int number = 0;
    for (int i = 0; i < length; i++) {
        if (!text.own_char(i))
            break;
        switch (state) {
        case PLAIN:
            if (text.own_char(i) == '<')
                state = OPENED;
            else
                out->append(text.own_char(i));
            break;
        case OPENED:
            if (text.own_char(i) == '%') {
                state = PERCENT;
                number = 0;
            } else {
                out->append((WCHAR)'<');
                state = PLAIN;
                out->append(text.own_char(i));
            }
            break;
        case PERCENT:
            if (text.own_char(i) >= '0' && text.own_char(i) <= '9') {
                state = NUMBER;
                number = number * 10 + text.own_char(i) - '0';
            } else {
                out->append((WCHAR)'<');
                out->append((WCHAR)'%');
                state = PLAIN;
                out->append(text.own_char(i));
            }
            break;
        case NUMBER:
            if (text.own_char(i) >= '0' && text.own_char(i) <= '9') {
                number = number * 10 + text.own_char(i) - '0';
            } else if (text.own_char(i) == '>') {
                va_start(arguments, key);
                while ((argument = va_arg(arguments, const WCHAR *)) != 0 && number)
                    number--;
                out->append(argument ? argument : DAT_0075759c);
                state = PLAIN;
            } else {
                out->append((WCHAR)'<');
                state = PLAIN;
                out->append(text.own_char(i));
            }
            break;
        }
    }
    text.release();
}

// --- parts --------------------------------------------------------------------

// The spaces at its end taken off
void LSType_00715ff0::LS_00716b00()
{
    WCHAR *spaces = 0;
    for (WCHAR *c = own(); *c; c++) {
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

// The spaces at its start taken off
void LSType_00715ff0::LS_00716b70()
{
    WCHAR *c = own();
    while (isspace(*c))
        c++;
    FUN_0071eb10(field_0->field_c, c,
            (field_0->field_8 - (c - field_0->field_c)) * sizeof(WCHAR) + sizeof(WCHAR));
    field_0->field_8 -= c - field_0->field_c;
}

LSType_00715ff0 *LSType_00715ff0::LS_00716bf0(LSType_00715ff0 *out, int start)
{
    LS_00716c10(out, start, field_0->field_8 - start);
    return out;
}

LSType_00715ff0 *LSType_00715ff0::LS_00716c10(LSType_00715ff0 *out, int start, int count)
{
    if (start < 0)
        start = 0;
    if (count < 0)
        count = 0;
    if (start + count > (int)field_0->field_8)
        count = field_0->field_8 - start;
    if (start > (int)field_0->field_8)
        count = 0;
    LSType_00715ff0 part;
    make_inline(&part, field_0->field_c + start, count);
    return part.give_part(out);
}

LSType_00715ff0 *LSType_00715ff0::LS_00716ca0(LSType_00715ff0 *out, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)field_0->field_8)
        count = field_0->field_8;
    LSType_00715ff0 part;
    make_inline(&part, field_0->field_c, count);
    return part.give_part(out);
}

LSType_00715ff0 *LSType_00715ff0::LS_00716d20(LSType_00715ff0 *out, int count)
{
    int length = field_0->field_8;
    if (count < 0)
        count = 0;
    else if (count > length)
        count = length;
    LSType_00715ff0 part;
    make_inline(&part, field_0->field_c + length - count, count);
    return part.give_part(out);
}

int LSType_00715ff0::LS_00716da0(WCHAR c, int start)
{
    WCHAR *found = wcschr(field_0->field_c + start + 1, c);
    if (!found)
        return -1;
    return found - field_0->field_c;
}

// --- in a stream ----------------------------------------------------------------

// A string read: its length in characters, then those. The stream, for the
// next.
extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string)
{
    int length = 0;
    stream->FUN_006f4590(&length, 4);
    new_room(string, length);
    stream->FUN_006f4590(string->field_0->field_c, length * sizeof(WCHAR));
    string->field_0->field_8 = length;
    string->field_0->field_c[length] = 0;
    return stream;
}

// --- joined -------------------------------------------------------------------

// The assignment with the new buffer's code inline
template <class T, class C>
static __forceinline void assign_inline(T *string, const C *text, unsigned length)
{
    if (string->field_0->field_0 > 1 || string->field_0->field_4 < length) {
        typename T::Buffer *buffer =
            (typename T::Buffer *)new_buffer(string->field_0->field_8 + length, 0);
        typename T::Buffer *old = string->field_0;
        if (--old->field_0 == 0)
            FUN_0071e2bc(old);
        string->field_0 = buffer;
    }
    typename T::Buffer *buffer = string->field_0;
    memcpy(buffer->field_c, text, length * sizeof(C));
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

extern "C" LSType_00715ff0 *__stdcall LS_00716de0(LSType_00715ff0 *out, const LSType_00715ff0 *a,
                                                  const LSType_00715ff0 *b)
{
    LSType_00715ff0 joined;
    joined.init();
    joined.ref(a);
    joined.append(b->field_0->field_c);
    return joined.give(out);
}

extern "C" LSType_00715ff0 *__stdcall LS_00716ea0(LSType_00715ff0 *out, const LSType_00715ff0 *a,
                                                  const WCHAR *b)
{
    LSType_00715ff0 joined;
    joined.init();
    joined.ref(a);
    joined.append(b);
    return joined.give(out);
}

extern "C" LSType_00715ff0 *__stdcall LS_00716f50(LSType_00715ff0 *out, const WCHAR *a,
                                                  const LSType_00715ff0 *b)
{
    LSType_00715ff0 joined;
    joined.init();
    assign_inline(&joined, a, lstrlenW(a));
    joined.append(b->field_0->field_c);
    return joined.give(out);
}

extern "C" Type_006fe590 *__stdcall FUN_006ff780(Type_006fe590 *out, const char *a,
                                                const Type_006fe590 *b)
{
    Type_006fe590 joined;
    joined.init();
    assign_inline(&joined, a, strlen(a));
    joined.append(b->field_0->field_c);
    return joined.give(out);
}

// --- from bytes and to them, in the system's code page --------------------------

// What a character without one in the code page becomes
extern "C" const char LSDAT_00776328[];

// The text as bytes, up to size of them
extern "C" void __stdcall LS_00715ee0(char *out, const WCHAR *text, int size)
{
    BOOL missing;
    WideCharToMultiByte(CP_ACP, 0, text, -1, out, size, LSDAT_00776328, &missing);
}

Type_006fe590 *LSType_00715ff0::LS_00717cd0(Type_006fe590 *out) const
{
    BOOL missing;
    int size = WideCharToMultiByte(CP_ACP, 0, field_0->field_c, -1, 0, 0, LSDAT_00776328, &missing);
    if (size <= 0) {
        out->field_0 = 0;
        out->init();
        return out;
    }
    char *text = (char *)FUN_006f32e0(size);
    BOOL missing_too;
    WideCharToMultiByte(CP_ACP, 0, field_0->field_c, -1, text, size, LSDAT_00776328, &missing_too);
    Type_006fe590 made;
    make_inline(&made, text, strlen(text));
    FUN_0071e2bc(text);
    return made.give_part(out);
}

LSType_00715ff0 *Type_006fe590::LS_00717dd0(LSType_00715ff0 *out) const
{
    int size = MultiByteToWideChar(CP_ACP, 0, field_0->field_c, -1, 0, 0);
    if (size <= 0) {
        out->field_0 = 0;
        out->init();
        return out;
    }
    WCHAR *text = (WCHAR *)FUN_006f32e0(size * sizeof(WCHAR));
    MultiByteToWideChar(CP_ACP, 0, field_0->field_c, -1, text, size);
    LSType_00715ff0 made;
    make_inline(&made, text, lstrlenW(text));
    FUN_0071e2bc(text);
    return made.give_part(out);
}
