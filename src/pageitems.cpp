// The pages of items (src/pages.h, ItemPage): their items' texts, tips,
// meshes and bars filled again, and their arrows and room (0x4e5790 to
// 0x4ed490; Lost Souls' 0x4e4fa0 to 0x4ecc50)
#include <windows.h>
#include <string.h>
#include "pagetools.h"
#include "widgets.h"
#include "window.h"

extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" int DAT_0078143c;            // the console's: the pictures looked at as these say
extern "C" float DAT_00746554;
extern "C" float DAT_00746558;
extern "C" float DAT_0074655c;
extern "C" float DAT_00746560;
extern "C" float DAT_00781440;
extern "C" float g_screen_scale;        // the interface's scale
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look,
                                   int most, int a);
extern "C" const char g_empty_text[];   // an empty text
extern "C" const WCHAR g_empty_wide_text[];  // and one of UTF-16

// Whether its tips are on: it's the page shown, and the statistics aren't
// open, or don't matter to it
#define TIPS_ON (tabs()->current() && tabs()->current() == this && (!DAT_00781454 || FUN_0071f1df_s57()))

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
    if (FUN_0071f1df()) {                                                      \
        line.ref(&field_c0.elements[item]);                                    \
        wrap_text(&line, field_240 * 2, g_looks[19], -1, 0);                   \
        tip.append(line.buffer->text);                                         \
    }                                                                          \
    A_LINE(field_e8, item, FUN_0071f1df_s42, FUN_0071f1df_s43, FUN_0071f1df_s44)    \
    A_LINE(field_fc, item, FUN_0071f1df_s45, FUN_0071f1df_s46, FUN_0071f1df_s47)

// A tip made with new_tip() first: its text and its button are looked up after that
static __forceinline void open_tip(ControlTip *tip, const WCHAR *text, MeshButton *button, int on)
{
    tip->FUN_0063a7c0(text, button, 0, 0, 0);
    if (!on)
        tip->FUN_0063ac10(0);
}

