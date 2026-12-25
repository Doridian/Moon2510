// The game's array of counted references (0x14 bytes; constructor inline,
// ObjectArray::construct; 25 stores of its vtable): the shape of MFC's CArray, its
// elements counted references (src/counted.h). A player's part holds its
// buildings in one (+0x2c), a building the ones it carries (+0x158).
#ifndef E2150_ARRAY_H
#define E2150_ARRAY_H

#include <string.h>
#include <new.h>
#include "counted.h"
#include "collection.h"
#include "string.h"
#include "position.h"

class UnitList;
class Stream;

// Arrays' bases' vtable, stored by their destructors
class OrderArrayBase { public: static const Vftable vftable; };

// The arrays' root, known by its vtable: their destructors end with it
struct ArrayRoot {
    static const Vftable vftable;
};

// An element of the lists as its deleting destructor takes it (__thiscall on
// the element; flags 0, so only the object is let go of)
struct ArrayElement {
    CountedObject *object;

    ArrayElement *deleting_destructor(unsigned flags);
};

// Another of the arrays (0x14 bytes; vtable 0x733c60, its first three slots
// ObjectArray's): the AI's six at +0x14c (PartAi::construct stores the vtable
// inline), of units with lists (src/unit.h): Attack gives each a command
class UnitListArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual UnitListArray *deleting_destructor(unsigned flags);  // the deleting destructor

    UnitListArray *construct();         // the constructor: empty

    void destruct();                    // the destructor, out of line

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // ObjectArray's

    UnitList **elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The vehicles' array as a destructor leaves it first (vtable 0x733ca0)
struct VehicleArrayBase {
    static const Vftable vftable;
};

// An element let go of: its object released, out of line (__thiscall on the
// element; called as __fastcall, the element in ECX)
extern "C" void __fastcall FUN_00497010(CountedObject **element);

// Their arrays' base, by its vtable, which the destructor stores
class HeldObjectArrayBase { public: static const Vftable vftable; };

class __declspec(novtable) ObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual ObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    ObjectArray *construct();           // the constructor: empty
    void destruct();                    // the destructor, out of line

    static const Vftable vftable;

    // The size; grow, unless -1, the step it grows by; release: the
    // elements let go of when it shrinks (the part's 0x4cbae0 and 0x4ca940)
    void set_size(int size, int grow, int release);

    // One element let go of and the rest moved down, as the game has it
    // inline (MFC's RemoveAt with a count of one)
    void remove_at(int index)
    {
        int move = count - (index + 1);
        let_go(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by

private:
    static void let_go(CountedObject **elements, int count)
    {
        for (; count; count--, elements++)
            FUN_00497010(elements);
    }
};

// The player's transports' array (TransportArray, 0x14 bytes; no constructor
// of its own, 0x472bf0 and 0x46bfa0 store the vtable inline): the same
// template with another element type, its first three slots ObjectArray's.
class TransportArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual TransportArray *deleting_destructor(unsigned flags);  // the deleting destructor

    TransportArray *construct();        // the constructor, inline in the first game

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // ObjectArray's

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The grid's cells' arrays (CellArray, 0x14 bytes; constructor 0x56cbb0):
// the same template with another element type. Its users have the release
// inline where ObjectArray's call 0x497010 (src/lists.h's walks).
class CellArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual CellArray *deleting_destructor(unsigned flags);  // the deleting destructor

    CellArray *construct_called();      // the constructor: empty
    __forceinline CellArray *construct()
    {
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        set_vftable(this, &vftable);
        return this;
    }

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // ObjectArray's

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A slot's array destroyed, the slot 0
extern "C" void __stdcall delete_object_array(ObjectArray **slot);

// MFC's CArray<TYPE>::SetSize, which the game has inline wherever it
// resizes an array of plain elements (VC6's afxtempl.h): new elements
// zeroed, the step 0 for an eighth of the size (4 to 1024). The array
// class names its element type Element.
// MFC's ConstructElements for plain elements: zeroed
template <class T>
__forceinline void construct_elements(T *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(T));
    for (; count; count--, elements++)
        ::new ((void *)elements) T;
}

// MFC's DestructElements: nothing for plain elements; counted references
// released
template <class T>
inline void destruct_elements(T *elements, int count)
{
}

inline void destruct_elements(CountedObject **elements, int count)
{
    for (; count; count--, elements++)
        ::let_go(*elements);
}

