// The selection's panel (src/pages.h, SelectionPage) laid out: its controls
// made (0x4d3b80; Lost Souls' 0x4d46b0)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"

extern "C" CountedObject *g_selected_object;  // the object it shows, held
extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit; bit 16:
                                        // the narrow ones
extern "C" int DAT_00746578;            // the commands' tips are shown
extern "C" float g_screen_scale;        // the interface's scale
extern "C" const char g_empty_text[];   // an empty text
extern "C" const WCHAR g_empty_wide_text[];  // and one of UTF-16
extern "C" void __stdcall FUN_004d53e0(const RECT *all, int width, int height, int index,
                                       int upright, RECT *place);

STATIC_TEXT(DAT_007813f8, FUN_004d53b0)
extern "C" BYTE DAT_007813fc;

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

static __forceinline ListControl *new_list()
{
    ListControl *list = (ListControl *)allocate_cleared(sizeof *list);
    return list ? list->construct() : 0;
}

static __forceinline MeshButton *new_picture()
{
    MeshButton *picture = (MeshButton *)allocate_cleared(sizeof *picture);
    return picture ? picture->construct() : 0;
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

// The arrows' size, in whole pieces of their looks
static __forceinline void measure_arrows(SelectionPage *page, const RECT &all, int frame_x,
                                         int frame_y, int &arrow_x, int &arrow_y)
{
    if (page->field_19c) {
        Look *look = g_looks[42];
        arrow_x = look->width;
        int edges = magnitude(look->height);
        const RECT &piece = look->freed_piece(0, 0);
        int step = piece.bottom - piece.top;
        arrow_y = ((all.bottom - frame_y * 2 - all.top) / 2 - edges) / step * step + edges;
    } else {
        Look *look = g_looks[44];
        arrow_y = look->height;
        int edges = magnitude(look->width);
        const RECT &piece = look->freed_piece(0, 0);
        int step = piece.right - piece.left;
        arrow_x = ((all.right - frame_x * 2 - all.left) / 2 - edges) / step * step + edges;
    }

    // A command's button's
    FORMAT(DAT_007813f8, DAT_007813fc, 1, FUN_004d53b0, "translateInterfaceButtonWidth")
    page->field_108 = measure_text(DAT_007813f8.buffer->text, 0, g_looks[3]->found_font_called(0),
        -1, 0).cx;
}

// The room of the orders' list with its four buttons, and the least it can do with
static __forceinline void measure_orders(SelectionPage *page, const RECT &all, int &order_x,
                                         int &order_y, int &list_x, int &list_y, int &least_x,
                                         int &least_y)
{
    order_x = g_looks[37]->width;
    order_y = g_looks[37]->height;
    if (page->field_19c) {
        list_y = all.bottom - all.top;
        if (g_panels_shown & 0x10000) {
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
        if (g_panels_shown & 0x10000) {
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
}

// The commands' room, with the list beside it (some) and without (whole): so wide
// that whole buttons go in
static __forceinline void measure_rooms_across(SelectionPage *page, const RECT &all,
                                               const RECT &picture, int frame_x, int arrow_x,
                                               int list_x, int least_x, RECT &some, RECT &whole,
                                               int gap)
{
    int count;
    some.left = picture.right - gap;
    some.bottom = all.bottom;
    some.right = all.right - list_x;
    some.top = all.top;
    if (DAT_00746574) {
        int each = page->field_108 - gap / 2;
        FIT(count, each, some.left, some.right, arrow_x, frame_x, page->field_108)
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
    if (g_panels_shown & 0x10000)
        room = (all.right - all.bottom - all.left + all.top) * 3 / 5;
    else
        room = (all.right - all.bottom - all.left + all.top) / 2;
    room += whole.left;
    whole.top = all.top;
    int each = page->field_108 - gap / 2;
    FIT(count, each, whole.left, room, arrow_x, frame_x, page->field_108)
    if (more)
        count++;
    if (count <= 0)
        count = 1;
    whole.right = LENGTH(count, each, whole.left, arrow_x, frame_x);
}

// The same where the page is higher than wide
static __forceinline void measure_rooms_down(const RECT &all,
                                             const RECT &picture, int frame_y, int arrow_y,
                                             int button_y, int list_y, int least_y, RECT &some,
                                             RECT &whole, int gap)
{
    int count;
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
    if (g_panels_shown & 0x10000)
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

// Two bars for the hit points, at the top or at the bottom
static __forceinline void make_hit_point_bars(SelectionPage *page, RECT &r, const RECT &inside)
{
    int margin;
    page->field_c4 = new_bar();
    margin = scaled(-2.0f);
    r.left = inside.left - margin;
    if (!g_items_have_tips)
        r.top = inside.bottom - g_looks[69]->height + margin;
    else
        r.top = inside.top - margin;
    r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
    r.bottom = g_looks[69]->height + r.top;
    page->field_c4->FUN_00630a10(0x80800000, &r, page->field_94->field_84, 0x6003, g_looks[69]);
    page->field_c4->set_range(0, 100);
    page->field_c8 = new_bar();
    margin = scaled(-2.0f);
    r.left = inside.left - margin;
    if (!g_items_have_tips)
        r.top = inside.bottom - g_looks[69]->height + margin;
    else if (!DAT_0074658c)
        r.top = inside.top - margin;
    else
        r.top = g_looks[68]->height + margin * -2 + inside.top;
    r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
    r.bottom = g_looks[69]->height + r.top;
    page->field_c8->FUN_00630a10(0x80800000, &r, page->field_94->field_84, 0x6003, g_looks[69]);
    page->field_c8->set_range(0, 100);
}

// One for the shield, beside those
static __forceinline void make_shield_bar(SelectionPage *page, RECT &r, const RECT &inside)
{
    int margin;
    page->field_cc = new_bar();
    margin = scaled(-2.0f);
    r.left = inside.left - margin;
    if (!g_items_have_tips) {
        int below = DAT_00746588 ? g_looks[69]->height - margin : 0;
        r.top = inside.bottom - g_looks[68]->height - below + margin;
    } else
        r.top = inside.top - margin;
    r.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + r.left;
    r.bottom = g_looks[68]->height + r.top;
    page->field_cc->FUN_00630a10(0x80800000, &r, page->field_94->field_84, 0x6005, g_looks[68]);
    page->field_cc->set_range(0, 100);
}

// The six texts in the picture's place, a line each
static __forceinline void make_texts(SelectionPage *page, RECT &r, const RECT &inside,
                                     const SIZE &size)
{
    int i;
    int left = inside.bottom - size.cy * 6 - inside.top;
    int step = left / 5;
    if (left < 0 && step == 0)
        step = -1;
    step += size.cy;
    for (i = 0; i < 6; i++) {
        page->field_a8[i] = new_label();
        r.left = inside.left - scaled(-2.0f);
        r.right = inside.right - scaled(2.0f);
        r.top = inside.top + step * i;
        r.bottom = r.top + size.cy;
        ((TextControl *)page->field_a8[i])->LS_00638770(g_empty_text, 0x8000000c, &r,
            page->field_94->field_84, i + 0x6100, g_looks[52]);
    }
}

// The list of the orders and its four buttons
static __forceinline void make_orders(SelectionPage *page, const RECT &all, RECT &r, int order_x,
                                      int order_y, const RECT &some)
{
    int gap;
    RECT list;
    int width, height;
    if (!page->field_19c) {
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
    page->field_110 = new_list();
    if (!page->field_19c) {
        r.left = list.left;
        r.top = list.bottom - height;
    } else {
        r.left = list.right - width;
        r.top = list.top;
    }
    r.bottom = list.bottom;
    r.right = list.right;
    page->field_110->FUN_006323a0(0x80000400, &r, page, 0x6007, 0);
    RECT buttons = { 0, 0, 0, 0 };
    page->field_110->place_inside_frame(&buttons);
    if (!page->field_19c) {
        buttons.bottom = scaled(-4.0f) / 2 - height + list.bottom;
        buttons.top = buttons.bottom - order_y;
    } else {
        buttons.right = scaled(-4.0f) / 2 + list.right - width;
        buttons.left = buttons.right - order_x;
    }
    page->field_114 = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 0, page->field_19c, &r);
    page->field_114->make_button(g_empty_text, 0x80001003, &r, page, 0x6008, g_looks[37]);
    if (g_interface->field_28c == 1)
        page->field_114->set_checked(1);
    page->field_118 = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 1, page->field_19c, &r);
    page->field_118->make_button(g_empty_text, 0x80001003, &r, page, 0x6009, g_looks[39]);
    if (g_interface->field_28c == 2)
        page->field_118->set_checked(1);
    page->field_11c = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 2, page->field_19c, &r);
    page->field_11c->make_button(g_empty_text, 0x80000000, &r, page, 0x600a, g_looks[40]);
    page->field_120 = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 3, page->field_19c, &r);
    page->field_120->make_button(g_empty_text, 0x80000000, &r, page, 0x600b, g_looks[53]);
}

// The two rooms' frames, and the rooms within them
static __forceinline void make_frames(SelectionPage *page, const RECT &all)
{
    Button *button = new_button();
    page->field_12c = button;
    button->LS_00639810(g_empty_wide_text, 0x80000007, &page->field_1a0, page, 0x600e, g_looks[7]);
    page->field_12c->place_inside_frame(&page->field_1a0);
    page->field_1c0 = page->field_1a0.left - all.left;
    page->field_1c4 = page->field_1a0.top - all.top;
    button = new_button();
    page->field_130 = button;
    button->LS_00639810(g_empty_wide_text, 0x80000007, &page->field_1b0, page, 0x600e, g_looks[7]);
    page->field_130->place_inside_frame(&page->field_1b0);
}

// The two arrows, one half of the side each
static __forceinline void make_arrows(SelectionPage *page, RECT &r, int arrow_x, int arrow_y)
{
    Look *look;
    if (!page->field_19c) {
        look = g_looks[44];
        r.left = (page->field_1a0.right - page->field_1a0.left) / 2 + page->field_1a0.left;
        r.right = arrow_x + r.left;
        r.bottom = page->field_1a0.bottom;
        r.top = r.bottom - arrow_y;
    } else {
        look = g_looks[42];
        r.right = page->field_1a0.right;
        r.left = r.right - arrow_x;
        r.top = (page->field_1a0.bottom - page->field_1a0.top) / 2 + page->field_1a0.top;
        r.bottom = r.top + arrow_y;
    }
    page->field_124 = new_button();
    page->field_124->make_button(g_empty_text, 0x80000000, &r, page, 0x600c, look);
    if (!page->field_19c) {
        look = g_looks[43];
        r.right = (page->field_1a0.right - page->field_1a0.left) / 2 + page->field_1a0.left;
        r.left = r.right - arrow_x;
        r.bottom = page->field_1a0.bottom;
        r.top = r.bottom - arrow_y;
    } else {
        look = g_looks[41];
        r.right = page->field_1a0.right;
        r.left = r.right - arrow_x;
        r.bottom = (page->field_1a0.bottom - page->field_1a0.top) / 2 + page->field_1a0.top;
        r.top = r.bottom - arrow_y;
    }
    page->field_128 = new_button();
    page->field_128->make_button(g_empty_text, 0x80000000, &r, page, 0x600d, look);
}

// Its text, and a number at the lower right
static __forceinline void make_name_and_number(SelectionPage *page, RECT &r, const RECT &inside,
                                               const SIZE &size)
{
    page->field_98 = new_label();
    int margin = scaled(-2.0f);
    r.left = inside.left - margin;
    r.right = inside.right - scaled(2.0f);
    r.top = inside.top - margin;
    r.bottom = r.top + size.cy * 3;
    page->field_98->LS_00638770(g_empty_text, 0x8000000c, &r, page->field_94->field_84, 0x6001,
        g_looks[52]);
    page->field_c0 = r.right - r.left;
    page->field_a4 = new_label();
    int edge = scaled(2.0f);
    r.right = inside.right - edge;
    margin = -scaled(-2.0f);
    r.bottom = inside.bottom - edge;
    r.left = r.right - (inside.right - margin * 2 - inside.left) / 3;
    r.top = r.bottom - size.cy;
    ((TextControl *)page->field_a4)->LS_00638770(g_empty_text, 0x80000002, &r,
        page->field_94->field_84, 0x6002, g_looks[52]);
}

// What is left beside the commands
static __forceinline void keep_rest(SelectionPage *page, const RECT &all, const RECT &whole)
{
    if (!page->field_19c) {
        page->field_204.left = all.left;
        page->field_204.right = all.right;
        page->field_204.top = whole.bottom - scaled(-4.0f);
        page->field_204.bottom = all.bottom;
    } else {
        page->field_204.left = whole.right - scaled(-4.0f);
        page->field_204.right = all.right;
        page->field_204.top = all.top;
        page->field_204.bottom = all.bottom;
    }
    page->field_214 = page->field_204.left - all.left;
    page->field_218 = page->field_204.top - all.top;
}

void SelectionPage::FUN_004d3b80()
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
    if (field_134.count > 0)
        field_134.count = 0;
    field_188.clear();
    CLOSE_TIPS_CALLED(field_14c)
    close_tip_called(field_dc);
    empty_text(field_a0);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    field_160.clear();
    field_174.empty();
    clear(g_selected_object, 0);
    field_1f0 = 0;
    field_cc = 0;
    field_c4 = 0;
    field_c8 = 0;
    tabs()->place_inside_frame(&all);
    if (all.right - all.left > all.bottom - all.top)
        field_19c = 1;
    else
        field_19c = 0;

    // The arrows' size, in whole pieces of their looks
    int frame_x = magnitude(g_looks[7]->width) / 2;
    int frame_y = magnitude(g_looks[7]->height) / 2;
    int arrow_x, arrow_y;
    measure_arrows(this, all, frame_x, frame_y, arrow_x, arrow_y);
    if (!field_19c) {
        int most = -frame_x * 2 - -scaled(-4.0f) * 2 / 2 - all.left + all.right;
        if (field_108 > most)
            field_108 = most;
    }
    int button_y = g_looks[3]->height;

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
        measure_orders(this, all, order_x, order_y, list_x, list_y, least_x, least_y);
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
        measure_rooms_across(this, all, picture, frame_x, arrow_x, list_x, least_x, some, whole,
                             gap);
    } else {
        measure_rooms_down(all, picture, frame_y, arrow_y, button_y, list_y, least_y, some,
                           whole, gap);
    }

    // The picture, its text and its number
    field_94 = new_picture();
    field_94->FUN_0062e490(0x80000000, &picture, this, 0x6000, 0);
    field_94->FUN_0062ed00(DAT_00733cb4, 0.0f, 0.0f);
    field_94->place_inside_frame(&inside);
    SIZE size = LS_00678500(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    make_name_and_number(this, r, inside, size);

    // Its bars: two for the hit points, one for the shield
    if (DAT_00746588 && g_looks[69])
        make_hit_point_bars(this, r, inside);
    if (DAT_0074658c && g_looks[68] && (!DAT_00746588 || g_looks[69]))
        make_shield_bar(this, r, inside);

    // The six texts in its place, a line each
    make_texts(this, r, inside, size);

    // The lists of what's selected and of the orders
    field_10c = new_list();
    field_10c->FUN_006323a0(0x80000400, &picture, this, 0x6006, 0);
    if (DAT_00746574) {
        make_orders(this, all, r, order_x, order_y, some);
    } else {
        field_110 = 0;
        field_114 = 0;
        field_118 = 0;
        field_11c = 0;
        field_120 = 0;
    }

    // The rooms kept, with their frames and the arrows
    keep_rest(this, all, whole);
    field_1a0 = some;
    field_1b0 = whole;
    make_frames(this, all);
    make_arrows(this, r, arrow_x, arrow_y);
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
    field_9c = g_items_have_tips;
    field_1d4 = DAT_0078144c;
    field_104 = DAT_0074657c;
    field_d0 = DAT_00746588;
    field_d4 = DAT_0074658c;
    shown_kind = 0;
    field_1f0 = g_interface->FUN_0048de70();
    FUN_004e3fa0();
    FUN_004d5490(0);
}
