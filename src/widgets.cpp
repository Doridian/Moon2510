// The controls: sliders, scroll bars, progress bars, lists, texts to edit,
// combo boxes, tabs, tips and the windows in windows (src/widgets.h).
#include <windows.h>
#include <commctrl.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "controls.h"
#include "port.h"
#include "controlflags.h"
#include "windowmessages.h"
#include "dialogflags.h"

// The mouse, in eighths of a pixel, and the screen's size
extern "C" int g_mouse_position;
extern "C" int g_mouse_position_y;
extern "C" int g_screen_width;
extern "C" int g_screen_height;

// The windows shown, the last the topmost
extern "C" Window *__stdcall child_window_at(int x, int y);         // the topmost at a point, or 0

// Placed for its control, and drawn
__forceinline int ScrollThumb::put(Window *control, int left, int top, int right,
                                   int bottom, Look *look)
{
    this->control = control;
    RECT rect;
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    return place(rect, look, 0);
}

// --- the thumbs -------------------------------------------------------------

ScrollThumb *ScrollThumb::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ScrollThumb::own_state()
{
    return control->state();
}

Window *ScrollThumb::own_parent()
{
    return control;
}

ProgressThumb *ProgressThumb::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- sliders ----------------------------------------------------------------

RangeControl *RangeControl::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(thumb);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

void RangeControl::destruct()
{
    set_vftable(this, &vftable);
    let_go_window(thumb);
    destroy_control(this);
}