// --- its arrows and its room ------------------------------------------------

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// Its arrows made at the end of its room, as big as a whole number of the
// pieces of their looks; then how many items there's room for, and how big
int ItemPage::FUN_004e5790(const RECT *rect)
{
    RECT place = { 0, 0, 0, 0 };
    if (rect->right - rect->left > rect->bottom - rect->top)
        field_94 = 1;
    else
        field_94 = 0;
    int width, height;
    if (field_94) {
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
    if (field_94) {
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
    field_a0 = new_button();
    field_a0->make_button(g_empty_text, 0x90000000, &place, this, 0x6010, look);
    if (field_94) {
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
    field_a4 = new_button();
    field_a4->make_button(g_empty_text, 0x90000000, &place, this, 0x6011, look);
    items_place.left = rect->left;
    if (field_94) {
        items_place.right = rect->right - width;
        items_place.top = rect->top;
        items_place.bottom = rect->bottom;
    } else {
        items_place.right = rect->right;
        items_place.top = rect->top;
        items_place.bottom = rect->bottom - height;
    }
    if (field_94) {
        items_place.left += (int)(g_screen_scale * 4.0f) / 2;
        items_place.right += (int)(g_screen_scale * -4.0f);
    } else {
        items_place.top += (int)(g_screen_scale * 4.0f) / 2;
        items_place.bottom += (int)(g_screen_scale * -4.0f);
    }
    FUN_00547ac0(&items_place);
    field_b8 = items_place.left - rect->left;
    field_bc = items_place.top - rect->top;
    if (field_94) {
        int each = items_place.bottom - (int)(g_screen_scale * -4.0f) - items_place.top;
        items_shown = (items_place.right - (int)(g_screen_scale * 4.0f) - items_place.left) / each;
        if (!items_shown)
            items_shown = 1;
        field_22c = ((1 - items_shown) * (int)(g_screen_scale * 4.0f) + items_place.right - items_place.left)
            / items_shown;
        field_230 = items_place.bottom - items_place.top;
        if (field_22c > field_230 * 5 / 4)
            field_22c = field_230 * 5 / 4;
    } else {
        int gap = (int)(g_screen_scale * -4.0f);
        items_shown = (items_place.bottom - items_place.top + gap) / (items_place.right - gap - items_place.left);
        if (!items_shown)
            items_shown = 1;
        field_22c = items_place.right - items_place.left;
        field_230 = ((1 - items_shown) * (int)(g_screen_scale * 4.0f) - items_place.top + items_place.bottom)
            / items_shown;
        if (field_230 > field_22c * 5 / 4)
            field_230 = field_22c * 5 / 4;
    }
    field_240 = field_22c;
    item_count = 0;
    first_item = 0;
    return 1;
}

// --- its items --------------------------------------------------------------

// One item's button: pressed or not, its meshes, made the first time it's
// shown, and how they're looked at
#define SHOW_MESHES(i)                                                         \
    if (FUN_0071f1df_s49())                                                    \
        item_buttons.elements[i]->set_checked(field_110.elements[first_item + i]); \
    if (!field_180.elements[first_item + i]) {                                 \
        const Type_004e4970 *&shown = field_16c.elements[first_item + i];      \
        shown =                                                                \
            FUN_0071f1df_s55(first_item + i, &field_158.elements[(first_item + i) * 9]); \
        field_180.elements[first_item + i] = 1;                                \
    }                                                                          \
    MeshButton *&shown_button = item_buttons.elements[i];                      \
    Mesh **meshes = field_158.elements;                                        \
    if (DAT_0078143c)                                                          \
        shown_button->FUN_0062ec80(                                            \
            &meshes[(first_item + i) * 9], FUN_0071f1df_s56(first_item + i),   \
            DAT_0074655c, DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);\
    else {                                                                     \
        const Type_004e4970 *look = field_16c.elements[first_item + i];        \
        if (look)                                                              \
            shown_button->FUN_0062ec80(                                        \
                &meshes[(first_item + i) * 9], FUN_0071f1df_s56(first_item + i),\
                look->field_0[2], look->field_0[0], look->field_0[1], look->field_0[3],\
                look->field_0[4]);                                             \
        else                                                                   \
            shown_button->FUN_0062ec80(                                        \
                &meshes[(first_item + i) * 9], FUN_0071f1df_s56(first_item + i),\
                2.0f, 0.0f, 0.0f, 0.0f, 1.0f);                                 \
    }

// Its second and third texts, where they aren't in its tip, and its bars:
// hidden below 0
#define SHOW_TEXTS_AND_BARS(i)                                                 \
    if (FUN_0071f1df_s42() && !(g_items_have_tips && FUN_0071f1df_s43()))      \
        field_1bc.elements[i]->set_text(&field_e8.elements[first_item + i]);   \
    if (FUN_0071f1df_s45() && !(g_items_have_tips && FUN_0071f1df_s46()))      \
        field_1d0.elements[i]->set_text(&field_fc.elements[first_item + i]);   \
    if (FUN_0071f1df_s58() && i < field_1f8.count) {                           \
        if (field_124.elements[first_item + i] < 0)                            \
            field_1f8.elements[i]->set_shown(0);                               \
        else {                                                                 \
            field_1f8.elements[i]->set_shown(5);                               \
            field_1f8.elements[i]->set_value(field_124.elements[first_item + i]);       \
        }                                                                      \
    }                                                                          \
    if (FUN_0071f1df_s59() && i < field_20c.count) {                           \
        if (field_138.elements[first_item + i] < 0)                            \
            field_20c.elements[i]->set_shown(0);                               \
        else {                                                                 \
            field_20c.elements[i]->set_shown(5);                               \
            field_20c.elements[i]->set_value(field_138.elements[first_item + i]);       \
        }                                                                      \
    }

STATIC_TEXT(DAT_00781130, FUN_004e77d0)
STATIC_TEXT(DAT_0078112c, FUN_004e77a0)
STATIC_TEXT(DAT_00781128, FUN_004e7770)
STATIC_TEXT(DAT_00781124, FUN_004e7740)
STATIC_TEXT(DAT_00781120, FUN_004e7710)
extern "C" BYTE DAT_00781134;

// Its items shown from the first again
void ItemPage::FUN_004e6bb0()
{
    int on = 0;
    if (g_items_have_tips) {
        on = TIPS_ON;
        CLOSE_TIPS_CALLED(item_tips)
    }
    for (int i = 0; i < items_shown; i++) {
        SHOW_MESHES(i)
        if (g_items_have_tips) {
            START_STATIC(DAT_00781130, DAT_00781134, 1, FUN_004e77d0)
            START_STATIC(DAT_0078112c, DAT_00781134, 2, FUN_004e77a0)
            WideText &tip = DAT_00781130;
            WideText &line = DAT_0078112c;
            TIP_TEXT(first_item + i)
            ControlTip *made = new_tip();
            open_tip(made, tip.buffer->text, item_buttons.elements[i], on);
            item_tips.add_window(made);
        }
        if (FUN_0071f1df_s65() && first_item + i < field_d4.count
            && field_d4.elements[first_item + i].buffer->length) {
            START_STATIC(DAT_00781128, DAT_00781134, 4, FUN_004e7770)
            DAT_00781128.ref(&field_d4.elements[first_item + i]);
            wrap_text(&DAT_00781128, field_240, g_looks[52], -1, 1);
            item_names.elements[i]->set_text(&DAT_00781128);
        } else if (!g_items_have_tips || !FUN_0071f1df()) {
            START_STATIC(DAT_00781124, DAT_00781134, 8, FUN_004e7740)
            DAT_00781124.ref(&field_c0.elements[first_item + i]);
            wrap_text(&DAT_00781124, field_240, g_looks[52], -1, 0);
            item_names.elements[i]->set_text(&DAT_00781124);
        } else if (FUN_0071f1df_s65() && i < item_names.count && item_names.elements[i]) {
            START_STATIC(DAT_00781120, DAT_00781134, 0x10, FUN_004e7710)
            item_names.elements[i]->get_text(&DAT_00781120);
            if (DAT_00781120.buffer->length) {
                WideText empty;
                empty.init();
                item_names.elements[i]->set_text(&empty);
                empty.release();
            }
        }
        SHOW_TEXTS_AND_BARS(i)
    }
    if (FUN_0071f1df_s48() && field_14c != -1)
        FUN_004eccd0(field_14c, field_150, field_154);
}

STATIC_TEXT(DAT_00781118, FUN_004e8530)
STATIC_TEXT(DAT_00781114, FUN_004e8500)
STATIC_TEXT(DAT_00781110, FUN_004e84d0)
STATIC_TEXT(DAT_0078110c, FUN_004e84a0)
extern "C" BYTE DAT_0078111c;

// Its items filled again: shown from where it was, as far as there are items
void ItemPage::FUN_004e7800()
{
    if (item_count - field_23c < items_shown) {
        field_23c = item_count - items_shown;
        if (field_23c < 0)
            field_23c = 0;
    }
    if (field_23c != first_item) {
        first_item = field_23c;
        int on = 0;
        if (g_items_have_tips) {
            on = TIPS_ON;
            CLOSE_TIPS_BY(item_tips, FUN_006cde90())
        }
        int count = items_shown;
        if (first_item + count >= item_count)
            count = item_count - first_item;
        for (int i = 0; i < count; i++) {
            SHOW_MESHES(i)
            if (g_items_have_tips) {
                START_STATIC(DAT_00781118, DAT_0078111c, 1, FUN_004e8530)
                START_STATIC(DAT_00781114, DAT_0078111c, 2, FUN_004e8500)
                WideText &tip = DAT_00781118;
                WideText &line = DAT_00781114;
                TIP_TEXT(first_item + i)
                ControlTip *made = new_tip();
                open_tip(made, tip.buffer->text, item_buttons.elements[i], on);
                item_tips.add_window(made);
            }
            if (FUN_0071f1df_s65() && first_item + i < field_d4.count
                && field_d4.elements[first_item + i].buffer->length) {
                START_STATIC(DAT_00781110, DAT_0078111c, 4, FUN_004e84d0)
                DAT_00781110.ref(&field_d4.elements[first_item + i]);
                wrap_text(&DAT_00781110, field_240, g_looks[52], -1, 1);
                item_names.elements[i]->set_text(&DAT_00781110);
            } else if (!g_items_have_tips || !FUN_0071f1df()) {
                WideText name;
                name.init();
                name.ref(&field_c0.elements[first_item + i]);
                wrap_text(&name, field_240, g_looks[52], -1, 0);
                item_names.elements[i]->set_text(&name);
                name.release();
            } else if (FUN_0071f1df_s65() && i < item_names.count && item_names.elements[i]) {
                START_STATIC(DAT_0078110c, DAT_0078111c, 8, FUN_004e84a0)
                item_names.elements[i]->get_text(&DAT_0078110c);
                if (DAT_0078110c.buffer->length) {
                    WideText empty;
                    empty.init();
                    item_names.elements[i]->set_text(&empty);
                    empty.release();
                }
            }
            SHOW_TEXTS_AND_BARS(i)
        }
        if (FUN_0071f1df_s48() && field_14c != -1)
            FUN_004eccd0(field_14c, field_150, field_154);
    }
    enable_arrows();
}

STATIC_TEXT(DAT_007810dc, FUN_004ec250)
STATIC_TEXT(DAT_007810d8, FUN_004ec220)
STATIC_TEXT(DAT_007810d4, FUN_004ec1f0)
STATIC_TEXT(DAT_007810d0, FUN_004ec1c0)
STATIC_TEXT(DAT_007810cc, FUN_004ec190)
extern "C" BYTE DAT_007810e0;

// An item's name changed: under its button, or in its tip
void ItemPage::FUN_004eb8f0(int index, WideText *text)
{
    if (index >= field_c0.count)
        return;
    int on = g_items_have_tips && TIPS_ON;
    field_c0.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item
        || index - first_item >= item_buttons.count)
        return;
    if (FUN_0071f1df_s42() && index >= field_e8.count)
        return;
    if (FUN_0071f1df_s45() && index >= field_fc.count)
        return;
    MeshButton *button = item_buttons.elements[index - first_item];
    if (g_items_have_tips) {
        if (index - first_item < item_tips.count && item_tips.elements[index - first_item]
            && item_tips.elements[index - first_item]->FUN_00546c50_s3()) {
            item_tips.elements[index - first_item]->FUN_0063aa60();
            let_go(item_tips.elements[index - first_item]);
        }
        START_STATIC(DAT_007810dc, DAT_007810e0, 1, FUN_004ec250)
        START_STATIC(DAT_007810d8, DAT_007810e0, 2, FUN_004ec220)
        WideText &tip = DAT_007810dc;
        WideText &line = DAT_007810d8;
        tip.assign(g_empty_wide_text);
        if (FUN_0071f1df()) {
            line.ref(text);
            wrap_text(&line, field_240 * 2, g_looks[19], -1, 0);
            tip.append(line.buffer->text);
        }
        A_LINE(field_e8, index, FUN_0071f1df_s42, FUN_0071f1df_s43, FUN_0071f1df_s44)
        A_LINE(field_fc, index, FUN_0071f1df_s45, FUN_0071f1df_s46, FUN_0071f1df_s47)
        ControlTip *made = new_tip();
        open_tip(made, tip.buffer->text, button, on);
        assign_window(item_tips.elements[index - first_item], made);
    }
    if (FUN_0071f1df_s65() && index < field_d4.count
        && field_d4.elements[index].buffer->length) {
        START_STATIC(DAT_007810d4, DAT_007810e0, 4, FUN_004ec1f0)
        DAT_007810d4.ref(&field_d4.elements[index]);
        wrap_text(&DAT_007810d4, field_240, g_looks[52], -1, 1);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&DAT_007810d4);
    } else if (!g_items_have_tips || !FUN_0071f1df()) {
        START_STATIC(DAT_007810d0, DAT_007810e0, 8, FUN_004ec1c0)
        DAT_007810d0.ref(text);
        wrap_text(&DAT_007810d0, field_240, g_looks[52], -1, 0);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&DAT_007810d0);
    } else if (FUN_0071f1df_s65() && index - first_item < item_names.count
               && item_names.elements[index - first_item]) {
        START_STATIC(DAT_007810cc, DAT_007810e0, 0x10, FUN_004ec190)
        item_names.elements[index - first_item]->get_text(&DAT_007810cc);
        if (DAT_007810cc.buffer->length) {
            WideText empty;
            empty.init();
            item_names.elements[index - first_item]->set_text(&empty);
            empty.release();
        }
    }
}

