// The game's screen made and laid out: the bar, the map, the two panels, the
// lines between the views and the views themselves (src/views.h). The
// console's GameInterface.* commands come here. 0x64e820 to 0x654860.
//
// DAT_00752078's low bits say how it's laid out: 0 and 1 the side the map
// and the first panel take (0 the top, 1 the bottom, 2 the left, 3 the
// right); 2 whether the other panel takes the left or the top, not the
// right or the bottom; 3 whether the bar is below.
#include <math.h>
#include <windows.h>
#include "views.h"
#include "view.h"
#include "game.h"
#include "pages.h"
#include "dialog.h"
#include "messages.h"
#include "names.h"
#include "stream.h"

extern "C" int DAT_00745420;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_009dcd60;            // 1 below state 4
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 for the main menu, 5 for none
extern "C" float DAT_00a3d2e0;          // the interface's scale, across
extern "C" float DAT_00a3d2dc;          // and down
extern "C" RECT DAT_00a3d240;           // the current view's right top corner, where 0x66c290 draws
extern "C" int DAT_00a3d1e4;            // what the main menu's question was closed with, -1 for
extern "C" int DAT_00a3d1e8;            // nothing; and the game's
extern "C" int LSDAT_0077104c;          // interface.WideVertPanel: a fifth column in the panel

extern "C" Class_0073b1bc *DAT_00a3d208;    // the main menu's page, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d20c;    // a window of its own, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d210;    // the line between the second and the third view
extern "C" Class_0073b1bc *DAT_00a3d214;    // and the one between those and the first
extern "C" Class_0073b1bc *DAT_00a3d224;    // the messages'
extern "C" Class_0073b1bc *DAT_00a3d228;    // the dialog on the main menu's page, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d250;    // the map's
extern "C" Class_0073b1bc *DAT_00a3d254;    // the bar
extern "C" Class_007343b0 *DAT_00a3d258;    // the panel of what the buildings do
extern "C" Class_0073b1bc *DAT_00a3d25c;    // the panel of what's selected
extern "C" Class_0073ae70 *DAT_00a3d1bc;    // the cursors' texture
extern "C" HANDLE DAT_00a3d1c0;
extern "C" Type_006fe590 DAT_00a3d1e0;  // the last message
static Class_0073b1bc *const DAT_0073c734 = 0;  // the null one

extern "C" int __stdcall FUN_00654da0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_004f28d0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006561a0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" void __stdcall FUN_00668b20(Class_0073b1bc *window, Class_0073b1bc *above);
extern "C" void __stdcall FUN_00668cd0(Class_0073c8d0 *window, Class_0073c8d0 *other);
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told a view's shown or not
extern "C" int __stdcall FUN_005fba90(int view);                // the current one
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);   // its place told
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_0066c290(int first, int level);
extern "C" int __stdcall FUN_0056ace0(Class_0073a940 *level);   // the map is of this level
extern "C" int FUN_00569c90();                                  // drawn anew
extern "C" int __stdcall FUN_005729d0();                        // the levels there are, a bit each
extern "C" void FUN_006545c0();
extern "C" int __stdcall FUN_00653370(int across, int first);
extern "C" int __stdcall FUN_006534d0(int first);
extern "C" int FUN_00653c40();
extern "C" void __stdcall FUN_00653ea0(int view);
extern "C" int FUN_006517c0();
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" Class_0073a940 *DAT_009d08c4;    // the map's level
extern "C" int FUN_00667cc0();
extern "C" int FUN_00667d00();

// A view's level
static __forceinline Class_0073a940 *view_level(Class_0073c828 *view)
{
    return DAT_00767aac[DAT_009dc7e0.field_4[view->FUN_004030c0(-1)->field_8].field_88];
}

static __forceinline int upright()      // whether the panel is at the top or the bottom
{
    return (DAT_00752078.bits & 3) == 0 || (DAT_00752078.bits & 3) == 1;
}

static __forceinline int map_size()
{
    return DAT_00a3d2e0 >= 2.0f ? 256 : 128;
}

