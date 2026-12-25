// More of the pages of items and of the panels they're in (src/pages.h;
// the rest is in src/pages.cpp): a page made, an item's texts changed, tips
// closed, and what the panels leave of the screen.
#include <windows.h>
#include <stdlib.h>
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "pagestrings.h"
#include "building.h"
#include "production.h"
#include "vehicle.h"
#include "dialog.h"
#include "builder.h"
#include "looks.h"
#include "port.h"
#include "gamestate.h"

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int g_game_state;            // the game's state (src/natives_player.cpp)
extern "C" int g_screen_width;          // the screen's width
extern "C" int g_screen_height;         // and height
extern "C" Building *g_production_building;  // the building whose production is shown
extern "C" CountedObject *g_page_builder;   // or the object that builds
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int a,
                                   int b);      // a text cut to a width (src/selection.cpp)
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);

extern "C" float g_screen_scale;        // the interface's scale
extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down,
extern "C" BYTE g_right_shift_key;      // and the right one

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

// --- the pages of items -----------------------------------------------------

// Made as a page of the tabs, its name the long or the short one by the
// tabs' shape; the page they showed has its tips turned off
int ItemPage::make_item_page(TabControl *tabs, int index, WideText *name,
                             WideText *name_short)
{
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(g_item_page_name_text, g_make_item_page_statics, 1, destruct_item_page_name_text)
    tabs->place_inside_frame(&rect);
    make_inner_dialog(0x10000001, &rect, 0);
    if (rect.right - rect.left > rect.bottom - rect.top)
        g_item_page_name_text.ref(name);
    else
        g_item_page_name_text.ref(name_short);
    if (tabs->page_index >= 0) {
        Dialog *shown = (Dialog *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            if (shown->class_bits() == 1) {
                SelectionPage *page = (SelectionPage *)tabs->current();
                page->turn_command_tips(0);
                page->turn_picture_tip(0);
                page->turn_bar_tips_called(0);
            } else
                ((ItemPage *)tabs->current())->keep_tips_shown(1, 0);
        }
    }
    if (!tabs->insert_page(index, this, g_item_page_name_text.buffer->text, 0))
        return 0;
    if (outermost() && g_selection_panel && outermost() == g_selection_panel)
        is_in_game_panel = 1;
    else if (outermost() && g_production_panel && outermost() == (Dialog *)g_production_panel)
        is_in_production_panel = 1;
    return make_arrows(&rect);
}

// The line of an item's tip changed, and what its label shows: the line, or
// its name
void ItemPage::set_own_tip_text(int index, WideText *text)
{
    if (index >= own_tip_texts.count || index >= names.count)
        return;
    own_tip_texts.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item ||
        index - first_item >= item_buttons.count)
        return;
    if (has_second_text() && index >= second_texts.count)
        return;
    if (has_third_text() && index >= third_texts.count)
        return;
    if (has_own_tips() && index < own_tip_texts.count &&
        own_tip_texts.elements[index].buffer->length) {
        START_STATIC(g_set_own_text, g_set_own_tip_text_statics, 1, destruct_set_own_text)
        g_set_own_text.ref(&own_tip_texts.elements[index]);
        wrap_text(&g_set_own_text, item_text_width, g_looks[52], -1, 1);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&g_set_own_text);
    } else if (g_items_have_tips && has_item_names()) {
        if (has_own_tips() && index - first_item < item_names.count &&
            item_names.elements[index - first_item]) {
            START_STATIC(g_set_own_shown_text, g_set_own_tip_text_statics, 4, destruct_set_own_shown_text)
            item_names.elements[index - first_item]->get_text(&g_set_own_shown_text);
            if (g_set_own_shown_text.buffer->length) {
                WideText empty;
                empty.init();
                item_names.elements[index - first_item]->set_text(&empty);
                empty.release();
            }
        }
    } else {
        START_STATIC(g_set_own_name_text, g_set_own_tip_text_statics, 2, destruct_set_own_name_text)
        g_set_own_name_text.ref(&names.elements[index]);
        wrap_text(&g_set_own_name_text, item_text_width, g_looks[52], -1, 0);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&g_set_own_name_text);
    }
}

