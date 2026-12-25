// The researches' two windows made and told what happens: the labs' pages
// (src/dialog.h's ResearchesDialog, src/researchpages.cpp) and the tree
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
extern "C" float g_dialog_unit_scale;   // its height in 480ths
extern "C" int g_mouse_position;        // where the mouse is, in eighths
extern "C" int g_mouse_position_y;
extern "C" unsigned g_turn_flags;
extern "C" int g_old_research_next_button;  // the button to the other window has a look
extern "C" int g_show_pause_research_button;  // the researches can be stopped here,
extern "C" int g_old_pause_button;      // and that button has a look
extern "C" int g_last_research_page;    // the page shown last
extern "C" int g_line_margin;           // the space around a line's controls
extern "C" const char g_empty_text[];   // an empty text
extern "C" const WCHAR g_empty_wide_text[];
extern "C" const WCHAR g_line_end[];    // the end of a line
extern "C" float g_animbutton_speed_alpha;  // how a mesh turns while g_animbutton_useconsole is set
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;
extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down,
extern "C" BYTE g_right_shift_key;      // and the right one
extern "C" BYTE g_window_key;           // the key
extern "C" int g_scroll_items_back_key;  // the keys that scroll: left,
extern "C" int g_scroll_items_forward_key;  // right,
extern "C" int g_scroll_up_key;         // up
extern "C" int g_scroll_down_key;       // and down
extern "C" BYTE g_open_researches_statics, g_open_tree_statics, g_researches_dialog_message_statics,
    g_research_tree_message_statics, g_research_node_tip_statics;
extern "C" WideText g_full_dialog_info_game_paused_in_gamedialogs_1_text;  // src/gamedialogs.cpp's: the game's paused
extern "C" WideText g_full_dialog_info_game_paused_in_gamedialogs_2_text;

extern "C" int is_paused();             // whether the game is paused
extern "C" int commands_are_blocked();
extern "C" int get_pauses_in_research();
extern "C" int __stdcall key_gives_command(int place, int key);
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall show_panel_tips(int shown);
extern "C" int __stdcall research_tree_time_text(int time, WideText *out);
extern "C" void __stdcall queue_state_text(int state, WideText *out);
extern "C" Window *__stdcall child_window_at(int x, int y);
extern "C" void destruct_full_dialog_info_game_paused_in_gamedialogs_1_text();
extern "C" void destruct_full_dialog_info_game_paused_in_gamedialogs_2_text();

static __forceinline int shift() { return (g_left_shift_key & 0x80) || (g_right_shift_key & 0x80); }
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
        if (player->labs_by_level[i] > 0 && player->part_in(i))
            money += player->part_in(i)->money;
    }
    return money;
}

// The queue's entry of an item, or -1
static __forceinline int in_queue(const ResearchQueue *queue, int item)
{
    for (int i = 0; i < queue->count; i++) {
        if (item == queue->elements[i].item_index)
            return i;
    }
    return -1;
}

STATIC_TEXT(g_research_tree_dialog_title_in_researchmade_1_text,
            destruct_research_tree_dialog_title_in_researchmade_1_text)
STATIC_TEXT(g_pause_researching_in_researchmade_1_text, destruct_pause_researching_in_researchmade_1_text)
STATIC_TEXT(g_resume_researching_in_researchmade_1_text, destruct_resume_researching_in_researchmade_1_text)
STATIC_TEXT(g_researches_dialog_title_in_researchmade_1_text,
            destruct_researches_dialog_title_in_researchmade_1_text)
STATIC_TEXT(g_research_center_money_in_researchmade_1_text,
            destruct_research_center_money_in_researchmade_1_text)
STATIC_TEXT(g_researches_money_number_text, destruct_researches_money_number_text)
STATIC_TEXT(g_full_dialog_info_game_paused_in_researchmade_1_text,
            destruct_full_dialog_info_game_paused_in_researchmade_1_text)

STATIC_TEXT(g_researches_dialog_title_in_researchmade_2_text,
            destruct_researches_dialog_title_in_researchmade_2_text)
STATIC_TEXT(g_pause_researching_in_researchmade_2_text, destruct_pause_researching_in_researchmade_2_text)
STATIC_TEXT(g_resume_researching_in_researchmade_2_text, destruct_resume_researching_in_researchmade_2_text)
STATIC_TEXT(g_research_tree_dialog_title_in_researchmade_2_text,
            destruct_research_tree_dialog_title_in_researchmade_2_text)
