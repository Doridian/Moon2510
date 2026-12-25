// The pages of items (src/pages.h, ItemPage): their items' texts, tips,
// meshes and bars filled again, and their arrows and room (ItemPage::make_arrows to
// 0x4ed490; Lost Souls' 0x4e4fa0 to 0x4ecc50)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"
#include "constructionids.h"

extern "C" int g_statistics_open;       // 1 while the statistics are open
extern "C" int g_animbutton_useconsole;  // the console's: the pictures looked at as these say
extern "C" float g_animbutton_x;
extern "C" float g_animbutton_y;
extern "C" float g_animbutton_z;
extern "C" float g_animbutton_beta;
extern "C" float g_animbutton_alpha;
extern "C" float g_screen_scale;        // the interface's scale
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look,
                                   int most, int a);
extern "C" const char g_empty_text[];   // an empty text
extern "C" const WCHAR g_empty_wide_text[];  // and one of UTF-16

// Whether its tips are on: it's the page shown, and the statistics aren't
// open, or don't matter to it
#define TIPS_ON (tabs()->current() && tabs()->current() == this && (!g_statistics_open || has_tips_over_statistics()))

#define A_LINE(texts, item, has, in_tip, line_of)                              \
    if (has() && in_tip() && texts.elements[item].buffer->length) {            \
        if (tip.buffer->length)                                                \
            tip.append((WCHAR)'\n');                                          \
        line_of(&texts.elements[item], &line);                                 \
        tip.append(line.buffer->text);                                         \
    }

// An item's tip's text: its name, broken into lines, and the lines its page
// has for its second and third texts
#define TIP_TEXT(item)                                                         \
    tip.assign(g_empty_wide_text);                                             \
    if (has_item_names()) {                                                    \
        line.ref(&names.elements[item]);                                       \
        wrap_text(&line, item_text_width * 2, g_looks[19], -1, 0);             \
        tip.append(line.buffer->text);                                         \
    }                                                                          \
    A_LINE(second_texts, item, has_second_text, has_tip_line, get_tip_line)         \
    A_LINE(third_texts, item, has_third_text, has_third_tip_line, get_third_tip_line)

// A tip made with new_tip() first: its text and its button are looked up after that
static __forceinline void open_tip(ControlTip *tip, const WCHAR *text, MeshButton *button, int on)
{
    tip->make_for_control(text, button, 0, 0, 0);
    if (!on)
        tip->set_on(0);
}

// --- its arrows and its room ------------------------------------------------

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// Its arrows made at the end of its room, as big as a whole number of the
// pieces of their looks; then how many items there's room for, and how big
int ItemPage::make_arrows(const RECT *rect)
{
    RECT place = { 0, 0, 0, 0 };
    if (rect->right - rect->left > rect->bottom - rect->top)
        is_across = 1;
    else
        is_across = 0;
    int width, height;
    if (is_across) {
        Look *look = g_looks[42];
        width = look->width;
        int edges = look->height;
        if (edges < 0)
            edges = -edges;
        const RECT &piece = look->held_piece(0, 0);
        int step = piece.bottom - piece.top;
        height = ((rect->bottom - rect->top) / 2 - edges) / step * step + edges;
    } else {
        Look *look = g_looks[44];
        height = look->height;
        int edges = look->width;
        if (edges < 0)
            edges = -edges;
        const RECT &piece = look->held_piece(0, 0);
        int step = piece.right - piece.left;
        width = ((rect->right - rect->left) / 2 - edges) / step * step + edges;
    }
    Look *look;
    if (is_across) {
        look = g_looks[42];
        place.right = rect->right;
        place.left = place.right - width;
        place.top = (rect->bottom - rect->top) / 2 + rect->top;
        place.bottom = place.top + height;
    } else {
        look = g_looks[44];
        place.left = (rect->right - rect->left) / 2 + rect->left;
        place.right = place.left + width;
        place.bottom = rect->bottom;
        place.top = place.bottom - height;
    }
    back_button = new_button();
    back_button->make_button(g_empty_text, 0x90000000, &place, this, ITEMS_BACK, look);
    if (is_across) {
        look = g_looks[41];
        place.right = rect->right;
        place.left = place.right - width;
        place.bottom = (rect->bottom - rect->top) / 2 + rect->top;
        place.top = place.bottom - height;
    } else {
        look = g_looks[43];
        place.right = (rect->right - rect->left) / 2 + rect->left;
        place.left = place.right - width;
        place.bottom = rect->bottom;
        place.top = place.bottom - height;
    }
    forward_button = new_button();
    forward_button->make_button(g_empty_text, 0x90000000, &place, this, ITEMS_FORWARD, look);
    items_place.left = rect->left;
    if (is_across) {
        items_place.right = rect->right - width;
        items_place.top = rect->top;
        items_place.bottom = rect->bottom;
    } else {
        items_place.right = rect->right;
        items_place.top = rect->top;
        items_place.bottom = rect->bottom - height;
    }
    if (is_across) {
        items_place.left += (int)(g_screen_scale * 4.0f) / 2;
        items_place.right += (int)(g_screen_scale * -4.0f);
    } else {
        items_place.top += (int)(g_screen_scale * 4.0f) / 2;
        items_place.bottom += (int)(g_screen_scale * -4.0f);
    }
    take_item_room(&items_place);
    items_left = items_place.left - rect->left;
    items_top = items_place.top - rect->top;
    if (is_across) {
        int each = items_place.bottom - (int)(g_screen_scale * -4.0f) - items_place.top;
        items_shown = (items_place.right - (int)(g_screen_scale * 4.0f) - items_place.left) / each;
        if (!items_shown)
            items_shown = 1;
        item_width = ((1 - items_shown) * (int)(g_screen_scale * 4.0f) + items_place.right - items_place.left)
            / items_shown;
        item_height = items_place.bottom - items_place.top;
        if (item_width > item_height * 5 / 4)
            item_width = item_height * 5 / 4;
    } else {
        int gap = (int)(g_screen_scale * -4.0f);
        items_shown = (items_place.bottom - items_place.top + gap) / (items_place.right - gap - items_place.left);
        if (!items_shown)
            items_shown = 1;
        item_width = items_place.right - items_place.left;
        item_height = ((1 - items_shown) * (int)(g_screen_scale * 4.0f) - items_place.top
                       + items_place.bottom)
            / items_shown;
        if (item_height > item_width * 5 / 4)
            item_height = item_width * 5 / 4;
    }
    item_text_width = item_width;
    item_count = 0;
    first_item = 0;
    return 1;
}