int RangeControl::make_range_control(unsigned flags, const RECT *rect, Window *window, int id,
                                     Look *look, Look *thumb, unsigned where)
{
    RECT whole;
    thumb_share = 0;
    ScrollThumb *part = new_part<ScrollThumb>();
    if (this->thumb)
        this->thumb->release_reference();
    this->thumb = part;
    if (flags & RANGE_UPRIGHT) {
        if (!make(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = height(look->piece(0, 1)) + screen_place.top;
        int end = screen_place.bottom - height(look->piece(0, 2));
        thumb_travel = end - height(thumb->piece(0, 0)) - start;
        thumb_start = start;
        int last = height(thumb->piece(0, 0)) + start;
        ClearedRect place;
        ScrollThumb *made = (ScrollThumb *)this->thumb;
        place.clear();
        made->control = this;
        place.left = whole.left;
        place.top = start;
        place.right = whole.right;
        place.bottom = last;
        made->place(place, thumb, 0);
    } else {
        if (!make(flags, rect, look, window, id, where))
            return 0;
        whole = this->rect();
        int start = width(look->piece(0, 3)) + screen_place.left;
        int end = screen_place.right - width(look->piece(0, 4));
        thumb_travel = end - width(thumb->piece(0, 0)) - start;
        thumb_start = start;
        int last = width(thumb->piece(0, 0)) + start;
        ClearedRect place;
        ScrollThumb *made = (ScrollThumb *)this->thumb;
        place.clear();
        made->control = this;
        place.left = start;
        place.top = whole.top;
        place.right = last;
        place.bottom = whole.bottom;
        made->place(place, thumb, 0);
    }
    return 1;
}

void RangeControl::put_thumb(float at)
{
    put(at);
}

Window *RangeControl::own_child_window(int index)
{
    if (index == 0)
        return thumb;
    return 0;
}

int RangeControl::own_was_moved(int x, int y)
{
    if (control_flags & RANGE_UPRIGHT)
        thumb_start += y;
    else
        thumb_start += x;
    return 1;
}

int RangeControl::part_at(int x, int y)
{
    int on;
    if (control_flags & RANGE_UPRIGHT) {
        if (y < thumb_start)
            on = 1;
        else if (y < thumb->screen_place.top)
            on = 2;
        else if (y < thumb->screen_place.bottom)
            on = 0;
        else if (y >= height(thumb->screen_place) + thumb_travel + thumb_start)
            on = -1;
        else
            on = -2;
    } else {
        if (x < thumb_start)
            on = 1;
        else if (x < thumb->screen_place.left)
            on = 2;
        else if (x < thumb->screen_place.right)
            on = 0;
        else if (x >= width(thumb->screen_place) + thumb_travel + thumb_start)
            on = -1;
        else
            on = -2;
    }
    if (magnitude(on) == 2 && control_flags & RANGE_NO_PAGES)
        on = on > 0 ? 1 : -1;
    return on;
}

int RangeControl::own_left_pressed(int x, int y, int keys)
{
    if (control_flags & CONTROL_DISABLED)
        return 0;
    int on = pressed_part = part_at(x, y);
    if (magnitude(on) == 2) {
        float at;
        if (control_flags & RANGE_UPRIGHT)
            at = (float)(y - height(thumb->screen_place) / 2 - thumb_start);
        else
            at = (float)(x - width(thumb->screen_place) / 2 - thumb_start);
        if (at < 0)
            at = 0;
        float range = (float)thumb_travel;
        if (at > range)
            at = range;
        at = next_place(at / range, 0);
        thumb_share = -1;
        put(at);
        thumb_moved(thumb_share, 1);
    } else
        parent()->set_focus_child(this, 1);
    return 1;
}

int RangeControl::own_left_released(int x, int y, int keys)
{
    int captured;
    if (parent()->focus_child(&captured) == this && captured) {
        if (pressed_part == 0) {
            float at;
            if (control_flags & RANGE_UPRIGHT)
                at = (float)(thumb->screen_place.top - thumb_start);
            else
                at = (float)(thumb->screen_place.left - thumb_start);
            at = next_place(at / thumb_travel, 0);
            thumb_share = -1;
            put(at);
        }
        thumb_moved(thumb_share, 1);
        parent()->set_focus_child(0, 0);
        return 1;
    }
    return 0;
}

int RangeControl::own_mouse_moved(int x, int y, int keys)
{
    int captured;
    if (parent()->focus_child(&captured) == this && captured) {
        int on = part_at(x, y);
        if (pressed_part == 0) {
            // The control's breadth, for the thumb's length
            float at;
            int size = control_flags & RANGE_UPRIGHT ? width(screen_place) : height(screen_place);
            if (control_flags & RANGE_UPRIGHT) {
                if (y - size / 2 < thumb_start) {
                    thumb->move_by(0, thumb_start - thumb->screen_place.top);
                    thumb_moved(0, 0);
                } else if (y - size / 2 > thumb_travel + thumb_start) {
                    thumb->move_by(0, thumb_travel - thumb->screen_place.top + thumb_start);
                    thumb_moved(1, 0);
                } else {
                    at = next_place((float)(y - size / 2 - thumb_start) / thumb_travel, 0);
                    thumb->move_by(0, (int)(__int64)(thumb_travel * at + thumb_start
                                                     - thumb->screen_place.top));
                    thumb_moved(at, 0);
                }
            } else {
                if (x - size / 2 < thumb_start) {
                    thumb->move_by(thumb_start - thumb->screen_place.left, 0);
                    thumb_moved(0, 0);
                } else if (x - size / 2 > thumb_travel + thumb_start) {
                    thumb->move_by(thumb_travel - thumb->screen_place.left + thumb_start, 0);
                    thumb_moved(1, 0);
                } else {
                    at = next_place((float)(x - size / 2 - thumb_start) / thumb_travel, 0);
                    thumb->move_by((int)(__int64)(thumb_travel * at + thumb_start
                                                  - thumb->screen_place.left), 0);
                    thumb_moved(at, 0);
                }
            }
        } else if ((pressed_part == 1 || pressed_part == -1) && on == pressed_part) {
            put(next_place(thumb_share, pressed_part));
            thumb_moved(thumb_share, 0);
        }
        return -1;
    }
    return -1;
}

KeptFloat RangeControl::next_place(float at, int step)
{
    return at;
}

// --- scroll bars ------------------------------------------------------------

ScrollBar *ScrollBar::construct()
{
    construct_control(this);
    thumb = 0;
    value = 0;
    lowest = 0;
    keep_vftable(this, &vftable);
    highest = 100;
    return this;
}

int ScrollBar::make_scroll_bar(unsigned flags, const RECT *rect, Window *window, int id,
                               Look *look)
{
    unsigned where = in_pixels(flags);
    unsigned own = bits(flags);
    if (flags & SBS_VERT) {
        own |= RANGE_UPRIGHT;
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
    return make_range_control(own, rect, window, id, look, thumb, where);
}

int ScrollBar::set_value(int value, int redraw)
{
    if (value < lowest || value > highest)
        return 0;
    if (this->value != value) {
        this->value = value;
        put((float)(value - lowest) / (highest - lowest));
        if (redraw)
            update();
    }
    return 1;
}

void ScrollBar::set_range(int low, int high, int redraw)
{
    lowest = low;
    highest = high;
    if (low >= high) {
        if (!(control_flags & CONTROL_DISABLED) && !(control_flags & CONTROL_HIDDEN)) {
            control_flags |= CONTROL_HIDDEN;
            update();
        }
        return;
    }
    if (value < low)
        value = low;
    if (value > high)
        value = high;
    put((float)(value - low) / (high - low));
    if (redraw)
        update();
}

KeptFloat ScrollBar::own_next_place(float at, int step)
{
    float range = (float)(highest - lowest);
    int value = (int)(__int64)(range * at + lowest + 0.5);
    if (step == 1) {
        if (value > lowest)
            value--;
    } else if (step == -1) {
        if (value < highest)
            value++;
    }
    return (value - lowest) / range;
}

void ScrollBar::own_thumb_moved(float at, int last)
{
    value = (int)(__int64)((highest - lowest) * at + lowest + 0.5);
    send_scrolled(value, last);
}

int ScrollBar::send_scrolled(int value, int last)
{
    if (id != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

void ScrollControlBar::own_tell_window(int value, int last)
{
    ((ScrollControl *)parent())->bar_moved(this, value, last);
}

// --- a slider with a value ----------------------------------------------------

Slider *Slider::construct()
{
    construct_control(this);
    thumb = 0;
    value = 0;
    lowest = 0;
    highest = 100;
    slider_value = 0;
    slider_lowest = 0;
    set_vftable(this, &vftable);
    slider_highest = 100;
    return this;
}

int Slider::make_slider(unsigned flags, const RECT *rect, Window *window, int id,
                        Look *look)
{
    if (!look)
        look = g_looks[15];
    Look *thumb = g_looks[*look->values(0, 2)];
    unsigned where = in_pixels(flags);
    return make_range_control(bits(flags), rect, window, id, look, thumb, where);
}

void Slider::set_range(int low, int high, int put)
{
    if (slider_value < low)
        slider_value = low;
    if (slider_value > high)
        slider_value = high;
    slider_lowest = low;
    slider_highest = high;
    if (put)
        RangeControl::put((float)(slider_value - low) / (high - low));
}

void Slider::set_value(int value)
{
    slider_value = value;
    put((float)(value - slider_lowest) / (slider_highest - slider_lowest));
}

KeptFloat Slider::own_next_place(float at, int step)
{
    float range = (float)(slider_highest - slider_lowest);
    int value = (int)(__int64)(range * at + slider_lowest + 0.5);
    if (step == 1) {
        if (value > slider_lowest)
            value--;
    } else if (step == -1) {
        if (value < slider_highest)
            value++;
    }
    return (value - slider_lowest) / range;
}

int Slider::own_thumb_moved(float at, int last)
{
    int value = (int)(__int64)((slider_highest - slider_lowest) * at + slider_lowest + 0.5);
    slider_value = value;
    if (id != -1)
        return send(WM_HSCROLL + (last != 0), value);
    return 0;
}

// --- progress bars ------------------------------------------------------------

ProgressBar *ProgressBar::construct()
{
    construct_control(this);
    full_part = 0;
    value = 0;
    lowest = 0;
    keep_vftable(this, &vftable);
    highest = 100;
    field_78 = 1;
    return this;
}

ProgressBar *ProgressBar::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(full_part);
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
    corner = 0;
    focus = 0;
    keep_vftable(this, &vftable);
    return this;
}

__forceinline void ScrollControl::destroy()
{
    set_vftable(this, &vftable);
    let_go_window(focus);
    let_go_window(corner);
    let_go_window(bar_upright);
    let_go_window(bar_across);
    destroy_control(this);
}

ScrollControl *ScrollControl::own_deleting_destructor(unsigned flags)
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

int ScrollControl::make_scroll_control(unsigned flags, const RECT *rect, Look *look,
                                  Window *window, int id, unsigned where)
{
    return make(flags, rect, look, window, id, where);
}

template <class T>
__forceinline void clear_slot_called(T *&slot)
{
    Window *none = 0;
    if (slot)
        slot->release_reference();
    slot = (T *)none;
}

__forceinline ScrollControlBar *new_bar()
{
    ScrollControlBar *bar = (ScrollControlBar *)allocate_cleared(sizeof *bar);
    if (bar) {
        bar->construct();
        bar->scroll_control = 0;
        set_vftable(bar, &ScrollControlBar::vftable);
        return bar;
    }
    return 0;
}

// Made for a control, which has the only reference to it: its window's list
// lets go of it
__forceinline int ScrollControlBar::make(unsigned flags, RECT rect, Window *window,
                                         ScrollControl *control, Look *look)
{
    scroll_control = control;
    if (!make_scroll_bar(flags, &rect, window, -1, look))
        return 0;
    ++references;
    ((Dialog *)window)->remove_child(this);
    return 1;
}

// The corner put between two bars
__forceinline int ScrollCorner::make(RECT rect, Window *control, Look *look)
{
    if (!look)
        look = g_looks[12];
    this->control = control;
    rect.bottom = rect.top + look->height;
    rect.right = rect.left + look->width;
    if (!Window::open_window(&rect, look))
        return 0;
    update();
    return 1;
}

// A bar is made when its range isn't empty, or when the control always has
// it; the other bar, if it's there, is made again to leave room for it, and
// the corner between them. Without a range it's taken away, or disabled. The
// other's old lowest value is compared with the range's highest, which looks
// like a slip.
int ScrollControl::set_range_across(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!bar_across && (low < high || control_flags & SCROLL_BAR_ACROSS)
        && !(control_flags & SCROLL_NO_BAR_ACROSS)) {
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
        ScrollControlBar *bar = (ScrollControlBar *)bar_across;
        bar->make(WS_POPUP | WS_VISIBLE, rect, window, this, look);
        if (bar_upright) {
            first = bar_upright->lowest;
            last = bar_upright->highest;
            value = bar_upright->value;
            int disabled = bar_upright->control_flags & CONTROL_DISABLED;
            rect = bar_upright->screen_place;
            rect.bottom = bar_across->screen_place.top;
            take_called(bar_upright, (ScrollBar *)new_bar());
            ((ScrollControlBar *)bar_upright)->make(WS_POPUP | WS_VISIBLE | SBS_VERT, rect, window, this, 0);
            bar_upright->set_range(first, last, 1);
            bar_upright->set_called(value);
            bar_upright->change_bits_called(1, disabled);
            if (first >= high)
                bar_upright->change_bits_called(1, 1);
            take_called(corner, (Window *)new_part<ScrollCorner>());
            rect.top = bar_across->screen_place.top;
            rect.left = bar_upright->screen_place.left;
            look = g_looks[this->look->called_values(0, 2)[2]];
            ScrollCorner *corner = (ScrollCorner *)this->corner;
            corner->make(rect, this, look);
        }
    }
    if (bar_across && low < high) {
        bar_across->change_bits_called(1, 0);
        bar_across->set_range(low, high, 1);
    }
    if (bar_across && low >= high) {
        if (control_flags & SCROLL_BAR_ACROSS) {
            bar_across->set_called(0);
            bar_across->change_bits_called(1, 1);
        } else {
            clear_slot_called(bar_across);
            if (bar_upright) {
                clear_slot_called(corner);
                first = bar_upright->lowest;
                last = bar_upright->highest;
                value = bar_upright->value;
                rect = bar_upright->screen_place;
                rect.bottom = screen_place.bottom - height(look->freed_piece(0, 2));
                take_called(bar_upright, (ScrollBar *)new_bar());
                Look *look = g_looks[this->look->freed_values(0, 2)[1]];
                ScrollControlBar *upright = (ScrollControlBar *)bar_upright;
                upright->make(WS_POPUP | WS_VISIBLE | SBS_VERT, rect, window, this, look);
                bar_upright->set_range(first, last, 1);
                bar_upright->set_called(value);
            }
        }
    }
    return 1;
}

// The bar across is made again as an upright one when this one goes: the
// original's slip
int ScrollControl::set_range_upright(int low, int high)
{
    RECT rect = { 0, 0, 0, 0 };
    int first, last, value;
    if (!bar_upright && (low < high || control_flags & SCROLL_BAR_UPRIGHT)
        && !(control_flags & SCROLL_NO_BAR_UPRIGHT)) {
        Look *across = g_looks[look->called_values(0, 2)[0]];
        Look *look = g_looks[this->look->called_values(0, 2)[1]];
        // The bar across goes if there's no room for both
        if ((!bar_upright && height(inner_place()) <= across->height)
            || (bar_upright && height(inner_place()) <= look->height + across->height)) {
            clear_slot_called(bar_across);
            clear_slot_called(corner);
        }
        look = g_looks[this->look->called_values(0, 2)[1]];
        inner_place();
        if (height(inner_place()) < look->height)
            clear_slot_called(bar_across);
        rect = inner_place();
        rect.left = rect.right - look->width;
        take_called(bar_upright, (ScrollBar *)new_bar());
        ScrollControlBar *bar = (ScrollControlBar *)bar_upright;
        bar->make(WS_POPUP | WS_VISIBLE | SBS_VERT, rect, window, this, look);
        if (bar_across) {
            first = bar_across->lowest;
            last = bar_across->highest;
            value = bar_across->value;
            int disabled = bar_across->control_flags & CONTROL_DISABLED;
            rect = bar_across->screen_place;
            rect.right = bar_upright->screen_place.left;
            take_called(bar_across, (ScrollBar *)new_bar());
            ((ScrollControlBar *)bar_across)->make(WS_POPUP | WS_VISIBLE, rect, window, this, 0);
            bar_across->set_range(first, last, 1);
            bar_across->set_called(value);
            bar_across->change_bits_called(1, disabled);
            if (first >= high)
                bar_upright->change_bits_called(1, 1);
            take_called(corner, (Window *)new_part<ScrollCorner>());
            rect.top = bar_across->screen_place.top;
            rect.left = bar_upright->screen_place.left;
            look = g_looks[this->look->called_values(0, 2)[2]];
            ScrollCorner *corner = (ScrollCorner *)this->corner;
            corner->make(rect, this, look);
        }
    }
    if (bar_upright && low < high) {
        bar_upright->change_bits_called(1, 0);
        bar_upright->set_range(low, high, 1);
    }
    if (bar_upright && low >= high) {
        if (control_flags & SCROLL_BAR_UPRIGHT) {
            bar_upright->set_called(0);
            bar_upright->change_bits_called(1, 1);
        } else {
            clear_slot_called(bar_upright);
            if (bar_across) {
                clear_slot_called(corner);
                first = bar_across->lowest;
                last = bar_across->highest;
                value = bar_across->value;
                rect = bar_across->screen_place;
                rect.right = screen_place.right - width(look->freed_piece(0, 4));
                take_called(bar_across, (ScrollBar *)new_bar());
                Look *look = g_looks[this->look->freed_values(0, 2)[0]];
                ScrollControlBar *across = (ScrollControlBar *)bar_across;
#ifdef PORT
                across->make(WS_POPUP | WS_VISIBLE, rect, window, this, look);
#else
                across->make(WS_POPUP | WS_VISIBLE | SBS_VERT, rect, window, this, look);
#endif
                bar_across->set_range(first, last, 1);
                bar_across->set_called(value);
            }
        }
    }
    return 1;
}

Window *ScrollControl::own_child_window(int index)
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
        return corner;
    }
    return 0;
}

Window *ScrollControl::own_window_at(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&screen_place, point) && !(control_flags & (CONTROL_HIDDEN | CONTROL_DISABLED))) {
        Window *found;
        if (bar_upright && (found = bar_upright->window_at(x, y)))
            return found;
        if (bar_across && (found = bar_across->window_at(x, y)))
            return found;
        return this;
    }
    return 0;
}