// A bar of an item being made, and its texts beside it: made again narrower
// than they were, 3/5 of the width for the second and what's left for the third
void ItemPage::show_progress_bar(int index, int whole, int left)
{
    hide_progress_bar();
    int first = first_item;
    progress_item = index;
    progress_whole = whole;
    progress_left = left;
    if (index < first || index >= items_shown + first)
        return;
    progress_place = index - first;
    int height = g_looks[17]->height;
    RECT rect = { 0, 0, 0, 0 };
    RECT bar = { 0, 0, 0, 0 };
    item_buttons.elements[progress_place]->place_inside_frame(&rect);
    bar.left = rect.left - (int)(g_screen_scale * -2.0f);
    int edge = (int)(g_screen_scale * 2.0f);
    bar.right = rect.right - edge;
    bar.bottom = rect.bottom - edge;
    bar.top = bar.bottom - height;
    progress_bar = new_bar();
    progress_bar->make_progress_bar(0x90800000, &bar, item_buttons.elements[progress_place]->mesh_window,
                                    0x6012, 0);
    progress_bar->set_range(0, progress_whole);
    progress_bar->set_value(progress_left);
    SIZE size = measure_byte_text(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    if (has_second_text() && !(g_items_have_tips && has_tip_line())) {
        second_text_controls.elements[progress_place]->close();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        int step = (int)(g_screen_scale * -2.0f);
        line.left -= step;
        line.bottom += step - g_looks[17]->height;
        line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
        TextControl *label = new_label();
        label->make_text(second_texts.elements[first_item + progress_place].buffer->text, 0x90000000,
                         &line, item_buttons.elements[progress_place]->mesh_window, progress_place + 0x6300,
                         g_looks[52]);
        second_text_controls.elements[progress_place] = label;
    }
    if (has_third_text() && !(g_items_have_tips && has_third_tip_line())) {
        third_text_controls.elements[progress_place]->close();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        edge = (int)(g_screen_scale * 2.0f);
        line.right -= edge;
        line.bottom += (int)(g_screen_scale * -2.0f) - g_looks[17]->height;
        line.top = line.bottom - edge - size.cy;
        TextControl *label = new_label();
        label->make_text(third_texts.elements[first_item + progress_place].buffer->text, 0x90000002,
                         &line, item_buttons.elements[progress_place]->mesh_window, progress_place + 0x6380,
                         g_looks[52]);
        third_text_controls.elements[progress_place] = label;
    }
}

// The bar closed, and its texts as wide as the others'
void ItemPage::hide_progress_bar()
{
    if (!progress_bar) {
        progress_item = -1;
        return;
    }
    progress_bar->close();
    progress_bar = 0;
    RECT rect = { 0, 0, 0, 0 };
    item_buttons.elements[progress_place]->place_inside_frame(&rect);
    SIZE size = measure_byte_text(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    if (has_second_text() && !(g_items_have_tips && has_tip_line())) {
        second_text_controls.elements[progress_place]->close();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        line.left += (int)(g_screen_scale * 2.0f);
        line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
        TextControl *label = new_label();
        label->make_text(second_texts.elements[first_item + progress_place].buffer->text, 0x90000000,
                         &line, item_buttons.elements[progress_place]->mesh_window, progress_place + 0x6300,
                         g_looks[52]);
        second_text_controls.elements[progress_place] = label;
    }
    if (has_third_text() && !(g_items_have_tips && has_third_tip_line())) {
        third_text_controls.elements[progress_place]->close();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        int edge = (int)(g_screen_scale * 2.0f);
        line.right -= edge;
        line.top = line.bottom - edge - size.cy;
        TextControl *label = new_label();
        label->make_text(third_texts.elements[first_item + progress_place].buffer->text, 0x90000002,
                         &line, item_buttons.elements[progress_place]->mesh_window, progress_place + 0x6380,
                         g_looks[52]);
        third_text_controls.elements[progress_place] = label;
    }
    progress_place = -1;
    progress_item = -1;
}

void ItemPage::forget_meshes_called()
{
    forget_meshes();
}

// Its messages (Windows' numbers): a button (0): the arrows (0x6010 back,
// 0x6011 forward; with Shift by all it shows) and the items (from 0x6200);
// a double click (0x203) and the right button let go (0x205) over an item
int ItemPage::page_message(unsigned message, unsigned id, unsigned position)
{
    int i, count;
    switch (message) {
    case 2:
        return 1;
    case 0:
        switch (id) {
        case 0x6010: {
            int page = (g_left_shift_key & 0x80) || (g_right_shift_key & 0x80);
            if (first_item) {
                if (page) {
                    if (first_item > items_shown)
                        first_item -= items_shown;
                    else
                        first_item = 0;
                } else
                    first_item--;
                show_from_first();
            }
            refresh_arrows();
            return 1;
        }
        case 0x6011:
            scroll_forward((g_left_shift_key & 0x80) || (g_right_shift_key & 0x80));
            return 1;
        }
        if (id < 0x6200 || (short)id >= items_shown + 0x6200)
            return 0;
        if (has_kept_buttons()) {
            if (has_toggle_buttons()) {
                int &pressed = pressed_marks.elements[first_item + id - 0x6200];
                pressed = !pressed;
            } else if ((int)(id - 0x6200) < item_buttons.count)
                item_buttons.elements[id - 0x6200]->set_checked(
                    pressed_marks.elements[first_item + id - 0x6200]);
        }
        item_pressed(first_item + id - 0x6200, 0);
        return 1;
    case 0x203:
        count = item_buttons.count;
        for (i = 0; i < count; i++) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&item_buttons.elements[i]->screen_place, point)) {
                item_pressed(first_item + i, 1);
                return 1;
            }
        }
        return 0;
    case 0x205:
        if (!is_dragging) {
            count = item_buttons.count;
            for (i = 0; i < count; i++) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(&item_buttons.elements[i]->screen_place, point)) {
                    if (item_right_pressed(first_item + i))
                        return 1;
                    break;
                }
            }
            if (right_button_switches_tab() && g_right_button_switches_tab && outermost()) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(TEMPORARY(outermost()->inner_place()), point)) {
                    show_next_tab();
                    return 1;
                }
            }
        } else {
            right_button_down = 0;
            is_dragging = 0;
        }
        return 0;
    }
    return 0;
}

