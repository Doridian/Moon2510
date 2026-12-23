// What the windows' and the controls' code has inline (src/windows.cpp,
// src/controls.cpp, src/widgets.cpp): slots that hold a window, constructors
// and destructors, and the bits of a dialog's resource.
#ifndef E2150_CONTROLS_H
#define E2150_CONTROLS_H

#include <stdlib.h>
#include "array.h"
#include "widgets.h"

// The null windows' slots are cleared with
static Class_0073c8d0 *const DAT_0073b1b8 = 0;

__forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

__forceinline int is_in(const RECT &rect, const POINT *point)
{
    return PtInRect(&rect, *point);
}

__forceinline int width(const RECT &rect)
{
    return rect.right - rect.left;
}

__forceinline int height(const RECT &rect)
{
    return rect.bottom - rect.top;
}

template <class T>
__forceinline void let_go_window(T *&slot)
{
    if (slot)
        slot->give_up();
}

// Set to a new one, whose reference it takes over
template <class T, class U>
__forceinline void take(T *&slot, U *window)
{
    let_go_window(slot);
    slot = window;
}

template <class T>
__forceinline void clear_slot(T *&slot)
{
    Class_0073c8d0 *none = 0;
    let_go_window(slot);
    slot = (T *)none;
}

// What 0x62f720 and the controls made of others hand on of their own bits:
// 10: whether it's in pixels; field_40's bits
__forceinline unsigned in_pixels(unsigned flags)
{
    unsigned where = 0;
    if (flags & 0x80000000)
        where = 0x10;
    return where;
}

__forceinline unsigned bits(unsigned flags)
{
    unsigned bits = 0;
    if (!(flags & 0x10000000))
        bits = 0x4000;
    if (flags & 0x8000000)
        bits |= 1;
    if (flags & 0x20000)
        bits |= 0x80000000;
    return bits;
}

// A part of a control's made
template <class T>
__forceinline T *new_part()
{
    T *part = (T *)FUN_006f32e0(sizeof(T));
    if (part) {
        part->FUN_0065efc0();
        part->field_58 = 0;
        set_vftable(part, &T::vftable);
        return part;
    }
    return 0;
}

// A control's tip closed, if it's open, and let go of
__forceinline void drop_tip(Class_0073badc *control)
{
    if (control->field_5c) {
        if (control->field_5c->FUN_00546c50_s3())
            control->field_5c->FUN_0063aa60();
        clear_slot(control->field_5c);
    }
}

// Class_0073badc's constructor, and the destructors', inline
__forceinline void construct_control(Class_0073badc *control)
{
    control->FUN_0065efc0();
    control->field_58 = 0;
    control->field_5c = 0;
    control->field_64 = 0;
}

__forceinline void destroy_control(Class_0073badc *control)
{
    set_vftable(control, &Class_0073badc::vftable);
    drop_tip(control);
    let_go_window(control->field_5c);
    control->FUN_0065f090();
}

template <class A>
__forceinline void construct_window_array(A *array)
{
    set_vftable(array, &A::vftable);
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
}

// The destructor of an array of windows, inline
template <class A>
__forceinline void destroy_windows(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        typename A::Element **element = array->field_4;
        for (int count = array->field_8; count; count--, element++)
            if (*element)
                ((Class_0073d168 *)*element)->FUN_00462c20();
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

// The sound a state has played
__forceinline void Class_0073c898::play(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int sound = found.field_0->field_8.field_4 ? found.field_0->field_8.field_4[1] : -1;
    if (sound < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return;
    }
    Type_006756a0 *made = DAT_00a3d31c[sound];
    if (found.field_0)
        found.field_0->FUN_00462c20();
    if (made)
        FUN_006756a0(made);
}

// The same, the state let go another way once its sound is found
__forceinline void Class_0073c898::play_called(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int sound = found.field_0->field_8.field_4 ? found.field_0->field_8.field_4[1] : -1;
    if (sound < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return;
    }
    Type_006756a0 *made = DAT_00a3d31c[sound];
    found.FUN_006cde90();
    if (made)
        FUN_006756a0(made);
}

__forceinline void Class_0073c898::play_let_go(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int sound = found.field_0->field_8.field_4 ? found.field_0->field_8.field_4[1] : -1;
    if (sound < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return;
    }
    Type_006756a0 *made = DAT_00a3d31c[sound];
    found.let_go();
    if (made)
        FUN_006756a0(made);
}

// How far the mouse has moved from a point: the longer way and half the other
static __forceinline int distance(int x, int y)
{
    int across = abs(x);
    int down = abs(y);
    return across < down ? across / 2 + down : down / 2 + across;
}

// A page shown and the one before it hidden, inline
__forceinline int Class_0073b520::show(int index)
{
    int before = field_90;
    field_90 = index;
    if (before != -1) {
        field_7c.field_4[before]->FUN_0065f2c0();
        field_68.field_4[before]->FUN_00629520(0);
    }
    field_7c.field_4[field_90]->FUN_0065f2c0();
    field_68.field_4[field_90]->FUN_00629520(1);
    return before;
}

#endif
