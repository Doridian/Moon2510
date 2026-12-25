// The dialogs over a level where things are made: the construction (its
// small functions only), the researches in a list and the research tree
// (src/dialog.h).
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "player.h"

static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata
extern "C" int is_paused();             // whether the game is paused

extern "C" int g_old_pause_button;      // the button that stops the researches has a look
extern "C" const char g_empty_text[];   // an empty text

extern "C" BYTE g_construction_dialog_message_statics, g_researches_dialog_message_statics,
    g_refresh_statics_3, g_refresh_statics_4,
    g_research_tree_message_statics;

// A control of a dialog's says that the game is paused, or nothing
#define SAY_PAUSED(id, string, guard, destroyed)                              \
    Control *control = (Control *)this->control(id);                          \
    if (control) {                                                            \
        START_STATIC(string, guard, 1, destroyed)                             \
        look_up(string, "translateFullDialogInfoGamePaused");                 \
        WideText text;                                                          \
        text.init();                                                          \
        if (is_paused())                                                      \
            share_text(text, string);                                         \
        control->set_text(&text);                                             \
        drop_text(text);                                                      \
    }

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// The button that stops the player's researches, or lets them go on: as they
// are now, if shown says otherwise
#define SHOW_STOPPED(shown, id, pause, resume, guard, pause_destroyed, resume_destroyed, after)  \
    if (shown != g_interface->get_part()->player->is_research_paused) {       \
        shown = g_interface->get_part()->player->is_research_paused;          \
        Control *button = (Control *)control(id);                             \
        if (button) {                                                         \
            if (g_old_pause_button) {                                         \
                RECT place = button->screen_place;                            \
                button->close();                                              \
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, id,  \
                                          g_looks[shown ? 39 : 37]);          \
                after                                                         \
                return;                                                       \
            }                                                                 \
            START_STATIC(pause, guard, 2, pause_destroyed)                    \
            START_STATIC(resume, guard, 4, resume_destroyed)                  \
            if (!pause.buffer->length) {                                      \
                look_up_text(&pause, "translatePauseResearching");            \
                look_up_text(&resume, "translateResumeResearching");          \
            }                                                                 \
            WideText text;                                                    \
            text.init();                                                      \
            if (g_interface->get_part()->player->is_research_paused)          \
                share_text(text, resume);                                     \
            else                                                              \
                share_text(text, pause);                                      \
            button->set_text(&text);                                          \
            drop_text(text);                                                  \
        }                                                                     \
    }

// All the money of the player whose part is shown: that of each of its
// parts with labs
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

Dialog *TabControl::page_called(int index)
{
    return page(index);
}

// --- the construction ------------------------------------------------------------

int ConstructionDialog::own_class_bits()
{
    return 10;
}

int ConstructionDialog::makes_records()
{
    return is_for_buildings == 0;
}

int ConstructionDialog::changes_buildings()
{
    return is_for_buildings == 1;
}

STATIC_TEXT(g_full_dialog_info_game_paused_in_constructionmade_text,
            destruct_full_dialog_info_game_paused_in_constructionmade_text)

void ConstructionDialog::say_paused()
{
    SAY_PAUSED(0x603d, g_full_dialog_info_game_paused_in_constructionmade_text,
               g_construction_dialog_message_statics,
               destruct_full_dialog_info_game_paused_in_constructionmade_text)
}

void ConstructionDialog::object_added(CountedObject *object)
{
    if (is_for_buildings == 1
        && g_interface->get_part()->player->research->best_entries[6].count > 0)
        added((Building *)object);
}

void ConstructionDialog::object_removed(CountedObject *object)
{
    if (is_for_buildings == 1
        && g_interface->get_part()->player->research->best_entries[6].count > 0)
        building_changed((Building *)object, 0);
}

void ConstructionDialog::building_added(Building *building)
{
    added(building);
}

void ConstructionDialog::record_added(int id)
{
    record_changed(id, -1, 0);
}

int ProductionItemPage::own_class_bits()
{
    return 11;
}

// --- the researches --------------------------------------------------------------