void ScrollControl::bar_moved(ScrollBar *bar, int value, int last)
{
    if (bar_upright == bar)
        scroll_down(value, last);
    else
        scroll_across(value, last);
}

int ScrollControl::own_left_released(int x, int y, int keys)
{
    if (focus)
        return focus->left_released(x, y, keys);
    parent()->set_focus_child(this, 0);
    return 0;
}

int ScrollControl::own_set_focus(int focus)
{
    HeldWindow child;
    if (!focus) {
        if (this->focus) {
            child.set(this->focus);
            child.window->set_focus(0);
            clear_slot(this->focus);
        }
    } else if (this->focus) {
        child.set(this->focus);
        child.window->set_focus(1);
    }
    return 1;
}

Window *ScrollControl::own_focus_child(int *captured)
{
    *captured = 1;
    return focus;
}

void ScrollControl::own_set_focus_child(Window *child, int capture)
{
    if (child)
        assign_window(focus, child);
    else
        clear_slot(focus);
    parent()->set_focus_child(this, capture);
}

RECT ScrollControl::own_inner_place()
{
    RECT rect = Window::inner_place();
    if (bar_upright)
        rect.right = bar_upright->screen_place.left;
    if (bar_across)
        rect.bottom = bar_across->screen_place.top;
    return rect;
}

void ScrollControl::own_place_inside_frame(RECT *rect)
{
    Window::place_inside_frame(rect);
    if (bar_upright)
        rect->right = bar_upright->screen_place.left;
    if (bar_across)
        rect->bottom = bar_across->screen_place.top;
}

// --- a list's lines -------------------------------------------------------------

ListLine *ListLine::own_deleting_destructor(unsigned flags)
{
    keep_vftable(this, &vftable);
    line_text.release();
    line_text.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

const WCHAR *ListLine::own_shown_text()
{
    return line_text.buffer->text;
}

unsigned ListLine::own_text_flags()
{
    return ((line_bits & 0x10000) | 0x28400) >> 10 | (line_bits & 0x20000 ? 8 : 4)
           | (scrolled_across & 0x3ff) << 12;
}

int ListLine::own_state()
{
    if (line_bits & 0x4000)
        return -1;
    return line_bits & 0x3fff;
}

// --- lists ----------------------------------------------------------------------

__forceinline ScrollControl *construct_scrolled(ScrollControl *control)
{
    construct_control(control);
    control->bar_across = 0;
    control->bar_upright = 0;
    control->corner = 0;
    control->focus = 0;
    return control;
}

ListControl *ListControl::construct()
{
    construct_scrolled(this);
    construct_window_array(&texts);
    construct_window_array(&text_sizes);
    construct_window_array(&selected_marks);
    construct_window_array(&line_data);
    selected_line = -1;
    construct_window_array(&shown_lines);
    first_line = 0;
    keep_vftable(this, &vftable);
    return this;
}

int ListControl::make_list(unsigned flags, const RECT *rect, Window *window, int id,
                           Look *look)
{
    unsigned own = 0;
    if (flags & LBS_EXTENDEDSEL)
        own = LIST_SELECTS_RANGES;
    if (flags & LBS_MULTIPLESEL)
        own = LIST_SELECTS_MANY;
    if (flags & LBS_NOSEL)
        own = LIST_SELECTS_NONE;
    if (flags & LBS_SORT)
        own |= LIST_SORTED;
    if (flags & LBS_DISABLENOSCROLL)
        own |= SCROLL_BAR_UPRIGHT;
    if (flags & WS_VSCROLL)
        own |= SCROLL_BAR_UPRIGHT;
    if (flags & WS_HSCROLL)
        own |= SCROLL_BAR_ACROSS;
    // From here on the game gives Windows' styles meanings of its own
    if (flags & LBS_OWNERDRAWFIXED)
        own |= SCROLL_NO_BAR_UPRIGHT;
    if (flags & LBS_OWNERDRAWVARIABLE)
        own |= SCROLL_NO_BAR_ACROSS;
    if (!(flags & LBS_WANTKEYBOARDINPUT))
        own |= LIST_KEEPS_FOCUS;
    if (flags & WS_BORDER)
        own |= LIST_MARKS;
    if (!make(own | bits(flags), rect, look ? look : g_looks[6], window, id,
              in_pixels(flags)))
        return 0;
    if (own & SCROLL_BAR_UPRIGHT)
        set_range_upright(0, 0);
    if (own & SCROLL_BAR_ACROSS)
        set_range_across(0, 0);
    return 1;
}

void ListControl::set_colour_marks(int on)
{
    if (on)
        control_flags |= LIST_RIGHT;
    else
        control_flags &= ~LIST_RIGHT;
}

unsigned ListControl::own_enable(int enable)
{
    if (!enable && control_flags & CONTROL_FOCUSED)
        set_focus_child(0, 0);
    unsigned was = control_flags & CONTROL_DISABLED;
    set_bits(!enable ? control_flags | CONTROL_DISABLED : control_flags & ~CONTROL_DISABLED);
    return was;
}

__forceinline void ScrollControl::focus_on(Window *child)
{
    if (child)
        assign_window(focus, child);
    else
        clear_slot(focus);
}

void ListControl::own_set_focus_child(Window *child, int capture)
{
    focus_on(child);
    if (!(control_flags & LIST_KEEPS_FOCUS) && !child)
        parent()->set_focus_child(0, 0);
    else
        parent()->set_focus_child(this, capture);
}

Window *ListControl::own_child_window(int index)
{
    if (index < shown_lines.count) {
        HeldWindow line;
        line.set(shown_lines.elements[index]);
        return line.window;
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
        return corner;
    }
    return 0;
}

// The same with the look-up a call too
__forceinline GameFont *Look::called_font(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find_state(state, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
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
__forceinline void insert_at(ScriptByteArray &bytes, int index, BYTE value, int count)
{
    if (index >= bytes.count) {
        bytes.set_size(index + count, -1, 1);
    } else {
        int size = bytes.count;
        bytes.set_size(size + count, -1, 1);
        pass_elements(&bytes.elements[size], count);
        move_bytes(&bytes.elements[index + count], &bytes.elements[index], size - index);
        construct_elements(&bytes.elements[index], count);
    }
    for (; count; count--)
        bytes.elements[index++] = value;
}

__forceinline void remove_at(ScriptByteArray &bytes, int index)
{
    int move = bytes.count - (index + 1);
    pass_elements(&bytes.elements[index], 1);
    if (move)
        memcpy(&bytes.elements[index], &bytes.elements[index + 1], move);
    bytes.count--;
}

// A new line, with the empty text
__forceinline ListLine *new_line()
{
    ListLine *line = (ListLine *)allocate_cleared(sizeof *line);
    if (line) {
        line->construct();
        line->line_text.buffer = 0;
        line->line_text.init();
        set_vftable(line, &ListLine::vftable);
        return line;
    }
    return 0;
}

// What it shows, its colour's index and how it's drawn (the list's LIST_MARKS
// and LIST_RIGHT), and where
__forceinline void ListLine::show(const RECT *rect, Look *look, const WCHAR *text,
                                       int hidden, BYTE data, unsigned marks, unsigned right,
                                       int across)
{
    line_text.assign(text);
    scrolled_across = across;
    line_bits = (hidden ? 0 : 1) | 0x8001 | (right ? 0x20000 : 0) | (marks ? 0x10000 : 0) | (data | 0x80) << 8;
    ListLine::open_window(rect, look);
}

// The array of a list's strings: MFC's InsertAt with a count of one, inline
__forceinline void insert_at(ListTextArray &texts, int index, WideText &text)
{
    int size = texts.count;
    if (index >= size) {
        texts.set_size(index + 1, -1, 1);
    } else {
        texts.set_size(size + 1, -1, 1);
        destruct_strings(&texts.elements[size], 1);
        move_bytes(&texts.elements[index + 1], &texts.elements[index],
                   (size - index) * sizeof *texts.elements);
        construct_strings(&texts.elements[index], 1);
    }
    texts.elements[index].ref(&text);
}

// And of the room each of them takes
__forceinline void insert_at(TextSizeArray &sizes, int index, const SIZE &size)
{
    int count = sizes.count;
    if (index >= count) {
        sizes.set_size(index + 1, -1, 1);
    } else {
        sizes.set_size(count + 1, -1, 1);
        move_bytes(&sizes.elements[index + 1], &sizes.elements[index],
                   (count - index) * sizeof *sizes.elements);
        memset(&sizes.elements[index], 0, sizeof *sizes.elements);
    }
    sizes.elements[index] = size;
}

// How many lines there are from the first shown to the one that goes over the
// place's bottom, or to the last; and how high they are together. All in the
// font of the lines' look, whatever its state
int ListControl::count_fitting_lines(int *room)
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
    int lines = count_fitting_lines(0);
    if (!(control_flags & SCROLL_BAR_UPRIGHT) && !bar_upright && lines < texts.size()) {
        set_range_upright(0, texts.size() - lines - 1);
        return 1;
    }
    if (!(control_flags & SCROLL_BAR_UPRIGHT) && bar_upright && lines == texts.size()) {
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
                                control_flags & LIST_MARKS, control_flags & LIST_RIGHT,
                                window_in(bar_across) ? bar_across->at() : 0);
    shown_lines.at(index)->update();
}

// The line's put where it belongs when the list is sorted; else where it's
// asked for. The bars are made or given a longer range, the lines on the
// screen moved down, and the new one shown if it's among them. 0 if the line
// is before the first or after the last
int ListControl::add_line(int line, const WCHAR *text, BYTE data)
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
    int lines = count_fitting_lines(&room);
    client = inner_place();
    do {
        again = 0;
        if (texts.size() + 1 > lines) {
            if (bar_upright) {
                set_range_upright(0, texts.size() - lines + 2);
            } else if (!(control_flags & SCROLL_NO_BAR_UPRIGHT)
                       && (control_flags & SCROLL_BAR_UPRIGHT || lines < texts.size()
                           || size.cy + room >= height(inner_place()))) {
                set_range_upright(0, 1);
                client = inner_place();
                again = remade = 1;
                for (i = 0; i < text_sizes.count; i++)
                    if (text_sizes.elements[i].cx > widest)
                        widest = text_sizes.elements[i].cx;
            }
        }
        if (widest > width(client)) {
            if (bar_across) {
                int over = widest - width(client);
                if (over > bar_across->highest || bar_across->is_disabled() && over > 0)
                    set_range_across(bar_across->lowest, over);
            } else if (!(control_flags & SCROLL_NO_BAR_ACROSS)) {
                set_range_across(0, widest - width(client));
                client = inner_place();
                again = remade = 1;
            }
        }
    } while (again);
    if (control_flags & LIST_SORTED) {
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
    insert_at(text_sizes, line, size);
    insert_at(line_data, line, data, 1);
    if (selected_line >= line)
        selected_line++;
    if ((int)(control_flags & LIST_SELECTION) >= LIST_SELECTS_MANY)
        insert_at(selected_marks, line, 0, 1);
    if (line < first_line) {
        if (!(control_flags & SCROLL_NO_BAR_UPRIGHT)) {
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
        make_shown_lines(&client, look);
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
    show_line(line, &client, look, line_data.elements[first_line + line]);
    shown_lines.at(line)->give_up();
    for (i = line + 1; i < shown_lines.size(); i++) {
        shown_lines.at(i)->move_by(0, height(shown_lines.at(line)->screen_place));
        if (shown_lines.at(i)->screen_place.top >= inner_place().bottom) {
            shown_lines.remove_at_freed(i);
            i--;
        } else {
            // One that meets the frame's bottom is made again, up to the
            // place's: with the byte of the line after those there were
            ListLine *shown = shown_lines.at(i);
            const RECT &frame = this->look->freed_piece(0, 2);
            if (shown->screen_place.bottom >= inner_place().bottom - height(frame)) {
                client.top = shown_lines.at(i)->screen_place.top;
                client.bottom = inner_place().bottom;
                ListLine *&last = shown_lines.elements[i];
                if (last)
                    last->give_up();
                last = 0;
                ListLine *made = new_line();
                ListLine *&place = shown_lines.elements[i];
                if (place)
                    place->give_up();
                place = made;
                show_line(i, &client, look, line_data.elements[first_line + lines]);
            }
        }
    }
    if (bar_changed())
        make_shown_lines(TEMPORARY(inner_place()), look);
    return 1;
}

int ListControl::remove_line(int line)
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
            SIZE size = text_sizes.elements[i];
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    client = inner_place();
    do {
        again = 0;
        if (bar_upright) {
            if (count_fitting_lines(0) < texts.size() - 1) {
                set_range_upright(0, texts.size() - count_fitting_lines(0) - 1);
            } else if (!bar_upright->is_disabled()) {
                set_range_upright(0, 0);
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
                set_range_across(0, over);
            } else if (!bar_across->is_disabled()) {
                set_range_across(0, 0);
                client = inner_place();
                again = remade = 1;
            }
        }
    } while (again);
    texts.remove_at(line);
    int move = text_sizes.count - (line + 1);
    if (move)
        memcpy(&text_sizes.elements[line], &text_sizes.elements[line + 1],
               move * sizeof *text_sizes.elements);
    text_sizes.count--;
    remove_at(line_data, line);
    if ((int)(control_flags & LIST_SELECTION) >= LIST_SELECTS_MANY)
        remove_at(selected_marks, line);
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
    int lines = count_fitting_lines(0);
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
                                     (control_flags & LIST_MARKS | 0x8000000) >> 20,
                                     look->found_font_freed(0), -1, 0);
            client.top = shown_lines.at(i - 1)->screen_place.bottom;
            const RECT &frame = this->look->freed_piece(0, 2);
            if (client.top + size.cy < inner_place().bottom - height(frame))
                client.bottom = client.top + size.cy;
            else
                client.bottom = inner_place().bottom - height(frame);
            shown_lines.add(new_line());
            show_line(i, &client, look, line_data.elements[first_line + i]);
            shown_lines.at(i)->give_up();
        }
        if (!bar_changed())
            return 1;
    }
    make_shown_lines(&client, look);
    return 1;
}

