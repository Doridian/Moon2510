// The arrays of the map's grid (Class_00733c70, src/array.h) and what's
// shared by the arrays of counted references: MFC's CArray, out of line.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "level.h"
#include "lists.h"

static __forceinline void destruct_elements(EmptySlot *elements, int count)
{
    for (; count--; elements++)
        let_go(elements->field_0);
}

// MFC's CArray<TYPE>::SetSize, out of line: the step it grows by set unless
// it's -1, and the elements given back when it's emptied only if asked
template <class A, class T>
static __forceinline void resize(A *array, T *&data, int size, int grow, int release)
{
    if (grow != -1)
        array->field_10 = grow;
    if (size == 0 && release) {
        if (data) {
            destruct_elements(data, array->field_8);
            FUN_0071e2bc(data);
            data = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!data) {
        data = (T *)FUN_006f32e0(size * sizeof(T));
        construct_elements(data, size);
        array->field_8 = array->field_c = size;
    } else if (size <= array->field_c) {
        if (size > array->field_8)
            construct_elements(&data[array->field_8], size - array->field_8);
        else if (array->field_8 > size)
            destruct_elements(&data[size], array->field_8 - size);
        array->field_8 = size;
    } else {
        int step = array->field_10;
        if (step == 0) {
            step = array->field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < array->field_c + step ? array->field_c + step : size;
        T *larger = (T *)FUN_006f32e0(room * sizeof(T));
        memcpy(larger, data, array->field_8 * sizeof(T));
        construct_elements(&larger[array->field_8], size - array->field_8);
        FUN_0071e2bc(data);
        data = larger;
        array->field_8 = size;
        array->field_c = room;
    }
}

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
