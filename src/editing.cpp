// A text to edit (EditControl, src/widgets.cpp): made, its text changed
// by the keys and the clipboard, and dragged or turned with the mouse where
// it's only to read.
#include <stdlib.h>
#include <windows.h>
#include "globals.h"
#include "widgets.h"
#include "controls.h"
#include "pages.h"
#include "controlflags.h"

// The bits of edit_flags: a text to read dragged with the right or the middle button
enum {
    DRAG_PRESSED = 0x40000,             // the button is down
    DRAG_MOVED = 0x80000,               // and the mouse has moved with it
};

extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;

// One of control_flags' bits set by one a dialog's resource has
static __forceinline void take_bit(unsigned &bits, unsigned style, unsigned from, unsigned to)
{
    if (style & from)
        bits |= to;
}

int EditControl::make_edit(unsigned flags, const RECT *rect, Window *window, int id,
                           Look *look)
{
    unsigned bits = 0;
    if (!(flags & WS_VISIBLE))
        bits = CONTROL_HIDDEN;
    take_bit(bits, flags, WS_DISABLED, CONTROL_DISABLED);
    take_bit(bits, flags, WS_GROUP, CONTROL_GROUP);
    most_characters = 0x7fffffff;
    take_bit(bits, flags, ES_RIGHT, EDIT_RIGHT);
    take_bit(bits, flags, ES_CENTER, EDIT_CENTRED);
    take_bit(bits, flags, ES_NUMBER, EDIT_DIGITS);
    take_bit(bits, flags, ES_READONLY, EDIT_READ_ONLY);
    take_bit(bits, flags, ES_PASSWORD, EDIT_PASSWORD);
    take_bit(bits, flags, ES_MULTILINE, EDIT_LINES);
    take_bit(bits, flags, ES_AUTOVSCROLL, EDIT_FOLLOWS_DOWN);
    take_bit(bits, flags, ES_AUTOHSCROLL, EDIT_FOLLOWS_ACROSS);
    take_bit(bits, flags, 0x14, 0x40000000);
    take_bit(bits, flags, WS_VSCROLL, SCROLL_BAR_UPRIGHT);
    take_bit(bits, flags, WS_HSCROLL, SCROLL_BAR_ACROSS);
    take_bit(bits, flags, ES_NOHIDESEL, EDIT_WRAPPED);
    take_bit(bits, flags, WS_BORDER, EDIT_MARKS);
    selection_start = 0;
    caret = bits & EDIT_READ_ONLY ? -1 : 0;
    selection_end = -1;
    scrolled_across = 0;
    scrolled_down = 0;
    edit_flags = 0;
    if (!look)
        look = g_looks[6];
    if (!make(bits, rect, look, window, id, (int)flags < 0 ? 0x10 : 0))
        return 0;
    if (bits & SCROLL_BAR_UPRIGHT)
        set_range_upright(0, 0);
    if (bits & SCROLL_BAR_ACROSS)
        set_range_across(0, 0);
    // No more characters than fit
    if (flags & 0x400) {
        Look *text = g_looks[this->look->held_values(0, 2)[3]];
        RECT client = inner_place();
        most_characters = width(client) / text->found_font_first(0)->glyphs['W'].glyph_width;
        if (bits & EDIT_LINES
            && height(client) / text->found_font_first(0)->line_height > 1)
            most_characters *= height(client) / text->found_font(0)->line_height;
    }
    return 1;
}

extern "C" WideText g_password_asterisks;   // a password's asterisks
extern "C" BYTE g_password_asterisks_statics;  // whether it's made

extern "C" void destruct_password_asterisks()
{
    g_password_asterisks.destroy();
}

const WCHAR *EditControl::own_shown_text()
{
    if (!(control_flags & EDIT_PASSWORD))
        return text.chars();
    if (!(g_password_asterisks_statics & 1)) {
        g_password_asterisks_statics |= 1;
        g_password_asterisks.init();
        atexit(destruct_password_asterisks);
    }
    g_password_asterisks.assign(g_empty_wide_text);
    for (int i = 0; i < (int)text.buffer->length; i++) {
        if (text.chars()[i] == '\n')
            g_password_asterisks.append((WCHAR)'\n');
        else
            g_password_asterisks.append((WCHAR)'*');
    }
    return g_password_asterisks.chars();
}