static __forceinline int width(const RECT &rect) { return rect.right - rect.left; }
static __forceinline int height(const RECT &rect) { return rect.bottom - rect.top; }

// Of a rectangle returned
static __forceinline const RECT *address_of(const RECT &rect) { return &rect; }

template <class T>
static __forceinline void take(T *&slot, T *window)
{
    T *old = slot;
    slot = window;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
}

static __forceinline Class_0073b1bc *new_window(unsigned style, const RECT *rect,
                                                Class_0073c898 *look)
{
    Class_0073b1bc *made = (Class_0073b1bc *)FUN_006f32e0(sizeof *made);
    return made ? made->FUN_00626e10(style, rect, look) : 0;
}

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

static __forceinline Class_0073bcb0 *new_line()
{
    Class_0073bcb0 *line = (Class_0073bcb0 *)FUN_006f32e0(sizeof *line);
    return line ? line->FUN_0062bdb0() : 0;
}

// A piece of a look's first state
static __forceinline const RECT &let_go_piece(Class_0073c898 *look, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    const RECT &piece = found.field_0->field_10[index];
    found.let_go();
    return piece;
}

// The map's window: a square, as large as the panel's width needs; how it
// slides goes to the last three
extern "C" RECT __stdcall FUN_00652e20(int shown, int *upright_slide, int *to, int *from)
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    int across = map_size() - DAT_00a3d2ec[35]->field_8;
    int down = map_size() - DAT_00a3d2ec[35]->field_c;
    int panel = FUN_00653370(!upright(), 1);
    if (upright() && down < panel)
        down = panel;
    if (!upright() && across < panel)
        across = panel;
    int size = across < down ? down : across;
    switch (DAT_00752078.bits & 3) {
    case 0:
        rect.bottom = rect.top + size;
        break;
    case 1:
        rect.top = rect.bottom - size;
        break;
    case 2:
        rect.right = rect.left + size;
        break;
    case 3:
        rect.left = rect.right - size;
        break;
    }
    if (upright()) {
        *upright_slide = 0;
        if (DAT_00752078.bits & 4) {
            *to = rect.right - size;
            *from = rect.right;
        } else {
            *to = rect.left;
            *from = rect.left - size;
        }
        rect.left = shown ? *to : *from;
        rect.right = rect.left + size;
    } else {
        *upright_slide = 1;
        if (DAT_00752078.bits & 4) {
            *to = rect.bottom - size;
            *from = rect.bottom;
        } else {
            *to = rect.top;
            *from = rect.top - size;
        }
        rect.top = shown ? *to : *from;
        rect.bottom = rect.top + size;
    }
    return rect;
}

// The first panel's, beside the map if by_map
extern "C" RECT __stdcall FUN_00653000(int shown, int by_map, int *upright_slide, int *to, int *from)
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    int size = FUN_00653370(!upright(), 1);
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    switch (DAT_00752078.bits & 3) {
    case 0:
        rect.bottom = rect.top + size;
        *from = rect.top - size;
        break;
    case 1:
        rect.top = rect.bottom - size;
        *from = rect.bottom;
        break;
    case 2:
        rect.right = rect.left + size;
        *from = rect.left - size;
        break;
    case 3:
        rect.left = rect.right - size;
        *from = rect.right;
        break;
    }
    if (upright()) {
        *upright_slide = 1;
        if (by_map) {
            if (DAT_00752078.bits & 4)
                rect.right -= width(DAT_00a3d250->field_20);
            else
                rect.left += width(DAT_00a3d250->field_20);
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
    } else {
        *upright_slide = 0;
        if (by_map) {
            if (DAT_00752078.bits & 4)
                rect.bottom -= height(DAT_00a3d250->field_20);
            else
                rect.top += height(DAT_00a3d250->field_20);
        }
        *to = rect.left;
        if (!shown)
            OffsetRect(&rect, *from - rect.left, 0);
    }
    return rect;
}

