// What a list (Class_0073b8b0, src/widgets.cpp) does with the mouse and the
// keys: its lines dragged with the right or the middle button, the wheel, the
// lines selected, and the keys that move from one to the next.
#include <stdlib.h>
#include <windows.h>
#include "widgets.h"
#include "controls.h"

const int SELECTED = 0x11;              // told its window: a line pressed or gone to

extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;

// Scrolled so that a line's the first shown, but not past the last. Whether
// it wasn't already
__forceinline int Class_0073b8b0::scroll(int line, int room)
{
    if (line + field_cc.count() > field_78.count() && room <= height(FUN_006676d0()))
        line = field_78.count() - field_cc.count();
    if (line < 0)
        line = 0;
    if (line == field_e0)
        return 0;
    FUN_00630160_s44(line, 1);
    if (field_6c)
        field_6c->set(field_e0);
    return 1;
}

// With the right or the middle button (16 of the keys) held, the mouse stays
// where it was pressed and each move up or down scrolls by a line
int Class_0073b8b0::FUN_006340e0(int x, int y, int keys)
{
    if (keys & 0x12 && field_64 & 2) {
        if (!(field_64 & 0x800000)) {
            int captured;
            field_64 |= 0x800000;
            field_e4 = x;
            field_e6 = y;
            if (FUN_0049bd90()->FUN_005463a0_s28(&captured) != this || captured != 1)
                FUN_0049bd90()->FUN_005e4480(this, 1);
        } else if (!(field_64 & 0x1000000)) {
            if (distance(field_e4 - x, field_e6 - y) >= DAT_00a3d2e0 * 5.0f)
                field_64 |= 0x1000000;
        }
        if (field_64 & 0x1000000) {
            if (field_cc.count() && abs(y - field_e6) >= DAT_00a3d2e0 * 5.0f) {
                int room = 0;
                LS_006401e0(&room);
                scroll(field_e6 - y > 0 ? field_e0 + 1 : field_e0 - 1, room);
            }
            DAT_00a3d530 = field_e4 * 8;
            DAT_00a3d534 = field_e6 * 8;
            return 2;
        }
    } else {
        int captured;
        field_64 &= ~0x1800000;
        if (!(keys & 1) && FUN_005463a0_s28(&captured) == this)
            FUN_0049bd90()->FUN_005e4480(this, 0);
        if (field_74)
            return field_74->FUN_00667c90(x, y, keys);
    }
    return -1;
}

int Class_0073b8b0::LS_006425c0(int x, int y, int turned, int keys)
{
    int room = 0;
    LS_006401e0(&room);
    scroll(field_e0 + (turned < 1 ? 1 : -1), room);
    return 1;
}

// A line selected or not, and its window told
__forceinline void Class_0073b8b0::mark(int line, int select)
{
    FUN_00634ec0(line, select);
    FUN_00635550(SELECTED, line);
}

// Every line up to the one so far past a given one that isn't as asked for
// turned. The window's told of each and can change the list, so where it ends
// is looked up each time
__forceinline void Class_0073b8b0::mark_all(int &line, const int &from, int past, int select)
{
    for (; line < from + past; line++)
        if (!field_a0.field_4[line] == select)
            mark(line, select);
}

// By field_64's bits 20 and 21: the line the only one selected; none; each
// turned; or, with several, shift selects those from the last one to it, and
// control keeps the others
int Class_0073b8b0::FUN_00634390(int x, int y, int keys)
{
    if (field_74)
        return field_74->FUN_00667c90_s17(x, y, keys);
    FUN_0049bd90()->FUN_005e4480(this, 1);
    if ((field_64 & 0x300000) == 0x100000)
        return 0;
    int index = field_cc.count() - 1;
    for (; index >= 0; index--) {
        POINT point = { x, y };
        if (PtInRect(&field_cc.at(index)->field_20, point))
            break;
    }
    if (index >= 0) {
        int line;
        switch (field_64 & 0x300000) {
        case 0:
            line = field_e0 + index;
            if ((field_c8 < 0 ? -1 : field_c8) != line)
                FUN_00634dc0(line);
            FUN_00635550(SELECTED, line);
            break;
        case 0x200000:
            mark(field_e0 + index, marked(field_e0 + index) == 0);
            break;
        case 0x300000:
            if (keys & 4 && field_c8 > 0) {
                line = field_e0 + index;
                int at = 0;
                if (field_c8 < line) {
                    if (!(keys & 8))
                        mark_all(at, field_c8, 0, 0);
                    at = field_c8 + 1;
                    mark_all(at, field_e0, index + 1, 1);
                    if (!(keys & 8))
                        mark_all(at, field_78.field_8, 0, 0);
                } else if (field_c8 > line) {
                    if (!(keys & 8))
                        mark_all(at, field_e0, index, 0);
                    // looked up again: the window told of a line may have scrolled
                    at = field_e0 + index;
                    mark_all(at, field_c8, 0, 1);
                    at = field_c8 + 1;
                    if (!(keys & 8))
                        mark_all(at, field_78.field_8, 0, 0);
                }
            } else if (keys & 8) {
                line = field_c8 = field_e0 + index;
                mark(line, marked(line) == 0);
            } else {
                line = 0;
                mark_all(line, field_78.field_8, 0, 0);
                line = field_c8 = field_e0 + index;
                if (!field_a0.field_4[line])
                    mark(line, 1);
            }
            break;
        }
    }
    return field_cc.count() != 0;
}

