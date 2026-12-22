// The selection's panel (src/pages.h, Class_00733ce4) laid out: its controls
// made (0x4d3b80; Lost Souls' 0x4d46b0)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"

extern "C" Class_0073d150 *DAT_00781414;    // the object it shows, held
extern "C" unsigned DAT_00752078;       // which panels are shown and where, by bit; bit 16:
                                        // the narrow ones
extern "C" int DAT_00746578;            // the commands' tips are shown
extern "C" float DAT_00a3d2e0;          // the interface's scale
extern "C" const char DAT_00759e7c[];   // an empty text
extern "C" const WCHAR LSDAT_0077ae2c[];    // and one of UTF-16
extern "C" void __stdcall FUN_004d53e0(const RECT *all, int width, int height, int index,
                                       int upright, RECT *place);

STATIC_TEXT(DAT_007813f8, FUN_004d53b0)
extern "C" BYTE DAT_007813fc;

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

static __forceinline Class_0073b5e8 *new_bar()
{
    Class_0073b5e8 *bar = (Class_0073b5e8 *)FUN_006f32e0(sizeof *bar);
    return bar ? bar->FUN_00630960() : 0;
}

static __forceinline Class_0073b8b0 *new_list()
{
    Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_006f32e0(sizeof *list);
    return list ? list->FUN_006321b0() : 0;
}

static __forceinline Class_0073bd58 *new_picture()
{
    Class_0073bd58 *picture = (Class_0073bd58 *)FUN_006f32e0(sizeof *picture);
    return picture ? picture->FUN_0062e270() : 0;
}

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// As many buttons as there's room for in a length, one after another with
// what's between them (gap, below 0) and their frame; and the length they take
#define FIT(count, each, start, end, arrow, frame, whole)                      \
    count = (gap / 2 - (arrow) - (start) + (end) + -2 * (frame)) / (each);     \
    int more = (end) - (each) * count - (arrow) - (start) + -2 * (frame) > (whole) / 2;

#define LENGTH(count, each, start, arrow, frame)                               \
    ((each) * count + (frame) * 2 - gap / 2 + (arrow) + (start))

