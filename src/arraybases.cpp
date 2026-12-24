// More of the game's arrays (src/array.h, src/part.h): the bases they're
// left as while they're let go of, whose deleting destructors these are, the
// ones made once and let go of when the game ends, and how some are saved.
#include <windows.h>
#include <string.h>
#include "building.h"
#include "arrays.h"
#include "unit.h"
#include "collection.h"
#include "research.h"
#include "string.h"

#pragma inline_depth(255)

extern "C" void __stdcall destruct_strings(ByteText *elements, int count); // strings let go of
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// The deleting destructor of an array's base (src/arrays.h)
#define ARRAY_BASE_DELETED(name, destructor)                                \
    name *name::destructor(unsigned flags)                                  \
    {                                                                       \
        return delete_array(this, &name::vftable, elements, flags);         \
    }

// An element that lets go of itself by its first slot
class Type_00474ad0 {
public:
    virtual Type_00474ad0 *FUN_0046b4e0(unsigned flags);

    int field_4[0xc];
};

static __forceinline void destruct_elements(Type_00474ad0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0046b4e0(0);
}

static __forceinline void destruct_elements(ByteText *elements, int count)
{
    destruct_strings(elements, count);
}

static __forceinline void construct_elements(ByteText *elements, int count)
{
    construct_strings(elements, count);
}

Class_00730a00 *Class_00730a00::FUN_0046b1a0(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

ARRAY_BASE_DELETED(Class_007309a0, FUN_0046b1f0)
ARRAY_BASE_DELETED(Class_00730a78, FUN_00474a90)
ARRAY_BASE_DELETED(Class_00730a88, FUN_00474ad0)
ARRAY_BASE_DELETED(Class_00730ac8, FUN_00474b40)
ARRAY_BASE_DELETED(Class_00730ad8, FUN_00474bd0)
ARRAY_BASE_DELETED(Class_00733c90, FUN_004d27a0)
ARRAY_BASE_DELETED(Class_00733c80, FUN_004d2960)
ARRAY_BASE_DELETED(Class_00733bd4, FUN_004d2830)

Class_007309c0 *Class_007309c0::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_007309c0::vftable, elements, flags);
}

Class_00730ab8 *Class_00730ab8::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00730ac8::vftable, elements, flags);
}

UnitListArray *UnitListArray::construct()
{
    construct_array(this);
    return this;
}

// --- arrays 0x471870 keeps between its calls ---------------------------------

extern "C" CommandArray DAT_00767b40;     // commands
extern "C" PositionArray DAT_00767b58;    // tiles

void __cdecl FUN_00471fb0()
{
    set_vftable(&DAT_00767b40, &Class_0072bcb8::vftable);
    if (DAT_00767b40.elements) {
        Reference *gone = (Reference *)DAT_00767b40.elements;
        int count = DAT_00767b40.count;
        if (count)
            for (; count; count--, gone++)
                gone->destroy();
        deallocate(DAT_00767b40.elements);
        DAT_00767b40.elements = 0;
    }
    set_vftable(&DAT_00767b40, &ArrayRoot::vftable);
}

void __cdecl FUN_00472030()
{
    destruct_array(&DAT_00767b58, &Class_0072cd20::vftable, DAT_00767b58.elements);
}

// --- a reference made once and let go of when the game ends --------------------

extern "C" CountedObject *g_selected_object;
extern "C" BYTE DAT_00781410;           // bit 0 once it's let go of

void __cdecl FUN_004d2fb0()
{
    if (!(DAT_00781410 & 1)) {
        DAT_00781410 |= 1;
        let_go(g_selected_object);
    }
}

void __cdecl FUN_004d2f90()
{
    g_selected_object = 0;
    FUN_0071e4c5(FUN_004d2fb0);
}

// --- saved games ---------------------------------------------------------------

template <class A>
static __forceinline void write_sizes(Stream *stream, A *array)
{
    int size = array->count;
    stream->write(&size, sizeof size);
    write_value(stream, array->grow_by);
}

// The references' array written: each object by 0x6ef0b0
int ObjectArray::FUN_00474150(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        stream->write_object(((CountedObject **)elements)[i]);
    return 1;
}

