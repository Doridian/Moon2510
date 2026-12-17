// The game's collections have the shape of MFC's: maps as CMap (buckets of
// entries, a free list, the entries made in blocks) and arrays as CArray.
// These are the out-of-line pieces their inline code calls, MFC's helpers
// by their code: the blocks (CPlex), the keys' hashes, and the elements'
// construction, destruction and comparison (all __stdcall, as AFXAPI is).
#ifndef E2150_COLLECTION_H
#define E2150_COLLECTION_H

#include <windows.h>

class Type_006fe590;

// The blocks a table's entries come from (MFC's CPlex shape): each block
// a link, then its entries
struct Type_006ffe20 {
    Type_006ffe20 *field_0;             // the next block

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

// Moves size bytes, which may overlap (the C runtime's memmove, by its code)
extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size);

// Whether a string is the text, case blind (CompareElements; _stricmp)
extern "C" BOOL __stdcall FUN_006ffdb0(const Type_006fe590 *element, const char *const *key);

#endif