// The player's buildings into the page's list, by their +0xc
static __forceinline void insert_before(ObjectArray *list, int index, CountedObject *object)
{
    insert_at(list, index, object);
}

extern "C" void __stdcall find_unit_makers(ObjectArray *buildings)
{
    ObjectArray *&own = *g_interface->get_part()->buildings_slot();
    Building *held = 0;
    int i;
    if (buildings->count > 0) {
        CountedObject **gone = buildings->elements;
        for (int count = buildings->count; count; count--, gone++)
            FUN_00497010(gone);
        buildings->count = 0;
    }
    i = -1;
    while (List<ByDestructor>::next_live(own, i)) {
        Building *old = held;
        held = (Building *)own->elements[i];
        if (held)
            held->references++;
        if (old)
            old->give_up();
        int place, count = buildings->count;
        for (place = 0; place < count; place++)
            if (held->entry_id < ((Building *)buildings->elements[place])->entry_id) {
                insert_before(buildings, place, held);
                break;
            }
        if (place == count)
            add(buildings, held);
    }
    if (held)
        held->give_up();
}

// --- the panel of what's made -----------------------------------------------

extern "C" int __stdcall panel_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall LS_00635430(Dialog *window, unsigned message, int id, int param);

// The panel's messages (Windows' numbers): made (1), let go of (2), drawn
// again as the options have changed (0x14), and its tabs' page chosen
// (-0x228); the rest goes to the page shown
extern "C" int __stdcall production_panel_message(ProductionPanel *panel, unsigned message, int id, int param)
{
    if (panel_message(panel, message, id, param))
        return 1;
    int i;
    ItemPage *page;
    switch (message) {
    case 1:
        panel->shown_kind = 0;
        panel->show_selected();
        panel->had_tab_tips = g_tab_tips_shown;
        return 1;
    case 2:
        if (panel->page_tabs)
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++)
                page->page_message(2, id, param);
        clear(g_production_building, 0);
        clear(g_page_builder, 0);
        return 1;
    case 0x14:
        if (!panel->shown_kind) {
            if (panel->page_tabs) {
                panel->page_tabs->close();
                panel->page_tabs = 0;
            }
            panel->close_page_tips();
        } else if (panel->page_tabs) {
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++) {
                if (!g_items_have_tips)
                    continue;
                int shown;
                if (page->is_in_game_panel)
                    shown = g_panels_shown & 0x10;
                else if (page->is_in_production_panel)
                    shown = g_panels_shown & 0x20;
                else
                    continue;
                if (shown)
                    page->make_tips();
                else
                    page->close_tips();
            }
        }
        panel->make_page_tips();
        if (!(g_panels_shown & 0x20) && g_focus_window == panel)
            set_window(g_focus_window, (Window *)0);
        return 1;
    case (unsigned)-0x228:
        if (panel->page_tabs)
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++)
                page->keep_tips_shown(panel->page_tabs->current() == page, i == param);
        return 1;
    }
    if (commands_are_blocked())
        return 1;
    if (panel->page_tabs && panel->page_tabs->current() && panel->shown_kind &&
        ((ItemPage *)panel->page_tabs->current())->page_message(message, id, param))
        return 1;
    return LS_00635430(panel, message, id, param);
}

