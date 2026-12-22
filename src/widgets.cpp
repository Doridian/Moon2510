// The controls: sliders, scroll bars, progress bars, lists, texts to edit,
// combo boxes, tabs, tips and the windows in windows (src/widgets.h).
#include <windows.h>
#include <commctrl.h>
#include "array.h"
#include "globals.h"
#include "widgets.h"

// The mouse, in eighths of a pixel, and the screen's size
extern "C" int DAT_00a3d530;
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d238;
extern "C" int DAT_00a3d23c;
extern "C" float DAT_00a3d2dc;          // the dialogs' scale, down

// The windows shown, the last the topmost
extern "C" Class_0073b254 DAT_00a3d2b0;
extern "C" Class_0073c8d0 *__stdcall FUN_00668150(int x, int y);    // the topmost at a point, or 0
extern "C" int __stdcall FUN_00668980(Class_0073c8d0 *window);      // taken from them

// A text's size in a font
extern "C" SIZE __stdcall FUN_00665980(const char *text, unsigned flags, Type_0065de70 *font,
                                       int width, void *lines);

// The null windows' slots are cleared with
extern "C" Class_0073c8d0 *const DAT_0073b1b8;

// The vtable stored as a constructor of the compiler's does it: kept in its
// place among the stores around it
__forceinline void keep_vftable(void *object, const Vftable *table)
{
    *(const Vftable *volatile *)object = table;
}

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
    Class_0073c8d0 *none = DAT_0073b1b8;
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
        part->field_34 = 0;
        set_vftable(part, &T::vftable);
        return part;
    }
    return 0;
}

// Placed for its control, and drawn
__forceinline int Class_0073c02c::put(Class_0073c8d0 *control, int left, int top, int right,
                                      int bottom, Class_0073c898 *look)
{
    field_34 = control;
    RECT rect;
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    return place(rect, look, 0);
}

// Class_0073badc's constructor, and the destructors', inline
__forceinline void construct_control(Class_0073badc *control)
{
    control->FUN_0065efc0();
    control->field_34 = 0;
    control->field_38 = 0;
    control->field_40 = 0;
}

__forceinline void destroy_control(Class_0073badc *control)
{
    set_vftable(control, &Class_0073badc::vftable);
    let_go_window(control->field_38);
    control->FUN_0065f090();
}

// --- the thumbs -------------------------------------------------------------

