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
#include "selectedtext.h"
#include "arraysizes.h"

#pragma inline_depth(255)

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

// The deleting destructor of an array's base (src/arrays.h)
#define ARRAY_BASE_DELETED(name, destructor)                                \
    name *name::destructor(unsigned flags)                                  \
    {                                                                       \
        return delete_array(this, &name::vftable, elements, flags);         \
    }

// An element that lets go of itself by its first slot
class OrderedVehicleElement {
public:
    virtual OrderedVehicleElement *deleting_destructor(unsigned flags);

    int field_4[0xc];
};

static __forceinline void destruct_elements(OrderedVehicleElement *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(ByteText *elements, int count)
{
    destruct_strings(elements, count);
}

static __forceinline void construct_elements(ByteText *elements, int count)
{
    construct_strings(elements, count);
}

ByteTextArrayBase *ByteTextArrayBase::base_deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

ARRAY_BASE_DELETED(MessageTimeArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(MoneyTransferArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(OrderedVehicleArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(WaitingVehicleArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(TransportArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(UnitListArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(CellArrayBase, deleting_destructor)
ARRAY_BASE_DELETED(MessageTimesBase, deleting_destructor)

RectangleArray *RectangleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &RectangleArray::vftable, elements, flags);
}

WaitingVehicleArray *WaitingVehicleArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &WaitingVehicleArrayBase::vftable, elements, flags);
}

UnitListArray *UnitListArray::construct()
{
    construct_array(this);
    return this;
}

// --- arrays that a row ordered from orbit is worked out in (src/orbitrow.cpp) --

extern "C" CommandArray g_row_commands;   // commands
extern "C" PositionArray g_row_tiles;     // tiles

void __cdecl destruct_row_commands()
{
    set_vftable(&g_row_commands, &CommandArrayBase::vftable);
    if (g_row_commands.elements) {
        Reference *gone = (Reference *)g_row_commands.elements;
        int count = g_row_commands.count;
        if (count)
            for (; count; count--, gone++)
                gone->destroy();
        deallocate(g_row_commands.elements);
        g_row_commands.elements = 0;
    }
    set_vftable(&g_row_commands, &ArrayRoot::vftable);
}

void __cdecl destruct_row_tiles()
{
    destruct_array(&g_row_tiles, &PositionArrayBase::vftable, g_row_tiles.elements);
}

// --- a reference made once and let go of when the game ends --------------------

extern "C" BYTE g_selected_object_gone;  // bit 0 once it's let go of

void __cdecl destruct_selected_object()
{
    if (!(g_selected_object_gone & 1)) {
        g_selected_object_gone |= 1;
        let_go(g_selected_object);
    }
}

void __cdecl make_selected_object()
{
    g_selected_object = 0;
    register_exit(destruct_selected_object);
}

// --- saved games ---------------------------------------------------------------

// The references' array written: each object by Stream::write_object
int ObjectArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        stream->write_object(((CountedObject **)elements)[i]);
    return 1;
}

// A list read: whether there is one, then its array
int SavedUnitListList::read(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        list = new_array((UnitListArray *)0);
        list->read(stream);
    }
    return 1;
}

int SavedVehicleList::read(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        list = new_array((VehicleArray *)0);
        list->read(stream);
    }
    return 1;
}

int OrderedVehicleArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_ordered_vehicle(stream, elements + i);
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
int ResearchQueue::read(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        ResearchQueueEntry entry;
        read_value(stream, entry.item_index);
        read_value(stream, entry.queue_state);
        read_value(stream, entry.paid);
        for (int k = 0; k < 4; k++)
            read_value(stream, entry.paid_by_part[k]);
        read_value(stream, entry.cost);
        read_value(stream, entry.time_left);
        read_value(stream, entry.whole_time);
        read_value(stream, entry.queue_number);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = entry;
    }
    return 1;
}

int ResearchQueue::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++) {
        const ResearchQueueEntry &entry = elements[i];
        write_value(stream, entry.item_index);
        write_value(stream, entry.queue_state);
        write_value(stream, entry.paid);
        for (int k = 0; k < 4; k++)
            write_value(stream, entry.paid_by_part[k]);
        write_value(stream, entry.cost);
        write_value(stream, entry.time_left);
        write_value(stream, entry.whole_time);
        write_value(stream, entry.queue_number);
    }
    return 1;
}

// Arrays of plain records, read and written whole
int IdArray::read(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        GUID record;
        read_value(stream, record);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = record;
    }
    return 1;
}

int IdArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_bytes(stream, &elements[i], sizeof elements[i]);
    return 1;
}

int FileValueArray::read(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    begin(this, grow);
    for (int i = 0; i < size; i++) {
        MessageTime record;
        read_value(stream, record);
        const MessageTime added = record;
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = added;
    }
    return 1;
}

int FileValueArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

int SavedRectangleArray::read(Stream *stream)
{
    int size = 0;
    read_sizes(stream, this, size);
    for (int i = 0; i < size; i++) {
        EmptyRect edges;
        if (!edges.read(stream))
            stream->status = 2;
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = edges;
    }
    return 1;
}

int SavedRectangleArray::write(Stream *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = 2;
    return 1;
}

void SavedRectangleArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

int ByteTextArrayInUse::read(Stream *stream)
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
int ByteTextArrayInUse::write(Stream *stream)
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

void ResearchQueue::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// The string arrays' destructor and SetSize, which they all share
void ByteTextArray::destruct_called()
{
    ByteTextList *strings = (ByteTextList *)this;
    set_vftable(strings, &ByteTextList::vftable);
    if (strings->elements) {
        destruct_strings(strings->elements, strings->count);
        deallocate(strings->elements);
        strings->elements = 0;
    }
    set_vftable(strings, &ArrayRoot::vftable);
}

void ByteTextArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// An array of words: let go of, and read
NumberArray *NumberArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &NumberArrayBase::vftable, elements, flags);
}

int NumberArray::read(Stream *stream)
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
