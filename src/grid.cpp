// The arrays of the map's grid (CellArray, src/array.h) and what's
// shared by the arrays of counted references: MFC's CArray, out of line.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "level.h"
#include "params.h"
#include "resize.h"

CellArray *CellArray::FUN_0056cbb0()
{
    return construct();
}

// Whether a number is below another (0x55ba10 stores it in DAT_0078a03c)
extern "C" int __stdcall FUN_0056cbd0(const unsigned *a, unsigned b)
{
    return *a < b;
}

// An element of a cell's array let go of; the array goes with its last one
void ListSlot::FUN_0056cbf0(int index)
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

Class_0073a978 *Class_0073a978::FUN_0056ccb0(int block)
{
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    set_vftable(this, &Class_0073a988::vftable);
    field_8 = 17;
    field_18 = block;
    return this;
}

int Class_0073a978::FUN_0056c600(Stream *stream)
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

int Class_0073a978::FUN_0056c770(Stream *stream)
{
    write_value(stream, field_c);
    if (field_c != 0)
        for (unsigned i = 0; i < field_8; i++)
            for (Entry *entry = field_4[i]; entry; entry = entry->next) {
                write_value(stream, entry->field_8);
                write_value(stream, entry->field_c);
            }
    return 1;
}

int Class_0073a968::FUN_0056c800(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_00568470 made;
        read_entry_id(stream, &made.field_0);
        read_value(stream, made.field_4);
        read_value(stream, made.field_8);
        read_value(stream, made.field_c);
        read_value(stream, made.field_10);
        read_value(stream, made.field_14);
        read_value(stream, made.field_18);
        add(made);
    }
    return 1;
}

int Class_0073a968::FUN_0056c950(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const Type_00568470 &made = elements[i];
        write_entry_id(stream, made.field_0);
        write_value(stream, made.field_4);
        write_value(stream, made.field_8);
        write_value(stream, made.field_c);
        write_value(stream, made.field_10);
        write_value(stream, made.field_14);
        write_value(stream, made.field_18);
    }
    return 1;
}

int Class_0073a9b8::FUN_0056ca70(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WORD value;
        read_value(stream, value);
        int index = this->count;
        FUN_00525b90(index + 1, -1, 1);
        elements[index] = value;
    }
    return 1;
}

int Class_0073a9b8::FUN_0056cb30(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++)
        write_value(stream, elements[i]);
    return 1;
}

void Class_0073a968::FUN_0056cce0(int size, int grow, int release)
{
    resize(this, elements, size, grow, release);
}

void ObjectArray::FUN_0056cee0(int size, int grow, int release)
{
    resize(this, *(EmptySlot **)&elements, size, grow, release);
}

extern "C" void __stdcall FUN_0056d130(ObjectArray **slot)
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

Class_0073a978 *Class_0073a978::deleting_destructor(unsigned flags)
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

Class_0073a958 *Class_0073a958::deleting_destructor(unsigned flags)
{
    destruct_array(this, &Class_0073a9a8::vftable, (EmptySlot *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073a920 *Class_0073a920::deleting_destructor(unsigned flags)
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
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

TileTable::Entry *TileTable::FUN_0056d3e0()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->next = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->next;
    field_c++;
    entry->key = 0;
    entry->field_c = 0;
    return entry;
}

Class_0073a978::Entry *Class_0073a978::FUN_0056d440()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->next = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->next;
    field_c++;
    entry->field_8 = 0;
    entry->field_c = 0;
    return entry;
}