STATIC_TEXT(DAT_007810a8, FUN_004ecca0)
STATIC_TEXT(DAT_007810a4, FUN_004ecc70)
extern "C" BYTE DAT_007810ac;

// Its third text changed: beside its button, or in its tip
void ItemPage::FUN_004ec680(int index, WideText *text)
{
    field_fc.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item)
        return;
    if (!g_items_have_tips || !FUN_0071f1df_s46()) {
        field_1d0.elements[index - first_item]->set_text(&field_fc.elements[index]);
        return;
    }
    int on = TIPS_ON;
    if (item_tips.elements[index - first_item]
        && item_tips.elements[index - first_item]->FUN_00546c50_s3())
        item_tips.elements[index - first_item]->FUN_0063aa60();
    let_go(item_tips.elements[index - first_item]);
    START_STATIC(DAT_007810a8, DAT_007810ac, 1, FUN_004ecca0)
    START_STATIC(DAT_007810a4, DAT_007810ac, 2, FUN_004ecc70)
    WideText &tip = DAT_007810a8;
    WideText &line = DAT_007810a4;
    TIP_TEXT(index)
    ControlTip *made = new_tip();
    open_tip(made, tip.buffer->text, item_buttons.elements[index - first_item], on);
    assign_window(item_tips.elements[index - first_item], made);
}

