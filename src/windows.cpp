// The windows that hold controls (Class_0073b1bc, src/window.h): made, shown,
// slid in and out, and told of the mouse and the keys, which they hand to the
// child with the focus, to the one at the point or to their procedure.
#include <windows.h>
#include <ctype.h>
#include "controls.h"
#include "globals.h"
#include "views.h"

extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00668980(Class_0073c8d0 *window);      // taken off the screen
extern "C" void __stdcall FUN_006681b0(Class_0073b1bc *window, int a);  // the window with the keys
extern "C" void FUN_00651fe0();
extern "C" void __stdcall FUN_00652cd0(int hide);
extern "C" void __stdcall FUN_00652db0(int pause);
extern "C" int FUN_0040b030();          // whether the game stands still
extern "C" int DAT_00745420;            // the game's kind: 4 and more in the main menu

// The windows shown, the last the topmost
extern "C" Class_0073b254 DAT_00a3d2b0;
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;

// Where it stands, in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// --- made --------------------------------------------------------------------------------

__forceinline void Class_0073b1bc::construct_window()
{
    FUN_0065efc0();
    field_58.field_0 = 0;
    field_58.init();
    field_5c = 0;
    field_60 = 0;
    field_6c = 0;
    field_74 = 0;
    construct_window_array(&field_78);
    field_8c = 0;
}