STATIC_TEXT(g_research_center_money_in_researchmade_2_text,
            destruct_research_center_money_in_researchmade_2_text)
STATIC_TEXT(g_research_tree_money_number_text, destruct_research_tree_money_number_text)
STATIC_TEXT(g_full_dialog_info_game_paused_in_researchmade_2_text,
            destruct_full_dialog_info_game_paused_in_researchmade_2_text)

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
        if (!(g_turn_flags & TURNS_NETWORK) && !is_paused() && get_pauses_in_research()) {            \
            pause_game(1);                                                                \
            paused_field = 1;                                                             \
        } else                                                                            \
            paused_field = 0;                                                             \
    } else                                                                                \
        paused_field = page;                                                              \
    OutOfLineRect screen;                                                                 \
    screen.construct(0, 0, g_screen_width, g_screen_height);                              \
    int border = g_looks[0]->width;                                                       \
    area.left = screen.left + magnitude(border) / 2;                                      \
    area.right = screen.right - magnitude(border) / 2;                                    \
    area.top = screen.top + magnitude(border) / 2;                                        \
    area.bottom = screen.bottom - magnitude(border) / 2;                                  \
    g_statistics_open = 1;                                                                \
    show_panel_tips(0);                                                                   \
    make_dialog(0x10000001, &area, 0);                                                    \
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
    if (!g_old_research_next_button) {                                                    \
        SAME_TEXT(other_text, guard, 1, other_destroyed, other_key)                       \
        int across = measure_text(other_text.chars(), 0,                                  \
                                  g_looks[3]->found_font_called(0), -1, 0).cx             \
            + magnitude(g_looks[3]->width);                                               \
        at.right = at.left - (int)(g_screen_scale + g_screen_scale);                      \
        at.left = at.right - across;                                                      \
        new_button()->make_by_text(other_text.chars(), 0x90000000, &at, this, other_id,   \
                                   g_looks[3]);                                           \
        used = across - scaled(-2.0f) + width;                                            \
    } else {                                                                              \
        at.right = at.left;                                                               \
        at.left -= width;                                                                 \
        new_button()->make_button(g_empty_text, 0x90000000, &at, this, other_id,          \
                                  g_looks[other_look]);                                   \
        used = width * 2;                                                                 \
    }                                                                                     \
    stopped = g_interface->get_part()->player->is_research_paused;                        \
    if (g_show_pause_research_button) {                                                   \
        if (!g_old_pause_button) {                                                        \
            START_STATIC(stop_text, guard, 2, stop_destroyed)                             \
            START_STATIC(on_text, guard, 4, on_destroyed)                                 \
            if (!stop_text.buffer->length) {                                              \
                look_up_text(&stop_text, "translatePauseResearching");                    \
                look_up_text(&on_text, "translateResumeResearching");                     \
            }                                                                             \
            WideText text;                                                                \
            text.init();                                                                  \
            if (g_interface->get_part()->player->is_research_paused)                      \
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
            new_button()->make_by_text(text.chars(), 0x90000000, &at, this, stop_id,      \
                                       g_looks[3]);                                       \
            used += across - scaled(-2.0f);                                               \
            drop_text(text);                                                              \
        } else {                                                                          \
            int across = g_looks[37]->width;                                              \
            at.right = at.left - (g_old_research_next_button ? 0 : (int)(g_screen_scale + g_screen_scale)); \
            at.left = at.right - across;                                                  \
            new_button()->make_button(g_empty_text, 0x90000000, &at, this, stop_id,       \
                                      g_looks[stopped ? 39 : 37]);                        \
            if (!g_old_research_next_button)                                              \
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
    int digits = measure_byte_text("7654321", 0, g_looks[2]->found_font_first(0), -1, 0).cx; \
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
    if (g_show_pause_research_button && !g_old_pause_button && !g_old_research_next_button) { \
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

extern "C" int __stdcall researches_dialog_message(Dialog *window, unsigned message, int id,
                                                   int param);

static __forceinline TabControl *new_tabs()
{
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    return tabs ? tabs->construct() : 0;
}

int ResearchesDialog::open_researches(int paused, int page, int item)
{
    first_item = item;
    MADE(paused_game, researches_dialog_message, g_open_researches_statics,
         g_research_tree_dialog_title_in_researchmade_1_text,
         destruct_research_tree_dialog_title_in_researchmade_1_text,
         "translateResearchTreeDialogTitle", 41, research_stopped, g_pause_researching_in_researchmade_1_text,
         destruct_pause_researching_in_researchmade_1_text,
         g_resume_researching_in_researchmade_1_text, destruct_resume_researching_in_researchmade_1_text,
         g_researches_dialog_title_in_researchmade_1_text,
         destruct_researches_dialog_title_in_researchmade_1_text,
         "translateResearchesDialogTitle", g_research_center_money_in_researchmade_1_text,
         destruct_research_center_money_in_researchmade_1_text, g_researches_money_number_text,
         destruct_researches_money_number_text, shown_money, money_text,
         g_full_dialog_info_game_paused_in_researchmade_1_text,
         destruct_full_dialog_info_game_paused_in_researchmade_1_text, 0x6018, 0x6019, 0x601d,
         0x601a, 0x601b, 0x601c, found_font_first, found_font)
    tabs = new_tabs();
    tabs->make_tabs(0x90000000, &area, this, 0x6015, 0);
    for (int i = 0; i < 4; i++) {
        LabPage *made = (LabPage *)allocate_cleared(sizeof *made);
        made = made ? made->construct() : 0;
        made->make_lab_page(tabs, i, i);
        if (made)
            made->give_up();
    }
    if (g_last_research_page >= tabs->labels.count)
        g_last_research_page = 0;
    if (tabs->page_index != -1) {
        ((LabPage *)tabs->current())->show_tips(0);
        if (tabs->page(g_last_research_page))
            ((LabPage *)tabs->page(g_last_research_page))->show_tips(1);
    }
    tabs->show_page(g_last_research_page);
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall researches_dialog_message(Dialog *window, unsigned message, int id,
                                                   int param)
{
    ResearchesDialog *dialog = (ResearchesDialog *)window;
    switch (message) {
    case 0:                             // a control
        if (commands_are_blocked() && id != 0x6018)
            return 1;
        switch (id) {
        case 0x6018:
        close:
            if (dialog->tabs) {
                g_last_research_page = dialog->tabs->page_index;
                if (g_last_research_page == -1)
                    g_last_research_page = 0;
            }
            dialog->close(-1);
            return 1;
        case 0x6019:
            g_interface->switch_research_dialog(0);
            return 1;
        case 0x601d:
            g_interface->pause_research(!g_interface->get_part()->player->is_research_paused);
            return 1;
        }
        if (!((LabPage *)dialog->tabs->current())->page_told(0, id, param))
            return default_dialog_procedure(dialog, 0, id, param);
        return 1;
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->tabs) {
            LabPage *page;
            for (int i = 0; (page = (LabPage *)dialog->tabs->page(i)) != 0; i++)
                page->page_told(2, id, param);
        }
        if (dialog->paused_game)
            pause_game(0);
        g_statistics_open = 0;
        show_panel_tips(1);
        return 1;
    case WM_KEYUP: {
        if ((char)param == VK_ESCAPE)
            goto close;
        if (commands_are_blocked())
            return 1;
        int paused = 0;
        if (g_interface->dialog_key_pressed(g_window_key, &paused)) {
            if (!paused)
                return 1;
            SAY_PAUSED(dialog, 0x601c, g_full_dialog_info_game_paused_in_gamedialogs_1_text,
                       g_researches_dialog_message_statics,
                       destruct_full_dialog_info_game_paused_in_gamedialogs_1_text)
            return 1;
        }
        if (g_scroll_up_key != -1 && key_gives_command(g_scroll_up_key, g_window_key)) {
            if (!dialog->tabs || !dialog->tabs->current())
                return 1;
            LabPage *page = (LabPage *)dialog->tabs->current();
            if (page->first_line > 0) {
                page->first_line -= 2;
                page->show_lines_from(page->first_line);
            }
            page->refresh_scroll_buttons();
            return 1;
        }
        if (g_scroll_down_key != -1 && key_gives_command(g_scroll_down_key, g_window_key)) {
            if (dialog->tabs && dialog->tabs->current())
                ((LabPage *)dialog->tabs->current())->scroll_down(0);
            return 1;
        }
        default_dialog_procedure(dialog, WM_KEYUP, id, param);
        return 1;
    }
    case (unsigned)-552:                // another page
        if (dialog->tabs->page_index == param)
            return 1;
        ((LabPage *)dialog->tabs->current())->show_tips(0);
        if (dialog->tabs->page(param))
            ((LabPage *)dialog->tabs->page(param))->show_tips(1);
        return 1;
    }
    if (!commands_are_blocked() && dialog->tabs && dialog->tabs->current()
        && !((LabPage *)dialog->tabs->current())->page_told(message, id, param))
        return default_dialog_procedure(dialog, message, id, param);
    return 1;
}

void LabPage::make_scroll_buttons()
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
    at.top = area.bottom - (int)(margin * g_screen_scale) - height;
    at.bottom = at.top + height;
    Button *button = new_button();
    down_button = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x6017, g_looks[43]);
    at.left = area.right - scaled(7.0f) - width;
    at.right = width + at.left;
    at.top = area.bottom - (int)(margin * g_screen_scale) - height;
    at.bottom = at.top + height;
    button = new_button();
    up_button = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x6016, g_looks[44]);
    if (hides_scroll_buttons)
        up_button->set_shown(0);
    else
        up_button->enable(0);
    if (hides_scroll_buttons)
        down_button->set_shown(0);
    else
        down_button->enable(0);
}