STATIC_TEXT(DAT_0078109c, FUN_004edc80)
STATIC_TEXT(DAT_00781098, FUN_004edc50)
extern "C" BYTE DAT_007810a0;

// Its tips made again
void ItemPage::FUN_004ed490()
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
        START_STATIC(DAT_0078109c, DAT_007810a0, 1, FUN_004edc80)
        START_STATIC(DAT_00781098, DAT_007810a0, 2, FUN_004edc50)
        WideText &tip = DAT_0078109c;
        WideText &line = DAT_00781098;
        TIP_TEXT(i)
        ControlTip *made = new_tip();
        open_tip(made, tip.buffer->text, item_buttons.elements[i - first_item], on);
        ADD_TIP(item_tips, made)
    }
}

// --- an item added -----------------------------------------------------------

extern "C" float DAT_00746564;
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;

STATIC_TEXT(DAT_007810f0, FUN_004eb8c0)
STATIC_TEXT(DAT_007810ec, FUN_004eb890)
STATIC_TEXT(DAT_007810e8, FUN_004eb860)
STATIC_TEXT(DAT_007810e4, FUN_004eb830)
extern "C" BYTE DAT_007810f4;

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

static __forceinline void add_string(Strings &texts, const WideText *text)
{
    const WCHAR *chars = text->buffer->text;
    int index = texts.count;
    ((LSClass_0074facc *)&texts)->FUN_004095a0(index + 1, -1, 1);
    texts.elements[index].assign(chars);
}