// Where the panel is for an object kept: the page shown, and the first item
// each page shows
extern "C" PageArray<PagePlace, PagePlaceArray> g_page_places;

static __forceinline int place_of(CountedObject *object)
{
    for (int i = 0, count = g_page_places.count; i < count; i++)
        if (g_page_places.elements[i].object == object)
            return i;
    return -1;
}

static __forceinline void set_place(PagePlace &place, const PagePlace &from)
{
    CountedObject *old = place.object;
    place.object = from.object;
    if (place.object)
        place.object->references++;
    if (old)
        old->give_up();
    place.page = from.page;
    int count = from.first_items.count;
    ((Words *)&place.first_items)->set_size_called(count, -1, 1);
    int *to = place.first_items.elements;
    for (const int *item = from.first_items.elements; count; count--)
        *to++ = *item++;
}

void ProductionPanel::keep_place(CountedObject *object)
{
    if (!page_tabs)
        return;
    int shown = page_tabs->page_index;
    if (shown == -1)
        shown = 0;
    int place = place_of(object);
    if (place == -1) {
        PagePlace kept;
        kept.object = 0;
        kept.first_items.construct();
        kept.page = 0;
        kept.object = object;
        if (object)
            object->references++;
        int index = g_page_places.count;
        if (index >= g_page_places.count)
            ((PagePlaceArray *)&g_page_places)->set_size(index + 1, -1, 1);
        set_place(g_page_places.elements[index], kept);
        place = g_page_places.count - 1;
        kept.destroy();
    }
    g_page_places.elements[place].page = shown;
    g_page_places.elements[place].first_items.clear();
    ItemPage *page;
    for (int i = 0; (page = (ItemPage *)page_tabs->page(i)) != 0; i++) {
        int first = page->first_item;
        int index = g_page_places.elements[place].first_items.count;
        g_page_places.elements[place].first_items.set_size(index + 1);
        g_page_places.elements[place].first_items.elements[index] = first;
    }
}

static __forceinline ProductionPage *new_page()
{
    ProductionPage *page = (ProductionPage *)allocate_cleared(sizeof *page);
    return page ? page->construct() : 0;
}

// Shows what a building makes: its pages by what sort of building it is
void ProductionPanel::show_building(CountedObject *object)
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    close_page_tips();
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    page_tabs = tabs ? tabs->construct() : 0;
    page_tabs->make_tabs(0x90000000, TEMPORARY(inner_place()), this, 0x6014, 0);
    Building *old = g_production_building;
    g_production_building = (Building *)object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    int kind = g_production_building->values()->kind;
    if (kind == 7) {
        ProductionPage *page = new_page();
        page->make_production_page(page_tabs, 0, 2);
        if (page)
            page->release_reference();
    } else {
        ProductionPage *first = new_page();
        ProductionPage *second;
        if (kind == 0x21) {
            first->make_production_page(page_tabs, 0, 0x10);
            second = new_page();
            second->make_production_page(page_tabs, 1, 0x20);
        } else {
            first->make_production_page(page_tabs, 0, 1);
            second = new_page();
            second->make_production_page(page_tabs, 1, 4);
        }
        if (second)
            second->release_reference();
        if (first)
            first->release_reference();
    }
    show_kept_place(g_production_building);
    make_page_tips();
}