// And the other's, beside the first if by_panel
extern "C" RECT __stdcall FUN_006531b0(int shown, int by_panel, int *upright_slide, int *to,
                                       int *from)
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    int size = FUN_00653370(upright(), 0);
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    if (upright()) {
        *upright_slide = 0;
        if (DAT_00752078.bits & 4) {
            rect.right = rect.left + size;
            *from = rect.left - size;
        } else {
            rect.left = rect.right - size;
            *from = rect.right;
        }
        *to = rect.left;
        if (!shown)
            OffsetRect(&rect, *from - rect.left, 0);
        if (by_panel) {
            if ((DAT_00752078.bits & 3) == 0)
                rect.top += height(DAT_00a3d25c->field_20);
            else
                rect.bottom -= height(DAT_00a3d25c->field_20);
        }
    } else {
        *upright_slide = 1;
        if (DAT_00752078.bits & 4) {
            rect.bottom = rect.top + size;
            *from = rect.top - size;
        } else {
            rect.top = rect.bottom - size;
            *from = rect.bottom;
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
        if (by_panel) {
            if ((DAT_00752078.bits & 3) == 2)
                rect.left += width(DAT_00a3d25c->field_20);
            else
                rect.right -= width(DAT_00a3d25c->field_20);
        }
    }
    return rect;
}

// How wide a panel is, or how tall without upright: what 80 units leave
// when its frames and its tabs are taken off
extern "C" int __stdcall FUN_00653370(int across, int first)
{
    Class_0073c898 **looks = DAT_00a3d2ec;
    Class_0073c898 *window = looks[35];
    if (across) {
        Class_0073c898 *button = looks[21];
        int room = (int)(DAT_00a3d2e0 * 80.0f) - button->field_8 - looks[8]->field_8
                   - window->field_8;
        int least = FUN_006534d0(first);
        return room < least ? least : room;
    }
    Class_0073c898 *tabs = looks[8];
    int frame = window->field_c;
    int tab = tabs->field_c;
    const int *parts = tabs->held_values(0, 2);
    Class_0073c898 *page = DAT_00a3d2ec[*parts];
    int inside = page->field_c;
    const RECT &piece = let_go_piece(page, 2);
    Class_0073c898 *button = DAT_00a3d2ec[21];
    return (int)(DAT_00a3d2dc * 80.0f) - button->field_c - piece.bottom + piece.top - tab - frame
           + inside;
}

// What the panel's columns of texts take: four, or five
extern "C" int __stdcall FUN_006534d0(int first)
{
    const int *parts = DAT_00a3d2ec[8]->held_values(0, 2);
    Class_0073c898 *look = DAT_00a3d2ec[*parts];
    SIZE size = LS_00678500(L"W", 0, look->found_font_first(0), -1, 0);
    const RECT &left = look->freed_piece(0, 3);
    const RECT &right = look->freed_piece(0, 4);
    int columns = 4;
    if (LSDAT_0077104c && first)
        columns = 5;
    return columns * (size.cx + right.right - right.left + left.right - left.left)
           - DAT_00a3d2ec[21]->field_8 - DAT_00a3d2ec[8]->field_8 - look->field_8;
}

