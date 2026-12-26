// The windows that hold controls (Dialog, src/window.h): made, shown,
// slid in and out, and told of the mouse and the keys, which they hand to the
// child with the focus, to the one at the point or to their procedure.
#include <windows.h>
#include <ctype.h>
#include "controls.h"
#include "globals.h"
#include "views.h"
#include "gamestate.h"
#include "windowmessages.h"
#include "dialogflags.h"

extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall remove_shown_window(Window *window);       // taken off the screen
extern "C" void __stdcall give_keys_to(Dialog *window, int mouse);      // the window with the keys
extern "C" void close_text_line_window();
extern "C" void __stdcall hide_views(int hide);
extern "C" void __stdcall pause_game(int pause);
extern "C" int is_paused();             // whether the game stands still
extern "C" int g_game_state;            // the game's kind: 4 and more in the main menu

// The windows shown, the last the topmost
extern "C" WindowArrayInUse g_shown_windows;
extern "C" ScreenState g_panels_shown;

// --- made --------------------------------------------------------------------------------

__forceinline void Dialog::construct_window()
{
    Window::construct();
    title.buffer = 0;
    title.init();
    style = 0;
    procedure = 0;
    dialog_flags = 0;
    focus = 0;
    construct_window_array(&children);
    input_method_text = 0;
}

Dialog *Dialog::construct()
{
    construct_window();
    keep_vftable(this, &vftable);
    return this;
}

Dialog *Dialog::construct_from_resource(const char *name, Look *look)
{
    construct_window();
    set_vftable(this, &vftable);
    make_from_resource(name, look);
    return this;
}

Dialog *Dialog::construct_made(unsigned style, const RECT *rect,
                               Look *look)
{
    construct_window();
    set_vftable(this, &vftable);
    make_dialog(style, rect, look);
    return this;
}

void Dialog::destruct()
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
}

int Dialog::own_close_window()
{
    dialog_flags &= ~DIALOG_OPEN;
    return 1;
}

int Dialog::make_dialog(unsigned style, const RECT *rect, Look *look)
{
    RECT place = { 0, 0, 0, 0 };
    if (this->style || children.count)
        return 0;
    if (!look)
        look = g_looks[0];
    place = screen_rect(rect, look, style);
    if (!Window::open_window(&place, look))
        return 0;
    this->style = style;
    dialog_flags |= (style & 0x100 && look->values(0, 3) ? DIALOG_SLIDES : 0)
                    | DIALOG_HIDDEN | DIALOG_OPEN;
    if (this->style & WS_VISIBLE) {
        this->style &= ~WS_VISIBLE;
        if (dialog_flags & DIALOG_SLIDES)
            move_to(screen_place.left, screen_place.top, -1);
        set_shown(5);
    }
    take(input_method_text, make_input_method_text(this));
    return 1;
}

// A size placed on the screen (src/windowbase.cpp)
extern "C" RECT *__stdcall centred_on_screen(RECT *out, const SIZE *size, int);

