// The strings of what is shown (WideText, src/string.h), in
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

typedef WideText::Buffer WideBuffer;

// A buffer for length characters, one reference, inline
static inline WideBuffer *new_buffer(unsigned room, unsigned length)
{
    WideBuffer *buffer = (WideBuffer *)allocate_cleared(room * sizeof(WCHAR) + 0x10);
    buffer->room = room;
    buffer->length = length;
    buffer->references = 1;
    return buffer;
}

void WideText::reserve(unsigned room)
{
    if (buffer) {
        WideBuffer *buffer = (WideBuffer *)allocate_cleared(room * sizeof(WCHAR) + 0x10);
        buffer->room = room;
        buffer->length = this->buffer->length;
        buffer->references = 1;
        memcpy(buffer->text, this->buffer->text, this->buffer->length * sizeof(WCHAR));
        buffer->text[this->buffer->length] = 0;
        WideBuffer *old = this->buffer;
        if (--old->references == 0)
            deallocate(old);
        this->buffer = buffer;
    } else {
        buffer = (WideBuffer *)allocate_cleared(room * sizeof(WCHAR) + 0x10);
        buffer->room = room;
        buffer->length = 0;
        buffer->references = 1;
    }
}

// An empty buffer with this room in place of the one there, inline
template <class T>
static inline void new_room(T *string, unsigned room)
{
    typedef typename T::Buffer Buffer;
    if (string->buffer) {
        Buffer *buffer = (Buffer *)new_buffer(room, 0);
        Buffer *old = string->buffer;
        if (--old->references == 0)
            deallocate(old);
        string->buffer = buffer;
    } else {
        string->buffer = (Buffer *)allocate_cleared(room * sizeof(WCHAR) + 0x10);
        string->buffer->room = room;
        string->buffer->length = 0;
        string->buffer->references = 1;
    }
}

// A new string of length characters, make_buffer's code inline (as large for
// bytes as for UTF-16)
static inline void make_inline(WideText *string, const WCHAR *text, int length)
{
    string->buffer = new_buffer(length, length);
    WideBuffer *buffer = string->buffer;
    memcpy(buffer->text, text, length * sizeof(WCHAR));
    buffer->length = length;
    buffer->text[length] = 0;
}
static inline void make_inline(ByteText *string, const char *text, int length)
{
    string->buffer = (ByteText::Buffer *)new_buffer(length, length);
    ByteText::Buffer *buffer = string->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

// --- formatting -------------------------------------------------------------

// The size modifiers, over the conversion's character
enum {
    FORMAT_SHORT = 0x10000,             // "h"
    FORMAT_LONG = 0x20000               // "l"
};

// MFC's CString::FormatV (ByteText::format_list) for UTF-16. Every
// character of the format counts as all that follow it: what MFC's _tclen
// comes to there.
void WideText::format_list(const WCHAR *format, va_list arguments)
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
    buffer->length = _vsnwprintf(buffer->text, longest + 1, format, first);
}

// What stands where a text asks for an argument there isn't
extern "C" const WCHAR g_missing_argument_text[];

// A text by its key with the arguments in it: "<%0>" is the first of them,
// "<%1>" the second. After the last argument comes a 0.
extern "C" void translate(WideText *out, const char *key, ...)
{
    enum { PLAIN, OPENED, PERCENT, NUMBER };

    WideText text;
    text.init();
    look_up_text(&text, key);
    int length = text.buffer->length;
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
                out->append(argument ? argument : g_missing_argument_text);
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
void WideText::trim_right()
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
        buffer->length = spaces - buffer->text;
    }
}

// The spaces at its start taken off
void WideText::trim_left()
{
    WCHAR *c = own();
    while (isspace(*c))
        c++;
    move_bytes(buffer->text, c,
            (buffer->length - (c - buffer->text)) * sizeof(WCHAR) + sizeof(WCHAR));
    buffer->length -= c - buffer->text;
}

WideText *WideText::from(WideText *out, int start)
{
    middle(out, start, buffer->length - start);
    return out;
}

WideText *WideText::middle(WideText *out, int start, int count)
{
    if (start < 0)
        start = 0;
    if (count < 0)
        count = 0;
    if (start + count > (int)buffer->length)
        count = buffer->length - start;
    if (start > (int)buffer->length)
        count = 0;
    WideText part;
    make_inline(&part, buffer->text + start, count);
    return part.give_part(out);
}

