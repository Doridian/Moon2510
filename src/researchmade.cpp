// The researches' two windows made and told what happens: the labs' pages
// (src/dialog.h's Class_00734818, src/researchpages.cpp) and the tree
// (ResearchTree, src/researchtree.cpp), with the tree's places and lines.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "mesh.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"
#include "turnflags.h"

#pragma inline_depth(255)

extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" float DAT_00a3d2dc;          // its height in 480ths
extern "C" int g_mouse_position;        // where the mouse is, in eighths
extern "C" int DAT_00a3d534;
extern "C" unsigned g_turn_flags;
extern "C" int DAT_00781460;            // the button to the other window has a look
extern "C" int LSDAT_007650c0;          // the researches can be stopped here,
extern "C" int LSDAT_007a263c;          // and that button has a look
extern "C" int DAT_00781458;            // the page shown last
extern "C" int DAT_00780bd0;            // the space around a line's controls
extern "C" const char g_empty_text[];   // an empty text
extern "C" const WCHAR g_empty_wide_text[];
extern "C" const WCHAR DAT_00745ccc[];  // the end of a line
extern "C" float DAT_00746564;          // how a mesh turns while DAT_0078143c is set
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one
extern "C" BYTE DAT_00a3d2a5;           // the key
extern "C" int DAT_0075e718;            // the keys that scroll: left,
extern "C" int DAT_0075e71c;            // right,
extern "C" int DAT_0075e720;            // up
extern "C" int DAT_0075e724;            // and down
extern "C" BYTE DAT_00780c0c, DAT_00780b20, DAT_00780bf4, DAT_00780b00, DAT_00780af0;
extern "C" WideText DAT_00780bf0;           // src/gamedialogs.cpp's: the game's paused
extern "C" WideText DAT_00780afc;

extern "C" int is_paused();             // whether the game is paused
extern "C" int commands_are_blocked();
extern "C" int FUN_004913c0();
extern "C" int __stdcall FUN_00483c00(int place, int key);
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_00515150(int time, WideText *out);
extern "C" void __stdcall FUN_00510e00(int state, WideText *out);
extern "C" Window *__stdcall FUN_00668150(int x, int y);
extern "C" void FUN_0050c780();
extern "C" void FUN_00513d80();

static __forceinline int shift() { return (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80); }
static __forceinline int magnitude(int a) { return a < 0 ? -a : a; }

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// All the money of the player's labs
static __forceinline int all_money()
{
    Player *player = g_interface->get_part()->player;
    int money = 0;
    for (int i = 0; i < 4; i++) {
        if (player->field_14c[i] > 0 && player->part_in(i))
            money += player->part_in(i)->money;
    }
    return money;
}

// The queue's entry of an item, or -1
static __forceinline int in_queue(const ResearchQueue *queue, int item)
{
    for (int i = 0; i < queue->count; i++) {
        if (item == queue->elements[i].field_0)
            return i;
    }
    return -1;
}

STATIC_TEXT(DAT_00780c08, FUN_0050c1b0)
STATIC_TEXT(LSDAT_007a1da4, FUN_0050c180)
STATIC_TEXT(LSDAT_007a1da0, LS_0050ce40)
STATIC_TEXT(LSDAT_007a1d9c, LS_0050ce10)
STATIC_TEXT(LSDAT_007a1d98, LS_0050cde0)
STATIC_TEXT(DAT_00780bfc, FUN_0050c120)
STATIC_TEXT(DAT_00780bf8, FUN_0050c0f0)

STATIC_TEXT(DAT_00780b1c, FUN_00512e90)
STATIC_TEXT(LSDAT_007a1cac, FUN_00512e60)
STATIC_TEXT(LSDAT_007a1ca8, FUN_00512e30)
STATIC_TEXT(LSDAT_007a1ca4, FUN_00512e00)
STATIC_TEXT(LSDAT_007a1ca0, FUN_00512dd0)
STATIC_TEXT(LSDAT_007a1c9c, LS_00514040)
STATIC_TEXT(LSDAT_007a1c98, LS_00514010)

#define SAME_TEXT(text, guard, bit, destroyed, key)                                       \
    START_STATIC(text, guard, bit, destroyed)                                             \
    look_up_once(text, key);