ResearchesDialog *ResearchesDialog::construct()
{
    Dialog::construct();
    tabs = 0;
    money_text = 0;
    shown_money = 0;
    paused_game = 0;
    first_item = 0;
    research_stopped = 0;
    set_vftable(this, &ResearchesDialog::vftable);
    return this;
}

ResearchesDialog *ResearchesDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &ResearchesDialog::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchesDialog::own_class_bits()
{
    return 12;
}

STATIC_TEXT(g_full_dialog_info_game_paused_in_gamedialogs_1_text,
            destruct_full_dialog_info_game_paused_in_gamedialogs_1_text)

void ResearchesDialog::say_paused()
{
    SAY_PAUSED(0x601c, g_full_dialog_info_game_paused_in_gamedialogs_1_text,
               g_researches_dialog_message_statics,
               destruct_full_dialog_info_game_paused_in_gamedialogs_1_text)
}

int ResearchesDialog::take_paused()
{
    int was = paused_game;
    paused_game = 0;
    return was;
}

int ResearchesDialog::take_first_item()
{
    int was = first_item;
    first_item = 0;
    return was;
}

int ResearchesDialog::own_mouse_moved(int x, int y, unsigned keys)
{
    if (tabs && tabs->current() && !tabs->current()->mouse_moved(x, y, keys))
        Dialog::own_mouse_moved(x, y, keys);
    return -1;
}

void ResearchesDialog::labs_changed()
{
    LabPage *page;
    for (int i = 0; (page = (LabPage *)tabs->page(i)) != 0; i++)
        page->refresh(1);
}

STATIC_TEXT(g_research_list_money_text, destruct_research_list_money_text)
STATIC_TEXT(g_pause_research_in_list_text, destruct_pause_research_in_list_text)
STATIC_TEXT(g_resume_research_in_list_text, destruct_resume_research_in_list_text)

void ResearchesDialog::refresh()
{
    int money = all_money();
    if (money != shown_money) {
        shown_money = money;
        START_STATIC(g_research_list_money_text, g_refresh_statics_3, 1, destruct_research_list_money_text)
        format_wide(&g_research_list_money_text, L"%d", shown_money);
        if (money_text)
            money_text->set_text(&g_research_list_money_text);
    }
    LabPage *page;
    for (int i = 0; (page = (LabPage *)tabs->page(i)) != 0; i++)
        page->refresh(0);
    SHOW_STOPPED(research_stopped, 0x601d, g_pause_research_in_list_text, g_resume_research_in_list_text,
                 g_refresh_statics_3, destruct_pause_research_in_list_text,
                 destruct_resume_research_in_list_text, ;)
}

int LabPage::own_class_bits()
{
    return 13;
}