// The lines between the views put in the middle of what the panels leave,
// and their buttons where they meet
extern "C" void FUN_006536a0()
{
    if (!DAT_00a3d214 || !DAT_00a3d210)
        return;
    RECT room;
    room.left = 0;
    room.top = 0;
    room.right = DAT_00a3d238;
    room.bottom = DAT_00a3d23c;
    int up = upright();
    if (DAT_00752078.bits & 8)
        room.bottom -= height(DAT_00a3d254->field_20);
    else
        room.top += height(DAT_00a3d254->field_20);
    switch (DAT_00752078.bits & 3) {
    case 0:
        room.top = DAT_00a3d25c->field_20.bottom;
        break;
    case 1:
        room.bottom = DAT_00a3d25c->field_20.top;
        break;
    case 2:
        room.left = DAT_00a3d25c->field_20.right;
        break;
    case 3:
        room.right = DAT_00a3d25c->field_20.left;
        break;
    }
    RECT first;                         // the first line, and the other
    RECT second;
    if (up) {
        int middle = (room.bottom + room.top) / 2;
        first.top = middle - height(DAT_00a3d214->field_20) / 2;
        second.top = middle - height(DAT_00a3d210->field_20) / 2;
        second.bottom = height(DAT_00a3d210->field_20) + second.top;
        first.bottom = first.top - room.top + second.top;
        if (DAT_00752078.bits & 4) {
            room.left = DAT_00a3d258->field_20.right;
            first.left = (room.right - room.left) / 3 - width(DAT_00a3d214->field_20) / 2 + room.left;
            second.left = first.left - width(DAT_00a3d210->field_20);
            second.right = second.left - room.left + first.left;
        } else {
            second.right = DAT_00a3d258->field_20.left;
            first.left = (second.right - room.left) * 2 / 3 - width(DAT_00a3d214->field_20) / 2
                         + room.left;
            second.left = width(DAT_00a3d214->field_20) + first.left;
        }
        first.right = width(DAT_00a3d214->field_20) + first.left;
    } else {
        int middle = (room.left + room.right) / 2;
        first.left = middle - width(DAT_00a3d214->field_20) / 2;
        second.left = middle - width(DAT_00a3d210->field_20) / 2;
        second.right = width(DAT_00a3d210->field_20) + second.left;
        first.right = second.left - room.left + first.left;
        if (DAT_00752078.bits & 4) {
            room.top = DAT_00a3d258->field_20.bottom;
            first.top = (room.bottom - room.top) / 3 - height(DAT_00a3d214->field_20) / 2 + room.top;
            second.top = first.top - height(DAT_00a3d210->field_20);
            second.bottom = first.top - room.top + second.top;
        } else {
            second.bottom = DAT_00a3d258->field_20.top;
            first.top = (second.bottom - room.top) * 2 / 3 - height(DAT_00a3d214->field_20) / 2
                        + room.top;
            second.top = height(DAT_00a3d214->field_20) + first.top;
        }
        first.bottom = height(DAT_00a3d214->field_20) + first.top;
    }
    DAT_00a3d214->FUN_00629d30(first.left, first.top, -1);
    DAT_00a3d210->FUN_00629d30(second.left, second.top, -1);

    // The second line's button in its middle
    Class_0073c8d0 *button = DAT_00a3d210->FUN_0062a140(0x2108);
    RECT place = button->rect();
    button = DAT_00a3d210->FUN_0062a140(0x2108);
    button->FUN_00667b20(
        (second.right - place.right - second.left + place.left) / 2 - button->field_20.left
            + second.left,
        (second.bottom - second.top - place.bottom + place.top) / 2 - button->field_20.top
            + second.top);

    // The first's two on either side of the second
    button = DAT_00a3d214->FUN_0062a140(0x2109);
    place = button->rect();
    int x, y;
    if (up) {
        button = DAT_00a3d214->FUN_0062a140(0x2109);
        x = (first.right - place.right - first.left + place.left) / 2;
        button->FUN_00667b20(x - button->field_20.left + first.left,
                             second.top - (first.bottom - first.top - place.top + place.bottom) / 2
                                 - button->field_20.top);
        button = DAT_00a3d214->FUN_0062a140(0x210a);
        y = (first.bottom - first.top - place.bottom + place.top) / 2 - button->field_20.top
            + second.bottom;
        x = x - button->field_20.left + first.left;
    } else {
        button = DAT_00a3d214->FUN_0062a140(0x2109);
        y = (first.bottom - first.top - place.bottom + place.top) / 2;
        x = (first.right - place.right - first.left + place.left) / 2;
        button->FUN_00667b20(second.left - button->field_20.left - x,
                             first.top - button->field_20.top + y);
        button = DAT_00a3d214->FUN_0062a140(0x210a);
        y = first.top - button->field_20.top + y;
        x = x - button->field_20.left + second.left;
    }
    button->FUN_00667b20(x, y);
    DAT_00a3d214->FUN_0065f2c0();
    DAT_00a3d210->FUN_0065f2c0();
}