// The first shown moved until the line's among those that fit whole
int ListControl::scroll_to_line(int line)
{
    int room;
    RECT client = inner_place();
    int last = count_fitting_lines(&room) - 1;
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
            last = count_fitting_lines(&room);
            inner_place();
            last--;
        }
    } else {
        return 1;
    }
    if (bar_upright)
        bar_upright->set_cleared(first_line);
    if (shown_lines.size())
        make_shown_lines(&client, shown_lines.at(0)->look);
    return 1;
}

// The lines from the first shown, as many as fit in the place, each made
// again; then those that are selected shown so. Without a look, the one they
// have is kept, and they're measured in the state's font
void ListControl::make_shown_lines(const RECT *rect, Look *look)
{
    RECT client = *rect;
    int i;
    if (!look)
        look = shown_lines.size() ? shown_lines.at(0)->look
                                : g_looks[this->look->freed_values(0, 2)[3]];
    shown_lines.set_size_called(0, -1, 1);
    int room;
    int lines = count_fitting_lines(&room);
    for (i = 0; i < lines; i++) {
        shown_lines.add_called(new_line());
        const WCHAR *text = texts.at(first_line + i).chars();
        unsigned flags = (control_flags & LIST_MARKS | 0x100000) >> 20;
        GameFont *font = look ? look->state_font(0)
                                   : this->look->state_font(state());
        SIZE size = measure_text(text, flags, font,
                                 flags & 0x10 ? width(inner_place()) : -1, 0);
        client.bottom = client.top + size.cy < rect->bottom ? client.top + size.cy : rect->bottom;
        shown_lines.at(i)->show(&client, look, texts.at(first_line + i).chars(),
                                is_marked(first_line + i), line_data.elements[first_line + i],
                                control_flags & LIST_MARKS, control_flags & LIST_RIGHT,
                                window_in(bar_across) ? bar_across->at() : 0);
        shown_lines.at(i)->update();
        shown_lines.at(i)->give_up();
        client.top = client.bottom;
    }
    if (selected_line >= first_line && selected_line < first_line + i) {
        shown_lines.at(selected_line - first_line)->line_bits &= ~1;
        shown_lines.at(selected_line - first_line)->update();
    }
    for (int line = first_line; line < first_line + i && line < selected_marks.count; line++) {
        if (selected_marks.elements[line]) {
            shown_lines.at(line - first_line)->line_bits &= ~1;
            shown_lines.at(line - first_line)->update();
        }
    }
}

int ListControl::own_left_released(int x, int y, int keys)
{
    if (focus)
        return focus->left_released(x, y, keys);
    parent()->set_focus_child(control_flags & LIST_KEEPS_FOCUS ? this : 0, 0);
    return 0;
}

int ListControl::own_double_clicked(int x, int y, int keys)
{
    int line = shown_lines.count - 1;
    for (; line >= 0; line--) {
        POINT point = { x, y };
        ListLine *shown = shown_lines.elements[line];
        if (PtInRect(&shown->screen_place, point))
            break;
    }
    if (line < 0)
        return 0;
    return send(WM_LBUTTONDBLCLK, MAKELONG(x, y));
}

int ListControl::own_set_focus(int focus)
{
    {
        HeldWindow child;
        if (!focus) {
            if (this->focus) {
                child.set(this->focus);
                child.window->set_focus(0);
                Window *none = 0;
                if (this->focus)
                    this->focus->release_reference();
                this->focus = none;
            }
        } else if (this->focus) {
            child.set(this->focus);
            child.window->set_focus(1);
        }
    }
    if (!focus)
        control_flags &= ~(LIST_PRESSED | LIST_DRAGGED);
    if (focus)
        set_bits(control_flags | CONTROL_FOCUSED);
    else
        set_bits(control_flags & ~CONTROL_FOCUSED);
    update();
    return 1;
}

int ListControl::own_scroll_across(int x, int last)
{
    for (int i = 0; i < shown_lines.count; i++)
        shown_lines.elements[i]->scrolled_across = x;
    update();
    return 1;
}

int ListControl::select_line(int line)
{
    if (control_flags & LIST_SELECTION || line < -1 || line >= texts.count)
        return -1;
    if (selected_line != line) {
        int before = selected_line;
        if (before >= 0) {
            if (is_shown(before)) {
                shown_lines.elements[before - first_line]->line_bits |= 1;
                shown_lines.elements[before - first_line]->update();
            }
            selected_line = -1;
        }
        if (line >= 0) {
            selected_line = line;
            if (is_shown(line)) {
                shown_lines.elements[line - first_line]->line_bits &= ~1;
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
        ListLine *shown = shown_lines.elements[line - first_line];
        shown->line_bits = (shown->line_bits & ~1) | !select;
        shown_lines.elements[line - first_line]->update();
    }
}

// The original's own slip: with all the lines (-1), the line it draws again
// each time is select's, not the one it's at
int ListControl::set_line_selected(int line, int select)
{
    if ((int)(control_flags & LIST_SELECTION) < LIST_SELECTS_MANY || line < -1 || line >= texts.count)
        return -1;
    if (line < 0) {
        for (int i = 0; i < texts.count; i++) {
            selected_marks.elements[i] = select;
#ifdef PORT
            show_selected(i, select);
#else
            show_selected((BYTE)select, select);
#endif
        }
    } else if (selected_marks.elements[line] != select) {
        selected_marks.elements[line] = select;
        show_selected(line, (BYTE)select);
    }
    return 1;
}

// A string held by a local: the game's copy of one
struct HeldText {
    __forceinline HeldText(const WideText &text)
    {
        buffer = text.buffer;
        ++text.buffer->references;
    }
    __forceinline ~HeldText()
    {
        if (buffer) {
            int left = buffer->references - 1;
            buffer->references = left;
            if (left == 0)
                deallocate(buffer);
        }
    }

    WideText::Buffer *buffer;
};

int ListControl::line_text(int line, WideText *text)
{
    if (line < 0 || line >= texts.count)
        return -1;
    {
        HeldText held(texts.elements[line]);
        text->release();
        text->buffer = held.buffer;
        ++text->buffer->references;
    }
    return text->buffer->length;
}

int ListControl::add_lines(ListTextArray *lines)
{
    for (int i = 0; i < lines->count; i++)
        if (add_last(lines->elements[i].buffer->text) == -1)
            return 0;
    return 1;
}

void ListControl::clear()
{
    shown_lines.set_size_called(0, -1, 1);
    texts.set_size(0, -1, 1);
    text_sizes.set_size(0, -1, 1);
    line_data.set_size(0, -1, 1);
    selected_marks.set_size(0, -1, 1);
    first_line = 0;
    selected_line = -1;
    if (bar_across)
        set_range_across(0, 0);
    if (bar_upright)
        set_range_upright(0, 0);
}

int ListControl::find_beginning(int after, const WCHAR *text)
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
            same = _wcsnicmp(held.buffer->text, text, length) == 0;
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
            same = _wcsicmp(held.buffer->text, text) == 0;
        }
        if (same)
            return line;
        if (line == texts.count - 1)
            line = -1;
    } while (line != after);
    return -1;
}

