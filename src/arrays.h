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
    CountedObject *object;

    __forceinline void destroy()
    {
        let_go(object);
    }
};

static __forceinline void destruct_elements(Reference *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

// SavedRect where its constructor is inline: empty
struct EmptyRect : SavedRect {
    EmptyRect()
    {
        left = 0;
        top = 0;
        right = 0;
        bottom = 0;
    }
};

class OrderedVehicleElement;

// An array as its base has it: only the last of the slots is its own
#define ARRAY_BASE(name, destructor, T)                                     \
    class __declspec(novtable) name {                                       \
    public:                                                                 \
        virtual unsigned class_bits();                                      \
        virtual int read(int stream);                                            \
        virtual int write(int stream);                                           \
        virtual name *destructor(unsigned flags);                           \
                                                                            \
        static const Vftable vftable;                                       \
                                                                            \
        T *elements;                    /* the elements */                  \
        int count;                      /* how many */                      \
        int room;                       /* room for how many */             \
        int grow_by;                    /* the step it grows by */          \
    };

ARRAY_BASE(MessageTimeArrayBase, deleting_destructor, MessageTime)
ARRAY_BASE(MoneyTransferArrayBase, deleting_destructor, MoneyTransfer)
ARRAY_BASE(OrderedVehicleArrayBase, deleting_destructor, OrderedVehicleElement)
ARRAY_BASE(WaitingVehicleArrayBase, deleting_destructor, Reference)
ARRAY_BASE(TransportArrayBase, deleting_destructor, Reference)
ARRAY_BASE(UnitListArrayBase, deleting_destructor, Reference)
ARRAY_BASE(CellArrayBase, deleting_destructor, Reference)
ARRAY_BASE(MessageTimesBase, deleting_destructor, MessageTime)

// One whose vtable alone is used
class ResearchQueueBase { public: static const Vftable vftable; };

// The base of the arrays of rectangles, and the array (0x14 bytes)
class __declspec(novtable) RectangleArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual RectangleArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    EmptyRect *elements;               // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class __declspec(novtable) SavedRectangleArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one

    static const Vftable vftable;

    typedef EmptyRect Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    EmptyRect *elements;               // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

extern "C" Stream *__stdcall write_ordered_vehicle(Stream *stream,
                                                   const OrderedVehicle *order);   // written

extern "C" Stream *__stdcall read_ordered_vehicle(Stream *stream,
                                                  OrderedVehicle *order);          // and read

// The array of a player's vehicles waiting (0x14 bytes)
class __declspec(novtable) WaitingVehicleArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual WaitingVehicleArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// That slot, read from a saved game
struct WaitingVehicleSlot {
    int read(Stream *stream);

    WaitingVehicleArray *array;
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

// The values of files in the index
class __declspec(novtable) FileValueArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MessageTimeArray's

    MessageTime *elements;              // the elements: two words each
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

#endif