// The oldest message gone, and the others moved up
extern "C" void FUN_00653ba0()
{
    if (!DAT_00a3d1f0.field_8)
        return;
    if (DAT_00a3d1f0.field_4[0])
        DAT_00a3d1f0.field_4[0]->FUN_0062b190();
    DAT_00a3d1f0.remove_at_freed(0);
    for (int i = 0; i < DAT_00a3d1f0.field_8; i++) {
        Class_0073bcb0 *line = DAT_00a3d1f0.field_4[i];
        if (line)
            line->FUN_00667b20(0, line->field_20.top - line->field_20.bottom);
    }
}

static __forceinline void place_view(Class_0073c828 *view, const RECT &rect)
{
    *(RECT *)&view->field_8 = rect;
    FUN_005fb960(view->field_4, &view->field_8, -1);
}

// The views' places: the first alone, or with the two others by it
extern "C" int FUN_00653c40()
{
    if (!DAT_00a3d254 || !DAT_00a3d25c || !DAT_00a3d258 || !DAT_00a3d214 || !DAT_00a3d210)
        return 0;
    RECT first;
    first.left = 0;
    first.top = 0;
    first.right = DAT_00a3d238;
    first.bottom = DAT_00a3d23c;
    if (DAT_00752078.bits & 8)
        first.bottom = DAT_00a3d254->field_20.top;
    else
        first.top = DAT_00a3d254->field_20.bottom;
    switch (DAT_00752078.bits & 3) {
    case 0:
        if (first.top < DAT_00a3d25c->field_20.bottom)
            first.top = DAT_00a3d25c->field_20.bottom;
        break;
    case 1:
        if (first.bottom > DAT_00a3d25c->field_20.top)
            first.bottom = DAT_00a3d25c->field_20.top;
        break;
    case 2:
        if (first.left < DAT_00a3d25c->field_20.right)
            first.left = DAT_00a3d25c->field_20.right;
        break;
    case 3:
        if (first.right > DAT_00a3d25c->field_20.left)
            first.right = DAT_00a3d25c->field_20.left;
        break;
    }
    if (upright()) {
        if (DAT_00752078.bits & 4)
            first.left = DAT_00a3d258->field_20.right;
        else
            first.right = DAT_00a3d258->field_20.left;
    } else {
        if (DAT_00752078.bits & 4)
            first.top = DAT_00a3d258->field_20.bottom;
        else
            first.bottom = DAT_00a3d258->field_20.top;
    }
    RECT second = first;
    RECT third = first;
    if (DAT_00752078.bits & 0x80) {
        if (upright()) {
            if (DAT_00752078.bits & 4) {
                third.right = second.right = DAT_00a3d214->field_20.left;
                first.left = DAT_00a3d214->field_20.right;
            } else {
                third.left = second.left = DAT_00a3d214->field_20.right;
                first.right = DAT_00a3d214->field_20.left;
            }
            second.bottom = DAT_00a3d210->field_20.top;
            third.top = DAT_00a3d210->field_20.bottom;
        } else {
            if (DAT_00752078.bits & 4) {
                third.bottom = second.bottom = DAT_00a3d214->field_20.top;
                first.top = DAT_00a3d214->field_20.bottom;
            } else {
                third.top = second.top = DAT_00a3d214->field_20.bottom;
                first.bottom = DAT_00a3d214->field_20.top;
            }
            second.right = DAT_00a3d210->field_20.left;
            third.left = DAT_00a3d210->field_20.right;
        }
    }
    place_view(DAT_00a3d22c[0], first);
    place_view(DAT_00a3d22c[1], second);
    place_view(DAT_00a3d22c[2], third);
    FUN_00653ea0(DAT_009dc90c);
    return 1;
}