// What both windows have over their pages, from the right: the buttons that
// close it, open the other one and stop the researches; the money; whether
// the game is paused. And the title at the left. `area` is what's left
#define MADE(paused_field, procedure, guard, other_text, other_destroyed, other_key, \
             other_look, stopped, stop_text, stop_destroyed, on_text, on_destroyed,       \
             title_text, title_destroyed, title_key, money_text, money_destroyed,         \
             number_text, number_destroyed, money, money_label, paused_text,              \
             paused_destroyed, close_id, other_id, stop_id, title_id, number_id,          \
             paused_id, stop_font, text_font)                                             \
    RECT area = {0, 0, 0, 0};                                                             \
    if (!paused) {                                                                        \
        if (!(g_turn_flags & TURNS_NETWORK) && !is_paused() && FUN_004913c0()) {                      \
            pause_game(1);                                                                \
            paused_field = 1;                                                             \
        } else                                                                            \
            paused_field = 0;                                                             \
    } else                                                                                \
        paused_field = page;                                                              \
    Type_0041dee0 screen;                                                                 \
    screen.FUN_0041dee0(0, 0, g_screen_width, g_screen_height);                           \
    int border = g_looks[0]->width;                                                       \
    area.left = screen.left + magnitude(border) / 2;                                      \
    area.right = screen.right - magnitude(border) / 2;                                    \
    area.top = screen.top + magnitude(border) / 2;                                        \
    area.bottom = screen.bottom - magnitude(border) / 2;                                  \
    DAT_00781454 = 1;                                                                     \
    FUN_0050a480(0);                                                                      \
    FUN_00626f20(0x10000001, &area, 0);                                                   \
    set_procedure(procedure, 0, 1, 1);                                                    \
    area = inner_place();                                                                 \
    RECT at;                                                                              \
    int height = g_looks[45]->height;                                                     \
    int width = g_looks[45]->width;                                                       \
    at.left = area.right - width;                                                         \
    at.top = area.top;                                                                    \
    at.right = area.right;                                                                \
    at.bottom = height + area.top;                                                        \
    new_button()->make_button(g_empty_text, 0x90000000, &at, this, close_id,              \
                              g_looks[45]);                                               \
    int used;                                                                             \
    if (!DAT_00781460) {                                                                  \
        SAME_TEXT(other_text, guard, 1, other_destroyed, other_key)                       \
        int across = measure_text(other_text.chars(), 0,                                  \
                                  g_looks[3]->found_font_called(0), -1, 0).cx             \
            + magnitude(g_looks[3]->width);                                               \
        at.right = at.left - (int)(g_screen_scale + g_screen_scale);                      \
        at.left = at.right - across;                                                      \
        new_button()->LS_00639810(other_text.chars(), 0x90000000, &at, this, other_id,    \
                                  g_looks[3]);                                            \
        used = across - scaled(-2.0f) + width;                                            \
    } else {                                                                              \
        at.right = at.left;                                                               \
        at.left -= width;                                                                 \
        new_button()->make_button(g_empty_text, 0x90000000, &at, this, other_id,          \
                                  g_looks[other_look]);                                   \
        used = width * 2;                                                                 \
    }                                                                                     \
    stopped = g_interface->get_part()->player->field_294;                                 \
    if (LSDAT_007650c0) {                                                                 \
        if (!LSDAT_007a263c) {                                                            \
            START_STATIC(stop_text, guard, 2, stop_destroyed)                             \
            START_STATIC(on_text, guard, 4, on_destroyed)                                 \
            if (!stop_text.buffer->length) {                                              \
                look_up_text(&stop_text, "translatePauseResearching");                    \
                look_up_text(&on_text, "translateResumeResearching");                     \
            }                                                                             \
            WideText text;                                                                \
            text.init();                                                                  \
            if (g_interface->get_part()->player->field_294)                               \
                share_text(text, on_text);                                                \
            else                                                                          \
                share_text(text, stop_text);                                              \
            int on_width = measure_text(on_text.chars(), 0,                               \
                                        g_looks[3]->stop_font(0), -1, 0).cx;              \
            int stop_width = measure_text(stop_text.chars(), 0,                           \
                                          g_looks[3]->stop_font(0), -1, 0).cx;            \
            int across = (on_width > stop_width ? on_width : stop_width)                  \
                + magnitude(g_looks[3]->width);                                           \
            at.right = at.left - (int)(g_screen_scale + g_screen_scale);                  \
            at.left = at.right - across;                                                  \
            new_button()->LS_00639810(text.chars(), 0x90000000, &at, this, stop_id,       \
                                      g_looks[3]);                                        \
            used += across - scaled(-2.0f);                                               \
            drop_text(text);                                                              \
        } else {                                                                          \
            int across = g_looks[37]->width;                                              \
            at.right = at.left - (DAT_00781460 ? 0 : (int)(g_screen_scale + g_screen_scale)); \
            at.left = at.right - across;                                                  \
            new_button()->make_button(g_empty_text, 0x90000000, &at, this, stop_id,       \
                                      g_looks[stopped ? 39 : 37]);                        \
            if (!DAT_00781460)                                                            \
                used += (int)(g_screen_scale + g_screen_scale) + across;                  \
            else                                                                          \
                used += across;                                                           \
        }                                                                                 \
    }                                                                                     \
    int line = g_looks[61]->found_font_first(0)->line();                                  \
    SAME_TEXT(title_text, guard, 8, title_destroyed, title_key)                           \
    int across = measure_text(title_text.chars(), 0,                                      \
                              g_looks[61]->found_font_first(0), -1, 0).cx;                \
    at.left = area.left - scaled(-10.0f);                                                 \
    at.right = across + at.left;                                                          \
    at.top = area.top - scaled(-4.0f);                                                    \
    int below = line + at.top;                                                            \
    at.bottom = below;                                                                    \
    new_label()->make_text(title_text.chars(), 0x90000000, &at, this, title_id,           \
                           g_looks[61]);                                                  \
    SAME_TEXT(money_text, guard, 0x10, money_destroyed, "translateResearchCenterMoney")   \
    int money_width = measure_text(money_text.chars(), 0,                                 \
                                   g_looks[2]->found_font_first(0), -1, 0).cx;            \
    int digits = LS_00678500("7654321", 0, g_looks[2]->found_font_first(0), -1, 0).cx;      \
    at = area;                                                                            \
    at.right = area.right - (int)g_screen_scale - used;                                   \
    at.left = at.right - digits;                                                          \
    at.top += (g_looks[45]->height - g_looks[2]->text_font(0)->line()) / 2;               \
    at.bottom = g_looks[2]->text_font(0)->line() + at.top;                                \
    START_STATIC(number_text, guard, 0x20, number_destroyed)                              \
    money = all_money();                                                                  \
    format_wide(&number_text, L"%d", money);                                              \
    money_label = new_label();                                                            \
    ((TextControl *)money_label)->make_text(number_text.chars(), 0x90000000, &at,         \
                                            this, number_id, g_looks[2]);                 \
    at.right = at.left;                                                                   \
    at.left -= money_width;                                                               \
    new_label()->make_text(money_text.chars(), 0x90000000, &at, this, title_id,           \
                           g_looks[2]);                                                   \
    SAME_TEXT(paused_text, guard, 0x40, paused_destroyed,                                 \
              "translateFullDialogInfoGamePaused")                                        \
    WideText shown;                                                                       \
    shown.init();                                                                         \
    if (is_paused())                                                                      \
        share_text(shown, paused_text);                                                   \
    SIZE size = measure_text(paused_text.chars(), 0,                                      \
                             g_looks[2]->text_font(0), -1, 0);                            \
    if (LSDAT_007650c0 && !LSDAT_007a263c && !DAT_00781460) {                             \
        at.right = area.right;                                                            \
        at.left = area.right - size.cx;                                                   \
        at.top = area.top + 2 + height;                                                   \
        at.bottom = size.cy + at.top;                                                     \
    } else {                                                                              \
        at.right = at.left - scaled(10.0f);                                               \
        at.left = at.right - size.cx;                                                     \
    }                                                                                     \
    new_label()->make_text(shown.chars(), 0x90000000, &at, this, paused_id,               \
                           g_looks[2]);                                                   \
    area.top = below - scaled(-4.0f);

