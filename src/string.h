// The game's string (docs/HOOK.md, "The game's string"): one pointer to a
// counted buffer, shared by copies until one is written. It has no vtable,
// so it's named after 0x6fe590, which makes a buffer (docs/CLASSES.md).
#ifndef E2150_STRING_H
#define E2150_STRING_H

#include <windows.h>
#include <string.h>
#include <stdarg.h>

extern "C" void *FUN_006f32e0(unsigned int size);  // allocates, cleared (src/memory.cpp)
extern "C" void __cdecl FUN_0071e2bc(void *block); // gives back what 0x6f32e0 allocated

class Type_006fe590 {
public:
    // 0x10 bytes and the room (0x6f32e0); the last reference frees it
    struct Buffer {
        unsigned field_0;               // the references
        unsigned field_4;               // the room, in characters
        unsigned field_8;               // the length
        char field_c[1];                // the characters, and a 0 after them

        // A reference let go, and whether that was the last: the game's
        // inline functions, where the code tests what it has just stored
        void less() { --field_0; }
        bool unused() const { return field_0 == 0; }
    };

    // No constructor or destructor of ours: an element of an unnamed struct
    // can't have them. A string made in a function is set up with init (a
    // reference to the empty one) and let go with release, as the game does
    // inline.
    __forceinline void init();
    __forceinline void release();
    __forceinline void destroy();       // its destructor: let go of, and 0

    class LSType_00715ff0 *LS_00717dd0(class LSType_00715ff0 *out) const;   // in UTF-16, into out

    void FUN_006fe590(unsigned length);     // a buffer of this length: only while there's none
    __forceinline void make(const char *text);  // a string of the text, made inline (below)

    // Characters added at the end, inline wherever the game does it: a buffer
    // of its own with room first if this one is shared or too small
    __forceinline void append(const char *text, unsigned length)
    {
        if (!field_0)
            FUN_006fe5c0(length);
        else if (field_0->field_0 > 1 || field_0->field_4 < field_0->field_8 + length)
            FUN_006fe5c0(field_0->field_8 + length);
        Buffer *buffer = field_0;
        unsigned &end = buffer->field_8;
        memcpy(buffer->field_c + end, text, length);
        buffer->field_c[end + length] = 0;
        end += length;
    }
    __forceinline void append(const char *text) { append(text, strlen(text)); }
    __forceinline void append(char c) { append(&c, 1); }
    void FUN_006fe5c0(unsigned room);       // a buffer with this room, the characters kept
    void FUN_006fe660(unsigned room);       // an empty buffer with this room, the old one let go
    int FUN_006ff540(char c, int start);    // the first c after start: its index, or -1
    int FUN_006ff580(char c, int start);    // the last c after start: its index, or -1

    // Out of line (src/strings.cpp)
    Type_006fe590 *FUN_006fe230();          // the constructor: a reference to the empty string
    Type_006fe590 *FUN_006fe1f0(unsigned flags);    // the deleting destructor
    Type_006fe590 *FUN_00633190(const char *text);  // the constructor of a text
    // The characters to write to, room for length of them, of its own (the
    // string's GetBuffer); empty first if clear
    char *FUN_006fe460(unsigned length, int clear);
    void FUN_006fe4a0(int length);          // the length set after writing there, and the 0
    void FUN_006fe6e0(const char *format, va_list arguments);  // formatted, as vsprintf (FormatV)
    void FUN_006ff1a0();                    // the spaces at its end taken off
    void FUN_006ff200();                    // the spaces at its start taken off
    // The characters up to the first of any in ends, taken off it, into out
    Type_006fe590 *FUN_006ff270(Type_006fe590 *out, const char *ends);
    // A part of it, into out: from start to the end, count from start, the
    // first count, the last count (each cut to what there is)
    Type_006fe590 *FUN_006ff390(Type_006fe590 *out, int start);
    Type_006fe590 *FUN_006ff3b0(Type_006fe590 *out, int start, int count);
    Type_006fe590 *FUN_006ff440(Type_006fe590 *out, int count);
    Type_006fe590 *FUN_006ff4c0(Type_006fe590 *out, int count);