// A list read: whether there is one, then its array
int Type_004d29f0::FUN_004d29f0(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        field_0 = new_array((UnitListArray *)0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

int Type_004d2a60::FUN_004d2a60(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        field_0 = new_array((VehicleArray *)0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

int Class_00730a68::FUN_00473d40(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        FUN_0046b730(stream, elements + i);
    return 1;
}

// What the sizes read change: the step, and the elements there let go of
template <class A>
static __forceinline void begin(A *array, int grow)
{
    if (grow != -1)
        array->grow_by = grow;
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    array->count = array->room = 0;
}

template <class A>
static __forceinline void read_sizes(Stream *stream, A *array, int &size)
{
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    begin(array, grow);
}

// A player's research queue
int ResearchQueue::FUN_00473dc0(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        ResearchQueueEntry entry;
        read_value(stream, entry.field_0);
        read_value(stream, entry.field_4);
        read_value(stream, entry.field_8);
        for (int k = 0; k < 4; k++)
            read_value(stream, entry.field_c[k]);
        read_value(stream, entry.field_1c);
        read_value(stream, entry.field_20);
        read_value(stream, entry.field_24);
        read_value(stream, entry.field_28);
        int index = count;
        FUN_00474800(index + 1, -1, 1);
        elements[index] = entry;
    }
    return 1;
}

int ResearchQueue::FUN_00473f60(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const ResearchQueueEntry &entry = elements[i];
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
int IdArray::FUN_0046a5d0(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        GUID record;
        read_value(stream, record);
        int index = count;
        FUN_004741c0(index + 1, -1, 1);
        elements[index] = record;
    }
    return 1;
}

int IdArray::FUN_0046a6a0(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_bytes(stream, &elements[i], sizeof elements[i]);
    return 1;
}

int Class_00730990::FUN_0046a900(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    begin(this, grow);
    for (int i = 0; i < size; i++) {
        Type_0046ae60 record;
        read_value(stream, record);
        const Type_0046ae60 added = record;
        int index = count;
        FUN_0046ae60(index + 1, -1, 1);
        elements[index] = added;
    }
    return 1;
}

int Class_00730990::FUN_0046a9d0(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

int Class_007309b0::FUN_0046aa50(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        Inline_006ffa90 edges;
        if (!edges.read(stream))
            stream->status = 2;
        int index = count;
        FUN_0046afc0(index + 1, -1, 1);
        elements[index] = edges;
    }
    return 1;
}

int Class_007309b0::FUN_0046ab30(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = 2;
    return 1;
}

void Class_007309b0::FUN_0046afc0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

int Class_007309e0::FUN_0046a720(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        ByteText text;
        text.init();
        read_string(stream, &text);
        int index = count;
        set_size(index + 1, -1, 1);
        ByteText &slot = elements[index];
        slot.release();
        slot.buffer = text.buffer;
        ++text.buffer->references;
        text.release();
    }
    return 1;
}

// Each one's length and characters, without the 0 after them
int Class_007309e0::FUN_0046a820(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const char *text = elements[i].buffer->text;
        if (text) {
            int length = strlen(text);
            write_word(stream, length);
            if (length)
                stream->write(text, length);
        } else {
            write_word(stream, 0);
        }
    }
    return 1;
}

void ResearchQueue::FUN_00474800(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// The string arrays' destructor and SetSize, which they all share
void ByteTextArray::FUN_00409700()
{
    Class_0072b690 *strings = (Class_0072b690 *)this;
    set_vftable(strings, &Class_0072b690::vftable);
    if (strings->elements) {
        destruct_strings(strings->elements, strings->count);
        deallocate(strings->elements);
        strings->elements = 0;
    }
    set_vftable(strings, &ArrayRoot::vftable);
}

void ByteTextArray::FUN_004095a0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// An array of words: let go of, and read
NumberArray *NumberArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_0072b6b0::vftable, elements, flags);
}

int NumberArray::FUN_00409470(Stream *stream)
{
    int count = 0;
    int grow = 0;
    stream->read(&count, sizeof count);
    stream->read(&grow, sizeof grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    room = 0;
    this->count = 0;
    for (int i = 0; i < count; i++) {
        int number;
        stream->read(&number, sizeof number);
        add_sized(number);
    }
    return 1;
}
