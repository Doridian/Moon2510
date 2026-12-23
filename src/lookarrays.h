// The arrays of looks, fonts, sounds and textures: their elements given back,
// and their SetSize (src/looks.cpp has it out of line, src/lookfiles.cpp
// inline).
#ifndef E2150_LOOKARRAYS_H
#define E2150_LOOKARRAYS_H

#include "array.h"
#include "looks.h"

// Set while the game keeps its fonts' files (0x65cf90): the arrays then don't
// own the fonts
extern "C" int DAT_00752418;

// --- the arrays' elements -------------------------------------------------------

__forceinline void destroy_elements(Class_0073c898 **elements, int count)
{
    while (--count >= 0)
        if (elements[count])
            elements[count]->FUN_0065c070(1);
}

__forceinline void destroy_elements(Class_0073c8ac **elements, int count)
{
    while (--count >= 0)
        if (elements[count])
            elements[count]->FUN_0065dc90(1);
}

__forceinline void destroy_elements(LineCharacters *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00438a10(0);
}

__forceinline void destroy_elements(Type_0065de70 **elements, int count)
{
    if (!DAT_00752418)
        for (int i = count - 1; i >= 0; i--)
            if (elements[i]) {
                Type_0065de70 *font = elements[i];
                font->field_52074.LS_0067dcf0();
                FUN_0071e2bc(font);
            }
}

__forceinline void destroy_elements(Sound **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->FUN_00676180();
}

__forceinline void destroy_elements(Class_0073ae70 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->FUN_005ed2c0();
}

// MFC's SetSize of the looks', fonts' and sounds' arrays: S is an element
// as MFC makes one
struct NoSlot {
    int field_0;
};

template <class A, class S>
static __forceinline void set_size(A *array, int new_size, int grow_by, int release, S *)
{
    if (grow_by != -1)
        array->field_10 = grow_by;
    if (new_size == 0 && release) {
        if (array->field_4) {
            destroy_elements(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
        return;
    }
    if (!array->field_4) {
        array->field_4 = (typename A::Element **)FUN_006f32e0(new_size * sizeof(S));
        construct_elements((S *)array->field_4, new_size);
        array->field_8 = array->field_c = new_size;
    } else if (new_size <= array->field_c) {
        if (new_size > array->field_8)
            construct_elements((S *)&array->field_4[array->field_8], new_size - array->field_8);
        else if (array->field_8 > new_size)
            destroy_elements(&array->field_4[new_size], array->field_8 - new_size);
        array->field_8 = new_size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->field_c + grow ? array->field_c + grow : new_size;
        S *data = (S *)FUN_006f32e0(new_room * sizeof(S));
        memcpy((void *)data, array->field_4, array->field_8 * sizeof(S));
        construct_elements(&data[array->field_8], new_size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = (typename A::Element **)data;
        array->field_8 = new_size;
        array->field_c = new_room;
    }
}

struct SoundSlot {
    SoundSlot() : field_0(0) {}

    Sound *field_0;
};

#endif