// The line of a second or third text, on a line of its own
#define LINE_ADDED(text_, has, in_tip, line_of)                                \
    if (has() && in_tip() && text_->buffer->length) {                          \
        if (DAT_007810f0.buffer->length)                                       \
            DAT_007810f0.append((WCHAR)'\n');                                  \
        line_of(text_, &DAT_007810ec);                                         \
        DAT_007810f0.append(DAT_007810ec.buffer->text);                        \
    }

// The second bar of an item added
static __forceinline void add_second_bar(ItemPage *page, int value_2, const RECT &inside,
                                         MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->FUN_0071f1df()) {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->FUN_0071f1df_s58())
            beside = page->FUN_0071f1df_s62()->height - (int)(g_screen_scale * -2.0f);
        place.top = inside.top - (int)(g_screen_scale * -2.0f) + beside;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->FUN_0071f1df_s58())
            beside = page->FUN_0071f1df_s62()->height - (int)(g_screen_scale * -2.0f);
        int height = page->FUN_0071f1df_s62()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height - beside + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->FUN_0071f1df_s63()->height + place.top;
    bar->FUN_00630a10(value_2 < 0 ? 0x80800000 : 0x90800000, &place, button->field_84,
                      page->item_count + 0x647f, page->FUN_0071f1df_s63());
    bar->set_range(0, 100);
    if (value_2 >= 0)
        bar->set_value(value_2);
    int index = page->field_20c.count;
    page->field_20c.set_size(index + 1);
    page->field_20c.elements[index] = bar;
}

// How far it is, as a bar
static __forceinline void add_first_bar(ItemPage *page, int value, const RECT &inside,
                                        MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->FUN_0071f1df()) {
        int margin = (int)(g_screen_scale * -2.0f);
        place.left = inside.left - margin;
        place.top = inside.top - margin;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int height = page->FUN_0071f1df_s62()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->FUN_0071f1df_s62()->height + place.top;
    bar->FUN_00630a10(value < 0 ? 0x80800000 : 0x90800000, &place, button->field_84,
                      page->item_count + 0x63ff, page->FUN_0071f1df_s62());
    bar->set_range(0, 100);
    if (value >= 0)
        bar->set_value(value);
    page->field_1f8.add(bar);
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
    label->make_text(third->buffer->text, 0x90000002, &line, button->field_84,
                     page->item_count + 0x637f, g_looks[52]);
    page->field_1d0.add(label);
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
    label->make_text(second->buffer->text, 0x90000000, &line, button->field_84,
                     page->item_count + 0x62ff, g_looks[52]);
    page->field_1bc.add(label);
}

// Its name, or the text its page gives it instead
static __forceinline void add_name(ItemPage *page, WideText *name, WideText *tip,
                                   const RECT &inside, const SIZE &size, MeshButton *button)
{
    RECT line;
    if (page->FUN_0071f1df_s65() && tip->buffer->length) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        START_STATIC(DAT_007810e8, DAT_007810f4, 4, FUN_004eb860)
        DAT_007810e8.ref(tip);
        wrap_text(&DAT_007810e8, page->field_240, g_looks[52], -1, 1);
        const wchar_t *text = DAT_007810e8.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c
                             : 0x9000000c, &line, button->field_84,
                         page->item_count + 0x627f, g_looks[52]);
        page->item_names.add(label);
    } else if (!g_items_have_tips || !page->FUN_0071f1df()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        START_STATIC(DAT_007810e4, DAT_007810f4, 8, FUN_004eb830)
        DAT_007810e4.ref(name);
        wrap_text(&DAT_007810e4, page->field_240, g_looks[52], -1, 0);
        const wchar_t *text = DAT_007810e4.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c
                             : 0x9000000c, &line, button->field_84,
                         page->item_count + 0x627f, g_looks[52]);
        page->item_names.add(label);
    } else if (page->FUN_0071f1df_s65()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        WideText empty;
        empty.init();
        label->make_text(empty.buffer->text, page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c,
                         &line, button->field_84, page->item_count + 0x627f, g_looks[52]);
        empty.release();
        page->item_names.add(label);
    }
}