WideText *WideText::left(WideText *out, int count)
{
    if (count < 0)
        count = 0;
    else if (count > (int)buffer->length)
        count = buffer->length;
    WideText part;
    make_inline(&part, buffer->text, count);
    return part.give_part(out);
}

WideText *WideText::right(WideText *out, int count)
{
    int length = buffer->length;
    if (count < 0)
        count = 0;
    else if (count > length)
        count = length;
    WideText part;
    make_inline(&part, buffer->text + length - count, count);
    return part.give_part(out);
}

int WideText::find(WCHAR character, int start)
{
    WCHAR *found = wcschr(buffer->text + start + 1, character);
    if (!found)
        return -1;
    return found - buffer->text;
}

// --- in a stream ----------------------------------------------------------------

// A string read: its length in characters, then those. The stream, for the
// next.
extern "C" Stream *read_wide_string(Stream *stream, WideText *string)
{
    int length = 0;
    stream->read(&length, 4);
    if (!stream->holds((unsigned)length, sizeof(WCHAR))) {
        if (stream->good())
            stream->status = STATUS_FAILED;
        length = 0;
    }
    new_room(string, length);
    stream->read(string->buffer->text, length * sizeof(WCHAR));
    string->buffer->length = length;
    string->buffer->text[length] = 0;
    return stream;
}

// --- joined -------------------------------------------------------------------

// The assignment with the new buffer's code inline
template <class T, class C>
static inline void assign_inline(T *string, const C *text, unsigned length)
{
    if (string->buffer->references > 1 || string->buffer->room < length) {
        typename T::Buffer *buffer =
            (typename T::Buffer *)new_buffer(string->buffer->length + length, 0);
        typename T::Buffer *old = string->buffer;
        if (--old->references == 0)
            deallocate(old);
        string->buffer = buffer;
    }
    typename T::Buffer *buffer = string->buffer;
    memcpy(buffer->text, text, length * sizeof(C));
    buffer->length = length;
    buffer->text[length] = 0;
}

extern "C" WideText *join_wide_texts(WideText *out, const WideText *first,
                                     const WideText *second)
{
    WideText joined;
    joined.init();
    joined.ref(first);
    joined.append(second->buffer->text);
    return joined.give(out);
}

extern "C" WideText *join_wide_text_and_characters(WideText *out, const WideText *first,
                                                   const WCHAR *second)
{
    WideText joined;
    joined.init();
    joined.ref(first);
    joined.append(second);
    return joined.give(out);
}

extern "C" WideText *join_characters_and_wide_text(WideText *out, const WCHAR *first,
                                                   const WideText *second)
{
    WideText joined;
    joined.init();
    assign_inline(&joined, first, lstrlenW(first));
    joined.append(second->buffer->text);
    return joined.give(out);
}

extern "C" ByteText *join_characters_and_byte_text(ByteText *out, const char *first,
                                                const ByteText *second)
{
    ByteText joined;
    joined.init();
    assign_inline(&joined, first, strlen(first));
    joined.append(second->buffer->text);
    return joined.give(out);
}

// --- from bytes and to them, in the system's code page --------------------------

// What a character without one in the code page becomes
extern "C" const char g_missing_character[];

// The text as bytes, up to size of them
extern "C" void wide_to_bytes(char *out, const WCHAR *text, int size)
{
    BOOL missing;
    WideCharToMultiByte(CP_ACP, 0, text, -1, out, size, g_missing_character, &missing);
}

ByteText *WideText::to_bytes(ByteText *out) const
{
    BOOL missing;
    int size = WideCharToMultiByte(CP_ACP, 0, buffer->text, -1, 0, 0, g_missing_character, &missing);
    if (size <= 0) {
        out->buffer = 0;
        out->init();
        return out;
    }
    char *text = (char *)allocate_cleared(size);
    BOOL missing_too;
    WideCharToMultiByte(CP_ACP, 0, buffer->text, -1, text, size, g_missing_character, &missing_too);
    ByteText made;
    make_inline(&made, text, strlen(text));
    deallocate(text);
    return made.give_part(out);
}

WideText *ByteText::to_wide(WideText *out) const
{
    int size = MultiByteToWideChar(CP_ACP, 0, buffer->text, -1, 0, 0);
    if (size <= 0) {
        out->buffer = 0;
        out->init();
        return out;
    }
    WCHAR *text = (WCHAR *)allocate_cleared(size * sizeof(WCHAR));
    MultiByteToWideChar(CP_ACP, 0, buffer->text, -1, text, size);
    WideText made;
    make_inline(&made, text, lstrlenW(text));
    deallocate(text);
    return made.give_part(out);
}
