// The game's collections have the shape of MFC's: maps as CMap (buckets of
// entries, a free list, the entries made in blocks) and arrays as CArray.
// These are the out-of-line pieces their inline code calls, MFC's helpers
// by their code: the blocks (CPlex), the keys' hashes, and the elements'
// construction, destruction and comparison (all __stdcall, as AFXAPI is).
#ifndef E2150_COLLECTION_H
#define E2150_COLLECTION_H

#include <windows.h>
#include "counted.h"
#include "string.h"

// The blocks a table's entries come from (MFC's CPlex shape): each block
// a link and a dword nothing uses, then its entries (add_pool_block makes room for
// both, and the entries start at +8)
struct BlockLink {
    BlockLink *next;                    // the next block
    DWORD field_4;                      // unused: the entries start at 8

    void free_chain();                  // the chain given back, from this block on
};

// A new block of count entries of size bytes, linked first in the chain
extern "C" BlockLink *__stdcall add_pool_block(BlockLink **chain, unsigned count,
                                               unsigned size);

// A GUID's hash: 33 times the hash so far plus each byte (the key by value)
extern "C" unsigned __stdcall hash_guid(GUID key);

// A text's hash, case blind (src/strings.cpp)
extern "C" unsigned int __stdcall hash_ignoring_case(const char *key);

// Strings made empty, count of them: each a 0 pointer (ConstructElements)
extern "C" void __stdcall construct_strings(ByteText *elements, int count);

// Strings let go of, count of them, each left 0 (DestructElements)
extern "C" void __stdcall destruct_strings(ByteText *elements, int count);

// The same functions for Lost Souls' strings of UTF-16: a string of either
// kind lets go of its buffer in the same way
static __forceinline void construct_strings(WideText *elements, int count)
{
    construct_strings((ByteText *)elements, count);
}
static __forceinline void destruct_strings(WideText *elements, int count)
{
    destruct_strings((ByteText *)elements, count);
}

// Strings copied, count of them, each then sharing its buffer (CopyElements)
extern "C" void __stdcall copy_strings_called(ByteText *to, const ByteText *from, int count);

// Moves size bytes, which may overlap (the C runtime's memmove, by its code)
extern "C" void *__cdecl move_bytes(void *to, const void *from, unsigned size);

// Whether a string is the text, case blind (CompareElements; _stricmp)
extern "C" BOOL __stdcall is_same_text(const ByteText *element, const char *const *key);

// An array of strings with what the game does to one as a whole (0x14 bytes;
// vtable 0x73d17c; its first three slots those of the other string arrays):
// a text split at a character, sorted, copied
class __declspec(novtable) ByteTextArray {
public:
    virtual unsigned class_bits();
    virtual int read(class Stream *stream);                     // read from a stream
    virtual int write(class Stream *stream);                    // written to one
    virtual ByteTextArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ByteText Element;

    ByteTextArray *construct_called();  // the constructor: empty (of a text's parts is
                                        // WideTextArray's)

    // The text's parts between the separators put in at index; how many
    int insert_parts(int index, const char *text, char separator);
    void sort(int exact);               // sorted: by case too, or case blind
    ByteTextArray *assign(const ByteTextArray *other);          // made a copy; itself

    void destruct_called();             // the destructor, shared with the other string arrays
    __forceinline void destruct();      // the same inline (src/index.h)

    // The size; grow, unless -1, the step it grows by; release: all given
    // back when the size is 0 (shared with the other string arrays)
    void set_size(int size, int grow, int release);

    __forceinline void construct()
    {
        elements = 0;
        count = room = grow_by = 0;
        set_vftable(this, &vftable);
    }

    // MFC's Add, of a string made of the text
    __forceinline void add(const char *text)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index].assign(text);
    }

    // MFC's InsertAt, of a string made of the text for each
    __forceinline void insert_at(int index, const char *text, int count)
    {
        if (index >= this->count) {
            set_size(index + count, -1, 1);
        } else {
            int size = this->count;
            set_size(size + count, -1, 1);
            destruct_strings(&elements[size], count);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            construct_strings(&elements[index], count);
        }
        for (; count; count--)
            elements[index++].assign(text);
    }

    ByteText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

#endif