// --- its items --------------------------------------------------------------

// One item's button: pressed or not, its meshes, made the first time it's
// shown, and how they're looked at
#define SHOW_MESHES(i)                                                         \
    if (has_kept_buttons())                                                    \
        item_buttons.elements[i]->set_checked(pressed_marks.elements[first_item + i]); \
    if (!meshes_loaded.elements[first_item + i]) {                             \
        const MeshPose *&shown = item_poses.elements[first_item + i];          \
        shown =                                                                \
            get_item_meshes(first_item + i, &item_meshes.elements[(first_item + i) * 9]); \
        meshes_loaded.elements[first_item + i] = 1;                            \
    }                                                                          \
    MeshButton *&shown_button = item_buttons.elements[i];                      \
    Mesh **meshes = item_meshes.elements;                                      \
    if (g_animbutton_useconsole)                                               \
        shown_button->set_meshes(                                              \
            &meshes[(first_item + i) * 9], item_colour(first_item + i),        \
            g_animbutton_z, g_animbutton_x, g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);\
    else {                                                                     \
        const MeshPose *look = item_poses.elements[first_item + i];            \
        if (look)                                                              \
            shown_button->set_meshes(                                          \
                &meshes[(first_item + i) * 9], item_colour(first_item + i),\
                look->numbers[2], look->numbers[0], look->numbers[1], look->numbers[3],\
                look->numbers[4]);                                             \
        else                                                                   \
            shown_button->set_meshes(                                          \
                &meshes[(first_item + i) * 9], item_colour(first_item + i),\
                2.0f, 0.0f, 0.0f, 0.0f, 1.0f);                                 \
    }

// Its second and third texts, where they aren't in its tip, and its bars:
// hidden below 0
#define SHOW_TEXTS_AND_BARS(i)                                                 \
    if (has_second_text() && !(g_items_have_tips && has_tip_line()))           \
        second_text_controls.elements[i]->set_text(&second_texts.elements[first_item + i]); \
    if (has_third_text() && !(g_items_have_tips && has_third_tip_line()))      \
        third_text_controls.elements[i]->set_text(&third_texts.elements[first_item + i]); \
    if (has_first_bar_now() && i < first_bars.count) {                         \
        if (first_bar_values.elements[first_item + i] < 0)                     \
            first_bars.elements[i]->set_shown(0);                              \
        else {                                                                 \
            first_bars.elements[i]->set_shown(5);                              \
            first_bars.elements[i]->set_value(first_bar_values.elements[first_item + i]); \
        }                                                                      \
    }                                                                          \
    if (has_second_bar_now() && i < second_bars.count) {                       \
        if (second_bar_values.elements[first_item + i] < 0)                    \
            second_bars.elements[i]->set_shown(0);                             \
        else {                                                                 \
            second_bars.elements[i]->set_shown(5);                             \
            second_bars.elements[i]->set_value(second_bar_values.elements[first_item + i]); \
        }                                                                      \
    }

STATIC_TEXT(g_shown_item_tip_text, destruct_shown_item_tip_text)
STATIC_TEXT(g_shown_item_tip_line, destruct_shown_item_tip_line)
STATIC_TEXT(g_shown_item_own_text, destruct_shown_item_own_text)
STATIC_TEXT(g_shown_item_name_text, destruct_shown_item_name_text)
STATIC_TEXT(g_shown_item_former_text, destruct_shown_item_former_text)
extern "C" BYTE g_show_from_first_statics;