// An item added: what it is kept, and if there's room for it to be shown its
// button, its texts, its tip and its bars made. value and value_2: its bars',
// hidden below 0
int ItemPage::FUN_004ea200(WideText *name, WideText *second,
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
    room.left = field_b8 + all.left;
    room.right = items_place.right - items_place.left + room.left;
    room.top = field_bc + all.top;
    room.bottom = items_place.bottom - items_place.top + room.top;

    field_110.add(0);
    add_string(field_c0, name);
    if (FUN_0071f1df_s65())
        add_string(field_d4, tip);
    if (FUN_0071f1df_s42())
        add_string(field_e8, second);
    if (FUN_0071f1df_s45())
        add_string(field_fc, third);
    if (FUN_0071f1df_s58())
        field_124.add(value);
    if (FUN_0071f1df_s59())
        field_138.add(value_2);
    for (int i = 9; i; i--) {
        int index = field_158.count;
        field_158.FUN_005259a0(index + 1, -1, 1);
        Mesh *&slot = field_158.elements[index];
        Mesh *old = slot;
        slot = 0;
        if (old)
            old->release_reference();
    }
    field_16c.add(0);
    field_180.add(0);
    item_count++;
    if (item_count > items_shown)
        return item_count - 1;

    RECT place = { 0, 0, 0, 0 };
    RECT inside = { 0, 0, 0, 0 };
    RECT line = { 0, 0, 0, 0 };
    SIZE size = LS_00678500(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    int number = item_count - 1;
    if (number < 0)
        number = 0;
    if (!field_94) {
        place.left = (room.right - field_22c - room.left) / 2 + room.left;
        place.top = (field_230 - (int)(g_screen_scale * -4.0f)) * number + room.top;
        place.right = field_22c + place.left;
        place.bottom = field_230 + place.top;
    } else {
        place.left = (field_22c - (int)(g_screen_scale * -4.0f)) * number + room.left;
        place.right = field_22c + place.left;
        place.top = (room.bottom - field_230 - room.top) / 2 + room.top;
        place.bottom = field_230 + place.top;
    }
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->FUN_0062e490(FUN_0071f1df_s49() ? 0x90001003 : 0x90000000, &place, this,
                         item_count + 0x61ff, 0);
    const Type_004e4970 *&shown = field_16c.elements[item_count - 1];
    shown = FUN_0071f1df_s55(item_count - 1, &field_158.elements[(item_count - 1) * 9]);
    field_180.elements[item_count - 1] = 1;
    Mesh **meshes = field_158.elements;
    if (DAT_0078143c)
        button->FUN_0062ec80(&meshes[(item_count - 1) * 9],
                             FUN_0071f1df_s56(item_count - 1), DAT_0074655c, DAT_00746554,
                             DAT_00746558, DAT_00781440, DAT_00746560);
    else {
        const Type_004e4970 *look = field_16c.elements[item_count - 1];
        if (look)
            button->FUN_0062ec80(&meshes[(item_count - 1) * 9],
                                 FUN_0071f1df_s56(item_count - 1), look->field_0[2],
                                 look->field_0[0], look->field_0[1], look->field_0[3],
                                 look->field_0[4]);
        else
            button->FUN_0062ec80(&meshes[(item_count - 1) * 9],
                                 FUN_0071f1df_s56(item_count - 1), 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    if (DAT_0078143c)
        button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        button->FUN_0062ed00(FUN_0071f1df_s54(item_count - 1), 0.0f, 0.0f);
    item_buttons.add(button);
    button->place_inside_frame(&inside);

    if (g_items_have_tips) {
        START_STATIC(DAT_007810f0, DAT_007810f4, 1, FUN_004eb8c0)
        START_STATIC(DAT_007810ec, DAT_007810f4, 2, FUN_004eb890)
        DAT_007810f0.assign(g_empty_wide_text);
        if (FUN_0071f1df()) {
            DAT_007810ec.ref(name);
            wrap_text(&DAT_007810ec, field_240 * 2, g_looks[19], -1, 0);
            DAT_007810f0.append(DAT_007810ec.buffer->text);
        }
        LINE_ADDED(second, FUN_0071f1df_s42, FUN_0071f1df_s43, FUN_0071f1df_s44)
        LINE_ADDED(third, FUN_0071f1df_s45, FUN_0071f1df_s46, FUN_0071f1df_s47)
        ControlTip *made = new_tip();
        open_tip(made, DAT_007810f0.buffer->text, button, on);
        item_tips.add_window(made);
    }

    // Its name, or the text its page gives it instead
    add_name(this, name, tip, inside, size, button);

    if (FUN_0071f1df_s42() && !(g_items_have_tips && FUN_0071f1df_s43()))
        add_left_text(this, second, inside, size, button);
    if (FUN_0071f1df_s45() && !(g_items_have_tips && FUN_0071f1df_s46()))
        add_right_text(this, third, inside, size, button);

    if (FUN_0071f1df_s58() && FUN_0071f1df_s62())
        add_first_bar(this, value, inside, button);
    if (FUN_0071f1df_s59() && FUN_0071f1df_s63() && (!FUN_0071f1df_s58() || FUN_0071f1df_s62()))
        add_second_bar(this, value_2, inside, button);
    return item_count - 1;
}

// --- its controls made again -------------------------------------------------

STATIC_TEXT(DAT_00781104, FUN_004ea1d0)
STATIC_TEXT(DAT_00781100, FUN_004ea1a0)
STATIC_TEXT(DAT_007810fc, FUN_004ea170)
STATIC_TEXT(DAT_007810f8, FUN_004ea140)
extern "C" BYTE DAT_00781108;

// The second bar, beside the first at the top or above it at the bottom
static __forceinline void make_second_bar(ItemPage *page, int i, const RECT &inside,
                                          MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->FUN_0071f1df()) {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->FUN_0071f1df_s58())
            beside = page->FUN_0071f1df_s62()->height - (int)(g_screen_scale * -2.0f);
        place.top = inside.top - (int)(g_screen_scale * -2.0f) + beside;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int beside = 0;
        if (page->FUN_0071f1df_s58())
            beside = page->FUN_0071f1df_s62()->height - (int)(g_screen_scale * -2.0f);
        int height = page->FUN_0071f1df_s62()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height - beside + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->FUN_0071f1df_s63()->height + place.top;
    bar->FUN_00630a10(page->field_138.elements[i] < 0 ? 0x80800000 : 0x90800000, &place,
                      button->field_84, i - page->first_item + 0x6480, page->FUN_0071f1df_s63());
    bar->set_range(0, 100);
    if (page->field_138.elements[i] >= 0)
        bar->set_value(page->field_138.elements[i]);
    int index = page->field_20c.count;
    page->field_20c.set_size(index + 1);
    page->field_20c.elements[index] = bar;
}

// How far it is, as a bar
static __forceinline void make_first_bar(ItemPage *page, int i, const RECT &inside,
                                         MeshButton *button)
{
    RECT place;
    ProgressBar *bar = new_bar();
    if (g_items_have_tips && page->FUN_0071f1df()) {
        int margin = (int)(g_screen_scale * -2.0f);
        place.left = inside.left - margin;
        place.top = inside.top - margin;
    } else {
        place.left = inside.left - (int)(g_screen_scale * -2.0f);
        int height = page->FUN_0071f1df_s62()->height;
        place.top = (int)(g_screen_scale * -2.0f) - height + inside.bottom;
    }
    place.right = (inside.right - inside.left) * 2 / 3 + place.left;
    place.bottom = page->FUN_0071f1df_s62()->height + place.top;
    bar->FUN_00630a10(page->field_124.elements[i] < 0 ? 0x80800000 : 0x90800000, &place,
                      button->field_84, i - page->first_item + 0x6400, page->FUN_0071f1df_s62());
    bar->set_range(0, 100);
    if (page->field_124.elements[i] >= 0)
        bar->set_value(page->field_124.elements[i]);
    page->field_1f8.add(bar);
}

// A text at the lower right
static __forceinline void make_right_text(ItemPage *page, int i, const RECT &inside,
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
    label->make_text(page->field_fc.elements[i].buffer->text, 0x90000002, &line,
                     button->field_84, i - page->first_item + 0x6380, g_looks[52]);
    page->field_1d0.add(label);
}

// A text at the lower left
static __forceinline void make_left_text(ItemPage *page, int i, const RECT &inside,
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
    label->make_text(page->field_e8.elements[i].buffer->text, 0x90000000, &line,
                     button->field_84, i - page->first_item + 0x6300, g_looks[52]);
    page->field_1bc.add(label);
}

// Its name, or the text its page gives it instead
static __forceinline void make_name(ItemPage *page, int i, const RECT &inside, const SIZE &size,
                                    MeshButton *button)
{
    RECT line;
    if (page->FUN_0071f1df_s65() && i < page->field_d4.count
        && page->field_d4.elements[i].buffer->length) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        START_STATIC(DAT_007810fc, DAT_00781108, 4, FUN_004ea170)
        DAT_007810fc.ref(&page->field_d4.elements[i]);
        wrap_text(&DAT_007810fc, page->field_240, g_looks[52], -1, 1);
        const wchar_t *text = DAT_007810fc.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->field_84, i - page->first_item + 0x6280, g_looks[52]);
        page->item_names.add(label);
    } else if (!g_items_have_tips || !page->FUN_0071f1df()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        START_STATIC(DAT_007810f8, DAT_00781108, 8, FUN_004ea140)
        DAT_007810f8.ref(&page->field_c0.elements[i]);
        wrap_text(&DAT_007810f8, page->field_240, g_looks[52], -1, 0);
        const wchar_t *text = DAT_007810f8.buffer->text;
        label->make_text(text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->field_84, i - page->first_item + 0x6280, g_looks[52]);
        page->item_names.add(label);
    } else if (page->FUN_0071f1df_s65()) {
        line.left = inside.left;
        line.right = inside.right;
        line.top = inside.top;
        line.bottom = inside.top + size.cy * 4;
        TextControl *label = new_label();
        page->field_240 = inside.right - inside.left;
        WideText empty;
        empty.init();
        label->make_text(empty.buffer->text,
                         page->FUN_0071f1df_s64() ? 0x9080000c : 0x9000000c, &line,
                         button->field_84, i - page->first_item + 0x6280, g_looks[52]);
        empty.release();
        page->item_names.add(label);
    }
}

