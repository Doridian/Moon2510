// The game's string (docs/HOOK.md, "The game's string"): one pointer to a
// counted buffer, shared by copies until one is written. It has no vtable,
// so it's named after make_buffer, which makes a buffer (docs/CLASSES.md).
#ifndef E2150_STRING_H
#define E2150_STRING_H

#include <windows.h>
#include <string.h>
#include <stdarg.h>

extern "C" void *allocate_cleared(unsigned int size);  // allocates, cleared (src/memory.cpp)
extern "C" void __cdecl deallocate(void *block); // gives back what allocate_cleared allocated

class ByteText {
public:
    // 0x10 bytes and the room (allocate_cleared); the last reference frees it
    struct Buffer {
        unsigned references;            // the references
        unsigned room;                  // the room, in characters
        unsigned length;                // the length
        char text[1];                   // the characters, and a 0 after them

        // A reference let go, and whether that was the last: the game's
        // inline functions, where the code tests what it has just stored
        void less() { --references; }
        bool unused() const { return references == 0; }
    };

    // No constructor or destructor of ours: an element of an unnamed struct
    // can't have them. A string made in a function is set up with init (a
    // reference to the empty one) and let go with release, as the game does
    // inline.
    __forceinline void init();
    __forceinline void release();
    __forceinline void destroy();       // its destructor: let go of, and 0

    class WideText *to_wide(class WideText *out) const;                     // in UTF-16, into out

    void make_buffer(unsigned length);      // a buffer of this length: only while there's none
    __forceinline void make(const char *text);  // a string of the text, made inline (below)

    // Characters added at the end, inline wherever the game does it: a buffer
    // of its own with room first if this one is shared or too small
    __forceinline void append(const char *text, unsigned length)
    {
        if (!buffer)
            reserve(length);
        else if (buffer->references > 1 || buffer->room < buffer->length + length)
            reserve(buffer->length + length);
        Buffer *buffer = this->buffer;
        unsigned &end = buffer->length;
        memcpy(buffer->text + end, text, length);
        buffer->text[end + length] = 0;
        end += length;
    }
    __forceinline void append(const char *text) { append(text, strlen(text)); }
    __forceinline void append(char character) { append(&character, 1); }
    void reserve(unsigned room);            // a buffer with this room, the characters kept
    void reserve_empty(unsigned room);      // an empty buffer with this room, the old one let go
    int find(char character, int start);            // the first c after start: its index, or -1
    int find_last(char character, int start);       // the last c after start: its index, or -1

    // Out of line (src/strings.cpp)
    ByteText *construct();                  // the constructor: a reference to the empty string
    ByteText *deleting_destructor(unsigned flags);  // the deleting destructor
    ByteText *construct_from_text(const char *text);  // the constructor of a text
    // The characters to write to, room for length of them, of its own (the
    // string's GetBuffer); empty first if clear
    char *get_buffer(unsigned length, int clear);
    void release_buffer(int length);        // the length set after writing there, and the 0
    void format_list(const char *format, va_list arguments);   // formatted, as vsprintf (FormatV)
    void trim_right();                      // the spaces at its end taken off
    void trim_left();                       // the spaces at its start taken off
    // The characters up to the first of any in ends, taken off it, into out
    ByteText *take_until(ByteText *out, const char *ends);
    // A part of it, into out: from start to the end, count from start, the
    // first count, the last count (each cut to what there is)
    ByteText *from(ByteText *out, int start);
    ByteText *middle(ByteText *out, int start, int count);
    ByteText *left(ByteText *out, int count);
    ByteText *right(ByteText *out, int count);

    __forceinline void make(const char *text, unsigned length); // the same of length characters
    __forceinline void copy(const ByteText *other)          // a new one sharing the other's buffer
    {
        buffer = other->buffer;
        buffer->references++;
    }
    __forceinline void ref(const ByteText *other);          // set to share the other's buffer
    __forceinline ByteText *give(ByteText *out);            // returned by value into out
    ByteText *copy_construct(const ByteText *other);            // the copy constructor
    __forceinline ByteText *give_part(ByteText *out); // the same, in the parts below

    // The text copied in, inline wherever the game assigns one: a buffer of
    // its own first if this one is shared or too small
    __forceinline void assign(const char *text)
    {
        unsigned length = strlen(text);
        if (!buffer)
            make_buffer(length);
        else if (buffer->references > 1 || buffer->room < length)
            reserve_empty(buffer->length + length);
        Buffer *buffer = this->buffer;
        memcpy(buffer->text, text, length);
        buffer->length = length;
        buffer->text[length] = 0;
    }