// Its items shown from the first again
void ItemPage::show_from_first()
{
    int on = 0;
    if (g_items_have_tips) {
        on = TIPS_ON;
        CLOSE_TIPS_CALLED(item_tips)
    }
    for (int i = 0; i < items_shown; i++) {
        SHOW_MESHES(i)
        if (g_items_have_tips) {
            START_STATIC(g_shown_item_tip_text, g_show_from_first_statics, 1, destruct_shown_item_tip_text)
            START_STATIC(g_shown_item_tip_line, g_show_from_first_statics, 2, destruct_shown_item_tip_line)
            WideText &tip = g_shown_item_tip_text;
            WideText &line = g_shown_item_tip_line;
            TIP_TEXT(first_item + i)
            ControlTip *made = new_tip();
            open_tip(made, tip.buffer->text, item_buttons.elements[i], on);
            item_tips.add_window(made);
        }
        if (has_own_tips() && first_item + i < own_tip_texts.count
            && own_tip_texts.elements[first_item + i].buffer->length) {
            START_STATIC(g_shown_item_own_text, g_show_from_first_statics, 4, destruct_shown_item_own_text)
            g_shown_item_own_text.ref(&own_tip_texts.elements[first_item + i]);
            wrap_text(&g_shown_item_own_text, item_text_width, g_looks[52], -1, 1);
            item_names.elements[i]->set_text(&g_shown_item_own_text);
        } else if (!g_items_have_tips || !has_item_names()) {
            START_STATIC(g_shown_item_name_text, g_show_from_first_statics, 8, destruct_shown_item_name_text)
            g_shown_item_name_text.ref(&names.elements[first_item + i]);
            wrap_text(&g_shown_item_name_text, item_text_width, g_looks[52], -1, 0);
            item_names.elements[i]->set_text(&g_shown_item_name_text);
        } else if (has_own_tips() && i < item_names.count && item_names.elements[i]) {
            START_STATIC(g_shown_item_former_text, g_show_from_first_statics, 0x10,
                         destruct_shown_item_former_text)
            item_names.elements[i]->get_text(&g_shown_item_former_text);
            if (g_shown_item_former_text.buffer->length) {
                WideText empty;
                empty.init();
                item_names.elements[i]->set_text(&empty);
                empty.release();
            }
        }
        SHOW_TEXTS_AND_BARS(i)
    }
    if (has_progress_bar() && progress_item != -1)
        show_progress_bar(progress_item, progress_whole, progress_left);
}

STATIC_TEXT(g_filled_item_tip_text, destruct_filled_item_tip_text)
STATIC_TEXT(g_filled_item_tip_line, destruct_filled_item_tip_line)
STATIC_TEXT(g_filled_item_own_text, destruct_filled_item_own_text)
STATIC_TEXT(g_filled_item_former_text, destruct_filled_item_former_text)
extern "C" BYTE g_finish_filling_statics;

// Its items filled again: shown from where it was, as far as there are items
void ItemPage::finish_filling()
{
    if (item_count - first_after_filling < items_shown) {
        first_after_filling = item_count - items_shown;
        if (first_after_filling < 0)
            first_after_filling = 0;
    }
    if (first_after_filling != first_item) {
        first_item = first_after_filling;
        int on = 0;
        if (g_items_have_tips) {
            on = TIPS_ON;
            CLOSE_TIPS_BY(item_tips, let_go_called())
        }
        int count = items_shown;
        if (first_item + count >= item_count)
            count = item_count - first_item;
        for (int i = 0; i < count; i++) {
            SHOW_MESHES(i)
            if (g_items_have_tips) {
                START_STATIC(g_filled_item_tip_text, g_finish_filling_statics, 1,
                             destruct_filled_item_tip_text)
                START_STATIC(g_filled_item_tip_line, g_finish_filling_statics, 2,
                             destruct_filled_item_tip_line)
                WideText &tip = g_filled_item_tip_text;
                WideText &line = g_filled_item_tip_line;
                TIP_TEXT(first_item + i)
                ControlTip *made = new_tip();
                open_tip(made, tip.buffer->text, item_buttons.elements[i], on);
                item_tips.add_window(made);
            }
            if (has_own_tips() && first_item + i < own_tip_texts.count
                && own_tip_texts.elements[first_item + i].buffer->length) {
                START_STATIC(g_filled_item_own_text, g_finish_filling_statics, 4,
                             destruct_filled_item_own_text)
                g_filled_item_own_text.ref(&own_tip_texts.elements[first_item + i]);
                wrap_text(&g_filled_item_own_text, item_text_width, g_looks[52], -1, 1);
                item_names.elements[i]->set_text(&g_filled_item_own_text);
            } else if (!g_items_have_tips || !has_item_names()) {
                WideText name;
                name.init();
                name.ref(&names.elements[first_item + i]);
                wrap_text(&name, item_text_width, g_looks[52], -1, 0);
                item_names.elements[i]->set_text(&name);
                name.release();
            } else if (has_own_tips() && i < item_names.count && item_names.elements[i]) {
                START_STATIC(g_filled_item_former_text, g_finish_filling_statics, 8,
                             destruct_filled_item_former_text)
                item_names.elements[i]->get_text(&g_filled_item_former_text);
                if (g_filled_item_former_text.buffer->length) {
                    WideText empty;
                    empty.init();
                    item_names.elements[i]->set_text(&empty);
                    empty.release();
                }
            }
            SHOW_TEXTS_AND_BARS(i)
        }
        if (has_progress_bar() && progress_item != -1)
            show_progress_bar(progress_item, progress_whole, progress_left);
    }
    enable_arrows();
}

STATIC_TEXT(g_renamed_item_tip_text, destruct_renamed_item_tip_text)
STATIC_TEXT(g_renamed_item_tip_line, destruct_renamed_item_tip_line)
STATIC_TEXT(g_renamed_item_own_text, destruct_renamed_item_own_text)
STATIC_TEXT(g_renamed_item_name_text, destruct_renamed_item_name_text)
STATIC_TEXT(g_renamed_item_former_text, destruct_renamed_item_former_text)
extern "C" BYTE g_set_item_name_statics;