// The controls of the items it shows closed, and made again: buttons, texts,
// tips and bars
void ItemPage::FUN_004e8a80()
{
    item_names.close_all();
    if (FUN_0071f1df_s42())
        field_1bc.close_all();
    if (FUN_0071f1df_s45())
        field_1d0.close_all();
    if (FUN_0071f1df_s58() || FUN_0071f1df_s60())
        field_1f8.close_all();
    if (FUN_0071f1df_s59() || FUN_0071f1df_s61())
        field_20c.close_all();
    CLOSE_TIPS_BY(item_tips, FUN_006cde90())
    if (field_220) {
        field_220->close();
        field_220 = 0;
        field_224 = -1;
    }
    item_buttons.close_all();

    RECT all = { 0, 0, 0, 0 };
    int on = 0;
    if (g_items_have_tips)
        on = TIPS_ON;
    Window *window = tabs() ? (Window *)tabs() : this;
    window->place_inside_frame(&all);
    RECT room;
    room.left = field_b8 + all.left;
    room.right = items_place.right - items_place.left + room.left;
    room.top = field_bc + all.top;
    room.bottom = items_place.bottom - items_place.top + room.top;

    int end = items_shown + first_item;
    if (end >= item_count)
        end = item_count;
    for (int i = first_item; i < end; i++) {
        if (!field_180.elements[i]) {
            const Type_004e4970 *&shown = field_16c.elements[i];
            shown = FUN_0071f1df_s55(i, &field_158.elements[i * 9]);
            field_180.elements[i] = 1;
        }
        RECT place = { 0, 0, 0, 0 };
        RECT inside = { 0, 0, 0, 0 };
        RECT line = { 0, 0, 0, 0 };
        SIZE size = LS_00678500(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
        if (field_94) {
            place.left = (field_22c - (int)(g_screen_scale * -4.0f)) * (i - first_item) + room.left;
            place.right = field_22c + place.left;
            place.top = (room.bottom - field_230 - room.top) / 2 + room.top;
            place.bottom = field_230 + place.top;
        } else {
            place.left = (room.right - field_22c - room.left) / 2 + room.left;
            place.right = field_22c + place.left;
            place.top = (field_230 - (int)(g_screen_scale * -4.0f)) * (i - first_item) + room.top;
            place.bottom = field_230 + place.top;
        }
        MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
        button = button ? button->construct() : 0;
        button->FUN_0062e490(FUN_0071f1df_s49() ? 0x90001003 : 0x90000000, &place, this,
                             i - first_item + 0x6200, 0);
        if (FUN_0071f1df_s49())
            button->set_checked(field_110.elements[i]);
        Mesh **meshes = field_158.elements;
        if (DAT_0078143c)
            button->FUN_0062ec80(&meshes[i * 9], FUN_0071f1df_s56(i), DAT_0074655c,
                                 DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);
        else {
            const Type_004e4970 *look = field_16c.elements[i];
            if (look)
                button->FUN_0062ec80(&meshes[i * 9], FUN_0071f1df_s56(i),
                                     look->field_0[2], look->field_0[0], look->field_0[1],
                                     look->field_0[3], look->field_0[4]);
            else
                button->FUN_0062ec80(&meshes[i * 9], FUN_0071f1df_s56(i), 2.0f, 0.0f,
                                     0.0f, 0.0f, 1.0f);
        }
        if (DAT_0078143c)
            button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
        else
            button->FUN_0062ed00(FUN_0071f1df_s54(i), 0.0f, 0.0f);
        item_buttons.add(button);
        button->place_inside_frame(&inside);

        if (g_items_have_tips) {
            START_STATIC(DAT_00781104, DAT_00781108, 1, FUN_004ea1d0)
            START_STATIC(DAT_00781100, DAT_00781108, 2, FUN_004ea1a0)
            WideText &tip = DAT_00781104;
            WideText &line = DAT_00781100;
            TIP_TEXT(i)
            ControlTip *made = new_tip();
            open_tip(made, tip.buffer->text, item_buttons.elements[i - first_item], on);
            item_tips.add_window(made);
        }

        // Its name, or the text its page gives it instead
        make_name(this, i, inside, size, button);

        if (FUN_0071f1df_s42() && !(g_items_have_tips && FUN_0071f1df_s43()))
            make_left_text(this, i, inside, size, button);
        if (FUN_0071f1df_s45() && !(g_items_have_tips && FUN_0071f1df_s46()))
            make_right_text(this, i, inside, size, button);

        if (FUN_0071f1df_s58() && FUN_0071f1df_s62() && i < field_124.count)
            make_first_bar(this, i, inside, button);
        if (FUN_0071f1df_s59() && FUN_0071f1df_s63()
            && (!FUN_0071f1df_s58() || FUN_0071f1df_s62()) && i < field_138.count)
            make_second_bar(this, i, inside, button);
    }
    if (FUN_0071f1df_s48() && field_14c != -1)
        FUN_004eccd0(field_14c, field_150, field_154);
}