extern "C" int __stdcall lab_line_height(Dialog *window)
{
    RECT area = {0, 0, 0, 0};
    RECT inside = {0, 0, 0, 0};
    window->place_inside_frame(&area);
    area.right = (area.right - area.left) / 10 + area.left;
    area.bottom = (area.bottom - area.top) / 10 + area.top;
    Button *button = new_button();
    button->make_by_text(g_empty_wide_text, 0x80000007, &area, window, 0x6500, g_looks[7]);
    button->place_inside_frame(&inside);
    button->close();
    return (g_looks[2]->found_font_freed(0)->line() * 2 + g_line_margin * 3) * 2
        + g_looks[17]->height - inside.bottom - area.top + inside.top + area.bottom;
}

// --- the tree ---------------------------------------------------------------------------

// The right button let go over an item: out of the queue
static __forceinline void take_out_of_queue(ResearchTree *dialog, int param)
{
    if (dialog->is_dragging) {
        dialog->is_dragging = 0;
        dialog->right_button_down = 0;
        return;
    }
    for (int i = 0; i < dialog->node_buttons.count; i++) {
        Button *button = dialog->node_buttons.elements[i];
        if (!button)
            continue;
        POINT point;
        point.x = LOWORD(param);
        point.y = HIWORD(param);
        if (!PtInRect(&button->screen_place, point))
            continue;
        if (i < dialog->shown_nodes.count && !dialog->shown_nodes.elements[i]->is_done
            && in_queue(g_interface->get_part()->get_research_queue(),
                        dialog->shown_nodes.elements[i]->item) != -1)
            g_interface->give_research_out_command(dialog->shown_nodes.elements[i]->item);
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
    if (g_interface->dialog_key_pressed(g_window_key, &paused)) {
        if (!paused)
            return;
        SAY_PAUSED(dialog, 0x6049, g_full_dialog_info_game_paused_in_gamedialogs_2_text,
                   g_research_tree_message_statics,
                   destruct_full_dialog_info_game_paused_in_gamedialogs_2_text)
        return;
    }
    if (g_scroll_up_key != -1 && key_gives_command(g_scroll_up_key, g_window_key)) {
        if (dialog->first_row > 0) {
            dialog->first_row--;
            dialog->set_first_shown(dialog->first_column, dialog->first_row);
        }
        dialog->refresh_scroll_buttons();
        return;
    }
    if (g_scroll_down_key != -1 && key_gives_command(g_scroll_down_key, g_window_key)) {
        dialog->scroll_down(0);
        return;
    }
    if (g_scroll_items_back_key != -1 && key_gives_command(g_scroll_items_back_key, g_window_key)) {
        if (dialog->first_column > 0) {
            dialog->first_column--;
            dialog->set_first_shown(dialog->first_column, dialog->first_row);
        }
        dialog->refresh_scroll_buttons();
        return;
    }
    if (g_scroll_items_forward_key != -1 && key_gives_command(g_scroll_items_forward_key, g_window_key)) {
        dialog->scroll_right(0);
        return;
    }
    switch ((BYTE)param) {
    case VK_PRIOR:
        if (dialog->first_row > 0) {
            dialog->first_row -= dialog->rows_shown;
            if (dialog->first_row < 0)
                dialog->first_row = 0;
            dialog->set_first_shown(dialog->first_column, dialog->first_row);
        }
        dialog->refresh_scroll_buttons();
        return;
    case VK_NEXT:
        dialog->scroll_down(1);
        return;
    case VK_HOME:
        if (dialog->first_row > 0) {
            dialog->first_row = 0;
            dialog->set_first_shown(dialog->first_column, 0);
        }
        dialog->refresh_scroll_buttons();
        return;
    case VK_END:
        if (dialog->rows - dialog->first_row > dialog->rows_shown) {
            dialog->first_row = dialog->rows - dialog->rows_shown;
            if (dialog->first_row < 0)
                dialog->first_row = 0;
            dialog->set_first_shown(dialog->first_column, dialog->first_row);
        }
        dialog->refresh_scroll_buttons();
        return;
    }
    default_dialog_procedure(dialog, WM_KEYUP, id, param);
}

extern "C" int __stdcall research_tree_message(Dialog *window, unsigned message, int id,
                                               int param);

// A button that can't scroll is hidden or disabled
#define CANT_SCROLL(button)                                                               \
    if (hides_scroll_buttons)                                                             \
        button->set_shown(0);                                                             \
    else                                                                                  \
        button->enable(0);

int ResearchTree::open_tree(int paused, int page, int item)
{
    first_item = item;
    MADE(paused_game, research_tree_message, g_open_tree_statics,
         g_researches_dialog_title_in_researchmade_2_text,
         destruct_researches_dialog_title_in_researchmade_2_text,
         "translateResearchesDialogTitle", 42, research_stopped, g_pause_researching_in_researchmade_2_text,
         destruct_pause_researching_in_researchmade_2_text,
         g_resume_researching_in_researchmade_2_text, destruct_resume_researching_in_researchmade_2_text,
         g_research_tree_dialog_title_in_researchmade_2_text,
         destruct_research_tree_dialog_title_in_researchmade_2_text,
         "translateResearchTreeDialogTitle", g_research_center_money_in_researchmade_2_text,
         destruct_research_center_money_in_researchmade_2_text, g_research_tree_money_number_text,
         destruct_research_tree_money_number_text, shown_money, money_text,
         g_full_dialog_info_game_paused_in_researchmade_2_text,
         destruct_full_dialog_info_game_paused_in_researchmade_2_text, 0x6046, 0x6047, 0x604e,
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
    down_button = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604d, g_looks[43]);
    at.left = at.right;
    at.right += down_width;
    button = new_button();
    up_button = button;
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
    right_button = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604b, g_looks[41]);
    at.top = at.bottom;
    at.bottom += side_height;
    button = new_button();
    left_button = button;
    button->make_button(g_empty_text, 0x90000000, &at, this, 0x604a, g_looks[42]);
    CANT_SCROLL(left_button)
    CANT_SCROLL(right_button)
    CANT_SCROLL(up_button)
    CANT_SCROLL(down_button)
    // The room for the places: four rows, and as many columns as fit
    tree_left = area.left - scaled(-5.0f);
    tree_top = area.top - scaled(-5.0f);
    tree_right = scaled(-4.0f) - scaled(5.0f) - side_width + area.right;
    tree_bottom = scaled(-4.0f) - scaled(5.0f) - down_height + area.bottom;
    rows_shown = 4;
    node_size = (tree_bottom - tree_top) * 3 / 16;
    columns_shown = (tree_right - tree_left) * 4 / (node_size * 5);
    lay_out_tree();
    array_set_size(&node_buttons, columns_shown * rows_shown);
    array_set_size(&shown_nodes, columns_shown * rows_shown);
    array_set_size(&queue_numbers, columns_shown * rows_shown);
    array_set_size(&node_tips, columns_shown * rows_shown);
    for (int i = 0; i < node_buttons.count; i++) {
        node_buttons.elements[i] = 0;
        shown_nodes.elements[i] = 0;
        queue_numbers.elements[i] = 0;
        ControlTip *&tip = node_tips.elements[i];
        if (tip)
            tip->give_up();
        tip = 0;
    }
    first_column = 0;
    first_row = 0;
    clear_tree();
    first_column = 0;
    first_row = 0;
    put();
    refresh_scroll_buttons();
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall research_tree_message(Dialog *window, unsigned message, int id,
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
            g_interface->switch_research_dialog(0);
            return 1;
        case 0x604a: {
            int page = shift();
            if (dialog->first_column > 0) {
                if (page) {
                    dialog->first_column -= dialog->columns_shown;
                    if (dialog->first_column < 0)
                        dialog->first_column = 0;
                } else
                    dialog->first_column--;
                dialog->set_first_shown(dialog->first_column, dialog->first_row);
            }
            dialog->refresh_scroll_buttons();
            return 1;
        }
        case 0x604b:
            dialog->scroll_right(shift());
            return 1;
        case 0x604c: {
            int page = shift();
            if (dialog->first_row > 0) {
                if (page) {
                    dialog->first_row -= dialog->rows_shown;
                    if (dialog->first_row < 0)
                        dialog->first_row = 0;
                } else
                    dialog->first_row--;
                dialog->set_first_shown(dialog->first_column, dialog->first_row);
            }
            dialog->refresh_scroll_buttons();
            return 1;
        }
        case 0x604d:
            dialog->scroll_down(shift());
            return 1;
        case 0x604e:
            g_interface->pause_research(!g_interface->get_part()->player->is_research_paused);
            return 1;
        }
        if ((unsigned)id >= 0x6f80 && id < dialog->rows_shown * dialog->columns_shown + 0x6f80
            && dialog->node_buttons.elements[id - 0x6f80]) {
            int index = id - 0x6f80;
            if (index >= dialog->shown_nodes.count || dialog->shown_nodes.elements[index]->is_done)
                return 1;
            if (in_queue(g_interface->get_part()->get_research_queue(),
                         dialog->shown_nodes.elements[index]->item) != -1)
                g_interface->give_research_hold_command(dialog->shown_nodes.elements[index]->item);
            else
                g_interface->give_research_command(dialog->shown_nodes.elements[index]->item);
            return 1;
        }
        return default_dialog_procedure(dialog, 0, id, param);
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->paused_game)
            pause_game(0);
        g_statistics_open = 0;
        show_panel_tips(1);
        return 1;
    case WM_KEYUP:
        take_key(dialog, id, param);
        return 1;
    case WM_RBUTTONUP:                  // out of the queue
        take_out_of_queue(dialog, param);
        return 1;
    }
    if (!commands_are_blocked())
        return default_dialog_procedure(dialog, message, id, param);
    return 1;
}