SIZE EditControl::caret_offset()
{
    SIZE size;
    Text text;
    size.cy = 0;
    size.cx = 0;
    text.assign(get_shown_text());
    for (int i = 0; i < caret; i++) {
        if (text.own_char(i) == '\n') {
            size.cy += look->found_font(0)->line();
            size.cx = 0;
        } else {
            const WCHAR &character = text.own_char(i);
            size.cx += look->found_font_freed(0)->glyphs[character].glyph_width;
        }
    }
    return size;
}

// --- the mouse -----------------------------------------------------------------

int EditControl::own_text_scrolled()
{
    if (!bar_upright)
        return 0;
    bar_upright->set(-text_scroll);
    return 1;
}

// How far a step goes: a line, or a pixel where the text doesn't scroll
__forceinline int EditControl::line_height()
{
    int line = 1;
    if (has_scrolling_text()) {
        line = look->found_font(0)->line_height;
        look->found_font_freed(0);
    }
    return line;
}

int EditControl::own_mouse_moved(int x, int y, int keys)
{
    if (!(control_flags & EDIT_LINES)) {
        if (focus)
            return focus->mouse_moved(x, y, keys);
        return -1;
    }
    if (keys & (MK_RBUTTON | MK_MBUTTON)
        && (control_flags & (CONTROL_DISABLED | CONTROL_FOCUSED) || has_scrolling_text())) {
        if (!(edit_flags & DRAG_PRESSED)) {
            if (bar_upright) {
                int captured;
                edit_flags |= DRAG_PRESSED;
                press_x = x;
                press_y = y;
                if (parent()->focus_child(&captured) != this || captured != 1)
                    parent()->set_focus_child(this, 1);
            }
        } else if (!(edit_flags & DRAG_MOVED) && bar_upright) {
            if (distance(press_x - x, press_y - y) >= g_screen_scale * 5.0f)
                edit_flags |= DRAG_MOVED;
        }
        if (edit_flags & DRAG_MOVED) {
            if (bar_upright && abs(y - press_y) >= g_screen_scale * 5.0f) {
                int low, high;
                bar_upright->get_range(low, high);
                int value = bar_upright->at();
                int step = line_height();
                if (press_y - y <= 0)
                    step = -step;
                int to = value + step;
                if (to < low)
                    to = low;
                if (to > high)
                    to = high;
                if (to != value) {
                    scroll_down(to, 1);
                    bar_upright->set_cleared(to);
                }
            }
            g_mouse_position = press_x * 8;
            g_mouse_position_y = press_y * 8;
            return 2;
        }
    } else {
        int captured;
        edit_flags &= ~(DRAG_PRESSED | DRAG_MOVED);
        if (!(keys & MK_LBUTTON) && focus_child(&captured) == this)
            parent()->set_focus_child(this, 0);
        if (focus)
            return focus->mouse_moved(x, y, keys);
    }
    return -1;
}

int EditControl::own_wheel_turned(int x, int y, int turned, int keys)
{
    if (!(control_flags & EDIT_LINES))
        return Window::wheel_turned(x, y, turned, keys);
    if (bar_upright) {
        int low, high;
        bar_upright->get_range(low, high);
        int value = bar_upright->at();
        int step = line_height();
        if (turned > 0)
            step = -step;
        int to = value + step;
        if (to < low)
            to = low;
        if (to > high)
            to = high;
        if (to != value) {
            scroll_down(to, 1);
            bar_upright->set(to);
        }
    }
    return 1;
}

int EditControl::own_right_pressed(int x, int y, int keys)
{
    if (!(control_flags & EDIT_LINES))
        return send(WM_RBUTTONDOWN, MAKELONG(x, y));
    parent()->set_focus_child(this, 1);
    return 1;
}

// A button released: the text no longer dragged, or the window told
__forceinline int EditControl::let_go(int message, int x, int y, int keys)
{
    if (!(control_flags & EDIT_LINES))
        return send(message, MAKELONG(x, y));
    if (!(edit_flags & DRAG_MOVED)) {
        if (!(keys & MK_LBUTTON))
            parent()->set_focus_child(0, 0);
        return send(message, MAKELONG(x, y));
    }
    edit_flags &= ~(DRAG_PRESSED | DRAG_MOVED);
    if (!(keys & MK_LBUTTON))
        parent()->set_focus_child(0, 0);
    return 1;
}

