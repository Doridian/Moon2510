// A text to edit (EditControl, src/widgets.cpp): made, its text changed
// by the keys and the clipboard, and dragged or turned with the mouse where
// it's only to read.
#include <stdlib.h>
#include <windows.h>
#include "globals.h"
#include "widgets.h"
#include "controls.h"
#include "pages.h"

const DWORD DRAGGED = 0xc0000;          // field_90's bits 18 and 19

extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;

// One of field_64's bits set by one a dialog's resource has
static __forceinline void take_bit(unsigned &bits, unsigned style, unsigned from, unsigned to)
{
    if (style & from)
        bits |= to;
}

int EditControl::FUN_006357c0(unsigned flags, const RECT *rect, Window *window, int id,
                              Look *look)
{
    unsigned bits = 0;
    if (!(flags & 0x10000000))
        bits = 0x4000;
    take_bit(bits, flags, 0x8000000, 1);
    take_bit(bits, flags, 0x20000, 0x80000000);
    field_88 = 0x7fffffff;
    take_bit(bits, flags, 2, 0x200000);
    take_bit(bits, flags, 1, 0x100000);
    take_bit(bits, flags, 0x2000, 0x1000000);
    take_bit(bits, flags, 0x800, 0x2000000);
    take_bit(bits, flags, 0x20, 0x4000000);
    take_bit(bits, flags, 4, 0x8000000);
    take_bit(bits, flags, 0x40, 0x20000000);
    take_bit(bits, flags, 0x80, 0x10000000);
    take_bit(bits, flags, 0x14, 0x40000000);
    take_bit(bits, flags, 0x200000, 0x10000);
    take_bit(bits, flags, 0x100000, 0x20000);
    take_bit(bits, flags, 0x100, 0x400000);
    take_bit(bits, flags, 0x800000, 0x800000);
    field_7c = 0;
    caret = bits & 0x2000000 ? -1 : 0;
    field_80 = -1;
    field_84 = 0;
    field_86 = 0;
    field_90 = 0;
    if (!look)
        look = g_looks[6];
    if (!FUN_0062b080(bits, rect, look, window, id, (int)flags < 0 ? 0x10 : 0))
        return 0;
    if (bits & 0x10000)
        FUN_00631710(0, 0);
    if (bits & 0x20000)
        FUN_00631020(0, 0);
    // No more characters than fit
    if (flags & 0x400) {
        Look *text = g_looks[this->look->held_values(0, 2)[3]];
        RECT client = inner_place();
        field_88 = width(client) / text->found_font_first(0)->glyphs['W'].glyph_width;
        if (bits & 0x8000000
            && height(client) / text->found_font_first(0)->line_height > 1)
            field_88 *= height(client) / text->found_font(0)->line_height;
    }
    return 1;
}

extern "C" WideText DAT_00a3c980;           // a password's asterisks
extern "C" BYTE DAT_00a3c984;               // whether it's made

extern "C" void FUN_00635d50()
{
    DAT_00a3c980.destroy();
}

const WCHAR *EditControl::FUN_00635bc0()
{
    if (!(control_flags & 0x4000000))
        return text.chars();
    if (!(DAT_00a3c984 & 1)) {
        DAT_00a3c984 |= 1;
        DAT_00a3c980.init();
        atexit(FUN_00635d50);
    }
    DAT_00a3c980.assign(g_empty_wide_text);
    for (int i = 0; i < (int)text.buffer->length; i++) {
        if (text.chars()[i] == '\n')
            DAT_00a3c980.append((WCHAR)'\n');
        else
            DAT_00a3c980.append((WCHAR)'*');
    }
    return DAT_00a3c980.chars();
}

SIZE EditControl::LS_00644670()
{
    SIZE size;
    Text text;
    size.cy = 0;
    size.cx = 0;
    text.assign(FUN_0062b510());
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

int EditControl::LS_00644bf0()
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
    if (LS_004082b0()) {
        line = look->found_font(0)->line_height;
        look->found_font_freed(0);
    }
    return line;
}

int EditControl::LS_00644ce0(int x, int y, int keys)
{
    if (!(control_flags & 0x8000000)) {
        if (focus)
            return focus->FUN_00667c90(x, y, keys);
        return -1;
    }
    if (keys & 0x12 && (control_flags & 3 || LS_004082b0())) {
        if (!(field_90 & 0x40000)) {
            if (bar_upright) {
                int captured;
                field_90 |= 0x40000;
                field_94 = x;
                field_96 = y;
                if (parent()->FUN_005463a0_s28(&captured) != this || captured != 1)
                    parent()->FUN_005e4480(this, 1);
            }
        } else if (!(field_90 & 0x80000) && bar_upright) {
            if (distance(field_94 - x, field_96 - y) >= g_screen_scale * 5.0f)
                field_90 |= 0x80000;
        }
        if (field_90 & 0x80000) {
            if (bar_upright && abs(y - field_96) >= g_screen_scale * 5.0f) {
                int low, high;
                bar_upright->get_range(low, high);
                int value = bar_upright->at();
                int step = line_height();
                if (field_96 - y <= 0)
                    step = -step;
                int to = value + step;
                if (to < low)
                    to = low;
                if (to > high)
                    to = high;
                if (to != value) {
                    FUN_00630160_s44(to, 1);
                    bar_upright->set_cleared(to);
                }
            }
            g_mouse_position = field_94 * 8;
            DAT_00a3d534 = field_96 * 8;
            return 2;
        }
    } else {
        int captured;
        field_90 &= ~DRAGGED;
        if (!(keys & 1) && FUN_005463a0_s28(&captured) == this)
            parent()->FUN_005e4480(this, 0);
        if (focus)
            return focus->FUN_00667c90(x, y, keys);
    }
    return -1;
}