Class_0073c02c *Class_0073c02c::FUN_00630170(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073c02c::FUN_006301a0()
{
    return field_34->FUN_0049bd90_s10();
}

Class_0073c8d0 *Class_0073c02c::FUN_006301b0()
{
    return field_34;
}

Class_0073c0b0 *Class_0073c0b0::FUN_00630e30(unsigned flags)
{
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- sliders ----------------------------------------------------------------

Class_0073bf7c *Class_0073bf7c::FUN_0062f660(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_44);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073bf7c::FUN_0062f6d0()
{
    set_vftable(this, &vftable);
    let_go_window(field_44);
    destroy_control(this);
}

int Class_0073bf7c::FUN_0062f720(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look, Class_0073c898 *thumb, unsigned where)
{
    RECT whole;
    field_48 = 0;
    Class_0073c02c *part = new_part<Class_0073c02c>();
    if (field_44)
        field_44->FUN_00462c20();
    field_44 = part;
    if (flags & 0x10000) {
        if (!FUN_0062b080(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = height(look->piece(0, 1)) + field_20.top;
        int end = field_20.bottom - height(look->piece(0, 2));
        field_4c = end - height(thumb->piece(0, 0)) - start;
        field_50 = start;
        int last = height(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)field_44;
        place.FUN_005d6b60();
        made->field_34 = this;
        place.left = whole.left;
        place.top = start;
        place.right = whole.right;
        place.bottom = last;
        made->place(place, thumb, 0);
    } else {
        if (!FUN_0062b080(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = width(look->piece(0, 3)) + field_20.left;
        int end = field_20.right - width(look->piece(0, 4));
        field_4c = end - width(thumb->piece(0, 0)) - start;
        field_50 = start;
        int last = width(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)field_44;
        place.FUN_005d6b60();
        made->field_34 = this;
        place.left = start;
        place.top = whole.top;
        place.right = last;
        place.bottom = whole.bottom;
        made->place(place, thumb, 0);
    }
    return 1;
}

void Class_0073bf7c::FUN_0062fa70(float at)
{
    put(at);
}

Class_0073c8d0 *Class_0073bf7c::FUN_0062faf0(int index)
{
    if (index == 0)
        return field_44;
    return 0;
}

int Class_0073bf7c::FUN_0062fb10(int x, int y)
{
    if (field_40 & 0x10000)
        field_50 += y;
    else
        field_50 += x;
    return 1;
}

int Class_0073bf7c::FUN_0062fb50(int x, int y)
{
    int on;
    if (field_40 & 0x10000) {
        if (y < field_50)
            on = 1;
        else if (y < field_44->field_20.top)
            on = 2;
        else if (y < field_44->field_20.bottom)
            on = 0;
        else if (y >= height(field_44->field_20) + field_4c + field_50)
            on = -1;
        else
            on = -2;
    } else {
        if (x < field_50)
            on = 1;
        else if (x < field_44->field_20.left)
            on = 2;
        else if (x < field_44->field_20.right)
            on = 0;
        else if (x >= width(field_44->field_20) + field_4c + field_50)
            on = -1;
        else
            on = -2;
    }
    if (magnitude(on) == 2 && field_40 & 0x20000)
        on = on > 0 ? 1 : -1;
    return on;
}

int Class_0073bf7c::FUN_0062fc00(int x, int y, int keys)
{
    if (field_40 & 1)
        return 0;
    int on = field_54 = FUN_0062fb50(x, y);
    if (magnitude(on) == 2) {
        float at;
        if (field_40 & 0x10000)
            at = (float)(y - height(field_44->field_20) / 2 - field_50);
        else
            at = (float)(x - width(field_44->field_20) / 2 - field_50);
        if (at < 0)
            at = 0;
        float range = (float)field_4c;
        if (at > range)
            at = range;
        at = FUN_00630150(at / range, 0);
        field_48 = -1;
        put(at);
        FUN_00630160_s43(field_48, 1);
    } else
        FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

int Class_0073bf7c::FUN_0062fd70(int x, int y, int keys)
{
    int captured;
    if (FUN_0049bd90()->FUN_005463a0_s28(&captured) == this && captured) {
        if (field_54 == 0) {
            float at;
            if (field_40 & 0x10000)
                at = (float)(field_44->field_20.top - field_50);
            else
                at = (float)(field_44->field_20.left - field_50);
            at = FUN_00630150(at / field_4c, 0);
            field_48 = -1;
            put(at);
        }
        FUN_00630160_s43(field_48, 1);
        FUN_0049bd90()->FUN_005e4480(0, 0);
        return 1;
    }
    return 0;
}

int Class_0073bf7c::FUN_0062fe90(int x, int y, int keys)
{
    int captured;
    if (FUN_0049bd90()->FUN_005463a0_s28(&captured) == this && captured) {
        int on = FUN_0062fb50(x, y);
        if (field_54 == 0) {
            // The control's breadth, for the thumb's length
            float at;
            int size = field_40 & 0x10000 ? width(field_20) : height(field_20);
            if (field_40 & 0x10000) {
                if (y - size / 2 < field_50) {
                    field_44->FUN_00667b20(0, field_50 - field_44->field_20.top);
                    FUN_00630160_s43(0, 0);
                } else if (y - size / 2 > field_4c + field_50) {
                    field_44->FUN_00667b20(0, field_4c - field_44->field_20.top + field_50);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(y - size / 2 - field_50) / field_4c, 0);
                    field_44->FUN_00667b20(0, (int)(field_4c * at + field_50
                                                    - field_44->field_20.top));
                    FUN_00630160_s43(at, 0);
                }
            } else {
                if (x - size / 2 < field_50) {
                    field_44->FUN_00667b20(field_50 - field_44->field_20.left, 0);
                    FUN_00630160_s43(0, 0);
                } else if (x - size / 2 > field_4c + field_50) {
                    field_44->FUN_00667b20(field_4c - field_44->field_20.left + field_50, 0);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(x - size / 2 - field_50) / field_4c, 0);
                    field_44->FUN_00667b20((int)(field_4c * at + field_50
                                                 - field_44->field_20.left), 0);
                    FUN_00630160_s43(at, 0);
                }
            }
        } else if ((field_54 == 1 || field_54 == -1) && on == field_54) {
            put(FUN_00630150(field_48, field_54));
            FUN_00630160_s43(field_48, 0);
        }
        return 1;
    }
    return 0;
}

float Class_0073bf7c::FUN_00630150(float at, int step)
{
    return at;
}

// --- scroll bars ------------------------------------------------------------

Class_0073b7fc *Class_0073b7fc::FUN_006301c0()
{
    construct_control(this);
    field_44 = 0;
    field_58 = 0;
    field_5c = 0;
    keep_vftable(this, &vftable);
    field_60 = 100;
    return this;
}

int Class_0073b7fc::FUN_006301f0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    unsigned where = in_pixels(flags);
    unsigned own = bits(flags);
    if (flags & 1) {
        own |= 0x10000;
        if (!look)
            look = DAT_00a3d2ec[10];
        if (flags & 2)
            where |= 1;
        else if (flags & 4)
            where |= 2;
    } else {
        look = DAT_00a3d2ec[13];
        if (flags & 2)
            where |= 4;
        else if (flags & 4)
            where |= 8;
    }
    Class_0073c898 *thumb = DAT_00a3d2ec[*look->values(0, 2)];
    return FUN_0062f720(own, rect, window, id, look, thumb, where);
}

int Class_0073b7fc::FUN_00630310(int value, int redraw)
{
    if (value < field_5c || value > field_60)
        return 0;
    if (field_58 != value) {
        field_58 = value;
        put((float)(value - field_5c) / (field_60 - field_5c));
        if (redraw)
            FUN_0065f2c0();
    }
    return 1;
}

void Class_0073b7fc::FUN_006303e0(int low, int high, int redraw)
{
    field_5c = low;
    field_60 = high;
    if (low >= high) {
        if (!(field_40 & 1) && !(field_40 & 0x4000)) {
            field_40 |= 0x4000;
            FUN_0065f2c0();
        }
        return;
    }
    if (field_58 < low)
        field_58 = low;
    if (field_58 > high)
        field_58 = high;
    put((float)(field_58 - low) / (high - low));
    if (redraw)
        FUN_0065f2c0();
}

float Class_0073b7fc::FUN_006304c0(float at, int step)
{
    float range = (float)(field_60 - field_5c);
    int value = (int)(range * at + field_5c + 0.5);
    if (step == 1) {
        if (value > field_5c)
            value--;
    } else if (step == -1) {
        if (value < field_60)
            value++;
    }
    return (value - field_5c) / range;
}

void Class_0073b7fc::FUN_00630530(float at, int last)
{
    field_58 = (int)((field_60 - field_5c) * at + field_5c + 0.5);
    FUN_00630580(field_58, last);
}

int Class_0073b7fc::FUN_00630580(int value, int last)
{
    if (field_3c != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

void Class_0073c26c::FUN_006320c0(int value, int last)
{
    ((Class_0073c134 *)FUN_0049bd90())->FUN_00631eb0(this, value, last);
}

// --- a slider with a value ----------------------------------------------------

Class_0073b690 *Class_0073b690::FUN_006305e0()
{
    construct_control(this);
    field_44 = 0;
    field_58 = 0;
    field_5c = 0;
    field_60 = 100;
    field_74 = 0;
    field_6c = 0;
    set_vftable(this, &vftable);
    field_70 = 100;
    return this;
}

int Class_0073b690::FUN_00630620(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    if (!look)
        look = DAT_00a3d2ec[15];
    Class_0073c898 *thumb = DAT_00a3d2ec[*look->values(0, 2)];
    unsigned where = in_pixels(flags);
    return FUN_0062f720(bits(flags), rect, window, id, look, thumb, where);
}

void Class_0073b690::FUN_00630700(int low, int high, int put)
{
    if (field_74 < low)
        field_74 = low;
    if (field_74 > high)
        field_74 = high;
    field_6c = low;
    field_70 = high;
    if (put)
        Class_0073bf7c::put((float)(field_74 - low) / (high - low));
}

void Class_0073b690::FUN_006307c0(int value)
{
    field_74 = value;
    put((float)(value - field_6c) / (field_70 - field_6c));
}

float Class_0073b690::FUN_00630860(float at, int step)
{
    float range = (float)(field_70 - field_6c);
    int value = (int)(range * at + field_6c + 0.5);
    if (step == 1) {
        if (value > field_6c)
            value--;
    } else if (step == -1) {
        if (value < field_70)
            value++;
    }
    return (value - field_6c) / range;
}

int Class_0073b690::FUN_006308d0(float at, int last)
{
    int value = (int)((field_70 - field_6c) * at + field_6c + 0.5);
    field_74 = value;
    if (field_3c != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

// --- progress bars ------------------------------------------------------------

Class_0073b5e8 *Class_0073b5e8::FUN_00630960()
{
    construct_control(this);
    field_44 = 0;
    field_50 = 0;
    field_48 = 0;
    keep_vftable(this, &vftable);
    field_4c = 100;
    field_54 = 1;
    return this;
}

Class_0073b5e8 *Class_0073b5e8::FUN_006309a0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_44);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073b5e8::FUN_00630a10(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    if (!look)
        look = DAT_00a3d2ec[17];
    Class_0073c898 *full = DAT_00a3d2ec[*look->held_values(0, 2)];
    unsigned where = in_pixels(flags);
    if (!FUN_0062b080(bits(flags), rect, look, window, id, where))
        return 0;
    RECT whole = this->rect();
    int start = width(look->held_piece(0, 3)) + field_20.left;
    int end = field_20.right - width(look->held_piece(0, 4));
    end -= start;
    field_58 = end;
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_44, part);
    return part->put(this, start, whole.top, start, whole.bottom, full);
}

// The full part made again, as much of the bar as share
__forceinline void Class_0073b5e8::fill(float share)
{
    RECT old = field_44->rect();
    Class_0073c898 *look = field_44->field_1c;
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_44, part);
    part->put(this, old.left, old.top, (int)(field_58 * share + old.left), old.bottom, look);
}

void Class_0073b5e8::FUN_00630c60(int low, int high)
{
    field_48 = low;
    field_4c = high;
    fill((float)field_50 / (high - low));
}

void Class_0073b5e8::FUN_00630d40(int value)
{
    if (field_50 != value) {
        field_50 = value;
        fill((float)value / (field_4c - field_48));
    }
}

// --- controls with scroll bars ------------------------------------------------

Class_0073c134 *Class_0073c134::FUN_00630e60()
{
    construct_control(this);
    field_44 = 0;
    field_48 = 0;
    field_4c = 0;
    field_50 = 0;
    keep_vftable(this, &vftable);
    return this;
}

__forceinline void Class_0073c134::destroy()
{
    set_vftable(this, &vftable);
    let_go_window(field_50);
    let_go_window(field_4c);
    let_go_window(field_48);
    let_go_window(field_44);
    destroy_control(this);
}

Class_0073c134 *Class_0073c134::FUN_00630e90(unsigned flags)
{
    destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073c134::FUN_00630f50()
{
    destroy();
}

int Class_0073c134::FUN_00630ff0(unsigned flags, const RECT *rect, Class_0073c898 *look,
                                  Class_0073c8d0 *window, int id, unsigned where)
{
    return FUN_0062b080(flags, rect, look, window, id, where);
}

Class_0073c8d0 *Class_0073c134::FUN_00631e00(int index)
{
    switch (index) {
    case 0:
        return *(field_44 ? &field_44 : &field_48);
    case 1:
        if (field_44) {
            if (field_48)
                return field_48;
        }
        return 0;
    case 2:
        return field_4c;
    }
    return 0;
}

Class_0073c8d0 *Class_0073c134::FUN_00631e50(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&field_20, point) && !(field_40 & 0x4001)) {
        Class_0073c8d0 *found;
        if (field_48 && (found = field_48->FUN_00667ca0(x, y)))
            return found;
        if (field_44 && (found = field_44->FUN_00667ca0(x, y)))
            return found;
        return this;
    }
    return 0;
}

void Class_0073c134::FUN_00631eb0(Class_0073b7fc *bar, int value, int last)
{
    if (field_48 == bar)
        FUN_00630160_s44(value, last);
    else
        FUN_00630160_s43(value, last);
}

int Class_0073c134::FUN_00631ee0(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90_s18(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(this, 0);
    return 0;
}

int Class_0073c134::FUN_00631f20(int focus)
{
    HeldWindow child;
    if (!focus) {
        if (field_50) {
            child.set(field_50);
            child.field_0->FUN_005463a0_s26(0);
            clear_slot(field_50);
        }
    } else if (field_50) {
        child.set(field_50);
        child.field_0->FUN_005463a0_s26(1);
    }
    return 1;
}

Class_0073c8d0 *Class_0073c134::FUN_00631fa0(int *captured)
{
    *captured = 1;
    return field_50;
}

void Class_0073c134::FUN_00631fc0(Class_0073c8d0 *child, int capture)
{
    if (child)
        assign_window(field_50, child);
    else
        clear_slot(field_50);
    FUN_0049bd90()->FUN_005e4480(this, capture);
}

RECT Class_0073c134::FUN_00632030()
{
    RECT rect = Class_0073c8d0::FUN_006676d0();
    if (field_48)
        rect.right = field_48->field_20.left;
    if (field_44)
        rect.bottom = field_44->field_20.top;
    return rect;
}

void Class_0073c134::FUN_00632080(RECT *rect)
{
    Class_0073c8d0::FUN_00667850(rect);
    if (field_48)
        rect->right = field_48->field_20.left;
    if (field_44)
        rect->bottom = field_44->field_20.top;
}

// --- a list's lines -------------------------------------------------------------

Class_0073c320 *Class_0073c320::FUN_006320f0(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_34.release();
    field_34.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

const char *Class_0073c320::FUN_00632140()
{
    return field_34.field_0->field_c;
}

unsigned Class_0073c320::FUN_00632150()
{
    return ((field_3c & 0x10000) | 0x28000) >> 10 | (field_3c & 0x20000 ? 8 : 4)
           | (field_38 & 0x3ff) << 12;
}

int Class_0073c320::FUN_00632190()
{
    if (field_3c & 0x4000)
        return -1;
    return field_3c & 0x3fff;
}

// --- lists ----------------------------------------------------------------------

template <class A>
__forceinline void construct_window_array(A *array)
{
    set_vftable(array, &A::vftable);
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
}

__forceinline Class_0073c134 *construct_scrolled(Class_0073c134 *control)
{
    construct_control(control);
    control->field_44 = 0;
    control->field_48 = 0;
    control->field_4c = 0;
    control->field_50 = 0;
    return control;
}

Class_0073b8b0 *Class_0073b8b0::FUN_006321b0()
{
    construct_scrolled(this);
    construct_window_array(&field_54);
    construct_window_array(&field_68);
    construct_window_array(&field_7c);
    field_90 = -1;
    construct_window_array(&field_94);
    field_a8 = 0;
    keep_vftable(this, &vftable);
    return this;
}

int Class_0073b8b0::FUN_006323a0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    unsigned own = 0;
    if (flags & 0x800)
        own = 0x300000;
    if (flags & 8)
        own = 0x200000;
    if (flags & 0x4000)
        own = 0x100000;
    if (flags & 2)
        own |= 0x400000;
    if (flags & 0x1000)
        own |= 0x10000;
    if (flags & 0x200000)
        own |= 0x10000;
    if (flags & 0x100000)
        own |= 0x20000;
    if (flags & 0x10)
        own |= 0x40000;
    if (flags & 0x20)
        own |= 0x80000;
    if (!(flags & 0x400))
        own |= 0x2000000;
    if (flags & 0x800000)
        own |= 0x4000000;
    if (!FUN_0062b080(own | bits(flags), rect, look ? look : DAT_00a3d2ec[6], window, id,
                      in_pixels(flags)))
        return 0;
    if (own & 0x10000)
        FUN_00631710(0, 0);
    if (own & 0x20000)
        FUN_00631020(0, 0);
    return 1;
}

void Class_0073b8b0::FUN_006324d0(int on)
{
    if (on)
        field_40 |= 0x8000000;
    else
        field_40 &= ~0x8000000;
}

unsigned Class_0073b8b0::FUN_00632500(int enable)
{
    if (!enable && field_40 & 2)
        FUN_005e4480(0, 0);
    unsigned was = field_40 & 1;
    set_bits(!enable ? field_40 | 1 : field_40 & ~1);
    return was;
}

__forceinline void Class_0073c134::focus_on(Class_0073c8d0 *child)
{
    if (child)
        assign_window(field_50, child);
    else
        clear_slot(field_50);
}

void Class_0073b8b0::FUN_006325b0(Class_0073c8d0 *child, int capture)
{
    focus_on(child);
    if (!(field_40 & 0x2000000) && !child)
        FUN_0049bd90()->FUN_005e4480(0, 0);
    else
        FUN_0049bd90()->FUN_005e4480(this, capture);
}

Class_0073c8d0 *Class_0073b8b0::FUN_00632650(int index)
{
    if (index < field_94.field_8) {
        HeldWindow line;
        line.set(field_94.field_4[index]);
        return line.field_0;
    }
    index -= field_94.field_8;
    switch (index) {
    case 0:
        return *(field_44 ? &field_44 : &field_48);
    case 1:
        if (field_44) {
            if (field_48)
                return field_48;
        }
        return 0;
    case 2:
        return field_4c;
    }
    return 0;
}

int Class_0073b8b0::FUN_00633b60(int line)
{
    RECT client = FUN_006676d0();
    int lines = height(client) / height(field_94.field_4[0]->field_20);
    if (line >= field_54.field_8)
        line = field_54.field_8 - 1;
    if (line < 0)
        line = 0;
    if (line < field_a8)
        field_a8 = line;
    else if (line >= field_a8 + lines)
        field_a8 = line - lines + 1;
    else
        return 1;
    if (field_48)
        field_48->set_cleared(field_a8);
    FUN_00633cb0(&client, field_94.field_4[0]->field_1c);
    return 1;
}

int Class_0073b8b0::FUN_00634750(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90_s18(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(field_40 & 0x2000000 ? this : 0, 0);
    return 0;
}

int Class_0073b8b0::FUN_006347a0(int x, int y, int keys)
{
    int line = field_94.field_8 - 1;
    for (; line >= 0; line--) {
        POINT point = { x, y };
        Class_0073c320 *shown = field_94.field_4[line];
        if (PtInRect(&shown->field_20, point))
            break;
    }
    if (line < 0)
        return 0;
    return send(WM_LBUTTONDBLCLK, MAKELONG(x, y));
}

int Class_0073b8b0::FUN_00634850(int x, int y, int keys)
{
    if (!(field_40 & 0x1000000))
        return send(WM_RBUTTONUP, MAKELONG(x, y));
    field_40 &= ~0x1800000;
    if (!(keys & 1) && !(field_40 & 0x2000000))
        FUN_0049bd90()->FUN_005e4480(0, 0);
    return 1;
}

int Class_0073b8b0::FUN_00634b80(int focus)
{
    {
        HeldWindow child;
        if (!focus) {
            if (field_50) {
                child.set(field_50);
                child.field_0->FUN_005463a0_s26(0);
                Class_0073c8d0 *none = DAT_0073b1b8;
                if (field_50)
                    field_50->FUN_00462c20();
                field_50 = none;
            }
        } else if (field_50) {
            child.set(field_50);
            child.field_0->FUN_005463a0_s26(1);
        }
    }
    if (!focus)
        field_40 &= ~0x1800000;
    if (focus)
        set_bits(field_40 | 2);
    else
        set_bits(field_40 & ~2);
    FUN_0065f2c0();
    return 1;
}

int Class_0073b8b0::FUN_00634ca0(int line, int last)
{
    RECT client = { 0, 0, 0, 0 };
    if (line == field_a8)
        return 0;
    if (field_94.field_8 == 0)
        field_1c->called_values(0, 2);
    client = FUN_006676d0();
    int before = field_a8;
    field_a8 = line;
    FUN_00633cb0(&client, field_94.field_4[0]->field_1c);
    if (field_a8 != before)
        FUN_00635550(WM_VSCROLL, field_a8);
    return 1;
}

int Class_0073b8b0::FUN_00634d80(int x, int last)
{
    for (int i = 0; i < field_94.field_8; i++)
        field_94.field_4[i]->field_38 = x;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b8b0::FUN_00634dc0(int line)
{
    if (field_40 & 0x300000 || line < -1 || line >= field_54.field_8)
        return -1;
    if (field_90 != line) {
        int before = field_90;
        if (before >= 0) {
            if (is_shown(before)) {
                field_94.field_4[before - field_a8]->field_3c |= 1;
                field_94.field_4[before - field_a8]->FUN_0065f2c0();
            }
            field_90 = -1;
        }
        if (line >= 0) {
            field_90 = line;
            if (is_shown(line)) {
                field_94.field_4[line - field_a8]->field_3c &= ~1;
                field_94.field_4[line - field_a8]->FUN_0065f2c0();
            }
        }
    }
    if (line >= 0)
        FUN_00633b60(line);
    return line;
}

// A line on the screen drawn as selected or not
__forceinline void Class_0073b8b0::show_selected(int line, int select)
{
    if (is_shown(line)) {
        Class_0073c320 *shown = field_94.field_4[line - field_a8];
        shown->field_3c = (shown->field_3c & ~1) | !select;
        field_94.field_4[line - field_a8]->FUN_0065f2c0();
    }
}

// The original's own slip: with all the lines (-1), the line it draws again
// each time is select's, not the one it's at
int Class_0073b8b0::FUN_00634ec0(int line, int select)
{
    if ((int)(field_40 & 0x300000) < 0x200000 || line < -1 || line >= field_54.field_8)
        return -1;
    if (line < 0) {
        for (int i = 0; i < field_54.field_8; i++) {
            field_68.field_4[i] = select;
            show_selected((BYTE)select, select);
        }
    } else if (field_68.field_4[line] != select) {
        field_68.field_4[line] = select;
        show_selected(line, (BYTE)select);
    }
    return 1;
}

// A string held by a local: the game's copy of one
struct HeldText {
    __forceinline HeldText(const Type_006fe590 &text)
    {
        field_0 = text.field_0;
        ++text.field_0->field_0;
    }
    __forceinline ~HeldText()
    {
        if (field_0) {
            int left = field_0->field_0 - 1;
            field_0->field_0 = left;
            if (left == 0)
                FUN_0071e2bc(field_0);
        }
    }

    Type_006fe590::Buffer *field_0;
};

int Class_0073b8b0::FUN_00635000(int line, Type_006fe590 *text)
{
    if (line < 0 || line >= field_54.field_8)
        return -1;
    {
        HeldText held(field_54.field_4[line]);
        text->release();
        text->field_0 = held.field_0;
        ++text->field_0->field_0;
    }
    return text->field_0->field_8;
}

int Class_0073b8b0::FUN_00635070(Class_0072b680 *lines)
{
    for (int i = 0; i < lines->field_8; i++)
        if (add_last(lines->field_4[i].field_0->field_c) == -1)
            return 0;
    return 1;
}

void Class_0073b8b0::FUN_006350c0()
{
    field_94.FUN_0063b4f0(0, -1, 1);
    field_54.FUN_004095a0(0, -1, 1);
    field_68.FUN_0063acb0(0, -1, 1);
    field_a8 = 0;
    field_90 = -1;
    if (field_44)
        FUN_00631020(0, 0);
    if (field_48)
        FUN_00631710(0, 0);
}

int Class_0073b8b0::FUN_00635130(int after, const char *text)
{
    int length = strlen(text);
    if (after < -1 || after >= field_54.field_8 - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(field_54.field_4[line]);
            same = _strnicmp(held.field_0->field_c, text, length) == 0;
        }
        if (same)
            return line;
        if (line == field_54.field_8 - 1)
            line = -1;
    } while (line != after);
    return -1;
}

__forceinline int Class_0073b8b0::find(int after, const char *text)
{
    if (after < -1 || after >= field_54.field_8 - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(field_54.field_4[line]);
            same = _stricmp(held.field_0->field_c, text) == 0;
        }
        if (same)
            return line;
        if (line == field_54.field_8 - 1)
            line = -1;
    } while (line != after);
    return -1;
}

int Class_0073b8b0::FUN_006351d0(int after, const char *text)
{
    return find(after, text);
}

int Class_0073b8b0::FUN_00635260(int after, const char *text)
{
    if ((field_40 & 0x300000) == 0x200000)
        return -1;
    int line = find(after, text);
    if (line != -1)
        FUN_00634dc0(line);
    return line;
}

void Class_0073b8b0::FUN_00635320(int line)
{
    Class_0073c898 *look = DAT_00a3d2ec[field_1c->values(0, 2)[3]];
    RECT client = FUN_006676d0();
    field_a8 = line;
    FUN_00633cb0(&client, look);
    if (field_48)
        field_48->set(field_a8);
}

int Class_0073b8b0::FUN_006354a0(const POINT *point)
{
    if (is_in(FUN_006676d0(), point) && field_94.field_8) {
        int line;
        {
            HeldWindow first;
            first.set(field_94.field_4[0]);
            line = height(first.field_0->field_20);
            line = (point->y - FUN_006676d0().top) / line;
        }
        if (line < field_94.field_8)
            return field_a8 + line;
    }
    return -1;
}

void Class_0073b8b0::FUN_00635550(int message, int param)
{
    send(message, param);
}

// --- a combo box's list -----------------------------------------------------------

int Class_0073c3d4::FUN_00635590(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box,
                                 int shown, int disabled, int a, Class_0073c898 *look)
{
    field_b0 = box;
    if (!look)
        look = DAT_00a3d2ec[6];
    if (!FUN_006323a0(0x80000000 | (shown ? 0x10000000 : 0) | (disabled ? 0x8000000 : 0)
                          | (a ? 0x800000 : 0),
                      rect, window, 0, look))
        return 0;
    ((Class_0073b1bc *)window)->FUN_00629300(this);
    return 1;
}

Class_0073c8d0 *Class_0073c3d4::FUN_00635610()
{
    return field_b0;
}

int Class_0073c3d4::FUN_00635620(int x, int y, int keys)
{
    field_40 |= 0x2000000;
    return Class_0073b8b0::FUN_00634390(x, y, keys);
}

int Class_0073c3d4::FUN_00635650(int key, int keys)
{
    if ((BYTE)(key >> 8) == VK_RETURN)
        return field_b0->FUN_00667c90_s17(-1, -1, 0);
    field_40 &= ~0x2000000;
    return Class_0073b8b0::FUN_006348e0(key, keys);
}

void Class_0073c3d4::FUN_00635690(int message, int param)
{
    field_b0->FUN_00639220(message, field_40 & 0x2000000 ? param : -1 - param);
}

// --- texts to edit ------------------------------------------------------------------

Class_0073b97c *Class_0073b97c::FUN_006356c0()
{
    construct_scrolled(this);
    keep_vftable(this, &Class_0073c134::vftable);
    field_68.field_0 = 0;
    field_68.init();
    keep_vftable(this, &vftable);
    return this;
}

void Class_0073b97c::FUN_00635b90(int on)
{
    if (on)
        field_40 |= 0x80000;
    else
        field_40 &= ~0x80000;
}

unsigned Class_0073b97c::FUN_00635d80()
{
    unsigned align = 0;
    switch (field_40 & 0x300000) {
    case 0:
        align = 4;
        break;
    case 0x100000:
        align = 0;
        break;
    case 0x200000:
        align = 8;
        break;
    }
    return (((field_40 & 0x400000) | 0x840000) >> 1 | (~field_40 & 0x2000000)
            | (field_40 & 0x800000)) >> 17
           | ((field_62 << 10) | field_60) << 12 | align;
}

unsigned Class_0073b97c::FUN_00635df0()
{
    unsigned at;
    if (field_54 != -1 && field_40 & 2 && !(field_40 & 0x2000000))
        at = field_54 & 0x3ff;
    else
        at = 0x3ff;
    unsigned range;
    if (field_58 > field_5c)
        range = 0xff7fe;                // from -2 to -3
    else {
        unsigned from = field_58 != -1 ? field_58 & 0x3ff : 0x3ff;
        unsigned to = field_5c != -1 ? field_5c & 0x3ff : 0x3ff;
        range = to << 10 | from;
    }
    return range << 10 | at;
}

int Class_0073b97c::FUN_00635f10(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90_s17(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(this, 1);
    if (field_54 >= 0 && !(field_40 & 1) && !(field_40 & 0x2000000)) {
        int at = FUN_006661e0(x, y);
        if (at >= 0) {
            field_54 = at;
            FUN_0065f2c0();
            return 1;
        }
    }
    return 0;
}

int Class_0073b97c::FUN_00635f90(int x, int y, int keys)
{
    int captured;
    if (FUN_0049bd90()->FUN_005463a0_s28(&captured) == this
        && FUN_00637e20(WM_PARENTNOTIFY, MAKELONG(x, y)))
        return 1;
    return 0;
}

// A look's font: its first state's, or 0, that state held by found
__forceinline Type_0065de70 *Class_0073c898::font(Type_006cde90 &found)
{
    found.field_0 = 0;
    field_10.find(0, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same with the state let go by a call
__forceinline Type_0065de70 *Class_0073c898::font_called(Type_006cde90 &found)
{
    found.field_0 = 0;
    field_10.find(0, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

int Class_0073b97c::FUN_00636b70(short lines, int last)
{
    Type_006cde90 found, again;
    int line = field_1c->font(found)->field_380;
    // Asked for again, and nothing made of it
    again.field_0 = 0;
    field_1c->field_10.find(0, again);
    if (again.field_0->field_8.first() < 0) {
        if (again.field_0)
            again.field_0->FUN_00462c20();
    } else if (again.field_0)
        again.field_0->FUN_00462c20();
    field_62 = line * lines;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b97c::FUN_00636c80(short x, int last)
{
    field_60 = x;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b97c::FUN_00636ca0(const char *text)
{
    field_68.assign("");
    field_58 = field_5c = 0;
    if (!(field_40 & 0x2000000))
        field_54 = 0;
    else
        field_54 = -1;
    FUN_00636d60(text);
    FUN_0065f2c0();
    return 1;
}

const char *Class_0073b97c::FUN_00636d50()
{
    return field_68.field_0->field_c;
}

void Class_0073b97c::FUN_00637b10()
{
    if (field_58 < field_5c) {
        int lines = 0;
        for (int i = field_58; i < field_5c; i++)
            if (field_68.own_char(i) == '\n')
                lines++;
        OpenClipboard(g_hMainWindow);
        EmptyClipboard();
        HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE,
                                    lines - field_58 + field_5c + 1);
        char *to = (char *)GlobalLock(block);
        int out = 0;
        for (int from = field_58; from < field_5c; from++, out++) {
            if (field_68.own_char(from) != '\n')
                to[out] = field_68.own_char(from);
            else {
                to[out] = '\r';
                out++;
                to[out] = '\n';
            }
        }
        to[out] = 0;
        GlobalUnlock(block);
        SetClipboardData(CF_TEXT, block);
        CloseClipboard();
    }
}

void Class_0073b97c::FUN_00635700()
{
    keep_vftable(this, &vftable);
    field_68.release();
    field_68.field_0 = 0;
    destroy();
}

void Class_0073b97c::FUN_00635e70(Class_0073c8d0 *child, int capture)
{
    focus_on(child);
    if (field_40 & 0x2000000 && !child)
        FUN_0049bd90()->FUN_005e4480(0, 0);
    else
        FUN_0049bd90()->FUN_005e4480(this, capture);
}

int Class_0073b97c::FUN_00637e20(int message, int param)
{
    return send(message, param);
}

Class_0073b744 *Class_0073c490::FUN_00637f40()
{
    return field_6c;
}

void Class_0073c490::FUN_00637f50(int message, int param)
{
    field_6c->FUN_006392d0(message, param);
}

// --- combo boxes ----------------------------------------------------------------------

Class_0073b744 *Class_0073b744::FUN_00637f70()
{
    construct_control(this);
    field_44 = 0;
    field_48 = 0;
    field_4c = 0;
    field_50 = 0;
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b744 *Class_0073b744::FUN_00637fa0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_50);
    let_go_window(field_4c);
    let_go_window(field_48);
    let_go_window(field_44);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073b744::FUN_00638c60(Class_0073c8d0 *child, int capture)
{
    Class_0073c8d0 *held = field_50;
    if (held)
        ++held->field_4;
    if (child && child == field_50) {
        if (capture)
            field_40 |= 0x40000;
        else
            field_40 &= ~0x40000;
        FUN_0049bd90()->FUN_005e4480(this, capture);
    } else {
        if (field_50)
            field_50->FUN_005463a0_s26(0);
        Class_0073c8d0 *before = held;
        held = child;
        if (child)
            ++child->field_4;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                field_40 |= 0x40000;
            else
                field_40 &= ~0x40000;
            assign_window(field_50, child);
            FUN_0049bd90()->FUN_005e4480(this, capture);
            field_50->FUN_005463a0_s26(1);
        } else if (field_50) {
            FUN_0049bd90()->FUN_005e4480(this, 1);
            clear_slot(field_50);
        }
    }
    if (held)
        held->give_up();
}

Class_0073c8d0 *Class_0073b744::FUN_00638da0(int *captured)
{
    *captured = field_40 & 0x40000;
    return field_50;
}

int Class_0073b744::FUN_00638dc0(int x, int y)
{
    if (field_44->field_40 & 1)
        return 0;
    return Class_0073c8d0::FUN_00667a00(x, y);
}

unsigned Class_0073b744::FUN_00638df0(int enable)
{
    unsigned was = field_44->field_40 & 1;
    if (!enable && drops())
        field_48->change_bits_called(0x4000, 1);
    field_44->FUN_0062b220(enable);
    if (field_4c)
        field_4c->FUN_0062b220(enable);
    if (field_48)
        field_48->FUN_0062b220(enable);
    return was;
}

int Class_0073b744::FUN_00638e90(int x, int y, int keys)
{
    assign_window(field_50, FUN_00667ca0(x, y));
    if (field_50 && field_50 != field_44)
        return field_50->FUN_00667c90_s17(x, y, keys);
    FUN_005463a0_s26(0);
    FUN_0049bd90()->FUN_005e4480(0, 0);
    return 0;
}

int Class_0073b744::FUN_00638f10(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int Class_0073b744::FUN_00638f40(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int Class_0073b744::FUN_00638f70(int x, int y, int keys)
{
    if (field_50)
        return field_50->FUN_00667c90(x, y, keys);
    return 0;
}

int Class_0073b744::FUN_00638fa0(int key, int b)
{
    if (field_50)
        return field_50->FUN_00630160(key, b);
    return 0;
}

int Class_0073b744::FUN_00638fd0(int key, int b)
{
    if (field_50)
        return field_50->FUN_00630160_s24(key, b);
    return 0;
}

int Class_0073b744::FUN_00639000(int focus)
{
    if (field_44->field_40 & 1)
        return 0;
    if (field_50)
        field_50->FUN_005463a0_s26(focus);
    if (!focus && drops())
        field_48->change_bits(0x4000, 1);
    return 1;
}

Class_0073c8d0 *Class_0073b744::FUN_006390e0(int index)
{
    if (index == 0)
        return field_44;
    if (index == 1) {
        if (field_4c)
            return field_4c;
        return field_48;
    }
    if (index == 2 && field_4c)
        return field_48;
    return 0;
}

Class_0073c8d0 *Class_0073b744::FUN_00639120(int x, int y)
{
    if (!(field_40 & 0x4000)) {
        Class_0073c8d0 *found;
        if (field_4c && (found = field_4c->FUN_00667ca0(x, y)))
            return found;
        if (field_44 && (found = field_44->FUN_00667ca0(x, y)))
            return found;
        if (field_48 && (found = field_48->FUN_00667ca0(x, y)))
            return found;
    }
    return 0;
}

const char *Class_0073b744::FUN_00639180()
{
    return field_44->FUN_0062b510();
}

int Class_0073b744::FUN_00639190(const char *text)
{
    return field_44->FUN_005463a0_s37(text);
}

// A line's text
__forceinline const char *Class_0073b8b0::text(int line)
{
    Type_006fe590::Buffer *held = field_54.field_4[line].field_0;
    held->field_0++;
    const char *text = held->field_c;
    if (held) {
        int left = held->field_0 - 1;
        held->field_0 = left;
        if (left == 0)
            FUN_0071e2bc(held);
    }
    return text;
}

int Class_0073b744::FUN_006391b0(int line)
{
    if (field_48->FUN_00634dc0(line) < 0)
        return -1;
    field_44->FUN_005463a0_s37(field_48->text(line));
    return line;
}

int Class_0073b744::FUN_00639220(int message, int param)
{
    if (message == 0x11) {
        field_44->FUN_005463a0_s37(field_48->text(param < 0 ? -1 - param : param));
        if (param >= 0)
            FUN_005463a0_s26(0);
        send(WM_SIZE, 0);
    }
    return 1;
}

int Class_0073b744::FUN_006392d0(int message, int param)
{
    if (message != WM_PARENTNOTIFY) {
        send(message, 0);
        send(WM_SIZE, 0);
    } else
        FUN_00639370(0, param);
    return 1;
}

int Class_0073b744::FUN_00639370(int value, int last)
{
    if (value == 0 && drops() && !(field_44->field_40 & 1)) {
        field_48->FUN_0062b350(0x4000, ~field_48->field_40 >> 14 & 1);
        if (~field_48->field_40 & 0x4000) {
            FUN_005e4480(field_48, 0);
            if (field_48->field_54.field_8 && field_48->chosen() < 0)
                FUN_006391b0(0);
        }
    }
    return 1;
}

// --- tabs --------------------------------------------------------------------------------

Class_0073b520 *Class_0073b520::FUN_00639410()
{
    construct_control(this);
    construct_window_array(&field_44);
    construct_window_array(&field_58);
    field_6c = -1;
    field_70 = 0;
    keep_vftable(this, &vftable);
    return this;
}

// The destructor of an array of windows, inline
template <class A>
__forceinline void destroy_windows(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        typename A::Element **element = array->field_4;
        for (int count = array->field_8; count--; element++)
            if (*element)
                ((Class_0073d168 *)*element)->FUN_00462c20();
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_0073b520 *Class_0073b520::FUN_00639460(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_70);
    destroy_windows(&field_58);
    destroy_windows(&field_44);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A page shown and the one before it hidden, inline
__forceinline int Class_0073b520::show(int index)
{
    int before = field_6c;
    field_6c = index;
    if (before != -1) {
        field_58.field_4[before]->FUN_0065f2c0();
        field_44.field_4[before]->FUN_00629520(0);
    }
    field_58.field_4[field_6c]->FUN_0065f2c0();
    field_44.field_4[field_6c]->FUN_00629520(1);
    return before;
}

int Class_0073b520::FUN_00639cd0(int index)
{
    int moved = 0;
    int next = -1;
    if (index >= field_58.field_8)
        return 0;
    field_44.remove_at_called(index);
    if (index != field_58.field_8 - 1)
        moved = field_58.field_4[index + 1]->field_20.left - field_58.field_4[index]->field_20.left;
    field_58.remove_at(index);
    if (field_6c == index) {
        if (index != 0)
            next = field_6c - 1;
        else if (field_58.field_8 == 0)
            next = -1;
        else
            // The original's mistake: the pages have moved down already, so
            // it's the one after next, and past the end when one is left
            next = field_6c + 1;
        field_6c = -1;
    }
    for (int i = index; i < field_58.field_8; i++)
        field_58.field_4[i]->FUN_00667b20(-moved, 0);
    if (next >= 0)
        show(next);
    return 1;
}

int Class_0073b520::FUN_00639e80(int index)
{
    return show(index);
}

Class_0073c8d0 *Class_0073b520::FUN_00639ee0(int index)
{
    int page = index / 2;
    if (page >= field_58.field_8)
        return 0;
    if (index % 2) {
        HeldWindow held(field_44.field_4[page]);
        return held.field_0;
    }
    HeldWindow held(field_58.field_4[page]);
    return held.field_0;
}

Class_0073c8d0 *Class_0073b520::FUN_00639f60(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&field_20, point) && field_6c != -1 && !(field_40 & 0x4000))
        return field_44.field_4[field_6c]->FUN_00667ca0(x, y);
    for (int i = 0; i < field_58.field_8; i++)
        if (field_58.field_4[i]->holds(x, y))
            return this;
    return 0;
}

int Class_0073b520::FUN_00639fe0(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90(x, y, keys);
    return 0;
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

int Class_0073b520::FUN_0063a010(int x, int y, int keys)
{
    for (int i = field_58.field_8 - 1; i >= 0; i--)
        if (field_58.field_4[i]->FUN_00667a00(x, y) && send(TCN_SELCHANGING, i)) {
            if (field_6c != i)
                field_58.field_4[i]->field_1c->play(1);
            show(i);
            return 1;
        }
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s17(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a190(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a1c0(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s19(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a1f0(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s20(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a220(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a250(int x, int y, int keys)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00667c90_s22(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a280(int key, int b)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00630160(key, b);
    return 0;
}

int Class_0073b520::FUN_0063a2b0(int key, int b)
{
    if (field_6c >= 0)
        return field_44.field_4[field_6c]->FUN_00630160_s24(key, b);
    return 0;
}

int Class_0073b520::FUN_0063a2e0(int id)
{
    if (field_6c != -1 && !(field_40 & 0x4000) && field_44.field_4[field_6c]->FUN_0062aca0(id))
        return 1;
    for (int i = 0; i < field_58.field_8; i++)
        if (field_58.field_4[i]->FUN_0063a400(id))
            return 1;
    return 0;
}

void Class_0073b520::FUN_0063a350(Class_0073c8d0 *child, int capture)
{
    FUN_0049bd90()->FUN_005e4480(child ? this : 0, capture);
}

Class_0073c8d0 *Class_0073b520::FUN_0063a380(int id)
{
    if (field_3c == id)
        return this;
    for (int i = 0; i < field_44.field_8; i++) {
        Class_0073c8d0 *found = field_44.field_4[i]->FUN_0062a140(id);
        if (found)
            return found;
    }
    return 0;
}

int Class_0073c548::FUN_0063a3d0()
{
    return field_34->field_58.field_4[field_34->field_6c] == this;
}

const char *Class_0073c548::FUN_0063a3f0()
{
    return field_38.field_0->field_c;
}

int Class_0073c548::FUN_0063a400(int id)
{
    if (field_3c != -1 && id == field_3c)
        return field_34->FUN_00667c90_s17((field_20.right + field_20.left) / 2,
                                          (field_20.bottom + field_20.top) / 2, 0);
    return 0;
}

Class_0073c548 *Class_0073c548::FUN_0063a770(unsigned flags)
{
    field_38.release();
    field_38.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- windows in windows ------------------------------------------------------------------

__forceinline void Class_0073c5d0::construct()
{
    FUN_0065efc0();
    field_34.field_0 = 0;
    field_34.init();
    field_38 = 0;
    field_3c = 0;
    field_48 = 0;
    field_50 = 0;
    construct_window_array(&field_54);
    field_68 = 0;
}

Class_0073c5d0 *Class_0073c5d0::FUN_0063a450()
{
    construct();
    keep_vftable(this, &vftable);
    return this;
}

Class_0073c5d0 *Class_0073c5d0::FUN_0063a4a0(int a, Class_0073c898 *look)
{
    construct();
    set_vftable(this, &vftable);
    if (!look)
        look = DAT_00a3d2ec[21];
    FUN_00627070(a, look);
    return this;
}

int Class_0073c5d0::FUN_0063a510(unsigned style, const RECT *rect, Class_0073c898 *look)
{
    return FUN_00626f20(style, rect, look ? look : DAT_00a3d2ec[21]);
}

Class_0073c8d0 *Class_0073c5d0::FUN_0062f4c0()
{
    return field_68;
}

void Class_0073c5d0::FUN_0063a540(Class_0073c8d0 *child, int capture)
{
    Class_0073c8d0 *held = field_50;
    if (held)
        ++held->field_4;
    if (child && child == field_50) {
        if (capture)
            field_48 |= 0x400000;
        else
            field_48 &= ~0x400000;
        FUN_0049bd90()->FUN_005e4480(this, capture);
    } else {
        if (field_50)
            field_50->FUN_005463a0_s26(0);
        Class_0073c8d0 *before = held;
        held = child;
        if (child)
            ++child->field_4;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                field_48 |= 0x400000;
            else
                field_48 &= ~0x400000;
            assign_window(field_50, child);
            FUN_0049bd90()->FUN_005e4480(this, capture);
            field_50->FUN_005463a0_s26(1);
        } else if (field_50) {
            field_48 &= ~0x800000;
            FUN_0049bd90()->FUN_005e4480(0, 0);
            clear_slot(field_50);
        }
    }
    if (held)
        held->give_up();
}

// Shown or hidden: whether it was hidden, 0 for one that's not made
int Class_0073c5d0::FUN_0063a690(int show)
{
    return show_window(show);
}

int Class_0073c5d0::FUN_0063a6f0(int message, int id, int param)
{
    return field_68->outermost()->FUN_0062aff0(message, id, param);
}

// The same, for a window in none
int Class_0073be14::FUN_0062f510(int show)
{
    return show_window(show);
}

// Its children drawn
void Class_0073be14::FUN_0062f4d0(int a)
{
    int index = 0;
    for (Class_0073c8d0 *child = FUN_005463a0(0); child; child = FUN_005463a0(index)) {
        child->FUN_00667640(a & ~2);
        index++;
    }
}

Class_0073b1bc *Class_0073b1bc::FUN_0062f410(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_windows(&field_54);
    let_go_window(field_50);
    field_34.release();
    field_34.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- tips ----------------------------------------------------------------------------------

Class_0073c668 *Class_0073c668::FUN_0063a730()
{
    FUN_0065efc0();
    field_34 = 0xffffffff;
    field_38.field_0 = 0;
    field_38.init();
    field_3c.left = 0;
    field_3c.top = 0;
    field_3c.right = 0;
    field_3c.bottom = 0;
    keep_vftable(this, &vftable);
    return this;
}

int Class_0073c668::FUN_0063a7c0(const char *text, Class_0073badc *control, int align,
                                 Class_0073c898 *look, const RECT *place)
{
    if (FUN_0063a850(text, &control->field_20, align, look, place, control)) {
        if (this)
            assign_window(control->field_38, this);
        else
            clear_slot(control->field_38);
        return 1;
    }
    return 0;
}

int Class_0073c668::FUN_0063a850(const char *text, const RECT *over, int align,
                                 Class_0073c898 *look, const RECT *place, Class_0073c8d0 *control)
{
    RECT rect = { 0, 0, 0, 0 };
    if (!look)
        look = DAT_00a3d2ec[19];
    field_3c = *over;
    field_38.assign(text);
    field_58 = -1;
    field_4c = control;
    Type_006cde90 found;
    SIZE size = FUN_00665980(text, 0, look->font_called(found), -1, 0);
    if (!place)
        place = over;
    rect.left = place->left;
    rect.top = place->top;
    rect.right = size.cx - look->field_8 + rect.left;
    rect.bottom = size.cy - look->field_c + rect.top;
    field_34 = 0xc000;
    if (align == 1)
        field_34 = 0x4000c000;
    else if (align == 0)
        field_34 = 0xc000;
    else if (align == 2)
        field_34 = 0x2000c000;
    if (!Class_0073c8d0::FUN_0065f100(&rect, look))
        return 0;
    int last = DAT_00a3d2b0.field_8;
    if (last >= DAT_00a3d2b0.field_8)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.field_4[last], this);
    give_up();
    FUN_0065f2c0();
    return 1;
}

int Class_0073c668::FUN_0063aa60()
{
    field_34 &= ~0x8000;
    FUN_00668980(this);
    return 1;
}

int Class_0073c668::FUN_0063aa80()
{
    field_34 &= ~0x8000;
    return 1;
}

int Class_0073c668::FUN_0063aa90()
{
    return field_34 & 0x4000 ? -1 : 0;
}

int Class_0073c668::FUN_0063aaa0(DWORD ticks)
{
    if (!(field_34 & 0x10000)) {
        int y = DAT_00a3d534 / 8;
        int x = DAT_00a3d530 / 8;
        POINT point = { x, y };
        if (PtInRect(&field_3c, point) && (!field_4c || FUN_00668150(x, y) == field_4c)) {
            if (field_58 == -1) {
                field_50 = x;
                field_58 = ticks;
                field_54 = y;
                return 1;
            }
            if (field_58 < ticks) {
                if (field_34 & 0x4000) {
                    int below = (int)(DAT_00a3d2dc * 24.0f);
                    field_34 &= ~0x4000;
                    // Below the mouse, or above it where there's no room
                    if (field_20.bottom - field_20.top + below + y > DAT_00a3d23c)
                        below = field_20.top - field_20.bottom;
                    y += below;
                    if (field_20.right - field_20.left + x > DAT_00a3d238)
                        x = field_20.left - field_20.right + DAT_00a3d238;
                    FUN_00667b20(x - field_20.left, y - field_20.top);
                    FUN_0065f2c0();
                }
            } else if (x != field_50 || y != field_54) {
                field_50 = x;
                field_58 = ticks;
                field_54 = y;
            }
            return 1;
        }
    }
    if (field_58 != -1) {
        field_58 = -1;
        if (!(field_34 & 0x4000)) {
            field_34 |= 0x4000;
            FUN_0065f2c0();
        }
    }
    return 1;
}

int Class_0073c668::FUN_0063ac00()
{
    return field_34 & 0x8000;
}

int Class_0073c668::FUN_0063ac10(int on)
{
    turn(on);
    return 1;
}

unsigned Class_0073c668::FUN_0063ac70()
{
    unsigned flags = 0;
    if (!(field_34 & 0x40000000))
        flags = field_34 & 0x20000000 ? 8 : 4;
    return flags;
}

// --- buttons --------------------------------------------------------------------------------

Class_0073b264 *Class_0073b264::FUN_0062f570(unsigned flags)
{
    set_vftable(this, &vftable);
    Class_0073c8d0 **end = &field_4c[4];
    int count = 4;
    do {
        end--;
        let_go_window(*end);
    } while (--count);
    let_go_window(field_48);
    keep_vftable(this, &Class_0073ba34::vftable);
    field_44.release();
    field_44.field_0 = 0;
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073b264::FUN_0062e230(int message, int param)
{
    return send(message, param);
}

Class_0073b744 *Class_0073bed0::FUN_0062f630()
{
    return field_60;
}

void Class_0073bed0::FUN_0062f640(int message, int param)
{
    field_60->FUN_00639370(message, param);
}

// --- the windows' arrays ---------------------------------------------------------------------

// The same with the elements let go inline
template <class Window>
__forceinline void let_go_windows(Window **element, int count)
{
    for (; count--; element++)
        let_go_window(*element);
}

template <class A>
__forceinline void destroy_windows_inline(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->field_4) {
        let_go_windows(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_0073b254 *Class_0073b254::FUN_0063b000(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073b5d8 *Class_0073b5d8::FUN_0063b1c0(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073b5c8 *Class_0073b5c8::FUN_0063b240(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