void Class_00733ce4::FUN_004d3b80()
{
    RECT all = { 0, 0, 0, 0 };
    RECT r = { 0, 0, 0, 0 };
    RECT picture = { 0, 0, 0, 0 };
    RECT inside = { 0, 0, 0, 0 };
    int i;
    field_10c = 0;
    field_110 = 0;
    field_114 = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    field_124 = 0;
    field_128 = 0;
    field_12c = 0;
    field_130 = 0;
    if (field_134.field_8 > 0)
        field_134.field_8 = 0;
    field_188.clear();
    CLOSE_TIPS_CALLED(field_14c)
    close_tip_called(field_dc);
    empty_text(field_a0);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    field_160.clear();
    field_174.empty();
    clear(DAT_00781414, 0);
    field_1f0 = 0;
    field_cc = 0;
    field_c4 = 0;
    field_c8 = 0;
    tabs()->FUN_00667850(&all);
    if (all.right - all.left > all.bottom - all.top)
        field_19c = 1;
    else
        field_19c = 0;

    // The arrows' size, in whole pieces of their looks
    int frame_x = magnitude(DAT_00a3d2ec[7]->field_8) / 2;
    int frame_y = magnitude(DAT_00a3d2ec[7]->field_c) / 2;
    int arrow_x, arrow_y;
    if (field_19c) {
        Class_0073c898 *look = DAT_00a3d2ec[42];
        arrow_x = look->field_8;
        int edges = magnitude(look->field_c);
        const RECT &piece = look->freed_piece(0, 0);
        int step = piece.bottom - piece.top;
        arrow_y = ((all.bottom - frame_y * 2 - all.top) / 2 - edges) / step * step + edges;
    } else {
        Class_0073c898 *look = DAT_00a3d2ec[44];
        arrow_y = look->field_c;
        int edges = magnitude(look->field_8);
        const RECT &piece = look->freed_piece(0, 0);
        int step = piece.right - piece.left;
        arrow_x = ((all.right - frame_x * 2 - all.left) / 2 - edges) / step * step + edges;
    }

    // A command's button's
    FORMAT(DAT_007813f8, DAT_007813fc, 1, FUN_004d53b0, "translateInterfaceButtonWidth")
    field_108 = FUN_00665980(DAT_007813f8.field_0->field_c, 0, DAT_00a3d2ec[3]->found_font_called(0), -1, 0).cx;
    if (!field_19c) {
        int most = -frame_x * 2 - -scaled(-4.0f) * 2 / 2 - all.left + all.right;
        if (field_108 > most)
            field_108 = most;
    }
    int button_y = DAT_00a3d2ec[3]->field_c;

    // The picture: a square
    picture.left = all.left;
    picture.top = all.top;
    if (field_19c) {
        picture.bottom = all.bottom;
        picture.right = all.bottom - all.top + all.left;
    } else {
        picture.right = all.right;
        picture.bottom = all.right - all.left + all.top;
    }

    // The orders' list and its four buttons
    int order_x, order_y, list_x, list_y, least_x, least_y;
    if (DAT_00746574) {
        order_x = DAT_00a3d2ec[37]->field_8;
        order_y = DAT_00a3d2ec[37]->field_c;
        if (field_19c) {
            list_y = all.bottom - all.top;
            if (DAT_00752078 & 0x10000) {
                list_x = list_y * 4 / 3;
                least_x = list_y * 5 / 4;
            } else {
                list_x = list_y * 4 / 3;
                least_x = list_x;
            }
            int gap = -(scaled(4.0f) / 2);
            list_x += order_x - gap;
            least_x += order_x - gap;
            least_y = list_y;
        } else {
            list_x = all.right - all.left;
            if (DAT_00752078 & 0x10000) {
                list_y = list_x * 2 / 3;
                least_y = list_x / 2;
            } else {
                list_y = list_x * 4 / 5;
                least_y = list_x * 3 / 4;
            }
            int gap = -(scaled(4.0f) / 2);
            list_y += order_y - gap;
            least_y += order_y - gap;
            least_x = list_x;
        }
    } else {
        order_x = 0;
        order_y = 0;
        list_x = 0;
        list_y = 0;
        least_y = 0;
        least_x = 0;
    }

    // The commands' room, with the list and without
    RECT some, whole;
    int gap = scaled(-4.0f);
    int count;
    if (field_19c) {
        some.left = picture.right - gap;
        some.bottom = all.bottom;
        some.right = all.right - list_x;
        some.top = all.top;
        if (DAT_00746574) {
            int each = field_108 - gap / 2;
            FIT(count, each, some.left, some.right, arrow_x, frame_x, field_108)
            if (more && -(scaled(4.0f) / 2) - (count + 1) * each - frame_x * 2 - arrow_x - some.left
                    + all.right >= least_x)
                count++;
            if (count <= 0)
                count = 1;
            some.right = LENGTH(count, each, some.left, arrow_x, frame_x);
        }
        whole.bottom = all.bottom;
        whole.left = picture.right - gap;
        int room;
        if (DAT_00752078 & 0x10000)
            room = (all.right - all.bottom - all.left + all.top) * 3 / 5;
        else
            room = (all.right - all.bottom - all.left + all.top) / 2;
        room += whole.left;
        whole.top = all.top;
        int each = field_108 - gap / 2;
        FIT(count, each, whole.left, room, arrow_x, frame_x, field_108)
        if (more)
            count++;
        if (count <= 0)
            count = 1;
        whole.right = LENGTH(count, each, whole.left, arrow_x, frame_x);
    } else {
        some.right = all.right;
        some.left = all.left;
        some.top = picture.bottom - gap;
        some.bottom = all.bottom - list_y;
        if (DAT_00746574) {
            int each = button_y - gap / 2;
            FIT(count, each, some.top, some.bottom, arrow_y, frame_y, button_y)
            if (more && -(scaled(4.0f) / 2) - (count + 1) * each - frame_y * 2 - some.top - arrow_y
                    + all.bottom >= least_y)
                count++;
            if (count <= 0)
                count = 1;
            some.bottom = LENGTH(count, each, some.top, arrow_y, frame_y);
        }
        whole.top = picture.bottom - gap;
        whole.right = all.right;
        whole.left = all.left;
        int room;
        if (DAT_00752078 & 0x10000)
            room = (all.bottom - all.right - all.top + all.left) / 2;
        else
            room = (all.bottom - all.right - all.top + all.left) * 3 / 5;
        room += whole.top;
        int each = button_y - gap / 2;
        FIT(count, each, whole.top, room, arrow_y, frame_y, button_y)
        if (more)
            count++;
        if (count <= 0)
            count = 1;
        whole.bottom = LENGTH(count, each, whole.top, arrow_y, frame_y);
    }

    // The picture, its text and its number
    field_94 = new_picture();
    field_94->FUN_0062e490(0x80000000, &picture, this, 0x6000, 0);
    field_94->FUN_0062ed00(DAT_00733cb4, 0.0f, 0.0f);
    field_94->FUN_00667850(&inside);
    SIZE size = LS_00678500(" ", 0, DAT_00a3d2ec[52]->found_font_first(0), -1, 0);
    field_98 = new_label();
    int margin = scaled(-2.0f);
    r.left = inside.left - margin;
    r.right = inside.right - scaled(2.0f);
    r.top = inside.top - margin;
    r.bottom = r.top + size.cy * 3;
    field_98->LS_00638770(DAT_00759e7c, 0x8000000c, &r, field_94->field_84, 0x6001, DAT_00a3d2ec[52]);
    field_c0 = r.right - r.left;
    field_a4 = new_label();
    int edge = scaled(2.0f);
    r.right = inside.right - edge;
    margin = -scaled(-2.0f);
    r.bottom = inside.bottom - edge;
    r.left = r.right - (inside.right - margin * 2 - inside.left) / 3;
    r.top = r.bottom - size.cy;
    ((Class_0073b310 *)field_a4)->LS_00638770(DAT_00759e7c, 0x80000002, &r, field_94->field_84, 0x6002,
                                               DAT_00a3d2ec[52]);

    // Its bars: two for the hit points, one for the shield
    if (DAT_00746588 && DAT_00a3d2ec[69]) {
        field_c4 = new_bar();
        margin = scaled(-2.0f);
        r.left = inside.left - margin;
        if (!DAT_00781450)
            r.top = inside.bottom - DAT_00a3d2ec[69]->field_c + margin;
        else
            r.top = inside.top - margin;
        r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
        r.bottom = DAT_00a3d2ec[69]->field_c + r.top;
        field_c4->FUN_00630a10(0x80800000, &r, field_94->field_84, 0x6003, DAT_00a3d2ec[69]);
        field_c4->FUN_00630c60(0, 100);
        field_c8 = new_bar();
        margin = scaled(-2.0f);
        r.left = inside.left - margin;
        if (!DAT_00781450)
            r.top = inside.bottom - DAT_00a3d2ec[69]->field_c + margin;
        else if (!DAT_0074658c)
            r.top = inside.top - margin;
        else
            r.top = DAT_00a3d2ec[68]->field_c + margin * -2 + inside.top;
        r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
        r.bottom = DAT_00a3d2ec[69]->field_c + r.top;
        field_c8->FUN_00630a10(0x80800000, &r, field_94->field_84, 0x6003, DAT_00a3d2ec[69]);
        field_c8->FUN_00630c60(0, 100);
    }
    if (DAT_0074658c && DAT_00a3d2ec[68] && (!DAT_00746588 || DAT_00a3d2ec[69])) {
        field_cc = new_bar();
        margin = scaled(-2.0f);
        r.left = inside.left - margin;
        if (!DAT_00781450) {
            int below = DAT_00746588 ? DAT_00a3d2ec[69]->field_c - margin : 0;
            r.top = inside.bottom - DAT_00a3d2ec[68]->field_c - below + margin;
        } else
            r.top = inside.top - margin;
        r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
        r.bottom = DAT_00a3d2ec[68]->field_c + r.top;
        field_cc->FUN_00630a10(0x80800000, &r, field_94->field_84, 0x6005, DAT_00a3d2ec[68]);
        field_cc->FUN_00630c60(0, 100);
    }

    // The six texts in its place, a line each
    int left = inside.bottom - size.cy * 6 - inside.top;
    int step = left / 5;
    if (left < 0 && step == 0)
        step = -1;
    step += size.cy;
    for (i = 0; i < 6; i++) {
        field_a8[i] = new_label();
        r.left = inside.left - scaled(-2.0f);
        r.right = inside.right - scaled(2.0f);
        r.top = inside.top + step * i;
        r.bottom = r.top + size.cy;
        ((Class_0073b310 *)field_a8[i])->LS_00638770(DAT_00759e7c, 0x8000000c, &r, field_94->field_84,
                                                      i + 0x6100, DAT_00a3d2ec[52]);
    }

    // The lists of what's selected and of the orders
    field_10c = new_list();
    field_10c->FUN_006323a0(0x80000400, &picture, this, 0x6006, 0);
    if (DAT_00746574) {
        RECT list;
        int width, height;
        if (!field_19c) {
            list.left = all.left;
            list.right = all.right;
            gap = scaled(-4.0f);
            list.top = some.bottom - gap;
            width = all.right - all.left;
            height = gap / 2 - list.top - order_y + all.bottom;
        } else {
            gap = scaled(-4.0f);
            list.right = all.right;
            list.left = some.right - gap;
            list.top = all.top;
            height = all.bottom - all.top;
            width = gap / 2 - order_x - list.left + all.right;
        }
        list.bottom = all.bottom;
        field_110 = new_list();
        if (!field_19c) {
            r.left = list.left;
            r.top = list.bottom - height;
        } else {
            r.left = list.right - width;
            r.top = list.top;
        }
        r.bottom = list.bottom;
        r.right = list.right;
        field_110->FUN_006323a0(0x80000400, &r, this, 0x6007, 0);
        RECT buttons = { 0, 0, 0, 0 };
        field_110->FUN_00667850(&buttons);
        if (!field_19c) {
            buttons.bottom = scaled(-4.0f) / 2 - height + list.bottom;
            buttons.top = buttons.bottom - order_y;
        } else {
            buttons.right = scaled(-4.0f) / 2 + list.right - width;
            buttons.left = buttons.right - order_x;
        }
        field_114 = new_button();
        FUN_004d53e0(&buttons, order_x, order_y, 0, field_19c, &r);
        field_114->FUN_0062c660(DAT_00759e7c, 0x80001003, &r, this, 0x6008, DAT_00a3d2ec[37]);
        if (DAT_00767a68->field_28c == 1)
            field_114->FUN_0062d470(1);
        field_118 = new_button();
        FUN_004d53e0(&buttons, order_x, order_y, 1, field_19c, &r);
        field_118->FUN_0062c660(DAT_00759e7c, 0x80001003, &r, this, 0x6009, DAT_00a3d2ec[39]);
        if (DAT_00767a68->field_28c == 2)
            field_118->FUN_0062d470(1);
        field_11c = new_button();
        FUN_004d53e0(&buttons, order_x, order_y, 2, field_19c, &r);
        field_11c->FUN_0062c660(DAT_00759e7c, 0x80000000, &r, this, 0x600a, DAT_00a3d2ec[40]);
        field_120 = new_button();
        FUN_004d53e0(&buttons, order_x, order_y, 3, field_19c, &r);
        field_120->FUN_0062c660(DAT_00759e7c, 0x80000000, &r, this, 0x600b, DAT_00a3d2ec[53]);
    } else {
        field_110 = 0;
        field_114 = 0;
        field_118 = 0;
        field_11c = 0;
        field_120 = 0;
    }

    // The rooms kept, with their frames and the arrows
    if (!field_19c) {
        field_204.left = all.left;
        field_204.right = all.right;
        field_204.top = whole.bottom - scaled(-4.0f);
        field_204.bottom = all.bottom;
    } else {
        field_204.left = whole.right - scaled(-4.0f);
        field_204.right = all.right;
        field_204.top = all.top;
        field_204.bottom = all.bottom;
    }
    field_214 = field_204.left - all.left;
    field_218 = field_204.top - all.top;
    field_1a0 = some;
    field_1b0 = whole;
    Class_0073b264 *button = new_button();
    field_12c = button;
    button->LS_00639810(LSDAT_0077ae2c, 0x80000007, &field_1a0, this, 0x600e, DAT_00a3d2ec[7]);
    field_12c->FUN_00667850(&field_1a0);
    field_1c0 = field_1a0.left - all.left;
    field_1c4 = field_1a0.top - all.top;
    button = new_button();
    field_130 = button;
    button->LS_00639810(LSDAT_0077ae2c, 0x80000007, &field_1b0, this, 0x600e, DAT_00a3d2ec[7]);
    field_130->FUN_00667850(&field_1b0);
    Class_0073c898 *look;
    if (!field_19c) {
        look = DAT_00a3d2ec[44];
        r.left = (field_1a0.right - field_1a0.left) / 2 + field_1a0.left;
        r.right = arrow_x + r.left;
        r.bottom = field_1a0.bottom;
        r.top = r.bottom - arrow_y;
    } else {
        look = DAT_00a3d2ec[42];
        r.right = field_1a0.right;
        r.left = r.right - arrow_x;
        r.top = (field_1a0.bottom - field_1a0.top) / 2 + field_1a0.top;
        r.bottom = r.top + arrow_y;
    }
    field_124 = new_button();
    field_124->FUN_0062c660(DAT_00759e7c, 0x80000000, &r, this, 0x600c, look);
    if (!field_19c) {
        look = DAT_00a3d2ec[43];
        r.right = (field_1a0.right - field_1a0.left) / 2 + field_1a0.left;
        r.left = r.right - arrow_x;
        r.bottom = field_1a0.bottom;
        r.top = r.bottom - arrow_y;
    } else {
        look = DAT_00a3d2ec[41];
        r.right = field_1a0.right;
        r.left = r.right - arrow_x;
        r.bottom = (field_1a0.bottom - field_1a0.top) / 2 + field_1a0.top;
        r.top = r.bottom - arrow_y;
    }
    field_128 = new_button();
    field_128->FUN_0062c660(DAT_00759e7c, 0x80000000, &r, this, 0x600d, look);
    if (!field_19c) {
        field_1a0.bottom -= arrow_y;
        field_1b0.bottom -= arrow_y;
        field_1cc = whole.left - some.left;
        field_1d0 = whole.bottom - some.bottom;
    } else {
        field_1a0.right -= arrow_x;
        field_1b0.right -= arrow_x;
        field_1cc = whole.right - some.right;
        field_1d0 = whole.top - some.top;
    }
    field_1c8 = 0;
    field_1ec = DAT_00746574;
    field_148 = DAT_00746578;
    field_9c = DAT_00781450;
    field_1d4 = DAT_0078144c;
    field_104 = DAT_0074657c;
    field_d0 = DAT_00746588;
    field_d4 = DAT_0074658c;
    field_1d8 = 0;
    field_1f0 = DAT_00767a68->FUN_0048de70();
    FUN_004e3fa0();
    FUN_004d5490(0);
}