// The label that says whether the game is paused
#define SAY_PAUSED(dialog, id, string, guard, destroyed)                                  \
    Control *control = (Control *)dialog->control(id);                                    \
    if (control) {                                                                        \
        SAME_TEXT(string, guard, 1, destroyed, "translateFullDialogInfoGamePaused")       \
        WideText text;                                                                    \
        text.init();                                                                      \
        if (is_paused())                                                                  \
            share_text(text, string);                                                     \
        control->set_text(&text);                                                         \
        drop_text(text);                                                                  \
    }

// --- the labs' pages ------------------------------------------------------------------

extern "C" int __stdcall FUN_0050c1f0(Dialog *window, unsigned message, int id,
                                      int param);

static __forceinline TabControl *new_tabs()
{
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    return tabs ? tabs->construct() : 0;
}

int Class_00734818::FUN_0050b580(int paused, int page, int item)
{
    field_a0 = item;
    MADE(field_9c, FUN_0050c1f0, DAT_00780c0c, DAT_00780c08, FUN_0050c1b0,
         "translateResearchTreeDialogTitle", 41, field_a4, LSDAT_007a1da4, FUN_0050c180,
         LSDAT_007a1da0, LS_0050ce40, LSDAT_007a1d9c, LS_0050ce10,
         "translateResearchesDialogTitle", LSDAT_007a1d98, LS_0050cde0, DAT_00780bfc,
         FUN_0050c120, field_94, field_98, DAT_00780bf8, FUN_0050c0f0, 0x6018, 0x6019, 0x601d,
         0x601a, 0x601b, 0x601c, found_font_first, found_font)
    field_90 = new_tabs();
    field_90->FUN_00639560(0x90000000, &area, this, 0x6015, 0);
    for (int i = 0; i < 4; i++) {
        LabPage *made = (LabPage *)allocate_cleared(sizeof *made);
        made = made ? made->construct() : 0;
        made->FUN_0050cba0(field_90, i, i);
        if (made)
            made->give_up();
    }
    if (DAT_00781458 >= field_90->labels.count)
        DAT_00781458 = 0;
    if (field_90->page_index != -1) {
        ((LabPage *)field_90->current())->show_tips(0);
        if (field_90->page(DAT_00781458))
            ((LabPage *)field_90->page(DAT_00781458))->show_tips(1);
    }
    field_90->FUN_00639e80(DAT_00781458);
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall FUN_0050c1f0(Dialog *window, unsigned message, int id,
                                      int param)
{
    Class_00734818 *dialog = (Class_00734818 *)window;
    switch (message) {
    case 0:                             // a control
        if (commands_are_blocked() && id != 0x6018)
            return 1;
        switch (id) {
        case 0x6018:
        close:
            if (dialog->field_90) {
                DAT_00781458 = dialog->field_90->page_index;
                if (DAT_00781458 == -1)
                    DAT_00781458 = 0;
            }
            dialog->close(-1);
            return 1;
        case 0x6019:
            g_interface->FUN_00484e20(0);
            return 1;
        case 0x601d:
            g_interface->LS_00490140(!g_interface->get_part()->player->field_294);
            return 1;
        }
        if (!((LabPage *)dialog->field_90->current())->FUN_0050d300(0, id, param))
            return default_dialog_procedure(dialog, 0, id, param);
        return 1;
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->field_90) {
            LabPage *page;
            for (int i = 0; (page = (LabPage *)dialog->field_90->page(i)) != 0; i++)
                page->FUN_0050d300(2, id, param);
        }
        if (dialog->field_9c)
            pause_game(0);
        DAT_00781454 = 0;
        FUN_0050a480(1);
        return 1;
    case 0x101: {                       // a key let go
        if ((char)param == VK_ESCAPE)
            goto close;
        if (commands_are_blocked())
            return 1;
        int paused = 0;
        if (g_interface->FUN_00483a40(DAT_00a3d2a5, &paused)) {
            if (!paused)
                return 1;
            SAY_PAUSED(dialog, 0x601c, DAT_00780bf0, DAT_00780bf4, FUN_0050c780)
            return 1;
        }
        if (DAT_0075e720 != -1 && FUN_00483c00(DAT_0075e720, DAT_00a3d2a5)) {
            if (!dialog->field_90 || !dialog->field_90->current())
                return 1;
            LabPage *page = (LabPage *)dialog->field_90->current();
            if (page->first_line > 0) {
                page->first_line -= 2;
                page->FUN_0050e080(page->first_line);
            }
            page->FUN_0050dbd0();
            return 1;
        }
        if (DAT_0075e724 != -1 && FUN_00483c00(DAT_0075e724, DAT_00a3d2a5)) {
            if (dialog->field_90 && dialog->field_90->current())
                ((LabPage *)dialog->field_90->current())->FUN_0050d9d0(0);
            return 1;
        }
        default_dialog_procedure(dialog, 0x101, id, param);
        return 1;
    }
    case (unsigned)-552:                // another page
        if (dialog->field_90->page_index == param)
            return 1;
        ((LabPage *)dialog->field_90->current())->show_tips(0);
        if (dialog->field_90->page(param))
            ((LabPage *)dialog->field_90->page(param))->show_tips(1);
        return 1;
    }
    if (!commands_are_blocked() && dialog->field_90 && dialog->field_90->current()
        && !((LabPage *)dialog->field_90->current())->FUN_0050d300(message, id, param))
        return default_dialog_procedure(dialog, message, id, param);
    return 1;
}

