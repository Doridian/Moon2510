// The arrays of looks, fonts, sounds and textures: their elements given back,
// and their SetSize (src/looks.cpp has it out of line, src/lookfiles.cpp
// inline).
#ifndef E2150_LOOKARRAYS_H
#define E2150_LOOKARRAYS_H

#include "array.h"
#include "looks.h"

// --- the arrays' elements -------------------------------------------------------

__forceinline void destroy_elements(Look **elements, int count)
{
    while (--count >= 0)
        if (elements[count])
            elements[count]->deleting_destructor(1);
}

__forceinline void destroy_elements(ScreenPicture **elements, int count)
{
    while (--count >= 0)
        if (elements[count])
            elements[count]->deleting_destructor(1);
}

__forceinline void destroy_elements(LineCharacters *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

__forceinline void destroy_elements(GameFont **elements, int count)
{
    for (int i = count - 1; i >= 0; i--)
        if (elements[i]) {
            GameFont *font = elements[i];
            font->textures.destruct_textures();
            deallocate(font);
        }
}

__forceinline void destroy_elements(Sound **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->release_reference();
}

__forceinline void destroy_elements(Texture **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->release_reference();
}

// MFC's SetSize of the looks', fonts' and sounds' arrays: S is an element
// as MFC makes one
struct NoSlot {
    void *field_0;
};

template <class A, class S>
static __forceinline void set_size(A *array, int new_size, int grow_by, int release, S *)
{
    if (grow_by != -1)
        array->grow_by = grow_by;
    if (new_size == 0 && release) {
        if (array->elements) {
            destroy_elements(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
        return;
    }
    if (!array->elements) {
        array->elements = (typename A::Element **)allocate_cleared(new_size * sizeof(S));
        construct_elements((S *)array->elements, new_size);
        array->count = array->room = new_size;
    } else if (new_size <= array->room) {
        if (new_size > array->count)
            construct_elements((S *)&array->elements[array->count], new_size - array->count);
        else if (array->count > new_size)
            destroy_elements(&array->elements[new_size], array->count - new_size);
        array->count = new_size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->room + grow ? array->room + grow : new_size;
        S *data = (S *)allocate_cleared(new_room * sizeof(S));
        memcpy((void *)data, array->elements, array->count * sizeof(S));
        construct_elements(&data[array->count], new_size - array->count);
        deallocate(array->elements);
        array->elements = (typename A::Element **)data;
        array->count = new_size;
        array->room = new_room;
    }
}

struct SoundSlot {
    SoundSlot() : field_0(0) {}

    Sound *field_0;
};

#endif