// An item's name changed: under its button, or in its tip
void ItemPage::set_item_name(int index, WideText *text)
{
    if (index >= names.count)
        return;
    int on = g_items_have_tips && TIPS_ON;
    names.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item
        || index - first_item >= item_buttons.count)
        return;
    if (has_second_text() && index >= second_texts.count)
        return;
    if (has_third_text() && index >= third_texts.count)
        return;
    MeshButton *button = item_buttons.elements[index - first_item];
    if (g_items_have_tips) {
        if (index - first_item < item_tips.count && item_tips.elements[index - first_item]
            && item_tips.elements[index - first_item]->is_window_open()) {
            item_tips.elements[index - first_item]->close_tip();
            let_go(item_tips.elements[index - first_item]);
        }
        START_STATIC(g_renamed_item_tip_text, g_set_item_name_statics, 1, destruct_renamed_item_tip_text)
        START_STATIC(g_renamed_item_tip_line, g_set_item_name_statics, 2, destruct_renamed_item_tip_line)
        WideText &tip = g_renamed_item_tip_text;
        WideText &line = g_renamed_item_tip_line;
        tip.assign(g_empty_wide_text);
        if (has_item_names()) {
            line.ref(text);
            wrap_text(&line, item_text_width * 2, g_looks[19], -1, 0);
            tip.append(line.buffer->text);
        }
        A_LINE(second_texts, index, has_second_text, has_tip_line, get_tip_line)
        A_LINE(third_texts, index, has_third_text, has_third_tip_line, get_third_tip_line)
        ControlTip *made = new_tip();
        open_tip(made, tip.buffer->text, button, on);
        assign_window(item_tips.elements[index - first_item], made);
    }
    if (has_own_tips() && index < own_tip_texts.count
        && own_tip_texts.elements[index].buffer->length) {
        START_STATIC(g_renamed_item_own_text, g_set_item_name_statics, 4, destruct_renamed_item_own_text)
        g_renamed_item_own_text.ref(&own_tip_texts.elements[index]);
        wrap_text(&g_renamed_item_own_text, item_text_width, g_looks[52], -1, 1);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&g_renamed_item_own_text);
    } else if (!g_items_have_tips || !has_item_names()) {
        START_STATIC(g_renamed_item_name_text, g_set_item_name_statics, 8, destruct_renamed_item_name_text)
        g_renamed_item_name_text.ref(text);
        wrap_text(&g_renamed_item_name_text, item_text_width, g_looks[52], -1, 0);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&g_renamed_item_name_text);
    } else if (has_own_tips() && index - first_item < item_names.count
               && item_names.elements[index - first_item]) {
        START_STATIC(g_renamed_item_former_text, g_set_item_name_statics, 0x10,
                     destruct_renamed_item_former_text)
        item_names.elements[index - first_item]->get_text(&g_renamed_item_former_text);
        if (g_renamed_item_former_text.buffer->length) {
            WideText empty;
            empty.init();
            item_names.elements[index - first_item]->set_text(&empty);
            empty.release();
        }
    }
}

STATIC_TEXT(g_third_text_tip_text, destruct_third_text_tip_text)
STATIC_TEXT(g_third_text_tip_line, destruct_third_text_tip_line)
extern "C" BYTE g_set_third_text_statics;

// Its third text changed: beside its button, or in its tip
void ItemPage::set_third_text(int index, WideText *text)
{
    third_texts.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item)
        return;
    if (!g_items_have_tips || !has_third_tip_line()) {
        third_text_controls.elements[index - first_item]->set_text(&third_texts.elements[index]);
        return;
    }
    int on = TIPS_ON;
    if (item_tips.elements[index - first_item]
        && item_tips.elements[index - first_item]->is_window_open())
        item_tips.elements[index - first_item]->close_tip();
    let_go(item_tips.elements[index - first_item]);
    START_STATIC(g_third_text_tip_text, g_set_third_text_statics, 1, destruct_third_text_tip_text)
    START_STATIC(g_third_text_tip_line, g_set_third_text_statics, 2, destruct_third_text_tip_line)
    WideText &tip = g_third_text_tip_text;
    WideText &line = g_third_text_tip_line;
    TIP_TEXT(index)
    ControlTip *made = new_tip();
    open_tip(made, tip.buffer->text, item_buttons.elements[index - first_item], on);
    assign_window(item_tips.elements[index - first_item], made);
}

STATIC_TEXT(g_item_tip_text, destruct_item_tip_text)
STATIC_TEXT(g_item_tip_line, destruct_item_tip_line)
extern "C" BYTE g_make_tips_statics;

// Its tips made again
void ItemPage::make_tips()
{
    int on = g_items_have_tips && TIPS_ON;
    CLOSE_TIPS_CALLED(item_tips)
    if (!g_items_have_tips)
        return;
    int i = first_item;
    int end = items_shown + i;
    if (end >= item_count)
        end = item_count;
    for (; i < end; i++) {
        START_STATIC(g_item_tip_text, g_make_tips_statics, 1, destruct_item_tip_text)
        START_STATIC(g_item_tip_line, g_make_tips_statics, 2, destruct_item_tip_line)
        WideText &tip = g_item_tip_text;
        WideText &line = g_item_tip_line;
        TIP_TEXT(i)
        ControlTip *made = new_tip();
        open_tip(made, tip.buffer->text, item_buttons.elements[i - first_item], on);
        ADD_TIP(item_tips, made)
    }
}

