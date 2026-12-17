// The game's string (docs/HOOK.md, "The game's string"): one pointer to a
// counted buffer, shared by copies until one is written. It has no vtable,
// so it's named after 0x6fe590, which makes a buffer (docs/CLASSES.md).
#ifndef E2150_STRING_H
#define E2150_STRING_H

#include <string.h>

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
    };

    // No constructor or destructor of ours: an element of an unnamed struct
    // can't have them. A string made in a function is set up with init (a
    // reference to the empty one) and let go with release, as the game does
    // inline.
    __forceinline void init();
    __forceinline void release();

    void FUN_006fe590(unsigned length);     // a buffer of this length: only while there's none
    __forceinline void make(const char *text);  // a string of the text, made inline (below)

    // The text added at the end, inline wherever the game does it: a buffer
    // of its own with room first if this one is shared or too small
    __forceinline void append(const char *text)
    {
        unsigned length = strlen(text);
        if (!field_0)
            FUN_006fe5c0(length);
        else if (field_0->field_0 > 1 || field_0->field_4 < field_0->field_8 + length)
            FUN_006fe5c0(field_0->field_8 + length);
        Buffer *buffer = field_0;
        memcpy(buffer->field_c + buffer->field_8, text, length);
        buffer->field_c[buffer->field_8 + length] = 0;
        buffer->field_8 += length;
    }
    void FUN_006fe5c0(unsigned room);       // a buffer with this room, the characters kept
    void FUN_006fe660(unsigned room);       // an empty buffer with this room, the old one let go
    int FUN_006ff580(char c, int start);    // the last c after start: its index, or -1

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

    // The characters, made its own first if the buffer is shared: inline
    // wherever the game takes one to write (the operator [] that isn't
    // const)
    char *own()
    {
        if (field_0->field_0 > 1)
            FUN_006fe5c0(field_0->field_8);
        return field_0->field_c;
    }

    // Whether it has no characters, inline
    int is_empty()
    {
        if (field_0 && field_0->field_8)
            return 0;
        return 1;
    }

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

// The empty string, which new ones share
extern "C" Type_006fe590 DAT_0075a028;

__forceinline void Type_006fe590::init()
{
    field_0 = DAT_0075a028.field_0;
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

// A string's text from the language table, by its key (the pointer's
// function, set elsewhere)
extern "C" void (__stdcall *DAT_00757544)(Type_006fe590 *out, const char *key);

// The text kept for a key (the language table's, or the key itself)
extern "C" const char *__stdcall FUN_006eda90(const char *key);

// Text to a string: the first through the language table (0x757544's
// function), the others after it as they are, up to a 0
extern "C" void __cdecl FUN_006fead0(Type_006fe590 *out, const char *first, ...);

#endif