void ResearchTree::draw_node(ResearchNode *place, int column, int row)
{
    if (!place)
        return;
    RECT at;
    int size = node_size;
    at.left = (size / 4 + size) * column + size / 8 + tree_left;
    at.right = size + at.left;
    at.top = size / 6 + (size / 3 + size) * row + tree_top;
    at.bottom = size + at.top;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->make_mesh_button(0x90001002, &at, this, columns_shown * row + 0x6f80 + column, 0);
    if (place->is_done)
        button->set_checked(1);
    int index = columns_shown * row + column;
    if (index < node_buttons.count) {
        node_buttons.elements[index] = button;
        shown_nodes.elements[columns_shown * row + column] = place;
    }
    const ResearchItem *item = &g_parameters.items.elements[place->item];
    if (item->mesh_name) {
        Mesh *meshes[9];
        memset(meshes, 0, sizeof meshes);
        const MeshPose *look =
            (const MeshPose *)values_of((g_page_poses & 0xffff0000) + item->mesh_pose);
        Mesh *mesh = load_mesh(item->mesh_name);
        if (meshes[0])
            meshes[0]->release_reference();
        meshes[0] = mesh;
        if (g_animbutton_useconsole)
            button->set_meshes(meshes, g_interface->get_part()->player->colour,
                               g_animbutton_z, g_animbutton_x, g_animbutton_y, g_animbutton_alpha,
                               g_animbutton_beta);
        else {
            int colour = g_interface->get_part()->player->colour;
            button->set_meshes(meshes, colour, look ? look->numbers[2] : 2.0f,
                               look ? look->numbers[0] : 0.0f, look ? look->numbers[1] : 0.0f,
                               look ? look->numbers[3] : 0.0f, look ? look->numbers[4] : 1.0f);
        }
        if (g_animbutton_useconsole)
            button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
        else
            button->set_turning(0.125f, 0.0f, 0.0f);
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
    if (place->queue_place != -1)
        format_wide(&text, L"%d", place->queue_place);
    label->make_text(text.chars(), 0x90000002, &corner, button->mesh_window,
                     columns_shown * row + 0x7000 + column, g_looks[2]);
    index = columns_shown * row + column;
    if (index < queue_numbers.count)
        queue_numbers.elements[index] = label;
    make_node_tip(place, column, row);
    draw_node_lines(place, &at, column, row);
    place->needs_drawing = 0;
    drop_text(text);
}

// How far a line to the right of a place goes: to the next column, or to the
// room's edge
#define REACH(end, where)                                                                 \
    if (column < columns_shown - 1)                                                       \
        end = node_size / 4 + where->right;                                               \
    else {                                                                                \
        int gap = scaled(-5.0f);                                                          \
        int edge = tree_right;                                                            \
        if (node_size / 8 - gap + where->right >= edge)                                   \
            edge -= gap;                                                                  \
        end = node_size / 4 + where->right;                                               \
        if (edge <= end)                                                                  \
            end = edge;                                                                   \
    }

void ResearchTree::draw_node_lines(ResearchNode *place, const RECT *where, int column, int row)
{
    if (!place)
        return;
    RECT area = {0, 0, 0, 0};
    place_inside_frame(&area);
    if (place->children.count > 0) {
        // To the ones under it: the first is beside it, the others below that
        int y = node_size / 2 + where->top;
        int end;
        REACH(end, where)
        draw_line(where->right, y, end, y, 0);
        if (place->children.count > 1) {
            unsigned ends = 2;
            int x = node_size / 8 + where->right;
            int top = node_size / 2 + where->top;
            int last = place->children.elements[place->children.count - 1]->row - first_row;
            int bottom;
            if (last < rows_shown) {
                ends = 6;
                bottom = (node_size / 3 + node_size) * (last - row) + top;
            } else
                bottom = tree_bottom;
            draw_line(x, top, x, bottom, ends);
            int count = place->children.count;
            if (count >= rows_shown - row)
                count = rows_shown - row;
            for (int i = 1; i < count; i++) {
                int left = node_size / 8 + where->right;
                REACH(end, where)
                y = (place->children.elements[i]->row - first_row - row)
                        * (node_size / 3 + node_size)
                    + node_size / 2 + where->top;
                draw_line(left, y, end, y, 1);
            }
        }
    }
    // From the one above it, when that isn't shown
    ResearchNode *above = place->parent_node;
    if (above && above->shown_row == -1 && above->children.count > 0) {
        int number = 0;
        for (; number < above->children.count; number++)
            if (place == above->children.elements[number])
                break;
        if (number < above->children.count) {
            if (place == above->children.elements[0]) {
                int y = node_size / 2 + where->top;
                int left = where->left - node_size / 4;
                if (left < area.left)
                    left = area.left;
                draw_line(left, y, where->left, y, 0);
            }
            above = place->parent_node;
            int count = above->children.count;
            if (count > 1
                && (number == 0 || above->children.elements[number - 1]->shown_row == -1)) {
                int x = where->left - node_size / 8;
                int top;
                unsigned ends;
                if (number == 0) {
                    ends = 2;
                    top = node_size / 2 + where->top;
                } else {
                    top = tree_top;
                    ends = 0;
                }
                int last = above->children.elements[count - 1]->row - first_row;
                int bottom;
                if (last < rows_shown) {
                    ends |= 4;
                    bottom = (node_size / 3 + node_size) * (last - row) + node_size / 2 + where->top;
                } else
                    bottom = tree_bottom;
                draw_line(x, top, x, bottom, ends);
            }
            if (place != place->parent_node->children.elements[0]) {
                int y = node_size / 2 + where->top;
                draw_line(where->left - node_size / 8, y, where->left, y, 1);
            }
        }
    }
}

void ResearchTree::draw_line(int left, int top, int right, int bottom, unsigned ends)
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
    line->make_byte_text(g_empty_text, 0x90000000, &at, this, node_lines.count + 0x7080,
                         g_looks[look]);
    int index = node_lines.count;
    array_set_size(&node_lines, index + 1);
    node_lines.elements[index] = line;
}