// --- an item added -----------------------------------------------------------

extern "C" float g_animbutton_speed_alpha;
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;

STATIC_TEXT(g_added_item_tip_text, destruct_added_item_tip_text)
STATIC_TEXT(g_added_item_tip_line, destruct_added_item_tip_line)
STATIC_TEXT(g_added_item_own_text, destruct_added_item_own_text)
STATIC_TEXT(g_added_item_name_text, destruct_added_item_name_text)
extern "C" BYTE g_add_item_statics;

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

static __forceinline void add_string(Strings &texts, const WideText *text)
{
    const WCHAR *chars = text->buffer->text;
    int index = texts.count;
    ((WideTextArrayInUse *)&texts)->set_size(index + 1, -1, 1);
    texts.elements[index].assign(chars);
}

// The line of a second or third text, on a line of its own
#define LINE_ADDED(text_, has, in_tip, line_of)                                \
    if (has() && in_tip() && text_->buffer->length) {                          \
        if (g_added_item_tip_text.buffer->length)                              \
            g_added_item_tip_text.append((WCHAR)'\n');                         \
        line_of(text_, &g_added_item_tip_line);                                \
        g_added_item_tip_text.append(g_added_item_tip_line.buffer->text);      \
    }

// The second bar of an item added
static __forceinline void add_second_bar(ItemPage *page, int value_2, const RECT &inside,
                                         MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->has_item_names()) {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->has_first_bar_now())
            beside = page->first_bar_look()->height - (int)(g_screen_scale * -2.0f);
        place.top = inside.top - (int)(g_screen_scale * -2.0f) + beside;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->has_first_bar_now())
            beside = page->first_bar_look()->height - (int)(g_screen_scale * -2.0f);
        int height = page->first_bar_look()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height - beside + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->second_bar_look()->height + place.top;
    bar->make_progress_bar(value_2 < 0 ? 0x80800000 : 0x90800000, &place, button->mesh_window,
                           page->item_count + ITEMS_SECOND_BARS - 1, page->second_bar_look());
    bar->set_range(0, 100);
    if (value_2 >= 0)
        bar->set_value(value_2);
    int index = page->second_bars.count;
    page->second_bars.set_size(index + 1);
    page->second_bars.elements[index] = bar;
}

// How far it is, as a bar
static __forceinline void add_first_bar(ItemPage *page, int value, const RECT &inside,
                                        MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->has_item_names()) {
        int margin = (int)(g_screen_scale * -2.0f);
        place.left = inside.left - margin;
        place.top = inside.top - margin;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int height = page->first_bar_look()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->first_bar_look()->height + place.top;
    bar->make_progress_bar(value < 0 ? 0x80800000 : 0x90800000, &place, button->mesh_window,
                           page->item_count + ITEMS_FIRST_BARS - 1, page->first_bar_look());
    bar->set_range(0, 100);
    if (value >= 0)
        bar->set_value(value);
    page->first_bars.add(bar);
}

// A text at the lower right
static __forceinline void add_right_text(ItemPage *page, WideText *third, const RECT &inside,
                                         const SIZE &size, MeshButton *button)
{
    RECT line;
    line.left = inside.left;
    line.right = inside.right;
    line.top = inside.top;
    line.bottom = inside.bottom;
    line.left = (inside.right - inside.left) * 3 / 5 + inside.left;
    int margin = (int)(g_screen_scale * 2.0f);
    line.right -= margin;
    line.top = line.bottom - size.cy - margin;
    TextControl *label = new_label();
    label->make_text(third->buffer->text, 0x90000002, &line, button->mesh_window,
                     page->item_count + ITEMS_RIGHT_TEXTS - 1, g_looks[52]);
    page->third_text_controls.add(label);
}

// A text at the lower left
static __forceinline void add_left_text(ItemPage *page, WideText *second, const RECT &inside,
                                        const SIZE &size, MeshButton *button)
{
    RECT line;
    line.left = inside.left;
    line.right = inside.right;
    line.top = inside.top;
    line.bottom = inside.bottom;
    line.right = (inside.right - inside.left) * 3 / 5 + inside.left;
    line.left += (int)(g_screen_scale * 2.0f);
    line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
    TextControl *label = new_label();
    label->make_text(second->buffer->text, 0x90000000, &line, button->mesh_window,
                     page->item_count + ITEMS_LEFT_TEXTS - 1, g_looks[52]);
    page->second_text_controls.add(label);
}

// Its name, or the text its page gives it instead
static __forceinline void add_name(ItemPage *page, WideText *name, WideText *tip,
                                   const RECT &inside, const SIZE &size, MeshButton *button)
{
    RECT line;
    if (page->has_own_tips() && tip->buffer->length) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        START_STATIC(g_added_item_own_text, g_add_item_statics, 4, destruct_added_item_own_text)
        g_added_item_own_text.ref(tip);
        wrap_text(&g_added_item_own_text, page->item_text_width, g_looks[52], -1, 1);
        const WCHAR *text = g_added_item_own_text.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c
                             : 0x9000000c, &line, button->mesh_window,
                         page->item_count + ITEMS_NAMES - 1, g_looks[52]);
        page->item_names.add(label);
    } else if (!g_items_have_tips || !page->has_item_names()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        START_STATIC(g_added_item_name_text, g_add_item_statics, 8, destruct_added_item_name_text)
        g_added_item_name_text.ref(name);
        wrap_text(&g_added_item_name_text, page->item_text_width, g_looks[52], -1, 0);
        const WCHAR *text = g_added_item_name_text.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c
                             : 0x9000000c, &line, button->mesh_window,
                         page->item_count + ITEMS_NAMES - 1, g_looks[52]);
        page->item_names.add(label);
    } else if (page->has_own_tips()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        WideText empty;
        empty.init();
        label->make_text(empty.buffer->text, page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c,
                         &line, button->mesh_window, page->item_count + ITEMS_NAMES - 1, g_looks[52]);
        empty.release();
        page->item_names.add(label);
    }
}