Class_0073b1bc *Class_0073b1bc::FUN_00626d60()
{
    construct_window();
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b1bc *Class_0073b1bc::FUN_00626db0(const char *name, Class_0073c898 *look)
{
    construct_window();
    set_vftable(this, &vftable);
    FUN_00627070((int)name, look);
    return this;
}

Class_0073b1bc *Class_0073b1bc::FUN_00626e10(unsigned style, const RECT *rect,
                                             Class_0073c898 *look)
{
    construct_window();
    set_vftable(this, &vftable);
    FUN_00626f20(style, rect, look);
    return this;
}

void Class_0073b1bc::FUN_00626e70()
{
    set_vftable(this, &vftable);
    if (field_8c)
        field_8c->LS_0066c210();
    let_go_window(field_8c);
    destroy_windows(&field_78);
    let_go_window(field_74);
    field_58.release();
    field_58.field_0 = 0;
    FUN_0065f090();
}

int Class_0073b1bc::FUN_00626f10()
{
    field_6c &= ~0x8000;
    return 1;
}

int Class_0073b1bc::FUN_00626f20(unsigned style, const RECT *rect, Class_0073c898 *look)
{
    RECT place = { 0, 0, 0, 0 };
    if (field_5c || field_78.field_8)
        return 0;
    if (!look)
        look = DAT_00a3d2ec[0];
    place = FUN_00628840(rect, look, style);
    if (!Class_0073c8d0::FUN_0065f100(&place, look))
        return 0;
    field_5c = style;
    field_6c |= (style & 0x100 && look->values(0, 3) ? 0x40000 : 0) | 0xc000;
    if (field_5c & 0x10000000) {
        field_5c &= ~0x10000000;
        if (field_6c & 0x40000)
            FUN_00629d30(field_20.left, field_20.top, -1);
        FUN_00629520(5);
    }
    take(field_8c, LS_0066c0f0(this));
    return 1;
}

// A size placed on the screen (src/views.cpp)
extern "C" RECT __stdcall FUN_006547e0(const SIZE *size, int screen);

RECT Class_0073b1bc::FUN_00628840(const RECT *rect, Class_0073c898 *look, unsigned style)
{
    RECT place = *rect;
    if (style & 0x10000) {
        place.left = 0;
        place.top = 0;
        place.right = DAT_00a3d238;
        place.bottom = DAT_00a3d23c;
    } else if (style & WS_THICKFRAME) {
        place.left += GetSystemMetrics(SM_CXFRAME);
        place.right -= GetSystemMetrics(SM_CXFRAME);
        place.top += GetSystemMetrics(SM_CYFRAME);
        place.bottom -= GetSystemMetrics(SM_CYFRAME);
        if (!(style & 1))
            to_pixels(place);
    } else if (style & WS_DLGFRAME) {
        if (!(style & 1))
            to_pixels(place);
    } else {
        if (style & WS_BORDER) {
            place.left += GetSystemMetrics(SM_CXBORDER);
            place.right -= GetSystemMetrics(SM_CXBORDER);
            place.top += GetSystemMetrics(SM_CYBORDER);
            place.bottom -= GetSystemMetrics(SM_CYBORDER);
        }
        if (!(style & 1))
            to_pixels(place);
        // Its borders around it
        place.left -= width(look->freed_piece(0, 3));
        place.right += width(look->freed_piece(0, 4));
        place.top -= height(look->freed_piece(0, 1));
        place.bottom += height(look->piece(0, 2));
    }
    SIZE size = { place.right - place.left, place.bottom - place.top };
    if (style & 0x800 || style & 0x400)
        place = FUN_006547e0(&size, style & 0x800);
    return place;
}

int Class_0073b1bc::FUN_006278e0(int a)
{
    if (field_8c)
        field_8c->LS_0066c210();
    if (field_6c & 0x8000) {
        if (field_6c & 0x40000 && !(field_6c & 0x4000)) {
            FUN_00629520(0);
            field_4c_result = a;
            field_6c &= ~0x40000;
        } else {
            field_6c &= ~0x8000;
            FUN_005e4480(0, 0);
            ++field_4;
            FUN_00668980(this);
            if (field_60)
                FUN_0062aff0(WM_DESTROY, 0, a);
            if (field_6c & 0x200000)
                FUN_00652cd0(0);
            give_up();
            return 1;
        }
    }
    return 0;
}

int Class_0073b1bc::FUN_00627990()
{
    for (int i = field_78.field_8 - 1; i >= 0; i--)
        ((Class_0073badc *)field_78.field_4[i])->FUN_0062b190();
    return 1;
}

int Class_0073b1bc::FUN_006279c0()
{
    return field_6c & 0x8000;
}

const int *Class_0073c898::FUN_00629170(WORD state, int kind)
{
    return values(state, kind);
}

// A reference held over a call, let go at the end of its block: taken from a
// slot in memory (copy) or from a value a call returned (set)
struct HeldSlot {
    __forceinline HeldSlot() : field_0(0) {}
    __forceinline HeldSlot(Class_0073c8d0 *window) : field_0(window)
    {
        if (field_0)
            field_0->more();
    }
    __forceinline void copy(Class_0073c8d0 *const &window)
    {
        Class_0073c8d0 *old = field_0;
        field_0 = window;
        if (field_0)
            field_0->more();
        if (old)
            old->less();
    }
    __forceinline void set(Class_0073c8d0 *window)
    {
        Class_0073c8d0 *old = field_0;
        field_0 = window;
        if (field_0)
            field_0->more();
        if (old)
            old->less();
    }
    __forceinline ~HeldSlot()
    {
        if (field_0)
            field_0->less();
    }

    Class_0073c8d0 *field_0;
};

// --- its children ------------------------------------------------------------------------

Class_0073c8d0 *Class_0073b1bc::FUN_006291e0(int index)
{
    if (index >= field_78.field_8)
        return 0;
    HeldWindow held(field_78.field_4[index]);
    return held.field_0;
}

int Class_0073b1bc::FUN_00629220(Class_0073c8d0 *child)
{
    if (field_5c & 0x100 && field_6c & 0x40000) {
        // A child is placed for the window slid in
        if (field_6c & 0x80000 && field_64 != field_20.top)
            child->FUN_00667b20(0, field_20.top - field_64);
        if (!(field_6c & 0x80000) && field_64 != field_20.left)
            child->FUN_00667b20(field_20.left - field_64, 0);
    }
    for (int i = 0; i < field_78.field_8; i++)
        if (field_78.field_4[i] == child)
            return 0;
    field_78.add(child);
    child->give_up();
    return 1;
}

int Class_0073b1bc::FUN_00629300(Class_0073c8d0 *child)
{
    if (field_5c & 0x100 && field_6c & 0x40000) {
        if (field_6c & 0x80000 && field_64 != field_20.top)
            child->FUN_00667b20(0, field_64 - field_20.top);
        if (!(field_6c & 0x80000) && field_64 != field_20.left)
            child->FUN_00667b20(field_64 - field_20.left, 0);
    }
    int i;
    for (i = field_78.field_8 - 1; i >= 0; i--)
        if (field_78.field_4[i] == child)
            break;
    field_78.remove_at(i);
    if (child == field_74)
        clear_slot(field_74);
    return 1;
}

int Class_0073b1bc::FUN_0062a030(Class_0073b1bc *other)
{
    for (int i = 0; i < other->field_78.field_8; i++) {
        field_78.add(other->field_78.field_4[i]);
        ((Class_0073badc *)other->field_78.field_4[i])->field_58 = this;
        clear_slot(other->field_78.field_4[i]);
    }
    return 1;
}

Class_0073c8d0 *Class_0073b1bc::FUN_0062a140(int id)
{
    for (int i = 0; i < field_78.field_8; i++) {
        Class_0073c8d0 *found;
        if ((found = ((Class_0073badc *)HeldWindow(field_78.field_4[i]).field_0)->FUN_0062b810(id)) != 0)
            return found;
    }
    return 0;
}

Class_0073badc *Class_0073b1bc::FUN_0062adb0(Class_0073badc *control, int *index)
{
    for (*index = field_78.field_8 - 1; *index >= 0; --*index)
        if (HeldWindow(field_78.field_4[*index]).is(control))
            break;
    while (*index >= 0
           && (((Class_0073badc *)HeldWindow(field_78.field_4[*index]).field_0)->field_64
               & 0x80000000) == 0)
        --*index;
    if (*index < 0)
        *index = 0;
    HeldWindow held(field_78.field_4[*index]);
    return (Class_0073badc *)held.field_0;
}

// --- its controls' texts -----------------------------------------------------------------

int Class_0073b1bc::FUN_0062ae70(int id, WCHAR *out, unsigned size)
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    *out = 0;
    if (control) {
        wcsncpy(out, control->FUN_0062b510(), size);
        return lstrlenW(out);
    }
    return 0;
}