    __forceinline void make(const char *text, unsigned length); // the same of length characters
    __forceinline void copy(const Type_006fe590 *other)     // a new one sharing the other's buffer
    {
        field_0 = other->field_0;
        field_0->field_0++;
    }
    __forceinline void ref(const Type_006fe590 *other);     // set to share the other's buffer
    __forceinline Type_006fe590 *give(Type_006fe590 *out);  // returned by value into out
    Type_006fe590 *FUN_00624a90(const Type_006fe590 *other);    // the copy constructor
    __forceinline Type_006fe590 *give_part(Type_006fe590 *out); // the same, in the parts below

    // The text copied in, inline wherever the game assigns one: a buffer of
    // its own first if this one is shared or too small
    __forceinline void assign(const char *text)
    {
        unsigned length = strlen(text);
        if (!field_0)
            FUN_006fe590(length);
        else if (field_0->field_0 > 1 || field_0->field_4 < length)
            FUN_006fe660(field_0->field_8 + length);
        Buffer *buffer = field_0;
        memcpy(buffer->field_c, text, length);
        buffer->field_8 = length;
        buffer->field_c[length] = 0;
    }

    // One character copied in, the same way
    __forceinline void assign(char c)
    {
        if (!field_0)
            FUN_006fe590(1);
        else if (field_0->field_0 > 1 || field_0->field_4 < 1)
            FUN_006fe660(field_0->field_8 + 1);
        Buffer *buffer = field_0;
        memcpy(buffer->field_c, &c, 1);
        buffer->field_8 = 1;
        buffer->field_c[1] = 0;
    }

    // Whether it's this text
    __forceinline int is(const char *text) const
    {
        if (strlen(text) != field_0->field_8)
            return 0;
        return strcmp(field_0->field_c, text) == 0;
    }

    // The characters, made its own first if the buffer is shared: inline
    // wherever the game takes one to write (the operator [] that isn't
    // const)
    char *own()
    {
        if (field_0->field_0 > 1)
            FUN_006fe5c0(field_0->field_8);
        return field_0->field_c;
    }

    // One of them, in the same way
    __forceinline char &own_char(int index)
    {
        if (field_0->field_0 > 1)
            FUN_006fe5c0(field_0->field_8);
        return field_0->field_c[index];
    }

    __forceinline const char *chars() const { return field_0->field_c; }

    // Whether it has no characters, inline
    int is_empty()
    {
        if (field_0 && field_0->field_8)
            return 0;
        return 1;
    }

    // Let go of, another's text shared, a text copied in, the characters
    void FUN_0051a310();
    Type_006fe590 *FUN_00535370(const Type_006fe590 *other);

    Buffer *field_0;
};