// --- a place's tip -----------------------------------------------------------------------

STATIC_TEXT(g_research_tree_cost_format_text, destruct_research_tree_cost_format_text)
STATIC_TEXT(g_research_node_cost_text, destruct_research_node_cost_text)
STATIC_TEXT(g_research_node_time_text, destruct_research_node_time_text)
STATIC_TEXT(g_research_node_state_text, destruct_research_node_state_text)

// A text made of others, taken for one of them
struct JoinedText : public WideText {
    __forceinline JoinedText() {}
    __forceinline ~JoinedText() { drop_text(*this); }
};

extern "C" void __stdcall research_node_tip(ResearchNode *place, WideText *out)
{
    if (!place) {
        empty_text(*out);
        return;
    }
    const ResearchItem *item = &g_parameters.items.elements[place->item];
    {
        ByteText key;
        key.make("translate");
        key.append(item->name);
        look_up_text(out, key.buffer->text);
        key.release();
    }
    if (place->is_done)
        return;
    START_STATIC(g_research_tree_cost_format_text, g_research_node_tip_statics, 1,
                 destruct_research_tree_cost_format_text)
    START_STATIC(g_research_node_cost_text, g_research_node_tip_statics, 2, destruct_research_node_cost_text)
    START_STATIC(g_research_node_time_text, g_research_node_tip_statics, 4, destruct_research_node_time_text)
    look_up_once(g_research_tree_cost_format_text, "translateResearchTreeCostFormat");
    format_wide(&g_research_node_cost_text, g_research_tree_cost_format_text.chars(), place->money_left);
    research_tree_time_text(place->time_left, &g_research_node_time_text);
    {
        JoinedText a, b, c, d;
        share_text(*out,
                   *join_wide_texts(&d,
                                    join_wide_text_and_characters(&c,
                                                                  join_wide_texts(&b, join_wide_text_and_characters(&a, out, g_line_end),
                                                                                  &g_research_node_cost_text),
                                                                  g_line_end),
                                    &g_research_node_time_text));
    }
    if (place->queue_state != -1) {
        START_STATIC(g_research_node_state_text, g_research_node_tip_statics, 8,
                     destruct_research_node_state_text)
        queue_state_text(place->queue_state, &g_research_node_state_text);
        JoinedText a, b;
        share_text(*out,
                   *join_wide_texts(&b, join_wide_text_and_characters(&a, out, g_line_end),
                                    &g_research_node_state_text));
    }
}