int Class_0073b1bc::FUN_0062aec0(int id, LSType_00715ff0 *out)
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    if (control)
        out->assign(control->FUN_0062b510());
    else
        out->assign(LSDAT_0077ae2c);
    return out->field_0->field_8;
}

void Class_0073b1bc::FUN_0062af90(int id, const WCHAR *text)
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    if (control)
        control->FUN_005463a0_s37(text);
}

void Class_0073b1bc::FUN_0062afc0(int id, const LSType_00715ff0 *text)
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);
    if (control)
        control->FUN_005463a0_s37(text->field_0->field_c);
}

int Class_0073b1bc::FUN_0062aff0(int message, int id, int param)
{
    return field_60(this, message, id, param);
}

// --- its procedure -----------------------------------------------------------------------

int Class_0073b1bc::FUN_00629420(int (__stdcall *procedure)(Class_0073b1bc *dialog,
                                                            unsigned message, int a, int b),
                                 int a, int modal, int b)
{
    if (!field_5c)
        return 2;
    field_60 = procedure ? procedure : FUN_00629760;
    if (modal)
        FUN_00651fe0();
    if (!field_60(this, WM_CREATE, 0, a))
        return 2;
    if (modal) {
        field_6c |= 0x810000;
        FUN_006681b0(this, 1);
    }
    if (b)
        field_6c |= 0x200000;
    int last = DAT_00a3d2b0.field_8;
    if (last >= DAT_00a3d2b0.field_8)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.field_4[last], this);
    FUN_0065f2c0();
    if (field_6c & 0x200000 && DAT_00745420 < 4)
        FUN_00652cd0(!(field_6c & SLIDING) && !(field_6c & 0x4000));
    field_5c |= 0x20;
    return 1;
}

// The slide over, and the window told, by message 0x14, if it's open
__forceinline void Class_0073b1bc::slid()
{
    field_6c &= ~SLIDING;
    if (field_6c & 0x8000)
        FUN_0062aff0(0x14, field_4c_result, 0);
}

extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param)
{
    if (message == WM_CHAR)
        return 1;
    if (message == WM_TIMER && window->field_6c & SLIDING) {
        int x;
        int y;
        if (window->field_1c->found_values_freed(0, 3)) {
            if (((window->field_6c & SLIDING) != 0x1000000 || window->field_5c & 0x10000000)
                && ((window->field_6c & SLIDING)
                        != (DWORD)(*window->field_1c->found_values_freed(0, 3) + 3) << 24
                    || !(window->field_5c & 0x10000000))) {
                // The next step, forward or back
                window->FUN_00629a10(&x, &y, ((int)window->field_6c >> 24) - 2, 0, 0);
                window->FUN_00667b20(x, y);
                window->field_6c += (window->field_5c & 0x10000000 ? 1 : -1) * 0x1000000;
                return 1;
            }
            if (!(window->field_5c & 0x10000000)) {
                window->field_6c |= 0x4000;
                if (!(window->field_6c & 0x40000))
                    window->FUN_006278e0(window->field_4c_result);
                else
                    window->FUN_0065f2c0();
            }
            window->slid();
        } else {
            window->FUN_00629c80(&x, &y);
            if (x == 0 && y == 0) {
                if (!(window->field_5c & 0x10000000))
                    window->field_6c |= 0x4000;
                if (!(window->field_6c & 0x40000))
                    window->FUN_006278e0(window->field_4c_result);
                window->slid();
            } else
                window->FUN_00667b20(x, y);
        }
    }
    return 1;
}

extern "C" int __stdcall FUN_006299b0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    if (message == 0) {
        if (window->field_6c & 0x20000)
            FUN_00652db0(FUN_0040b030() == 0);
        if (window->field_4c)
            *window->field_4c = id;
        return window->FUN_006278e0(-1);
    }
    return FUN_00629760(window, message, id, param);
}

// --- shown, and slid ---------------------------------------------------------------------

int Class_0073b1bc::FUN_00629520(int show)
{
    if (field_30 == -1)
        return 0;
    unsigned style = field_5c;
    if (!show) {
        if (!(style & 0x10000000))
            return style & 0x10000000;
        style &= ~0x10000000;
    } else {
        if (style & 0x10000000)
            return style & 0x10000000;
        style |= 0x10000000;
    }
    field_5c = style;
    if (field_6c & 0x40000
        && (!(field_6c & SLIDING) || (field_6c & SLIDING) == 0x1000000
            || (field_6c & SLIDING) == (DWORD)(*field_1c->values(0, 3) + 3) << 24)) {
        int step = field_5c & 0x10000000 ? 3 : *field_1c->values(0, 3) + 1;
        field_6c = field_6c & 0xffbfff | step << 24;
        field_1c->play_called(~field_5c >> 28 & 1);
    } else if (field_5c & 0x10000000)
        field_6c &= ~0x4000;
    else if (!(field_6c & SLIDING))
        field_6c |= 0x4000;
    if (field_6c & 0x200000)
        FUN_00652cd0(!(field_6c & SLIDING) && !(field_6c & 0x4000));
    FUN_0065f2c0();
    return ~field_5c >> 28 & 1;
}

void Class_0073b1bc::FUN_00629a10(int *x, int *y, int step, int across, int down)
{
    if (field_6c & 0x80000) {
        *x = 0;
        if (field_1c->values(0, 3)) {
            int share = field_1c->values(0, 3)[step + 1];
            if (share == 0) {
                *y = field_68 - field_20.top + down;
                return;
            }
            if (share == 100) {
                *y = field_64 - field_20.top;
                return;
            }
            *y = (field_64 - field_68 - down) * share / 100 - field_20.top + field_68 + down;
        }
    } else {
        *y = 0;
        if (field_1c->values(0, 3)) {
            int share = field_1c->found_values_freed(0, 3)[step + 1];
            if (share == 0) {
                *x = field_68 - field_20.left + across;
                return;
            }
            if (share == 100) {
                *x = field_64 - field_20.left;
                return;
            }
            *x = (field_64 - field_68 - across) * share / 100 - field_20.left + field_68 + across;
        }
    }
}

