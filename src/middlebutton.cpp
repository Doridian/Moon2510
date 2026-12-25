// What Lost Souls' windows and controls do with the mouse's other buttons: the
// middle one, the double clicks of the right and the middle one, the presses
// told to the child with the focus, and the wheel. Each as its first game's
// siblings (src/windows.cpp, src/controls.cpp).
#include <windows.h>
#include "controls.h"

// Where a window stands, in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// The mouse handed on: to the child that keeps it or is at the point, unless
// the window slides
#define HAND_ON(call)                                                           \
    HeldSlot held;                                                              \
    if (!(dialog_flags & SLIDING)) {                                            \
        held.copy(focus);                                                       \
        if (held.window && dialog_flags & 0x400000                              \
            || (held.set(window_at(x, y)), held.window))                        \
            return held.window->call;                                           \
    }

int Dialog::own_middle_pressed(int x, int y, int keys)
{
    HAND_ON(middle_pressed(x, y, keys))
    if (!message(WM_MBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= 0x800000;
        set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_middle_released(int x, int y, int keys)
{
    HAND_ON(middle_released(x, y, keys))
    if (!message(WM_MBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_right_pressed_anywhere(int x, int y, int keys)
{
    HAND_ON(right_pressed_anywhere(x, y, keys))
    if (!message(0x211, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_right_double_clicked(int x, int y, int keys)
{
    HAND_ON(right_double_clicked(x, y, keys))
    if (!message(WM_RBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_middle_pressed_anywhere(int x, int y, int keys)
{
    HAND_ON(middle_pressed_anywhere(x, y, keys))
    if (!message(0x212, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_middle_double_clicked(int x, int y, int keys)
{
    HAND_ON(middle_double_clicked(x, y, keys))
    if (!message(WM_MBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_wheel_turned(int x, int y, int turned, int keys)
{
    HAND_ON(wheel_turned(x, y, turned, keys))
    message(0x20a, turned, MAKELPARAM(x, y));           // WM_MOUSEWHEEL
    return 0;
}

int Control::own_middle_pressed(int x, int y, int keys)
{
    return send(WM_MBUTTONDOWN, MAKELPARAM(x, y));
}

int Control::own_middle_released(int x, int y, int keys)
{
    return send(WM_MBUTTONUP, MAKELPARAM(x, y));
}

int Control::own_right_pressed_anywhere(int x, int y, int keys)
{
    return send(0x211, MAKELPARAM(x, y));
}

int Control::own_right_double_clicked(int x, int y, int keys)
{
    return send(WM_RBUTTONDBLCLK, MAKELPARAM(x, y));
}

int Control::own_middle_pressed_anywhere(int x, int y, int keys)
{
    return send(0x212, MAKELPARAM(x, y));
}

int Control::own_middle_double_clicked(int x, int y, int keys)
{
    return send(WM_MBUTTONDBLCLK, MAKELPARAM(x, y));
}

// --- a text that takes the mouse ---------------------------------------------------------

Window *TextControl::own_window_at(int x, int y)
{
    if (control_flags & 0x400000 && contains(x, y) && !(control_flags & 0x4000))
        return this;
    return 0;
}

int TextControl::own_mouse_moved(int x, int y, int keys)
{
    return control_flags & 0x400000 ? 0x10f : -1;
}

// As src/controls.cpp's
static __forceinline unsigned set_as(DWORD bits)
{
    unsigned as = 0;
    if (!(bits & 0x40000000))
        as = bits & 0x20000000 ? 8 : 4;
    if (bits & 0x10000000)
        as |= 2;
    else if (!(bits & 0x8000000))
        as |= 1;
    if (bits & 0x2000000)
        as |= 0x10;
    return as;
}

unsigned TextControl::own_text_flags()
{
    if (control_flags & 0x800000)
        return (control_flags & 0x1000000 | 0x800000) >> 18 | set_as(control_flags);
    return control_flags >> 18 & 0x40 | set_as(control_flags);
}