int PlaceTip::show_tip(DWORD ticks)
{
    if (!(tip_flags & 0x10000)) {
        int y = g_mouse_position_y / 8;
        int x = g_mouse_position / 8;
        POINT point = { x, y };
        if (PtInRect(&shown_over, point) && (!control || child_window_at(x, y) == control)) {
            if (show_tick == -1) {
                last_x = x;
                show_tick = ticks;
                last_y = y;
                return 1;
            }
            if (show_tick >= ticks) {
                if (x != last_x || y != last_y) {
                    last_x = x;
                    show_tick = ticks;
                    last_y = y;
                }
                return 1;
            }
            int hidden = tip_flags & 0x4000;
            if (!hidden && (!node || !node->needs_drawing))
                return 1;
            if (node && node->needs_drawing) {
                node->needs_drawing = 0;
                research_node_tip(node, &tip_text);
                SIZE size = measure_text(tip_text.chars(), 0, g_looks[19]->found_font_first(0),
                                         -1, 0);
                int across = screen_place.right - screen_place.left;
                if (across < size.cx || across - size.cx > 10) {
                    screen_place.right = screen_place.left + magnitude(g_looks[19]->width) + size.cx;
                    images.set_size_called(0, -1, 1);
                }
                int height = screen_place.bottom - screen_place.top;
                if (height < size.cy || height - size.cy > 10) {
                    screen_place.bottom = screen_place.top + magnitude(g_looks[19]->height) + size.cy;
                    images.set_size_called(0, -1, 1);
                }
            }
            if (!hidden) {
                update();
                return 1;
            }
            int below = (int)(g_dialog_unit_scale * 24.0f);
            tip_flags &= ~0x4000;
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
    if (show_tick != -1) {
        show_tick = -1;
        if (!(tip_flags & 0x4000)) {
            tip_flags |= 0x4000;
            update();
        }
    }
    return 1;
}