void Class_0073b1bc::FUN_00629c80(int *x, int *y)
{
    if (field_6c & 0x80000) {
        *x = 0;
        *y = (field_5c & 0x10000000 ? field_64 : field_68) - field_20.top;
    } else {
        *x = (field_5c & 0x10000000 ? field_64 : field_68) - field_20.left;
        *y = 0;
    }
    int across = *x;
    *x = across / 10;
    int down = *y;
    *x = down / 10;                     // the original's mistake: y isn't divided
    if (across < 0)
        --*x;
    if (across > 0)
        ++*x;
    if (down < 0)
        --*y;
    if (down > 0)
        ++*y;
}

void Class_0073b1bc::FUN_00629d30(int left, int top, int upright)
{
    RECT place = { left, top, left + width(field_20), top + height(field_20) };
    if (!(field_6c & 0x40000)) {
        FUN_00667b20(left - field_20.left, top - field_20.top);
        return;
    }
    field_68 = FUN_00629e80(&place, &upright);
    if (upright)
        field_64 = place.top;
    else
        field_64 = place.left;
    field_6c = field_6c & ~0x80000 | (upright ? 0x80000 : 0);
    if (!(field_6c & 0x4000)) {
        FUN_00667b20(left - field_20.left, top - field_20.top);
        return;
    }
    FUN_00667b20(left - field_20.left, top - field_20.top);
    FUN_00629a10(&left, &top, 0, 0, 0);
    FUN_00667b20(left, top);
}

void Class_0073b1bc::FUN_00629e30(int upright, int to, int from)
{
    if (to != from) {
        if (upright)
            field_6c |= 0x80000;
        else
            field_6c &= ~0x80000;
        field_6c |= 0x40000;
        field_64 = to;
        field_68 = from;
    } else
        field_6c &= ~0x40000;
}

// Whether a window can slide from an edge: the panels are on one
__forceinline int is_free(int edge)
{
    return DAT_00745420 >= 4 || (DAT_00752078.bits & 3) != (DWORD)edge;
}

int Class_0073b1bc::FUN_00629e80(const RECT *place, int *upright)
{
    int least = 0x7fffffff;
    int edge = 0;
    if (is_free(0) && (*upright == -1 || *upright == 0)) {
        least = place->bottom;
        edge = 0;
    }
    if (is_free(1) && DAT_00a3d23c - place->top < least
        && (*upright == -1 || *upright == 1)) {
        least = DAT_00a3d23c - place->top;
        edge = 1;
    }
    if (is_free(2) && place->right < least
        && (*upright == -1 || *upright == 2)) {
        least = place->right;
        edge = 2;
    }
    if (is_free(3) && DAT_00a3d238 - place->left < least
        && (*upright == -1 || *upright == 3)) {
        least = DAT_00a3d238 - place->left;
        edge = 3;
    }
    switch (edge) {
    case 0:
        *upright = 1;
        return place->top - least;
    case 1:
        *upright = 1;
        return place->top + least;
    case 2:
        *upright = 0;
        return place->left - least;
    case 3:
        *upright = 0;
        return place->left + least;
    default:
        __assume(0);
    }
}

RECT Class_0073b1bc::FUN_00629fb0()
{
    return shown_place();
}

// --- its slots ---------------------------------------------------------------------------

int Class_0073b1bc::FUN_0062a110()
{
    return field_6c & 0x4000 ? -1 : field_6c & 0x1fff;
}

int Class_0073b1bc::FUN_0062a130()
{
    return field_6c & 0x200000;
}

Class_0073c8d0 *Class_0073b1bc::FUN_0062a1d0(int *captured)
{
    *captured = field_6c & 0x400000;
    return field_74;
}