template <class A>
__forceinline void array_set_size(A *array, int new_size)
{
    typedef typename A::Element T;
    if (new_size == 0) {
        if (array->elements) {
            destruct_elements(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (T *)allocate_cleared(new_size * sizeof(T));
        construct_elements(array->elements, new_size);
        array->count = array->room = new_size;
    } else if (new_size <= array->room) {
        if (new_size > array->count)
            construct_elements(&array->elements[array->count], new_size - array->count);
        else if (array->count > new_size)
            destruct_elements(&array->elements[new_size], array->count - new_size);
        array->count = new_size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->room + grow ? array->room + grow : new_size;
        T *data = (T *)allocate_cleared(new_room * sizeof(T));
        memcpy(data, array->elements, array->count * sizeof(T));
        construct_elements(&data[array->count], new_size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = new_size;
        array->room = new_room;
    }
}

// MFC's SetSize with its step (-1 to keep it), as the game has it out of
// line: with free, a size of 0 gives the elements back
template <class A>
__forceinline void array_set_size_step(A *array, int new_size, int step, int free)
{
    typedef typename A::Element T;
    if (step != -1)
        array->grow_by = step;
    if (new_size == 0 && free) {
        if (array->elements) {
            destruct_elements(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (T *)allocate_cleared(new_size * sizeof(T));
        construct_elements(array->elements, new_size);
        array->count = array->room = new_size;
    } else if (new_size <= array->room) {
        if (new_size > array->count)
            construct_elements(&array->elements[array->count], new_size - array->count);
        else if (array->count > new_size)
            destruct_elements(&array->elements[new_size], array->count - new_size);
        array->count = new_size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->room + grow ? array->room + grow : new_size;
        T *data = (T *)allocate_cleared(new_room * sizeof(T));
        memcpy(data, array->elements, array->count * sizeof(T));
        construct_elements(&data[array->count], new_size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = new_size;
        array->room = new_room;
    }
}

// The same by the body the linker kept for a table's: that for words, which
// addresses are too in the original
#ifdef PORT
#define SET_SIZE_BY(Table, array, size, step, free) array_set_size_step(array, size, step, free)
#else
#define SET_SIZE_BY(Table, array, size, step, free)                             \
    ((Table *)(array))->set_size(size, step, free)
#endif

// An array of plain elements as its destructor leaves it, and as its
// constructor (field_10 last or first, by the class)
template <class A>
__forceinline void array_destruct(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

template <class A>
__forceinline void array_construct(A *array)
{
    array->elements = 0;
    array->count = array->room = array->grow_by = 0;
}

// MFC's RemoveAll
template <class A>
static __forceinline void array_remove_all(A *array)
{
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    array->count = array->room = 0;
}

// An array of words (0x14 bytes; vtable 0x72b6a0, constructor 0x431550):
// the AI's +0x2b0, which 0x58d980 adds to and 0x58dad0 empties
class NumberArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual NumberArray *deleting_destructor(unsigned flags);  // the deleting destructor

    NumberArray *construct();           // the constructor: empty (src/building.cpp)

    static const Vftable vftable;

    void destruct();                    // the destructor, out of line
    void set_size_called(int size, int grow, int a);  // MFC's SetSize, out of line

    typedef int Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    // MFC's Add, inline
    void add(int value)
    {
        int index = count;
        set_size(index + 1);
        elements[index] = value;
    }
    // The same where the game calls SetSize (0x4702b0)
    void add_sized(int value)
    {
        int index = count;
        set_size_called(index + 1, -1, 1);
        elements[index] = value;
    }
    // MFC's RemoveAt with a count of one, inline: its DestructElements
    // loop does nothing for ints, but VC6 still takes the element's
    // address before the move
    void remove_at(int index)
    {
        int move = count - (index + 1);
        int *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The positions' arrays' own base, known by its vtable: their destructors go
// through it
struct PositionArrayBase {
    static const Vftable vftable;
};

// An array of positions (0x14 bytes; vtable 0x72cd10, constructor
// 0x53ff70): the AI's four at +0xf0, which the SetPointTo natives fill
class PositionArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read
    virtual int write(Stream *stream);                  // written
    virtual PositionArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    // The size; grow, unless -1, the step it grows by; release: its room
    // given back at 0
    void set_size_called(int size, int grow, int release);

    PositionArray *construct();         // the constructor: empty
    void destruct();                    // the destructor, out of line

    typedef Position Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    int size() const { return count; }
    // MFC's RemoveAt with a count of one, inline
    void remove_at(int index)
    {
        int move = count - (index + 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    Position *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An array of counted references (0x14 bytes; vtable 0x73ab50, its first
// three slots ObjectArray's; the AI's constructor stores it inline): the
// AI's +0x20c
class CountedObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual CountedObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    void destruct();                    // the destructor, out of line
    CountedObjectArray *FUN_0058fb30(unsigned flags);  // the template's deleting destructor

    static const Vftable vftable;

    typedef CountedObject *Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    // MFC's RemoveAll (SetSize(0)), the elements released inline
    void remove_all()
    {
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    }

    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An array made empty
template <class A>
static __forceinline void construct_array(A *array)
{
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
    set_vftable(array, &A::vftable);
}

// The map's grid: 64 by 64 cells of four tiles each way, each an array of
// the objects in it (0 while it has none); by y * 64 + x
const int GRID_WIDTH = 64;
extern "C" CellArray *g_cells[GRID_WIDTH * GRID_WIDTH];

// By tile: a number of 4 bits, two tiles a byte (0x54be60 sets them)
extern "C" BYTE g_tile_nibbles[256][128];

// By cell, a byte for each of the 16 players: whether the player has a
// stake in the cell (GetNumberOfUnits counts only those cells)
extern "C" BYTE DAT_0088a0a0[GRID_WIDTH * GRID_WIDTH][16];

// The resources in each of the map's tiles, y first
extern "C" BYTE g_resources[256][256];

// By tile, y first: bits 0 to 3 the ground's kind, three bits a layer from
// 12 on what stands there, one a layer from 18 the tunnels'
extern "C" DWORD g_tiles[256][256];
// By cell, in the two layers (0 and 1, as IsPointLocated_450 and
// CreateArtefact take them): the bits of the players who don't see it (a
// player's at its +0x30)
extern "C" WORD g_unseen_cells[2][GRID_WIDTH][GRID_WIDTH];

// An array of strings
class ByteTextArrayBase {
public:
    static const Vftable vftable;

    void destruct_called();             // the destructor
    __forceinline void construct();     // with ByteTextArrayInUse, the derived class's
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_strings(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    ByteTextArrayBase *deleting_destructor(unsigned flags);  // the deleting destructor
    ByteTextArrayBase *FUN_0046b1a0(unsigned flags);  // the same, of its base

    Vftable *field_0;                   // the vtable
    ByteText *elements;                 // the elements
    int count;                          // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The same of strings of UTF-16
class WideTextList {
public:
    static const Vftable vftable;

    void destruct_called();             // the destructor
    __forceinline void construct()
    {
        elements = 0;
        count = room = grow_by = 0;
        set_vftable(this, &vftable);
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_strings((ByteText *)elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    Vftable *field_0;                   // the vtable
    WideText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// And as it is while in use
class WideTextArrayInUse : public WideTextList {
public:
    static const Vftable vftable;

    unsigned class_bits();              // slot 0, and the next three
    int LS_005264a0(Stream *stream);            // read from a stream
    int LS_00526130(Stream *stream);            // written to one
    WideTextArrayInUse *deleting_destructor(unsigned flags);  // the deleting destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize
};

// An array of strings, as it is while in use, and how it is saved
// (src/arraybases.cpp); ByteTextArrayBase is what it is let go of as
class __declspec(novtable) ByteTextArrayInUse {
public:
    static const Vftable vftable;

    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one

    void set_size(int size, int grow, int release);         // MFC's SetSize

    ByteText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

__forceinline void ByteTextArrayBase::construct()
{
    set_vftable(this, &ByteTextArrayInUse::vftable);
    elements = 0;
    field_10 = 0;
    field_c = 0;
    count = 0;
}

// A function's static array made the first time
template <class T>
static __forceinline void make_once(T &array, BYTE &made, BYTE bit, void (__cdecl *destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        array.elements = 0;
        array.grow_by = 0;
        array.room = 0;
        array.count = 0;
        set_vftable(&array, &T::vftable);
        atexit(destroyed);
    }
}

// Emptied, its room kept
template <class T>
static __forceinline void empty_array(T &array)
{
    if (array.count > 0)
        array.count = 0;
}

static __forceinline void empty_array(ByteTextArrayInUse &array)
{
    if (array.count > 0) {
        destruct_strings(array.elements, array.count);
        array.count = 0;
    }
}

#endif