void LabPage::FUN_0050d0d0()
{
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    place_inside_frame(&area);
    Look *look = g_looks[44];
    int across = look->width;
    int height = look->height;
    const RECT *piece = &look->held_piece(0, 0);
    int width = magnitude(across) + (piece->right - piece->left) * 3;
    at.left = width * -2 - scaled(7.0f) + area.right;
    at.right = width + at.left;
    at.top = area.bottom - (int)(field_124 * g_screen_scale) - height;
    at.bottom = at.top + height;
    Button *button = new_button();
    field_9c = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x6017, g_looks[43]);
    at.left = area.right - scaled(7.0f) - width;
    at.right = width + at.left;
    at.top = area.bottom - (int)(field_124 * g_screen_scale) - height;
    at.bottom = at.top + height;
    button = new_button();
    field_98 = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x6016, g_looks[44]);
    if (field_e0)
        field_98->set_shown(0);
    else
        field_98->enable(0);
    if (field_e0)
        field_9c->set_shown(0);
    else
        field_9c->enable(0);
}

extern "C" int __stdcall FUN_00510a50(Dialog *window)
{
    RECT area = {0, 0, 0, 0};
    RECT inside = {0, 0, 0, 0};
    window->place_inside_frame(&area);
    area.right = (area.right - area.left) / 10 + area.left;
    area.bottom = (area.bottom - area.top) / 10 + area.top;
    Button *button = new_button();
    button->LS_00639810(g_empty_wide_text, 0x80000007, &area, window, 0x6500, g_looks[7]);
    button->place_inside_frame(&inside);
    button->close();
    return (g_looks[2]->found_font_freed(0)->line() * 2 + DAT_00780bd0 * 3) * 2
        + g_looks[17]->height - inside.bottom - area.top + inside.top + area.bottom;
}

// --- the tree ---------------------------------------------------------------------------

// The right button let go over an item: out of the queue
static __forceinline void take_out_of_queue(ResearchTree *dialog, int param)
{
    if (dialog->field_18c) {
        dialog->field_18c = 0;
        dialog->field_188 = 0;
        return;
    }
    for (int i = 0; i < dialog->field_124.count; i++) {
        Button *button = dialog->field_124.elements[i];
        if (!button)
            continue;
        POINT point;
        point.x = LOWORD(param);
        point.y = HIWORD(param);
        if (!PtInRect(&button->screen_place, point))
            continue;
        if (i < dialog->field_138.count && !dialog->field_138.elements[i]->field_4
            && in_queue(g_interface->get_part()->FUN_004c96b0(),
                        dialog->field_138.elements[i]->field_0) != -1)
            g_interface->FUN_0048d390(dialog->field_138.elements[i]->field_0);
        return;
    }
}

