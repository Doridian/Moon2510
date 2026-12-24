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
    virtual unsigned class_bits();
    virtual int FUN_00495cd0(Stream *stream);           // read from a stream
    virtual int FUN_00495d90(Stream *stream);           // written to one
    virtual Class_00732674 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_00732674 *construct();        // the constructor: empty
    void FUN_00496090(int size, int grow, int release);     // WordArray's

    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class Stream;                        // src/stream.h

// Objects kept sorted, each once (0x18 bytes; vtable 0x731178, its base's
// 0x731094's own and 0x731084 as it's destroyed)
class Class_00731178 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);
    virtual int FUN_00404120_s2(Stream *stream);
    virtual Class_00731178 *deleting_destructor(unsigned flags);  // the deleting destructor

    typedef int (__stdcall *Order)(CountedObject *const *element, CountedObject *object);

    static const Vftable vftable;

    Class_00731178 *construct(Order order);     // the constructor
    void FUN_00496090(int size, int grow, int release);     // MFC's SetSize

    __forceinline int place_of(CountedObject *object)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&elements[middle], object))
                low = middle + 1;
            else
                high = middle;
        }
        return low;
    }

    __forceinline int index_of(CountedObject *object)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (field_14(&elements[middle], object))
                low = middle + 1;
            else
                high = middle;
        }
        int count = this->count;
        if (low >= count || field_14(&object, elements[low]))
            return -1;
        return low;
    }

    // One added in its place, inline: MFC's InsertAt with a count of one
    __forceinline void insert(CountedObject *object)
    {
        int index = place_of(object);
        int count = 1;
        if (index >= this->count)
            FUN_00496090(index + count, -1, 1);
        else {
            int old = this->count;
            FUN_00496090(old + count, -1, 1);
            FUN_0071eb10(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
            construct_elements(&elements[index], count);
        }
        for (; count; count--)
            elements[index++] = object;
    }

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    Order field_14;                     // whether an element comes before an object
};

struct Class_00731094 {
    static const Vftable vftable;
};

extern "C" int __stdcall FUN_00495f50(CountedObject *const *element, CountedObject *object);

// The objects found, on the stack
struct Found {
    __forceinline Found()
    {
        array()->construct(FUN_00495f50);
        set_vftable(this, &Class_00731094::vftable);
    }
    // The same made inline, but for its base
    __forceinline Found(Class_00731178::Order order)
    {
        ((Class_00732674 *)this)->construct();
        set_vftable(this, &Class_00731094::vftable);
        array()->field_14 = order;
    }
    __forceinline ~Found()
    {
        set_vftable(this, &WordArray::vftable);
        if (array()->elements)
            deallocate(array()->elements);
    }
    __forceinline Class_00731178 *array() { return (Class_00731178 *)this; }

    int words[sizeof(Class_00731178) / sizeof(int)];
};

#endif
