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
        if (held.field_0 && dialog_flags & 0x400000                             \
            || (held.set(FUN_00667ca0(x, y)), held.field_0))                    \
            return held.field_0->call;                                          \
    }

int Dialog::LS_006365f0(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s26(x, y, keys))
    if (!message(WM_MBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= 0x800000;
        FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::LS_00636700(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s27(x, y, keys))
    if (!message(WM_MBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::LS_00636a10(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s30(x, y, keys))
    if (!message(0x211, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::LS_00636b10(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s31(x, y, keys))
    if (!message(WM_RBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::LS_00636c10(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s32(x, y, keys))
    if (!message(0x212, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::LS_00636d10(int x, int y, int keys)
{
    HAND_ON(LS_0067b000_s33(x, y, keys))
    if (!message(WM_MBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::LS_00636ee0(int x, int y, int turned, int keys)
{
    HAND_ON(LS_00479fa0(x, y, turned, keys))
    message(0x20a, turned, MAKELPARAM(x, y));           // WM_MOUSEWHEEL
    return 0;
}

int Control::LS_00637f00(int x, int y, int keys)
{
    return send(WM_MBUTTONDOWN, MAKELPARAM(x, y));
}

int Control::LS_00637f60(int x, int y, int keys)
{
    return send(WM_MBUTTONUP, MAKELPARAM(x, y));
}

int Control::LS_00638080(int x, int y, int keys)
{
    return send(0x211, MAKELPARAM(x, y));
}

int Control::LS_006380e0(int x, int y, int keys)
{
    return send(WM_RBUTTONDBLCLK, MAKELPARAM(x, y));
}

int Control::LS_00638140(int x, int y, int keys)
{
    return send(0x212, MAKELPARAM(x, y));
}

int Control::LS_006381a0(int x, int y, int keys)
{
    return send(WM_MBUTTONDBLCLK, MAKELPARAM(x, y));
}

// --- a text that takes the mouse ---------------------------------------------------------

Window *TextControl::LS_00638ad0(int x, int y)
{
    if (control_flags & 0x400000 && contains(x, y) && !(control_flags & 0x4000))
        return this;
    return 0;
}

int TextControl::LS_00638b10(int x, int y, int keys)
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

unsigned TextControl::LS_00638b30()
{
    if (control_flags & 0x800000)
        return (control_flags & 0x1000000 | 0x800000) >> 18 | set_as(control_flags);
    return control_flags >> 18 & 0x40 | set_as(control_flags);
}
