// The objects a search has found, kept sorted by their addresses, each once
// (0x480550, 0x49da90 and 0x4a1030 have one on the stack)
#ifndef E2150_FOUND_H
#define E2150_FOUND_H

#include <string.h>
#include "array.h"
#include "script.h"

// Words (vtable 0x732674, 0x14 bytes; its base 0x731084), saved as they are
class __declspec(novtable) Class_00732674 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00495cd0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00495d90(Class_0073d078 *stream);   // written to one
    virtual Class_00732674 *FUN_004a5360(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_00732674 *FUN_004a5340();     // the constructor: empty
    void FUN_00496090(int size, int grow, int release);     // Class_00731084's

    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class Class_0073d078;                // src/stream.h

// Objects kept sorted, each once (0x18 bytes; vtable 0x731178, its base's
// 0x731094's own and 0x731084 as it's destroyed)
class Class_00731178 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(Class_0073d078 *stream);
    virtual int FUN_00404120_s2(Class_0073d078 *stream);
    virtual Class_00731178 *FUN_00495fa0(unsigned flags);  // the deleting destructor

    typedef int (__stdcall *Order)(Class_0073d150 *const *element, Class_0073d150 *object);

    static const Vftable vftable;

    Class_00731178 *FUN_00495f70(Order order);  // the constructor
    void FUN_00496090(int size, int grow, int release);     // MFC's SetSize

    __forceinline int place_of(Class_0073d150 *object)
    {
        int low = 0, high = field_8;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&field_4[middle], object))
                low = middle + 1;
            else
                high = middle;
        }
        return low;
    }

    __forceinline int index_of(Class_0073d150 *object)
    {
        int low = 0, high = field_8;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&field_4[middle], object))
                low = middle + 1;
            else
                high = middle;
        }
        int count = field_8;
        if (low >= count || field_14(&object, field_4[low]))
            return -1;
        return low;
    }

    // One added in its place, inline: MFC's InsertAt with a count of one
    __forceinline void insert(Class_0073d150 *object)
    {
        int index = place_of(object);
        int count = 1;
        if (index >= field_8)
            FUN_00496090(index + count, -1, 1);
        else {
            int old = field_8;
            FUN_00496090(old + count, -1, 1);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (old - index) * sizeof *field_4);
            construct_elements(&field_4[index], count);
        }
        for (; count; count--)
            field_4[index++] = object;
    }

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    Order field_14;                     // whether an element comes before an object
};

struct Class_00731094 {
    static const Vftable vftable;
};

extern "C" int __stdcall FUN_00495f50(Class_0073d150 *const *element, Class_0073d150 *object);

// The objects found, on the stack
struct Found {
    __forceinline Found()
    {
        array()->FUN_00495f70(FUN_00495f50);
        set_vftable(this, &Class_00731094::vftable);
    }
    // The same made inline, but for its base
    __forceinline Found(Class_00731178::Order order)
    {
        ((Class_00732674 *)this)->FUN_004a5340();
        set_vftable(this, &Class_00731094::vftable);
        array()->field_14 = order;
    }
    __forceinline ~Found()
    {
        set_vftable(this, &Class_00731084::vftable);
        if (array()->field_4)
            FUN_0071e2bc(array()->field_4);
    }
    __forceinline Class_00731178 *array() { return (Class_00731178 *)this; }

    int words[sizeof(Class_00731178) / sizeof(int)];
};

#endif