int EditControl::own_right_released(int x, int y, int keys)
{
    return let_go(WM_RBUTTONUP, x, y, keys);
}

int EditControl::own_middle_pressed(int x, int y, int keys)
{
    if (!(control_flags & EDIT_LINES))
        return send(WM_MBUTTONDOWN, MAKELONG(x, y));
    parent()->set_focus_child(this, 1);
    return 1;
}

int EditControl::own_middle_released(int x, int y, int keys)
{
    return let_go(WM_MBUTTONUP, x, y, keys);
}

int EditControl::own_set_focus(int focus)
{
    if (!focus)
        edit_flags &= ~(DRAG_PRESSED | DRAG_MOVED);
    if (has_scrolling_text())
        return 0;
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
    if (!(control_flags & CONTROL_DISABLED)) {
        if (focus)
            set_bits(control_flags | CONTROL_FOCUSED);
        else
            set_bits(control_flags & ~CONTROL_FOCUSED);
        update();
        if (!(control_flags & EDIT_READ_ONLY)) {
            if (focus)
                ((Dialog *)window)->input_method_text->set_control(this);
            else
                ((Dialog *)window)->input_method_text->give_up_control();
        }
    }
    return 1;
}

// --- its text changed -----------------------------------------------------------

// Characters put in where the caret is, instead of what's selected, no more
// than it has room for. A tab becomes spaces, and so does what can't be shown
int EditControl::replace_selection(const WCHAR *text)
{
    WideText put;
    put.init();
    delete_selection();
    int at = caret < 0 ? 0 : caret;
    int room = most_characters - this->text.buffer->length;
    for (; room > 0 && *text; text++) {
        WCHAR c = *text;
        if (c == '\t') {
            for (int i = 0; i < (room > 8 ? 8 : room); i++) {
                put.append(L" ");
                at++;
                room--;
            }
        } else {
            if (c == '\n' && control_flags & EDIT_LINES || c >= ' ')
                put.append(c);
            else
                put.append(L" ");
            at++;
            room--;
        }
    }
    WideText part;
    put.append(this->text.right(&part, this->text.buffer->length
                                               - (caret < 0 ? 0 : caret))->chars());
    part.release();
    WideText start;
    this->text.ref(this->text.left(&start, caret < 0 ? 0 : caret));
    start.release();
    this->text.append(put.chars());
    scroll_to_caret(1);
    put.release();
    return at;
}

void EditControl::delete_selection()
{
    WideText rest;
    rest.init();
    if (selection_start > selection_end) {
        rest.release();
        return;
    }
    {
        WideText part;
        rest.ref(text.right(&part, text.buffer->length - selection_end));
        part.destroy();
    }
    {
        WideText part;
        text.ref(text.left(&part, selection_start));
        part.release();
    }
    text.append(rest.chars());
    caret = selection_start;
    selection_start = 0;
    selection_end = -1;
    rest.release();
}

// Its lines' ends without the character before each. The original's own slip:
// only the first half of each line but the last is put in
void EditControl::paste()
{
    WideText put;
    put.init();
    OpenClipboard(g_hMainWindow);
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        HGLOBAL block = GetClipboardData(CF_UNICODETEXT);
        const WCHAR *text = (const WCHAR *)GlobalLock(block);
        const WCHAR *end;
        while ((end = wcschr(text, '\r')) != 0) {
            WideText line;
#ifdef PORT
            line.make(text, (unsigned)(end - text));
#else
            line.make(text, (unsigned)(end - text) / sizeof(WCHAR));
#endif
            put.append(line.chars());
            line.destroy();
            text = end + 1;
        }
        put.append(text);
        GlobalUnlock(block);
    }
    CloseClipboard();
    caret = replace_selection(put.chars());
    scroll_to_caret(1);
    update();
    put.release();
}

EditControl *EditControl::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    text.destroy();
    set_vftable(this, &ScrollControl::vftable);
    if (focus)
        focus->give_up();
    if (corner)
        corner->give_up();
    if (bar_upright)
        bar_upright->give_up();
    if (bar_across)
        bar_across->give_up();
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