// A new string of the text: the game's inline constructor from text, which
// makes its buffer at once (0x5723f0)
__forceinline void Type_006fe590::make(const char *text)
{
    unsigned length = strlen(text);
    FUN_006fe590(length);
    Buffer *buffer = field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

__forceinline void Type_006fe590::make(const char *text, unsigned length)
{
    FUN_006fe590(length);
    Buffer *buffer = field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// The empty text, which many of the game's strings are made from
extern "C" const char DAT_00759e7c[];

// The empty string, which new ones share
extern "C" Type_006fe590 LSDAT_0077add0;

__forceinline void Type_006fe590::init()
{
    field_0 = LSDAT_0077add0.field_0;
    field_0->field_0++;
}

__forceinline void Type_006fe590::release()
{
    Buffer *buffer = field_0;
    if (buffer) {
        buffer->field_0--;
        if (buffer->field_0 == 0)
            FUN_0071e2bc(buffer);
    }
}

__forceinline void Type_006fe590::destroy()
{
    release();
    field_0 = 0;
}

__forceinline void Type_006fe590::ref(const Type_006fe590 *other)
{
    release();
    copy(other);
}

// A local string returned: copied to the caller's, then let go of
__forceinline Type_006fe590 *Type_006fe590::give(Type_006fe590 *out)
{
    out->field_0 = field_0;
    out->field_0->field_0++;
    release();
    return out;
}

__forceinline Type_006fe590 *Type_006fe590::give_part(Type_006fe590 *out)
{
    out->field_0 = field_0;
    out->field_0->field_0++;
    if (field_0) {
        field_0->less();
        if (field_0->unused())
            FUN_0071e2bc(field_0);
    }
    return out;
}

// Type_006fe590's assign, for a text of a length known
static __forceinline void assign_text(Type_006fe590 &to, const char *text, unsigned length)
{
    if (!to.field_0)
        to.FUN_006fe590(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < length)
        to.FUN_006fe660(to.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = to.field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// Lost Souls' other string, for what is shown: the same in UTF-16, named
// after 0x715ff0, which makes a buffer. Where the two have the same code
// the linker kept one of it.
class LSType_00715ff0 {
public:
    // 0x10 bytes and the room (0x6f32e0); the last reference frees it
    struct Buffer {
        unsigned field_0;               // the references
        unsigned field_4;               // the room, in characters
        unsigned field_8;               // the length
        WCHAR field_c[1];                // the characters, and a 0 after them

        // A reference let go, and whether that was the last: the game's
        // inline functions, where the code tests what it has just stored
        void less() { --field_0; }
        bool unused() const { return field_0 == 0; }
    };

    // No constructor or destructor of ours: an element of an unnamed struct
    // can't have them. A string made in a function is set up with init (a
    // reference to the empty one) and let go with release, as the game does
    // inline.
    __forceinline void init();
    __forceinline void release();
    __forceinline void destroy();       // its destructor: let go of, and 0

    void FUN_006fe590(unsigned length);     // a buffer of this length: only while there's none
    __forceinline void make(const WCHAR *text);  // a string of the text, made inline (below)

    // Characters added at the end, inline wherever the game does it: a buffer
    // of its own with room first if this one is shared or too small
    __forceinline void append(const WCHAR *text, unsigned length)
    {
        if (!field_0)
            LS_00716020(length);
        else if (field_0->field_0 > 1 || field_0->field_4 < field_0->field_8 + length)
            LS_00716020(field_0->field_8 + length);
        Buffer *buffer = field_0;
        unsigned &end = buffer->field_8;
        memcpy(buffer->field_c + end, text, length * sizeof(WCHAR));
        buffer->field_c[end + length] = 0;
        end += length;
    }
    __forceinline void append(const WCHAR *text) { append(text, lstrlenW(text)); }
    __forceinline void append(WCHAR c) { append(&c, 1); }
    void LS_00716020(unsigned room);       // a buffer with this room, the characters kept
    void FUN_006fe660(unsigned room);       // an empty buffer with this room, the old one let go


    __forceinline void make(const WCHAR *text, unsigned length); // the same of length characters
    __forceinline void copy(const LSType_00715ff0 *other)     // a new one sharing the other's buffer
    {
        field_0 = other->field_0;
        field_0->field_0++;
    }
    __forceinline void ref(const LSType_00715ff0 *other);     // set to share the other's buffer
    __forceinline LSType_00715ff0 *give(LSType_00715ff0 *out);  // returned by value into out
    LSType_00715ff0 *FUN_00624a90(const LSType_00715ff0 *other);    // the copy constructor
    __forceinline LSType_00715ff0 *give_part(LSType_00715ff0 *out); // the same, in the parts below

    // The text copied in, inline wherever the game assigns one: a buffer of
    // its own first if this one is shared or too small
    __forceinline void assign(const WCHAR *text)
    {
        unsigned length = lstrlenW(text);
        if (!field_0)
            FUN_006fe590(length);
        else if (field_0->field_0 > 1 || field_0->field_4 < length)
            FUN_006fe660(field_0->field_8 + length);
        Buffer *buffer = field_0;
        memcpy(buffer->field_c, text, length * sizeof(WCHAR));
        buffer->field_8 = length;
        buffer->field_c[length] = 0;
    }

    // One character copied in, the same way
    __forceinline void assign(WCHAR c)
    {
        if (!field_0)
            FUN_006fe590(1);
        else if (field_0->field_0 > 1 || field_0->field_4 < 1)
            FUN_006fe660(field_0->field_8 + 1);
        Buffer *buffer = field_0;
        memcpy(buffer->field_c, &c, sizeof(WCHAR));
        buffer->field_8 = 1;
        buffer->field_c[1] = 0;
    }

    // Whether it's this text
    __forceinline int is(const WCHAR *text) const
    {
        if (lstrlenW(text) != field_0->field_8)
            return 0;
        return wcscmp(field_0->field_c, text) == 0;
    }

    // The characters, made its own first if the buffer is shared: inline
    // wherever the game takes one to write (the operator [] that isn't
    // const)
    WCHAR *own()
    {
        if (field_0->field_0 > 1)
            LS_00716020(field_0->field_8);
        return field_0->field_c;
    }

    // One of them, in the same way
    __forceinline WCHAR &own_char(int index)
    {
        if (field_0->field_0 > 1)
            LS_00716020(field_0->field_8);
        return field_0->field_c[index];
    }

    __forceinline const WCHAR *chars() const { return field_0->field_c; }

    // Whether it has no characters, inline
    int is_empty()
    {
        if (field_0 && field_0->field_8)
            return 0;
        return 1;
    }

    // Let go of, another's text shared, a text copied in, the characters
    void FUN_0051a310();
    LSType_00715ff0 *FUN_00535370(const LSType_00715ff0 *other);
    int FUN_005356c0() const;               // its length
    LSType_00715ff0 *LS_00535d50();         // the constructor: a reference to the empty string
    LSType_00715ff0 *FUN_005365a0(const WCHAR *text);
    LSType_00715ff0 *LS_00640fe0(const WCHAR *text);    // the constructor of a text
    const WCHAR *FUN_005354d0();
    int LS_00538100(const char *key);   // the text a key names: whether there's one

    // Parts of it, into out: from start on, count characters from there, the
    // first count, the last; and where a character is from start on, or -1
    LSType_00715ff0 *LS_00716bf0(LSType_00715ff0 *out, int start);
    LSType_00715ff0 *LS_00716c10(LSType_00715ff0 *out, int start, int count);
    LSType_00715ff0 *LS_00716ca0(LSType_00715ff0 *out, int count);
    LSType_00715ff0 *LS_00716d20(LSType_00715ff0 *out, int count);
    int LS_00716da0(WCHAR c, int start);
    void LS_00716b00();                     // the spaces before it taken off,
    void LS_00716b70();                     // and after it

    void LS_00716140(const WCHAR *format, va_list arguments);   // formatted (FormatV)


    Type_006fe590 *LS_00717cd0(Type_006fe590 *out) const;    // as bytes in the code page, into out

    Buffer *field_0;
};

// A new string of the text: the game's inline constructor from text, which
// makes its buffer at once (0x5723f0)
__forceinline void LSType_00715ff0::make(const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    FUN_006fe590(length);
    Buffer *buffer = field_0;
    memcpy(buffer->field_c, text, length * sizeof(WCHAR));
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

__forceinline void LSType_00715ff0::make(const WCHAR *text, unsigned length)
{
    FUN_006fe590(length);
    Buffer *buffer = field_0;
    memcpy(buffer->field_c, text, length * sizeof(WCHAR));
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// The empty text
extern "C" const WCHAR LSDAT_0077ae2c[];

// The empty string, which new ones share
extern "C" LSType_00715ff0 LSDAT_0077ade0;

__forceinline void LSType_00715ff0::init()
{
    field_0 = LSDAT_0077ade0.field_0;
    field_0->field_0++;
}

__forceinline void LSType_00715ff0::release()
{
    Buffer *buffer = field_0;
    if (buffer) {
        buffer->field_0--;
        if (buffer->field_0 == 0)
            FUN_0071e2bc(buffer);
    }
}

__forceinline void LSType_00715ff0::destroy()
{
    release();
    field_0 = 0;
}

__forceinline void LSType_00715ff0::ref(const LSType_00715ff0 *other)
{
    release();
    copy(other);
}

// A local string returned: copied to the caller's, then let go of
__forceinline LSType_00715ff0 *LSType_00715ff0::give(LSType_00715ff0 *out)
{
    out->field_0 = field_0;
    out->field_0->field_0++;
    release();
    return out;
}

__forceinline LSType_00715ff0 *LSType_00715ff0::give_part(LSType_00715ff0 *out)
{
    out->field_0 = field_0;
    out->field_0->field_0++;
    if (field_0) {
        field_0->less();
        if (field_0->unused())
            FUN_0071e2bc(field_0);
    }
    return out;
}

// A number as UTF-16 text in this radix: the C library's _itow
extern "C" WCHAR *__cdecl LS_00736e3c(int value, WCHAR *text, int radix);

// Set to another, sharing its buffer: its operator =; and whether it's the
// same as a text (production.h has them for the strings of bytes)
__forceinline void share(LSType_00715ff0 &to, const LSType_00715ff0 &from)
{
    to.release();
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}
static __forceinline int same(const LSType_00715ff0 &a, const WCHAR *text)
{
    if (lstrlenW(text) != a.field_0->field_8)
        return 0;
    return wcscmp(a.field_0->field_c, text) == 0;
}

// A string's text from the language table, by its key (the pointer's
// function, set elsewhere): 1 if it's there
extern "C" int (__stdcall *DAT_00757544)(Type_006fe590 *out, const char *key);

// A text in the code page's bytes, size of them at most
extern "C" void __stdcall LS_00715ee0(char *out, const WCHAR *text, int size);

// Lost Souls' texts are UTF-16: the function's own type changes once all its
// callers do, and until then this has the cast for those that have
static __forceinline int look_up_text(LSType_00715ff0 *out, const char *key)
{
    return DAT_00757544((Type_006fe590 *)out, key);
}

// The function's own setting (0x6ee3e0 sets 0x6edd60 with it), and the one
// before: the text is the key
extern "C" void __stdcall FUN_006fe4c0(int (__stdcall *function)(Type_006fe590 *out, const char *key));
extern "C" int __stdcall FUN_006fe4d0(LSType_00715ff0 *out, const char *key);

// A string and a text joined, a text and a string (operator +), into out
extern "C" Type_006fe590 *__stdcall FUN_006ff6a0(Type_006fe590 *out, const Type_006fe590 *a, const char *b);
extern "C" Type_006fe590 *__stdcall FUN_006ff5c0(Type_006fe590 *out, const Type_006fe590 *a,
                                                 const Type_006fe590 *b);
extern "C" LSType_00715ff0 *__stdcall LS_00716de0(LSType_00715ff0 *out, const LSType_00715ff0 *a,
                                                  const LSType_00715ff0 *b);
extern "C" LSType_00715ff0 *__stdcall LS_00716ea0(LSType_00715ff0 *out, const LSType_00715ff0 *a,
                                                  const WCHAR *b);
extern "C" Type_006fe590 *__stdcall FUN_006ff780(Type_006fe590 *out, const char *a,
                                                const Type_006fe590 *b);
extern "C" LSType_00715ff0 *__stdcall LS_00716f50(LSType_00715ff0 *out, const WCHAR *a,
                                                  const LSType_00715ff0 *b);

// The text kept for a key (the language table's, or the key itself)
extern "C" const WCHAR *__stdcall FUN_006eda90(const char *key);

// Text to a string: the first through the language table (0x757544's
// function), the others after it as they are, up to LAST_TEXT, a 0 as wide as they
#define LAST_TEXT ((const WCHAR *)0)
extern "C" void __cdecl FUN_006fead0(LSType_00715ff0 *out, const char *key, ...);

// A string formatted (the string's Format: printf's)
extern "C" void __cdecl LS_00408f00(LSType_00715ff0 *out, const WCHAR *format, ...);

// The same for a string of bytes
extern "C" void __cdecl FUN_00408c50(Type_006fe590 *out, const char *format, ...);

// A string made of a text by the constructor out of line (0x633190), where it
// is handed over by value: who takes it lets it go
struct WideString : public LSType_00715ff0 {
    __forceinline WideString(const WCHAR *text) { make(text); }
};
struct Type_00633190 : public Type_006fe590 {
    Type_00633190(const char *text);
};

#endif
