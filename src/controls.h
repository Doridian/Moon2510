// What the windows' and the controls' code has inline (src/windows.cpp,
// src/controls.cpp, src/widgets.cpp): slots that hold a window, constructors
// and destructors, and the bits of a dialog's resource.
#ifndef E2150_CONTROLS_H
#define E2150_CONTROLS_H

#include <stdlib.h>
#include "array.h"
#include "widgets.h"

// The null windows' slots are cleared with
static Window *const DAT_0073b1b8 = 0;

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
    Window *none = 0;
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
    T *part = (T *)allocate_cleared(sizeof(T));
    if (part) {
        part->construct();
        part->field_58 = 0;
        set_vftable(part, &T::vftable);
        return part;
    }
    return 0;
}

// A control's tip closed, if it's open, and let go of
__forceinline void drop_tip(Control *control)
{
    if (control->field_5c) {
        if (control->field_5c->FUN_00546c50_s3())
            control->field_5c->FUN_0063aa60();
        clear_slot(control->field_5c);
    }
}

// Control's constructor, and the destructors', inline
__forceinline void construct_control(Control *control)
{
    control->Window::construct();
    control->field_58 = 0;
    control->field_5c = 0;
    control->control_flags = 0;
}

__forceinline void destroy_control(Control *control)
{
    set_vftable(control, &Control::vftable);
    drop_tip(control);
    let_go_window(control->field_5c);
    control->Window::destruct();
}

template <class A>
__forceinline void construct_window_array(A *array)
{
    set_vftable(array, &A::vftable);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

// The destructor of an array of windows, inline
template <class A>
__forceinline void destroy_windows(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        typename A::Element **element = array->elements;
        for (int count = array->count; count; count--, element++)
            if (*element)
                ((Counted *)*element)->release_reference();
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// The sound a state has played
__forceinline void Look::play(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int sound = found.held->values.field_4 ? found.held->values.field_4[1] : -1;
    if (sound < 0) {
        if (found.held)
            found.held->release_reference();
        return;
    }
    Sound *made = DAT_00a3d31c[sound];
    if (found.held)
        found.held->release_reference();
    if (made)
        FUN_006756a0(made);
}

// The same, the state let go another way once its sound is found
__forceinline void Look::play_called(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int sound = found.held->values.field_4 ? found.held->values.field_4[1] : -1;
    if (sound < 0) {
        if (found.held)
            found.held->release_reference();
        return;
    }
    Sound *made = DAT_00a3d31c[sound];
    found.FUN_006cde90();
    if (made)
        FUN_006756a0(made);
}

__forceinline void Look::play_let_go(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int sound = found.held->values.field_4 ? found.held->values.field_4[1] : -1;
    if (sound < 0) {
        if (found.held)
            found.held->release_reference();
        return;
    }
    Sound *made = DAT_00a3d31c[sound];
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
__forceinline int TabControl::show(int index)
{
    int before = page_index;
    page_index = index;
    if (before != -1) {
        labels.elements[before]->update();
        pages.elements[before]->set_shown(0);
    }
    labels.elements[page_index]->update();
    pages.elements[page_index]->set_shown(1);
    return before;
}

#endif
