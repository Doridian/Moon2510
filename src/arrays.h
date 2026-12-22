// What the players' arrays (src/part.h) have in common, as the game has it
// inline: their constructor and destructor, and how they're saved.
#ifndef E2150_ARRAYS_H
#define E2150_ARRAYS_H

#include "setsize.h"
#include "production.h"
#include "part.h"
#include "position.h"
#include "lists.h"


// A value written to a stream, by its size (read, src/production.h, is the
// other way round)
template <class T>
static __forceinline void write_plain(Class_0073d078 *stream, T value)
{
    stream->FUN_006f4990(&value, sizeof value);
}

// A counted object held, as an array's element
struct Reference {
    Class_0073d150 *field_0;

    __forceinline void destroy()
    {
        let_go(field_0);
    }
};

static __forceinline void destruct_elements(Reference *elements, int count)
{
    for (; count--; elements++)
        elements->destroy();
}

// Type_006ffa90 where its constructor is inline: empty
struct Inline_006ffa90 : Type_006ffa90 {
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
        virtual unsigned FUN_00404110();                                    \
        virtual int FUN_00404120(int a);                                    \
        virtual int FUN_00404120_s2(int a);                                 \
        virtual name *destructor(unsigned flags);                           \
                                                                            \
        static const Vftable vftable;                                       \
                                                                            \
        T *field_4;                     /* the elements */                  \
        int field_8;                    /* how many */                      \
        int field_c;                    /* room for how many */             \
        int field_10;                   /* the step it grows by */          \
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

// Scripts' ids (0x14 bytes; vtable 0x7309d0), read and written whole
class __declspec(novtable) Class_007309d0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a5d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a6a0(Class_0073d078 *stream);   // written to one
    virtual Class_007309d0 *FUN_00466aa0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize, Class_00730a58's

    GUID *field_4;                      // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The base of the arrays of rectangles, and the array (0x14 bytes)
class __declspec(novtable) Class_007309c0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_007309c0 *FUN_0046b230(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Inline_006ffa90 *field_4;          // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

class __declspec(novtable) Class_007309b0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046aa50(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046ab30(Class_0073d078 *stream);   // written to one

    static const Vftable vftable;

    typedef Inline_006ffa90 Element;

    void FUN_0046afc0(int size, int grow, int release);     // MFC's SetSize

    Inline_006ffa90 *field_4;          // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

extern "C" Class_0073d078 *__stdcall FUN_0046b730(Class_0073d078 *stream,
                                                  const Type_0046b560 *order);     // written

extern "C" Class_0073d078 *__stdcall FUN_0046b830(Class_0073d078 *stream,
                                                  Type_0046b560 *order);           // and read

// The array of the vehicles waiting (0x14 bytes; a player's +0xb8)
class __declspec(novtable) Class_00730ab8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);
    virtual int FUN_00474150(Class_0073d078 *stream);
    virtual Class_00730ab8 *FUN_004740c0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A list read from a saved game: the pointer to its array
struct Type_004d29f0 {
    int FUN_004d29f0(Class_0073d078 *stream);

    Class_00733c60 *field_0;
};

struct Type_004d2a60 {
    int FUN_004d2a60(Class_0073d078 *stream);

    Class_00733c50 *field_0;
};

// An array and its elements let go of: the vtable of its base stored first.
// T is what the elements are let go of as.
template <class T, class A>
static __forceinline void destruct_array(A *array, const Vftable *table, T *)
{
    set_vftable(array, table);
    if (array->field_4) {
        destruct_elements((T *)array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

template <class T, class A>
static __forceinline A *delete_array(A *array, const Vftable *table, T *as, unsigned flags)
{
    destruct_array(array, table, as);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

#endif
