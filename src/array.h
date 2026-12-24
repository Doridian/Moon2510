// The game's array of counted references (0x14 bytes; constructor inline,
// 0x46c640; 25 stores of its vtable): the shape of MFC's CArray, its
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

class Class_00733594;
class Class_0073d078;

// Arrays' bases' vtable, stored by their destructors
class Class_0072b374 { public: static const Vftable vftable; };

// The arrays' root, known by its vtable: their destructors end with it
struct Class_0072b394 {
    static const Vftable vftable;
};

// An element of the lists as its deleting destructor takes it (__thiscall on
// the element; flags 0, so only the object is let go of)
struct Type_00404820 {
    Class_0073d150 *field_0;

    Type_00404820 *FUN_00404820(unsigned flags);
};

// Another of the arrays (0x14 bytes; vtable 0x733c60, its first three slots
// Class_0072bcd4's): the AI's six at +0x14c (0x579570 stores the vtable
// inline), of units with lists (src/unit.h): Attack gives each a command
class Class_00733c60 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00474150(Class_0073d078 *stream);   // written to one
    virtual Class_00733c60 *FUN_004d2160(unsigned flags);  // the deleting destructor

    Class_00733c60 *FUN_004d2140();     // the constructor: empty

    void FUN_0058f3e0();                // the destructor, out of line

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_00733594 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The vehicles' array as a destructor leaves it first (vtable 0x733ca0)
struct Class_00733ca0 {
    static const Vftable vftable;
};

// An element let go of: its object released, out of line (__thiscall on the
// element; called as __fastcall, the element in ECX)
extern "C" void __fastcall FUN_00497010(Class_0073d150 **element);

// Their arrays' base, by its vtable, which the destructor stores
class Class_0072bce4 { public: static const Vftable vftable; };

class __declspec(novtable) Class_0072bcd4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00474150(Class_0073d078 *stream);   // written to one
    virtual Class_0072bcd4 *FUN_00416340(unsigned flags);  // the deleting destructor

    Class_0072bcd4 *FUN_0046c640();     // the constructor: empty
    void FUN_00438f80();                // the destructor, out of line

    static const Vftable vftable;

    // The size; grow, unless -1, the step it grows by; release: the
    // elements let go of when it shrinks (the part's 0x4cbae0 and 0x4ca940)
    void FUN_0056cee0(int size, int grow, int release);

    // One element let go of and the rest moved down, as the game has it
    // inline (MFC's RemoveAt with a count of one)
    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        let_go(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by

private:
    static void let_go(Class_0073d150 **elements, int count)
    {
        for (; count; count--, elements++)
            FUN_00497010(elements);
    }
};

// The player's transports' array (Class_00730aa8, 0x14 bytes; no constructor
// of its own, 0x472bf0 and 0x46bfa0 store the vtable inline): the same
// template with another element type, its first three slots Class_0072bcd4's.
class Class_00730aa8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);
    virtual int FUN_00474150(Class_0073d078 *stream);
    virtual Class_00730aa8 *FUN_00474bd0(unsigned flags);  // the deleting destructor

    Class_00730aa8 *LS_004761e0();      // the constructor, inline in the first game

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The grid's cells' arrays (Class_00733c70, 0x14 bytes; constructor 0x56cbb0):
// the same template with another element type. Its users have the release
// inline where Class_0072bcd4's call 0x497010 (src/lists.h's walks).
class Class_00733c70 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);
    virtual int FUN_00474150(Class_0073d078 *stream);
    virtual Class_00733c70 *FUN_004d0e60(unsigned flags);  // the deleting destructor

    Class_00733c70 *FUN_0056cbb0();     // the constructor: empty
    __forceinline Class_00733c70 *construct()
    {
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
        set_vftable(this, &vftable);
        return this;
    }

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A slot's array destroyed, the slot 0
extern "C" void __stdcall FUN_0056d130(Class_0072bcd4 **slot);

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

inline void destruct_elements(Class_0073d150 **elements, int count)
{
    for (; count; count--, elements++)
        ::let_go(*elements);
}