// A key let go: the tree moved by a row or column with the player's own keys, by a page
// or to an end with the others
static __forceinline void take_key(ResearchTree *dialog, int id, int param)
{
    if ((BYTE)param == VK_ESCAPE) {
        dialog->close(-1);
        return;
    }
    if (commands_are_blocked())
        return;
    int paused = 0;
    if (g_interface->FUN_00483a40(DAT_00a3d2a5, &paused)) {
        if (!paused)
            return;
        SAY_PAUSED(dialog, 0x6049, DAT_00780afc, DAT_00780b00, FUN_00513d80)
        return;
    }
    if (DAT_0075e720 != -1 && FUN_00483c00(DAT_0075e720, DAT_00a3d2a5)) {
        if (dialog->first_row > 0) {
            dialog->first_row--;
            dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
        }
        dialog->FUN_005138f0();
        return;
    }
    if (DAT_0075e724 != -1 && FUN_00483c00(DAT_0075e724, DAT_00a3d2a5)) {
        dialog->FUN_00513b00(0);
        return;
    }
    if (DAT_0075e718 != -1 && FUN_00483c00(DAT_0075e718, DAT_00a3d2a5)) {
        if (dialog->first_column > 0) {
            dialog->first_column--;
            dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
        }
        dialog->FUN_005138f0();
        return;
    }
    if (DAT_0075e71c != -1 && FUN_00483c00(DAT_0075e71c, DAT_00a3d2a5)) {
        dialog->FUN_00513a50(0);
        return;
    }
    switch ((BYTE)param) {
    case VK_PRIOR:
        if (dialog->first_row > 0) {
            dialog->first_row -= dialog->field_fc;
            if (dialog->first_row < 0)
                dialog->first_row = 0;
            dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
        }
        dialog->FUN_005138f0();
        return;
    case VK_NEXT:
        dialog->FUN_00513b00(1);
        return;
    case VK_HOME:
        if (dialog->first_row > 0) {
            dialog->first_row = 0;
            dialog->FUN_00513df0(dialog->first_column, 0);
        }
        dialog->FUN_005138f0();
        return;
    case VK_END:
        if (dialog->field_d8 - dialog->first_row > dialog->field_fc) {
            dialog->first_row = dialog->field_d8 - dialog->field_fc;
            if (dialog->first_row < 0)
                dialog->first_row = 0;
            dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
        }
        dialog->FUN_005138f0();
        return;
    }
    default_dialog_procedure(dialog, 0x101, id, param);
}

extern "C" int __stdcall FUN_00512ed0(Dialog *window, unsigned message, int id,
                                      int param);

// A button that can't scroll is hidden or disabled
#define CANT_SCROLL(button)                                                               \
    if (field_10c)                                                                        \
        button->set_shown(0);                                                             \
    else                                                                                  \
        button->enable(0);

