// The arrays of the map's grid (Class_00733c70, src/array.h) and what's
// shared by the arrays of counted references: MFC's CArray, out of line.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "level.h"
#include "params.h"
#include "resize.h"

Class_00733c70 *Class_00733c70::FUN_0056cbb0()
{
    return construct();
}

// Whether a number is below another (0x55ba10 stores it in DAT_0078a03c)
extern "C" int __stdcall FUN_0056cbd0(const unsigned *a, unsigned b)
{
    return *a < b;
}

// An element of a cell's array let go of; the array goes with its last one
void Type_00455890::FUN_0056cbf0(int index)
{
    Class_0072bcd4 *array = field_0;
    int move = array->field_8 - (index + 1);
    destruct_elements((EmptySlot *)&array->field_4[index], 1);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
    if (field_0->field_8 == 0) {
        if (field_0) {
            field_0->FUN_00416340(1);
            field_0 = 0;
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

int Class_0073a978::FUN_0056c600(Class_0073d078 *stream)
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

int Class_0073a978::FUN_0056c770(Class_0073d078 *stream)
{
    write_value(stream, field_c);
    if (field_c != 0)
        for (unsigned i = 0; i < field_8; i++)
            for (Entry *entry = field_4[i]; entry; entry = entry->field_0) {
                write_value(stream, entry->field_8);
                write_value(stream, entry->field_c);
            }
    return 1;
}

int Class_0073a968::FUN_0056c800(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_00568470 made;
        FUN_00476ea0(stream, &made.field_0);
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

int Class_0073a968::FUN_0056c950(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        const Type_00568470 &made = field_4[i];
        FUN_00476f40(stream, made.field_0);
        write_value(stream, made.field_4);
        write_value(stream, made.field_8);
        write_value(stream, made.field_c);
        write_value(stream, made.field_10);
        write_value(stream, made.field_14);
        write_value(stream, made.field_18);
    }
    return 1;
}

int Class_0073a9b8::FUN_0056ca70(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WORD value;
        read_value(stream, value);
        int index = field_8;
        FUN_00525b90(index + 1, -1, 1);
        field_4[index] = value;
    }
    return 1;
}

int Class_0073a9b8::FUN_0056cb30(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++)
        write_value(stream, field_4[i]);
    return 1;
}

void Class_0073a968::FUN_0056cce0(int size, int grow, int release)
{
    resize(this, field_4, size, grow, release);
}

void Class_0072bcd4::FUN_0056cee0(int size, int grow, int release)
{
    resize(this, *(EmptySlot **)&field_4, size, grow, release);
}

extern "C" void __stdcall FUN_0056d130(Class_0072bcd4 **slot)
{
    if (*slot) {
        (*slot)->FUN_00416340(1);
        *slot = 0;
    }
}

Class_0073a910 *Class_0073a910::FUN_0056d150(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073a978 *Class_0073a978::FUN_0056d1e0(unsigned flags)
{
    destruct_map(this, &Class_0073a988::vftable, (Entry *)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073a968 *Class_0073a968::FUN_0056d260(unsigned flags)
{
    destruct_array(this, &Class_0073a998::vftable, field_4);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073a958 *Class_0073a958::FUN_0056d2a0(unsigned flags)
{
    destruct_array(this, &Class_0073a9a8::vftable, (EmptySlot *)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073a920 *Class_0073a920::FUN_0056d330(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A cell read: whether it has an array, then that
int Type_0056d370::FUN_0056d370(Class_0073d078 *stream)
{
    char some;
    read_value(stream, some);
    if (some) {
        field_0 = new_array((Class_00733c70 *)0);
        field_0->FUN_004159c0(stream);
    }
    return 1;
}

Class_0073a910::Entry *Class_0073a910::FUN_0056d3e0()
{
    if (!field_10) {
        Type_006ffe20 *block = FUN_006ffe20(&field_14, field_18, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    entry->field_8 = 0;
    entry->field_c = 0;
    return entry;
}

Class_0073a978::Entry *Class_0073a978::FUN_0056d440()
{
    if (!field_10) {
        Type_006ffe20 *block = FUN_006ffe20(&field_14, field_18, sizeof(Entry));
        Entry *entry = (Entry *)(block + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    entry->field_8 = 0;
    entry->field_c = 0;
    return entry;
}