    // So many of the characters there copied in, the same way
    __forceinline void assign(const char *text, unsigned length)
    {
        if (!buffer)
            make_buffer(length);
        else if (buffer->references > 1 || buffer->room < length)
            reserve_empty(buffer->length + length);
        Buffer *buffer = this->buffer;
        memcpy(buffer->text, text, length);
        buffer->length = length;
        buffer->text[length] = 0;
    }

    // One character copied in, the same way
    __forceinline void assign(char character)
    {
        if (!buffer)
            make_buffer(1);
        else if (buffer->references > 1 || buffer->room < 1)
            reserve_empty(buffer->length + 1);
        Buffer *buffer = this->buffer;
        memcpy(buffer->text, &character, 1);
        buffer->length = 1;
        buffer->text[1] = 0;
    }

    // Whether it's this text
    __forceinline int is(const char *text) const
    {
        if (strlen(text) != buffer->length)
            return 0;
        return strcmp(buffer->text, text) == 0;
    }

    // The characters, made its own first if the buffer is shared: inline
    // wherever the game takes one to write (the operator [] that isn't
    // const)
    char *own()
    {
        if (buffer->references > 1)
            reserve(buffer->length);
        return buffer->text;
    }

    // One of them, in the same way
    __forceinline char &own_char(int index)
    {
        if (buffer->references > 1)
            reserve(buffer->length);
        return buffer->text[index];
    }

    __forceinline const char *chars() const { return buffer->text; }

    // Whether it has no characters, inline
    int is_empty()
    {
        if (buffer && buffer->length)
            return 0;
        return 1;
    }

    // Let go of, another's text shared, a text copied in, the characters
    void FUN_00439bf0();
    ByteText *assign_called(const ByteText *other);

    Buffer *buffer;
};

