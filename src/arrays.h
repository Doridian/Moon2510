// What the players' arrays (src/part.h) have in common, as the game has it
// inline: their constructor and destructor, and how they're saved.
#ifndef E2150_ARRAYS_H
#define E2150_ARRAYS_H

#include "setsize.h"
#include "production.h"
#include "part.h"
#include "position.h"
#include "lists.h"
#include "serial.h"

// A counted object held, as an array's element
struct Reference {
    CountedObject *field_0;

    __forceinline void destroy()
    {
        let_go(field_0);
    }
};

static __forceinline void destruct_elements(Reference *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

// SavedRect where its constructor is inline: empty
struct Inline_006ffa90 : SavedRect {
    Inline_006ffa90()
    {
        left = 0;
        top = 0;
        right = 0;
        bottom = 0;
    }
};

class Type_00474ad0;

// An array as its base has it: only the last of the slots is its own
#define ARRAY_BASE(name, destructor, T)                                     \
    class __declspec(novtable) name {                                       \
    public:                                                                 \
        virtual unsigned class_bits();                                      \
        virtual int FUN_00404120(int a);                                    \
        virtual int FUN_00404120_s2(int a);                                 \
        virtual name *destructor(unsigned flags);                           \
                                                                            \
        static const Vftable vftable;                                       \
                                                                            \
        T *elements;                    /* the elements */                  \
        int count;                      /* how many */                      \
        int room;                       /* room for how many */             \
        int grow_by;                    /* the step it grows by */          \
    };

ARRAY_BASE(Class_007309a0, FUN_0046b1f0, Type_0046ae60)
ARRAY_BASE(Class_00730a78, FUN_00474a90, Type_00473630)
ARRAY_BASE(Class_00730a88, FUN_00474ad0, Type_00474ad0)
ARRAY_BASE(Class_00730ac8, FUN_00474b40, Reference)
ARRAY_BASE(Class_00730ad8, FUN_00474bd0, Reference)
ARRAY_BASE(Class_00733c90, FUN_004d27a0, Reference)
ARRAY_BASE(Class_00733c80, FUN_004d2960, Reference)
ARRAY_BASE(Class_00733bd4, FUN_004d2830, Type_0046ae60)

// One whose vtable alone is used
class Class_00730a98 { public: static const Vftable vftable; };

// The base of the arrays of rectangles, and the array (0x14 bytes)
class __declspec(novtable) Class_007309c0 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_007309c0 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Inline_006ffa90 *elements;         // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class __declspec(novtable) Class_007309b0 {
public:
    virtual unsigned class_bits();
    virtual int FUN_0046aa50(Stream *stream);           // read from a stream
    virtual int FUN_0046ab30(Stream *stream);           // written to one

    static const Vftable vftable;

    typedef Inline_006ffa90 Element;

    void FUN_0046afc0(int size, int grow, int release);     // MFC's SetSize

    Inline_006ffa90 *elements;         // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" Stream *__stdcall FUN_0046b730(Stream *stream,
                                          const OrderedVehicle *order);            // written

extern "C" Stream *__stdcall FUN_0046b830(Stream *stream,
                                          OrderedVehicle *order);                  // and read

// The array of the vehicles waiting (0x14 bytes; a player's +0xb8)
class __declspec(novtable) Class_00730ab8 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);
    virtual int FUN_00474150(Stream *stream);
    virtual Class_00730ab8 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// That slot, read from a saved game
struct Type_00474c60 {
    int FUN_00474c60(Stream *stream);

    Class_00730ab8 *field_0;
};

// An array and its elements let go of: the vtable of its base stored first.
// T is what the elements are let go of as.
template <class T, class A>
static __forceinline void destruct_array(A *array, const Vftable *table, T *)
{
    set_vftable(array, table);
    if (array->elements) {
        destruct_elements((T *)array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

template <class T, class A>
static __forceinline A *delete_array(A *array, const Vftable *table, T *as, unsigned flags)
{
    destruct_array(array, table, as);
    if (flags & 1)
        deallocate(array);
    return array;
}

// The values of files in the index (0x4639f0)
class __declspec(novtable) Class_00730990 {
public:
    virtual unsigned class_bits();
    virtual int FUN_0046a900(Stream *stream);           // read from a stream
    virtual int FUN_0046a9d0(Stream *stream);           // written to one

    static const Vftable vftable;

    void FUN_0046ae60(int size, int grow, int release);     // Class_00733bc4's

    Type_0046ae60 *elements;            // the elements: two words each
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

#endif
