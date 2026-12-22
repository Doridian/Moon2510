// More of the game's arrays (src/array.h, src/part.h): the bases they're
// left as while they're let go of, whose deleting destructors these are, the
// ones made once and let go of when the game ends, and how some are saved.
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "unit.h"
#include "collection.h"
#include "research.h"
#include "string.h"

#pragma inline_depth(255)

extern "C" void __stdcall FUN_006ffd10(Type_006fe590 *elements, int count); // strings let go of
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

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
    };                                                                      \
                                                                            \
    name *name::destructor(unsigned flags)                                  \
    {                                                                       \
        return delete_array(this, &name::vftable, field_4, flags);          \
    }

// An element that lets go of itself by its first slot
class Type_00474ad0 {
public:
    virtual Type_00474ad0 *FUN_0046b4e0(unsigned flags);

    int field_4[0xc];
};

static __forceinline void destruct_elements(Type_00474ad0 *elements, int count)
{
    for (; count--; elements++)
        elements->FUN_0046b4e0(0);
}

static __forceinline void destruct_elements(Type_006fe590 *elements, int count)
{
    FUN_006ffd10(elements, count);
}

Class_00730a00 *Class_00730a00::FUN_0046b1a0(unsigned flags)
{
    return delete_array(this, &vftable, field_4, flags);
}

ARRAY_BASE(Class_007309a0, FUN_0046b1f0, Type_0046ae60)
ARRAY_BASE(Class_00730a78, FUN_00474a90, Type_00473630)
ARRAY_BASE(Class_00730a88, FUN_00474ad0, Type_00474ad0)
ARRAY_BASE(Class_00730ac8, FUN_00474b40, Reference)
ARRAY_BASE(Class_00730ad8, FUN_00474bd0, Reference)
ARRAY_BASE(Class_00733c90, FUN_004d27a0, Reference)
ARRAY_BASE(Class_00733c80, FUN_004d2960, Reference)
ARRAY_BASE(Class_00733bd4, FUN_004d2830, Type_0046ae60)

Class_007309c0 *Class_007309c0::FUN_0046b230(unsigned flags)
{
    return delete_array(this, &Class_007309c0::vftable, field_4, flags);
}

Class_00730ab8 *Class_00730ab8::FUN_004740c0(unsigned flags)
{
    return delete_array(this, &Class_00730ac8::vftable, field_4, flags);
}

Class_00733c60 *Class_00733c60::FUN_004d2140()
{
    construct_array(this);
    return this;
}

// --- arrays 0x471870 keeps between its calls ---------------------------------

class Class_0072bcb8 { public: static const Vftable vftable; };

extern "C" Class_00733c70 DAT_00767b40;
extern "C" Class_0072cd10 DAT_00767b58;

void __cdecl FUN_00471fb0()
{
    set_vftable(&DAT_00767b40, &Class_0072bcb8::vftable);
    if (DAT_00767b40.field_4) {
        Reference *gone = (Reference *)DAT_00767b40.field_4;
        int count = DAT_00767b40.field_8;
        if (count)
            for (; count--; gone++)
                gone->destroy();
        FUN_0071e2bc(DAT_00767b40.field_4);
        DAT_00767b40.field_4 = 0;
    }
    set_vftable(&DAT_00767b40, &Class_0072b394::vftable);
}

void __cdecl FUN_00472030()
{
    destruct_array(&DAT_00767b58, &Class_0072cd20::vftable, DAT_00767b58.field_4);
}

// --- a reference made once and let go of when the game ends --------------------

extern "C" Class_0073d150 *DAT_00781414;
extern "C" BYTE DAT_00781410;           // bit 0 once it's let go of

void __cdecl FUN_004d2fb0()
{
    if (!(DAT_00781410 & 1)) {
        DAT_00781410 |= 1;
        let_go(DAT_00781414);
    }
}

void __cdecl FUN_004d2f90()
{
    DAT_00781414 = 0;
    FUN_0071e4c5(FUN_004d2fb0);
}

// --- saved games ---------------------------------------------------------------

template <class A>
static __forceinline void write_sizes(Class_0073d078 *stream, A *array)
{
    write_value(stream, array->field_8);
    write_value(stream, array->field_10);
}

// The references' array written: each object by 0x6ef0b0
int Class_0072bcd4::FUN_00474150(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        stream->FUN_006ef0b0(((Class_0073d150 **)field_4)[i]);
    return 1;
}

