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
extern "C" int g_mouse_position;
extern "C" int DAT_00a3d534;
extern "C" int g_screen_width;
extern "C" int g_screen_height;
extern "C" float DAT_00a3d2dc;          // the dialogs' scale, down

// The windows shown, the last the topmost
extern "C" Window *__stdcall FUN_00668150(int x, int y);            // the topmost at a point, or 0
extern "C" void __stdcall FUN_00668980(Window *window);              // taken from them

// Placed for its control, and drawn
__forceinline int Class_0073c02c::put(Window *control, int left, int top, int right,
                                      int bottom, Look *look)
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0073c02c::FUN_006301a0()
{
    return field_58->state();
}

Window *Class_0073c02c::FUN_006301b0()
{
    return field_58;
}

Class_0073c0b0 *Class_0073c0b0::FUN_00630e30(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- sliders ----------------------------------------------------------------

Class_0073bf7c *Class_0073bf7c::FUN_0062f660(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(thumb);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_0073bf7c::destruct()
{
    set_vftable(this, &vftable);
    let_go_window(thumb);
    destroy_control(this);
}

int Class_0073bf7c::FUN_0062f720(unsigned flags, const RECT *rect, Window *window, int id,
                                 Look *look, Look *thumb, unsigned where)
{
    RECT whole;
    field_6c = 0;
    Class_0073c02c *part = new_part<Class_0073c02c>();
    if (this->thumb)
        this->thumb->release_reference();
    this->thumb = part;
    if (flags & 0x10000) {
        if (!FUN_0062b080(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = height(look->piece(0, 1)) + screen_place.top;
        int end = screen_place.bottom - height(look->piece(0, 2));
        field_70 = end - height(thumb->piece(0, 0)) - start;
        field_74 = start;
        int last = height(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)this->thumb;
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
        int start = width(look->piece(0, 3)) + screen_place.left;
        int end = screen_place.right - width(look->piece(0, 4));
        field_70 = end - width(thumb->piece(0, 0)) - start;
        field_74 = start;
        int last = width(thumb->piece(0, 0)) + start;
        Type_005d6b60 place;
        Class_0073c02c *made = (Class_0073c02c *)this->thumb;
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

Window *Class_0073bf7c::FUN_0062faf0(int index)
{
    if (index == 0)
        return thumb;
    return 0;
}

int Class_0073bf7c::FUN_0062fb10(int x, int y)
{
    if (control_flags & 0x10000)
        field_74 += y;
    else
        field_74 += x;
    return 1;
}

int Class_0073bf7c::FUN_0062fb50(int x, int y)
{
    int on;
    if (control_flags & 0x10000) {
        if (y < field_74)
            on = 1;
        else if (y < thumb->screen_place.top)
            on = 2;
        else if (y < thumb->screen_place.bottom)
            on = 0;
        else if (y >= height(thumb->screen_place) + field_70 + field_74)
            on = -1;
        else
            on = -2;
    } else {
        if (x < field_74)
            on = 1;
        else if (x < thumb->screen_place.left)
            on = 2;
        else if (x < thumb->screen_place.right)
            on = 0;
        else if (x >= width(thumb->screen_place) + field_70 + field_74)
            on = -1;
        else
            on = -2;
    }
    if (magnitude(on) == 2 && control_flags & 0x20000)
        on = on > 0 ? 1 : -1;
    return on;
}

int Class_0073bf7c::FUN_0062fc00(int x, int y, int keys)
{
    if (control_flags & 1)
        return 0;
    int on = field_78 = FUN_0062fb50(x, y);
    if (magnitude(on) == 2) {
        float at;
        if (control_flags & 0x10000)
            at = (float)(y - height(thumb->screen_place) / 2 - field_74);
        else
            at = (float)(x - width(thumb->screen_place) / 2 - field_74);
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
        parent()->FUN_005e4480(this, 1);
    return 1;
}

int Class_0073bf7c::FUN_0062fd70(int x, int y, int keys)
{
    int captured;
    if (parent()->FUN_005463a0_s28(&captured) == this && captured) {
        if (field_78 == 0) {
            float at;
            if (control_flags & 0x10000)
                at = (float)(thumb->screen_place.top - field_74);
            else
                at = (float)(thumb->screen_place.left - field_74);
            at = FUN_00630150(at / field_70, 0);
            field_6c = -1;
            put(at);
        }
        FUN_00630160_s43(field_6c, 1);
        parent()->FUN_005e4480(0, 0);
        return 1;
    }
    return 0;
}

int Class_0073bf7c::FUN_0062fe90(int x, int y, int keys)
{
    int captured;
    if (parent()->FUN_005463a0_s28(&captured) == this && captured) {
        int on = FUN_0062fb50(x, y);
        if (field_78 == 0) {
            // The control's breadth, for the thumb's length
            float at;
            int size = control_flags & 0x10000 ? width(screen_place) : height(screen_place);
            if (control_flags & 0x10000) {
                if (y - size / 2 < field_74) {
                    thumb->move_by(0, field_74 - thumb->screen_place.top);
                    FUN_00630160_s43(0, 0);
                } else if (y - size / 2 > field_70 + field_74) {
                    thumb->move_by(0, field_70 - thumb->screen_place.top + field_74);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(y - size / 2 - field_74) / field_70, 0);
                    thumb->move_by(0, (int)(__int64)(field_70 * at + field_74
                                                     - thumb->screen_place.top));
                    FUN_00630160_s43(at, 0);
                }
            } else {
                if (x - size / 2 < field_74) {
                    thumb->move_by(field_74 - thumb->screen_place.left, 0);
                    FUN_00630160_s43(0, 0);
                } else if (x - size / 2 > field_70 + field_74) {
                    thumb->move_by(field_70 - thumb->screen_place.left + field_74, 0);
                    FUN_00630160_s43(1, 0);
                } else {
                    at = FUN_00630150((float)(x - size / 2 - field_74) / field_70, 0);
                    thumb->move_by((int)(__int64)(field_70 * at + field_74
                                                  - thumb->screen_place.left), 0);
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

KeptFloat Class_0073bf7c::FUN_00630150(float at, int step)
{
    return at;
}

// --- scroll bars ------------------------------------------------------------

ScrollBar *ScrollBar::construct()
{
    construct_control(this);
    thumb = 0;
    field_7c = 0;
    field_80 = 0;
    keep_vftable(this, &vftable);
    field_84 = 100;
    return this;
}

int ScrollBar::FUN_006301f0(unsigned flags, const RECT *rect, Window *window, int id,
                            Look *look)
{
    unsigned where = in_pixels(flags);
    unsigned own = bits(flags);
    if (flags & 1) {
        own |= 0x10000;
        if (!look)
            look = g_looks[10];
        if (flags & 2)
            where |= 1;
        else if (flags & 4)
            where |= 2;
    } else {
        look = g_looks[13];
        if (flags & 2)
            where |= 4;
        else if (flags & 4)
            where |= 8;
    }
    Look *thumb = g_looks[*look->values(0, 2)];
    return FUN_0062f720(own, rect, window, id, look, thumb, where);
}

int ScrollBar::FUN_00630310(int value, int redraw)
{
    if (value < field_80 || value > field_84)
        return 0;
    if (field_7c != value) {
        field_7c = value;
        put((float)(value - field_80) / (field_84 - field_80));
        if (redraw)
            update();
    }
    return 1;
}

void ScrollBar::FUN_006303e0(int low, int high, int redraw)
{
    field_80 = low;
    field_84 = high;
    if (low >= high) {
        if (!(control_flags & 1) && !(control_flags & 0x4000)) {
            control_flags |= 0x4000;
            update();
        }
        return;
    }
    if (field_7c < low)
        field_7c = low;
    if (field_7c > high)
        field_7c = high;
    put((float)(field_7c - low) / (high - low));
    if (redraw)
        update();
}

KeptFloat ScrollBar::FUN_006304c0(float at, int step)
{
    float range = (float)(field_84 - field_80);
    int value = (int)(__int64)(range * at + field_80 + 0.5);
    if (step == 1) {
        if (value > field_80)
            value--;
    } else if (step == -1) {
        if (value < field_84)
            value++;
    }
    return (value - field_80) / range;
}

void ScrollBar::FUN_00630530(float at, int last)
{
    field_7c = (int)(__int64)((field_84 - field_80) * at + field_80 + 0.5);
    FUN_00630580(field_7c, last);
}

int ScrollBar::FUN_00630580(int value, int last)
{
    if (field_60 != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

void Class_0073c26c::FUN_006320c0(int value, int last)
{
    ((ScrollControl *)parent())->FUN_00631eb0(this, value, last);
}

// --- a slider with a value ----------------------------------------------------

Class_0073b690 *Class_0073b690::construct()
{
    construct_control(this);
    thumb = 0;
    field_7c = 0;
    field_80 = 0;
    field_84 = 100;
    field_98 = 0;
    field_90 = 0;
    set_vftable(this, &vftable);
    field_94 = 100;
    return this;
}

int Class_0073b690::FUN_00630620(unsigned flags, const RECT *rect, Window *window, int id,
                                 Look *look)
{
    if (!look)
        look = g_looks[15];
    Look *thumb = g_looks[*look->values(0, 2)];
    unsigned where = in_pixels(flags);
    return FUN_0062f720(bits(flags), rect, window, id, look, thumb, where);
}

void Class_0073b690::set_range(int low, int high, int put)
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

void Class_0073b690::set_value(int value)
{
    field_98 = value;
    put((float)(value - field_90) / (field_94 - field_90));
}

KeptFloat Class_0073b690::FUN_00630860(float at, int step)
{
    float range = (float)(field_94 - field_90);
    int value = (int)(__int64)(range * at + field_90 + 0.5);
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
    int value = (int)(__int64)((field_94 - field_90) * at + field_90 + 0.5);
    field_98 = value;
    if (field_60 != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

// --- progress bars ------------------------------------------------------------

ProgressBar *ProgressBar::construct()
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

ProgressBar *ProgressBar::FUN_006309a0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_68);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- controls with scroll bars ------------------------------------------------

ScrollControl *ScrollControl::construct()
{
    construct_control(this);
    bar_across = 0;
    bar_upright = 0;
    field_70 = 0;
    focus = 0;
    keep_vftable(this, &vftable);
    return this;
}

__forceinline void ScrollControl::destroy()
{
    set_vftable(this, &vftable);
    let_go_window(focus);
    let_go_window(field_70);
    let_go_window(bar_upright);
    let_go_window(bar_across);
    destroy_control(this);
}

ScrollControl *ScrollControl::FUN_00630e90(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

void ScrollControl::destruct()
{
    destroy();
}

int ScrollControl::FUN_00630ff0(unsigned flags, const RECT *rect, Look *look,
                                  Window *window, int id, unsigned where)
{
    return FUN_0062b080(flags, rect, look, window, id, where);
}

template <class T>
__forceinline void clear_slot_called(T *&slot)
{
    Window *none = 0;
    if (slot)
        slot->release_reference();
    slot = (T *)none;
}

__forceinline Class_0073c26c *new_bar()
{
    Class_0073c26c *bar = (Class_0073c26c *)allocate_cleared(sizeof *bar);
    if (bar) {
        bar->construct();
        bar->field_88 = 0;
        set_vftable(bar, &Class_0073c26c::vftable);
        return bar;
    }
    return 0;
}

// Made for a control, which has the only reference to it: its window's list
// lets go of it
__forceinline int Class_0073c26c::make(unsigned flags, RECT rect, Window *window,
                                       ScrollControl *control, Look *look)
{
    field_88 = control;
    if (!FUN_006301f0(flags, &rect, window, -1, look))
        return 0;
    ++references;
    ((Dialog *)window)->FUN_00629300(this);
    return 1;
}

// The corner put between two bars
__forceinline int Class_0073c1e8::make(RECT rect, Window *control, Look *look)
{
    if (!look)
        look = g_looks[12];
    field_58 = control;
    rect.bottom = rect.top + look->height;
    rect.right = rect.left + look->width;
    if (!Window::FUN_0065f100(&rect, look))
        return 0;
    update();
    return 1;
}

// A bar is made when its range isn't empty, or when the control always has
// it; the other bar, if it's there, is made again to leave room for it, and
// the corner between them. Without a range it's taken away, or disabled. The
// other's old lowest value is compared with the range's highest, which looks
// like a slip.
int ScrollControl::FUN_00631020(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!bar_across && (low < high || control_flags & 0x20000) && !(control_flags & 0x80000)) {
        Look *look = g_looks[this->look->called_values(0, 2)[0]];
        Look *upright = g_looks[this->look->called_values(0, 2)[1]];
        // None if there's no room for it
        if (!bar_upright && height(inner_place()) <= look->height)
            return 0;
        if (bar_upright && height(inner_place()) <= upright->height + look->height)
            return 0;
        rect.left = screen_place.left + width(this->look->piece(0, 3));
        rect.bottom = screen_place.bottom - height(this->look->piece(0, 2));
        if (bar_upright)
            rect.right = bar_upright->screen_place.left;
        else
            rect.right = screen_place.right - width(this->look->piece(0, 4));
        rect.top = rect.bottom - look->height;
        take_called(bar_across, (ScrollBar *)new_bar());
        Class_0073c26c *bar = (Class_0073c26c *)bar_across;
        bar->make(0x90000000, rect, field_58, this, look);
        if (bar_upright) {
            first = bar_upright->field_80;
            last = bar_upright->field_84;
            value = bar_upright->field_7c;
            int disabled = bar_upright->control_flags & 1;
            rect = bar_upright->screen_place;
            rect.bottom = bar_across->screen_place.top;
            take_called(bar_upright, (ScrollBar *)new_bar());
            ((Class_0073c26c *)bar_upright)->make(0x90000001, rect, field_58, this, 0);
            bar_upright->FUN_006303e0(first, last, 1);
            bar_upright->set_called(value);
            bar_upright->change_bits_called(1, disabled);
            if (first >= high)
                bar_upright->change_bits_called(1, 1);
            take_called(field_70, (Window *)new_part<Class_0073c1e8>());
            rect.top = bar_across->screen_place.top;
            rect.left = bar_upright->screen_place.left;
            look = g_looks[this->look->called_values(0, 2)[2]];
            Class_0073c1e8 *corner = (Class_0073c1e8 *)field_70;
            corner->make(rect, this, look);
        }
    }
    if (bar_across && low < high) {
        bar_across->change_bits_called(1, 0);
        bar_across->FUN_006303e0(low, high, 1);
    }
    if (bar_across && low >= high) {
        if (control_flags & 0x20000) {
            bar_across->set_called(0);
            bar_across->change_bits_called(1, 1);
        } else {
            clear_slot_called(bar_across);
            if (bar_upright) {
                clear_slot_called(field_70);
                first = bar_upright->field_80;
                last = bar_upright->field_84;
                value = bar_upright->field_7c;
                rect = bar_upright->screen_place;
                rect.bottom = screen_place.bottom - height(look->freed_piece(0, 2));
                take_called(bar_upright, (ScrollBar *)new_bar());
                Look *look = g_looks[this->look->freed_values(0, 2)[1]];
                Class_0073c26c *upright = (Class_0073c26c *)bar_upright;
                upright->make(0x90000001, rect, field_58, this, look);
                bar_upright->FUN_006303e0(first, last, 1);
                bar_upright->set_called(value);
            }
        }
    }
    return 1;
}

// The bar across is made again as an upright one when this one goes: the
// original's slip
int ScrollControl::FUN_00631710(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!bar_upright && (low < high || control_flags & 0x10000) && !(control_flags & 0x40000)) {
        Look *across = g_looks[look->called_values(0, 2)[0]];
        Look *look = g_looks[this->look->called_values(0, 2)[1]];
        // The bar across goes if there's no room for both
        if ((!bar_upright && height(inner_place()) <= across->height)
            || (bar_upright && height(inner_place()) <= look->height + across->height)) {
            clear_slot_called(bar_across);
            clear_slot_called(field_70);
        }
        look = g_looks[this->look->called_values(0, 2)[1]];
        inner_place();
        if (height(inner_place()) < look->height)
            clear_slot_called(bar_across);
        rect = inner_place();
        rect.left = rect.right - look->width;
        take_called(bar_upright, (ScrollBar *)new_bar());
        Class_0073c26c *bar = (Class_0073c26c *)bar_upright;
        bar->make(0x90000001, rect, field_58, this, look);
        if (bar_across) {
            first = bar_across->field_80;
            last = bar_across->field_84;
            value = bar_across->field_7c;
            int disabled = bar_across->control_flags & 1;
            rect = bar_across->screen_place;
            rect.right = bar_upright->screen_place.left;
            take_called(bar_across, (ScrollBar *)new_bar());
            ((Class_0073c26c *)bar_across)->make(0x90000000, rect, field_58, this, 0);
            bar_across->FUN_006303e0(first, last, 1);
            bar_across->set_called(value);
            bar_across->change_bits_called(1, disabled);
            if (first >= high)
                bar_upright->change_bits_called(1, 1);
            take_called(field_70, (Window *)new_part<Class_0073c1e8>());
            rect.top = bar_across->screen_place.top;
            rect.left = bar_upright->screen_place.left;
            look = g_looks[this->look->called_values(0, 2)[2]];
            Class_0073c1e8 *corner = (Class_0073c1e8 *)field_70;
            corner->make(rect, this, look);
        }
    }
    if (bar_upright && low < high) {
        bar_upright->change_bits_called(1, 0);
        bar_upright->FUN_006303e0(low, high, 1);
    }
    if (bar_upright && low >= high) {
        if (control_flags & 0x10000) {
            bar_upright->set_called(0);
            bar_upright->change_bits_called(1, 1);
        } else {
            clear_slot_called(bar_upright);
            if (bar_across) {
                clear_slot_called(field_70);
                first = bar_across->field_80;
                last = bar_across->field_84;
                value = bar_across->field_7c;
                rect = bar_across->screen_place;
                rect.right = screen_place.right - width(look->freed_piece(0, 4));
                take_called(bar_across, (ScrollBar *)new_bar());
                Look *look = g_looks[this->look->freed_values(0, 2)[0]];
                Class_0073c26c *across = (Class_0073c26c *)bar_across;
                across->make(0x90000001, rect, field_58, this, look);
                bar_across->FUN_006303e0(first, last, 1);
                bar_across->set_called(value);
            }
        }
    }
    return 1;
}

Window *ScrollControl::FUN_00631e00(int index)
{
    switch (index) {
    case 0:
        return *(bar_across ? &bar_across : &bar_upright);
    case 1:
        if (bar_across) {
            if (bar_upright)
                return bar_upright;
        }
        return 0;
    case 2:
        return field_70;
    }
    return 0;
}

Window *ScrollControl::FUN_00631e50(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&screen_place, point) && !(control_flags & 0x4001)) {
        Window *found;
        if (bar_upright && (found = bar_upright->FUN_00667ca0(x, y)))
            return found;
        if (bar_across && (found = bar_across->FUN_00667ca0(x, y)))
            return found;
        return this;
    }
    return 0;
}

void ScrollControl::FUN_00631eb0(ScrollBar *bar, int value, int last)
{
    if (bar_upright == bar)
        FUN_00630160_s44(value, last);
    else
        FUN_00630160_s43(value, last);
}

int ScrollControl::FUN_00631ee0(int x, int y, int keys)
{
    if (focus)
        return focus->FUN_00667c90_s18(x, y, keys);
    parent()->FUN_005e4480(this, 0);
    return 0;
}

int ScrollControl::FUN_00631f20(int focus)
{
    HeldWindow child;
    if (!focus) {
        if (this->focus) {
            child.set(this->focus);
            child.field_0->set_focus(0);
            clear_slot(this->focus);
        }
    } else if (this->focus) {
        child.set(this->focus);
        child.field_0->set_focus(1);
    }
    return 1;
}

Window *ScrollControl::FUN_00631fa0(int *captured)
{
    *captured = 1;
    return focus;
}

void ScrollControl::FUN_00631fc0(Window *child, int capture)
{
    if (child)
        assign_window(focus, child);
    else
        clear_slot(focus);
    parent()->FUN_005e4480(this, capture);
}

RECT ScrollControl::FUN_00632030()
{
    RECT rect = Window::inner_place();
    if (bar_upright)
        rect.right = bar_upright->screen_place.left;
    if (bar_across)
        rect.bottom = bar_across->screen_place.top;
    return rect;
}

void ScrollControl::FUN_00632080(RECT *rect)
{
    Window::place_inside_frame(rect);
    if (bar_upright)
        rect->right = bar_upright->screen_place.left;
    if (bar_across)
        rect->bottom = bar_across->screen_place.top;
}

// --- a list's lines -------------------------------------------------------------

Class_0073c320 *Class_0073c320::FUN_006320f0(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_58.release();
    field_58.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

const WCHAR *Class_0073c320::FUN_00632140()
{
    return field_58.buffer->text;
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

__forceinline ScrollControl *construct_scrolled(ScrollControl *control)
{
    construct_control(control);
    control->bar_across = 0;
    control->bar_upright = 0;
    control->field_70 = 0;
    control->focus = 0;
    return control;
}

ListControl *ListControl::construct()
{
    construct_scrolled(this);
    construct_window_array(&texts);
    construct_window_array(&field_8c);
    construct_window_array(&field_a0);
    construct_window_array(&field_b4);
    selected_line = -1;
    construct_window_array(&shown_lines);
    first_line = 0;
    keep_vftable(this, &vftable);
    return this;
}

int ListControl::FUN_006323a0(unsigned flags, const RECT *rect, Window *window, int id,
                              Look *look)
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
    if (!FUN_0062b080(own | bits(flags), rect, look ? look : g_looks[6], window, id,
                      in_pixels(flags)))
        return 0;
    if (own & 0x10000)
        FUN_00631710(0, 0);
    if (own & 0x20000)
        FUN_00631020(0, 0);
    return 1;
}

void ListControl::FUN_006324d0(int on)
{
    if (on)
        control_flags |= 0x8000000;
    else
        control_flags &= ~0x8000000;
}

unsigned ListControl::FUN_00632500(int enable)
{
    if (!enable && control_flags & 2)
        FUN_005e4480(0, 0);
    unsigned was = control_flags & 1;
    set_bits(!enable ? control_flags | 1 : control_flags & ~1);
    return was;
}

__forceinline void ScrollControl::focus_on(Window *child)
{
    if (child)
        assign_window(focus, child);
    else
        clear_slot(focus);
}

void ListControl::FUN_006325b0(Window *child, int capture)
{
    focus_on(child);
    if (!(control_flags & 0x2000000) && !child)
        parent()->FUN_005e4480(0, 0);
    else
        parent()->FUN_005e4480(this, capture);
}

Window *ListControl::FUN_00632650(int index)
{
    if (index < shown_lines.count) {
        HeldWindow line;
        line.set(shown_lines.elements[index]);
        return line.field_0;
    }
    index -= shown_lines.count;
    switch (index) {
    case 0:
        return *(bar_across ? &bar_across : &bar_upright);
    case 1:
        if (bar_across) {
            if (bar_upright)
                return bar_upright;
        }
        return 0;
    case 2:
        return field_70;
    }
    return 0;
}

// The same with the look-up a call too
__forceinline GameFont *Look::called_font(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.FUN_004961e0(state, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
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
    if (index >= bytes.count) {
        bytes.FUN_0063acb0(index + count, -1, 1);
    } else {
        int size = bytes.count;
        bytes.FUN_0063acb0(size + count, -1, 1);
        pass_elements(&bytes.elements[size], count);
        FUN_0071eb10(&bytes.elements[index + count], &bytes.elements[index], size - index);
        construct_elements(&bytes.elements[index], count);
    }
    for (; count; count--)
        bytes.elements[index++] = value;
}

__forceinline void remove_at(Class_00751cc0 &bytes, int index)
{
    int move = bytes.count - (index + 1);
    pass_elements(&bytes.elements[index], 1);
    if (move)
        memcpy(&bytes.elements[index], &bytes.elements[index + 1], move);
    bytes.count--;
}

// A new line, with the empty text
__forceinline Class_0073c320 *new_line()
{
    Class_0073c320 *line = (Class_0073c320 *)allocate_cleared(sizeof *line);
    if (line) {
        line->construct();
        line->field_58.buffer = 0;
        line->field_58.init();
        set_vftable(line, &Class_0073c320::vftable);
        return line;
    }
    return 0;
}

// What it shows, its color's index and how it's drawn (field_40's bits 26
// and 27 of its list), and where
__forceinline void Class_0073c320::show(const RECT *rect, Look *look, const WCHAR *text,
                                       int hidden, BYTE data, unsigned tabs, unsigned plain,
                                       int across)
{
    field_58.assign(text);
    field_5c = across;
    field_60 = (hidden ? 0 : 1) | 0x8001 | (plain ? 0x20000 : 0) | (tabs ? 0x10000 : 0) | (data | 0x80) << 8;
    Class_0073c320::FUN_0065f100(rect, look);
}

// The array of a list's strings: MFC's InsertAt with a count of one, inline
__forceinline void insert_at(LSClass_00759cf0 &texts, int index, WideText &text)
{
    int size = texts.count;
    if (index >= size) {
        texts.FUN_004095a0(index + 1, -1, 1);
    } else {
        texts.FUN_004095a0(size + 1, -1, 1);
        destruct_strings(&texts.elements[size], 1);
        FUN_0071eb10(&texts.elements[index + 1], &texts.elements[index],
                     (size - index) * sizeof *texts.elements);
        construct_strings(&texts.elements[index], 1);
    }
    texts.elements[index].ref(&text);
}

// And of the room each of them takes
__forceinline void insert_at(LSClass_00759ce0 &sizes, int index, const SIZE &size)
{
    int count = sizes.count;
    if (index >= count) {
        sizes.LS_0067ece0(index + 1, -1, 1);
    } else {
        sizes.LS_0067ece0(count + 1, -1, 1);
        FUN_0071eb10(&sizes.elements[index + 1], &sizes.elements[index],
                     (count - index) * sizeof *sizes.elements);
        memset(&sizes.elements[index], 0, sizeof *sizes.elements);
    }
    sizes.elements[index] = size;
}

// How many lines there are from the first shown to the one that goes over the
// place's bottom, or to the last; and how high they are together. All in the
// font of the lines' look, whatever its state
int ListControl::LS_006401e0(int *room)
{
    Look *look = g_looks[this->look->found_values_freed(0, 2)[3]];
    int lines = 0;
    int all = 0;
    while (all <= height(inner_place()) && first_line + lines < texts.size()) {
        SIZE size = measure_text(texts.at(first_line + lines).chars(), control_flags >> 20 & 0x40,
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
__forceinline int ListControl::bar_changed()
{
    int lines = LS_006401e0(0);
    if (!(control_flags & 0x10000) && !bar_upright && lines < texts.size()) {
        FUN_00631710(0, texts.size() - lines - 1);
        return 1;
    }
    if (!(control_flags & 0x10000) && bar_upright && lines == texts.size()) {
        if (bar_upright)
            bar_upright->release_reference();
        bar_upright = 0;
        return 1;
    }
    return 0;
}

// A line of those on the screen as its text is, not selected
__forceinline void ListControl::show_line(int index, const RECT *client, Look *look,
                                          BYTE data)
{
    shown_lines.at(index)->show(client, look, texts.at(first_line + index).chars(), 0, data,
                                control_flags & 0x4000000, control_flags & 0x8000000,
                                window_in(bar_across) ? bar_across->at() : 0);
    shown_lines.at(index)->update();
}

// The line's put where it belongs when the list is sorted; else where it's
// asked for. The bars are made or given a longer range, the lines on the
// screen moved down, and the new one shown if it's among them. 0 if the line
// is before the first or after the last
int ListControl::FUN_006326d0(int line, const WCHAR *text, BYTE data)
{
    RECT client = { 0, 0, 0, 0 };
    int remade = 0;
    int again;
    int i;
    if (line < 0 || line > texts.size())
        return 0;
    Look *look = g_looks[this->look->freed_values(0, 2)[3]];
    SIZE size = measure_text(text, control_flags >> 20 & 0x40, look->called_font(0), 0, 0);
    int widest = size.cx;
    int room = 0;
    int lines = LS_006401e0(&room);
    client = inner_place();
    do {
        again = 0;
        if (texts.size() + 1 > lines) {
            if (bar_upright) {
                FUN_00631710(0, texts.size() - lines + 2);
            } else if (!(control_flags & 0x40000)
                       && (control_flags & 0x10000 || lines < texts.size()
                           || size.cy + room >= height(inner_place()))) {
                FUN_00631710(0, 1);
                client = inner_place();
                again = remade = 1;
                for (i = 0; i < field_8c.count; i++)
                    if (field_8c.elements[i].cx > widest)
                        widest = field_8c.elements[i].cx;
            }
        }
        if (widest > width(client)) {
            if (bar_across) {
                int over = widest - width(client);
                if (over > bar_across->field_84 || bar_across->is_disabled() && over > 0)
                    FUN_00631020(bar_across->field_80, over);
            } else if (!(control_flags & 0x80000)) {
                FUN_00631020(0, widest - width(client));
                client = inner_place();
                again = remade = 1;
            }
        }
    } while (again);
    if (control_flags & 0x400000) {
        for (i = 0; i < texts.size(); i++)
            if (wcscmp(texts.at(i).chars(), text) > 0)
                break;
        line = i;
    }
    {
        WideText kept;
        kept.make(text);
        insert_at(texts, line, kept);
        kept.release();
    }
    insert_at(field_8c, line, size);
    insert_at(field_b4, line, data, 1);
    if (selected_line >= line)
        selected_line++;
    if ((int)(control_flags & 0x300000) >= 0x200000)
        insert_at(field_a0, line, 0, 1);
    if (line < first_line) {
        if (!(control_flags & 0x40000)) {
            first_line++;
            bar_upright->set_called(first_line);
        }
        if (!remade) {
            if (!bar_changed())
                return 1;
            remade = 1;
        }
    }
    if (line >= first_line + lines + 1) {
        if (bar_changed())
            remade = 1;
        else if (!remade)
            return 1;
    }
    line -= first_line;
    if (remade) {
        FUN_00633cb0(&client, look);
        return 1;
    }
    if (line && (line > shown_lines.size() || !shown_lines.at(line - 1)))
        return 1;
    shown_lines.insert_at(line, new_line(), 1);
    if (line)
        client.top = shown_lines.at(line - 1)->screen_place.bottom;
    if (client.top + size.cy < inner_place().bottom)
        client.bottom = client.top + size.cy;
    else
        client.bottom = inner_place().bottom;
    show_line(line, &client, look, field_b4.elements[first_line + line]);
    shown_lines.at(line)->give_up();
    for (i = line + 1; i < shown_lines.size(); i++) {
        shown_lines.at(i)->move_by(0, height(shown_lines.at(line)->screen_place));
        if (shown_lines.at(i)->screen_place.top >= inner_place().bottom) {
            shown_lines.remove_at_freed(i);
            i--;
        } else {
            // One that meets the frame's bottom is made again, up to the
            // place's: with the byte of the line after those there were
            Class_0073c320 *shown = shown_lines.at(i);
            const RECT &frame = this->look->freed_piece(0, 2);
            if (shown->screen_place.bottom >= inner_place().bottom - height(frame)) {
                client.top = shown_lines.at(i)->screen_place.top;
                client.bottom = inner_place().bottom;
                Class_0073c320 *&last = shown_lines.elements[i];
                if (last)
                    last->give_up();
                last = 0;
                Class_0073c320 *made = new_line();
                Class_0073c320 *&place = shown_lines.elements[i];
                if (place)
                    place->give_up();
                place = made;
                show_line(i, &client, look, field_b4.elements[first_line + lines]);
            }
        }
    }
    if (bar_changed())
        FUN_00633cb0(TEMPORARY(inner_place()), look);
    return 1;
}

int ListControl::FUN_006331e0(int line)
{
    RECT client = { 0, 0, 0, 0 };
    int remade = 0;
    int again;
    int i;
    if (line < 0 || line >= texts.size())
        return 0;
    Look *look = shown_lines.at(0)->look;
    int widest = 0;
    for (i = 0; i < texts.size(); i++) {
        if (i != line) {
            SIZE size = field_8c.elements[i];
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    client = inner_place();
    do {
        again = 0;
        if (bar_upright) {
            if (LS_006401e0(0) < texts.size() - 1) {
                FUN_00631710(0, texts.size() - LS_006401e0(0) - 1);
            } else if (!bar_upright->is_disabled()) {
                FUN_00631710(0, 0);
                client = inner_place();
                again = remade = 1;
            }
        }
        if (bar_across) {
            int over = widest - width(client);
            if (over > 0) {
                if (over < bar_across->at()) {
                    bar_across->set_called(over);
                    remade = 1;
                }
                FUN_00631020(0, over);
            } else if (!bar_across->is_disabled()) {
                FUN_00631020(0, 0);
                client = inner_place();
                again = remade = 1;
            }
        }
    } while (again);
    texts.remove_at(line);
    int move = field_8c.count - (line + 1);
    if (move)
        memcpy(&field_8c.elements[line], &field_8c.elements[line + 1],
               move * sizeof *field_8c.elements);
    field_8c.count--;
    remove_at(field_b4, line);
    if ((int)(control_flags & 0x300000) >= 0x200000)
        remove_at(field_a0, line);
    if (selected_line == line)
        selected_line = -1;
    if (selected_line > line)
        selected_line--;
    if (line < first_line) {
        first_line--;
        if (bar_upright)
            bar_upright->set_called(first_line);
        if (!remade) {
            if (!bar_changed())
                return 1;
            remade = 1;
        }
    }
    int lines = LS_006401e0(0);
    // The original takes the one after the last on the screen too, and copies
    // past the array's end
    if (line >= first_line && line < first_line + shown_lines.size()) {
        shown_lines.remove_at_freed(line - first_line);
        lines--;
        remade = 1;
    }
    if (line >= first_line + lines) {
        if (bar_changed())
            remade = 1;
        else if (!remade)
            return 1;
    }
    line -= first_line;
    if (first_line && first_line + lines > texts.size()) {
        first_line--;
        if (bar_upright)
            bar_upright->set_called(first_line);
        remade = 1;
    }
    if (!remade) {
        int gone = height(shown_lines.at(line)->screen_place);
        shown_lines.remove_at_freed(line);
        for (i = line; i < shown_lines.size(); i++)
            shown_lines.at(i)->move_by(0, -gone);
        if (first_line + i < texts.size()) {
            SIZE size = measure_text(texts.at(first_line + i).chars(),
                                     (control_flags & 0x4000000 | 0x8000000) >> 20,
                                     look->found_font_freed(0), -1, 0);
            client.top = shown_lines.at(i - 1)->screen_place.bottom;
            const RECT &frame = this->look->freed_piece(0, 2);
            if (client.top + size.cy < inner_place().bottom - height(frame))
                client.bottom = client.top + size.cy;
            else
                client.bottom = inner_place().bottom - height(frame);
            shown_lines.add(new_line());
            show_line(i, &client, look, field_b4.elements[first_line + i]);
            shown_lines.at(i)->give_up();
        }
        if (!bar_changed())
            return 1;
    }
    FUN_00633cb0(&client, look);
    return 1;
}

// The first shown moved until the line's among those that fit whole
int ListControl::scroll_to_line(int line)
{
    int room;
    RECT client = inner_place();
    int last = LS_006401e0(&room) - 1;
    if (line >= texts.count)
        line = texts.count - 1;
    if (line < 0)
        line = 0;
    if (line < first_line) {
        first_line = line;
    } else if (line >= first_line + last) {
        while (line > first_line + last
               || line == first_line + last && room > height(inner_place())) {
            first_line++;
            last = LS_006401e0(&room);
            inner_place();
            last--;
        }
    } else {
        return 1;
    }
    if (bar_upright)
        bar_upright->set_cleared(first_line);
    if (shown_lines.size())
        FUN_00633cb0(&client, shown_lines.at(0)->look);
    return 1;
}

// The lines from the first shown, as many as fit in the place, each made
// again; then those that are selected shown so. Without a look, the one they
// have is kept, and they're measured in the state's font
void ListControl::FUN_00633cb0(const RECT *rect, Look *look)
{
    RECT client = *rect;
    int i;
    if (!look)
        look = shown_lines.size() ? shown_lines.at(0)->look
                                : g_looks[this->look->freed_values(0, 2)[3]];
    shown_lines.FUN_0063b4f0(0, -1, 1);
    int room;
    int lines = LS_006401e0(&room);
    for (i = 0; i < lines; i++) {
        shown_lines.add_called(new_line());
        const WCHAR *text = texts.at(first_line + i).chars();
        unsigned flags = (control_flags & 0x4000000 | 0x100000) >> 20;
        GameFont *font = look ? look->FUN_006378e0(0)
                                   : this->look->FUN_006378e0(state());
        SIZE size = measure_text(text, flags, font,
                                 flags & 0x10 ? width(inner_place()) : -1, 0);
        client.bottom = client.top + size.cy < rect->bottom ? client.top + size.cy : rect->bottom;
        shown_lines.at(i)->show(&client, look, texts.at(first_line + i).chars(),
                                is_marked(first_line + i), field_b4.elements[first_line + i],
                                control_flags & 0x4000000, control_flags & 0x8000000,
                                window_in(bar_across) ? bar_across->at() : 0);
        shown_lines.at(i)->update();
        shown_lines.at(i)->give_up();
        client.top = client.bottom;
    }
    if (selected_line >= first_line && selected_line < first_line + i) {
        shown_lines.at(selected_line - first_line)->field_60 &= ~1;
        shown_lines.at(selected_line - first_line)->update();
    }
    for (int line = first_line; line < first_line + i && line < field_a0.count; line++) {
        if (field_a0.elements[line]) {
            shown_lines.at(line - first_line)->field_60 &= ~1;
            shown_lines.at(line - first_line)->update();
        }
    }
}

int ListControl::FUN_00634750(int x, int y, int keys)
{
    if (focus)
        return focus->FUN_00667c90_s18(x, y, keys);
    parent()->FUN_005e4480(control_flags & 0x2000000 ? this : 0, 0);
    return 0;
}

int ListControl::FUN_006347a0(int x, int y, int keys)
{
    int line = shown_lines.count - 1;
    for (; line >= 0; line--) {
        POINT point = { x, y };
        Class_0073c320 *shown = shown_lines.elements[line];
        if (PtInRect(&shown->screen_place, point))
            break;
    }
    if (line < 0)
        return 0;
    return send(WM_LBUTTONDBLCLK, MAKELONG(x, y));
}

int ListControl::FUN_00634b80(int focus)
{
    {
        HeldWindow child;
        if (!focus) {
            if (this->focus) {
                child.set(this->focus);
                child.field_0->set_focus(0);
                Window *none = 0;
                if (this->focus)
                    this->focus->release_reference();
                this->focus = none;
            }
        } else if (this->focus) {
            child.set(this->focus);
            child.field_0->set_focus(1);
        }
    }
    if (!focus)
        control_flags &= ~0x1800000;
    if (focus)
        set_bits(control_flags | 2);
    else
        set_bits(control_flags & ~2);
    update();
    return 1;
}

int ListControl::FUN_00634d80(int x, int last)
{
    for (int i = 0; i < shown_lines.count; i++)
        shown_lines.elements[i]->field_5c = x;
    update();
    return 1;
}

int ListControl::select_line(int line)
{
    if (control_flags & 0x300000 || line < -1 || line >= texts.count)
        return -1;
    if (selected_line != line) {
        int before = selected_line;
        if (before >= 0) {
            if (is_shown(before)) {
                shown_lines.elements[before - first_line]->field_60 |= 1;
                shown_lines.elements[before - first_line]->update();
            }
            selected_line = -1;
        }
        if (line >= 0) {
            selected_line = line;
            if (is_shown(line)) {
                shown_lines.elements[line - first_line]->field_60 &= ~1;
                shown_lines.elements[line - first_line]->update();
            }
        }
    }
    if (line >= 0)
        scroll_to_line(line);
    return line;
}

// A line on the screen drawn as selected or not
__forceinline void ListControl::show_selected(int line, int select)
{
    if (is_shown(line)) {
        Class_0073c320 *shown = shown_lines.elements[line - first_line];
        shown->field_60 = (shown->field_60 & ~1) | !select;
        shown_lines.elements[line - first_line]->update();
    }
}

// The original's own slip: with all the lines (-1), the line it draws again
// each time is select's, not the one it's at
int ListControl::FUN_00634ec0(int line, int select)
{
    if ((int)(control_flags & 0x300000) < 0x200000 || line < -1 || line >= texts.count)
        return -1;
    if (line < 0) {
        for (int i = 0; i < texts.count; i++) {
            field_a0.elements[i] = select;
            show_selected((BYTE)select, select);
        }
    } else if (field_a0.elements[line] != select) {
        field_a0.elements[line] = select;
        show_selected(line, (BYTE)select);
    }
    return 1;
}

// A string held by a local: the game's copy of one
struct HeldText {
    __forceinline HeldText(const WideText &text)
    {
        field_0 = text.buffer;
        ++text.buffer->references;
    }
    __forceinline ~HeldText()
    {
        if (field_0) {
            int left = field_0->references - 1;
            field_0->references = left;
            if (left == 0)
                deallocate(field_0);
        }
    }

    WideText::Buffer *field_0;
};

int ListControl::FUN_00635000(int line, WideText *text)
{
    if (line < 0 || line >= texts.count)
        return -1;
    {
        HeldText held(texts.elements[line]);
        text->release();
        text->buffer = held.field_0;
        ++text->buffer->references;
    }
    return text->buffer->length;
}

int ListControl::FUN_00635070(LSClass_00759cf0 *lines)
{
    for (int i = 0; i < lines->count; i++)
        if (add_last(lines->elements[i].buffer->text) == -1)
            return 0;
    return 1;
}

void ListControl::clear()
{
    shown_lines.FUN_0063b4f0(0, -1, 1);
    texts.FUN_004095a0(0, -1, 1);
    field_8c.LS_0067ece0(0, -1, 1);
    field_b4.FUN_0063acb0(0, -1, 1);
    field_a0.FUN_0063acb0(0, -1, 1);
    first_line = 0;
    selected_line = -1;
    if (bar_across)
        FUN_00631020(0, 0);
    if (bar_upright)
        FUN_00631710(0, 0);
}

int ListControl::FUN_00635130(int after, const WCHAR *text)
{
    int length = lstrlenW(text);
    if (after < -1 || after >= texts.count - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(texts.elements[line]);
            same = _wcsnicmp(held.field_0->text, text, length) == 0;
        }
        if (same)
            return line;
        if (line == texts.count - 1)
            line = -1;
    } while (line != after);
    return -1;
}

__forceinline int ListControl::find(int after, const WCHAR *text)
{
    if (after < -1 || after >= texts.count - 1)
        return -1;
    int line = after;
    do {
        line++;
        bool same;
        {
            HeldText held(texts.elements[line]);
            same = _wcsicmp(held.field_0->text, text) == 0;
        }
        if (same)
            return line;
        if (line == texts.count - 1)
            line = -1;
    } while (line != after);
    return -1;
}

int ListControl::FUN_006351d0(int after, const WCHAR *text)
{
    return find(after, text);
}

int ListControl::FUN_00635260(int after, const WCHAR *text)
{
    if ((control_flags & 0x300000) == 0x200000)
        return -1;
    int line = find(after, text);
    if (line != -1)
        select_line(line);
    return line;
}

void ListControl::scroll_to(int line)
{
    Look *look = g_looks[this->look->found_values_freed(0, 2)[3]];
    RECT client = inner_place();
    first_line = line;
    FUN_00633cb0(&client, look);
    if (bar_upright)
        bar_upright->set(first_line);
}

int ListControl::FUN_00409090()
{
    if ((control_flags & 0x300000) || selected_line < 0)
        return -1;
    return selected_line;
}

int ListControl::FUN_006354a0(const POINT *point)
{
    if (is_in(inner_place(), point) && shown_lines.count) {
        int line;
        {
            HeldWindow first;
            first.set(shown_lines.elements[0]);
            line = height(first.field_0->screen_place);
            line = (point->y - inner_place().top) / line;
        }
        if (line < shown_lines.count)
            return first_line + line;
    }
    return -1;
}

void ListControl::FUN_00635550(int message, int param)
{
    if (((Dialog *)field_58)->field_8c->LS_0066c280(this, param))
        set_shown(0);
    send(message, param);
}

// --- a combo box's list -----------------------------------------------------------

int Class_0073c3d4::FUN_00635590(const RECT *rect, Window *window, ComboBox *box,
                                 int shown, int disabled, int a, int b, int c,
                                 Look *look)
{
    field_e8 = box;
    if (!look)
        look = g_looks[6];
    if (!FUN_006323a0(0x80000000 | (shown ? 0x10000000 : 0) | (disabled ? 0x8000000 : 0)
                          | (a ? 0x800000 : 0) | (b ? 0x10 : 0) | (c ? 0x20 : 0),
                      rect, window, 0, look))
        return 0;
    ((Dialog *)window)->FUN_00629300(this);
    return 1;
}

Window *Class_0073c3d4::FUN_00635610()
{
    return field_e8;
}

int Class_0073c3d4::FUN_00635620(int x, int y, int keys)
{
    control_flags |= 0x2000000;
    return ListControl::FUN_00634390(x, y, keys);
}

int Class_0073c3d4::FUN_00635650(int key, int keys)
{
    if ((BYTE)(key >> 8) == VK_RETURN)
        return field_e8->FUN_00667c90_s17(-1, -1, 0);
    control_flags &= ~0x2000000;
    return ListControl::FUN_006348e0(key, keys);
}

void Class_0073c3d4::FUN_00635690(int message, int param)
{
    field_e8->FUN_00639220(message, control_flags & 0x2000000 ? param : -1 - param);
}

// --- texts to edit ------------------------------------------------------------------

EditControl *EditControl::construct()
{
    construct_scrolled(this);
    keep_vftable(this, &ScrollControl::vftable);
    text.buffer = 0;
    text.init();
    keep_vftable(this, &vftable);
    return this;
}

void EditControl::FUN_00635b90(int on)
{
    if (on)
        control_flags |= 0x80000;
    else
        control_flags &= ~0x80000;
}

unsigned EditControl::FUN_00635d80()
{
    unsigned align = 0;
    switch (control_flags & 0x300000) {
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
    return (((control_flags & 0x400000) | 0x840000) >> 1 | (~control_flags & 0x2000000)
            | (control_flags & 0x800000)) >> 17
           | ((field_86 << 10) | field_84) << 12 | align;
}

unsigned EditControl::FUN_00635df0()
{
    unsigned at;
    if (caret != -1 && control_flags & 2 && !(control_flags & 0x2000000))
        at = caret & 0x3ff;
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

int EditControl::FUN_00635f10(int x, int y, int keys)
{
    if (focus)
        return focus->FUN_00667c90_s17(x, y, keys);
    parent()->FUN_005e4480(this, 1);
    if (caret >= 0 && !(control_flags & 1) && !(control_flags & 0x2000000)) {
        int at = FUN_006661e0(x, y);
        if (at >= 0) {
            caret = at;
            update();
            ((Dialog *)field_58)->field_8c->LS_0066cd50();
            return 1;
        }
    }
    return 0;
}

int EditControl::FUN_00635f90(int x, int y, int keys)
{
    int captured;
    if (parent()->FUN_005463a0_s28(&captured) == this
        && FUN_00637e20(WM_PARENTNOTIFY, MAKELONG(x, y)))
        return 1;
    return 0;
}

// A look's font: its first state's, or 0, that state held by found
__forceinline GameFont *Look::font(HeldReference &found)
{
    found.held = 0;
    states.find(0, found);
    int font = found.held->values.first();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same with the state let go by a call
__forceinline GameFont *Look::font_called(HeldReference &found)
{
    found.held = 0;
    states.find(0, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// A look's font by its state, or 0: the one that isn't inline
GameFont *Look::FUN_006378e0(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.let_go();
    return made;
}

// The same inline, the state let go by the call that's inline elsewhere
__forceinline GameFont *Look::called_font_freed(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.FUN_004961e0(state, &found.held);
    int font = found.held->values.FUN_00494e60();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The caret moved by a key, the selection with it when Shift is down (keys'
// bit 2; bit 3: Ctrl); or a character put in. key: its number, and the
// characters it makes in the second and third bytes. The window is told
// first, and can refuse it
// The caret in the line above, as far from its start, or at its end
static __forceinline void line_up(EditControl *edit, int &previous)
{
    int i = 0;
    if (edit->caret > 0) {
        int line = 0, lines = 0;
        for (; i < edit->caret; i++) {
            if (edit->text.own_char(i) == '\n') {
                lines++;
                previous = line;
                line = i + 1;
            }
        }
        if (lines) {
            if (edit->caret - line >= line - previous)
                edit->caret = line - 1;
            else
                edit->caret = edit->caret - line + previous;
        }
    }
}

// The same in the line below
static __forceinline void line_down(EditControl *edit, int &previous)
{
    int i = 0;
    if (edit->caret >= 0) {
        for (previous = 0; i < edit->caret; i++)
            if (edit->text.own_char(i) == '\n')
                previous = i + 1;
        int next = -1;
        for (i = edit->caret; i < (int)edit->text.buffer->length + 1; i++) {
            if (i == (int)edit->text.buffer->length || edit->text.own_char(i) == '\n') {
                if (next >= 0) {
                    if (edit->caret - previous > i - next)
                        edit->caret = i;
                    else
                        edit->caret = edit->caret - previous + next;
                    break;
                }
                next = i + 1;
            }
        }
    }
}

// The caret at the start of its line
static __forceinline void line_start(EditControl *edit)
{
    if (edit->caret > 0) {
        int line = 0;
        for (int i = 0; i < edit->caret; i++)
            if (edit->text.own_char(i) == '\n')
                line = i + 1;
        if (line != edit->caret)
            edit->caret = line;
    }
}

// The caret at the end of its line
static __forceinline void line_end(EditControl *edit)
{
    if (edit->caret >= 0) {
        for (int i = edit->caret; i < (int)edit->text.buffer->length + 1; i++) {
            if (i == (int)edit->text.buffer->length || edit->text.own_char(i) == '\n') {
                if (edit->caret != i)
                    edit->caret = i;
                break;
            }
        }
    }
}

// The caret moved: with Shift down what is selected goes along with it, else nothing is
static __forceinline void select_to_caret(EditControl *edit, int keys, int caret)
{
    if (keys & 4) {
        if (edit->field_7c > edit->field_80) {
            if (caret < edit->caret) {
                edit->field_7c = caret;
                edit->field_80 = edit->caret;
            } else {
                edit->field_7c = edit->caret;
                edit->field_80 = caret;
            }
        } else {
            if (edit->field_7c == caret)
                edit->field_7c = edit->caret;
            else
                edit->field_80 = edit->caret;
            if (edit->field_7c == edit->field_80) {
                edit->field_7c = 0;
                edit->field_80 = -1;
            } else if (edit->field_7c > edit->field_80) {
                int last = edit->field_7c;
                edit->field_7c = edit->field_80;
                edit->field_80 = last;
            }
        }
    } else {
        edit->field_7c = 0;
        edit->field_80 = -1;
    }
}

// The character after the caret deleted
static __forceinline void delete_after(EditControl *edit, WideText &text)
{
    WideText part;
    text.ref(edit->text.right(&part, edit->text.buffer->length - edit->caret - 1));
    part.release();
    edit->text.ref(edit->text.left(&part, edit->caret));
    part.release();
    edit->text.append(text.buffer->text);
    edit->FUN_00637120(1);
}

// And the one before it
static __forceinline void delete_before(EditControl *edit, WideText &text)
{
    WideText part;
    edit->caret--;
    text.ref(edit->text.right(&part, edit->text.buffer->length - edit->caret - 1));
    part.release();
    edit->text.ref(edit->text.left(&part, edit->caret));
    part.release();
    edit->text.append(text.buffer->text);
    edit->FUN_00637120(1);
}

int EditControl::FUN_00635ff0(int key, int keys)
{
    WideText text;
    text.init();
    int previous = 0;
    WideText before;
    before.init();
    int caret = this->caret;
    int from = field_7c;
    int to = field_80;
    before.ref(&this->text);
    if (open_method() && ((Dialog *)field_58)->field_8c->LS_0066ce30(key, keys)) {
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
            if (this->caret > 0)
                this->caret--;
        } else if (key == VK_RIGHT) {
            if (this->caret < (int)this->text.buffer->length && this->caret >= 0)
                this->caret++;
        } else if (key == VK_UP) {
            line_up(this, previous);
        } else if (key == VK_DOWN) {
            line_down(this, previous);
        } else if (key == VK_HOME) {
            line_start(this);
        } else if (key == VK_END) {
            line_end(this);
        } else if (key == VK_PRIOR) {
            if (this->caret > 0)
                this->caret = 0;
        } else if (key == VK_NEXT) {
            if (this->caret >= 0)
                this->caret = this->text.buffer->length;
        }
        if (this->caret != caret) {
            select_to_caret(this, keys, caret);
        }
        if (key == VK_DELETE && keys & 4 || key == VK_INSERT && keys & 8)
            if (field_7c < field_80)
                FUN_00637b10();
        if (key == VK_DELETE && field_7c >= field_80 && this->caret >= 0) {
            delete_after(this, text);
        }
        if (key == VK_DELETE || key == VK_INSERT && keys & 4) {
            if (field_7c < field_80) {
                FUN_00637980();
                FUN_00637120(1);
                update();
            }
        }
        if (key == VK_INSERT && keys & 4 && this->caret >= 0)
            FUN_00637c20();
        if (key == VK_BACK && this->caret > 0) {
            if (field_7c < field_80) {      // what's selected goes, else one before the caret
                FUN_00637980();
                FUN_00637120(1);
                update();
            } else {
                delete_before(this, text);
            }
        }
        if (key == VK_INSERT && !(keys & 0xc))
            control_flags ^= 0x80000000;
    } else {
        // the characters are of the system's code page
        WCHAR typed = key >> 8;
        char byte = (char)typed;
        MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
        if (this->caret < 0 || control_flags & 0x2000000) {
            before.release();
            text.release();
            return 0;
        }
        if ((!(control_flags & 0x1000000) || typed >= '0' && typed <= '9') && FUN_00637e20(0x102, typed)
            && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
            if (typed == '\r') {
                if (!(control_flags & 0x8000000)) {
                    FUN_00637e20(0x501, 1);
                    before.release();
                    text.release();
                    return 1;
                }
                this->caret = FUN_00636d60(L"\n");
            } else {
                text.assign(typed);
                this->caret = FUN_00636d60(text.buffer->text);
            }
        }
        typed = (BYTE)(key >> 16);
        if (typed) {
            byte = (char)typed;
            MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
            if ((!(control_flags & 0x1000000) || typed >= '0' && typed <= '9')
                && FUN_00637e20(0x102, typed)
                && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
                if (typed == '\r') {
                    if (!(control_flags & 0x8000000)) {
                        FUN_00637e20(0x501, 1);
                        before.release();
                        text.release();
                        return 1;
                    }
                    this->caret = FUN_00636d60(L"\n");
                } else {
                    text.assign(typed);
                    this->caret = FUN_00636d60(text.buffer->text);
                }
            }
        }
    }
    if (!this->text.is(before.buffer->text) || this->caret != caret || field_7c != from
        || field_80 != to) {
        if (!this->text.is(before.buffer->text) || this->caret != caret)
            FUN_00637120(0);
        FUN_00637e20(EN_UPDATE, 0);
        update();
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
void EditControl::FUN_00637120(int bars)
{
    if (bars && (control_flags & 0x10000 || control_flags & 0x20000 && !(control_flags & 0x400000))) {
        int again;
        do {
            RECT client = inner_place();
            SIZE size = measure_text(text.buffer->text, FUN_0049bd90_s12(),
                                     look->called_font_first(0), width(client), 0);
            again = 0;
            if (size.cx > width(client)) {
                if (bar_across) {
                    FUN_00631020(0, size.cx - width(client));
                } else if (!(control_flags & 0x80000)) {
                    FUN_00631020(0, size.cx - width(client));
                    client = inner_place();
                    again = 1;
                }
            } else if (bar_across && bar_across->is_enabled()) {
                FUN_00631020(0, 0);
                client = inner_place();
                again = 1;
            }
            if (size.cy > height(client)) {
                if (bar_upright) {
                    int line = look->called_font_first(0)->line_height;
                    look->called_font_first(0);
                    FUN_00631710(0, (size.cy - height(client)) / line + 1);
                } else if (!(control_flags & 0x40000)) {
                    FUN_00631710(0, 1);
                    again = 1;
                }
            } else if (bar_upright && bar_upright->is_enabled()) {
                FUN_00631710(0, 0);
                again = 1;
            }
        } while (again);
    }
    field_84 = bar_across ? bar_across->field_7c : 0;
    int top;
    if (bar_upright) {
        int row = bar_upright->field_7c;
        int line = look->called_font(0)->line_height;
        look->called_font_freed(0);
        top = line * row;
    } else {
        top = 0;
    }
    field_86 = top;
    if (control_flags & 0x30000000) {
        RECT client = inner_place();
        int &caret = bars;      // its place in the same variable
        caret = this->caret;
        measure_text(text.buffer->text, FUN_0049bd90_s12(), look->called_font_freed(0),
                     width(client), &caret);
        if (control_flags & 0x10000000
            && (bar_across && bar_across->is_enabled() || control_flags & 0x80000)) {
            if ((caret & 0x3ff) < field_84) {
                field_84 = caret & 0x3ff;
                if (bar_across)
                    bar_across->set_called(field_84);
            } else if ((caret >> 12 & 0x3ff) > width(client) + field_84) {
                field_84 = (caret >> 12 & 0x3ff) - client.right + client.left;
                if (bar_across)
                    bar_across->set_called(field_84);
            }
        }
        if (control_flags & 0x20000000
            && (bar_upright && bar_upright->is_enabled() || control_flags & 0x40000)) {
            int line = look->called_font(0)->line_height;
            look->called_font(0);
            top = (caret >> 22 & 0x3ff) * line;
            if (top < field_86) {
                if (bar_upright)
                    bar_upright->set_called(caret >> 22, 0);
                field_86 = top;
                return;
            }
            line = look->called_font(0)->line_height;
            look->called_font(0);
            if (top > field_86 - client.top - line + client.bottom) {
                if (bar_upright) {
                    line = look->called_font(0)->line_height;
                    look->called_font(0);
                    bar_upright->set_called((caret >> 22) - height(client) / line + 1, 0);
                }
                int lines = look->called_font_freed(0)->line_height;
                look->called_font_first(0);
                line = look->called_font_first(0)->line_height;
                look->FUN_006378e0(0);
                field_86 = ((caret >> 22) - height(client) / lines + 1) * line;
            }
        }
    }
}

int EditControl::FUN_00636b70(int lines, int last)
{
    if (LS_004082b0()) {
        text_scroll = -lines;
        field_38 = 1;
        return 1;
    }
    HeldReference found, again;
    int line = look->font(found)->line_height;
    // Asked for again, and nothing made of it
    again.held = 0;
    look->states.find(0, again);
    if (again.held->values.first() < 0) {
        if (again.held)
            again.held->release_reference();
    } else if (again.held)
        again.held->release_reference();
    field_86 = (short)line * (short)lines;
    update();
    return 1;
}

int EditControl::FUN_00636c80(short x, int last)
{
    field_84 = x;
    update();
    return 1;
}

int EditControl::FUN_00636ca0(const WCHAR *text)
{
    this->text.assign(L"");
    field_7c = field_80 = 0;
    if (!(control_flags & 0x2000000))
        caret = 0;
    else
        caret = -1;
    FUN_00636d60(text);
    update();
    // One that scrolls: its last line two thirds of its height up
    if (control_flags & 0x2000000 && visible() && LS_004082b0()) {
        const WindowLook *image = images.elements[0];
        if (image->characters.count && image->glyphs.count) {
            int first = 0;
            while (!image->glyphs.elements[first].count)
                first++;
            int last = image->glyphs.count - 1;
            RECT client = inner_place();
            int bottom = image->characters.elements[image->glyphs.elements[last].elements[0]]->screen_rect.bottom;
            FUN_00631710(0, (client.top - client.bottom) * 2 / 3 - images.elements[0]->characters.elements[
                                images.elements[0]->glyphs.elements[first].elements[0]]->screen_rect.top + bottom);
            FUN_00631020(0, -1);
        }
    }
    return 1;
}

const WCHAR *EditControl::FUN_00636d50()
{
    return text.buffer->text;
}

void EditControl::FUN_00637b10()
{
    if (field_7c < field_80) {
        int lines = 0;
        for (int i = field_7c; i < field_80; i++)
            if (text.own_char(i) == '\n')
                lines++;
        OpenClipboard(g_hMainWindow);
        EmptyClipboard();
        HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE,
                                    (lines - field_7c + field_80) * sizeof(WCHAR) + sizeof(WCHAR));
        WCHAR *to = (WCHAR *)GlobalLock(block);
        int out = 0;
        for (int from = field_7c; from < field_80; from++, out++) {
            if (text.own_char(from) != '\n')
                to[out] = text.own_char(from);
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

void EditControl::destruct()
{
    keep_vftable(this, &vftable);
    text.release();
    text.buffer = 0;
    destroy();
}

void EditControl::FUN_00635e70(Window *child, int capture)
{
    focus_on(child);
    if (control_flags & 0x2000000 && !child)
        parent()->FUN_005e4480(0, 0);
    else
        parent()->FUN_005e4480(this, capture);
}

int EditControl::FUN_00637e20(int message, int param)
{
    return send(message, param);
}

ComboBox *Class_0073c490::FUN_00637f40()
{
    return field_98;
}

int Class_0073c490::FUN_00637f50(int message, int param)
{
    return field_98->FUN_006392d0(message, param);
}

// --- combo boxes ----------------------------------------------------------------------

ComboBox *ComboBox::construct()
{
    construct_control(this);
    field_68 = 0;
    list = 0;
    field_70 = 0;
    field_74 = 0;
    keep_vftable(this, &vftable);
    return this;
}

ComboBox *ComboBox::FUN_00637fa0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_74);
    let_go_window(field_70);
    let_go_window(list);
    let_go_window(field_68);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// A new text, list or button of a combo box
__forceinline Class_0073c490 *new_box_text()
{
    Class_0073c490 *text = (Class_0073c490 *)allocate_cleared(sizeof *text);
    if (text) {
        text->construct();
        set_vftable(text, &Class_0073c490::vftable);
        return text;
    }
    return 0;
}

__forceinline Class_0073c3d4 *new_box_list()
{
    Class_0073c3d4 *list = (Class_0073c3d4 *)allocate_cleared(sizeof *list);
    if (list) {
        list->ListControl::construct();
        set_vftable(list, &Class_0073c3d4::vftable);
        return list;
    }
    return 0;
}

__forceinline Class_0073bed0 *new_box_button()
{
    Class_0073bed0 *button = (Class_0073bed0 *)allocate_cleared(sizeof *button);
    if (button) {
        button->construct();
        set_vftable(button, &Class_0073bed0::vftable);
        return button;
    }
    return 0;
}

// They're made in pixels, shown, and held by the box alone: the window lets
// go of them
__forceinline int Class_0073bed0::make(const RECT *rect, Window *window, ComboBox *box,
                                       int disabled, Look *look)
{
    field_84 = box;
    if (!look)
        look = g_looks[0x2f];
    if (!LS_00639810(g_empty_wide_text, 0x90000000 | (disabled ? 0x8000000 : 0), rect, window, 0, look))
        return 0;
    ((Dialog *)window)->FUN_00629300(this);
    return 1;
}

__forceinline int Class_0073c490::make(const RECT *rect, Window *window, ComboBox *box,
                                       unsigned style, int disabled, int a, Look *look)
{
    field_98 = box;
    if (!look)
        look = g_looks[6];
    if (!FUN_006357c0(0x90000000 | (disabled ? 0x8000000 : 0) | (a ? 0x800000 : 0) | style, rect,
                      window, 0, look))
        return 0;
    ((Dialog *)window)->FUN_00629300(this);
    return 1;
}

// The box made: flags' low bits say which of them it has: 1 a text and its
// list below it, always shown; 2 a button too, that drops the list; 3 the
// same, the text only to be read. field_20 is all of it with the list, which
// goes above when the window has no room for it below. Without room for one
// line of a list there's none
int ComboBox::FUN_00638060(unsigned flags, const RECT *rect, Window *window, int id,
                           Look *look)
{
    RECT place = *rect;
    unsigned own = bits(flags);
    if (!look)
        look = g_looks[0x36];
    if (!(flags & 0x80000000)) {
        to_pixels(place);
        OffsetRect(&place, window->inner_place().left, window->inner_place().top);
    }
    screen_place = place;
    place.bottom = look->called_font_first(0)->line_height - look->height + place.top;
    if (flags & 0x400)
        own |= 0x80000;
    switch (flags & 3) {
    case 3:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(field_70, (Control *)new_box_button());
        ((Class_0073bed0 *)field_70)->make(&place, window, this, own & 1,
                                           g_looks[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = screen_place.left;
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0x800, own & 1, own & 0x80000, look);
        place.right = screen_place.right;
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            if (place.bottom > ((Dialog *)window)->shown_place().bottom) {
                if (field_68->screen_place.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= ((Dialog *)window)->shown_place().top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->line_height
                                              - place.bottom);
                    screen_place.top = place.top;
                    screen_place.bottom = field_68->screen_place.bottom;
                }
            }
            assign_window_called(list, new_box_list());
            list->FUN_00635590(&place, window, this, 0, own & 1, own & 0x80000,
                           flags & 0x10, flags & 0x20, g_looks[look->called_values(0, 2)[4]]);
            own |= 0x30000;
        }
        break;
    case 2:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(field_70, (Control *)new_box_button());
        ((Class_0073bed0 *)field_70)->make(&place, window, this, own & 1,
                                           g_looks[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = screen_place.left;
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0, own & 1, own & 0x80000, look);
        place.right = screen_place.right;
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            // The window's own place here, without its sliding
            if (place.bottom > window->screen_place.bottom) {
                if (field_68->screen_place.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= window->screen_place.top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->line_height
                                              - place.bottom);
                    screen_place.top = place.top;
                    screen_place.bottom = field_68->screen_place.bottom;
                }
            }
            assign_window_called(list, new_box_list());
            list->FUN_00635590(&place, window, this, 0, own & 1, own & 0x80000,
                           flags & 0x10, flags & 0x20, g_looks[look->called_values(0, 2)[4]]);
            own |= 0x20000;
        }
        break;
    case 1:
        assign_window_called(field_68, new_box_text());
        field_68->make(&place, window, this, 0, own & 1, own & 0x80000, look);
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            assign_window_called(list, new_box_list());
            list->FUN_00635590(&place, window, this, 1, own & 1, own & 0x80000,
                               flags & 0x10, flags & 0x20, g_looks[look->called_values(0, 2)[4]]);
            own |= 0x10000;
        }
        break;
    }
    return FUN_0062b080(own & ~1, &screen_place, g_looks[2], window, id, 0x10);
}

void ComboBox::FUN_00638c60(Window *child, int capture)
{
    Window *held = field_74;
    if (held)
        ++held->references;
    if (child && child == field_74) {
        if (capture)
            control_flags |= 0x40000;
        else
            control_flags &= ~0x40000;
        parent()->FUN_005e4480(this, capture);
    } else {
        if (field_74)
            field_74->set_focus(0);
        Window *before = held;
        held = child;
        if (child)
            ++child->references;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                control_flags |= 0x40000;
            else
                control_flags &= ~0x40000;
            assign_window(field_74, child);
            parent()->FUN_005e4480(this, capture);
            field_74->set_focus(1);
        } else if (field_74) {
            parent()->FUN_005e4480(this, 1);
            clear_slot(field_74);
        }
    }
    if (held)
        held->give_up();
}

Window *ComboBox::FUN_00638da0(int *captured)
{
    *captured = control_flags & 0x40000;
    return field_74;
}

int ComboBox::FUN_00638dc0(int x, int y)
{
    if (field_68->control_flags & 1)
        return 0;
    return Window::contains(x, y);
}

unsigned ComboBox::FUN_00638df0(int enable)
{
    unsigned was = field_68->control_flags & 1;
    if (!enable && drops())
        list->change_bits_called(0x4000, 1);
    field_68->enable(enable);
    if (field_70)
        field_70->enable(enable);
    if (list)
        list->enable(enable);
    return was;
}

int ComboBox::FUN_00638e90(int x, int y, int keys)
{
    assign_window(field_74, FUN_00667ca0(x, y));
    if (field_74 && field_74 != field_68)
        return field_74->FUN_00667c90_s17(x, y, keys);
    set_focus(0);
    parent()->FUN_005e4480(0, 0);
    return 0;
}

int ComboBox::FUN_00638f10(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int ComboBox::FUN_00638f40(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int ComboBox::FUN_00638f70(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90(x, y, keys);
    return -1;
}

int ComboBox::FUN_00638fa0(int key, int b)
{
    if (field_74)
        return field_74->FUN_00630160(key, b);
    return 0;
}

int ComboBox::FUN_00638fd0(int key, int b)
{
    if (field_74)
        return field_74->FUN_00630160_s24(key, b);
    return 0;
}

int ComboBox::FUN_00639000(int focus)
{
    if (field_68->control_flags & 1)
        return 0;
    if (field_74)
        field_74->set_focus(focus);
    if (!focus && drops())
        list->change_bits(0x4000, 1);
    return 1;
}

Window *ComboBox::FUN_006390e0(int index)
{
    if (index == 0)
        return field_68;
    if (index == 1) {
        if (field_70)
            return field_70;
        return list;
    }
    if (index == 2 && field_70)
        return list;
    return 0;
}

Window *ComboBox::FUN_00639120(int x, int y)
{
    if (!(control_flags & 0x4000)) {
        Window *found;
        if (field_70 && (found = field_70->FUN_00667ca0(x, y)))
            return found;
        if (field_68 && (found = field_68->FUN_00667ca0(x, y)))
            return found;
        if (list && (found = list->FUN_00667ca0(x, y)))
            return found;
    }
    return 0;
}

const WCHAR *ComboBox::FUN_00639180()
{
    return field_68->FUN_0062b510();
}

int ComboBox::FUN_00639190(const WCHAR *text)
{
    return field_68->FUN_005463a0_s37(text);
}

// A line's text
__forceinline const WCHAR *ListControl::text(int line)
{
    WideText::Buffer *held = texts.elements[line].buffer;
    held->references++;
    const WCHAR *text = held->text;
    if (held) {
        int left = held->references - 1;
        held->references = left;
        if (left == 0)
            deallocate(held);
    }
    return text;
}

int ComboBox::select_line(int line)
{
    if (list->select_line(line) < 0)
        return -1;
    field_68->FUN_005463a0_s37(list->text(line));
    return line;
}

int ComboBox::FUN_00639220(int message, int param)
{
    if (message == 0x11) {
        field_68->FUN_005463a0_s37(list->text(param < 0 ? -1 - param : param));
        if (param >= 0)
            set_focus(0);
        send(WM_SIZE, param);
    }
    return 1;
}

int ComboBox::FUN_006392d0(int message, int param)
{
    if (message != WM_PARENTNOTIFY) {
        send(message, 0);
        send(WM_SIZE, 0);
    } else
        FUN_00639370(0, param);
    return 1;
}

int ComboBox::FUN_00639370(int value, int last)
{
    if (value == 0 && drops() && !(field_68->control_flags & 1)) {
        list->FUN_0062b350(0x4000, ~list->control_flags >> 14 & 1);
        if (~list->control_flags & 0x4000) {
            FUN_005e4480(list, 0);
            if (list->texts.count && list->chosen() < 0)
                select_line(0);
        }
    }
    return 1;
}

// --- tabs --------------------------------------------------------------------------------

TabControl *TabControl::construct()
{
    construct_control(this);
    construct_window_array(&pages);
    construct_window_array(&labels);
    page_index = -1;
    field_94 = 0;
    keep_vftable(this, &vftable);
    return this;
}

TabControl *TabControl::FUN_00639460(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(field_94);
    destroy_windows(&labels);
    destroy_windows(&pages);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int TabControl::FUN_00639cd0(int index)
{
    int moved = 0;
    int next = -1;
    if (index >= labels.count)
        return 0;
    pages.remove_at_called(index);
    if (index != labels.count - 1)
        moved = labels.elements[index + 1]->screen_place.left - labels.elements[index]->screen_place.left;
    labels.remove_at(index);
    if (page_index == index) {
        if (index != 0)
            next = page_index - 1;
        else if (labels.count == 0)
            next = -1;
        else
            // The original's mistake: the pages have moved down already, so
            // it's the one after next, and past the end when one is left
            next = page_index + 1;
        page_index = -1;
    }
    for (int i = index; i < labels.count; i++)
        labels.elements[i]->move_by(-moved, 0);
    if (next >= 0)
        show(next);
    return 1;
}

int TabControl::FUN_00639e80(int index)
{
    return show(index);
}

Window *TabControl::FUN_00639ee0(int index)
{
    int page = index / 2;
    if (page >= labels.count)
        return 0;
    if (index % 2) {
        HeldWindow held(pages.elements[page]);
        return held.field_0;
    }
    HeldWindow held(labels.elements[page]);
    return held.field_0;
}

Window *TabControl::FUN_00639f60(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&screen_place, point) && page_index != -1 && !(control_flags & 0x4000))
        return pages.elements[page_index]->FUN_00667ca0(x, y);
    for (int i = 0; i < labels.count; i++)
        if (labels.elements[i]->holds(x, y))
            return this;
    return 0;
}

int TabControl::FUN_00639fe0(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90(x, y, keys);
    return -1;
}

int TabControl::FUN_0063a010(int x, int y, int keys)
{
    for (int i = labels.count - 1; i >= 0; i--)
        if (labels.elements[i]->contains(x, y) && send(TCN_SELCHANGING, i)) {
            if (page_index != i)
                labels.elements[i]->look->play(1);
            show(i);
            return 1;
        }
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s17(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a190(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s18(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a1c0(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s19(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a1f0(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s20(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a220(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s21(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a250(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00667c90_s22(x, y, keys);
    return 0;
}

int TabControl::FUN_0063a280(int key, int b)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00630160(key, b);
    return 0;
}

int TabControl::FUN_0063a2b0(int key, int b)
{
    if (page_index >= 0)
        return pages.elements[page_index]->FUN_00630160_s24(key, b);
    return 0;
}

int TabControl::FUN_0063a2e0(int id)
{
    if (page_index != -1 && !(control_flags & 0x4000) && pages.elements[page_index]->FUN_0062aca0(id))
        return 1;
    for (int i = 0; i < labels.count; i++)
        if (labels.elements[i]->FUN_0063a400(id))
            return 1;
    return 0;
}

void TabControl::FUN_0063a350(Window *child, int capture)
{
    parent()->FUN_005e4480(child ? this : 0, capture);
}

Window *TabControl::FUN_0063a380(int id)
{
    if (field_60 == id)
        return this;
    for (int i = 0; i < pages.count; i++) {
        Window *found = pages.elements[i]->control(id);
        if (found)
            return found;
    }
    return 0;
}

int Class_0073c548::FUN_0063a3d0()
{
    return field_58->labels.elements[field_58->page_index] == this;
}

const WCHAR *Class_0073c548::FUN_0063a3f0()
{
    return field_5c.buffer->text;
}

int Class_0073c548::FUN_0063a400(int id)
{
    if (field_60 != -1 && id == field_60)
        return field_58->FUN_00667c90_s17((screen_place.right + screen_place.left) / 2,
                                          (screen_place.bottom + screen_place.top) / 2, 0);
    return 0;
}

Class_0073c548 *Class_0073c548::FUN_0063a770(unsigned flags)
{
    field_5c.release();
    field_5c.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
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

Class_0073c5d0 *Class_0073c5d0::FUN_0063a4a0(int a, Look *look)
{
    construct();
    set_vftable(this, &vftable);
    if (!look)
        look = g_looks[21];
    make_from_resource((const char *)(size_t)a, look);
    return this;
}

int Class_0073c5d0::FUN_0063a510(unsigned style, const RECT *rect, Look *look)
{
    return FUN_00626f20(style, rect, look ? look : g_looks[21]);
}

Window *Class_0073c5d0::FUN_0062f4c0()
{
    return field_90;
}

void Class_0073c5d0::FUN_0063a540(Window *child, int capture)
{
    Window *held = focus;
    if (held)
        ++held->references;
    if (child && child == focus) {
        if (capture)
            dialog_flags |= 0x400000;
        else
            dialog_flags &= ~0x400000;
        parent()->FUN_005e4480(this, capture);
    } else {
        if (focus)
            focus->set_focus(0);
        Window *before = held;
        held = child;
        if (child)
            ++child->references;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                dialog_flags |= 0x400000;
            else
                dialog_flags &= ~0x400000;
            assign_window(focus, child);
            parent()->FUN_005e4480(this, capture);
            focus->set_focus(1);
        } else if (focus) {
            dialog_flags &= ~0x800000;
            parent()->FUN_005e4480(0, 0);
            clear_slot(focus);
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
    return field_90->outermost()->message(message, id, param);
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
    for (Window *child = FUN_005463a0(0); child; child = FUN_005463a0(index)) {
        child->FUN_00667640(a & ~2);
        index++;
    }
}

Dialog *Dialog::FUN_0062f410(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_8c)
        field_8c->LS_0066c210();
    let_go_window(field_8c);
    destroy_windows(&children);
    let_go_window(focus);
    field_58.release();
    field_58.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- tips ----------------------------------------------------------------------------------

ControlTip *ControlTip::construct()
{
    Window::construct();
    field_58 = 0xffffffff;
    field_5c.buffer = 0;
    field_5c.init();
    field_60.left = 0;
    field_60.top = 0;
    field_60.right = 0;
    field_60.bottom = 0;
    keep_vftable(this, &vftable);
    return this;
}

int ControlTip::FUN_0063a7c0(const WCHAR *text, Control *control, int align,
                             Look *look, const RECT *place)
{
    if (FUN_0063a850(text, &control->screen_place, align, look, place, control)) {
        if (this)
            assign_window(control->field_5c, this);
        else
            clear_slot(control->field_5c);
        return 1;
    }
    return 0;
}

int ControlTip::FUN_0063a850(const WCHAR *text, const RECT *over, unsigned flags,
                             Look *look, const RECT *place, Window *control)
{
    RECT rect = { 0, 0, 0, 0 };
    if (!look)
        look = g_looks[19];
    field_60 = *over;
    field_5c.assign(text);
    field_7c = -1;
    field_70 = control;
    HeldReference found;
    SIZE size = measure_text(text, flags >> 17 & 0x40, look->font_called(found), -1, 0);
    if (!place)
        place = over;
    rect.left = place->left;
    rect.top = place->top;
    rect.right = size.cx - look->width + rect.left;
    rect.bottom = size.cy - look->height + rect.top;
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
    if (!Window::FUN_0065f100(&rect, look))
        return 0;
    int last = DAT_00a3d2b0.count;
    if (last >= DAT_00a3d2b0.count)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.elements[last], this);
    give_up();
    update();
    return 1;
}

int ControlTip::FUN_0063aa60()
{
    field_58 &= ~0x8000;
    FUN_00668980(this);
    return 1;
}

int ControlTip::FUN_0063aa80()
{
    field_58 &= ~0x8000;
    return 1;
}

int ControlTip::FUN_0063aa90()
{
    return field_58 & 0x4000 ? -1 : 0;
}

int ControlTip::FUN_0063aaa0(DWORD ticks)
{
    if (!(field_58 & 0x10000)) {
        int y = DAT_00a3d534 / 8;
        int x = g_mouse_position / 8;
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
                    if (screen_place.bottom - screen_place.top + below + y > (int)DAT_009dcfc4)
                        below = screen_place.top - screen_place.bottom;
                    y += below;
                    int width = (int)DAT_009dcfc8;
                    if (screen_place.right - screen_place.left + x > width)
                        x = screen_place.left - screen_place.right + width;
                    move_by(x - screen_place.left, y - screen_place.top);
                    update();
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
            update();
        }
    }
    return 1;
}

int ControlTip::FUN_0063ac00()
{
    return field_58 & 0x8000;
}

int ControlTip::FUN_0063ac10(int on)
{
    turn(on);
    return 1;
}

unsigned ControlTip::FUN_0063ac70()
{
    unsigned flags = 0;
    if (!(field_58 & 0x40000000))
        flags = field_58 & 0x20000000 ? 8 : 4;
    if (field_58 & 0x1000000)
        flags |= 0x40;
    return flags;
}

// --- buttons --------------------------------------------------------------------------------

Button *Button::FUN_0062f570(unsigned flags)
{
    set_vftable(this, &vftable);
    Window **end = &field_70[4];
    int count = 4;
    do {
        end--;
        let_go_window(*end);
    } while (--count);
    let_go_window(field_6c);
    keep_vftable(this, &Class_0073ba34::vftable);
    field_68.release();
    field_68.buffer = 0;
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Button::FUN_0062e230(int message, int param)
{
    return send(message, param);
}

ComboBox *Class_0073bed0::FUN_0062f630()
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
    if (array->elements) {
        let_go_windows(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

Class_0073b254 *Class_0073b254::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073b5d8 *Class_0073b5d8::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073b5c8 *Class_0073b5c8::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
