// What a list (ListControl, src/widgets.cpp) does with the mouse and the
// keys: its lines dragged with the right or the middle button, the wheel, the
// lines selected, and the keys that move from one to the next.
#include <stdlib.h>
#include <windows.h>
#include "widgets.h"
#include "controls.h"

const int SELECTED = 0x11;              // told its window: a line pressed or gone to

extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;

// Scrolled so that a line's the first shown, but not past the last. Whether
// it wasn't already
__forceinline int ListControl::scroll(int line, int room)
{
    if (line + shown_lines.size() > texts.size() && room <= height(inner_place()))
        line = texts.size() - shown_lines.size();
    if (line < 0)
        line = 0;
    if (line == first_line)
        return 0;
    FUN_00630160_s44(line, 1);
    if (bar_upright)
        bar_upright->set(first_line);
    return 1;
}

// With the right or the middle button (16 of the keys) held, the mouse stays
// where it was pressed and each move up or down scrolls by a line
int ListControl::FUN_006340e0(int x, int y, int keys)
{
    if (keys & 0x12 && control_flags & 2) {
        if (!(control_flags & 0x800000)) {
            int captured;
            control_flags |= 0x800000;
            field_e4 = x;
            field_e6 = y;
            if (parent()->FUN_005463a0_s28(&captured) != this || captured != 1)
                parent()->FUN_005e4480(this, 1);
        } else if (!(control_flags & 0x1000000)) {
            if (distance(field_e4 - x, field_e6 - y) >= g_screen_scale * 5.0f)
                control_flags |= 0x1000000;
        }
        if (control_flags & 0x1000000) {
            if (shown_lines.size() && abs(y - field_e6) >= g_screen_scale * 5.0f) {
                int room = 0;
                LS_006401e0(&room);
                scroll(field_e6 - y > 0 ? first_line + 1 : first_line - 1, room);
            }
            g_mouse_position = field_e4 * 8;
            DAT_00a3d534 = field_e6 * 8;
            return 2;
        }
    } else {
        int captured;
        control_flags &= ~0x1800000;
        if (!(keys & 1) && FUN_005463a0_s28(&captured) == this)
            parent()->FUN_005e4480(this, 0);
        if (focus)
            return focus->FUN_00667c90(x, y, keys);
    }
    return -1;
}

int ListControl::LS_006425c0(int x, int y, int turned, int keys)
{
    int room = 0;
    LS_006401e0(&room);
    scroll(first_line + (turned < 1 ? 1 : -1), room);
    return 1;
}

// A line selected or not, and its window told
__forceinline void ListControl::mark(int line, int select)
{
    FUN_00634ec0(line, select);
    FUN_00635550(SELECTED, line);
}

// Every line up to the one so far past a given one that isn't as asked for
// turned. The window's told of each and can change the list, so where it ends
// is looked up each time
__forceinline void ListControl::mark_all(int &line, const int &from, int past, int select)
{
    for (; line < from + past; line++)
        if (!field_a0.elements[line] == select)
            mark(line, select);
}

// By field_64's bits 20 and 21: the line the only one selected; none; each
// turned; or, with several, shift selects those from the last one to it, and
// control keeps the others
int ListControl::FUN_00634390(int x, int y, int keys)
{
    if (focus)
        return focus->FUN_00667c90_s17(x, y, keys);
    parent()->FUN_005e4480(this, 1);
    if ((control_flags & 0x300000) == 0x100000)
        return 0;
    int index = shown_lines.size() - 1;
    for (; index >= 0; index--) {
        POINT point = { x, y };
        if (PtInRect(&shown_lines.at(index)->screen_place, point))
            break;
    }
    if (index >= 0) {
        int line;
        switch (control_flags & 0x300000) {
        case 0:
            line = first_line + index;
            if ((selected_line < 0 ? -1 : selected_line) != line)
                select_line(line);
            FUN_00635550(SELECTED, line);
            break;
        case 0x200000:
            mark(first_line + index, marked(first_line + index) == 0);
            break;
        case 0x300000:
            if (keys & 4 && selected_line > 0) {
                line = first_line + index;
                int at = 0;
                if (selected_line < line) {
                    if (!(keys & 8))
                        mark_all(at, selected_line, 0, 0);
                    at = selected_line + 1;
                    mark_all(at, first_line, index + 1, 1);
                    if (!(keys & 8))
                        mark_all(at, texts.count, 0, 0);
                } else if (selected_line > line) {
                    if (!(keys & 8))
                        mark_all(at, first_line, index, 0);
                    // looked up again: the window told of a line may have scrolled
                    at = first_line + index;
                    mark_all(at, selected_line, 0, 1);
                    at = selected_line + 1;
                    if (!(keys & 8))
                        mark_all(at, texts.count, 0, 0);
                }
            } else if (keys & 8) {
                line = selected_line = first_line + index;
                mark(line, marked(line) == 0);
            } else {
                line = 0;
                mark_all(line, texts.count, 0, 0);
                line = selected_line = first_line + index;
                if (!field_a0.elements[line]) {
                    FUN_00634ec0(line, 1);
                    // looked up again: the window told of the line may have scrolled
                    FUN_00635550(SELECTED, first_line + index);
                }
            }
            break;
        }
    }
    return shown_lines.size() != 0;
}