// The right button released, and the middle one: the lines no longer dragged,
// or the window told
int Class_0073b8b0::FUN_00634850(int x, int y, int keys)
{
    if (field_64 & 0x1000000) {
        field_64 &= ~0x1800000;
        if (!(keys & 1))
            FUN_0049bd90()->FUN_005e4480(0, 0);
        return 1;
    }
    if (!(keys & 1))
        FUN_0049bd90()->FUN_005e4480(0, 0);
    return send(WM_RBUTTONUP, MAKELONG(x, y));
}

int Class_0073b8b0::LS_00642d30(int x, int y, int keys)
{
    if (field_64 & 0x1000000) {
        field_64 &= ~0x1800000;
        if (!(keys & 1))
            FUN_0049bd90()->FUN_005e4480(0, 0);
        return 1;
    }
    if (!(keys & 1))
        FUN_0049bd90()->FUN_005e4480(0, 0);
    return send(WM_MBUTTONUP, MAKELONG(x, y));
}

// Either pressed
int Class_0073b8b0::LS_00642d10(int x, int y, int keys)
{
    FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

// Enter is a double click on the line selected; the arrows go to the one
// before or after it, page up and page down to the first and the last. With
// several selected at a time, shift keeps those that are
int Class_0073b8b0::FUN_006348e0(int key, int keys)
{
    if (field_c8 < 0)
        return 0;
    int first = field_e0;
    if ((key & 0xffff00) == VK_RETURN << 8 && field_c8 >= first
        && field_c8 - first < field_cc.count()) {
        const RECT &place = field_cc.at(field_c8 - first)->field_20;
        return send(WM_LBUTTONDBLCLK, MAKELONG((place.right + place.left) / 2,
                                               (place.bottom + place.top) / 2));
    }
    key &= 0xff;
    int last = field_78.count() - 1;
    if (!(field_64 & 0x300000)) {
        int line = -1;
        if (key == VK_UP && field_c8 > 0)
            line = field_c8 - 1;
        else if (key == VK_DOWN && field_c8 < last)
            line = field_c8 + 1;
        else if (key == VK_PRIOR && field_c8 > 0)
            line = 0;
        else if (key == VK_NEXT && field_c8 < last)
            line = last;
        if (line != -1) {
            FUN_00634dc0(line);
            FUN_00635550(SELECTED, field_c8);
        }
    } else if ((field_64 & 0x300000) == 0x300000) {
        if (keys & 4) {
            if (key == VK_UP && field_c8 > 0) {
                field_c8--;
                FUN_00634ec0(field_c8, marked(field_c8) == 0);
            } else if (key == VK_DOWN && field_c8 < last) {
                // By the line before it, not the one after
                int select = marked(field_c8 - 1) == 0;
                field_c8++;
                FUN_00634ec0(field_c8, select);
            }
        } else if (key == VK_UP && field_c8 > 0) {
            FUN_00634ec0(field_c8, 0);
            FUN_00634ec0(--field_c8, 1);
        } else if (key == VK_DOWN && field_c8 < last) {
            FUN_00634ec0(field_c8, 0);
            FUN_00634ec0(++field_c8, 1);
        } else if (key == VK_PRIOR && field_c8 > 0) {
            FUN_00634ec0(field_c8, 0);
            FUN_00634ec0(field_c8 = 0, 1);
        } else if (key == VK_NEXT && field_c8 < last) {
            FUN_00634ec0(field_c8, 0);
            FUN_00634ec0(field_c8 = field_78.count() - 1, 1);
        }
        FUN_00633b60(field_c8);
    }
    if (field_e0 != first)
        FUN_00635550(WM_VSCROLL, field_e0);
    return 1;
}

// The lines from one on shown, unless they all fit. When none are left below
// them, the last one's shown instead
int Class_0073b8b0::FUN_00634ca0(int line, int last)
{
    int room = 0;
    if (line == field_e0 || line >= field_78.count())
        return 0;
    Class_0073c898 *look = field_cc.count() ? field_cc.at(0)->field_1c
                                : DAT_00a3d2ec[field_1c->found_values_freed(0, 2)[3]];
    RECT client = FUN_006676d0();
    int lines = LS_006401e0(&room);
    if (field_78.count() == lines && room <= height(client))
        return 0;
    int before = field_e0;
    field_e0 = line;
    if (line + lines < field_78.count() || line < before)
        FUN_00633cb0(&client, look);
    else
        FUN_00633b60(field_78.count() - 1);
    if (field_e0 != before)
        FUN_00635550(WM_VSCROLL, field_e0);
    return 1;
}