// An item added: what it is kept, and if there's room for it to be shown its
// button, its texts, its tip and its bars made. value and value_2: its bars',
// hidden below 0
int ItemPage::add_item(WideText *name, WideText *second,
                       WideText *third, WideText *tip, int value,
                       int value_2)
{
    RECT all = { 0, 0, 0, 0 };
    int on = 0;
    if (g_items_have_tips)
        on = TIPS_ON;
    Window *window = tabs() ? (Window *)tabs() : this;
    window->place_inside_frame(&all);
    RECT room;
    room.left = items_left + all.left;
    room.right = items_place.right - items_place.left + room.left;
    room.top = items_top + all.top;
    room.bottom = items_place.bottom - items_place.top + room.top;

    pressed_marks.add(0);
    add_string(names, name);
    if (has_own_tips())
        add_string(own_tip_texts, tip);
    if (has_second_text())
        add_string(second_texts, second);
    if (has_third_text())
        add_string(third_texts, third);
    if (has_first_bar_now())
        first_bar_values.add(value);
    if (has_second_bar_now())
        second_bar_values.add(value_2);
    for (int i = 9; i; i--) {
        int index = item_meshes.count;
        item_meshes.set_mesh_count(index + 1, -1, 1);
        Mesh *&slot = item_meshes.elements[index];
        Mesh *old = slot;
        slot = 0;
        if (old)
            old->release_reference();
    }
    item_poses.add(0);
    meshes_loaded.add(0);
    item_count++;
    if (item_count > items_shown)
        return item_count - 1;

    RECT place = { 0, 0, 0, 0 };
    RECT inside = { 0, 0, 0, 0 };
    RECT line = { 0, 0, 0, 0 };
    SIZE size = measure_byte_text(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    int number = item_count - 1;
    if (number < 0)
        number = 0;
    if (!is_across) {
        place.left = (room.right - item_width - room.left) / 2 + room.left;
        place.top = (item_height - (int)(g_screen_scale * -4.0f)) * number + room.top;
        place.right = item_width + place.left;
        place.bottom = item_height + place.top;
    } else {
        place.left = (item_width - (int)(g_screen_scale * -4.0f)) * number + room.left;
        place.right = item_width + place.left;
        place.top = (room.bottom - item_height - room.top) / 2 + room.top;
        place.bottom = item_height + place.top;
    }
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->make_mesh_button(has_kept_buttons() ? 0x90001003 : 0x90000000, &place, this,
                             item_count + ITEMS_BUTTONS - 1, 0);
    const MeshPose *&shown = item_poses.elements[item_count - 1];
    shown = get_item_meshes(item_count - 1, &item_meshes.elements[(item_count - 1) * 9]);
    meshes_loaded.elements[item_count - 1] = 1;
    Mesh **meshes = item_meshes.elements;
    if (g_animbutton_useconsole)
        button->set_meshes(&meshes[(item_count - 1) * 9],
                           item_colour(item_count - 1), g_animbutton_z, g_animbutton_x,
                           g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
    else {
        const MeshPose *look = item_poses.elements[item_count - 1];
        if (look)
            button->set_meshes(&meshes[(item_count - 1) * 9],
                               item_colour(item_count - 1), look->numbers[2],
                               look->numbers[0], look->numbers[1], look->numbers[3],
                               look->numbers[4]);
        else
            button->set_meshes(&meshes[(item_count - 1) * 9],
                               item_colour(item_count - 1), 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    if (g_animbutton_useconsole)
        button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        button->set_turning(turning_speed(item_count - 1), 0.0f, 0.0f);
    item_buttons.add(button);
    button->place_inside_frame(&inside);

    if (g_items_have_tips) {
        START_STATIC(g_added_item_tip_text, g_add_item_statics, 1, destruct_added_item_tip_text)
        START_STATIC(g_added_item_tip_line, g_add_item_statics, 2, destruct_added_item_tip_line)
        g_added_item_tip_text.assign(g_empty_wide_text);
        if (has_item_names()) {
            g_added_item_tip_line.ref(name);
            wrap_text(&g_added_item_tip_line, item_text_width * 2, g_looks[19], -1, 0);
            g_added_item_tip_text.append(g_added_item_tip_line.buffer->text);
        }
        LINE_ADDED(second, has_second_text, has_tip_line, get_tip_line)
        LINE_ADDED(third, has_third_text, has_third_tip_line, get_third_tip_line)
        ControlTip *made = new_tip();
        open_tip(made, g_added_item_tip_text.buffer->text, button, on);
        item_tips.add_window(made);
    }

    // Its name, or the text its page gives it instead
    add_name(this, name, tip, inside, size, button);

    if (has_second_text() && !(g_items_have_tips && has_tip_line()))
        add_left_text(this, second, inside, size, button);
    if (has_third_text() && !(g_items_have_tips && has_third_tip_line()))
        add_right_text(this, third, inside, size, button);

    if (has_first_bar_now() && first_bar_look())
        add_first_bar(this, value, inside, button);
    if (has_second_bar_now() && second_bar_look() && (!has_first_bar_now() || first_bar_look()))
        add_second_bar(this, value_2, inside, button);
    return item_count - 1;
}

// --- its controls made again -------------------------------------------------

STATIC_TEXT(g_made_item_tip_text, destruct_made_item_tip_text)
STATIC_TEXT(g_made_item_tip_line, destruct_made_item_tip_line)
STATIC_TEXT(g_made_item_own_text, destruct_made_item_own_text)
STATIC_TEXT(g_made_item_name_text, destruct_made_item_name_text)
extern "C" BYTE g_make_item_controls_statics;

// The second bar, beside the first at the top or above it at the bottom
static __forceinline void make_second_bar(ItemPage *page, int item, const RECT &inside,
                                          MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->has_item_names()) {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->has_first_bar_now())
            beside = page->first_bar_look()->height - (int)(g_screen_scale * -2.0f);
        place.top = inside.top - (int)(g_screen_scale * -2.0f) + beside;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->has_first_bar_now())
            beside = page->first_bar_look()->height - (int)(g_screen_scale * -2.0f);
        int height = page->first_bar_look()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height - beside + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->second_bar_look()->height + place.top;
    bar->make_progress_bar(page->second_bar_values.elements[item] < 0 ? 0x80800000 : 0x90800000, &place,
                           button->mesh_window, item - page->first_item + ITEMS_SECOND_BARS,
                           page->second_bar_look());
    bar->set_range(0, 100);
    if (page->second_bar_values.elements[item] >= 0)
        bar->set_value(page->second_bar_values.elements[item]);
    int index = page->second_bars.count;
    page->second_bars.set_size(index + 1);
    page->second_bars.elements[index] = bar;
}

// How far it is, as a bar
static __forceinline void make_first_bar(ItemPage *page, int item, const RECT &inside,
                                         MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->has_item_names()) {
        int margin = (int)(g_screen_scale * -2.0f);
        place.left = inside.left - margin;
        place.top = inside.top - margin;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int height = page->first_bar_look()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->first_bar_look()->height + place.top;
    bar->make_progress_bar(page->first_bar_values.elements[item] < 0 ? 0x80800000 : 0x90800000, &place,
                           button->mesh_window, item - page->first_item + ITEMS_FIRST_BARS,
                           page->first_bar_look());
    bar->set_range(0, 100);
    if (page->first_bar_values.elements[item] >= 0)
        bar->set_value(page->first_bar_values.elements[item]);
    page->first_bars.add(bar);
}

// A text at the lower right
static __forceinline void make_right_text(ItemPage *page, int item, const RECT &inside,
                                          const SIZE &size, MeshButton *button)
{
    RECT line;
    line.left = inside.left;
    line.right = inside.right;
    line.top = inside.top;
    line.bottom = inside.bottom;
    line.left = (inside.right - inside.left) * 3 / 5 + inside.left;
    int margin = (int)(g_screen_scale * 2.0f);
    line.right -= margin;
    line.top = line.bottom - size.cy - margin;
    TextControl *label = new_label();
    label->make_text(page->third_texts.elements[item].buffer->text, 0x90000002, &line,
                     button->mesh_window, item - page->first_item + ITEMS_RIGHT_TEXTS, g_looks[52]);
    page->third_text_controls.add(label);
}

// A text at the lower left
static __forceinline void make_left_text(ItemPage *page, int item, const RECT &inside,
                                         const SIZE &size, MeshButton *button)
{
    RECT line;
    line.left = inside.left;
    line.right = inside.right;
    line.top = inside.top;
    line.bottom = inside.bottom;
    line.right = (inside.right - inside.left) * 3 / 5 + inside.left;
    line.left += (int)(g_screen_scale * 2.0f);
    line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
    TextControl *label = new_label();
    label->make_text(page->second_texts.elements[item].buffer->text, 0x90000000, &line,
                     button->mesh_window, item - page->first_item + ITEMS_LEFT_TEXTS, g_looks[52]);
    page->second_text_controls.add(label);
}

// Its name, or the text its page gives it instead
static __forceinline void make_name(ItemPage *page, int item, const RECT &inside, const SIZE &size,
                                    MeshButton *button)
{
    RECT line;
    if (page->has_own_tips() && item < page->own_tip_texts.count
        && page->own_tip_texts.elements[item].buffer->length) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        START_STATIC(g_made_item_own_text, g_make_item_controls_statics, 4, destruct_made_item_own_text)
        g_made_item_own_text.ref(&page->own_tip_texts.elements[item]);
        wrap_text(&g_made_item_own_text, page->item_text_width, g_looks[52], -1, 1);
        const WCHAR *text = g_made_item_own_text.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->mesh_window, item - page->first_item + ITEMS_NAMES, g_looks[52]);
        page->item_names.add(label);
    } else if (!g_items_have_tips || !page->has_item_names()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        START_STATIC(g_made_item_name_text, g_make_item_controls_statics, 8, destruct_made_item_name_text)
        g_made_item_name_text.ref(&page->names.elements[item]);
        wrap_text(&g_made_item_name_text, page->item_text_width, g_looks[52], -1, 0);
        const WCHAR *text = g_made_item_name_text.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->mesh_window, item - page->first_item + ITEMS_NAMES, g_looks[52]);
        page->item_names.add(label);
    } else if (page->has_own_tips()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->item_text_width = inside.right - inside.left;
        WideText empty;
        empty.init();
        label->make_text(empty.buffer->text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->mesh_window, item - page->first_item + ITEMS_NAMES, g_looks[52]);
        empty.release();
        page->item_names.add(label);
    }
}

