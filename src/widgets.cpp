// The controls: sliders, scroll bars, progress bars, lists, texts to edit,
// combo boxes, tabs, tips and the windows in windows (src/widgets.h).
#include <windows.h>
#include <commctrl.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "controls.h"
#include "port.h"

// The mouse, in eighths of a pixel, and the screen's size
extern "C" int DAT_00a3d530;
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d238;
extern "C" int DAT_00a3d23c;
extern "C" float DAT_00a3d2dc;          // the dialogs' scale, down

// The windows shown, the last the topmost
extern "C" Class_0073c8d0 *__stdcall FUN_00668150(int x, int y);    // the topmost at a point, or 0
extern "C" void __stdcall FUN_00668980(Class_0073c8d0 *window);      // taken from them

// Placed for its control, and drawn
__forceinline int Class_0073c02c::put(Class_0073c8d0 *control, int left, int top, int right,
                                      int bottom, Class_0073c898 *look)
{
    field_58 = control;
    RECT rect;
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    return place(rect, look, 0);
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
    return field_58->FUN_0049bd90_s10();
}

Class_0073c8d0 *Class_0073c02c::FUN_006301b0()
{
    return field_58;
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
    let_go_window(field_68);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073bf7c::FUN_0062f6d0()
{
    set_vftable(this, &vftable);
    let_go_window(field_68);
    destroy_control(this);
}

int Class_0073bf7c::FUN_0062f720(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look, Class_0073c898 *thumb, unsigned where)
{
    RECT whole;
    field_6c = 0;
    Class_0073c02c *part = new_part<Class_0073c02c>();
    if (field_68)
        field_68->FUN_00462c20();
    field_68 = part;
    if (flags & 0x10000) {
        if (!FUN_0062b080(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = height(look->piece(0, 1)) + field_20.top;
        int end = field_20.bottom - height(look->piece(0, 2));
        field_70 = end - height(thumb->piece(0, 0)) - start;
        field_74 = start;
        int last = height(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)field_68;
        place.FUN_005d6b60();
        made->field_58 = this;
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
        field_70 = end - width(thumb->piece(0, 0)) - start;
        field_74 = start;
        int last = width(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)field_68;
        place.FUN_005d6b60();
        made->field_58 = this;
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
        return field_68;
    return 0;
}

int Class_0073bf7c::FUN_0062fb10(int x, int y)
{
    if (field_64 & 0x10000)
        field_74 += y;
    else
        field_74 += x;
    return 1;
}

int Class_0073bf7c::FUN_0062fb50(int x, int y)
{
    int on;
    if (field_64 & 0x10000) {
        if (y < field_74)
            on = 1;
        else if (y < field_68->field_20.top)
            on = 2;
        else if (y < field_68->field_20.bottom)
            on = 0;
        else if (y >= height(field_68->field_20) + field_70 + field_74)
            on = -1;
        else
            on = -2;
    } else {
        if (x < field_74)
            on = 1;
        else if (x < field_68->field_20.left)
            on = 2;
        else if (x < field_68->field_20.right)
            on = 0;
        else if (x >= width(field_68->field_20) + field_70 + field_74)
            on = -1;
        else
            on = -2;
    }
    if (magnitude(on) == 2 && field_64 & 0x20000)
        on = on > 0 ? 1 : -1;
    return on;
}

int Class_0073bf7c::FUN_0062fc00(int x, int y, int keys)
{
    if (field_64 & 1)
        return 0;
    int on = field_78 = FUN_0062fb50(x, y);
    if (magnitude(on) == 2) {
        float at;
        if (field_64 & 0x10000)
            at = (float)(y - height(field_68->field_20) / 2 - field_74);
        else
            at = (float)(x - width(field_68->field_20) / 2 - field_74);
        if (at < 0)
            at = 0;
        float range = (float)field_70;
        if (at > range)
            at = range;
        at = FUN_00630150(at / range, 0);
        field_6c = -1;
        put(at);
        FUN_00630160_s43(field_6c, 1);
    } else
        FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

int Class_0073bf7c::FUN_0062fd70(int x, int y, int keys)
{
    int captured;
    if (FUN_0049bd90()->FUN_005463a0_s28(&captured) == this && captured) {
        if (field_78 == 0) {
            float at;
            if (field_64 & 0x10000)
                at = (float)(field_68->field_20.top - field_74);
            else
                at = (float)(field_68->field_20.left - field_74);
            at = FUN_00630150(at / field_70, 0);
            field_6c = -1;
            put(at);
        }
        FUN_00630160_s43(field_6c, 1);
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
        if (field_78 == 0) {
            // The control's breadth, for the thumb's length
            float at;
            int size = field_64 & 0x10000 ? width(field_20) : height(field_20);
            if (field_64 & 0x10000) {
                if (y - size / 2 < field_74) {
                    field_68->FUN_00667b20(0, field_74 - field_68->field_20.top);
                    FUN_00630160_s43(0, 0);
                } else if (y - size / 2 > field_70 + field_74) {
                    field_68->FUN_00667b20(0, field_70 - field_68->field_20.top + field_74);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(y - size / 2 - field_74) / field_70, 0);
                    field_68->FUN_00667b20(0, (int)(field_70 * at + field_74
                                                    - field_68->field_20.top));
                    FUN_00630160_s43(at, 0);
                }
            } else {
                if (x - size / 2 < field_74) {
                    field_68->FUN_00667b20(field_74 - field_68->field_20.left, 0);
                    FUN_00630160_s43(0, 0);
                } else if (x - size / 2 > field_70 + field_74) {
                    field_68->FUN_00667b20(field_70 - field_68->field_20.left + field_74, 0);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(x - size / 2 - field_74) / field_70, 0);
                    field_68->FUN_00667b20((int)(field_70 * at + field_74
                                                 - field_68->field_20.left), 0);
                    FUN_00630160_s43(at, 0);
                }
            }
        } else if ((field_78 == 1 || field_78 == -1) && on == field_78) {
            put(FUN_00630150(field_6c, field_78));
            FUN_00630160_s43(field_6c, 0);
        }
        return -1;
    }
    return -1;
}

float Class_0073bf7c::FUN_00630150(float at, int step)
{
    return at;
}

// --- scroll bars ------------------------------------------------------------

Class_0073b7fc *Class_0073b7fc::FUN_006301c0()
{
    construct_control(this);
    field_68 = 0;
    field_7c = 0;
    field_80 = 0;
    keep_vftable(this, &vftable);
    field_84 = 100;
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
    if (value < field_80 || value > field_84)
        return 0;
    if (field_7c != value) {
        field_7c = value;
        put((float)(value - field_80) / (field_84 - field_80));
        if (redraw)
            FUN_0065f2c0();
    }
    return 1;
}

void Class_0073b7fc::FUN_006303e0(int low, int high, int redraw)
{
    field_80 = low;
    field_84 = high;
    if (low >= high) {
        if (!(field_64 & 1) && !(field_64 & 0x4000)) {
            field_64 |= 0x4000;
            FUN_0065f2c0();
        }
        return;
    }
    if (field_7c < low)
        field_7c = low;
    if (field_7c > high)
        field_7c = high;
    put((float)(field_7c - low) / (high - low));
    if (redraw)
        FUN_0065f2c0();
}

float Class_0073b7fc::FUN_006304c0(float at, int step)
{
    float range = (float)(field_84 - field_80);
    int value = (int)(range * at + field_80 + 0.5);
    if (step == 1) {
        if (value > field_80)
            value--;
    } else if (step == -1) {
        if (value < field_84)
            value++;
    }
    return (value - field_80) / range;
}

void Class_0073b7fc::FUN_00630530(float at, int last)
{
    field_7c = (int)((field_84 - field_80) * at + field_80 + 0.5);
    FUN_00630580(field_7c, last);
}

int Class_0073b7fc::FUN_00630580(int value, int last)
{
    if (field_60 != -1)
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
    field_68 = 0;
    field_7c = 0;
    field_80 = 0;
    field_84 = 100;
    field_98 = 0;
    field_90 = 0;
    set_vftable(this, &vftable);
    field_94 = 100;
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
    if (field_98 < low)
        field_98 = low;
    if (field_98 > high)
        field_98 = high;
    field_90 = low;
    field_94 = high;
    if (put)
        Class_0073bf7c::put((float)(field_98 - low) / (high - low));
}

void Class_0073b690::FUN_006307c0(int value)
{
    field_98 = value;
    put((float)(value - field_90) / (field_94 - field_90));
}

float Class_0073b690::FUN_00630860(float at, int step)
{
    float range = (float)(field_94 - field_90);
    int value = (int)(range * at + field_90 + 0.5);
    if (step == 1) {
        if (value > field_90)
            value--;
    } else if (step == -1) {
        if (value < field_94)
            value++;
    }
    return (value - field_90) / range;
}

int Class_0073b690::FUN_006308d0(float at, int last)
{
    int value = (int)((field_94 - field_90) * at + field_90 + 0.5);
    field_98 = value;
    if (field_60 != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

// --- progress bars ------------------------------------------------------------

Class_0073b5e8 *Class_0073b5e8::FUN_00630960()
{
    construct_control(this);
    field_68 = 0;
    field_74 = 0;
    field_6c = 0;
    keep_vftable(this, &vftable);
    field_70 = 100;
    field_78 = 1;
    return this;
}

Class_0073b5e8 *Class_0073b5e8::FUN_006309a0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_68);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- controls with scroll bars ------------------------------------------------

Class_0073c134 *Class_0073c134::FUN_00630e60()
{
    construct_control(this);
    field_68 = 0;
    field_6c = 0;
    field_70 = 0;
    field_74 = 0;
    keep_vftable(this, &vftable);
    return this;
}

__forceinline void Class_0073c134::destroy()
{
    set_vftable(this, &vftable);
    let_go_window(field_74);
    let_go_window(field_70);
    let_go_window(field_6c);
    let_go_window(field_68);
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

template <class T>
__forceinline void clear_slot_called(T *&slot)
{
    Class_0073c8d0 *none = 0;
    if (slot)
        slot->FUN_00462c20();
    slot = (T *)none;
}

__forceinline Class_0073c26c *new_bar()
{
    Class_0073c26c *bar = (Class_0073c26c *)FUN_006f32e0(sizeof *bar);
    if (bar) {
        bar->FUN_006301c0();
        bar->field_88 = 0;
        set_vftable(bar, &Class_0073c26c::vftable);
        return bar;
    }
    return 0;
}

// Made for a control, which has the only reference to it: its window's list
// lets go of it
__forceinline int Class_0073c26c::make(unsigned flags, RECT rect, Class_0073c8d0 *window,
                                       Class_0073c134 *control, Class_0073c898 *look)
{
    field_88 = control;
    if (!FUN_006301f0(flags, &rect, window, -1, look))
        return 0;
    ++field_4;
    ((Class_0073b1bc *)window)->FUN_00629300(this);
    return 1;
}

// The corner put between two bars
__forceinline int Class_0073c1e8::make(RECT rect, Class_0073c8d0 *control, Class_0073c898 *look)
{
    if (!look)
        look = DAT_00a3d2ec[12];
    field_58 = control;
    rect.bottom = rect.top + look->field_c;
    rect.right = rect.left + look->field_8;
    if (!Class_0073c8d0::FUN_0065f100(&rect, look))
        return 0;
    FUN_0065f2c0();
    return 1;
}

// A bar is made when its range isn't empty, or when the control always has
// it; the other bar, if it's there, is made again to leave room for it, and
// the corner between them. Without a range it's taken away, or disabled. The
// other's old lowest value is compared with the range's highest, which looks
// like a slip.
int Class_0073c134::FUN_00631020(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!field_68 && (low < high || field_64 & 0x20000) && !(field_64 & 0x80000)) {
        Class_0073c898 *look = DAT_00a3d2ec[field_1c->called_values(0, 2)[0]];
        Class_0073c898 *upright = DAT_00a3d2ec[field_1c->called_values(0, 2)[1]];
        // None if there's no room for it
        if (!field_6c && height(FUN_006676d0()) <= look->field_c)
            return 0;
        if (field_6c && height(FUN_006676d0()) <= upright->field_c + look->field_c)
            return 0;
        rect.left = field_20.left + width(field_1c->piece(0, 3));
        rect.bottom = field_20.bottom - height(field_1c->piece(0, 2));
        if (field_6c)
            rect.right = field_6c->field_20.left;
        else
            rect.right = field_20.right - width(field_1c->piece(0, 4));
        rect.top = rect.bottom - look->field_c;
        take_called(field_68, (Class_0073b7fc *)new_bar());
        Class_0073c26c *bar = (Class_0073c26c *)field_68;
        bar->make(0x90000000, rect, field_58, this, look);
        if (field_6c) {
            first = field_6c->field_80;
            last = field_6c->field_84;
            value = field_6c->field_7c;
            int disabled = field_6c->field_64 & 1;
            rect = field_6c->field_20;
            rect.bottom = field_68->field_20.top;
            take_called(field_6c, (Class_0073b7fc *)new_bar());
            ((Class_0073c26c *)field_6c)->make(0x90000001, rect, field_58, this, 0);
            field_6c->FUN_006303e0(first, last, 1);
            field_6c->set_called(value);
            field_6c->change_bits_called(1, disabled);
            if (first >= high)
                field_6c->change_bits_called(1, 1);
            take_called(field_70, (Class_0073c8d0 *)new_part<Class_0073c1e8>());
            rect.top = field_68->field_20.top;
            rect.left = field_6c->field_20.left;
            look = DAT_00a3d2ec[field_1c->called_values(0, 2)[2]];
            Class_0073c1e8 *corner = (Class_0073c1e8 *)field_70;
            corner->make(rect, this, look);
        }
    }
    if (field_68 && low < high) {
        field_68->change_bits_called(1, 0);
        field_68->FUN_006303e0(low, high, 1);
    }
    if (field_68 && low >= high) {
        if (field_64 & 0x20000) {
            field_68->set_called(0);
            field_68->change_bits_called(1, 1);
        } else {
            clear_slot_called(field_68);
            if (field_6c) {
                clear_slot_called(field_70);
                first = field_6c->field_80;
                last = field_6c->field_84;
                value = field_6c->field_7c;
                rect = field_6c->field_20;
                rect.bottom = field_20.bottom - height(field_1c->freed_piece(0, 2));
                take_called(field_6c, (Class_0073b7fc *)new_bar());
                Class_0073c898 *look = DAT_00a3d2ec[field_1c->freed_values(0, 2)[1]];
                Class_0073c26c *upright = (Class_0073c26c *)field_6c;
                upright->make(0x90000001, rect, field_58, this, look);
                field_6c->FUN_006303e0(first, last, 1);
                field_6c->set_called(value);
            }
        }
    }
    return 1;
}

// The bar across is made again as an upright one when this one goes: the
// original's slip
int Class_0073c134::FUN_00631710(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!field_6c && (low < high || field_64 & 0x10000) && !(field_64 & 0x40000)) {
        Class_0073c898 *across = DAT_00a3d2ec[field_1c->called_values(0, 2)[0]];
        Class_0073c898 *look = DAT_00a3d2ec[field_1c->called_values(0, 2)[1]];
        // The bar across goes if there's no room for both
        if ((!field_6c && height(FUN_006676d0()) <= across->field_c)
            || (field_6c && height(FUN_006676d0()) <= look->field_c + across->field_c)) {
            clear_slot_called(field_68);
            clear_slot_called(field_70);
        }
        look = DAT_00a3d2ec[field_1c->called_values(0, 2)[1]];
        FUN_006676d0();
        if (height(FUN_006676d0()) < look->field_c)
            clear_slot_called(field_68);
        rect = FUN_006676d0();
        rect.left = rect.right - look->field_8;
        take_called(field_6c, (Class_0073b7fc *)new_bar());
        Class_0073c26c *bar = (Class_0073c26c *)field_6c;
        bar->make(0x90000001, rect, field_58, this, look);
        if (field_68) {
            first = field_68->field_80;
            last = field_68->field_84;
            value = field_68->field_7c;
            int disabled = field_68->field_64 & 1;
            rect = field_68->field_20;
            rect.right = field_6c->field_20.left;
            take_called(field_68, (Class_0073b7fc *)new_bar());
            ((Class_0073c26c *)field_68)->make(0x90000000, rect, field_58, this, 0);
            field_68->FUN_006303e0(first, last, 1);
            field_68->set_called(value);
            field_68->change_bits_called(1, disabled);
            if (first >= high)
                field_6c->change_bits_called(1, 1);
            take_called(field_70, (Class_0073c8d0 *)new_part<Class_0073c1e8>());
            rect.top = field_68->field_20.top;
            rect.left = field_6c->field_20.left;
            look = DAT_00a3d2ec[field_1c->called_values(0, 2)[2]];
            Class_0073c1e8 *corner = (Class_0073c1e8 *)field_70;
            corner->make(rect, this, look);
        }
    }
    if (field_6c && low < high) {
        field_6c->change_bits_called(1, 0);
        field_6c->FUN_006303e0(low, high, 1);
    }
    if (field_6c && low >= high) {
        if (field_64 & 0x10000) {
            field_6c->set_called(0);
            field_6c->change_bits_called(1, 1);
        } else {
            clear_slot_called(field_6c);
            if (field_68) {
                clear_slot_called(field_70);
                first = field_68->field_80;
                last = field_68->field_84;
                value = field_68->field_7c;
                rect = field_68->field_20;
                rect.right = field_20.right - width(field_1c->freed_piece(0, 4));
                take_called(field_68, (Class_0073b7fc *)new_bar());
                Class_0073c898 *look = DAT_00a3d2ec[field_1c->freed_values(0, 2)[0]];
                Class_0073c26c *across = (Class_0073c26c *)field_68;
                across->make(0x90000001, rect, field_58, this, look);
                field_68->FUN_006303e0(first, last, 1);
                field_68->set_called(value);
            }
        }
    }
    return 1;
}

Class_0073c8d0 *Class_0073c134::FUN_00631e00(int index)
{
    switch (index) {
    case 0:
        return *(field_68 ? &field_68 : &field_6c);
    case 1:
        if (field_68) {
            if (field_6c)
                return field_6c;
        }
        return 0;
    case 2:
        return field_70;
    }
    return 0;
}

Class_0073c8d0 *Class_0073c134::FUN_00631e50(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&field_20, point) && !(field_64 & 0x4001)) {
        Class_0073c8d0 *found;
        if (field_6c && (found = field_6c->FUN_00667ca0(x, y)))
            return found;
        if (field_68 && (found = field_68->FUN_00667ca0(x, y)))
            return found;
        return this;
    }
    return 0;
}

void Class_0073c134::FUN_00631eb0(Class_0073b7fc *bar, int value, int last)
{
    if (field_6c == bar)
        FUN_00630160_s44(value, last);
    else
        FUN_00630160_s43(value, last);
}

int Class_0073c134::FUN_00631ee0(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s18(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(this, 0);
    return 0;
}

int Class_0073c134::FUN_00631f20(int focus)
{
    HeldWindow child;
    if (!focus) {
        if (field_74) {
            child.set(field_74);
            child.field_0->FUN_005463a0_s26(0);
            clear_slot(field_74);
        }
    } else if (field_74) {
        child.set(field_74);
        child.field_0->FUN_005463a0_s26(1);
    }
    return 1;
}

Class_0073c8d0 *Class_0073c134::FUN_00631fa0(int *captured)
{
    *captured = 1;
    return field_74;
}

void Class_0073c134::FUN_00631fc0(Class_0073c8d0 *child, int capture)
{
    if (child)
        assign_window(field_74, child);
    else
        clear_slot(field_74);
    FUN_0049bd90()->FUN_005e4480(this, capture);
}

RECT Class_0073c134::FUN_00632030()
{
    RECT rect = Class_0073c8d0::FUN_006676d0();
    if (field_6c)
        rect.right = field_6c->field_20.left;
    if (field_68)
        rect.bottom = field_68->field_20.top;
    return rect;
}

void Class_0073c134::FUN_00632080(RECT *rect)
{
    Class_0073c8d0::FUN_00667850(rect);
    if (field_6c)
        rect->right = field_6c->field_20.left;
    if (field_68)
        rect->bottom = field_68->field_20.top;
}

// --- a list's lines -------------------------------------------------------------

Class_0073c320 *Class_0073c320::FUN_006320f0(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_58.release();
    field_58.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

const WCHAR *Class_0073c320::FUN_00632140()
{
    return field_58.field_0->field_c;
}

unsigned Class_0073c320::FUN_00632150()
{
    return ((field_60 & 0x10000) | 0x28400) >> 10 | (field_60 & 0x20000 ? 8 : 4)
           | (field_5c & 0x3ff) << 12;
}

int Class_0073c320::FUN_00632190()
{
    if (field_60 & 0x4000)
        return -1;
    return field_60 & 0x3fff;
}

// --- lists ----------------------------------------------------------------------

__forceinline Class_0073c134 *construct_scrolled(Class_0073c134 *control)
{
    construct_control(control);
    control->field_68 = 0;
    control->field_6c = 0;
    control->field_70 = 0;
    control->field_74 = 0;
    return control;
}

Class_0073b8b0 *Class_0073b8b0::FUN_006321b0()
{
    construct_scrolled(this);
    construct_window_array(&field_78);
    construct_window_array(&field_8c);
    construct_window_array(&field_a0);
    construct_window_array(&field_b4);
    field_c8 = -1;
    construct_window_array(&field_cc);
    field_e0 = 0;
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
        field_64 |= 0x8000000;
    else
        field_64 &= ~0x8000000;
}

unsigned Class_0073b8b0::FUN_00632500(int enable)
{
    if (!enable && field_64 & 2)
        FUN_005e4480(0, 0);
    unsigned was = field_64 & 1;
    set_bits(!enable ? field_64 | 1 : field_64 & ~1);
    return was;
}

__forceinline void Class_0073c134::focus_on(Class_0073c8d0 *child)
{
    if (child)
        assign_window(field_74, child);
    else
        clear_slot(field_74);
}

void Class_0073b8b0::FUN_006325b0(Class_0073c8d0 *child, int capture)
{
    focus_on(child);
    if (!(field_64 & 0x2000000) && !child)
        FUN_0049bd90()->FUN_005e4480(0, 0);
    else
        FUN_0049bd90()->FUN_005e4480(this, capture);
}

Class_0073c8d0 *Class_0073b8b0::FUN_00632650(int index)
{
    if (index < field_cc.field_8) {
        HeldWindow line;
        line.set(field_cc.field_4[index]);
        return line.field_0;
    }
    index -= field_cc.field_8;
    switch (index) {
    case 0:
        return *(field_68 ? &field_68 : &field_6c);
    case 1:
        if (field_68) {
            if (field_6c)
                return field_6c;
        }
        return 0;
    case 2:
        return field_70;
    }
    return 0;
}

// The same with the look-up a call too
__forceinline Type_0065de70 *Class_0073c898::called_font(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.FUN_004961e0(state, &found.field_0);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same with the font's index asked for by a call
// MFC's DestructElements of plain elements: nothing done to each
template <class T>
__forceinline void pass_elements(T *elements, int count)
{
    for (; count--; elements++)
        ;
}

// MFC's InsertAt for the lines' bytes, inline
__forceinline void insert_at(Class_00751cc0 &bytes, int index, BYTE value, int count)
{
    if (index >= bytes.field_8) {
        bytes.FUN_0063acb0(index + count, -1, 1);
    } else {
        int size = bytes.field_8;
        bytes.FUN_0063acb0(size + count, -1, 1);
        pass_elements(&bytes.field_4[size], count);
        FUN_0071eb10(&bytes.field_4[index + count], &bytes.field_4[index], size - index);
        construct_elements(&bytes.field_4[index], count);
    }
    for (; count; count--)
        bytes.field_4[index++] = value;
}

__forceinline void remove_at(Class_00751cc0 &bytes, int index)
{
    int move = bytes.field_8 - (index + 1);
    pass_elements(&bytes.field_4[index], 1);
    if (move)
        memcpy(&bytes.field_4[index], &bytes.field_4[index + 1], move);
    bytes.field_8--;
}

// A new line, with the empty text
__forceinline Class_0073c320 *new_line()
{
    Class_0073c320 *line = (Class_0073c320 *)FUN_006f32e0(sizeof *line);
    if (line) {
        line->FUN_0065efc0();
        line->field_58.field_0 = 0;
        line->field_58.init();
        set_vftable(line, &Class_0073c320::vftable);
        return line;
    }
    return 0;
}

// What it shows, its color's index and how it's drawn (field_40's bits 26
// and 27 of its list), and where
__forceinline void Class_0073c320::show(const RECT *rect, Class_0073c898 *look, const WCHAR *text,
                                       int hidden, BYTE data, unsigned tabs, unsigned plain,
                                       int across)
{
    field_58.assign(text);
    field_5c = across;
    field_60 = (hidden ? 0 : 1) | 0x8001 | (plain ? 0x20000 : 0) | (tabs ? 0x10000 : 0) | (data | 0x80) << 8;
    Class_0073c320::FUN_0065f100(rect, look);
}

// The array of a list's strings: MFC's InsertAt with a count of one, inline
__forceinline void insert_at(LSClass_00759cf0 &texts, int index, LSType_00715ff0 &text)
{
    int size = texts.field_8;
    if (index >= size) {
        texts.FUN_004095a0(index + 1, -1, 1);
    } else {
        texts.FUN_004095a0(size + 1, -1, 1);
        FUN_006ffd10(&texts.field_4[size], 1);
        FUN_0071eb10(&texts.field_4[index + 1], &texts.field_4[index],
                     (size - index) * sizeof *texts.field_4);
        FUN_006ffcf0(&texts.field_4[index], 1);
    }
    texts.field_4[index].ref(&text);
}

// And of the room each of them takes
__forceinline void insert_at(LSClass_00759ce0 &sizes, int index, const SIZE &size)
{
    int count = sizes.field_8;
    if (index >= count) {
        sizes.LS_0067ece0(index + 1, -1, 1);
    } else {
        sizes.LS_0067ece0(count + 1, -1, 1);
        FUN_0071eb10(&sizes.field_4[index + 1], &sizes.field_4[index],
                     (count - index) * sizeof *sizes.field_4);
        memset(&sizes.field_4[index], 0, sizeof *sizes.field_4);
    }
    sizes.field_4[index] = size;
}

// How many lines there are from the first shown to the one that goes over the
// place's bottom, or to the last; and how high they are together. All in the
// font of the lines' look, whatever its state
int Class_0073b8b0::LS_006401e0(int *room)
{
    Class_0073c898 *look = DAT_00a3d2ec[field_1c->found_values_freed(0, 2)[3]];
    int lines = 0;
    int all = 0;
    while (all <= height(FUN_006676d0()) && field_e0 + lines < field_78.count()) {
        SIZE size = FUN_00665980(field_78.at(field_e0 + lines).chars(), field_64 >> 20 & 0x40,
                                 look->found_font_freed(0), (WORD)(size_t)room, 0);
        lines++;
        all += size.cy;
    }
    if (room)
        *room = all;
    return lines;
}

// The bar at its side made when a line doesn't fit, or let go of when they all
// do: whether either was
__forceinline int Class_0073b8b0::bar_changed()
{
    int lines = LS_006401e0(0);
    if (!(field_64 & 0x10000) && !field_6c && lines < field_78.count()) {
        FUN_00631710(0, field_78.count() - lines - 1);
        return 1;
    }
    if (!(field_64 & 0x10000) && field_6c && lines == field_78.count()) {
        if (field_6c)
            field_6c->FUN_00462c20();
        field_6c = 0;
        return 1;
    }
    return 0;
}

// A line of those on the screen as its text is, not selected
__forceinline void Class_0073b8b0::show_line(int index, const RECT *client, Class_0073c898 *look,
                                             BYTE data)
{
    field_cc.at(index)->show(client, look, field_78.at(field_e0 + index).chars(), 0, data,
                             field_64 & 0x4000000, field_64 & 0x8000000,
                             window_in(field_68) ? field_68->at() : 0);
    field_cc.at(index)->FUN_0065f2c0();
}

// The line's put where it belongs when the list is sorted; else where it's
// asked for. The bars are made or given a longer range, the lines on the
// screen moved down, and the new one shown if it's among them. 0 if the line
// is before the first or after the last
int Class_0073b8b0::FUN_006326d0(int line, const WCHAR *text, BYTE data)
{
    RECT client = { 0, 0, 0, 0 };
    int remade = 0;
    int again;
    int i;
    if (line < 0 || line > field_78.count())
        return 0;
    Class_0073c898 *look = DAT_00a3d2ec[field_1c->freed_values(0, 2)[3]];
    SIZE size = FUN_00665980(text, field_64 >> 20 & 0x40, look->called_font(0), 0, 0);
    int widest = size.cx;
    int room = 0;
    int lines = LS_006401e0(&room);
    client = FUN_006676d0();
    do {
        again = 0;
        if (field_78.count() + 1 > lines) {
            if (field_6c) {
                FUN_00631710(0, field_78.count() - lines + 2);
            } else if (!(field_64 & 0x40000)
                       && (field_64 & 0x10000 || lines < field_78.count()
                           || size.cy + room >= height(FUN_006676d0()))) {
                FUN_00631710(0, 1);
                client = FUN_006676d0();
                again = remade = 1;
                for (i = 0; i < field_8c.field_8; i++)
                    if (field_8c.field_4[i].cx > widest)
                        widest = field_8c.field_4[i].cx;
            }
        }
        if (widest > width(client)) {
            if (field_68) {
                int over = widest - width(client);
                if (over > field_68->field_84 || field_68->is_disabled() && over > 0)
                    FUN_00631020(field_68->field_80, over);
            } else if (!(field_64 & 0x80000)) {
                FUN_00631020(0, widest - width(client));
                client = FUN_006676d0();
                again = remade = 1;
            }
        }
    } while (again);
    if (field_64 & 0x400000) {
        for (i = 0; i < field_78.count(); i++)
            if (wcscmp(field_78.at(i).chars(), text) > 0)
                break;
        line = i;
    }
    {
        LSType_00715ff0 kept;
        kept.make(text);
        insert_at(field_78, line, kept);
        kept.release();
    }
    insert_at(field_8c, line, size);
    insert_at(field_b4, line, data, 1);
    if (field_c8 >= line)
        field_c8++;
    if ((int)(field_64 & 0x300000) >= 0x200000)
        insert_at(field_a0, line, 0, 1);
    if (line < field_e0) {
        if (!(field_64 & 0x40000)) {
            field_e0++;
            field_6c->set_called(field_e0);
        }
        if (!remade) {
            if (!bar_changed())
                return 1;
            remade = 1;
        }
    }
    if (line >= field_e0 + lines + 1) {
        if (bar_changed())
            remade = 1;
        else if (!remade)
            return 1;
    }
    line -= field_e0;
    if (remade) {
        FUN_00633cb0(&client, look);
        return 1;
    }
    if (line && (line > field_cc.count() || !field_cc.at(line - 1)))
        return 1;
    field_cc.insert_at(line, new_line(), 1);
    if (line)
        client.top = field_cc.at(line - 1)->field_20.bottom;
    if (client.top + size.cy < FUN_006676d0().bottom)
        client.bottom = client.top + size.cy;
    else
        client.bottom = FUN_006676d0().bottom;
    show_line(line, &client, look, field_b4.field_4[field_e0 + line]);
    field_cc.at(line)->give_up();
    for (i = line + 1; i < field_cc.count(); i++) {
        field_cc.at(i)->FUN_00667b20(0, height(field_cc.at(line)->field_20));
        if (field_cc.at(i)->field_20.top >= FUN_006676d0().bottom) {
            field_cc.remove_at_freed(i);
            i--;
        } else {
            // One that meets the frame's bottom is made again, up to the
            // place's: with the byte of the line after those there were
            const RECT &frame = field_1c->freed_piece(0, 2);
            if (field_cc.at(i)->field_20.bottom >= FUN_006676d0().bottom - height(frame)) {
                client.top = field_cc.at(i)->field_20.top;
                client.bottom = FUN_006676d0().bottom;
                if (field_cc.at(i))
                    field_cc.at(i)->give_up();
                field_cc.field_4[i] = 0;
                Class_0073c320 *made = new_line();
                if (field_cc.at(i))
                    field_cc.at(i)->give_up();
                field_cc.field_4[i] = made;
                show_line(i, &client, look, field_b4.field_4[field_e0 + lines]);
            }
        }
    }
    if (bar_changed())
        FUN_00633cb0(TEMPORARY(FUN_006676d0()), look);
    return 1;
}

int Class_0073b8b0::FUN_006331e0(int line)
{
    RECT client = { 0, 0, 0, 0 };
    int remade = 0;
    int again;
    int i;
    if (line < 0 || line >= field_78.count())
        return 0;
    Class_0073c898 *look = field_cc.at(0)->field_1c;
    int widest = 0;
    for (i = 0; i < field_78.count(); i++) {
        if (i != line) {
            SIZE size = field_8c.field_4[i];
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    client = FUN_006676d0();
    do {
        again = 0;
        if (field_6c) {
            if (LS_006401e0(0) < field_78.count() - 1) {
                FUN_00631710(0, field_78.count() - LS_006401e0(0) - 1);
            } else if (!field_6c->is_disabled()) {
                FUN_00631710(0, 0);
                client = FUN_006676d0();
                again = remade = 1;
            }
        }
        if (field_68) {
            int over = widest - width(client);
            if (over > 0) {
                if (over < field_68->at()) {
                    field_68->set_called(over);
                    remade = 1;
                }
                FUN_00631020(0, over);
            } else if (!field_68->is_disabled()) {
                FUN_00631020(0, 0);
                client = FUN_006676d0();
                again = remade = 1;
            }
        }
    } while (again);
    field_78.remove_at(line);
    int move = field_8c.field_8 - (line + 1);
    if (move)
        memcpy(&field_8c.field_4[line], &field_8c.field_4[line + 1],
               move * sizeof *field_8c.field_4);
    field_8c.field_8--;
    remove_at(field_b4, line);
    if ((int)(field_64 & 0x300000) >= 0x200000)
        remove_at(field_a0, line);
    if (field_c8 == line)
        field_c8 = -1;
    if (field_c8 > line)
        field_c8--;
    if (line < field_e0) {
        field_e0--;
        if (field_6c)
            field_6c->set_called(field_e0);
        if (!remade) {
            if (!bar_changed())
                return 1;
            remade = 1;
        }
    }
    int lines = LS_006401e0(0);
    // The original takes the one after the last on the screen too, and copies
    // past the array's end
    if (line >= field_e0 && line < field_e0 + field_cc.count()) {
        field_cc.remove_at_freed(line - field_e0);
        lines--;
        remade = 1;
    }
    if (line >= field_e0 + lines) {
        if (bar_changed())
            remade = 1;
        else if (!remade)
            return 1;
    }
    line -= field_e0;
    if (field_e0 && field_e0 + lines > field_78.count()) {
        field_e0--;
        if (field_6c)
            field_6c->set_called(field_e0);
        remade = 1;
    }
    if (!remade) {
        int gone = height(field_cc.at(line)->field_20);
        field_cc.remove_at_freed(line);
        for (i = line; i < field_cc.count(); i++)
            field_cc.at(i)->FUN_00667b20(0, -gone);
        if (field_e0 + i < field_78.count()) {
            SIZE size = FUN_00665980(field_78.at(field_e0 + i).chars(),
                                     (field_64 & 0x4000000 | 0x8000000) >> 20,
                                     look->found_font_freed(0), -1, 0);
            client.top = field_cc.at(i - 1)->field_20.bottom;
            const RECT &frame = field_1c->freed_piece(0, 2);
            if (client.top + size.cy < FUN_006676d0().bottom - height(frame))
                client.bottom = client.top + size.cy;
            else
                client.bottom = FUN_006676d0().bottom - height(frame);
            field_cc.add(new_line());
            show_line(i, &client, look, field_b4.field_4[field_e0 + i]);
            field_cc.at(i)->give_up();
        }
        if (!bar_changed())
            return 1;
    }
    FUN_00633cb0(&client, look);
    return 1;
}

// The first shown moved until the line's among those that fit whole
int Class_0073b8b0::FUN_00633b60(int line)
{
    int room;
    RECT client = FUN_006676d0();
    int last = LS_006401e0(&room) - 1;
    if (line >= field_78.field_8)
        line = field_78.field_8 - 1;
    if (line < 0)
        line = 0;
    if (line < field_e0) {
        field_e0 = line;
    } else if (line >= field_e0 + last) {
        while (line > field_e0 + last
               || line == field_e0 + last && room > height(FUN_006676d0())) {
            field_e0++;
            last = LS_006401e0(&room);
            FUN_006676d0();
            last--;
        }
    } else {
        return 1;
    }
    if (field_6c)
        field_6c->set_cleared(field_e0);
    if (field_cc.count())
        FUN_00633cb0(&client, field_cc.at(0)->field_1c);
    return 1;
}

// The lines from the first shown, as many as fit in the place, each made
// again; then those that are selected shown so. Without a look, the one they
// have is kept, and they're measured in the state's font
void Class_0073b8b0::FUN_00633cb0(const RECT *rect, Class_0073c898 *look)
{
    RECT client = *rect;
    int i;
    if (!look)
        look = field_cc.count() ? field_cc.at(0)->field_1c
                                : DAT_00a3d2ec[field_1c->freed_values(0, 2)[3]];
    field_cc.FUN_0063b4f0(0, -1, 1);
    int room;
    int lines = LS_006401e0(&room);
    for (i = 0; i < lines; i++) {
        field_cc.add_called(new_line());
        const WCHAR *text = field_78.at(field_e0 + i).chars();
        unsigned flags = (field_64 & 0x4000000 | 0x100000) >> 20;
        Type_0065de70 *font = look ? look->FUN_006378e0(0)
                                   : field_1c->FUN_006378e0(FUN_0049bd90_s10());
        SIZE size = FUN_00665980(text, flags, font,
                                 flags & 0x10 ? width(FUN_006676d0()) : -1, 0);
        client.bottom = client.top + size.cy < rect->bottom ? client.top + size.cy : rect->bottom;
        field_cc.at(i)->show(&client, look, field_78.at(field_e0 + i).chars(),
                             is_marked(field_e0 + i), field_b4.field_4[field_e0 + i],
                             field_64 & 0x4000000, field_64 & 0x8000000,
                             window_in(field_68) ? field_68->at() : 0);
        field_cc.at(i)->FUN_0065f2c0();
        field_cc.at(i)->give_up();
        client.top = client.bottom;
    }
    if (field_c8 >= field_e0 && field_c8 < field_e0 + i) {
        field_cc.at(field_c8 - field_e0)->field_60 &= ~1;
        field_cc.at(field_c8 - field_e0)->FUN_0065f2c0();
    }
    for (int line = field_e0; line < field_e0 + i && line < field_a0.field_8; line++) {
        if (field_a0.field_4[line]) {
            field_cc.at(line - field_e0)->field_60 &= ~1;
            field_cc.at(line - field_e0)->FUN_0065f2c0();
        }
    }
}

int Class_0073b8b0::FUN_00634750(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s18(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(field_64 & 0x2000000 ? this : 0, 0);
    return 0;
}

int Class_0073b8b0::FUN_006347a0(int x, int y, int keys)
{
    int line = field_cc.field_8 - 1;
    for (; line >= 0; line--) {
        POINT point = { x, y };
        Class_0073c320 *shown = field_cc.field_4[line];
        if (PtInRect(&shown->field_20, point))
            break;
    }
    if (line < 0)
        return 0;
    return send(WM_LBUTTONDBLCLK, MAKELONG(x, y));
}

int Class_0073b8b0::FUN_00634b80(int focus)
{
    {
        HeldWindow child;
        if (!focus) {
            if (field_74) {
                child.set(field_74);
                child.field_0->FUN_005463a0_s26(0);
                Class_0073c8d0 *none = 0;
                if (field_74)
                    field_74->FUN_00462c20();
                field_74 = none;
            }
        } else if (field_74) {
            child.set(field_74);
            child.field_0->FUN_005463a0_s26(1);
        }
    }
    if (!focus)
        field_64 &= ~0x1800000;
    if (focus)
        set_bits(field_64 | 2);
    else
        set_bits(field_64 & ~2);
    FUN_0065f2c0();
    return 1;
}

int Class_0073b8b0::FUN_00634d80(int x, int last)
{
    for (int i = 0; i < field_cc.field_8; i++)
        field_cc.field_4[i]->field_5c = x;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b8b0::FUN_00634dc0(int line)
{
    if (field_64 & 0x300000 || line < -1 || line >= field_78.field_8)
        return -1;
    if (field_c8 != line) {
        int before = field_c8;
        if (before >= 0) {
            if (is_shown(before)) {
                field_cc.field_4[before - field_e0]->field_60 |= 1;
                field_cc.field_4[before - field_e0]->FUN_0065f2c0();
            }
            field_c8 = -1;
        }
        if (line >= 0) {
            field_c8 = line;
            if (is_shown(line)) {
                field_cc.field_4[line - field_e0]->field_60 &= ~1;
                field_cc.field_4[line - field_e0]->FUN_0065f2c0();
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
        Class_0073c320 *shown = field_cc.field_4[line - field_e0];
        shown->field_60 = (shown->field_60 & ~1) | !select;
        field_cc.field_4[line - field_e0]->FUN_0065f2c0();
    }
}

// The original's own slip: with all the lines (-1), the line it draws again
// each time is select's, not the one it's at
int Class_0073b8b0::FUN_00634ec0(int line, int select)
{
    if ((int)(field_64 & 0x300000) < 0x200000 || line < -1 || line >= field_78.field_8)
        return -1;
    if (line < 0) {
        for (int i = 0; i < field_78.field_8; i++) {
            field_a0.field_4[i] = select;
            show_selected((BYTE)select, select);
        }
    } else if (field_a0.field_4[line] != select) {
        field_a0.field_4[line] = select;
        show_selected(line, (BYTE)select);
    }
    return 1;
}

// A string held by a local: the game's copy of one
struct HeldText {
    __forceinline HeldText(const LSType_00715ff0 &text)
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

    LSType_00715ff0::Buffer *field_0;
};

int Class_0073b8b0::FUN_00635000(int line, LSType_00715ff0 *text)
{
    if (line < 0 || line >= field_78.field_8)
        return -1;
    {
        HeldText held(field_78.field_4[line]);
        text->release();
        text->field_0 = held.field_0;
        ++text->field_0->field_0;
    }
    return text->field_0->field_8;
}

int Class_0073b8b0::FUN_00635070(LSClass_00759cf0 *lines)
{
    for (int i = 0; i < lines->field_8; i++)
        if (add_last(lines->field_4[i].field_0->field_c) == -1)
            return 0;
    return 1;
}

void Class_0073b8b0::FUN_006350c0()
{
    field_cc.FUN_0063b4f0(0, -1, 1);
    field_78.FUN_004095a0(0, -1, 1);
    field_8c.LS_0067ece0(0, -1, 1);
    field_b4.FUN_0063acb0(0, -1, 1);
    field_a0.FUN_0063acb0(0, -1, 1);
    field_e0 = 0;
    field_c8 = -1;
    if (field_68)
        FUN_00631020(0, 0);
    if (field_6c)
        FUN_00631710(0, 0);
}

int Class_0073b8b0::FUN_00635130(int after, const WCHAR *text)
{
    int length = lstrlenW(text);
    if (after < -1 || after >= field_78.field_8 - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(field_78.field_4[line]);
            same = _wcsnicmp(held.field_0->field_c, text, length) == 0;
        }
        if (same)
            return line;
        if (line == field_78.field_8 - 1)
            line = -1;
    } while (line != after);
    return -1;
}

__forceinline int Class_0073b8b0::find(int after, const WCHAR *text)
{
    if (after < -1 || after >= field_78.field_8 - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(field_78.field_4[line]);
            same = _wcsicmp(held.field_0->field_c, text) == 0;
        }
        if (same)
            return line;
        if (line == field_78.field_8 - 1)
            line = -1;
    } while (line != after);
    return -1;
}

int Class_0073b8b0::FUN_006351d0(int after, const WCHAR *text)
{
    return find(after, text);
}

int Class_0073b8b0::FUN_00635260(int after, const WCHAR *text)
{
    if ((field_64 & 0x300000) == 0x200000)
        return -1;
    int line = find(after, text);
    if (line != -1)
        FUN_00634dc0(line);
    return line;
}

void Class_0073b8b0::FUN_00635320(int line)
{
    Class_0073c898 *look = DAT_00a3d2ec[field_1c->found_values_freed(0, 2)[3]];
    RECT client = FUN_006676d0();
    field_e0 = line;
    FUN_00633cb0(&client, look);
    if (field_6c)
        field_6c->set(field_e0);
}

int Class_0073b8b0::FUN_00409090()
{
    if ((field_64 & 0x300000) || field_c8 < 0)
        return -1;
    return field_c8;
}

int Class_0073b8b0::FUN_006354a0(const POINT *point)
{
    if (is_in(FUN_006676d0(), point) && field_cc.field_8) {
        int line;
        {
            HeldWindow first;
            first.set(field_cc.field_4[0]);
            line = height(first.field_0->field_20);
            line = (point->y - FUN_006676d0().top) / line;
        }
        if (line < field_cc.field_8)
            return field_e0 + line;
    }
    return -1;
}

void Class_0073b8b0::FUN_00635550(int message, int param)
{
    if (((Class_0073b1bc *)field_58)->field_8c->LS_0066c280(this, param))
        FUN_0062b3e0(0);
    send(message, param);
}

// --- a combo box's list -----------------------------------------------------------

int Class_0073c3d4::FUN_00635590(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box,
                                 int shown, int disabled, int a, int b, int c,
                                 Class_0073c898 *look)
{
    field_e8 = box;
    if (!look)
        look = DAT_00a3d2ec[6];
    if (!FUN_006323a0(0x80000000 | (shown ? 0x10000000 : 0) | (disabled ? 0x8000000 : 0)
                          | (a ? 0x800000 : 0) | (b ? 0x10 : 0) | (c ? 0x20 : 0),
                      rect, window, 0, look))
        return 0;
    ((Class_0073b1bc *)window)->FUN_00629300(this);
    return 1;
}

Class_0073c8d0 *Class_0073c3d4::FUN_00635610()
{
    return field_e8;
}

int Class_0073c3d4::FUN_00635620(int x, int y, int keys)
{
    field_64 |= 0x2000000;
    return Class_0073b8b0::FUN_00634390(x, y, keys);
}

int Class_0073c3d4::FUN_00635650(int key, int keys)
{
    if ((BYTE)(key >> 8) == VK_RETURN)
        return field_e8->FUN_00667c90_s17(-1, -1, 0);
    field_64 &= ~0x2000000;
    return Class_0073b8b0::FUN_006348e0(key, keys);
}

void Class_0073c3d4::FUN_00635690(int message, int param)
{
    field_e8->FUN_00639220(message, field_64 & 0x2000000 ? param : -1 - param);
}

// --- texts to edit ------------------------------------------------------------------

Class_0073b97c *Class_0073b97c::FUN_006356c0()
{
    construct_scrolled(this);
    keep_vftable(this, &Class_0073c134::vftable);
    field_8c.field_0 = 0;
    field_8c.init();
    keep_vftable(this, &vftable);
    return this;
}

void Class_0073b97c::FUN_00635b90(int on)
{
    if (on)
        field_64 |= 0x80000;
    else
        field_64 &= ~0x80000;
}

unsigned Class_0073b97c::FUN_00635d80()
{
    unsigned align = 0;
    switch (field_64 & 0x300000) {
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
    return (((field_64 & 0x400000) | 0x840000) >> 1 | (~field_64 & 0x2000000)
            | (field_64 & 0x800000)) >> 17
           | ((field_86 << 10) | field_84) << 12 | align;
}

unsigned Class_0073b97c::FUN_00635df0()
{
    unsigned at;
    if (field_78 != -1 && field_64 & 2 && !(field_64 & 0x2000000))
        at = field_78 & 0x3ff;
    else
        at = 0x3ff;
    unsigned range;
    if (field_7c > field_80)
        range = 0xff7fe;                // from -2 to -3
    else {
        unsigned from = field_7c != -1 ? field_7c & 0x3ff : 0x3ff;
        unsigned to = field_80 != -1 ? field_80 & 0x3ff : 0x3ff;
        range = to << 10 | from;
    }
    return range << 10 | at;
}

int Class_0073b97c::FUN_00635f10(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s17(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(this, 1);
    if (field_78 >= 0 && !(field_64 & 1) && !(field_64 & 0x2000000)) {
        int at = FUN_006661e0(x, y);
        if (at >= 0) {
            field_78 = at;
            FUN_0065f2c0();
            ((Class_0073b1bc *)field_58)->field_8c->LS_0066cd50();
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

// A look's font by its state, or 0: the one that isn't inline
Type_0065de70 *Class_0073c898::FUN_006378e0(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.let_go();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.let_go();
    return made;
}

// The same inline, the state let go by the call that's inline elsewhere
__forceinline Type_0065de70 *Class_0073c898::called_font_freed(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.FUN_004961e0(state, &found.field_0);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The caret moved by a key, the selection with it when Shift is down (keys'
// bit 2; bit 3: Ctrl); or a character put in. key: its number, and the
// characters it makes in the second and third bytes. The window is told
// first, and can refuse it
int Class_0073b97c::FUN_00635ff0(int key, int keys)
{
    LSType_00715ff0 text;
    text.init();
    int previous = 0;
    LSType_00715ff0 before;
    before.init();
    int caret = field_78;
    int from = field_7c;
    int to = field_80;
    before.ref(&field_8c);
    if (open_method() && ((Class_0073b1bc *)field_58)->field_8c->LS_0066ce30(key, keys)) {
        before.release();
        text.release();
        return 1;
    }
    int character = key & 0xffff00;
    if ((character < 0x2000 || character > 0xff00) && character != 0xd00 && character != 0x900) {
        key &= 0xff;
        if (!FUN_00637e20(0x106, key)) {
            before.release();
            text.release();
            return 0;
        }
        if (key == VK_LEFT) {
            if (field_78 > 0)
                field_78--;
        } else if (key == VK_RIGHT) {
            if (field_78 < (int)field_8c.field_0->field_8 && field_78 >= 0)
                field_78++;
        } else if (key == VK_UP) {
            int i = 0;
            if (field_78 > 0) {
                int line = 0, lines = 0;
                for (; i < field_78; i++) {
                    if (field_8c.own_char(i) == '\n') {
                        lines++;
                        previous = line;
                        line = i + 1;
                    }
                }
                if (lines) {
                    if (field_78 - line >= line - previous)
                        field_78 = line - 1;
                    else
                        field_78 = field_78 - line + previous;
                }
            }
        } else if (key == VK_DOWN) {
            int i = 0;
            if (field_78 >= 0) {
                for (previous = 0; i < field_78; i++)
                    if (field_8c.own_char(i) == '\n')
                        previous = i + 1;
                int next = -1;
                for (i = field_78; i < (int)field_8c.field_0->field_8 + 1; i++) {
                    if (i == (int)field_8c.field_0->field_8 || field_8c.own_char(i) == '\n') {
                        if (next >= 0) {
                            if (field_78 - previous > i - next)
                                field_78 = i;
                            else
                                field_78 = field_78 - previous + next;
                            break;
                        }
                        next = i + 1;
                    }
                }
            }
        } else if (key == VK_HOME) {
            if (field_78 > 0) {
                int line = 0;
                for (int i = 0; i < field_78; i++)
                    if (field_8c.own_char(i) == '\n')
                        line = i + 1;
                if (line != field_78)
                    field_78 = line;
            }
        } else if (key == VK_END) {
            if (field_78 >= 0) {
                for (int i = field_78; i < (int)field_8c.field_0->field_8 + 1; i++) {
                    if (i == (int)field_8c.field_0->field_8 || field_8c.own_char(i) == '\n') {
                        if (field_78 != i)
                            field_78 = i;
                        break;
                    }
                }
            }
        } else if (key == VK_PRIOR) {
            if (field_78 > 0)
                field_78 = 0;
        } else if (key == VK_NEXT) {
            if (field_78 >= 0)
                field_78 = field_8c.field_0->field_8;
        }
        if (field_78 != caret) {
            if (keys & 4) {
                if (field_7c > field_80) {
                    if (caret < field_78) {
                        field_7c = caret;
                        field_80 = field_78;
                    } else {
                        field_7c = field_78;
                        field_80 = caret;
                    }
                } else {
                    if (field_7c == caret)
                        field_7c = field_78;
                    else
                        field_80 = field_78;
                    if (field_7c == field_80) {
                        field_7c = 0;
                        field_80 = -1;
                    } else if (field_7c > field_80) {
                        int last = field_7c;
                        field_7c = field_80;
                        field_80 = last;
                    }
                }
            } else {
                field_7c = 0;
                field_80 = -1;
            }
        }
        if (key == VK_DELETE && keys & 4 || key == VK_INSERT && keys & 8)
            if (field_7c < field_80)
                FUN_00637b10();
        if (key == VK_DELETE && field_7c >= field_80 && field_78 >= 0) {
            LSType_00715ff0 part;
            text.ref(field_8c.LS_00716d20(&part, field_8c.field_0->field_8 - field_78 - 1));
            part.release();
            field_8c.ref(field_8c.LS_00716ca0(&part, field_78));
            part.release();
            field_8c.append(text.field_0->field_c);
            FUN_00637120(1);
        }
        if (key == VK_DELETE || key == VK_INSERT && keys & 4) {
            if (field_7c < field_80) {
                FUN_00637980();
                FUN_00637120(1);
                FUN_0065f2c0();
            }
        }
        if (key == VK_INSERT && keys & 4 && field_78 >= 0)
            FUN_00637c20();
        if (key == VK_BACK && field_78 > 0) {
            if (field_7c < field_80) {      // what's selected goes, else one before the caret
                FUN_00637980();
                FUN_00637120(1);
                FUN_0065f2c0();
            } else {
                LSType_00715ff0 part;
                field_78--;
                text.ref(field_8c.LS_00716d20(&part, field_8c.field_0->field_8 - field_78 - 1));
                part.release();
                field_8c.ref(field_8c.LS_00716ca0(&part, field_78));
                part.release();
                field_8c.append(text.field_0->field_c);
                FUN_00637120(1);
            }
        }
        if (key == VK_INSERT && !(keys & 0xc))
            field_64 ^= 0x80000000;
    } else {
        // the characters are of the system's code page
        WCHAR typed = key >> 8;
        char byte = (char)typed;
        MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
        if (field_78 < 0 || field_64 & 0x2000000) {
            before.release();
            text.release();
            return 0;
        }
        if ((!(field_64 & 0x1000000) || typed >= '0' && typed <= '9') && FUN_00637e20(0x102, typed)
            && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
            if (typed == '\r') {
                if (!(field_64 & 0x8000000)) {
                    FUN_00637e20(0x501, 1);
                    before.release();
                    text.release();
                    return 1;
                }
                field_78 = FUN_00636d60(L"\n");
            } else {
                text.assign(typed);
                field_78 = FUN_00636d60(text.field_0->field_c);
            }
        }
        typed = (BYTE)(key >> 16);
        if (typed) {
            byte = (char)typed;
            MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
            if ((!(field_64 & 0x1000000) || typed >= '0' && typed <= '9')
                && FUN_00637e20(0x102, typed)
                && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
                if (typed == '\r') {
                    if (!(field_64 & 0x8000000)) {
                        FUN_00637e20(0x501, 1);
                        before.release();
                        text.release();
                        return 1;
                    }
                    field_78 = FUN_00636d60(L"\n");
                } else {
                    text.assign(typed);
                    field_78 = FUN_00636d60(text.field_0->field_c);
                }
            }
        }
    }
    if (!field_8c.is(before.field_0->field_c) || field_78 != caret || field_7c != from
        || field_80 != to) {
        if (!field_8c.is(before.field_0->field_c) || field_78 != caret)
            FUN_00637120(0);
        FUN_00637e20(EN_UPDATE, 0);
        FUN_0065f2c0();
        FUN_00637e20(EN_CHANGE, 0);
    }
    before.release();
    text.release();
    return 1;
}

// The bars are made, or their ranges set, when asked for and not turned off;
// then it's scrolled so that the caret shows, when field_64's bits 28 and 29
// say so. 0x665980 gives the caret's place for its index: its left in bits 0
// to 9, its right in 12 to 21, its line from 22
void Class_0073b97c::FUN_00637120(int bars)
{
    if (bars && (field_64 & 0x10000 || field_64 & 0x20000 && !(field_64 & 0x400000))) {
        int again;
        do {
            RECT client = FUN_006676d0();
            SIZE size = FUN_00665980(field_8c.field_0->field_c, FUN_0049bd90_s12(),
                                     field_1c->called_font_first(0), width(client), 0);
            again = 0;
            if (size.cx > width(client)) {
                if (field_68) {
                    FUN_00631020(0, size.cx - width(client));
                } else if (!(field_64 & 0x80000)) {
                    FUN_00631020(0, size.cx - width(client));
                    client = FUN_006676d0();
                    again = 1;
                }
            } else if (field_68 && field_68->is_enabled()) {
                FUN_00631020(0, 0);
                client = FUN_006676d0();
                again = 1;
            }
            if (size.cy > height(client)) {
                if (field_6c) {
                    int line = field_1c->called_font_first(0)->field_52060;
                    field_1c->called_font_first(0);
                    FUN_00631710(0, (size.cy - height(client)) / line + 1);
                } else if (!(field_64 & 0x40000)) {
                    FUN_00631710(0, 1);
                    again = 1;
                }
            } else if (field_6c && field_6c->is_enabled()) {
                FUN_00631710(0, 0);
                again = 1;
            }
        } while (again);
    }
    field_84 = field_68 ? field_68->field_7c : 0;
    int top;
    if (field_6c) {
        int row = field_6c->field_7c;
        int line = field_1c->called_font(0)->field_52060;
        field_1c->called_font_freed(0);
        top = line * row;
    } else {
        top = 0;
    }
    field_86 = top;
    if (field_64 & 0x30000000) {
        RECT client = FUN_006676d0();
        int &caret = bars;      // its place in the same variable
        caret = field_78;
        FUN_00665980(field_8c.field_0->field_c, FUN_0049bd90_s12(), field_1c->called_font_freed(0),
                     width(client), &caret);
        if (field_64 & 0x10000000
            && (field_68 && field_68->is_enabled() || field_64 & 0x80000)) {
            if ((caret & 0x3ff) < field_84) {
                field_84 = caret & 0x3ff;
                if (field_68)
                    field_68->set_called(field_84);
            } else if ((caret >> 12 & 0x3ff) > width(client) + field_84) {
                field_84 = (caret >> 12 & 0x3ff) - client.right + client.left;
                if (field_68)
                    field_68->set_called(field_84);
            }
        }
        if (field_64 & 0x20000000
            && (field_6c && field_6c->is_enabled() || field_64 & 0x40000)) {
            int line = field_1c->called_font(0)->field_52060;
            field_1c->called_font(0);
            top = (caret >> 22 & 0x3ff) * line;
            if (top < field_86) {
                if (field_6c)
                    field_6c->set_called(caret >> 22, 0);
                field_86 = top;
                return;
            }
            line = field_1c->called_font(0)->field_52060;
            field_1c->called_font(0);
            if (top > field_86 - client.top - line + client.bottom) {
                if (field_6c) {
                    line = field_1c->called_font(0)->field_52060;
                    field_1c->called_font(0);
                    field_6c->set_called((caret >> 22) - height(client) / line + 1, 0);
                }
                int lines = field_1c->called_font_freed(0)->field_52060;
                field_1c->called_font_first(0);
                line = field_1c->called_font_first(0)->field_52060;
                field_1c->FUN_006378e0(0);
                field_86 = ((caret >> 22) - height(client) / lines + 1) * line;
            }
        }
    }
}

int Class_0073b97c::FUN_00636b70(int lines, int last)
{
    if (LS_004082b0()) {
        field_48 = -lines;
        field_38 = 1;
        return 1;
    }
    Type_006cde90 found, again;
    int line = field_1c->font(found)->field_52060;
    // Asked for again, and nothing made of it
    again.field_0 = 0;
    field_1c->field_10.find(0, again);
    if (again.field_0->field_8.first() < 0) {
        if (again.field_0)
            again.field_0->FUN_00462c20();
    } else if (again.field_0)
        again.field_0->FUN_00462c20();
    field_86 = (short)line * (short)lines;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b97c::FUN_00636c80(short x, int last)
{
    field_84 = x;
    FUN_0065f2c0();
    return 1;
}

int Class_0073b97c::FUN_00636ca0(const WCHAR *text)
{
    field_8c.assign(L"");
    field_7c = field_80 = 0;
    if (!(field_64 & 0x2000000))
        field_78 = 0;
    else
        field_78 = -1;
    FUN_00636d60(text);
    FUN_0065f2c0();
    // One that scrolls: its last line two thirds of its height up
    if (field_64 & 0x2000000 && visible() && LS_004082b0()) {
        const Class_0073c8bc *image = field_8.field_4[0];
        if (image->field_70.field_8 && image->field_5c.field_8) {
            int first = 0;
            while (!image->field_5c.field_4[first].field_8)
                first++;
            int last = image->field_5c.field_8 - 1;
            int bottom = image->field_70.field_4[image->field_5c.field_4[last].field_4[0]]->field_8.bottom;
            RECT client = FUN_006676d0();
            FUN_00631710(0, (client.top - client.bottom) * 2 / 3 - field_8.field_4[0]->field_70.field_4[
                                field_8.field_4[0]->field_5c.field_4[first].field_4[0]]->field_8.top + bottom);
            FUN_00631020(0, -1);
        }
    }
    return 1;
}

const WCHAR *Class_0073b97c::FUN_00636d50()
{
    return field_8c.field_0->field_c;
}

void Class_0073b97c::FUN_00637b10()
{
    if (field_7c < field_80) {
        int lines = 0;
        for (int i = field_7c; i < field_80; i++)
            if (field_8c.own_char(i) == '\n')
                lines++;
        OpenClipboard(g_hMainWindow);
        EmptyClipboard();
        HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE,
                                    (lines - field_7c + field_80) * sizeof(WCHAR) + sizeof(WCHAR));
        WCHAR *to = (WCHAR *)GlobalLock(block);
        int out = 0;
        for (int from = field_7c; from < field_80; from++, out++) {
            if (field_8c.own_char(from) != '\n')
                to[out] = field_8c.own_char(from);
            else {
                to[out] = '\r';
                out++;
                to[out] = '\n';
            }
        }
        to[out] = 0;
        GlobalUnlock(block);
        SetClipboardData(CF_UNICODETEXT, block);
        CloseClipboard();
    }
}

void Class_0073b97c::FUN_00635700()
{
    keep_vftable(this, &vftable);
    field_8c.release();
    field_8c.field_0 = 0;
    destroy();
}

void Class_0073b97c::FUN_00635e70(Class_0073c8d0 *child, int capture)
{
    focus_on(child);
    if (field_64 & 0x2000000 && !child)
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
    return field_98;
}

int Class_0073c490::FUN_00637f50(int message, int param)
{
    return field_98->FUN_006392d0(message, param);
}

// --- combo boxes ----------------------------------------------------------------------

Class_0073b744 *Class_0073b744::FUN_00637f70()
{
    construct_control(this);
    field_68 = 0;
    field_6c = 0;
    field_70 = 0;
    field_74 = 0;
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b744 *Class_0073b744::FUN_00637fa0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_74);
    let_go_window(field_70);
    let_go_window(field_6c);
    let_go_window(field_68);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A new text, list or button of a combo box
__forceinline Class_0073c490 *new_box_text()
{
    Class_0073c490 *text = (Class_0073c490 *)FUN_006f32e0(sizeof *text);
    if (text) {
        text->FUN_006356c0();
        set_vftable(text, &Class_0073c490::vftable);
        return text;
    }
    return 0;
}

__forceinline Class_0073c3d4 *new_box_list()
{
    Class_0073c3d4 *list = (Class_0073c3d4 *)FUN_006f32e0(sizeof *list);
    if (list) {
        list->FUN_006321b0();
        set_vftable(list, &Class_0073c3d4::vftable);
        return list;
    }
    return 0;
}

__forceinline Class_0073bed0 *new_box_button()
{
    Class_0073bed0 *button = (Class_0073bed0 *)FUN_006f32e0(sizeof *button);
    if (button) {
        button->FUN_0062c570();
        set_vftable(button, &Class_0073bed0::vftable);
        return button;
    }
    return 0;
}

// They're made in pixels, shown, and held by the box alone: the window lets
// go of them
__forceinline int Class_0073bed0::make(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box,
                                       int disabled, Class_0073c898 *look)
{
    field_84 = box;
    if (!look)
        look = DAT_00a3d2ec[0x2f];
    if (!LS_00639810(LSDAT_0077ae2c, 0x90000000 | (disabled ? 0x8000000 : 0), rect, window, 0, look))
        return 0;
    ((Class_0073b1bc *)window)->FUN_00629300(this);
    return 1;
}

__forceinline int Class_0073c490::make(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box,
                                       unsigned style, int disabled, int a, Class_0073c898 *look)
{
    field_98 = box;
    if (!look)
        look = DAT_00a3d2ec[6];
    if (!FUN_006357c0(0x90000000 | (disabled ? 0x8000000 : 0) | (a ? 0x800000 : 0) | style, rect,
                      window, 0, look))
        return 0;
    ((Class_0073b1bc *)window)->FUN_00629300(this);
    return 1;
}

// The box made: flags' low bits say which of them it has: 1 a text and its
// list below it, always shown; 2 a button too, that drops the list; 3 the
// same, the text only to be read. field_20 is all of it with the list, which
// goes above when the window has no room for it below. Without room for one
// line of a list there's none
int Class_0073b744::FUN_00638060(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    RECT place = *rect;
    unsigned own = bits(flags);
    if (!look)
        look = DAT_00a3d2ec[0x36];
    if (!(flags & 0x80000000)) {
        to_pixels(place);
        OffsetRect(&place, window->FUN_006676d0().left, window->FUN_006676d0().top);
    }
    field_20 = place;
    place.bottom = look->called_font_first(0)->field_52060 - look->field_c + place.top;
    if (flags & 0x400)
        own |= 0x80000;
    switch (flags & 3) {
    case 3:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(field_70, (Class_0073badc *)new_box_button());
        ((Class_0073bed0 *)field_70)->make(&place, window, this, own & 1,
                                           DAT_00a3d2ec[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = field_20.left;
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0x800, own & 1, own & 0x80000, look);
        place.right = field_20.right;
        place.top = place.bottom;
        place.bottom = field_20.bottom;
        if (place.bottom - place.top >= DAT_00a3d2ec[DAT_00a3d2ec[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->field_52060 - look->field_c) {
            if (place.bottom > ((Class_0073b1bc *)window)->shown_place().bottom) {
                if (field_68->field_20.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= ((Class_0073b1bc *)window)->shown_place().top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->field_52060
                                              - place.bottom);
                    field_20.top = place.top;
                    field_20.bottom = field_68->field_20.bottom;
                }
            }
            assign_window_called(field_6c, new_box_list());
            field_6c->FUN_00635590(&place, window, this, 0, own & 1, own & 0x80000,
                           flags & 0x10, flags & 0x20, DAT_00a3d2ec[look->called_values(0, 2)[4]]);
            own |= 0x30000;
        }
        break;
    case 2:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(field_70, (Class_0073badc *)new_box_button());
        ((Class_0073bed0 *)field_70)->make(&place, window, this, own & 1,
                                           DAT_00a3d2ec[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = field_20.left;
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0, own & 1, own & 0x80000, look);
        place.right = field_20.right;
        place.top = place.bottom;
        place.bottom = field_20.bottom;
        if (place.bottom - place.top >= DAT_00a3d2ec[DAT_00a3d2ec[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->field_52060 - look->field_c) {
            // The window's own place here, without its sliding
            if (place.bottom > window->field_20.bottom) {
                if (field_68->field_20.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= window->field_20.top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->field_52060
                                              - place.bottom);
                    field_20.top = place.top;
                    field_20.bottom = field_68->field_20.bottom;
                }
            }
            assign_window_called(field_6c, new_box_list());
            field_6c->FUN_00635590(&place, window, this, 0, own & 1, own & 0x80000,
                           flags & 0x10, flags & 0x20, DAT_00a3d2ec[look->called_values(0, 2)[4]]);
            own |= 0x20000;
        }
        break;
    case 1:
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0, own & 1, own & 0x80000, look);
        place.top = place.bottom;
        place.bottom = field_20.bottom;
        if (place.bottom - place.top >= DAT_00a3d2ec[DAT_00a3d2ec[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->field_52060 - look->field_c) {
            assign_window_called(field_6c, new_box_list());
            field_6c->FUN_00635590(&place, window, this, 1, own & 1, own & 0x80000,
                                   flags & 0x10, flags & 0x20, DAT_00a3d2ec[look->called_values(0, 2)[4]]);
            own |= 0x10000;
        }
        break;
    }
    return FUN_0062b080(own & ~1, &field_20, DAT_00a3d2ec[2], window, id, 0x10);
}

void Class_0073b744::FUN_00638c60(Class_0073c8d0 *child, int capture)
{
    Class_0073c8d0 *held = field_74;
    if (held)
        ++held->field_4;
    if (child && child == field_74) {
        if (capture)
            field_64 |= 0x40000;
        else
            field_64 &= ~0x40000;
        FUN_0049bd90()->FUN_005e4480(this, capture);
    } else {
        if (field_74)
            field_74->FUN_005463a0_s26(0);
        Class_0073c8d0 *before = held;
        held = child;
        if (child)
            ++child->field_4;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                field_64 |= 0x40000;
            else
                field_64 &= ~0x40000;
            assign_window(field_74, child);
            FUN_0049bd90()->FUN_005e4480(this, capture);
            field_74->FUN_005463a0_s26(1);
        } else if (field_74) {
            FUN_0049bd90()->FUN_005e4480(this, 1);
            clear_slot(field_74);
        }
    }
    if (held)
        held->give_up();
}

Class_0073c8d0 *Class_0073b744::FUN_00638da0(int *captured)
{
    *captured = field_64 & 0x40000;
    return field_74;
}

int Class_0073b744::FUN_00638dc0(int x, int y)
{
    if (field_68->field_64 & 1)
        return 0;
    return Class_0073c8d0::FUN_00667a00(x, y);
}

unsigned Class_0073b744::FUN_00638df0(int enable)
{
    unsigned was = field_68->field_64 & 1;
    if (!enable && drops())
        field_6c->change_bits_called(0x4000, 1);
    field_68->FUN_0062b220(enable);
    if (field_70)
        field_70->FUN_0062b220(enable);
    if (field_6c)
        field_6c->FUN_0062b220(enable);
    return was;
}

int Class_0073b744::FUN_00638e90(int x, int y, int keys)
{
    assign_window(field_74, FUN_00667ca0(x, y));
    if (field_74 && field_74 != field_68)
        return field_74->FUN_00667c90_s17(x, y, keys);
    FUN_005463a0_s26(0);
    FUN_0049bd90()->FUN_005e4480(0, 0);
    return 0;
}

int Class_0073b744::FUN_00638f10(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int Class_0073b744::FUN_00638f40(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int Class_0073b744::FUN_00638f70(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90(x, y, keys);
    return -1;
}

int Class_0073b744::FUN_00638fa0(int key, int b)
{
    if (field_74)
        return field_74->FUN_00630160(key, b);
    return 0;
}

int Class_0073b744::FUN_00638fd0(int key, int b)
{
    if (field_74)
        return field_74->FUN_00630160_s24(key, b);
    return 0;
}

int Class_0073b744::FUN_00639000(int focus)
{
    if (field_68->field_64 & 1)
        return 0;
    if (field_74)
        field_74->FUN_005463a0_s26(focus);
    if (!focus && drops())
        field_6c->change_bits(0x4000, 1);
    return 1;
}

Class_0073c8d0 *Class_0073b744::FUN_006390e0(int index)
{
    if (index == 0)
        return field_68;
    if (index == 1) {
        if (field_70)
            return field_70;
        return field_6c;
    }
    if (index == 2 && field_70)
        return field_6c;
    return 0;
}

Class_0073c8d0 *Class_0073b744::FUN_00639120(int x, int y)
{
    if (!(field_64 & 0x4000)) {
        Class_0073c8d0 *found;
        if (field_70 && (found = field_70->FUN_00667ca0(x, y)))
            return found;
        if (field_68 && (found = field_68->FUN_00667ca0(x, y)))
            return found;
        if (field_6c && (found = field_6c->FUN_00667ca0(x, y)))
            return found;
    }
    return 0;
}

const WCHAR *Class_0073b744::FUN_00639180()
{
    return field_68->FUN_0062b510();
}

int Class_0073b744::FUN_00639190(const WCHAR *text)
{
    return field_68->FUN_005463a0_s37(text);
}

// A line's text
__forceinline const WCHAR *Class_0073b8b0::text(int line)
{
    LSType_00715ff0::Buffer *held = field_78.field_4[line].field_0;
    held->field_0++;
    const WCHAR *text = held->field_c;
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
    if (field_6c->FUN_00634dc0(line) < 0)
        return -1;
    field_68->FUN_005463a0_s37(field_6c->text(line));
    return line;
}

int Class_0073b744::FUN_00639220(int message, int param)
{
    if (message == 0x11) {
        field_68->FUN_005463a0_s37(field_6c->text(param < 0 ? -1 - param : param));
        if (param >= 0)
            FUN_005463a0_s26(0);
        send(WM_SIZE, param);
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
    if (value == 0 && drops() && !(field_68->field_64 & 1)) {
        field_6c->FUN_0062b350(0x4000, ~field_6c->field_64 >> 14 & 1);
        if (~field_6c->field_64 & 0x4000) {
            FUN_005e4480(field_6c, 0);
            if (field_6c->field_78.field_8 && field_6c->chosen() < 0)
                FUN_006391b0(0);
        }
    }
    return 1;
}

// --- tabs --------------------------------------------------------------------------------

Class_0073b520 *Class_0073b520::FUN_00639410()
{
    construct_control(this);
    construct_window_array(&field_68);
    construct_window_array(&field_7c);
    field_90 = -1;
    field_94 = 0;
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b520 *Class_0073b520::FUN_00639460(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_94);
    destroy_windows(&field_7c);
    destroy_windows(&field_68);
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073b520::FUN_00639cd0(int index)
{
    int moved = 0;
    int next = -1;
    if (index >= field_7c.field_8)
        return 0;
    field_68.remove_at_called(index);
    if (index != field_7c.field_8 - 1)
        moved = field_7c.field_4[index + 1]->field_20.left - field_7c.field_4[index]->field_20.left;
    field_7c.remove_at(index);
    if (field_90 == index) {
        if (index != 0)
            next = field_90 - 1;
        else if (field_7c.field_8 == 0)
            next = -1;
        else
            // The original's mistake: the pages have moved down already, so
            // it's the one after next, and past the end when one is left
            next = field_90 + 1;
        field_90 = -1;
    }
    for (int i = index; i < field_7c.field_8; i++)
        field_7c.field_4[i]->FUN_00667b20(-moved, 0);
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
    if (page >= field_7c.field_8)
        return 0;
    if (index % 2) {
        HeldWindow held(field_68.field_4[page]);
        return held.field_0;
    }
    HeldWindow held(field_7c.field_4[page]);
    return held.field_0;
}

Class_0073c8d0 *Class_0073b520::FUN_00639f60(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&field_20, point) && field_90 != -1 && !(field_64 & 0x4000))
        return field_68.field_4[field_90]->FUN_00667ca0(x, y);
    for (int i = 0; i < field_7c.field_8; i++)
        if (field_7c.field_4[i]->holds(x, y))
            return this;
    return 0;
}

int Class_0073b520::FUN_00639fe0(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90(x, y, keys);
    return -1;
}

int Class_0073b520::FUN_0063a010(int x, int y, int keys)
{
    for (int i = field_7c.field_8 - 1; i >= 0; i--)
        if (field_7c.field_4[i]->FUN_00667a00(x, y) && send(TCN_SELCHANGING, i)) {
            if (field_90 != i)
                field_7c.field_4[i]->field_1c->play(1);
            show(i);
            return 1;
        }
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s17(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a190(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a1c0(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s19(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a1f0(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s20(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a220(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a250(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00667c90_s22(x, y, keys);
    return 0;
}

int Class_0073b520::FUN_0063a280(int key, int b)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00630160(key, b);
    return 0;
}

int Class_0073b520::FUN_0063a2b0(int key, int b)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->FUN_00630160_s24(key, b);
    return 0;
}

int Class_0073b520::FUN_0063a2e0(int id)
{
    if (field_90 != -1 && !(field_64 & 0x4000) && field_68.field_4[field_90]->FUN_0062aca0(id))
        return 1;
    for (int i = 0; i < field_7c.field_8; i++)
        if (field_7c.field_4[i]->FUN_0063a400(id))
            return 1;
    return 0;
}

void Class_0073b520::FUN_0063a350(Class_0073c8d0 *child, int capture)
{
    FUN_0049bd90()->FUN_005e4480(child ? this : 0, capture);
}

Class_0073c8d0 *Class_0073b520::FUN_0063a380(int id)
{
    if (field_60 == id)
        return this;
    for (int i = 0; i < field_68.field_8; i++) {
        Class_0073c8d0 *found = field_68.field_4[i]->FUN_0062a140(id);
        if (found)
            return found;
    }
    return 0;
}

int Class_0073c548::FUN_0063a3d0()
{
    return field_58->field_7c.field_4[field_58->field_90] == this;
}

const WCHAR *Class_0073c548::FUN_0063a3f0()
{
    return field_5c.field_0->field_c;
}

int Class_0073c548::FUN_0063a400(int id)
{
    if (field_60 != -1 && id == field_60)
        return field_58->FUN_00667c90_s17((field_20.right + field_20.left) / 2,
                                          (field_20.bottom + field_20.top) / 2, 0);
    return 0;
}

Class_0073c548 *Class_0073c548::FUN_0063a770(unsigned flags)
{
    field_5c.release();
    field_5c.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- windows in windows ------------------------------------------------------------------

__forceinline void Class_0073c5d0::construct()
{
    FUN_00626d60();
    field_90 = 0;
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
    FUN_00627070((const char *)(size_t)a, look);
    return this;
}

int Class_0073c5d0::FUN_0063a510(unsigned style, const RECT *rect, Class_0073c898 *look)
{
    return FUN_00626f20(style, rect, look ? look : DAT_00a3d2ec[21]);
}

Class_0073c8d0 *Class_0073c5d0::FUN_0062f4c0()
{
    return field_90;
}

void Class_0073c5d0::FUN_0063a540(Class_0073c8d0 *child, int capture)
{
    Class_0073c8d0 *held = field_74;
    if (held)
        ++held->field_4;
    if (child && child == field_74) {
        if (capture)
            field_6c |= 0x400000;
        else
            field_6c &= ~0x400000;
        FUN_0049bd90()->FUN_005e4480(this, capture);
    } else {
        if (field_74)
            field_74->FUN_005463a0_s26(0);
        Class_0073c8d0 *before = held;
        held = child;
        if (child)
            ++child->field_4;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                field_6c |= 0x400000;
            else
                field_6c &= ~0x400000;
            assign_window(field_74, child);
            FUN_0049bd90()->FUN_005e4480(this, capture);
            field_74->FUN_005463a0_s26(1);
        } else if (field_74) {
            field_6c &= ~0x800000;
            FUN_0049bd90()->FUN_005e4480(0, 0);
            clear_slot(field_74);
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
    return field_90->outermost()->FUN_0062aff0(message, id, param);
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
    if (field_8c)
        field_8c->LS_0066c210();
    let_go_window(field_8c);
    destroy_windows(&field_78);
    let_go_window(field_74);
    field_58.release();
    field_58.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- tips ----------------------------------------------------------------------------------

Class_0073c668 *Class_0073c668::FUN_0063a730()
{
    FUN_0065efc0();
    field_58 = 0xffffffff;
    field_5c.field_0 = 0;
    field_5c.init();
    field_60.left = 0;
    field_60.top = 0;
    field_60.right = 0;
    field_60.bottom = 0;
    keep_vftable(this, &vftable);
    return this;
}

int Class_0073c668::FUN_0063a7c0(const WCHAR *text, Class_0073badc *control, int align,
                                 Class_0073c898 *look, const RECT *place)
{
    if (FUN_0063a850(text, &control->field_20, align, look, place, control)) {
        if (this)
            assign_window(control->field_5c, this);
        else
            clear_slot(control->field_5c);
        return 1;
    }
    return 0;
}

int Class_0073c668::FUN_0063a850(const WCHAR *text, const RECT *over, unsigned flags,
                                 Class_0073c898 *look, const RECT *place, Class_0073c8d0 *control)
{
    RECT rect = { 0, 0, 0, 0 };
    if (!look)
        look = DAT_00a3d2ec[19];
    field_60 = *over;
    field_5c.assign(text);
    field_7c = -1;
    field_70 = control;
    Type_006cde90 found;
    SIZE size = FUN_00665980(text, flags >> 17 & 0x40, look->font_called(found), -1, 0);
    if (!place)
        place = over;
    rect.left = place->left;
    rect.top = place->top;
    rect.right = size.cx - look->field_8 + rect.left;
    rect.bottom = size.cy - look->field_c + rect.top;
    field_58 = 0xc000;
    unsigned align = flags & 0x1f;
    if (align == 1)
        field_58 = 0x4000c000;
    else if (align == 0)
        field_58 = 0xc000;
    else if (align == 2)
        field_58 = 0x2000c000;
    if (flags & 0x800000)
        field_58 |= 0x1000000;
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
    field_58 &= ~0x8000;
    FUN_00668980(this);
    return 1;
}

int Class_0073c668::FUN_0063aa80()
{
    field_58 &= ~0x8000;
    return 1;
}

int Class_0073c668::FUN_0063aa90()
{
    return field_58 & 0x4000 ? -1 : 0;
}

int Class_0073c668::FUN_0063aaa0(DWORD ticks)
{
    if (!(field_58 & 0x10000)) {
        int y = DAT_00a3d534 / 8;
        int x = DAT_00a3d530 / 8;
        POINT point = { x, y };
        if (PtInRect(&field_60, point) && (!field_70 || FUN_00668150(x, y) == field_70)) {
            if (field_7c == -1) {
                field_74 = x;
                field_7c = ticks;
                field_78 = y;
                return 1;
            }
            if (field_7c < ticks) {
                if (field_58 & 0x4000) {
                    int below = (int)(DAT_00a3d2dc * 24.0f);
                    field_58 &= ~0x4000;
                    // Below the mouse, or above it where there's no room
                    if (field_20.bottom - field_20.top + below + y > (int)DAT_009dcfc4)
                        below = field_20.top - field_20.bottom;
                    y += below;
                    int width = (int)DAT_009dcfc8;
                    if (field_20.right - field_20.left + x > width)
                        x = field_20.left - field_20.right + width;
                    FUN_00667b20(x - field_20.left, y - field_20.top);
                    FUN_0065f2c0();
                }
            } else if (x != field_74 || y != field_78) {
                field_74 = x;
                field_7c = ticks;
                field_78 = y;
            }
            return 1;
        }
    }
    if (field_7c != -1) {
        field_7c = -1;
        if (!(field_58 & 0x4000)) {
            field_58 |= 0x4000;
            FUN_0065f2c0();
        }
    }
    return 1;
}

int Class_0073c668::FUN_0063ac00()
{
    return field_58 & 0x8000;
}

int Class_0073c668::FUN_0063ac10(int on)
{
    turn(on);
    return 1;
}

unsigned Class_0073c668::FUN_0063ac70()
{
    unsigned flags = 0;
    if (!(field_58 & 0x40000000))
        flags = field_58 & 0x20000000 ? 8 : 4;
    if (field_58 & 0x1000000)
        flags |= 0x40;
    return flags;
}

// --- buttons --------------------------------------------------------------------------------

Class_0073b264 *Class_0073b264::FUN_0062f570(unsigned flags)
{
    set_vftable(this, &vftable);
    Class_0073c8d0 **end = &field_70[4];
    int count = 4;
    do {
        end--;
        let_go_window(*end);
    } while (--count);
    let_go_window(field_6c);
    keep_vftable(this, &Class_0073ba34::vftable);
    field_68.release();
    field_68.field_0 = 0;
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
    return field_84;
}

void Class_0073bed0::FUN_0062f640(int message, int param)
{
    field_84->FUN_00639370(message, param);
}

// --- the windows' arrays ---------------------------------------------------------------------

// The same with the elements let go inline
template <class Window>
__forceinline void let_go_windows(Window **element, int count)
{
    for (; count; count--, element++)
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