// The square in a view's corner, a sixth of its size, moved off the map
extern "C" void __stdcall FUN_00653ea0(int index)
{
    if (index < 0 || index >= 3)
        return;
    Class_0073c828 *view = DAT_00a3d22c[index];
    int size = (int)sqrt((double)((view->field_14 - view->field_c)
                                  * (view->field_10 - view->field_8))) / 6;
    DAT_00a3d240.top = view->field_c;
    DAT_00a3d240.left = view->field_10 - size;
    DAT_00a3d240.right = DAT_00a3d240.left + size;
    DAT_00a3d240.bottom = size + DAT_00a3d240.top;
    if (DAT_00752078.bits & 0x40) {
        RECT map = DAT_00a3d250->rect();
        POINT corner;
        corner.x = DAT_00a3d240.left;
        corner.y = DAT_00a3d240.top;
        POINT other;
        other.x = DAT_00a3d240.right;
        other.y = DAT_00a3d240.top;
        if (PtInRect(&map, corner) || PtInRect(&map, other)) {
            int tall = height(DAT_00a3d240);
            int wide = width(DAT_00a3d240);
            if (DAT_00745420 < 4) {
                switch (DAT_00752078.bits & 3) {
                case 0:
                    DAT_00a3d240.top = map.bottom;
                    DAT_00a3d240.bottom = map.bottom + tall;
                    break;
                case 1:
                    DAT_00a3d240.bottom = map.top;
                    DAT_00a3d240.top = map.top - tall;
                    break;
                case 2:
                    DAT_00a3d240.left = map.right;
                    DAT_00a3d240.right = map.right + wide;
                    break;
                case 3:
                    DAT_00a3d240.right = map.left;
                    DAT_00a3d240.left = map.left - wide;
                    break;
                }
            }
        }
    }
    Class_0073c828 *shown = view_by_index(index);
    FUN_0066c290(index == 0,
                 DAT_009dc7e0.field_4[shown->field_20[shown->field_1c]->field_8].field_88);
}

// The map's window, and the map in the middle of it
extern "C" int FUN_006515f0()
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    int upright_slide, to, from;
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    if (window) {
        Class_0073c898 *look = DAT_00a3d2ec[35];
        window = window->FUN_00626e10(
            (DAT_00752078.bits & 0x40) << 22 | 0x400001,
            address_of(FUN_00652e20(DAT_00752078.bits & 0x40, &upright_slide, &to, &from)), look);
    } else
        window = 0;
    take_called(DAT_00a3d250, window);
    DAT_00a3d250->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d250->FUN_00629420(FUN_00654da0, 0, 0, 0);
    const RECT &inside = DAT_00a3d250->FUN_006676d0();
    rect.left = inside.left + (inside.right - map_size() - inside.left) / 2;
    rect.right = map_size() + rect.left;
    rect.top = inside.top + (inside.bottom - map_size() - inside.top) / 2;
    rect.bottom = map_size() + rect.top;
    Class_0073c760 *map = (Class_0073c760 *)FUN_006f32e0(sizeof *map);
    if (map) {
        map->FUN_00630e60();
        map->field_78 = 0;
        set_vftable(map, &Class_0073c760::vftable);
    }
    map->FUN_0065a9a0(&rect, DAT_00a3d250);
    FUN_00668b20(DAT_00a3d250, DAT_00a3d210);
    return 1;
}

// The panel of what's selected, with its tabs
extern "C" int FUN_006517c0()
{
    if (DAT_00a3d25c)
        DAT_00a3d25c->FUN_006278e0(-1);
    int upright_slide, to, from;
    Class_007342f8 *panel = (Class_007342f8 *)FUN_006f32e0(sizeof *panel);
    if (panel) {
        Class_0073c898 *look = DAT_00a3d2ec[35];
        panel = panel->FUN_004f2400(
            (DAT_00752078.bits & 0x10) << 24 | 0x400001,
            address_of(FUN_00653000(DAT_00752078.bits & 0x10, DAT_00752078.bits & 0x10000, &upright_slide, &to,
                          &from)),
            look);
    } else
        panel = 0;
    take(DAT_00a3d25c, (Class_0073b1bc *)panel);
    DAT_00a3d25c->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d25c->FUN_00629420(FUN_00654da0, 0, 0, 0);
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof *tabs);
    tabs = tabs ? tabs->FUN_00639410() : 0;
    tabs->FUN_00639560(0x90000000, &DAT_00a3d25c->FUN_006676d0(), DAT_00a3d25c, 0x210d, 0);
    FUN_00668cd0(DAT_00a3d25c, DAT_00a3d254);
    return FUN_00654da0(DAT_00a3d25c, 0x110, 0, 1);
}