void LabPage::close_tips()
{
    if (!has_tips)
        return;
    int count = tips.count;
    for (int i = 0; i < count; i++) {
        if (tips.elements[i] && tips.elements[i]->is_window_open())
            tips.elements[i]->close_tip();
        ControlTip *none = *(ControlTip *const *)&g_null_object_pages;
        ControlTip **tip = &tips.elements[i];
        if (*tip)
            (*tip)->give_up();
        *tip = none;
    }
    if (tips.count > 0) {
        ControlTip **tip = tips.elements;
        for (int n = tips.count; n; n--, tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        tips.count = 0;
    }
}

void LabPage::set_tips_on(int on)
{
    if (!has_tips)
        return;
    int count = tips.count;
    for (int i = 0; i < count; i++) {
        ControlTip *tip = tips.elements[i];
        if (tip)
            tip->set_on(on);
    }
}

// --- the research tree -----------------------------------------------------------

void ResearchNode::destruct()
{
    int i = 0;
    parent_node = 0;
    for (; i < children.count; i++) {
        ResearchNode *place = children.elements[i];
        if (place) {
            place->destruct();
            deallocate(place);
            children.elements[i] = 0;
        }
    }
    children.set_size(0, -1, 1);
    destroy_array(children, &ResearchNodeArray::vftable);
}

ResearchTree *ResearchTree::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchTree::own_class_bits()
{
    return 14;
}

void ResearchTree::scroll_right(int page)
{
    if (columns - first_column > columns_shown) {
        if (page) {
            if (columns - first_column - columns_shown <= columns_shown) {
                first_column = columns - columns_shown;
                if (first_column < 0)
                    first_column = 0;
            } else
                first_column += columns_shown;
        } else
            first_column++;
        scroll(first_column, first_row);
    }
    refresh_scroll_buttons();
}

void ResearchTree::scroll_down(int page)
{
    if (rows - first_row > rows_shown) {
        if (page) {
            if (rows - first_row - rows_shown <= rows_shown) {
                first_row = rows - rows_shown;
                if (first_row < 0)
                    first_row = 0;
            } else
                first_row += rows_shown;
        } else
            first_row++;
        scroll(first_column, first_row);
    }
    refresh_scroll_buttons();
}

STATIC_TEXT(g_research_tree_money_text, destruct_research_tree_money_text)
STATIC_TEXT(g_pause_research_in_tree_text, destruct_pause_research_in_tree_text)
STATIC_TEXT(g_resume_research_in_tree_text, destruct_resume_research_in_tree_text)

void ResearchTree::refresh()
{
    int money = all_money();
    if (money != shown_money) {
        shown_money = money;
        START_STATIC(g_research_tree_money_text, g_refresh_statics_4, 1, destruct_research_tree_money_text)
        format_wide(&g_research_tree_money_text, L"%d", shown_money);
        if (money_text)
            money_text->set_text(&g_research_tree_money_text);
    }
    SHOW_STOPPED(research_stopped, 0x604e, g_pause_research_in_tree_text, g_resume_research_in_tree_text,
                 g_refresh_statics_4, destruct_pause_research_in_tree_text,
                 destruct_resume_research_in_tree_text,
                 refresh_queue();)
    refresh_queue();
}

STATIC_TEXT(g_full_dialog_info_game_paused_in_gamedialogs_2_text,
            destruct_full_dialog_info_game_paused_in_gamedialogs_2_text)

void ResearchTree::say_paused()
{
    SAY_PAUSED(0x6049, g_full_dialog_info_game_paused_in_gamedialogs_2_text, g_research_tree_message_statics,
               destruct_full_dialog_info_game_paused_in_gamedialogs_2_text)
}

int ResearchTree::take_paused()
{
    int was = paused_game;
    paused_game = 0;
    return was;
}

int ResearchTree::take_first_item()
{
    int was = first_item;
    first_item = 0;
    return was;
}

void ResearchTree::set_first_shown(int column, int row)
{
    scroll(column, row);
}

void ResearchTree::place_node(ResearchNode *place, int hidden)
{
    if (!place)
        return;
    if (hidden) {
        place->shown_column = -1;
        place->shown_row = -1;
        for (int i = 0; i < place->children.count; i++)
            place_node(place->children.elements[i], 1);
        return;
    }
    if (place->column < first_column + columns_shown && place->row < first_row + rows_shown) {
        if (place->column >= first_column && place->row >= first_row) {
            place->shown_column = place->column - first_column;
            place->shown_row = place->row - first_row;
            draw_node(place, place->shown_column, place->shown_row);
        } else {
            place->shown_column = -1;
            place->shown_row = -1;
        }
        for (int i = 0; i < place->children.count; i++)
            place_node(place->children.elements[i], 0);
        return;
    }
    place->shown_column = -1;
    place->shown_row = -1;
    for (int i = 0; i < place->children.count; i++)
        place_node(place->children.elements[i], 1);
}

int ResearchTree::last_row_under(ResearchNode *place)
{
    if (!place)
        return 0;
    int last = place->row;
    int count = place->children.count;
    ResearchNode **child = place->children.elements;
    for (int i = 0; i < count; i++) {
        int row = last_row_under(child[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void ResearchTree::research_done(unsigned item)
{
    ItemPlaceTable::Entry *entry = map_find(nodes_by_item, item);
    if (entry) {
        ResearchNode *place = entry->value;
        if (place) {
            place->is_done = 1;
            place->needs_drawing = 1;
            if (place->shown_column != -1) {
                Button *shown = button(place->shown_column, place->shown_row);
                if (shown)
                    shown->set_checked(1);
            }
        }
    }
}