// A list read: whether there is one, then its array
int Type_004d29f0::FUN_004d29f0(Class_0073d078 *stream)
{
    BYTE there;
    read(stream, there);
    if (there) {
        field_0 = new_array((Class_00733c60 *)0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

int Type_004d2a60::FUN_004d2a60(Class_0073d078 *stream)
{
    BYTE there;
    read(stream, there);
    if (there) {
        field_0 = new_array((Class_00733c50 *)0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

int Class_00730a68::FUN_00473d40(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        FUN_0046b730(stream, field_4 + i);
    return 1;
}

// The sizes read, and the elements there let go of
template <class A>
static __forceinline void read_sizes(Class_0073d078 *stream, A *array, int &size)
{
    int grow = 0;
    read(stream, size);
    read(stream, grow);
    if (grow != -1)
        array->field_10 = grow;
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    array->field_8 = array->field_c = 0;
}

// A player's research queue
int Class_00730a48::FUN_00473dc0(Class_0073d078 *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Type_0046e880 entry;
        read(stream, entry.field_0);
        read(stream, entry.field_4);
        read(stream, entry.field_8);
        for (int k = 0; k < 4; k++)
            read(stream, entry.field_c[k]);
        read(stream, entry.field_1c);
        read(stream, entry.field_20);
        read(stream, entry.field_24);
        read(stream, entry.field_28);
        int index = field_8;
        FUN_00474800(index + 1, -1, 1);
        field_4[index] = entry;
    }
    return 1;
}

int Class_00730a48::FUN_00473f60(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++) {
        const Type_0046e880 &entry = field_4[i];
        write_value(stream, entry.field_0);
        write_value(stream, entry.field_4);
        write_value(stream, entry.field_8);
        for (int k = 0; k < 4; k++)
            write_value(stream, entry.field_c[k]);
        write_value(stream, entry.field_1c);
        write_value(stream, entry.field_20);
        write_value(stream, entry.field_24);
        write_value(stream, entry.field_28);
    }
    return 1;
}

// Arrays of plain records, read and written whole
class __declspec(novtable) Class_007309d0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a5d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a6a0(Class_0073d078 *stream);   // written to one

    void FUN_004741c0(int size, int grow, int release);     // Class_00730a58's

    Type_00473630 *field_4;             // the elements: four words each
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

int Class_007309d0::FUN_0046a5d0(Class_0073d078 *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Type_00473630 record;
        read(stream, record);
        int index = field_8;
        FUN_004741c0(index + 1, -1, 1);
        field_4[index] = record;
    }
    return 1;
}

int Class_007309d0::FUN_0046a6a0(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        stream->FUN_006f4990(&field_4[i], sizeof field_4[i]);
    return 1;
}

class __declspec(novtable) Class_00730990 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a900(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a9d0(Class_0073d078 *stream);   // written to one

    void FUN_0046ae60(int size, int grow, int release);     // Class_00733bc4's

    Type_0046ae60 *field_4;             // the elements: two words each
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

int Class_00730990::FUN_0046a900(Class_0073d078 *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Type_0046ae60 record;
        read(stream, record);
        int index = field_8;
        FUN_0046ae60(index + 1, -1, 1);
        field_4[index] = record;
    }
    return 1;
}

int Class_00730990::FUN_0046a9d0(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        write_value(stream, field_4[i]);
    return 1;
}

int Class_007309b0::FUN_0046aa50(Class_0073d078 *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Inline_006ffa90 edges;
        if (!edges.FUN_006ffa90(stream))
            stream->field_8 = 2;
        int index = field_8;
        FUN_0046afc0(index + 1, -1, 1);
        field_4[index] = edges;
    }
    return 1;
}

int Class_007309b0::FUN_0046ab30(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_006ffaf0(stream))
            stream->field_8 = 2;
    return 1;
}

void Class_007309b0::FUN_0046afc0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// The strings
class __declspec(novtable) Class_007309e0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a720(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a820(Class_0073d078 *stream);   // written to one

    void FUN_004095a0(int size, int grow, int release);     // MFC's SetSize

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

int Class_007309e0::FUN_0046a720(Class_0073d078 *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Type_006fe590 text;
        text.init();
        FUN_006ff0e0(stream, &text);
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        Type_006fe590 &slot = field_4[index];
        slot.release();
        slot.field_0 = text.field_0;
        ++text.field_0->field_0;
        text.release();
    }
    return 1;
}

// Each one's length and characters, without the 0 after them
int Class_007309e0::FUN_0046a820(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++) {
        const char *text = field_4[i].field_0->field_c;
        if (text) {
            int length = strlen(text);
            write_value(stream, length);
            if (length)
                stream->FUN_006f4990(text, length);
        } else {
            write_value(stream, 0);
        }
    }
    return 1;
}

void Class_00730a48::FUN_00474800(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