// The panel of what the buildings do
extern "C" int FUN_00651900()
{
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_006278e0(-1);
    Class_007343b0 *panel = (Class_007343b0 *)FUN_006f32e0(sizeof *panel);
    take(DAT_00a3d258, panel ? panel->FUN_004f26f0() : 0);
    int upright_slide, to, from;
    Class_0073c898 *look = DAT_00a3d2ec[35];
    DAT_00a3d258->FUN_00626f20((DAT_00752078.bits & 0x20) << 23 | 0x400001,
                               address_of(FUN_006531b0(DAT_00752078.bits & 0x20, DAT_00752078.bits & 0x20000,
                                             &upright_slide, &to, &from)),
                               look);
    DAT_00a3d258->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d258->FUN_00629420(FUN_004f28d0, 0, 0, 0);
    FUN_00668b20(DAT_00a3d258, DAT_00a3d210);
    return FUN_00654da0(DAT_00a3d258, 0x110, 0, 2);
}

// The lines between the views, with the buttons that swap two of them
extern "C" int FUN_00651a10()
{
    RECT between;
    between.left = 0;
    between.top = 0;
    between.right = DAT_00a3d238;
    between.bottom = DAT_00a3d23c;
    RECT line;
    RECT other;
    line.left = other.left = 0;
    line.top = other.top = 0;
    Class_0073c898 *look, *other_look, *swap, *across;
    Class_0073c898 *grip = DAT_00a3d2ec[34];
    if (upright()) {
        look = DAT_00a3d2ec[33];
        other_look = DAT_00a3d2ec[32];
        swap = DAT_00a3d2ec[30];
        across = DAT_00a3d2ec[31];
        line.right = look->field_8;
        line.bottom = DAT_00a3d23c;
        other.right = DAT_00a3d238 / 3;
        other.bottom = other_look->field_c;
    } else {
        look = DAT_00a3d2ec[32];
        other_look = DAT_00a3d2ec[33];
        swap = DAT_00a3d2ec[31];
        across = DAT_00a3d2ec[30];
        line.right = DAT_00a3d238;
        line.bottom = look->field_c;
        other.right = other_look->field_8;
        other.bottom = DAT_00a3d23c / 3;
    }
    take(DAT_00a3d214, new_window((DAT_00752078.bits & 0x80) << 21 | 0x400001, &line, look));
    DAT_00a3d214->FUN_00629420(FUN_00654da0, 0, 0, 0);
    take(DAT_00a3d210, new_window((DAT_00752078.bits & 0x80) << 21 | 0x400001, &other, other_look));
    DAT_00a3d210->FUN_00629420(FUN_00654da0, 0, 0, 0);
    line.left += (line.right - line.left - grip->field_8) / 2;
    line.right = grip->field_8 + line.left;
    line.top += (line.bottom - line.top - grip->field_c) / 2;
    line.bottom = grip->field_c + line.top;
    Class_0073bcb0 *image = new_line();
    image->LS_00638770(DAT_00759e7c, 0x90000001, &line, DAT_00a3d214, -1, grip);
    line.right = swap->field_8 + line.left;
    line.bottom = swap->field_c + line.top;
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &line, DAT_00a3d214, 0x2109, swap);
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &line, DAT_00a3d214, 0x210a, swap);
    other.right = across->field_8 + other.left;
    other.bottom = across->field_c + other.top;
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &between, DAT_00a3d210, 0x2108, across);
    return 1;
}
