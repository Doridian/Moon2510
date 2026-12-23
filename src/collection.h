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
// a link and a dword nothing uses, then its entries (0x6ffe20 makes room for
// both, and the entries start at +8)
struct Type_006ffe20 {
    Type_006ffe20 *field_0;             // the next block
    DWORD field_4;                      // unused: the entries start at 8

    void FUN_006ffe50();                // the chain given back, from this block on
};

// A new block of count entries of size bytes, linked first in the chain
extern "C" Type_006ffe20 *__stdcall FUN_006ffe20(Type_006ffe20 **chain, unsigned count,
                                                 unsigned size);

// A GUID's hash: 33 times the hash so far plus each byte (the key by value)
extern "C" unsigned __stdcall FUN_00700500(GUID key);

// A text's hash, case blind (src/strings.cpp)
extern "C" unsigned int __stdcall FUN_006ffde0(const char *key);

// Strings made empty, count of them: each a 0 pointer (ConstructElements)
extern "C" void __stdcall FUN_006ffcf0(Type_006fe590 *elements, int count);

// Strings let go of, count of them, each left 0 (DestructElements)
extern "C" void __stdcall FUN_006ffd10(Type_006fe590 *elements, int count);

// The same functions for Lost Souls' strings of UTF-16: a string of either
// kind lets go of its buffer in the same way
static __forceinline void FUN_006ffcf0(LSType_00715ff0 *elements, int count)
{
    FUN_006ffcf0((Type_006fe590 *)elements, count);
}
static __forceinline void FUN_006ffd10(LSType_00715ff0 *elements, int count)
{
    FUN_006ffd10((Type_006fe590 *)elements, count);
}

// Strings copied, count of them, each then sharing its buffer (CopyElements)
extern "C" void __stdcall FUN_006ffd50(Type_006fe590 *to, const Type_006fe590 *from, int count);

// Moves size bytes, which may overlap (the C runtime's memmove, by its code)
extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size);

// Whether a string is the text, case blind (CompareElements; _stricmp)
extern "C" BOOL __stdcall FUN_006ffdb0(const Type_006fe590 *element, const char *const *key);

// An array of strings with what the game does to one as a whole (0x14 bytes;
// vtable 0x73d17c; its first three slots those of the other string arrays):
// a text split at a character, sorted, copied
class __declspec(novtable) Class_0073d17c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_005246a0(class Class_0073d078 *stream);     // read from a stream
    virtual int FUN_0046a820(class Class_0073d078 *stream);     // written to one
    virtual Class_0073d17c *FUN_006fff80(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_006fe590 Element;

    Class_0073d17c *FUN_006fff60();     // the constructor: empty (of a text's parts is
                                        // LSClass_00751158's)

    // The text's parts between the separators put in at index; how many
    int FUN_00700030(int index, const char *text, char separator);
    void FUN_007003d0(int exact);       // sorted: by case too, or case blind
    Class_0073d17c *FUN_00700400(const Class_0073d17c *other);  // made a copy; itself

    void FUN_00409700();                // the destructor, shared with the other string arrays
    __forceinline void destruct();      // the same inline (src/index.h)

    // The size; grow, unless -1, the step it grows by; release: all given
    // back when the size is 0 (shared with the other string arrays)
    void FUN_004095a0(int size, int grow, int release);

    __forceinline void construct()
    {
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
        set_vftable(this, &vftable);
    }

    // MFC's Add, of a string made of the text
    __forceinline void add(const char *text)
    {
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].assign(text);
    }

    // MFC's InsertAt, of a string made of the text for each
    __forceinline void insert_at(int index, const char *text, int count)
    {
        if (index >= field_8) {
            FUN_004095a0(index + count, -1, 1);
        } else {
            int size = field_8;
            FUN_004095a0(size + count, -1, 1);
            FUN_006ffd10(&field_4[size], count);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            FUN_006ffcf0(&field_4[index], count);
        }
        for (; count; count--)
            field_4[index++].assign(text);
    }

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

#endif