template <class A>
__forceinline void array_set_size(A *array, int new_size)
{
    typedef typename A::Element T;
    if (new_size == 0) {
        if (array->field_4) {
            destruct_elements(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!array->field_4) {
        array->field_4 = (T *)FUN_006f32e0(new_size * sizeof(T));
        construct_elements(array->field_4, new_size);
        array->field_8 = array->field_c = new_size;
    } else if (new_size <= array->field_c) {
        if (new_size > array->field_8)
            construct_elements(&array->field_4[array->field_8], new_size - array->field_8);
        else if (array->field_8 > new_size)
            destruct_elements(&array->field_4[new_size], array->field_8 - new_size);
        array->field_8 = new_size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->field_c + grow ? array->field_c + grow : new_size;
        T *data = (T *)FUN_006f32e0(new_room * sizeof(T));
        memcpy(data, array->field_4, array->field_8 * sizeof(T));
        construct_elements(&data[array->field_8], new_size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = data;
        array->field_8 = new_size;
        array->field_c = new_room;
    }
}

// MFC's SetSize with its step (-1 to keep it), as the game has it out of
// line: with free, a size of 0 gives the elements back
template <class A>
__forceinline void array_set_size_step(A *array, int new_size, int step, int free)
{
    typedef typename A::Element T;
    if (step != -1)
        array->field_10 = step;
    if (new_size == 0 && free) {
        if (array->field_4) {
            destruct_elements(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!array->field_4) {
        array->field_4 = (T *)FUN_006f32e0(new_size * sizeof(T));
        construct_elements(array->field_4, new_size);
        array->field_8 = array->field_c = new_size;
    } else if (new_size <= array->field_c) {
        if (new_size > array->field_8)
            construct_elements(&array->field_4[array->field_8], new_size - array->field_8);
        else if (array->field_8 > new_size)
            destruct_elements(&array->field_4[new_size], array->field_8 - new_size);
        array->field_8 = new_size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->field_c + grow ? array->field_c + grow : new_size;
        T *data = (T *)FUN_006f32e0(new_room * sizeof(T));
        memcpy(data, array->field_4, array->field_8 * sizeof(T));
        construct_elements(&data[array->field_8], new_size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = data;
        array->field_8 = new_size;
        array->field_c = new_room;
    }
}

// The same by the body the linker kept for a table's: that for words, which
// addresses are too in the original
#ifdef PORT
#define SET_SIZE_BY(Table, array, size, step, free) array_set_size_step(array, size, step, free)
#else
#define SET_SIZE_BY(Table, array, size, step, free)                             \
    ((Table *)(array))->FUN_00496090(size, step, free)
#endif

// An array of plain elements as its destructor leaves it, and as its
// constructor (field_10 last or first, by the class)
template <class A>
__forceinline void array_destruct(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

template <class A>
__forceinline void array_construct(A *array)
{
    array->field_4 = 0;
    array->field_8 = array->field_c = array->field_10 = 0;
}

// MFC's RemoveAll
template <class A>
static __forceinline void array_remove_all(A *array)
{
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    array->field_8 = array->field_c = 0;
}

// An array of words (0x14 bytes; vtable 0x72b6a0, constructor 0x431550):
// the AI's +0x2b0, which 0x58d980 adds to and 0x58dad0 empties
class Class_0072b6a0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00409470(Class_0073d078 *stream);
    virtual int FUN_00409530(Class_0073d078 *stream);
    virtual Class_0072b6a0 *FUN_00438a10(unsigned flags);  // the deleting destructor

    Class_0072b6a0 *FUN_00431550();     // the constructor: empty (src/building.cpp)

    static const Vftable vftable;

    void FUN_00438a50();                // the destructor, out of line
    void FUN_006c5cd0(int size, int grow, int a);   // MFC's SetSize, out of line

    typedef int Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    // MFC's Add, inline
    void add(int value)
    {
        int index = field_8;
        set_size(index + 1);
        field_4[index] = value;
    }
    // The same where the game calls SetSize (0x4702b0)
    void add_sized(int value)
    {
        int index = field_8;
        FUN_006c5cd0(index + 1, -1, 1);
        field_4[index] = value;
    }
    // MFC's RemoveAt with a count of one, inline: its DestructElements
    // loop does nothing for ints, but VC6 still takes the element's
    // address before the move
    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        int *gone = &field_4[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The positions' arrays' own base, known by its vtable: their destructors go
// through it
struct Class_0072cd20 {
    static const Vftable vftable;
};

// An array of positions (0x14 bytes; vtable 0x72cd10, constructor
// 0x53ff70): the AI's four at +0xf0, which the SetPointTo natives fill
class Class_0072cd10 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00438790(Class_0073d078 *stream);   // read
    virtual int FUN_00438870(Class_0073d078 *stream);   // written
    virtual Class_0072cd10 *FUN_00417640(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
    // The size; grow, unless -1, the step it grows by; release: its room
    // given back at 0
    void FUN_00416040(int size, int grow, int release);

    Class_0072cd10 *FUN_0053ff70();     // the constructor: empty
    void FUN_00544610();                // the destructor, out of line

    typedef Type_004127b0 Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    int size() const { return field_8; }
    // MFC's RemoveAt with a count of one, inline
    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_004127b0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// An array of counted references (0x14 bytes; vtable 0x73ab50, its first
// three slots Class_0072bcd4's; the AI's constructor stores it inline): the
// AI's +0x20c
class Class_0073ab50 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00474150(Class_0073d078 *stream);   // written to one
    virtual Class_0073ab50 *FUN_005791a0(unsigned flags);  // the deleting destructor

    void FUN_0058ed40();                // the destructor, out of line
    Class_0073ab50 *FUN_0058fb30(unsigned flags);   // the template's deleting destructor

    static const Vftable vftable;

    typedef Class_0073d150 *Element;
    void set_size(int size)
    {
        array_set_size(this, size);
    }

    // MFC's RemoveAll (SetSize(0)), the elements released inline
    void remove_all()
    {
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    }

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// An array made empty
template <class A>
static __forceinline void construct_array(A *array)
{
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
    set_vftable(array, &A::vftable);
}

// The map's grid: 64 by 64 cells of four tiles each way, each an array of
// the objects in it (0 while it has none); by y * 64 + x
const int GRID_WIDTH = 64;
extern "C" Class_00733c70 *DAT_009cc8b8[GRID_WIDTH * GRID_WIDTH];

// By tile: a number of 4 bits, two tiles a byte (0x54be60 sets them)
extern "C" BYTE DAT_007e00a0[256][128];

// By cell, a byte for each of the 16 players: whether the player has a
// stake in the cell (GetNumberOfUnits counts only those cells)
extern "C" BYTE DAT_0088a0a0[GRID_WIDTH * GRID_WIDTH][16];

// The resources in each of the map's tiles, y first
extern "C" BYTE DAT_009bc8b8[256][256];

// By tile, y first: bits 0 to 3 the ground's kind, three bits a layer from
// 12 on what stands there, one a layer from 18 the tunnels'
extern "C" DWORD DAT_008dc8a0[256][256];
// By cell, in the two layers (0 and 1, as IsPointLocated_450 and
// CreateArtefact take them): players' bits (a player's at its +0x30)
extern "C" WORD DAT_00767f70[2][GRID_WIDTH][GRID_WIDTH];

// An array of strings
class Class_00730a00 {
public:
    static const Vftable vftable;

    void FUN_0064c030();                // the destructor
    __forceinline void construct();     // with 0x7309e0, the derived class's
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_006ffd10(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    Class_00730a00 *FUN_00466b70(unsigned flags);   // the deleting destructor
    Class_00730a00 *FUN_0046b1a0(unsigned flags);   // the same, of its base

    Vftable *field_0;                   // the vtable
    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The same of strings of UTF-16
class LSClass_0074faa4 {
public:
    static const Vftable vftable;

    void LS_0065cab0();                 // the destructor
    __forceinline void construct()
    {
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
        set_vftable(this, &vftable);
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_006ffd10((Type_006fe590 *)field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    Vftable *field_0;                   // the vtable
    LSType_00715ff0 *field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// And as it is while in use
class LSClass_0074facc : public LSClass_0074faa4 {
public:
    static const Vftable vftable;

    unsigned FUN_00404110();            // slot 0, and the next three
    int LS_005264a0(Class_0073d078 *stream);    // read from a stream
    int LS_00526130(Class_0073d078 *stream);    // written to one
    LSClass_0074facc *LS_00527000(unsigned flags);  // the deleting destructor
    void FUN_004095a0(int size, int grow, int release);     // MFC's SetSize
};

// An array of strings, as it is while in use, and how it is saved
// (src/arraybases.cpp); Class_00730a00 is what it is let go of as
class __declspec(novtable) Class_007309e0 {
public:
    static const Vftable vftable;

    virtual unsigned FUN_00404110();
    virtual int FUN_0046a720(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a820(Class_0073d078 *stream);   // written to one

    void FUN_004095a0(int size, int grow, int release);     // MFC's SetSize

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

__forceinline void Class_00730a00::construct()
{
    set_vftable(this, &Class_007309e0::vftable);
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
}

// A function's static array made the first time
template <class T>
static __forceinline void make_once(T &array, BYTE &made, BYTE bit, void (__cdecl *destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        array.field_4 = 0;
        array.field_10 = 0;
        array.field_c = 0;
        array.field_8 = 0;
        set_vftable(&array, &T::vftable);
        atexit(destroyed);
    }
}

// Emptied, its room kept
template <class T>
static __forceinline void empty_array(T &array)
{
    if (array.field_8 > 0)
        array.field_8 = 0;
}

static __forceinline void empty_array(Class_007309e0 &array)
{
    if (array.field_8 > 0) {
        FUN_006ffd10(array.field_4, array.field_8);
        array.field_8 = 0;
    }
}

#endif