int ListControl::find_called(int after, const WCHAR *text)
{
    return find(after, text);
}

int ListControl::select_text(int after, const WCHAR *text)
{
    if ((control_flags & LIST_SELECTION) == LIST_SELECTS_MANY)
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
    make_shown_lines(&client, look);
    if (bar_upright)
        bar_upright->set(first_line);
}

int ListControl::chosen_line()
{
    if ((control_flags & LIST_SELECTION) || selected_line < 0)
        return -1;
    return selected_line;
}

int ListControl::line_at(const POINT *point)
{
    if (is_in(inner_place(), point) && shown_lines.count) {
        int line;
        {
            HeldWindow first;
            first.set(shown_lines.elements[0]);
            line = height(first.window->screen_place);
            line = (point->y - inner_place().top) / line;
        }
        if (line < shown_lines.count)
            return first_line + line;
    }
    return -1;
}

void ListControl::tell_parent(int message, int param)
{
    if (((Dialog *)window)->input_method_text->choose_candidate(this, param))
        set_shown(0);
    send(message, param);
}

// --- a combo box's list -----------------------------------------------------------

int ComboList::make_combo_list(const RECT *rect, Window *window, ComboBox *box,
                               int shown, int disabled, int takes_marks, int scrolls_down, int scrolls_across,
                               Look *look)
{
    combo_box = box;
    if (!look)
        look = g_looks[6];
    if (!make_list(WS_POPUP | (shown ? WS_VISIBLE : 0) | (disabled ? WS_DISABLED : 0)
                          | (takes_marks ? WS_BORDER : 0) | (scrolls_down ? LBS_OWNERDRAWFIXED : 0)
                          | (scrolls_across ? LBS_OWNERDRAWVARIABLE : 0),
                   rect, window, 0, look))
        return 0;
    ((Dialog *)window)->remove_child(this);
    return 1;
}

Window *ComboList::own_parent()
{
    return combo_box;
}

int ComboList::own_left_pressed(int x, int y, int keys)
{
    control_flags |= COMBO_LIST_PRESSED;
    return ListControl::own_left_pressed(x, y, keys);
}

int ComboList::own_key_pressed(int key, int keys)
{
    if ((BYTE)(key >> 8) == VK_RETURN)
        return combo_box->left_pressed(-1, -1, 0);
    control_flags &= ~COMBO_LIST_PRESSED;
    return ListControl::own_key_pressed(key, keys);
}