void Class_0073b1bc::FUN_0062a1f0(Class_0073c8d0 *child, int capture)
{
    HeldWindow held(field_74);
    if (child && child == field_74) {
        if (capture)
            field_6c |= 0x400000;
        else
            field_6c &= ~0x400000;
        FUN_006681b0(this, field_6c & 0x10000 ? 1 : capture);
    } else {
        if (field_74)
            field_74->FUN_005463a0_s26(0);
        held.set(child);
        if (child) {
            if (capture)
                field_6c |= 0x400000;
            else
                field_6c &= ~0x400000;
            assign_window(field_74, child);
            FUN_006681b0(this, field_6c & 0x10000 ? 1 : capture);
            field_74->FUN_005463a0_s26(1);
            LS_0066c120(field_74);
        } else {
            if (!field_74)
                return;
            if (!(field_6c & 0x10000)) {
                field_6c &= ~0x800000;
                FUN_006681b0(0, 0);
            } else {
                field_6c |= 0x800000;
                FUN_006681b0(this, 1);
            }
            clear_slot(field_74);
            return;
        }
    }
}

int Class_0073b1bc::FUN_0062a350(int focus)
{
    HeldSlot held;
    if (!focus) {
        if (!field_74)
            return 1;
        held.copy(field_74);
        held.field_0->FUN_005463a0_s26(0);
    } else {
        if (!field_74)
            return 1;
        held.copy(field_74);
        held.field_0->FUN_005463a0_s26(1);
    }
    return 1;
}

// The mouse handed on: to the child that keeps it or is at the point,
// unless the window slides
#define HAND_ON(slot)                                                           \
    HeldSlot held;                                                            \
    if (!(field_6c & SLIDING)) {                                                \
        held.copy(field_74);                                                    \
        if (held.field_0 && field_6c & 0x400000                                 \
            || (held.set(FUN_00667ca0(x, y)), held.field_0))                    \
            return held.field_0->slot(x, y, keys);                              \
    }

int Class_0073b1bc::FUN_0062a3b0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s17)
    if (!FUN_0062aff0(WM_LBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        field_6c |= 0x800000;
        FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062a4c0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s18)
    if (!FUN_0062aff0(WM_LBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062a5d0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s19)
    if (!FUN_0062aff0(WM_RBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        field_6c |= 0x800000;
        FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062a6e0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s20)
    if (!FUN_0062aff0(WM_RBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062a7f0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s21)
    if (!FUN_0062aff0(0x210, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Class_0073b1bc::FUN_0062a8f0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s22)
    if (!FUN_0062aff0(WM_LBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Class_0073b1bc::FUN_0062a9f0(int x, int y, unsigned keys)
{
    HAND_ON(FUN_00667c90)
    FUN_0062aff0(WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    return -1;
}

int Class_0073b1bc::FUN_0062aad0(int key, int b)
{
    HeldSlot held;
    if (!(field_6c & SLIDING) && !(key & 0x3000000)) {
        held.copy(field_74);
        if (held.field_0)
            return held.field_0->FUN_00630160(key, b);
    }
    if (!(field_6c & SLIDING) && FUN_0062aca0(tolower(key >> 8 & 0xffff)))
        return 1;
    if (!FUN_0062aff0(WM_KEYDOWN, 0, key)) {
        field_6c |= 0x800000;
        FUN_006681b0(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062abe0(int key, int b)
{
    HeldSlot held;
    if (!(field_6c & SLIDING)) {
        held.copy(field_74);
        if (held.field_0)
            return held.field_0->FUN_00630160_s24(key, b);
    }
    if (!FUN_0062aff0(WM_KEYUP, 0, key)) {
        if (!(BYTE)b)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Class_0073b1bc::FUN_0062aca0(int id)
{
    HeldSlot child;
    if (id)
        for (int i = field_78.field_8 - 1; i >= 0; i--) {
            child.copy(field_78.field_4[i]);
            if (((Class_0073badc *)child.field_0)->FUN_005463a0_s35(id))
                return 1;
        }
    return 0;
}

int Class_0073b1bc::FUN_0062ad30(DWORD ticks)
{
    return FUN_0062aff0(WM_TIMER, 0, ticks);
}

Class_0073c8d0 *Class_0073b1bc::FUN_0062ad50(int x, int y)
{
    HeldSlot found;
    for (int i = field_78.field_8 - 1; i >= 0; i--) {
        found.set(field_78.field_4[i]->FUN_00667ca0(x, y));
        if (found.field_0)
            return found.field_0;
    }
    return 0;
}