int ResearchTree::FUN_00511940(int paused, int page, int item)
{
    field_dc = item;
    MADE(field_e0, FUN_00512ed0, DAT_00780b20, DAT_00780b1c, FUN_00512e90,
         "translateResearchesDialogTitle", 42, field_198, LSDAT_007a1cac, FUN_00512e60,
         LSDAT_007a1ca8, FUN_00512e30, LSDAT_007a1ca4, FUN_00512e00,
         "translateResearchTreeDialogTitle", LSDAT_007a1ca0, FUN_00512dd0, LSDAT_007a1c9c,
         LS_00514040, field_e4, field_110, LSDAT_007a1c98, LS_00514010, 0x6046, 0x6047, 0x604e,
         0x6045, 0x6048, 0x6049, found_font_called, found_font_first)
    // The buttons that scroll it: up and down under it, left and right beside it
    int down_height = g_looks[44]->height;
    int down_width = g_looks[44]->width;
    const RECT *piece = &g_looks[44]->found_piece_freed(0, 0);
    down_width = magnitude(down_width) + (piece->right - piece->left) * 3;
    at.left = (area.right - area.left) / 2 - down_width + area.left;
    at.right = down_width + at.left;
    at.top = area.bottom - scaled(4.0f) - down_height;
    at.bottom = down_height + at.top;
    Button *button = new_button();
    field_11c = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604d, g_looks[43]);
    at.left = at.right;
    at.right += down_width;
    button = new_button();
    field_120 = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604c, g_looks[44]);
    int side_width = g_looks[42]->width;
    int side_height = g_looks[42]->height;
    piece = &g_looks[42]->found_piece_freed(0, 0);
    side_height = magnitude(side_height) + (piece->bottom - piece->top) * 3;
    at.left = area.right - scaled(4.0f) - side_width;
    at.right = at.left + side_width;
    at.top = (area.bottom - area.top) / 2 - side_height + area.top;
    at.bottom = side_height + at.top;
    button = new_button();
    field_114 = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604b, g_looks[41]);
    at.top = at.bottom;
    at.bottom += side_height;
    button = new_button();
    field_118 = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604a, g_looks[42]);
    CANT_SCROLL(field_118)
    CANT_SCROLL(field_114)
    CANT_SCROLL(field_120)
    CANT_SCROLL(field_11c)
    // The room for the places: four rows, and as many columns as fit
    field_e8 = area.left - scaled(-5.0f);
    field_ec = area.top - scaled(-5.0f);
    field_f0 = scaled(-4.0f) - scaled(5.0f) - side_width + area.right;
    field_f4 = scaled(-4.0f) - scaled(5.0f) - down_height + area.bottom;
    field_fc = 4;
    field_100 = (field_f4 - field_ec) * 3 / 16;
    field_f8 = (field_f0 - field_e8) * 4 / (field_100 * 5);
    FUN_005154e0();
    array_set_size(&field_124, field_f8 * field_fc);
    array_set_size(&field_138, field_f8 * field_fc);
    array_set_size(&field_14c, field_f8 * field_fc);
    array_set_size(&field_160, field_f8 * field_fc);
    for (int i = 0; i < field_124.count; i++) {
        field_124.elements[i] = 0;
        field_138.elements[i] = 0;
        field_14c.elements[i] = 0;
        ControlTip *&tip = field_160.elements[i];
        if (tip)
            tip->give_up();
        tip = 0;
    }
    first_column = 0;
    first_row = 0;
    FUN_00515380();
    first_column = 0;
    first_row = 0;
    put();
    FUN_005138f0();
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall FUN_00512ed0(Dialog *window, unsigned message, int id,
                                      int param)
{
    ResearchTree *dialog = (ResearchTree *)window;
    switch (message) {
    case 0:                             // a control
        if (commands_are_blocked() && id != 0x6046)
            return 1;
        switch ((unsigned)id) {
        case 0x6046:
            dialog->close(-1);
            return 1;
        case 0x6047:
            g_interface->FUN_00484e20(0);
            return 1;
        case 0x604a: {
            int page = shift();
            if (dialog->first_column > 0) {
                if (page) {
                    dialog->first_column -= dialog->field_f8;
                    if (dialog->first_column < 0)
                        dialog->first_column = 0;
                } else
                    dialog->first_column--;
                dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        case 0x604b:
            dialog->FUN_00513a50(shift());
            return 1;
        case 0x604c: {
            int page = shift();
            if (dialog->first_row > 0) {
                if (page) {
                    dialog->first_row -= dialog->field_fc;
                    if (dialog->first_row < 0)
                        dialog->first_row = 0;
                } else
                    dialog->first_row--;
                dialog->FUN_00513df0(dialog->first_column, dialog->first_row);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        case 0x604d:
            dialog->FUN_00513b00(shift());
            return 1;
        case 0x604e:
            g_interface->LS_00490140(!g_interface->get_part()->player->field_294);
            return 1;
        }
        if ((unsigned)id >= 0x6f80 && id < dialog->field_fc * dialog->field_f8 + 0x6f80
            && dialog->field_124.elements[id - 0x6f80]) {
            int index = id - 0x6f80;
            if (index >= dialog->field_138.count || dialog->field_138.elements[index]->field_4)
                return 1;
            if (in_queue(g_interface->get_part()->FUN_004c96b0(),
                         dialog->field_138.elements[index]->field_0) != -1)
                g_interface->FUN_0048d3f0(dialog->field_138.elements[index]->field_0);
            else
                g_interface->FUN_0048d330(dialog->field_138.elements[index]->field_0);
            return 1;
        }
        return default_dialog_procedure(dialog, 0, id, param);
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->field_e0)
            pause_game(0);
        DAT_00781454 = 0;
        FUN_0050a480(1);
        return 1;
    case 0x101:                       // a key let go
        take_key(dialog, id, param);
        return 1;
    case 0x205:                       // the right button let go: out of the queue
        take_out_of_queue(dialog, param);
        return 1;
    }
    if (!commands_are_blocked())
        return default_dialog_procedure(dialog, message, id, param);
    return 1;
}

void ResearchTree::FUN_00513f50(ResearchNode *place, int column, int row)
{
    if (!place)
        return;
    RECT at;
    int size = field_100;
    at.left = (size / 4 + size) * column + size / 8 + field_e8;
    at.right = size + at.left;
    at.top = size / 6 + (size / 3 + size) * row + field_ec;
    at.bottom = size + at.top;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->FUN_0062e490(0x90001002, &at, this, field_f8 * row + 0x6f80 + column, 0);
    if (place->field_4)
        button->set_checked(1);
    int index = field_f8 * row + column;
    if (index < field_124.count) {
        field_124.elements[index] = button;
        field_138.elements[field_f8 * row + column] = place;
    }
    const ResearchItem *item = &g_parameters.items.elements[place->field_0];
    if (item->field_28) {
        Mesh *meshes[9];
        memset(meshes, 0, sizeof meshes);
        const Type_004e4970 *look =
            (const Type_004e4970 *)values_of((DAT_00746568 & 0xffff0000) + item->field_2c);
        Mesh *mesh = load_mesh(item->field_28);
        if (meshes[0])
            meshes[0]->release_reference();
        meshes[0] = mesh;
        if (DAT_0078143c)
            button->FUN_0062ec80(meshes, g_interface->get_part()->player->colour,
                                 DAT_0074655c, DAT_00746554, DAT_00746558, DAT_00781440,
                                 DAT_00746560);
        else {
            int colour = g_interface->get_part()->player->colour;
            button->FUN_0062ec80(meshes, colour, look ? look->field_0[2] : 2.0f,
                                 look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                                 look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
        }
        if (DAT_0078143c)
            button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
        else
            button->FUN_0062ed00(0.125f, 0.0f, 0.0f);
        Mesh **end = &meshes[9];
        for (int i = 9; i; i--)
            if (*--end)
                (*end)->release_reference();
    }
    // Its number in the queue, in the button's corner
    TextControl *label = new_label();
    RECT corner = {0, 0, 0, 0};
    button->place_inside_frame(&corner);
    corner.left += (corner.right - corner.left) * 2 / 3;
    corner.top = corner.bottom - g_looks[2]->found_font(0)->line();
    WideText text;
    text.init();
    if (place->field_14 != -1)
        format_wide(&text, L"%d", place->field_14);
    label->make_text(text.chars(), 0x90000002, &corner, button->field_84,
                     field_f8 * row + 0x7000 + column, g_looks[2]);
    index = field_f8 * row + column;
    if (index < field_14c.count)
        field_14c.elements[index] = label;
    FUN_00514390(place, column, row);
    FUN_005144e0(place, &at, column, row);
    place->field_40 = 0;
    drop_text(text);
}

// How far a line to the right of a place goes: to the next column, or to the
// room's edge
#define REACH(end, where)                                                                 \
    if (column < field_f8 - 1)                                                            \
        end = field_100 / 4 + where->right;                                               \
    else {                                                                                \
        int gap = scaled(-5.0f);                                                          \
        int edge = field_f0;                                                              \
        if (field_100 / 8 - gap + where->right >= edge)                                   \
            edge -= gap;                                                                  \
        end = field_100 / 4 + where->right;                                               \
        if (edge <= end)                                                                  \
            end = edge;                                                                   \
    }

void ResearchTree::FUN_005144e0(ResearchNode *place, const RECT *where, int column, int row)
{
    if (!place)
        return;
    RECT area = {0, 0, 0, 0};
    place_inside_frame(&area);
    if (place->children.count > 0) {
        // To the ones under it: the first is beside it, the others below that
        int y = field_100 / 2 + where->top;
        int end;
        REACH(end, where)
        FUN_00514950(where->right, y, end, y, 0);
        if (place->children.count > 1) {
            unsigned ends = 2;
            int x = field_100 / 8 + where->right;
            int top = field_100 / 2 + where->top;
            int last = place->children.elements[place->children.count - 1]->field_34 - first_row;
            int bottom;
            if (last < field_fc) {
                ends = 6;
                bottom = (field_100 / 3 + field_100) * (last - row) + top;
            } else
                bottom = field_f4;
            FUN_00514950(x, top, x, bottom, ends);
            int count = place->children.count;
            if (count >= field_fc - row)
                count = field_fc - row;
            for (int i = 1; i < count; i++) {
                int left = field_100 / 8 + where->right;
                REACH(end, where)
                y = (place->children.elements[i]->field_34 - first_row - row)
                        * (field_100 / 3 + field_100)
                    + field_100 / 2 + where->top;
                FUN_00514950(left, y, end, y, 1);
            }
        }
    }
    // From the one above it, when that isn't shown
    ResearchNode *above = place->field_18;
    if (above && above->field_3c == -1 && above->children.count > 0) {
        int number = 0;
        for (; number < above->children.count; number++)
            if (place == above->children.elements[number])
                break;
        if (number < above->children.count) {
            if (place == above->children.elements[0]) {
                int y = field_100 / 2 + where->top;
                int left = where->left - field_100 / 4;
                if (left < area.left)
                    left = area.left;
                FUN_00514950(left, y, where->left, y, 0);
            }
            above = place->field_18;
            int count = above->children.count;
            if (count > 1
                && (number == 0 || above->children.elements[number - 1]->field_3c == -1)) {
                int x = where->left - field_100 / 8;
                int top;
                unsigned ends;
                if (number == 0) {
                    ends = 2;
                    top = field_100 / 2 + where->top;
                } else {
                    top = field_ec;
                    ends = 0;
                }
                int last = above->children.elements[count - 1]->field_34 - first_row;
                int bottom;
                if (last < field_fc) {
                    ends |= 4;
                    bottom = (field_100 / 3 + field_100) * (last - row) + field_100 / 2 + where->top;
                } else
                    bottom = field_f4;
                FUN_00514950(x, top, x, bottom, ends);
            }
            if (place != place->field_18->children.elements[0]) {
                int y = field_100 / 2 + where->top;
                FUN_00514950(where->left - field_100 / 8, y, where->left, y, 1);
            }
        }
    }
}

void ResearchTree::FUN_00514950(int left, int top, int right, int bottom, unsigned ends)
{
    RECT at;
    int look;
    if (left == right) {
        if (g_looks[67]) {
            look = 67;
            if (ends && g_looks[66]) {
                int thick = magnitude(g_looks[66]->height);
                if (ends & 2)
                    top += thick / 2 + thick % 2;
                if (ends & 4)
                    bottom += thick / 2 + thick % 2;
            }
        } else
            look = 7;
        int width = magnitude(g_looks[look]->width);
        at.left = left - width / 2;
        at.right = width + at.left;
        at.top = top;
        at.bottom = bottom;
    } else {
        if (g_looks[66]) {
            look = 66;
            if (ends & 1 && g_looks[67]) {
                int thick = magnitude(g_looks[67]->width);
                left += thick / 2 + thick % 2;
            }
        } else
            look = 7;
        int height = magnitude(g_looks[look]->height);
        at.left = left;
        at.right = right;
        at.top = top - height / 2;
        at.bottom = height + at.top;
    }
    TextControl *line = new_label();
    line->LS_00638770(g_empty_text, 0x90000000, &at, this, field_174.count + 0x7080,
                      g_looks[look]);
    int index = field_174.count;
    array_set_size(&field_174, index + 1);
    field_174.elements[index] = line;
}

// --- a place's tip -----------------------------------------------------------------------

STATIC_TEXT(DAT_00780aec, FUN_00515120)
STATIC_TEXT(DAT_00780ae8, FUN_005150f0)
STATIC_TEXT(DAT_00780ae4, FUN_005150c0)
STATIC_TEXT(DAT_00780ae0, FUN_00515090)

// A text made of others, taken for one of them
struct JoinedText : public WideText {
    __forceinline JoinedText() {}
    __forceinline ~JoinedText() { drop_text(*this); }
};

extern "C" void __stdcall FUN_00514cb0(ResearchNode *place, WideText *out)
{
    if (!place) {
        empty_text(*out);
        return;
    }
    const ResearchItem *item = &g_parameters.items.elements[place->field_0];
    {
        ByteText key;
        key.make("translate");
        key.append(item->field_1c);
        look_up_text(out, key.buffer->text);
        key.release();
    }
    if (place->field_4)
        return;
    START_STATIC(DAT_00780aec, DAT_00780af0, 1, FUN_00515120)
    START_STATIC(DAT_00780ae8, DAT_00780af0, 2, FUN_005150f0)
    START_STATIC(DAT_00780ae4, DAT_00780af0, 4, FUN_005150c0)
    look_up_once(DAT_00780aec, "translateResearchTreeCostFormat");
    format_wide(&DAT_00780ae8, DAT_00780aec.chars(), place->field_8);
    FUN_00515150(place->field_c, &DAT_00780ae4);
    {
        JoinedText a, b, c, d;
        share_text(*out,
                   *LS_00716de0(&d,
                                LS_00716ea0(&c,
                                            LS_00716de0(&b, LS_00716ea0(&a, out, DAT_00745ccc),
                                                        &DAT_00780ae8),
                                            DAT_00745ccc),
                                &DAT_00780ae4));
    }
    if (place->field_10 != -1) {
        START_STATIC(DAT_00780ae0, DAT_00780af0, 8, FUN_00515090)
        FUN_00510e00(place->field_10, &DAT_00780ae0);
        JoinedText a, b;
        share_text(*out, *LS_00716de0(&b, LS_00716ea0(&a, out, DAT_00745ccc), &DAT_00780ae0));
    }
}

int Class_00734978::show_tip(DWORD ticks)
{
    if (!(field_58 & 0x10000)) {
        int y = DAT_00a3d534 / 8;
        int x = g_mouse_position / 8;
        POINT point = { x, y };
        if (PtInRect(&field_60, point) && (!field_70 || FUN_00668150(x, y) == field_70)) {
            if (field_7c == -1) {
                field_74 = x;
                field_7c = ticks;
                field_78 = y;
                return 1;
            }
            if (field_7c >= ticks) {
                if (x != field_74 || y != field_78) {
                    field_74 = x;
                    field_7c = ticks;
                    field_78 = y;
                }
                return 1;
            }
            int hidden = field_58 & 0x4000;
            if (!hidden && (!field_80 || !field_80->field_40))
                return 1;
            if (field_80 && field_80->field_40) {
                field_80->field_40 = 0;
                FUN_00514cb0(field_80, &field_5c);
                SIZE size = measure_text(field_5c.chars(), 0, g_looks[19]->found_font_first(0),
                                         -1, 0);
                int across = screen_place.right - screen_place.left;
                if (across < size.cx || across - size.cx > 10) {
                    screen_place.right = screen_place.left + magnitude(g_looks[19]->width) + size.cx;
                    images.FUN_0063b4f0(0, -1, 1);
                }
                int height = screen_place.bottom - screen_place.top;
                if (height < size.cy || height - size.cy > 10) {
                    screen_place.bottom = screen_place.top + magnitude(g_looks[19]->height) + size.cy;
                    images.FUN_0063b4f0(0, -1, 1);
                }
            }
            if (!hidden) {
                update();
                return 1;
            }
            int below = (int)(DAT_00a3d2dc * 24.0f);
            field_58 &= ~0x4000;
            // Below the mouse, or above it where there's no room
            if (screen_place.bottom - screen_place.top + below + y > g_screen_height)
                below = screen_place.top - screen_place.bottom;
            if (screen_place.right - screen_place.left + x > g_screen_width)
                x = screen_place.left - screen_place.right + g_screen_width;
            move_by(x - screen_place.left, y + below - screen_place.top);
            update();
            return 1;
        }
    }
    if (field_7c != -1) {
        field_7c = -1;
        if (!(field_58 & 0x4000)) {
            field_58 |= 0x4000;
            update();
        }
    }
    return 1;
}