int EditControl::LS_00645100(int x, int y, int turned, int keys)
{
    if (!(control_flags & 0x8000000))
        return Window::LS_00479fa0(x, y, turned, keys);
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
            FUN_00630160_s44(to, 1);
            bar_upright->set(to);
        }
    }
    return 1;
}

int EditControl::LS_00645330(int x, int y, int keys)
{
    if (!(control_flags & 0x8000000))
        return send(WM_RBUTTONDOWN, MAKELONG(x, y));
    parent()->FUN_005e4480(this, 1);
    return 1;
}

// A button released: the text no longer dragged, or the window told
__forceinline int EditControl::let_go(int message, int x, int y, int keys)
{
    if (!(control_flags & 0x8000000))
        return send(message, MAKELONG(x, y));
    if (!(field_90 & 0x80000)) {
        if (!(keys & 1))
            parent()->FUN_005e4480(0, 0);
        return send(message, MAKELONG(x, y));
    }
    field_90 &= ~DRAGGED;
    if (!(keys & 1))
        parent()->FUN_005e4480(0, 0);
    return 1;
}

int EditControl::LS_006453b0(int x, int y, int keys)
{
    return let_go(WM_RBUTTONUP, x, y, keys);
}

int EditControl::LS_00645490(int x, int y, int keys)
{
    if (!(control_flags & 0x8000000))
        return send(WM_MBUTTONDOWN, MAKELONG(x, y));
    parent()->FUN_005e4480(this, 1);
    return 1;
}

int EditControl::LS_00645510(int x, int y, int keys)
{
    return let_go(WM_MBUTTONUP, x, y, keys);
}

int EditControl::FUN_00636a50(int focus)
{
    if (!focus)
        field_90 &= ~DRAGGED;
    if (LS_004082b0())
        return 0;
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
    if (!(control_flags & 1)) {
        if (focus)
            set_bits(control_flags | 2);
        else
            set_bits(control_flags & ~2);
        update();
        if (!(control_flags & 0x2000000)) {
            if (focus)
                ((Dialog *)field_58)->field_8c->LS_0066c140(this);
            else
                ((Dialog *)field_58)->field_8c->LS_0066c210();
        }
    }
    return 1;
}

// --- its text changed -----------------------------------------------------------

// Characters put in where the caret is, instead of what's selected, no more
// than it has room for. A tab becomes spaces, and so does what can't be shown
int EditControl::FUN_00636d60(const WCHAR *text)
{
    WideText put;
    put.init();
    FUN_00637980();
    int at = caret < 0 ? 0 : caret;
    int room = field_88 - this->text.buffer->length;
    for (; room > 0 && *text; text++) {
        WCHAR c = *text;
        if (c == '\t') {
            for (int i = 0; i < (room > 8 ? 8 : room); i++) {
                put.append(L" ");
                at++;
                room--;
            }
        } else {
            if (c == '\n' && control_flags & 0x8000000 || c >= ' ')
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
    FUN_00637120(1);
    put.release();
    return at;
}

void EditControl::FUN_00637980()
{
    WideText rest;
    rest.init();
    if (field_7c > field_80) {
        rest.release();
        return;
    }
    {
        WideText part;
        rest.ref(text.right(&part, text.buffer->length - field_80));
        part.destroy();
    }
    {
        WideText part;
        text.ref(text.left(&part, field_7c));
        part.release();
    }
    text.append(rest.chars());
    caret = field_7c;
    field_7c = 0;
    field_80 = -1;
    rest.release();
}

// Its lines' ends without the character before each. The original's own slip:
// only the first half of each line but the last is put in
void EditControl::FUN_00637c20()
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
            line.make(text, (unsigned)(end - text) / sizeof(WCHAR));
            put.append(line.chars());
            line.destroy();
            text = end + 1;
        }
        put.append(text);
        GlobalUnlock(block);
    }
    CloseClipboard();
    caret = FUN_00636d60(put.chars());
    FUN_00637120(1);
    update();
    put.release();
}

EditControl *EditControl::FUN_00637e60(unsigned flags)
{
    set_vftable(this, &vftable);
    text.destroy();
    set_vftable(this, &ScrollControl::vftable);
    if (focus)
        focus->give_up();
    if (field_70)
        field_70->give_up();
    if (bar_upright)
        bar_upright->give_up();
    if (bar_across)
        bar_across->give_up();
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}