RECT Dialog::screen_rect(const RECT *rect, Look *look, unsigned style)
{
    RECT place = *rect;
    if (style & 0x10000) {
        place.left = 0;
        place.top = 0;
        place.right = (int)g_screen_width_float;
        place.bottom = (int)g_screen_height_float;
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
    if (style & 0x800 || style & 0x400) {
        RECT placed;
        place = *centred_on_screen(&placed, &size, style & 0x800);
    }
    return place;
}

int Dialog::close(int value)
{
    if (input_method_text)
        input_method_text->give_up_control();
    if (dialog_flags & DIALOG_OPEN) {
        if (dialog_flags & DIALOG_SLIDES && !(dialog_flags & DIALOG_HIDDEN)) {
            set_shown(0);
            result = value;
            dialog_flags &= ~DIALOG_SLIDES;
        } else {
            dialog_flags &= ~DIALOG_OPEN;
            set_focus_child(0, 0);
            ++references;
            remove_shown_window(this);
            if (procedure)
                message(WM_DESTROY, 0, value);
            if (dialog_flags & DIALOG_HIDES_VIEWS)
                hide_views(0);
            give_up();
            return 1;
        }
    }
    return 0;
}

int Dialog::close_children()
{
    for (int i = children.count - 1; i >= 0; i--)
        ((Control *)children.elements[i])->close();
    return 1;
}

int Dialog::own_is_window_open()
{
    return dialog_flags & DIALOG_OPEN;
}

const int *Look::state_values(WORD state, int kind)
{
    return values(state, kind);
}

// --- its children ------------------------------------------------------------------------

Window *Dialog::own_child_window(int index)
{
    if (index >= children.count)
        return 0;
    HeldWindow held(children.elements[index]);
    return held.window;
}

int Dialog::add_child(Window *child)
{
    if (style & 0x100 && dialog_flags & DIALOG_SLIDES) {
        // A child is placed for the window slid in
        if (dialog_flags & DIALOG_UPRIGHT && slide_end != screen_place.top)
            child->move_by(0, screen_place.top - slide_end);
        if (!(dialog_flags & DIALOG_UPRIGHT) && slide_end != screen_place.left)
            child->move_by(screen_place.left - slide_end, 0);
    }
    for (int i = 0; i < children.count; i++)
        if (children.elements[i] == child)
            return 0;
    children.add(child);
    child->give_up();
    return 1;
}

int Dialog::remove_child(Window *child)
{
    if (style & 0x100 && dialog_flags & DIALOG_SLIDES) {
        if (dialog_flags & DIALOG_UPRIGHT && slide_end != screen_place.top)
            child->move_by(0, slide_end - screen_place.top);
        if (!(dialog_flags & DIALOG_UPRIGHT) && slide_end != screen_place.left)
            child->move_by(slide_end - screen_place.left, 0);
    }
    int i;
    for (i = children.count - 1; i >= 0; i--)
        if (children.elements[i] == child)
            break;
    children.remove_at(i);
    if (child == focus)
        clear_slot(focus);
    return 1;
}

int Dialog::take_children(Dialog *other)
{
    for (int i = 0; i < other->children.count; i++) {
        children.add(other->children.elements[i]);
        ((Control *)other->children.elements[i])->window = this;
        clear_slot(other->children.elements[i]);
    }
    return 1;
}

Window *Dialog::control(int id)
{
    for (int i = 0; i < children.count; i++) {
        Window *found;
        HeldWindow held(children.elements[i]);
        if (held.window
            && (found = ((Control *)HeldWindow(children.elements[i]).window)->with_id(id)) != 0)
            return found;
    }
    return 0;
}

Control *Dialog::first_of_group(Control *control, int *index)
{
    for (*index = children.count - 1; *index >= 0; --*index)
        if (HeldWindow(children.elements[*index]).is(control))
            break;
    while (*index >= 0
           && (((Control *)HeldWindow(children.elements[*index]).window)->control_flags
               & 0x80000000) == 0)
        --*index;
    if (*index < 0)
        *index = 0;
    HeldWindow held(children.elements[*index]);
    return (Control *)held.window;
}

// --- its controls' texts -----------------------------------------------------------------

int Dialog::get_wide_text(int id, WideText *out)
{
    Control *control = (Control *)this->control(id);
    if (control)
        out->assign(control->get_shown_text());
    else
        out->assign(g_empty_wide_text);
    return out->buffer->length;
}

void Dialog::set_text(int id, const WCHAR *text)
{
    Control *control = (Control *)this->control(id);
    if (control)
        control->set_shown_text(text);
}

void Dialog::set_wide_text(int id, const WideText *text)
{
    Control *control = (Control *)this->control(id);
    if (control)
        control->set_shown_text(text->buffer->text);
}

int Dialog::message(int message, int id, int param)
{
    return procedure(this, message, id, param);
}

// --- its procedure -----------------------------------------------------------------------

int Dialog::set_procedure(int (__stdcall *procedure)(Dialog *dialog,
                                                     unsigned message, int id, int param),
                          int opened_with, int modal, int hides_views)
{
    if (!style)
        return 2;
    this->procedure = procedure ? procedure : default_dialog_procedure;
    if (modal)
        close_text_line_window();
    if (!this->procedure(this, TOLD_OPENED, 0, opened_with))
        return 2;
    if (modal) {
        dialog_flags |= DIALOG_MODAL | DIALOG_UNFOCUSED;
        give_keys_to(this, 1);
    }
    if (hides_views)
        dialog_flags |= DIALOG_HIDES_VIEWS;
    int last = g_shown_windows.count;
    if (last >= g_shown_windows.count)
        g_shown_windows.set_size_called(last + 1, -1, 1);
    assign_window(g_shown_windows.elements[last], this);
    update();
    if (dialog_flags & DIALOG_HIDES_VIEWS && g_game_state < GAME_NONE)
        hide_views(!(dialog_flags & DIALOG_SLIDING) && !(dialog_flags & DIALOG_HIDDEN));
    style |= 0x20;
    // One that doesn't slide in is there at once
    if (!(dialog_flags & DIALOG_SLIDES) && dialog_flags & DIALOG_OPEN)
        message(TOLD_SLID, result, 0);
    return 1;
}

extern "C" int __stdcall message_box_procedure(Dialog *window, unsigned message, int id, int param)
{
    if (message == TOLD_USED) {
        if (window->dialog_flags & DIALOG_PAUSED_GAME)
            pause_game(is_paused() == 0);
        if (window->result_place)
            *window->result_place = id;
        return window->close(-1);
    }
    return default_dialog_procedure(window, message, id, param);
}

// --- shown, and slid ---------------------------------------------------------------------

int Dialog::set_shown(int show)
{
    if (window_flags == -1)
        return 0;
    unsigned style = this->style;
    if (!show) {
        if (!(style & WS_VISIBLE))
            return style & WS_VISIBLE;
        style &= ~WS_VISIBLE;
    } else {
        if (style & WS_VISIBLE)
            return style & WS_VISIBLE;
        style |= WS_VISIBLE;
    }
    this->style = style;
    if (dialog_flags & DIALOG_SLIDES
        && (!(dialog_flags & DIALOG_SLIDING) || (dialog_flags & DIALOG_SLIDING) == 0x1000000
            || (dialog_flags & DIALOG_SLIDING) == (DWORD)(*look->values(0, 3) + 3) << 24)) {
        int step = this->style & WS_VISIBLE ? 3 : *look->values(0, 3) + 1;
        dialog_flags = dialog_flags & 0xffbfff | step << 24;
        look->play_called(~this->style >> 28 & 1);
    } else if (this->style & WS_VISIBLE)
        dialog_flags &= ~DIALOG_HIDDEN;
    else if (!(dialog_flags & DIALOG_SLIDING))
        dialog_flags |= DIALOG_HIDDEN;
    if (dialog_flags & DIALOG_HIDES_VIEWS)
        hide_views(!(dialog_flags & DIALOG_SLIDING) && !(dialog_flags & DIALOG_HIDDEN));
    update();
    return ~this->style >> 28 & 1;
}

void Dialog::move_to(int left, int top, int upright)
{
    RECT place = { left, top, left + width(screen_place), top + height(screen_place) };
    if (!(dialog_flags & DIALOG_SLIDES)) {
        move_by(left - screen_place.left, top - screen_place.top);
        return;
    }
    slide_start = nearest_edge(&place, &upright);
    if (upright)
        slide_end = place.top;
    else
        slide_end = place.left;
    dialog_flags = dialog_flags & ~DIALOG_UPRIGHT | (upright ? DIALOG_UPRIGHT : 0);
    if (!(dialog_flags & DIALOG_HIDDEN)) {
        move_by(left - screen_place.left, top - screen_place.top);
        return;
    }
    move_by(left - screen_place.left, top - screen_place.top);
    slide_step(&left, &top, 0, 0, 0);
    move_by(left, top);
}

void Dialog::set_slide(int upright, int to, int from)
{
    if (to != from) {
        if (upright)
            dialog_flags |= DIALOG_UPRIGHT;
        else
            dialog_flags &= ~DIALOG_UPRIGHT;
        dialog_flags |= DIALOG_SLIDES;
        slide_end = to;
        slide_start = from;
    } else
        dialog_flags &= ~DIALOG_SLIDES;
}

// Whether a window can slide from an edge: the panels are on one
__forceinline int is_free(int edge)
{
    return g_game_state >= GAME_NONE || (g_panels_shown.bits & 3) != (DWORD)edge;
}

int Dialog::nearest_edge(const RECT *place, int *upright)
{
    int least = 0x7fffffff;
    int edge = 0;
    if (is_free(0) && (*upright == -1 || *upright == 0)) {
        least = place->bottom;
        edge = 0;
    }
    if (is_free(1)) {
        int left = (int)g_screen_height_float - place->top;
        if (left < least && (*upright == -1 || *upright == 1)) {
            least = left;
            edge = 1;
        }
    }
    if (is_free(2) && place->right < least
        && (*upright == -1 || *upright == 2)) {
        least = place->right;
        edge = 2;
    }
    if (is_free(3)) {
        int left = (int)g_screen_width_float - place->left;
        if (left < least && (*upright == -1 || *upright == 3)) {
            least = left;
            edge = 3;
        }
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

RECT Dialog::shown_place_called()
{
    return shown_place();
}

// --- its slots ---------------------------------------------------------------------------

int Dialog::own_state()
{
    return dialog_flags & DIALOG_HIDDEN ? -1 : dialog_flags & DIALOG_STATE;
}

int Dialog::own_covers_all_below()
{
    return dialog_flags & DIALOG_HIDES_VIEWS;
}

Window *Dialog::own_focus_child(int *captured)
{
    *captured = dialog_flags & DIALOG_CAPTURED;
    return focus;
}

void Dialog::own_set_focus_child(Window *child, int capture)
{
    HeldWindow held(focus);
    if (child && child == focus) {
        if (capture)
            dialog_flags |= DIALOG_CAPTURED;
        else
            dialog_flags &= ~DIALOG_CAPTURED;
        give_keys_to(this, dialog_flags & DIALOG_MODAL ? 1 : capture);
    } else {
        if (focus)
            focus->set_focus(0);
        held.set(child);
        if (child) {
            if (capture)
                dialog_flags |= DIALOG_CAPTURED;
            else
                dialog_flags &= ~DIALOG_CAPTURED;
            assign_window(focus, child);
            give_keys_to(this, dialog_flags & DIALOG_MODAL ? 1 : capture);
            focus->set_focus(1);
            tell_focus_control(focus);
        } else {
            if (!focus)
                return;
            if (!(dialog_flags & DIALOG_MODAL)) {
                dialog_flags &= ~DIALOG_UNFOCUSED;
                give_keys_to(0, 0);
            } else {
                dialog_flags |= DIALOG_UNFOCUSED;
                give_keys_to(this, 1);
            }
            clear_slot(focus);
            return;
        }
    }
}

int Dialog::own_set_focus(int focus)
{
    HeldSlot held;
    if (!focus) {
        if (!this->focus)
            return 1;
        held.copy(this->focus);
        held.window->set_focus(0);
    } else {
        if (!this->focus)
            return 1;
        held.copy(this->focus);
        held.window->set_focus(1);
    }
    return 1;
}

// The mouse handed on: to the child that keeps it or is at the point,
// unless the window slides
#define HAND_ON(slot)                                                           \
    HeldSlot held;                                                              \
    if (!(dialog_flags & DIALOG_SLIDING)) {                                     \
        held.copy(focus);                                                       \
        if (held.window && dialog_flags & DIALOG_CAPTURED                       \
            || (held.set(window_at(x, y)), held.window))                        \
            return held.window->slot(x, y, keys);                               \
    }

int Dialog::own_left_pressed(int x, int y, int keys)
{
    HAND_ON(left_pressed)
    if (!message(WM_LBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= DIALOG_UNFOCUSED;
        set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_left_released(int x, int y, int keys)
{
    HAND_ON(left_released)
    if (!message(WM_LBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_right_pressed(int x, int y, int keys)
{
    HAND_ON(right_pressed)
    if (!message(WM_RBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= DIALOG_UNFOCUSED;
        set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_right_released(int x, int y, int keys)
{
    HAND_ON(right_released)
    if (!message(WM_RBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_pressed_anywhere(int x, int y, int keys)
{
    HAND_ON(pressed_anywhere)
    if (!message(TOLD_PRESSED_ANYWHERE, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_double_clicked(int x, int y, int keys)
{
    HAND_ON(double_clicked)
    if (!message(WM_LBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::own_mouse_moved(int x, int y, unsigned keys)
{
    HAND_ON(mouse_moved)
    message(WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    return -1;
}

int Dialog::own_key_pressed(int key, int keys)
{
    HeldSlot held;
    if (!(dialog_flags & DIALOG_SLIDING) && !(key & 0x3000000)) {
        held.copy(focus);
        if (held.window)
            return held.window->key_pressed(key, keys);
    }
    if (!(dialog_flags & DIALOG_SLIDING) && press_key_control(tolower(key >> 8 & 0xffff)))
        return 1;
    if (!message(WM_KEYDOWN, 0, key)) {
        dialog_flags |= DIALOG_UNFOCUSED;
        give_keys_to(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::own_key_released(int key, int keys)
{
    HeldSlot held;
    if (!(dialog_flags & DIALOG_SLIDING)) {
        held.copy(focus);
        if (held.window)
            return held.window->key_released(key, keys);
    }
    if (!message(WM_KEYUP, 0, key)) {
        if (!(BYTE)keys)
            set_focus_child(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::press_key_control(int id)
{
    HeldSlot child;
    if (id)
        for (int i = children.count - 1; i >= 0; i--) {
            child.copy(children.elements[i]);
            if (((Control *)child.window)->press_by_key(id))
                return 1;
        }
    return 0;
}

int Dialog::own_frame_passed(DWORD ticks)
{
    return message(WM_TIMER, 0, ticks);
}

Window *Dialog::own_window_at(int x, int y)
{
    HeldSlot found;
    for (int i = children.count - 1; i >= 0; i--) {
        found.set(children.elements[i]->window_at(x, y));
        if (found.window)
            return found.window;
    }
    return 0;
}