// A new string of the text: the game's inline constructor from text, which
// makes its buffer at once
__forceinline void ByteText::make(const char *text)
{
    unsigned length = strlen(text);
    make_buffer(length);
    Buffer *buffer = this->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

__forceinline void ByteText::make(const char *text, unsigned length)
{
    make_buffer(length);
    Buffer *buffer = this->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

// The empty text, which many of the game's strings are made from
extern "C" const char g_empty_text[];

// The empty string, which new ones share
extern "C" ByteText g_empty_byte_text;

__forceinline void ByteText::init()
{
    buffer = g_empty_byte_text.buffer;
    buffer->references++;
}

__forceinline void ByteText::release()
{
    Buffer *buffer = this->buffer;
    if (buffer) {
        buffer->references--;
        if (buffer->references == 0)
            deallocate(buffer);
    }
}

__forceinline void ByteText::destroy()
{
    release();
    buffer = 0;
}

__forceinline void ByteText::ref(const ByteText *other)
{
    release();
    copy(other);
}

// A local string returned: copied to the caller's, then let go of
__forceinline ByteText *ByteText::give(ByteText *out)
{
    out->buffer = buffer;
    out->buffer->references++;
    release();
    return out;
}

__forceinline ByteText *ByteText::give_part(ByteText *out)
{
    out->buffer = buffer;
    out->buffer->references++;
    if (buffer) {
        buffer->less();
        if (buffer->unused())
            deallocate(buffer);
    }
    return out;
}

// ByteText's assign, for a text of a length known
static __forceinline void assign_text(ByteText &to, const char *text, unsigned length)
{
    if (!to.buffer)
        to.make_buffer(length);
    else if (to.buffer->references > 1 || to.buffer->room < length)
        to.reserve_empty(to.buffer->length + length);
    ByteText::Buffer *buffer = to.buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

// Lost Souls' other string, for what is shown: the same in UTF-16. Where the
// two have the same code the linker kept one of it.
class WideText {
public:
    // 0x10 bytes and the room (allocate_cleared); the last reference frees it
    struct Buffer {
        unsigned references;            // the references
        unsigned room;                  // the room, in characters
        unsigned length;                // the length
        WCHAR text[1];                   // the characters, and a 0 after them

        // A reference let go, and whether that was the last: the game's
        // inline functions, where the code tests what it has just stored
        void less() { --references; }
        bool unused() const { return references == 0; }
    };

    // No constructor or destructor of ours: an element of an unnamed struct
    // can't have them. A string made in a function is set up with init (a
    // reference to the empty one) and let go with release, as the game does
    // inline.
    __forceinline void init();
    __forceinline void release();
    __forceinline void destroy();       // its destructor: let go of, and 0

    void make_buffer(unsigned length);      // a buffer of this length: only while there's none
    __forceinline void make(const WCHAR *text);  // a string of the text, made inline (below)

    // Characters added at the end, inline wherever the game does it: a buffer
    // of its own with room first if this one is shared or too small
    __forceinline void append(const WCHAR *text, unsigned length)
    {
        if (!buffer)
            reserve(length);
        else if (buffer->references > 1 || buffer->room < buffer->length + length)
            reserve(buffer->length + length);
        Buffer *buffer = this->buffer;
        unsigned &end = buffer->length;
        memcpy(buffer->text + end, text, length * sizeof(WCHAR));
        buffer->text[end + length] = 0;
        end += length;
    }
    __forceinline void append(const WCHAR *text) { append(text, lstrlenW(text)); }
    __forceinline void append(WCHAR character) { append(&character, 1); }
    void reserve(unsigned room);           // a buffer with this room, the characters kept
    void make_empty_buffer(unsigned room);  // an empty buffer with this room, the old one let go


    __forceinline void make(const WCHAR *text, unsigned length); // the same of length characters
    __forceinline void copy(const WideText *other)            // a new one sharing the other's buffer
    {
        buffer = other->buffer;
        buffer->references++;
    }
    __forceinline void ref(const WideText *other);            // set to share the other's buffer
    __forceinline WideText *give(WideText *out);                // returned by value into out
    WideText *copy_construct(const WideText *other);                // the copy constructor
    __forceinline WideText *give_part(WideText *out); // the same, in the parts below

    // The text copied in, inline wherever the game assigns one: a buffer of
    // its own first if this one is shared or too small
    __forceinline void assign(const WCHAR *text)
    {
        unsigned length = lstrlenW(text);
        if (!buffer)
            make_buffer(length);
        else if (buffer->references > 1 || buffer->room < length)
            make_empty_buffer(buffer->length + length);
        Buffer *buffer = this->buffer;
        memcpy(buffer->text, text, length * sizeof(WCHAR));
        buffer->length = length;
        buffer->text[length] = 0;
    }

    // One character copied in, the same way
    __forceinline void assign(WCHAR character)
    {
        if (!buffer)
            make_buffer(1);
        else if (buffer->references > 1 || buffer->room < 1)
            make_empty_buffer(buffer->length + 1);
        Buffer *buffer = this->buffer;
        memcpy(buffer->text, &character, sizeof(WCHAR));
        buffer->length = 1;
        buffer->text[1] = 0;
    }

    // Whether it's this text
    __forceinline int is(const WCHAR *text) const
    {
        if (lstrlenW(text) != buffer->length)
            return 0;
        return wcscmp(buffer->text, text) == 0;
    }

    // The characters, made its own first if the buffer is shared: inline
    // wherever the game takes one to write (the operator [] that isn't
    // const)
    WCHAR *own()
    {
        if (buffer->references > 1)
            reserve(buffer->length);
        return buffer->text;
    }

    // One of them, in the same way
    __forceinline WCHAR &own_char(int index)
    {
        if (buffer->references > 1)
            reserve(buffer->length);
        return buffer->text[index];
    }

    __forceinline const WCHAR *chars() const { return buffer->text; }

    // Whether it has no characters, inline
    int is_empty()
    {
        if (buffer && buffer->length)
            return 0;
        return 1;
    }

    // Let go of, another's text shared, a text copied in, the characters
    void release_called();
    WideText *share_called(const WideText *other);
    int get_length() const;                 // its length
    WideText *construct();                  // the constructor: a reference to the empty string
    WideText *assign_called(const WCHAR *text);
    WideText *construct_from_text(const WCHAR *text);   // the constructor of a text
    const WCHAR *characters_called();
    int look_up_key(const char *key);   // the text a key names: whether there's one

    // Parts of it, into out: from start on, count characters from there, the
    // first count, the last; and where a character is from start on, or -1
    WideText *from(WideText *out, int start);
    WideText *middle(WideText *out, int start, int count);
    WideText *left(WideText *out, int count);
    WideText *right(WideText *out, int count);
    int find(WCHAR character, int start);
    void trim_right();                      // the spaces after it taken off,
    void trim_left();                       // and before it

    void format_list(const WCHAR *format, va_list arguments);   // formatted (FormatV)


    ByteText *to_bytes(ByteText *out) const;                 // as bytes in the code page, into out

    Buffer *buffer;
};

// A new string of the text: the game's inline constructor from text, which
// makes its buffer at once
__forceinline void WideText::make(const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    make_buffer(length);
    Buffer *buffer = this->buffer;
    memcpy(buffer->text, text, length * sizeof(WCHAR));
    buffer->length = length;
    buffer->text[length] = 0;
}

__forceinline void WideText::make(const WCHAR *text, unsigned length)
{
    make_buffer(length);
    Buffer *buffer = this->buffer;
    memcpy(buffer->text, text, length * sizeof(WCHAR));
    buffer->length = length;
    buffer->text[length] = 0;
}

// The empty text
extern "C" const WCHAR g_empty_wide_text[];

// The empty string, which new ones share
extern "C" WideText g_empty_wide_text_kept;

__forceinline void WideText::init()
{
    buffer = g_empty_wide_text_kept.buffer;
    buffer->references++;
}

__forceinline void WideText::release()
{
    Buffer *buffer = this->buffer;
    if (buffer) {
        buffer->references--;
        if (buffer->references == 0)
            deallocate(buffer);
    }
}

__forceinline void WideText::destroy()
{
    release();
    buffer = 0;
}

__forceinline void WideText::ref(const WideText *other)
{
    release();
    copy(other);
}

// A local string returned: copied to the caller's, then let go of
__forceinline WideText *WideText::give(WideText *out)
{
    out->buffer = buffer;
    out->buffer->references++;
    release();
    return out;
}

__forceinline WideText *WideText::give_part(WideText *out)
{
    out->buffer = buffer;
    out->buffer->references++;
    if (buffer) {
        buffer->less();
        if (buffer->unused())
            deallocate(buffer);
    }
    return out;
}

// A number as UTF-16 text in this radix: the C library's _itow
extern "C" WCHAR *__cdecl int_to_text(int value, WCHAR *text, int radix);

// Set to another, sharing its buffer: its operator =; and whether it's the
// same as a text (production.h has them for the strings of bytes)
__forceinline void share(WideText &to, const WideText &from)
{
    to.release();
    to.buffer = from.buffer;
    to.buffer->references++;
}
static __forceinline int same(const WideText &a, const WCHAR *text)
{
    if (lstrlenW(text) != a.buffer->length)
        return 0;
    return wcscmp(a.buffer->text, text) == 0;
}

// A string's text from the language table, by its key (the pointer's
// function, set elsewhere): 1 if it's there
extern "C" int (__stdcall *g_look_up_function)(ByteText *out, const char *key);

// A text in the code page's bytes, size of them at most
extern "C" void __stdcall wide_to_bytes(char *out, const WCHAR *text, int size);

// Lost Souls' texts are UTF-16: the function's own type changes once all its
// callers do, and until then this has the cast for those that have
static __forceinline int look_up_text(WideText *out, const char *key)
{
    return g_look_up_function((ByteText *)out, key);
}

// The function's own setting (load_language_files sets look_up_text_or_key with it), and the one
// before: the text is the key
extern "C" void __stdcall set_look_up_function(int (__stdcall *function)(ByteText *out, const char *key));
extern "C" int __stdcall widen_text(WideText *out, const char *key);

// A string and a text joined, a text and a string (operator +), into out
extern "C" ByteText *__stdcall join_byte_texts(ByteText *out, const ByteText *first, const char *second);
extern "C" ByteText *__stdcall join_strings(ByteText *out, const ByteText *first,
                                            const ByteText *second);
extern "C" WideText *__stdcall join_wide_texts(WideText *out, const WideText *first,
                                               const WideText *second);
extern "C" WideText *__stdcall join_wide_text_and_characters(WideText *out, const WideText *first,
                                                             const WCHAR *second);
extern "C" ByteText *__stdcall join_characters_and_byte_text(ByteText *out, const char *first,
                                                const ByteText *second);
extern "C" WideText *__stdcall join_characters_and_wide_text(WideText *out, const WCHAR *first,
                                                             const WideText *second);

// The text kept for a key (the language table's, or the key itself)
extern "C" const WCHAR *__stdcall kept_text(const char *key);

// Text to a string: the first through the language table (g_look_up_function's
// function), the others after it as they are, up to LAST_TEXT, a 0 as wide as they
#define LAST_TEXT ((const WCHAR *)0)
extern "C" void __cdecl translate(WideText *out, const char *key, ...);

// A string formatted (the string's Format: printf's)
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);

// The same for a string of bytes
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);

// A string made of a text by the constructor out of line (ByteText::construct_from_text), where it
// is handed over by value: who takes it lets it go
struct WideString : public WideText {
    __forceinline WideString(const WCHAR *text) { make(text); }
};
struct ByteString : public ByteText {
    ByteString(const char *text);
};

#endif