// Its pages' tips made again, if the options have them and the tabs are
// wider than they're tall
void ProductionPanel::make_page_tips()
{
    CLOSE_TIPS_CALLED(tab_tips)
    if (!(g_panels_shown & 0x20) || !page_tabs || !g_tab_tips_shown)
        return;
    RECT rect = inner_place();
    RECT again = inner_place();
    if (again.right - again.left >= rect.bottom - rect.top)
        return;
    rect.left = rect.top = rect.right = rect.bottom = 0;
    START_STATIC(g_production_tab_tip_text, g_make_page_tips_statics, 1, destruct_production_tab_tip_text)
    Dialog *page;
    for (int i = 0; (page = page_tabs->page(i)) != 0; i++) {
        WideText text;
        const char *key;
        if (page->class_bits() == 8) {
            switch (((ProductionPage *)page)->record_kinds) {
            case 1:
                key = "translateTabProductionLandTip";
                break;
            case 2:
                key = "translateTabProductionWaterTip";
                break;
            case 4:
                key = "translateTabProductionAirTip";
                break;
            case 0x10:
                key = "translateTabProductionMilitaryTip";
                break;
            case 0x20:
            default:
                key = "translateTabProductionCivilTip";
                break;
            }
        } else {
            switch (((BuilderPage *)page)->building_group) {
            case 0:
                key = "translateTabBuildingsProductionTip";
                break;
            case 1:
                key = "translateTabBuildingsEconomyTip";
                break;
            case 2:
                key = "translateTabBuildingsDefenseTip";
                break;
            case 3:
            default:
                key = "translateTabBuildingsOtherTip";
                break;
            }
        }
        text.init();
        look_up_once(text, key);
        g_production_tab_tip_text.ref(&text);
        text.release();
        {
            HeldWindow label((Window *)page_tabs->labels.elements[i]);
            rect = label.window->screen_place;
        }
        ControlTip *tip = new_tip();
        tip->make_tip(g_production_tab_tip_text.buffer->text, &rect, 1, 0, 0, 0);
        if (g_statistics_open)
            tip->set_on(0);
        ADD_TIP(tab_tips, tip)
    }
}

// Made, as a page of the tabs: for what's made on land (1), on water (2), in
// the air (4), for the military (0x10) or the civilians (0x20)
#define NAMES(long_, bit, long_destroyed, long_key, short_, bit_2, short_destroyed, short_key, guard) \
    START_STATIC(long_, guard, bit, long_destroyed)                            \
    START_STATIC(short_, guard, bit_2, short_destroyed)                        \
    if (!long_.buffer->length) {                                               \
        look_up_text(&long_, long_key);                                        \
        look_up_text(&short_, short_key);                                      \
    }                                                                          \
    name.ref(&long_);                                                          \
    name_short.ref(&short_);

int ProductionPage::make_production_page(TabControl *tabs, int index, int sort)
{
    WideText name;
    WideText name_short;
    name.init();
    name_short.init();
    switch (sort) {
    case 1:
        NAMES(g_tab_production_land_long_in_itempages_text, 1,
              destruct_tab_production_land_long_in_itempages_text, "translateTabProductionLandLong",
              g_tab_production_land_short_in_itempages_text, 2,
              destruct_tab_production_land_short_in_itempages_text, "translateTabProductionLandShort",
              g_make_production_page_statics)
        break;
    case 2:
        NAMES(g_tab_production_water_long_in_itempages_text, 4,
              destruct_tab_production_water_long_in_itempages_text, "translateTabProductionWaterLong",
              g_tab_production_water_short_in_itempages_text, 8,
              destruct_tab_production_water_short_in_itempages_text, "translateTabProductionWaterShort",
              g_make_production_page_statics)
        break;
    case 4:
        NAMES(g_tab_production_air_long_in_itempages_text, 0x10,
              destruct_tab_production_air_long_in_itempages_text, "translateTabProductionAirLong",
              g_tab_production_air_short_in_itempages_text, 0x20,
              destruct_tab_production_air_short_in_itempages_text, "translateTabProductionAirShort",
              g_make_production_page_statics)
        break;
    case 0x10:
        NAMES(g_tab_production_military_long_in_itempages_text, 0x40,
              destruct_tab_production_military_long_in_itempages_text, "translateTabProductionMilitaryLong",
              g_tab_production_military_short_in_itempages_text, 0x80,
              destruct_tab_production_military_short_in_itempages_text, "translateTabProductionMilitaryShort",
              g_make_production_page_statics)
        break;
    case 0x20:
        NAMES(g_tab_production_civil_long_in_itempages_text, 1,
              destruct_tab_production_civil_long_in_itempages_text, "translateTabProductionCivilLong",
              g_tab_production_civil_short_in_itempages_text, 2,
              destruct_tab_production_civil_short_in_itempages_text, "translateTabProductionCivilShort",
              DAT_00780e9c)
        break;
    }
    int made = make_item_page(tabs, index, &name, &name_short);
    record_kinds = sort;
    refill();
    name_short.release();
    name.release();
    return made;
}