// The right button released, and the middle one: the lines no longer dragged,
// or the window told
int ListControl::FUN_00634850(int x, int y, int keys)
{
    if (control_flags & 0x1000000) {
        control_flags &= ~0x1800000;
        if (!(keys & 1))
            parent()->FUN_005e4480(0, 0);
        return 1;
    }
    if (!(keys & 1))
        parent()->FUN_005e4480(0, 0);
    return send(WM_RBUTTONUP, MAKELONG(x, y));
}

int ListControl::LS_00642d30(int x, int y, int keys)
{
    if (control_flags & 0x1000000) {
        control_flags &= ~0x1800000;
        if (!(keys & 1))
            parent()->FUN_005e4480(0, 0);
        return 1;
    }
    if (!(keys & 1))
        parent()->FUN_005e4480(0, 0);
    return send(WM_MBUTTONUP, MAKELONG(x, y));
}

// Either pressed
int ListControl::LS_00642d10(int x, int y, int keys)
{
    parent()->FUN_005e4480(this, 1);
    return 1;
}

// Enter is a double click on the line selected; the arrows go to the one
// before or after it, page up and page down to the first and the last. With
// several selected at a time, shift keeps those that are
int ListControl::FUN_006348e0(int key, int keys)
{
    if (selected_line < 0)
        return 0;
    int first = first_line;
    if ((key & 0xffff00) == VK_RETURN << 8 && selected_line >= first
        && selected_line - first < shown_lines.size()) {
        const RECT &place = shown_lines.at(selected_line - first)->screen_place;
        return send(WM_LBUTTONDBLCLK, MAKELONG((place.right + place.left) / 2,
                                               (place.bottom + place.top) / 2));
    }
    key &= 0xff;
    int last = texts.size() - 1;
    if (!(control_flags & 0x300000)) {
        int line = -1;
        if (key == VK_UP && selected_line > 0)
            line = selected_line - 1;
        else if (key == VK_DOWN && selected_line < last)
            line = selected_line + 1;
        else if (key == VK_PRIOR && selected_line > 0)
            line = 0;
        else if (key == VK_NEXT && selected_line < last)
            line = last;
        if (line != -1) {
            select_line(line);
            FUN_00635550(SELECTED, selected_line);
        }
    } else if ((control_flags & 0x300000) == 0x300000) {
        if (keys & 4) {
            if (key == VK_UP && selected_line > 0) {
                selected_line--;
                FUN_00634ec0(selected_line, marked(selected_line) == 0);
            } else if (key == VK_DOWN && selected_line < last) {
                // By the line before it, not the one after
                int select = marked(selected_line - 1) == 0;
                selected_line++;
                FUN_00634ec0(selected_line, select);
            }
        } else if (key == VK_UP && selected_line > 0) {
            FUN_00634ec0(selected_line, 0);
            FUN_00634ec0(--selected_line, 1);
        } else if (key == VK_DOWN && selected_line < last) {
            FUN_00634ec0(selected_line, 0);
            FUN_00634ec0(++selected_line, 1);
        } else if (key == VK_PRIOR && selected_line > 0) {
            FUN_00634ec0(selected_line, 0);
            FUN_00634ec0(selected_line = 0, 1);
        } else if (key == VK_NEXT && selected_line < last) {
            FUN_00634ec0(selected_line, 0);
            FUN_00634ec0(selected_line = texts.size() - 1, 1);
        }
        scroll_to_line(selected_line);
    }
    if (first_line != first)
        FUN_00635550(WM_VSCROLL, first_line);
    return 1;
}

// The lines from one on shown, unless they all fit. When none are left below
// them, the last one's shown instead
int ListControl::FUN_00634ca0(int line, int last)
{
    int room = 0;
    if (line == first_line || line >= texts.size())
        return 0;
    Look *look = shown_lines.size() ? shown_lines.at(0)->look
                                : g_looks[this->look->found_values_freed(0, 2)[3]];
    RECT client = inner_place();
    int lines = LS_006401e0(&room);
    if (texts.size() == lines && room <= height(client))
        return 0;
    int before = first_line;
    first_line = line;
    if (line + lines < texts.size() || line < before)
        FUN_00633cb0(&client, look);
    else
        scroll_to_line(texts.size() - 1);
    if (first_line != before)
        FUN_00635550(WM_VSCROLL, first_line);
    return 1;
}
