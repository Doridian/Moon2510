// The arrays of the map's grid (CellArray, src/array.h) and what's
// shared by the arrays of counted references: MFC's CArray, out of line.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "level.h"
#include "params.h"
#include "resize.h"

CellArray *CellArray::construct_called()
{
    return construct();
}

// Whether a number is below another: the order an array of numbers is sorted in
extern "C" int __stdcall FUN_0056cbd0(const unsigned *a, unsigned b)
{
    return *a < b;
}

// An element of a cell's array let go of; the array goes with its last one
void ListSlot::let_go_at(int index)
{
    ObjectArray *array = this->array;
    int move = array->count - (index + 1);
    destruct_elements((EmptySlot *)&array->elements[index], 1);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
    if (this->array->count == 0) {
        if (this->array) {
            this->array->deleting_destructor(1);
            this->array = 0;
        }
    }
}

PointTable *PointTable::FUN_0056ccb0(int block)
{
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks = 0;
    set_vftable(this, &Class_0073a988::vftable);
    bucket_count = 17;
    block_entries = block;
    return this;
}

int PointTable::FUN_0056c600(Stream *stream)
{
    int count;
    read_value(stream, count);
    for (; count; count--) {
        unsigned key, value;
        read_value(stream, key);
        read_value(stream, value);
        at(key) = value;
    }
    return 1;
}

int PointTable::FUN_0056c770(Stream *stream)
{
    write_value(stream, count);
    if (count != 0)
        for (unsigned i = 0; i < bucket_count; i++)
            for (Entry *entry = buckets[i]; entry; entry = entry->next) {
                write_value(stream, entry->key);
                write_value(stream, entry->value);
            }
    return 1;
}

int Class_0073a968::FUN_0056c800(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        DelayedObject made;
        read_entry_id(stream, &made.entry_id);
        read_value(stream, made.field_4);
        read_value(stream, made.field_8);
        read_value(stream, made.field_c);
        read_value(stream, made.field_10);
        read_value(stream, made.field_14);
        read_value(stream, made.ticks_left);
        add(made);
    }
    return 1;
}

int Class_0073a968::FUN_0056c950(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const DelayedObject &made = elements[i];
        write_entry_id(stream, made.entry_id);
        write_value(stream, made.field_4);
        write_value(stream, made.field_8);
        write_value(stream, made.field_c);
        write_value(stream, made.field_10);
        write_value(stream, made.field_14);
        write_value(stream, made.ticks_left);
    }
    return 1;
}

int ShortArray::FUN_0056ca70(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WORD value;
        read_value(stream, value);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index] = value;
    }
    return 1;
}

int ShortArray::FUN_0056cb30(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

void Class_0073a968::set_size(int size, int grow, int release)
{
    resize(this, elements, size, grow, release);
}

void ObjectArray::set_size(int size, int grow, int release)
{
    resize(this, *(EmptySlot **)&elements, size, grow, release);
}

extern "C" void __stdcall delete_object_array(ObjectArray **slot)
{
    if (*slot) {
        (*slot)->deleting_destructor(1);
        *slot = 0;
    }
}

TileTable *TileTable::deleting_destructor(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

PointTable *PointTable::deleting_destructor(unsigned flags)
{
    destruct_map(this, &Class_0073a988::vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073a968 *Class_0073a968::deleting_destructor(unsigned flags)
{
    destruct_array(this, &Class_0073a998::vftable, elements);
    if (flags & 1)
        deallocate(this);
    return this;
}

LevelObjectArray *LevelObjectArray::deleting_destructor(unsigned flags)
{
    destruct_array(this, &Class_0073a9a8::vftable, (EmptySlot *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

PixelPointerArray *PixelPointerArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// A cell read: whether it has an array, then that
int Type_0056d370::FUN_0056d370(Stream *stream)
{
    char some;
    read_value(stream, some);
    if (some) {
        field_0 = new_array((CellArray *)0);
        field_0->read(stream);
    }
    return 1;
}

TileTable::Entry *TileTable::FUN_0056d3e0()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_size, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    entry->key = 0;
    entry->numbers = 0;
    return entry;
}

PointTable::Entry *PointTable::FUN_0056d440()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_entries, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += block_entries - 1;
        for (int i = block_entries - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    entry->key = 0;
    entry->value = 0;
    return entry;
}