// A record's name changed, with the number of the group it's for, or -1
void ProductionPage::set_group_number(int id, int index, int group)
{
    if (!g_production_building)
        return;
    ProductionRecord *record = g_production_building->record_in_production(id);
    if (!record)
        return;
    START_STATIC(g_grouped_record_text, g_set_group_number_statics, 1, destruct_grouped_record_text)
    g_grouped_record_text.ref(&record->record_name);
    if (group != -1) {
        START_STATIC(g_new_unit_group_format_in_itempages_text, g_set_group_number_statics, 2,
                     destruct_new_unit_group_format_in_itempages_text)
        START_STATIC(g_grouped_record_group_text, g_set_group_number_statics, 4,
                     destruct_grouped_record_group_text)
        look_up_once(g_new_unit_group_format_in_itempages_text, "translateNewUnitGroupFormat");
        format_wide(&g_grouped_record_group_text, g_new_unit_group_format_in_itempages_text.buffer->text,
                    group + 1);
        g_grouped_record_text.append(L'\n');
        g_grouped_record_text.append(g_grouped_record_group_text.buffer->text);
    }
    set_item_name(index, &g_grouped_record_text);
}

// --- the screen -------------------------------------------------------------

// Where something of a size goes to be in the middle of what the panels
// leave of the screen
extern "C" void __stdcall middle_of_free_screen(int width, int height, POINT *place)
{
    Type_0041dee0 screen;
    screen.FUN_0041dee0(0, 0, g_screen_width, g_screen_height);
    RECT room = screen;
    if (g_top_bar) {
        RECT panel = g_top_bar->screen_place;
        if (g_panels_shown & 8)
            room.bottom = panel.top;
        else
            room.top = panel.bottom;
    }
    if (g_selection_panel && g_panels_shown & 0x10) {
        RECT panel = g_selection_panel->screen_place;
        switch (g_panels_shown & 3) {
        case 0:
            room.top = panel.bottom;
            break;
        case 2:
            room.left = panel.right;
            break;
        case 3:
            room.right = panel.left;
            break;
        default:
            room.bottom = panel.top;
            break;
        }
    }
    if (g_production_panel && g_panels_shown & 0x20) {
        RECT panel = g_production_panel->screen_place;
        int down = g_game_state < GAME_NONE && (g_panels_shown & 3) >= 2;   // above or below, not beside
        int side = ~g_panels_shown & 4;
        if (!down)
            side |= 8;
        switch (side) {
        case 0:
            room.top = panel.bottom;
            break;
        case 4:
            room.bottom = panel.top;
            break;
        case 8:
            room.left = panel.right;
            break;
        case 12:
            room.right = panel.left;
            break;
        }
    }
    place->x = (room.right - room.left - width) / 2 + room.left;
    place->y = (room.bottom - room.top - height) / 2 + room.top;
}

// --- what an object can build -----------------------------------------------

extern "C" WORD g_later_commands[8];    // the eight commands after the buildings,
extern "C" int DAT_00746694[8];         // and whether each has a price

// A command's name, and what it costs the object, by its place among those
// it has
void BuilderPage::command_texts(int index, WideText *name, WideText *cost)
{
    int item, n = -1;
    for (item = 0; item < 8; item++) {
        if (extra_commands & 1 << item)
            n++;
        if (n == index)
            break;
    }
    if (item < 8) {
        SelectionCommandArray *commands = g_interface->get_commands();
        int command = commands->index_of(g_later_commands[item]);
        if (command != -1)
            name->ref(&commands->elements[command].command_name);
        else
            empty_text(*name);
        if (DAT_00746694[item] && g_page_builder) {
            int price = ((BuilderVehicle *)g_page_builder)->FUN_004473e0(g_later_commands[item]);
            if (price > 0) {
                format_wide(cost, L"%d", price);
                return;
            }
        }
    } else
        empty_text(*name);
    empty_text(*cost);
}