// The controls of the items it shows closed, and made again: buttons, texts,
// tips and bars
void ItemPage::make_item_controls()
{
    item_names.close_all();
    if (has_second_text())
        second_text_controls.close_all();
    if (has_third_text())
        third_text_controls.close_all();
    if (has_first_bar_now() || has_first_bar())
        first_bars.close_all();
    if (has_second_bar_now() || has_second_bar())
        second_bars.close_all();
    CLOSE_TIPS_BY(item_tips, let_go_called())
    if (progress_bar) {
        progress_bar->close();
        progress_bar = 0;
        progress_place = -1;
    }
    item_buttons.close_all();

    RECT all = { 0, 0, 0, 0 };
    int on = 0;
    if (g_items_have_tips)
        on = TIPS_ON;
    Window *window = tabs() ? (Window *)tabs() : this;
    window->place_inside_frame(&all);
    RECT room;
    room.left = items_left + all.left;
    room.right = items_place.right - items_place.left + room.left;
    room.top = items_top + all.top;
    room.bottom = items_place.bottom - items_place.top + room.top;

    int end = items_shown + first_item;
    if (end >= item_count)
        end = item_count;
    for (int i = first_item; i < end; i++) {
        if (!meshes_loaded.elements[i]) {
            const MeshPose *&shown = item_poses.elements[i];
            shown = get_item_meshes(i, &item_meshes.elements[i * 9]);
            meshes_loaded.elements[i] = 1;
        }
        RECT place = { 0, 0, 0, 0 };
        RECT inside = { 0, 0, 0, 0 };
        RECT line = { 0, 0, 0, 0 };
        SIZE size = measure_byte_text(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
        if (is_across) {
            place.left = (item_width - (int)(g_screen_scale * -4.0f)) * (i - first_item) + room.left;
            place.right = item_width + place.left;
            place.top = (room.bottom - item_height - room.top) / 2 + room.top;
            place.bottom = item_height + place.top;
        } else {
            place.left = (room.right - item_width - room.left) / 2 + room.left;
            place.right = item_width + place.left;
            place.top = (item_height - (int)(g_screen_scale * -4.0f)) * (i - first_item) + room.top;
            place.bottom = item_height + place.top;
        }
        MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
        button = button ? button->construct() : 0;
        button->make_mesh_button(has_kept_buttons() ? 0x90001003 : 0x90000000, &place, this,
                                 i - first_item + ITEMS_BUTTONS, 0);
        if (has_kept_buttons())
            button->set_checked(pressed_marks.elements[i]);
        Mesh **meshes = item_meshes.elements;
        if (g_animbutton_useconsole)
            button->set_meshes(&meshes[i * 9], item_colour(i), g_animbutton_z,
                               g_animbutton_x, g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
        else {
            const MeshPose *look = item_poses.elements[i];
            if (look)
                button->set_meshes(&meshes[i * 9], item_colour(i),
                                   look->numbers[2], look->numbers[0], look->numbers[1],
                                   look->numbers[3], look->numbers[4]);
            else
                button->set_meshes(&meshes[i * 9], item_colour(i), 2.0f, 0.0f,
                                   0.0f, 0.0f, 1.0f);
        }
        if (g_animbutton_useconsole)
            button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
        else
            button->set_turning(turning_speed(i), 0.0f, 0.0f);
        item_buttons.add(button);
        button->place_inside_frame(&inside);

        if (g_items_have_tips) {
            START_STATIC(g_made_item_tip_text, g_make_item_controls_statics, 1, destruct_made_item_tip_text)
            START_STATIC(g_made_item_tip_line, g_make_item_controls_statics, 2, destruct_made_item_tip_line)
            WideText &tip = g_made_item_tip_text;
            WideText &line = g_made_item_tip_line;
            TIP_TEXT(i)
            ControlTip *made = new_tip();
            open_tip(made, tip.buffer->text, item_buttons.elements[i - first_item], on);
            item_tips.add_window(made);
        }

        // Its name, or the text its page gives it instead
        make_name(this, i, inside, size, button);

        if (has_second_text() && !(g_items_have_tips && has_tip_line()))
            make_left_text(this, i, inside, size, button);
        if (has_third_text() && !(g_items_have_tips && has_third_tip_line()))
            make_right_text(this, i, inside, size, button);

        if (has_first_bar_now() && first_bar_look() && i < first_bar_values.count)
            make_first_bar(this, i, inside, button);
        if (has_second_bar_now() && second_bar_look()
            && (!has_first_bar_now() || first_bar_look()) && i < second_bar_values.count)
            make_second_bar(this, i, inside, button);
    }
    if (has_progress_bar() && progress_item != -1)
        show_progress_bar(progress_item, progress_whole, progress_left);
}
