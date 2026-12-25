// The objects a search has found, kept sorted by their addresses, each once
// (GameInterface::select_in_rectangle, Shot::hit_in_reach and Shot::warn_interceptors have one on the stack)
#ifndef E2150_FOUND_H
#define E2150_FOUND_H

#include <string.h>
#include "array.h"
#include "script.h"

// Words (vtable 0x732674, 0x14 bytes; its base WordArray), saved as they are
class __declspec(novtable) SavedIntArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00495cd0(Stream *stream);           // read from a stream
    virtual int FUN_00495d90(Stream *stream);           // written to one
    virtual SavedIntArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    SavedIntArray *construct();         // the constructor: empty
    void FUN_00496090(int size, int grow, int release);     // WordArray's

    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class Stream;                        // src/stream.h

// Objects kept sorted, each once (0x18 bytes; vtable 0x731178, its base's
// 0x731094's own and WordArray as it's destroyed)
class SortedObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual SortedObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    typedef int (__stdcall *Order)(CountedObject *const *element, CountedObject *object);

    static const Vftable vftable;

    SortedObjectArray *construct(Order order);  // the constructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

    __forceinline int place_of(CountedObject *object)
    {
        int low = 0, high = count;
        while (low < high) {
            int middle = (low + high) / 2;
            if (comes_before(&elements[middle], object))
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
            if (comes_before(&elements[middle], object))
                low = middle + 1;
            else
                high = middle;
        }
        int count = this->count;
        if (low >= count || comes_before(&object, elements[low]))
            return -1;
        return low;
    }

    // One added in its place, inline: MFC's InsertAt with a count of one
    __forceinline void insert(CountedObject *object)
    {
        int index = place_of(object);
        int count = 1;
        if (index >= this->count)
            set_size(index + count, -1, 1);
        else {
            int old = this->count;
            set_size(old + count, -1, 1);
            move_bytes(&elements[index + count], &elements[index], (old - index) * sizeof *elements);
            construct_elements(&elements[index], count);
        }
        for (; count; count--)
            elements[index++] = object;
    }

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    Order comes_before;                 // whether an element comes before an object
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
    __forceinline Found(SortedObjectArray::Order order)
    {
        ((SavedIntArray *)this)->construct();
        set_vftable(this, &Class_00731094::vftable);
        array()->comes_before = order;
    }
    __forceinline ~Found()
    {
        set_vftable(this, &WordArray::vftable);
        if (array()->elements)
            deallocate(array()->elements);
    }
    __forceinline SortedObjectArray *array() { return (SortedObjectArray *)this; }

    int words[sizeof(SortedObjectArray) / sizeof(int)];
};

#endif