void ComboList::own_tell_parent(int message, int param)
{
    combo_box->list_told(message, control_flags & COMBO_LIST_PRESSED ? param : -1 - param);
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

void EditControl::set_wrapped(int on)
{
    if (on)
        control_flags |= SCROLL_NO_BAR_ACROSS;
    else
        control_flags &= ~SCROLL_NO_BAR_ACROSS;
}

unsigned EditControl::own_text_flags()
{
    unsigned align = 0;
    switch (control_flags & EDIT_ALIGNMENT) {
    case EDIT_LEFT:
        align = 4;
        break;
    case EDIT_CENTRED:
        align = 0;
        break;
    case EDIT_RIGHT:
        align = 8;
        break;
    }
    return (((control_flags & EDIT_WRAPPED) | 0x840000) >> 1 | (~control_flags & EDIT_READ_ONLY)
            | (control_flags & EDIT_MARKS)) >> 17
           | ((scrolled_down << 10) | scrolled_across) << 12 | align;
}

unsigned EditControl::own_caret_and_selection()
{
    unsigned at;
    if (caret != -1 && control_flags & CONTROL_FOCUSED && !(control_flags & EDIT_READ_ONLY))
        at = caret & 0x3ff;
    else
        at = 0x3ff;
    unsigned range;
    if (selection_start > selection_end)
        range = 0xff7fe;                // from -2 to -3
    else {
        unsigned from = selection_start != -1 ? selection_start & 0x3ff : 0x3ff;
        unsigned to = selection_end != -1 ? selection_end & 0x3ff : 0x3ff;
        range = to << 10 | from;
    }
    return range << 10 | at;
}

int EditControl::own_left_pressed(int x, int y, int keys)
{
    if (focus)
        return focus->left_pressed(x, y, keys);
    parent()->set_focus_child(this, 1);
    if (caret >= 0 && !(control_flags & CONTROL_DISABLED) && !(control_flags & EDIT_READ_ONLY)) {
        int at = character_at(x, y);
        if (at >= 0) {
            caret = at;
            update();
            ((Dialog *)window)->input_method_text->place_beside_caret();
            return 1;
        }
    }
    return 0;
}

int EditControl::own_pressed_anywhere(int x, int y, int keys)
{
    int captured;
    if (parent()->focus_child(&captured) == this
        && tell_window(TOLD_PRESSED_ANYWHERE, MAKELONG(x, y)))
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
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The same with the state let go by a call
__forceinline GameFont *Look::font_called(HeldReference &found)
{
    found.held = 0;
    states.find(0, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// A look's font by its state, or 0: the one that isn't inline
GameFont *Look::state_font(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go();
    return made;
}

// The same inline, the state let go by the call that's inline elsewhere
__forceinline GameFont *Look::called_font_freed(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find_state(state, &found.held);
    int font = found.held->values.first_called();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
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
    if (keys & MK_SHIFT) {
        if (edit->selection_start > edit->selection_end) {
            if (caret < edit->caret) {
                edit->selection_start = caret;
                edit->selection_end = edit->caret;
            } else {
                edit->selection_start = edit->caret;
                edit->selection_end = caret;
            }
        } else {
            if (edit->selection_start == caret)
                edit->selection_start = edit->caret;
            else
                edit->selection_end = edit->caret;
            if (edit->selection_start == edit->selection_end) {
                edit->selection_start = 0;
                edit->selection_end = -1;
            } else if (edit->selection_start > edit->selection_end) {
                int last = edit->selection_start;
                edit->selection_start = edit->selection_end;
                edit->selection_end = last;
            }
        }
    } else {
        edit->selection_start = 0;
        edit->selection_end = -1;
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
    edit->scroll_to_caret(1);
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
    edit->scroll_to_caret(1);
}

int EditControl::own_key_pressed(int key, int keys)
{
    WideText text;
    text.init();
    int previous = 0;
    WideText before;
    before.init();
    int caret = this->caret;
    int from = selection_start;
    int to = selection_end;
    before.ref(&this->text);
    if (open_method() && ((Dialog *)window)->input_method_text->tell_key(key, keys)) {
        before.release();
        text.release();
        return 1;
    }
    int character = key & 0xffff00;
    if ((character < 0x2000 || character > 0xff00) && character != 0xd00 && character != 0x900) {
        key &= 0xff;
        if (!tell_window(WM_SYSCHAR, key)) {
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
        if (key == VK_DELETE && keys & MK_SHIFT || key == VK_INSERT && keys & MK_CONTROL)
            if (selection_start < selection_end)
                copy_selection();
        if (key == VK_DELETE && selection_start >= selection_end && this->caret >= 0) {
            delete_after(this, text);
        }
        if (key == VK_DELETE || key == VK_INSERT && keys & MK_SHIFT) {
            if (selection_start < selection_end) {
                delete_selection();
                scroll_to_caret(1);
                update();
            }
        }
        if (key == VK_INSERT && keys & MK_SHIFT && this->caret >= 0)
            paste();
#ifdef PORT
        // What's usual today, beside the original's Shift and Insert
        if (key == 'V' && keys & MK_CONTROL && this->caret >= 0)
            paste();
        if (key == 'C' && keys & MK_CONTROL && selection_start < selection_end)
            copy_selection();
        if (key == 'A' && keys & MK_CONTROL && this->caret >= 0) {
            selection_start = 0;
            selection_end = this->caret = this->text.buffer->length;
        }
#endif
        if (key == VK_BACK && this->caret > 0) {
            if (selection_start < selection_end) {  // what's selected goes, else one before the caret
                delete_selection();
                scroll_to_caret(1);
                update();
            } else {
                delete_before(this, text);
            }
        }
        if (key == VK_INSERT && !(keys & (MK_SHIFT | MK_CONTROL)))
            control_flags ^= EDIT_OVERWRITES;
    } else {
        // the characters are of the system's code page
        WCHAR typed = key >> 8;
        char byte = (char)typed;
        MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
        if (this->caret < 0 || control_flags & EDIT_READ_ONLY) {
            before.release();
            text.release();
            return 0;
        }
        if ((!(control_flags & EDIT_DIGITS) || typed >= '0' && typed <= '9') && tell_window(WM_CHAR, typed)
            && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
            if (typed == '\r') {
                if (!(control_flags & EDIT_LINES)) {
                    tell_window(EN_MAXTEXT, 1);
                    before.release();
                    text.release();
                    return 1;
                }
                this->caret = replace_selection(L"\n");
            } else {
                text.assign(typed);
                this->caret = replace_selection(text.buffer->text);
            }
        }
        typed = (BYTE)(key >> 16);
        if (typed) {
            byte = (char)typed;
            MultiByteToWideChar(CP_ACP, 0, &byte, -1, &typed, 1);
            if ((!(control_flags & EDIT_DIGITS) || typed >= '0' && typed <= '9')
                && tell_window(WM_CHAR, typed)
                && (typed >= ' ' && typed <= 0xffff || typed == '\t' || typed == '\r')) {
                if (typed == '\r') {
                    if (!(control_flags & EDIT_LINES)) {
                        tell_window(EN_MAXTEXT, 1);
                        before.release();
                        text.release();
                        return 1;
                    }
                    this->caret = replace_selection(L"\n");
                } else {
                    text.assign(typed);
                    this->caret = replace_selection(text.buffer->text);
                }
            }
        }
    }
    if (!this->text.is(before.buffer->text) || this->caret != caret || selection_start != from
        || selection_end != to) {
        if (!this->text.is(before.buffer->text) || this->caret != caret)
            scroll_to_caret(0);
        tell_window(EN_UPDATE, 0);
        update();
        tell_window(EN_CHANGE, 0);
    }
    before.release();
    text.release();
    return 1;
}

// The bars are made, or their ranges set, when asked for and not turned off;
// then it's scrolled so that the caret shows, if it follows it (EDIT_FOLLOWS_ACROSS
// and _DOWN). measure_text gives the caret's place for its index: its left in bits 0
// to 9, its right in 12 to 21, its line from 22
void EditControl::scroll_to_caret(int bars)
{
    if (bars && (control_flags & SCROLL_BAR_UPRIGHT
                 || control_flags & SCROLL_BAR_ACROSS && !(control_flags & EDIT_WRAPPED))) {
        int again;
        do {
            RECT client = inner_place();
            SIZE size = measure_text(text.buffer->text, text_flags(),
                                     look->called_font_first(0), width(client), 0);
            again = 0;
            if (size.cx > width(client)) {
                if (bar_across) {
                    set_range_across(0, size.cx - width(client));
                } else if (!(control_flags & SCROLL_NO_BAR_ACROSS)) {
                    set_range_across(0, size.cx - width(client));
                    client = inner_place();
                    again = 1;
                }
            } else if (bar_across && bar_across->is_enabled()) {
                set_range_across(0, 0);
                client = inner_place();
                again = 1;
            }
            if (size.cy > height(client)) {
                if (bar_upright) {
                    int line = look->called_font_first(0)->line_height;
                    look->called_font_first(0);
                    set_range_upright(0, (size.cy - height(client)) / line + 1);
                } else if (!(control_flags & SCROLL_NO_BAR_UPRIGHT)) {
                    set_range_upright(0, 1);
                    again = 1;
                }
            } else if (bar_upright && bar_upright->is_enabled()) {
                set_range_upright(0, 0);
                again = 1;
            }
        } while (again);
    }
    scrolled_across = bar_across ? bar_across->value : 0;
    int top;
    if (bar_upright) {
        int row = bar_upright->value;
        int line = look->called_font(0)->line_height;
        look->called_font_freed(0);
        top = line * row;
    } else {
        top = 0;
    }
    scrolled_down = top;
    if (control_flags & (EDIT_FOLLOWS_ACROSS | EDIT_FOLLOWS_DOWN)) {
        RECT client = inner_place();
        int &caret = bars;      // its place in the same variable
        caret = this->caret;
        measure_text(text.buffer->text, text_flags(), look->called_font_freed(0),
                     width(client), &caret);
        if (control_flags & EDIT_FOLLOWS_ACROSS
            && (bar_across && bar_across->is_enabled() || control_flags & SCROLL_NO_BAR_ACROSS)) {
            if ((caret & 0x3ff) < scrolled_across) {
                scrolled_across = caret & 0x3ff;
                if (bar_across)
                    bar_across->set_called(scrolled_across);
            } else if ((caret >> 12 & 0x3ff) > width(client) + scrolled_across) {
                scrolled_across = (caret >> 12 & 0x3ff) - client.right + client.left;
                if (bar_across)
                    bar_across->set_called(scrolled_across);
            }
        }
        if (control_flags & EDIT_FOLLOWS_DOWN
            && (bar_upright && bar_upright->is_enabled() || control_flags & SCROLL_NO_BAR_UPRIGHT)) {
            int line = look->called_font(0)->line_height;
            look->called_font(0);
            top = (caret >> 22 & 0x3ff) * line;
            if (top < scrolled_down) {
                if (bar_upright)
                    bar_upright->set_called(caret >> 22, 0);
                scrolled_down = top;
                return;
            }
            line = look->called_font(0)->line_height;
            look->called_font(0);
            if (top > scrolled_down - client.top - line + client.bottom) {
                if (bar_upright) {
                    line = look->called_font(0)->line_height;
                    look->called_font(0);
                    bar_upright->set_called((caret >> 22) - height(client) / line + 1, 0);
                }
                int lines = look->called_font_freed(0)->line_height;
                look->called_font_first(0);
                line = look->called_font_first(0)->line_height;
                look->state_font(0);
                scrolled_down = ((caret >> 22) - height(client) / lines + 1) * line;
            }
        }
    }
}

int EditControl::own_scroll_down(int lines, int last)
{
    if (has_scrolling_text()) {
        text_scroll = -lines;
        lines_changed = 1;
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
    scrolled_down = (short)line * (short)lines;
    update();
    return 1;
}

int EditControl::own_scroll_across(short x, int last)
{
    scrolled_across = x;
    update();
    return 1;
}

int EditControl::own_set_shown_text(const WCHAR *text)
{
    this->text.assign(L"");
    selection_start = selection_end = 0;
    if (!(control_flags & EDIT_READ_ONLY))
        caret = 0;
    else
        caret = -1;
    replace_selection(text);
    update();
    // One that scrolls: its last line two thirds of its height up
    if (control_flags & EDIT_READ_ONLY && visible() && has_scrolling_text()) {
        const WindowLook *image = images.elements[0];
        if (image->characters.count && image->glyphs.count) {
            int first = 0;
            while (!image->glyphs.elements[first].count)
                first++;
            int last = image->glyphs.count - 1;
            RECT client = inner_place();
            int bottom = image->characters.elements[image->glyphs.elements[last].elements[0]]->screen_rect.bottom;
            set_range_upright(0, (client.top - client.bottom) * 2 / 3 - images.elements[0]->characters.elements[
                                images.elements[0]->glyphs.elements[first].elements[0]]->screen_rect.top + bottom);
            set_range_across(0, -1);
        }
    }
    return 1;
}

const WCHAR *EditControl::own_get_shown_text()
{
    return text.buffer->text;
}

void EditControl::copy_selection()
{
    if (selection_start < selection_end) {
        int lines = 0;
        for (int i = selection_start; i < selection_end; i++)
            if (text.own_char(i) == '\n')
                lines++;
        OpenClipboard(g_hMainWindow);
        EmptyClipboard();
        HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE,
                                    (lines - selection_start + selection_end) * sizeof(WCHAR)
                                    + sizeof(WCHAR));
        WCHAR *to = (WCHAR *)GlobalLock(block);
        int out = 0;
        for (int from = selection_start; from < selection_end; from++, out++) {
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

void EditControl::own_set_focus_child(Window *child, int capture)
{
    focus_on(child);
    if (control_flags & EDIT_READ_ONLY && !child)
        parent()->set_focus_child(0, 0);
    else
        parent()->set_focus_child(this, capture);
}

int EditControl::tell_window(int message, int param)
{
    return send(message, param);
}

ComboBox *ComboText::own_parent()
{
    return combo_box;
}

int ComboText::own_tell_window(int message, int param)
{
    return combo_box->text_told(message, param);
}

// --- combo boxes ----------------------------------------------------------------------

ComboBox *ComboBox::construct()
{
    construct_control(this);
    edit = 0;
    list = 0;
    open_button = 0;
    focus_part = 0;
    keep_vftable(this, &vftable);
    return this;
}

ComboBox *ComboBox::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_window(focus_part);
    let_go_window(open_button);
    let_go_window(list);
    let_go_window(edit);
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// A new text, list or button of a combo box
__forceinline ComboText *new_box_text()
{
    ComboText *text = (ComboText *)allocate_cleared(sizeof *text);
    if (text) {
        text->construct();
        set_vftable(text, &ComboText::vftable);
        return text;
    }
    return 0;
}

__forceinline ComboList *new_box_list()
{
    ComboList *list = (ComboList *)allocate_cleared(sizeof *list);
    if (list) {
        list->ListControl::construct();
        set_vftable(list, &ComboList::vftable);
        return list;
    }
    return 0;
}

__forceinline ComboButton *new_box_button()
{
    ComboButton *button = (ComboButton *)allocate_cleared(sizeof *button);
    if (button) {
        button->construct();
        set_vftable(button, &ComboButton::vftable);
        return button;
    }
    return 0;
}

// They're made in pixels, shown, and held by the box alone: the window lets
// go of them
__forceinline int ComboButton::make(const RECT *rect, Window *window, ComboBox *box,
                                    int disabled, Look *look)
{
    combo_box = box;
    if (!look)
        look = g_looks[0x2f];
    if (!make_by_text(g_empty_wide_text, WS_POPUP | WS_VISIBLE | (disabled ? WS_DISABLED : 0), rect,
                      window, 0, look))
        return 0;
    ((Dialog *)window)->remove_child(this);
    return 1;
}

__forceinline int ComboText::make(const RECT *rect, Window *window, ComboBox *box,
                                  unsigned style, int disabled, int takes_marks, Look *look)
{
    combo_box = box;
    if (!look)
        look = g_looks[6];
    if (!make_edit(WS_POPUP | WS_VISIBLE | (disabled ? WS_DISABLED : 0) | (takes_marks ? WS_BORDER : 0)
                       | style, rect, window, 0, look))
        return 0;
    ((Dialog *)window)->remove_child(this);
    return 1;
}

// The box made: flags' low bits say which of them it has: 1 a text and its
// list below it, always shown; 2 a button too, that drops the list; 3 the
// same, the text only to be read. field_20 is all of it with the list, which
// goes above when the window has no room for it below. Without room for one
// line of a list there's none
int ComboBox::make_combo_box(unsigned flags, const RECT *rect, Window *window, int id,
                             Look *look)
{
    RECT place = *rect;
    unsigned own = bits(flags);
    if (!look)
        look = g_looks[0x36];
    if (!(flags & WS_POPUP)) {
        to_pixels(place);
        OffsetRect(&place, window->inner_place().left, window->inner_place().top);
    }
    screen_place = place;
    place.bottom = look->called_font_first(0)->line_height - look->height + place.top;
    if (flags & CBS_NOINTEGRALHEIGHT)
        own |= COMBO_MARKS;
    switch (flags & 3) {
    case CBS_DROPDOWNLIST:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(open_button, (Control *)new_box_button());
        ((ComboButton *)open_button)->make(&place, window, this, own & CONTROL_DISABLED,
                                           g_looks[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = screen_place.left;
        assign_window_called(edit, new_box_text());
        edit->make(&place, window, this, ES_READONLY, own & CONTROL_DISABLED, own & COMBO_MARKS, look);
        place.right = screen_place.right;
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            if (place.bottom > ((Dialog *)window)->shown_place().bottom) {
                if (edit->screen_place.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= ((Dialog *)window)->shown_place().top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->line_height
                                              - place.bottom);
                    screen_place.top = place.top;
                    screen_place.bottom = edit->screen_place.bottom;
                }
            }
            assign_window_called(list, new_box_list());
            list->make_combo_list(&place, window, this, 0, own & CONTROL_DISABLED, own & COMBO_MARKS,
                                  flags & CBS_OWNERDRAWFIXED,
                                  flags & CBS_OWNERDRAWVARIABLE, g_looks[look->called_values(0, 2)[4]]);
            own |= COMBO_DROPS_ONLY;
        }
        break;
    case CBS_DROPDOWN:
        place.left = place.right - place.bottom + place.top;
        assign_window_called(open_button, (Control *)new_box_button());
        ((ComboButton *)open_button)->make(&place, window, this, own & CONTROL_DISABLED,
                                           g_looks[look->called_values(0, 2)[5]]);
        place.right = place.left;
        place.left = screen_place.left;
        assign_window_called(edit, new_box_text());
        edit->make(&place, window, this, 0, own & CONTROL_DISABLED, own & COMBO_MARKS, look);
        place.right = screen_place.right;
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            // The window's own place here, without its sliding
            if (place.bottom > window->screen_place.bottom) {
                if (edit->screen_place.top + height(look->piece(0, 1)) - place.bottom + place.top
                    >= window->screen_place.top) {
                    OffsetRect(&place, 0, place.top - look->called_font_first(0)->line_height
                                              - place.bottom);
                    screen_place.top = place.top;
                    screen_place.bottom = edit->screen_place.bottom;
                }
            }
            assign_window_called(list, new_box_list());
            list->make_combo_list(&place, window, this, 0, own & CONTROL_DISABLED, own & COMBO_MARKS,
                                  flags & CBS_OWNERDRAWFIXED,
                                  flags & CBS_OWNERDRAWVARIABLE, g_looks[look->called_values(0, 2)[4]]);
            own |= COMBO_DROPS;
        }
        break;
    case CBS_SIMPLE:
        assign_window_called(edit, new_box_text());
        edit->make(&place, window, this, 0, own & CONTROL_DISABLED, own & COMBO_MARKS, look);
        place.top = place.bottom;
        place.bottom = screen_place.bottom;
        if (place.bottom - place.top >= g_looks[g_looks[look->called_values(0, 2)[4]]
                                                         ->called_values(0, 2)[3]]
                                                ->called_font_first(0)->line_height - look->height) {
            assign_window_called(list, new_box_list());
            list->make_combo_list(&place, window, this, 1, own & CONTROL_DISABLED, own & COMBO_MARKS,
                                  flags & CBS_OWNERDRAWFIXED,
                                  flags & CBS_OWNERDRAWVARIABLE, g_looks[look->called_values(0, 2)[4]]);
            own |= COMBO_LIST;
        }
        break;
    }
    return make(own & ~1, &screen_place, g_looks[2], window, id, 0x10);
}

void ComboBox::own_set_focus_child(Window *child, int capture)
{
    Window *held = focus_part;
    if (held)
        ++held->references;
    if (child && child == focus_part) {
        if (capture)
            control_flags |= COMBO_CAPTURED;
        else
            control_flags &= ~COMBO_CAPTURED;
        parent()->set_focus_child(this, capture);
    } else {
        if (focus_part)
            focus_part->set_focus(0);
        Window *before = held;
        held = child;
        if (child)
            ++child->references;
        if (before)
            before->give_up();
        if (child) {
            if (capture)
                control_flags |= COMBO_CAPTURED;
            else
                control_flags &= ~COMBO_CAPTURED;
            assign_window(focus_part, child);
            parent()->set_focus_child(this, capture);
            focus_part->set_focus(1);
        } else if (focus_part) {
            parent()->set_focus_child(this, 1);
            clear_slot(focus_part);
        }
    }
    if (held)
        held->give_up();
}

Window *ComboBox::own_focus_child(int *captured)
{
    *captured = control_flags & COMBO_CAPTURED;
    return focus_part;
}

int ComboBox::own_contains(int x, int y)
{
    if (edit->control_flags & CONTROL_DISABLED)
        return 0;
    return Window::contains(x, y);
}

unsigned ComboBox::own_enable(int enable)
{
    unsigned was = edit->control_flags & CONTROL_DISABLED;
    if (!enable && drops())
        list->change_bits_called(0x4000, 1);
    edit->enable(enable);
    if (open_button)
        open_button->enable(enable);
    if (list)
        list->enable(enable);
    return was;
}

int ComboBox::own_left_pressed(int x, int y, int keys)
{
    assign_window(focus_part, window_at(x, y));
    if (focus_part && focus_part != edit)
        return focus_part->left_pressed(x, y, keys);
    set_focus(0);
    parent()->set_focus_child(0, 0);
    return 0;
}

int ComboBox::own_left_released(int x, int y, int keys)
{
    if (focus_part)
        return focus_part->left_released(x, y, keys);
    return 0;
}

int ComboBox::own_pressed_anywhere(int x, int y, int keys)
{
    if (focus_part)
        return focus_part->pressed_anywhere(x, y, keys);
    return 0;
}

int ComboBox::own_mouse_moved(int x, int y, int keys)
{
    if (focus_part)
        return focus_part->mouse_moved(x, y, keys);
    return -1;
}

int ComboBox::own_key_pressed(int key, int keys)
{
    if (focus_part)
        return focus_part->key_pressed(key, keys);
    return 0;
}

int ComboBox::own_key_released(int key, int keys)
{
    if (focus_part)
        return focus_part->key_released(key, keys);
    return 0;
}

int ComboBox::own_set_focus(int focus)
{
    if (edit->control_flags & CONTROL_DISABLED)
        return 0;
    if (focus_part)
        focus_part->set_focus(focus);
    if (!focus && drops())
        list->change_bits(0x4000, 1);
    return 1;
}

Window *ComboBox::own_child_window(int index)
{
    if (index == 0)
        return edit;
    if (index == 1) {
        if (open_button)
            return open_button;
        return list;
    }
    if (index == 2 && open_button)
        return list;
    return 0;
}

Window *ComboBox::own_window_at(int x, int y)
{
    if (!(control_flags & CONTROL_HIDDEN)) {
        Window *found;
        if (open_button && (found = open_button->window_at(x, y)))
            return found;
        if (edit && (found = edit->window_at(x, y)))
            return found;
        if (list && (found = list->window_at(x, y)))
            return found;
    }
    return 0;
}

const WCHAR *ComboBox::own_get_shown_text()
{
    return edit->get_shown_text();
}

int ComboBox::own_set_shown_text(const WCHAR *text)
{
    return edit->set_shown_text(text);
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
    edit->set_shown_text(list->text(line));
    return line;
}

int ComboBox::list_told(int message, int param)
{
    if (message == TOLD_LINE_CHOSEN) {
        edit->set_shown_text(list->text(param < 0 ? -1 - param : param));
        if (param >= 0)
            set_focus(0);
        send(TOLD_COMBO_CHOSEN, param);
    }
    return 1;
}

int ComboBox::text_told(int message, int param)
{
    if (message != TOLD_PRESSED_ANYWHERE) {
        send(message, 0);
        send(TOLD_COMBO_CHOSEN, 0);
    } else
        button_told(0, param);
    return 1;
}

int ComboBox::button_told(int value, int last)
{
    if (value == 0 && drops() && !(edit->control_flags & CONTROL_DISABLED)) {
        list->change_flags(CONTROL_HIDDEN, ~list->control_flags >> 14 & 1);
        if (~list->control_flags & CONTROL_HIDDEN) {
            set_focus_child(list, 0);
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

TabControl *TabControl::own_deleting_destructor(unsigned flags)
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

int TabControl::remove_page(int index)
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

int TabControl::show_page(int index)
{
    return show(index);
}

Window *TabControl::own_child_window(int index)
{
    int page = index / 2;
    if (page >= labels.count)
        return 0;
    if (index % 2) {
        HeldWindow held(pages.elements[page]);
        return held.window;
    }
    HeldWindow held(labels.elements[page]);
    return held.window;
}

Window *TabControl::own_window_at(int x, int y)
{
    POINT point = { x, y };
    if (PtInRect(&screen_place, point) && page_index != -1 && !(control_flags & CONTROL_HIDDEN))
        return pages.elements[page_index]->window_at(x, y);
    for (int i = 0; i < labels.count; i++)
        if (labels.elements[i]->holds(x, y))
            return this;
    return 0;
}

int TabControl::own_mouse_moved(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->mouse_moved(x, y, keys);
    return -1;
}

int TabControl::own_left_pressed(int x, int y, int keys)
{
    for (int i = labels.count - 1; i >= 0; i--)
        if (labels.elements[i]->contains(x, y) && send(TCN_SELCHANGING, i)) {
            if (page_index != i)
                labels.elements[i]->look->play(1);
            show(i);
            return 1;
        }
    if (page_index >= 0)
        return pages.elements[page_index]->left_pressed(x, y, keys);
    return 0;
}

int TabControl::own_left_released(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->left_released(x, y, keys);
    return 0;
}

int TabControl::own_right_pressed(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->right_pressed(x, y, keys);
    return 0;
}

int TabControl::own_right_released(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->right_released(x, y, keys);
    return 0;
}

int TabControl::own_pressed_anywhere(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->pressed_anywhere(x, y, keys);
    return 0;
}

int TabControl::own_double_clicked(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->double_clicked(x, y, keys);
    return 0;
}

int TabControl::own_key_pressed(int key, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->key_pressed(key, keys);
    return 0;
}

int TabControl::own_key_released(int key, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->key_released(key, keys);
    return 0;
}

int TabControl::own_press_by_key(int id)
{
    if (page_index != -1 && !(control_flags & CONTROL_HIDDEN)
        && pages.elements[page_index]->press_key_control(id))
        return 1;
    for (int i = 0; i < labels.count; i++)
        if (labels.elements[i]->press_by_id(id))
            return 1;
    return 0;
}

void TabControl::own_set_focus_child(Window *child, int capture)
{
    parent()->set_focus_child(child ? this : 0, capture);
}

Window *TabControl::own_control(int id)
{
    if (this->id == id)
        return this;
    for (int i = 0; i < pages.count; i++) {
        Window *found = pages.elements[i]->control(id);
        if (found)
            return found;
    }
    return 0;
}

int TabLabel::own_state()
{
    return tabs->labels.elements[tabs->page_index] == this;
}

const WCHAR *TabLabel::own_shown_text()
{
    return label.buffer->text;
}

int TabLabel::press_by_id(int id)
{
    if (this->id != -1 && id == this->id)
        return tabs->left_pressed((screen_place.right + screen_place.left) / 2,
                                  (screen_place.bottom + screen_place.top) / 2, 0);
    return 0;
}

TabLabel *TabLabel::own_deleting_destructor(unsigned flags)
{
    label.release();
    label.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- windows in windows ------------------------------------------------------------------

__forceinline void InnerDialog::construct()
{
    Dialog::construct();
    outer_window = 0;
}

InnerDialog *InnerDialog::construct_called()
{
    construct();
    keep_vftable(this, &vftable);
    return this;
}

InnerDialog *InnerDialog::construct_made(int resource_number, Look *look)
{
    construct();
    set_vftable(this, &vftable);
    if (!look)
        look = g_looks[21];
    make_from_resource((const char *)(size_t)resource_number, look);
    return this;
}

int InnerDialog::make_inner_dialog(unsigned style, const RECT *rect, Look *look)
{
    return make_dialog(style, rect, look ? look : g_looks[21]);
}

Window *InnerDialog::own_parent()
{
    return outer_window;
}

void InnerDialog::own_set_focus_child(Window *child, int capture)
{
    Window *held = focus;
    if (held)
        ++held->references;
    if (child && child == focus) {
        if (capture)
            dialog_flags |= DIALOG_CAPTURED;
        else
            dialog_flags &= ~DIALOG_CAPTURED;
        parent()->set_focus_child(this, capture);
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
                dialog_flags |= DIALOG_CAPTURED;
            else
                dialog_flags &= ~DIALOG_CAPTURED;
            assign_window(focus, child);
            parent()->set_focus_child(this, capture);
            focus->set_focus(1);
        } else if (focus) {
            dialog_flags &= ~DIALOG_UNFOCUSED;
            parent()->set_focus_child(0, 0);
            clear_slot(focus);
        }
    }
    if (held)
        held->give_up();
}

// Shown or hidden: whether it was hidden, 0 for one that's not made
int InnerDialog::own_set_shown(int show)
{
    return show_window(show);
}

int InnerDialog::own_message(int message, int id, int param)
{
    return outer_window->outermost()->message(message, id, param);
}

// The same, for a window in none
int MeshWindow::own_set_shown(int show)
{
    return show_window(show);
}

// Its children drawn
void MeshWindow::own_draw_window(int how)
{
    int index = 0;
    for (Window *child = child_window(0); child; child = child_window(index)) {
        child->draw_window(how & ~2);
        index++;
    }
}

Dialog *Dialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (input_method_text)
        input_method_text->give_up_control();
    let_go_window(input_method_text);
    destroy_windows(&children);
    let_go_window(focus);
    title.release();
    title.buffer = 0;
    Window::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- tips ----------------------------------------------------------------------------------

ControlTip *ControlTip::construct()
{
    Window::construct();
    tip_flags = 0xffffffff;
    tip_text.buffer = 0;
    tip_text.init();
    shown_over.left = 0;
    shown_over.top = 0;
    shown_over.right = 0;
    shown_over.bottom = 0;
    keep_vftable(this, &vftable);
    return this;
}

int ControlTip::make_for_control(const WCHAR *text, Control *control, int align,
                                 Look *look, const RECT *place)
{
    if (make_tip(text, &control->screen_place, align, look, place, control)) {
        if (this)
            assign_window(control->tip, this);
        else
            clear_slot(control->tip);
        return 1;
    }
    return 0;
}

int ControlTip::make_tip(const WCHAR *text, const RECT *over, unsigned flags,
                         Look *look, const RECT *place, Window *control)
{
    RECT rect = { 0, 0, 0, 0 };
    if (!look)
        look = g_looks[19];
    shown_over = *over;
    tip_text.assign(text);
    show_tick = -1;
    this->control = control;
    HeldReference found;
    SIZE size = measure_text(text, flags >> 17 & 0x40, look->font_called(found), -1, 0);
    if (!place)
        place = over;
    rect.left = place->left;
    rect.top = place->top;
    rect.right = size.cx - look->width + rect.left;
    rect.bottom = size.cy - look->height + rect.top;
    tip_flags = 0xc000;
    unsigned align = flags & 0x1f;
    if (align == 1)
        tip_flags = 0x4000c000;
    else if (align == 0)
        tip_flags = 0xc000;
    else if (align == 2)
        tip_flags = 0x2000c000;
    if (flags & 0x800000)
        tip_flags |= 0x1000000;
    if (!Window::open_window(&rect, look))
        return 0;
    int last = g_shown_windows.count;
    if (last >= g_shown_windows.count)
        g_shown_windows.set_size_called(last + 1, -1, 1);
    assign_window(g_shown_windows.elements[last], this);
    give_up();
    update();
    return 1;
}

int ControlTip::close_tip()
{
    tip_flags &= ~0x8000;
    remove_shown_window(this);
    return 1;
}

int ControlTip::own_close_window()
{
    tip_flags &= ~0x8000;
    return 1;
}

int ControlTip::own_state()
{
    return tip_flags & 0x4000 ? -1 : 0;
}

int ControlTip::own_frame_passed(DWORD ticks)
{
    if (!(tip_flags & 0x10000)) {
        int y = g_mouse_position_y / 8;
        int x = g_mouse_position / 8;
        POINT point = { x, y };
        if (PtInRect(&shown_over, point) && (!control || child_window_at(x, y) == control)) {
            if (show_tick == -1) {
                last_x = x;
                show_tick = ticks;
                last_y = y;
                return 1;
            }
            if (show_tick < ticks) {
                if (tip_flags & 0x4000) {
                    int below = (int)(g_dialog_unit_scale * 24.0f);
                    tip_flags &= ~0x4000;
                    // Below the mouse, or above it where there's no room
                    if (screen_place.bottom - screen_place.top + below + y > (int)g_screen_height_float)
                        below = screen_place.top - screen_place.bottom;
                    y += below;
                    int width = (int)g_screen_width_float;
                    if (screen_place.right - screen_place.left + x > width)
                        x = screen_place.left - screen_place.right + width;
                    move_by(x - screen_place.left, y - screen_place.top);
                    update();
                }
            } else if (x != last_x || y != last_y) {
                last_x = x;
                show_tick = ticks;
                last_y = y;
            }
            return 1;
        }
    }
    if (show_tick != -1) {
        show_tick = -1;
        if (!(tip_flags & 0x4000)) {
            tip_flags |= 0x4000;
            update();
        }
    }
    return 1;
}

int ControlTip::own_is_window_open()
{
    return tip_flags & 0x8000;
}

int ControlTip::set_on(int on)
{
    turn(on);
    return 1;
}

unsigned ControlTip::own_text_flags()
{
    unsigned flags = 0;
    if (!(tip_flags & 0x40000000))
        flags = tip_flags & 0x20000000 ? 8 : 4;
    if (tip_flags & 0x1000000)
        flags |= 0x40;
    return flags;
}

// --- buttons --------------------------------------------------------------------------------

Button *Button::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    Window **end = &button_parts[4];
    int count = 4;
    do {
        end--;
        let_go_window(*end);
    } while (--count);
    let_go_window(inner_button);
    keep_vftable(this, &LabelledControl::vftable);
    label.release();
    label.buffer = 0;
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Button::send_called(int message, int param)
{
    return send(message, param);
}

ComboBox *ComboButton::own_parent()
{
    return combo_box;
}

void ComboButton::own_tell_parent(int message, int param)
{
    combo_box->button_told(message, param);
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

WindowArrayInUse *WindowArrayInUse::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

TabPageArray *TabPageArray::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

TabLabelArray *TabLabelArray::deleting_destructor(unsigned flags)
{
    destroy_windows_inline(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
