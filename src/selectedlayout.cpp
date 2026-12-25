// The selection's panel (src/pages.h, SelectionPage) laid out: its controls
// made (SelectionPage::make_controls)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"
#include "selectedtext.h"
#include "options.h"

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit; bit 16:
                                        // the narrow ones
extern "C" void __stdcall FUN_004d53e0(const RECT *all, int width, int height, int index,
                                       int upright, RECT *place);

STATIC_TEXT(g_interface_button_width_text, destruct_interface_button_width_text)
extern "C" BYTE g_make_controls_statics_4;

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

static __forceinline int magnitude(int distance)
{
    return distance < 0 ? -distance : distance;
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
    if (page->is_wide) {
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
    FORMAT(g_interface_button_width_text, g_make_controls_statics_4, 1, destruct_interface_button_width_text,
           "translateInterfaceButtonWidth")
    page->half_tip_width = measure_text(g_interface_button_width_text.buffer->text, 0,
                                        g_looks[3]->found_font_called(0),
        -1, 0).cx;
}

// The room of the orders' list with its four buttons, and the least it can do with
static __forceinline void measure_orders(SelectionPage *page, const RECT &all, int &order_x,
                                         int &order_y, int &list_x, int &list_y, int &least_x,
                                         int &least_y)
{
    order_x = g_looks[37]->width;
    order_y = g_looks[37]->height;
    if (page->is_wide) {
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
    if (g_orders_shown) {
        int each = page->half_tip_width - gap / 2;
        FIT(count, each, some.left, some.right, arrow_x, frame_x, page->half_tip_width)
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
    int each = page->half_tip_width - gap / 2;
    FIT(count, each, whole.left, room, arrow_x, frame_x, page->half_tip_width)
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
    if (g_orders_shown) {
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
static __forceinline void make_hit_point_bars(SelectionPage *page, RECT &place, const RECT &inside)
{
    int margin;
    page->hit_point_bar = new_bar();
    margin = scaled(-2.0f);
    place.left = inside.left - margin;
    if (!g_items_have_tips)
        place.top = inside.bottom - g_looks[69]->height + margin;
    else
        place.top = inside.top - margin;
    place.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + place.left;
    place.bottom = g_looks[69]->height + place.top;
    page->hit_point_bar->make_progress_bar(0x80800000, &place, page->picture->mesh_window, 0x6003, g_looks[69]);
    page->hit_point_bar->set_range(0, 100);
    page->short_hit_point_bar = new_bar();
    margin = scaled(-2.0f);
    place.left = inside.left - margin;
    if (!g_items_have_tips)
        place.top = inside.bottom - g_looks[69]->height + margin;
    else if (!g_shield_bars_shown)
        place.top = inside.top - margin;
    else
        place.top = g_looks[68]->height + margin * -2 + inside.top;
    place.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + place.left;
    place.bottom = g_looks[69]->height + place.top;
    page->short_hit_point_bar->make_progress_bar(0x80800000, &place, page->picture->mesh_window, 0x6003,
                                                 g_looks[69]);
    page->short_hit_point_bar->set_range(0, 100);
}

// One for the shield, beside those
static __forceinline void make_shield_bar(SelectionPage *page, RECT &place, const RECT &inside)
{
    int margin;
    page->shield_bar = new_bar();
    margin = scaled(-2.0f);
    place.left = inside.left - margin;
    if (!g_items_have_tips) {
        int below = g_hit_point_bars_shown ? g_looks[69]->height - margin : 0;
        place.top = inside.bottom - g_looks[68]->height - below + margin;
    } else
        place.top = inside.top - margin;
    place.right = (margin * 2 - inside.left + inside.right) * 2 / 3 + place.left;
    place.bottom = g_looks[68]->height + place.top;
    page->shield_bar->make_progress_bar(0x80800000, &place, page->picture->mesh_window, 0x6005, g_looks[68]);
    page->shield_bar->set_range(0, 100);
}

// The six texts in the picture's place, a line each
static __forceinline void make_texts(SelectionPage *page, RECT &place, const RECT &inside,
                                     const SIZE &size)
{
    int i;
    int left = inside.bottom - size.cy * 6 - inside.top;
    int step = left / 5;
    if (left < 0 && step == 0)
        step = -1;
    step += size.cy;
    for (i = 0; i < 6; i++) {
        page->value_texts[i] = new_label();
        place.left = inside.left - scaled(-2.0f);
        place.right = inside.right - scaled(2.0f);
        place.top = inside.top + step * i;
        place.bottom = place.top + size.cy;
        ((TextControl *)page->value_texts[i])->make_byte_text(g_empty_text, 0x8000000c, &place,
            page->picture->mesh_window, i + 0x6100, g_looks[52]);
    }
}

// The list of the orders and its four buttons
static __forceinline void make_orders(SelectionPage *page, const RECT &all, RECT &place, int order_x,
                                      int order_y, const RECT &some)
{
    int gap;
    RECT list;
    int width, height;
    if (!page->is_wide) {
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
    page->order_list = new_list();
    if (!page->is_wide) {
        place.left = list.left;
        place.top = list.bottom - height;
    } else {
        place.left = list.right - width;
        place.top = list.top;
    }
    place.bottom = list.bottom;
    place.right = list.right;
    page->order_list->make_list(0x80000400, &place, page, 0x6007, 0);
    RECT buttons = { 0, 0, 0, 0 };
    page->order_list->place_inside_frame(&buttons);
    if (!page->is_wide) {
        buttons.bottom = scaled(-4.0f) / 2 - height + list.bottom;
        buttons.top = buttons.bottom - order_y;
    } else {
        buttons.right = scaled(-4.0f) / 2 + list.right - width;
        buttons.left = buttons.right - order_x;
    }
    page->record_button = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 0, page->is_wide, &place);
    page->record_button->make_button(g_empty_text, 0x80001003, &place, page, 0x6008, g_looks[37]);
    if (g_interface->recording_state == 1)
        page->record_button->set_checked(1);
    page->quick_record_button = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 1, page->is_wide, &place);
    page->quick_record_button->make_button(g_empty_text, 0x80001003, &place, page, 0x6009, g_looks[39]);
    if (g_interface->recording_state == 2)
        page->quick_record_button->set_checked(1);
    page->repeat_button = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 2, page->is_wide, &place);
    page->repeat_button->make_button(g_empty_text, 0x80000000, &place, page, 0x600a, g_looks[40]);
    page->carry_out_button = new_button();
    FUN_004d53e0(&buttons, order_x, order_y, 3, page->is_wide, &place);
    page->carry_out_button->make_button(g_empty_text, 0x80000000, &place, page, 0x600b, g_looks[53]);
}

// The two rooms' frames, and the rooms within them
static __forceinline void make_frames(SelectionPage *page, const RECT &all)
{
    Button *button = new_button();
    page->commands_frame = button;
    button->make_by_text(g_empty_wide_text, 0x80000007, &page->commands_room, page, 0x600e, g_looks[7]);
    page->commands_frame->place_inside_frame(&page->commands_room);
    page->commands_left = page->commands_room.left - all.left;
    page->commands_top = page->commands_room.top - all.top;
    button = new_button();
    page->building_commands_frame = button;
    button->make_by_text(g_empty_wide_text, 0x80000007, &page->building_commands_room, page, 0x600e,
                         g_looks[7]);
    page->building_commands_frame->place_inside_frame(&page->building_commands_room);
}

// The two arrows, one half of the side each
static __forceinline void make_arrows(SelectionPage *page, RECT &place, int arrow_x, int arrow_y)
{
    Look *look;
    if (!page->is_wide) {
        look = g_looks[44];
        place.left = (page->commands_room.right - page->commands_room.left) / 2 + page->commands_room.left;
        place.right = arrow_x + place.left;
        place.bottom = page->commands_room.bottom;
        place.top = place.bottom - arrow_y;
    } else {
        look = g_looks[42];
        place.right = page->commands_room.right;
        place.left = place.right - arrow_x;
        place.top = (page->commands_room.bottom - page->commands_room.top) / 2 + page->commands_room.top;
        place.bottom = place.top + arrow_y;
    }
    page->back_button = new_button();
    page->back_button->make_button(g_empty_text, 0x80000000, &place, page, 0x600c, look);
    if (!page->is_wide) {
        look = g_looks[43];
        place.right = (page->commands_room.right - page->commands_room.left) / 2 + page->commands_room.left;
        place.left = place.right - arrow_x;
        place.bottom = page->commands_room.bottom;
        place.top = place.bottom - arrow_y;
    } else {
        look = g_looks[41];
        place.right = page->commands_room.right;
        place.left = place.right - arrow_x;
        place.bottom = (page->commands_room.bottom - page->commands_room.top) / 2 + page->commands_room.top;
        place.top = place.bottom - arrow_y;
    }
    page->forward_button = new_button();
    page->forward_button->make_button(g_empty_text, 0x80000000, &place, page, 0x600d, look);
}

// Its text, and a number at the lower right
static __forceinline void make_name_and_number(SelectionPage *page, RECT &place, const RECT &inside,
                                               const SIZE &size)
{
    page->picture_text = new_label();
    int margin = scaled(-2.0f);
    place.left = inside.left - margin;
    place.right = inside.right - scaled(2.0f);
    place.top = inside.top - margin;
    place.bottom = place.top + size.cy * 3;
    page->picture_text->make_byte_text(g_empty_text, 0x8000000c, &place, page->picture->mesh_window, 0x6001,
        g_looks[52]);
    page->picture_text_width = place.right - place.left;
    page->name_text = new_label();
    int edge = scaled(2.0f);
    place.right = inside.right - edge;
    margin = -scaled(-2.0f);
    place.bottom = inside.bottom - edge;
    place.left = place.right - (inside.right - margin * 2 - inside.left) / 3;
    place.top = place.bottom - size.cy;
    ((TextControl *)page->name_text)->make_byte_text(g_empty_text, 0x80000002, &place,
        page->picture->mesh_window, 0x6002, g_looks[52]);
}

// What is left beside the commands
static __forceinline void keep_rest(SelectionPage *page, const RECT &all, const RECT &whole)
{
    if (!page->is_wide) {
        page->texts_room.left = all.left;
        page->texts_room.right = all.right;
        page->texts_room.top = whole.bottom - scaled(-4.0f);
        page->texts_room.bottom = all.bottom;
    } else {
        page->texts_room.left = whole.right - scaled(-4.0f);
        page->texts_room.right = all.right;
        page->texts_room.top = all.top;
        page->texts_room.bottom = all.bottom;
    }
    page->texts_left = page->texts_room.left - all.left;
    page->texts_top = page->texts_room.top - all.top;
}

void SelectionPage::make_controls()
{
    RECT all = { 0, 0, 0, 0 };
    RECT r = { 0, 0, 0, 0 };
    RECT picture = { 0, 0, 0, 0 };
    RECT inside = { 0, 0, 0, 0 };
    int i;
    selected_list = 0;
    order_list = 0;
    record_button = 0;
    quick_record_button = 0;
    repeat_button = 0;
    carry_out_button = 0;
    back_button = 0;
    forward_button = 0;
    commands_frame = 0;
    building_commands_frame = 0;
    if (command_buttons.count > 0)
        command_buttons.count = 0;
    command_indices.clear();
    CLOSE_TIPS_CALLED(command_tips)
    close_tip_called(picture_tip);
    empty_text(picture_tip_text);
    for (i = 0; i < 4; i++)
        close_tip_called(other_tips[i]);
    field_160.clear();
    command_tip_texts.empty();
    clear(g_selected_object, 0);
    commands = 0;
    shield_bar = 0;
    hit_point_bar = 0;
    short_hit_point_bar = 0;
    tabs()->place_inside_frame(&all);
    if (all.right - all.left > all.bottom - all.top)
        is_wide = 1;
    else
        is_wide = 0;

    // The arrows' size, in whole pieces of their looks
    int frame_x = magnitude(g_looks[7]->width) / 2;
    int frame_y = magnitude(g_looks[7]->height) / 2;
    int arrow_x, arrow_y;
    measure_arrows(this, all, frame_x, frame_y, arrow_x, arrow_y);
    if (!is_wide) {
        int most = -frame_x * 2 - -scaled(-4.0f) * 2 / 2 - all.left + all.right;
        if (half_tip_width > most)
            half_tip_width = most;
    }
    int button_y = g_looks[3]->height;

    // The picture: a square
    picture.left = all.left;
    picture.top = all.top;
    if (is_wide) {
        picture.bottom = all.bottom;
        picture.right = all.bottom - all.top + all.left;
    } else {
        picture.right = all.right;
        picture.bottom = all.right - all.left + all.top;
    }

    // The orders' list and its four buttons
    int order_x, order_y, list_x, list_y, least_x, least_y;
    if (g_orders_shown) {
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
    if (is_wide) {
        measure_rooms_across(this, all, picture, frame_x, arrow_x, list_x, least_x, some, whole,
                             gap);
    } else {
        measure_rooms_down(all, picture, frame_y, arrow_y, button_y, list_y, least_y, some,
                           whole, gap);
    }

    // The picture, its text and its number
    this->picture = new_picture();
    this->picture->make_mesh_button(0x80000000, &picture, this, 0x6000, 0);
    this->picture->set_turning(g_vehicle_turning_speed, 0.0f, 0.0f);
    this->picture->place_inside_frame(&inside);
    SIZE size = measure_byte_text(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    make_name_and_number(this, r, inside, size);

    // Its bars: two for the hit points, one for the shield
    if (g_hit_point_bars_shown && g_looks[69])
        make_hit_point_bars(this, r, inside);
    if (g_shield_bars_shown && g_looks[68] && (!g_hit_point_bars_shown || g_looks[69]))
        make_shield_bar(this, r, inside);

    // The six texts in its place, a line each
    make_texts(this, r, inside, size);

    // The lists of what's selected and of the orders
    selected_list = new_list();
    selected_list->make_list(0x80000400, &picture, this, 0x6006, 0);
    if (g_orders_shown) {
        make_orders(this, all, r, order_x, order_y, some);
    } else {
        order_list = 0;
        record_button = 0;
        quick_record_button = 0;
        repeat_button = 0;
        carry_out_button = 0;
    }

    // The rooms kept, with their frames and the arrows
    keep_rest(this, all, whole);
    commands_room = some;
    building_commands_room = whole;
    make_frames(this, all);
    make_arrows(this, r, arrow_x, arrow_y);
    if (!is_wide) {
        commands_room.bottom -= arrow_y;
        building_commands_room.bottom -= arrow_y;
        arrows_move_x = whole.left - some.left;
        arrows_move_y = whole.bottom - some.bottom;
    } else {
        commands_room.right -= arrow_x;
        building_commands_room.right -= arrow_x;
        arrows_move_x = whole.right - some.right;
        arrows_move_y = whole.top - some.top;
    }
    arrows_moved = 0;
    had_orders_shown = g_orders_shown;
    had_command_tips = g_command_tips_shown;
    had_tips = g_items_have_tips;
    had_hidden_arrows = g_hide_unusable_arrows;
    had_tab_tips = g_tab_tips_shown;
    had_hit_point_bars = g_hit_point_bars_shown;
    had_shield_bars = g_shield_bars_shown;
    shown_kind = 0;
    commands = g_interface->get_commands();
    make_tab_tips();
    refresh_selection(0);
}
