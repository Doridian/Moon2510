// The panel of a game (GameInterface, src/game.h): its pages made again, what
// the windows of a game ask (GameInterface::interface_message), and what an
// item of a page does when it's pressed: an object selected or looked at, a
// building chosen to be put somewhere, a command begun.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "buildingkind.h"
#include "command.h"
#include "dialog.h"
#include "interface.h"
#include "levels.h"
#include "lists.h"
#include "marks.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "string.h"
#include "view.h"
#include "commandnumbers.h"
#include "turnflags.h"
#include "race.h"
#include "objectkind.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" unsigned g_panels_shown;     // bits: the panels shown

extern "C" int is_paused();             // whether the game is paused
extern "C" void restart_game();         // whether to start again asked
extern "C" int __stdcall production_panel_message(ProductionPanel *panel, unsigned message, int id,
                                                  int param);
extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0
extern "C" int __stdcall is_camera_on_surface(int view);  // whether a view shows the surface
extern "C" int __stdcall show_surface_in_view(int surface, int view, int again);

extern "C" void destruct_top_bar_number_text();
extern "C" WideText g_top_bar_number_text;
extern "C" BYTE g_make_selection_tabs_statics;

// The messages this answers: Windows', and two of the game's own
const unsigned MADE = 1;                // WM_CREATE
const unsigned GONE = 2;                // WM_DESTROY
const unsigned TIPS = 0x14;
const unsigned OPENED = 0x110;          // WM_INITDIALOG
const unsigned CHOSEN = 0x111;          // WM_COMMAND
const unsigned TAB_CHANGED = 0xfffffdd8;

// The ids of the menu's items
const int MENU_SAVE = 0x2001;
const int MENU_LOAD = 0x2002;
const int MENU_AGAIN = 0x2004;
const int MENU_ALLIES = 0x2007;

// The tabs in the panel, and its two texts of money
const int TABS = 0x210d;
const int MONEY = 0x2110;
const int INCOME = 0x2111;

// The kinds of its pages
const int PAGE_SELECTED = 1;

template <class T>
static __forceinline Window *child(T *window, int id)
{
    return window ? window->control(id) : 0;
}

static __forceinline TabControl *tabs()
{
    return (TabControl *)child(g_selection_panel, TABS);
}

static __forceinline int is_open(Window *window)
{
    return window && window->is_window_open();
}

static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *page = (T *)allocate_cleared(sizeof(T));
    return page ? (page->*constructor)() : 0;
}

template <class T, class U>
static __forceinline void take_page(T *&slot, U *page)
{
    if (slot)
        slot->release_reference();
    slot = page;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
    return 0;
}

// The view gone to a tile of its level, on the layer
static __forceinline void show_tile(int x, int y, int layer)
{
    if (layer != !view_surface()) {
        int surface = view_surface();
        if (current_view())
            show_surface_or_tunnels(!surface, current_view(), 0);
    }
    View *view = current_view();
    if (view && view->cameras[view->camera_index])
        view->cameras[view->camera_index]->look_at(x, y, 1);
}

// The object, or the one that holds the unit
static __forceinline CountedObject *outermost(CountedObject *object)
{
    if (is_kind(object, OBJECT_UNIT_LIST))
        return ((UnitList *)object)->get_given_unit();
    return object;
}

static __forceinline void show_object(CountedObject *object)
{
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    show_tile(place->x >> 8, place->y >> 8, place->z >> 13);
}

// A live element by its place among them, or 0
template <class A>
static __forceinline CountedObject *live_at(A *&list, int place)
{
    int seen = 0;
    int index = -1;
    while (List<Inline>::next_live(list, index)) {
        if (seen == place)
            return list->elements[index];
        seen++;
    }
    return 0;
}

// The one object selected, or 0
static __forceinline CountedObject *only_selected(GameInterface *game)
{
    game->selected[game->level_index].drop_dead();
    if (!game->selected[game->level_index].array)
        return 0;
    int index = -1;
    game->selected[game->level_index].next(&index);
    CountedObject *object = game->selected[game->level_index].array->elements[index];
    if (game->selected[game->level_index].next(&index))
        return 0;
    return object;
}

// --- the pages ----------------------------------------------------------------------------

void GameInterface::make_selection_tabs()
{
    if (!g_selection_panel || !g_selection_panel->control(TABS))
        return;
    TabControl *pages = tabs();
    for (int i = pages->labels.count; --i >= 0; )
        pages->remove_page(i);
    take_page(selection_page, make(&SelectionPage::construct));
    int tab = 0;
    page_tabs[0] = tab++;
    selection_page->make_selection_page(tabs(), page_tabs[0]);
    if (part->player->race == RACE_LC) {
        take_page(build_page, make(&BuildPage::construct));
        page_tabs[1] = tab++;
        build_page->make_build_page(tabs(), page_tabs[1]);
    } else {
        page_tabs[1] = -1;
        take_page(build_page, (BuildPage *)0);
    }
    take_page(buildings_page, make(&BuildingsPage::construct));
    page_tabs[2] = tab++;
    buildings_page->make_buildings_page(tabs(), page_tabs[2]);
    take_page(platoons_page, make(&PlatoonsPage::construct));
    page_tabs[3] = tab++;
    platoons_page->make_platoons_page(tabs(), page_tabs[3]);
    take_page(vehicles_page, make(&VehiclesPage::construct));
    page_tabs[4] = tab++;
    vehicles_page->make_vehicles_page(tabs(), page_tabs[4]);
    selection_page->make_tab_tips();

    if (shown_tab >= tabs()->labels.count)
        shown_tab = 0;
    if (tabs()->page_index != -1 && tabs()->page_index != shown_tab) {
        // the tab shown left, and the one kept chosen
        if (tabs()->current()->class_bits() == PAGE_SELECTED)
            ((SelectionPage *)tabs()->current())->tab_changed(1, 0);
        else
            ((ItemPage *)tabs()->current())->keep_tips_shown(1, 0);
        if (tabs()->page(shown_tab)) {
            if (tabs()->page(shown_tab)->class_bits() == PAGE_SELECTED)
                ((SelectionPage *)tabs()->page(shown_tab))->tab_changed(0, 1);
            else
                ((ItemPage *)tabs()->page(shown_tab))->keep_tips_shown(0, 1);
        }
    }
    tabs()->show_page(shown_tab);

    shown_money = part->money;
    START_STATIC(g_top_bar_number_text, g_make_selection_tabs_statics, 1, destruct_top_bar_number_text)
    format_wide(&g_top_bar_number_text, L"%d", shown_money);
    ((Control *)child(g_top_bar, MONEY))->set_text(&g_top_bar_number_text);
    shown_source_power = part->sum_of_sources();
    format_wide(&g_top_bar_number_text, L"%d", shown_source_power);
    ((Control *)child(g_top_bar, INCOME))->set_text(&g_top_bar_number_text);
    shown_temperature = 0x80000000;
    shown_wind_x = 0x80000000;
    shown_wind_y = 0x80000000;
    shown_minute = 0xff;
    shown_hour = 0xff;
    WideText empty;
    empty.init();
    share(shown_console_text, empty);
    empty.release();
}

// The procedure of the game's windows
int GameInterface::interface_message(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case MADE:
        return 1;
    case OPENED:
        if (part && window->class_bits() == 6)
            make_selection_tabs();
        return 1;
    case GONE:
        if (!window)
            return 1;
        if (window->class_bits() == 7)
            production_panel_message((ProductionPanel *)window, GONE, id, param);
        else if (window->class_bits() == 6) {
            if (selection_page)
                selection_page->page_told(GONE, id, param);
            if (build_page)
                build_page->page_message(GONE, id, param);
            if (buildings_page)
                buildings_page->page_message(GONE, id, param);
            if (platoons_page)
                platoons_page->page_message(GONE, id, param);
            if (vehicles_page)
                vehicles_page->page_message(GONE, id, param);
        }
        return 1;
    case TIPS:
        if (!g_selection_panel)
            return 1;
        if (is_open(selection_page))
            selection_page->refresh_tips();
        if (is_open(build_page))
            build_page->refresh_tips();
        if (is_open(buildings_page))
            buildings_page->refresh_tips();
        if (is_open(platoons_page))
            platoons_page->refresh_tips();
        if (is_open(vehicles_page))
            vehicles_page->refresh_tips();
        return 1;
    case CHOSEN: {
        int load;
        switch (id) {
        case MENU_SAVE:
            if (g_turn_flags & TURNS_NETWORK || is_open(dialog))
                return 1;
            close_building_tip();
            load = 1;
            break;
        case MENU_LOAD:
            if (g_turn_flags & TURNS_NETWORK || is_open(dialog))
                return 1;
            close_building_tip();
            load = 0;
            break;
        case MENU_AGAIN:
            restart_game();
            return 1;
        case MENU_ALLIES:
            switch_alliances_dialog();
            return 1;
        default:
            return 1;
        }
        Dialog *dialog = open_files_dialog(load, -1, 0);
        if (this->dialog)
            this->dialog->release_reference();
        this->dialog = dialog;
        return 1;
    }
    case TAB_CHANGED: {
        Dialog *page = tabs()->current();
        int kind = page ? page->class_bits() : -1;
        if (is_open(selection_page))
            selection_page->tab_changed(kind == 1, param == page_tabs[0]);
        if (is_open(build_page))
            build_page->keep_tips_shown(kind == 2, param == page_tabs[1]);
        if (is_open(buildings_page))
            buildings_page->keep_tips_shown(kind == 3, param == page_tabs[2]);
        if (is_open(platoons_page))
            platoons_page->keep_tips_shown(kind == 4, param == page_tabs[3]);
        if (is_open(vehicles_page))
            vehicles_page->keep_tips_shown(kind == 5, param == page_tabs[4]);
        shown_tab = param;
        return 1;
    }
    }

    if (is_paused() && g_turn_flags & TURNS_NETWORK)
        return 1;
    Dialog *page = tabs()->current();
    if (!page)
        return 0;
    if (page->class_bits() == 1)
        return selection_page->page_told(message, id, param);
    if (page->class_bits() == 2)
        return build_page->page_message(message, id, param);
    if (page->class_bits() == 3)
        return buildings_page->page_message(message, id, param);
    if (page->class_bits() == 4)
        return platoons_page->page_message(message, id, param);
    if (page->class_bits() == 5)
        return vehicles_page->page_message(message, id, param);
    return 0;
}

// --- an object pressed --------------------------------------------------------------------

// One of those selected, by its place: selected alone
void GameInterface::select_one_of_selected(int place)
{
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(selected[level_index].array, index))
            return;
        if (seen == place)
            break;
    }
    give_up_mouse_action(0);
    CountedObject *object = selected[level_index].array->elements[index];
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    unselect(0);
    select((CActive *)object, 1, level_index);
    show_selection_again(1, 0, 0);
}

// And looked at
void GameInterface::look_at_selected(int place)
{
    // As live_at(), with the group's list looked up again each time: letting go of one that's gone
    // may change which group is shown
    int seen = 0;
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        if (seen == place) {
            show_object(selected[level_index].array->elements[index]);
            return;
        }
        seen++;
    }
}

// The first one looked at
void GameInterface::look_at_first_selected()
{
    int index = -1;
    if (List<Inline>::next_live(selected[level_index].array, index))
        show_object(selected[level_index].array->elements[0]);
}

// Whether an object is all that's selected
__forceinline int GameInterface::is_alone(CountedObject *object)
{
    int index = -1;
    if (!List<ByDestructor>::next_live(selected[level_index].array, index))
        return 0;
    ListSlot *selected = &this->selected[level_index];
    if (selected->array->elements[0] != object)
        return 0;
    index = 0;
    return !List<ByDestructor>::next_live(selected->array, index);
}

static __forceinline void look_at(CountedObject *object)
{
    object = outermost(object);
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    int x = place->x >> 8;
    int y = place->y >> 8;
    int layer = place->z >> 13;
    if (layer != !is_camera_on_surface(-1))
        show_surface_in_view(!is_camera_on_surface(-1), -1, 0);
    View *view = current_view();
    if (view && view->cameras[view->camera_index])
        view->cameras[view->camera_index]->look_at(x, y, 1);
}

void GameInterface::press_unit_list(int place, int tab, int ctrl)
{
    UnitListArray **units = part->groups_slot();
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(*units, index))
            return;
        if (seen == place)
            break;
    }
    CActive *unit = ((UnitList *)(*units)->elements[index])->get_given_unit();
    if (!unit)
        return;
    give_up_mouse_action(0);
    if (!ctrl)
        unselect(0);
    select(unit, 1, level_index);
    show_selection_again(1, 0, 0);
    if (tab && selection_page && g_panels_shown & 0x10)
        show_tab(page_tabs[0]);
}

void GameInterface::look_at_unit_list(int place)
{
    UnitListArray **units = part->groups_slot();
    show_object(live_at(*units, place));
}

// --- a command begun ----------------------------------------------------------------------

// What a drag or an order's place was, no longer shown
__forceinline void GameInterface::leave_order()
{
    is_putting_building = 0;
    has_building_to_order = 0;
    switch (mouse_state) {
    case 1:
        pressed_x = -1;
        pressed_y = -1;
        order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        break;
    case 4:
        order_marks.hide_place();
        break;
    }
}

// A building of an entry put by the race that has no builders
void GameInterface::choose_building(int id)
{
    leave_order();
    int kind = g_parameters.values_by_id(id)[0x7c / 4].word;
    is_putting_building = 1;
    mouse_state = 4;
    if (kind == BUILDING_LASER_WALL) {
        building_to_order = id;
        has_building_to_order = 1;
        click_place_kind = 1;
        click_command = 0x161;
        usual_cursor = 0x18;
        order_marks.begin_narrow_line(1, 0x161);
    } else {
        click_place_kind = 7;
        click_command = COMMAND_BUILD_FROM_ORBIT;
        usual_cursor = 0x15;
        order_marks.begin_building(id, 1);
        order_cursor_shown = 0;
        choose_order_cursor(0);
    }
    give_up_level();
}

// And one by a builder
void GameInterface::choose_builder_building(int id)
{
    leave_order();
    const CommandType *type = command_type_of(COMMAND_BUILD);
    order_marks.begin_building(id, type ? type->layers : 3);
    mouse_state = 4;
    click_place_kind = 7;
    click_command = COMMAND_BUILD;
    usual_cursor = 0x15;
    order_cursor_shown = 0;
    choose_order_cursor(0);
    give_up_level();
}

// Where an order in the queue of the first unit selected goes: looked at
void GameInterface::look_at_order(int order)
{
    int index = -1;
    if (!List<ByDeleting>::next_live(selected[level_index].array, index))
        return;
    CActive *unit = (CActive *)selected[level_index].array->elements[0];
    if (!unit || !unit->player_part()
        || unit->player_part()->player->player_bit != part->player->player_bit
        || (!is_kind(unit, OBJECT_VEHICLE) && !is_kind(unit, OBJECT_UNIT_LIST)))
        return;
    UnitList *vehicle = (UnitList *)unit;
    if (order < 0 || order >= vehicle->commands.count)
        return;
    const CommandType *type = command_type_of(vehicle->commands.elements[order]->type);
    if (!type)
        return;
    int x, y, layer;
    if (type->target_kind == 3) {
        CActive *target = (CActive *)vehicle->commands.elements[order]->target_object;
        if (!target || !(target->flags & 2) || !(target->flags & 4)
            || !target->is_seen_by(part->player->player_bit))
            return;
        target = (CActive *)vehicle->commands.elements[order]->target_object;
        x = high_byte(target->position.x);
        y = high_byte(target->position.y);
        layer = target->position.z >> 13;
    } else if (type->target_kind >= 4 && type->target_kind <= 6) {
        const UnitCommand *command = vehicle->commands.elements[order];
        x = command->parameters[0];
        y = command->parameters[1];
        layer = command->parameters[2];
    } else
        return;
    ::show_tile(x, y, layer);
}

// The next click gives a command: at a place of a kind, with marks of its own
#define BEGIN(place)                                                            \
    mouse_state = 4;                                                            \
    click_place_kind = place;                                                   \
    click_command = command->command_type;                                      \
    usual_cursor = type->cursor

// A command of the menu chosen, by its place in it: one of the interface's own
// done, one without a target given, and another begun
void GameInterface::press_menu_command(MenuCommand *command, int index)
{
    if (command->command_type >= COMMAND_ROTATE_BUILDING
        && command->command_type <= COMMAND_BUILD_LASER_WALL) {
        do_interface_command(command->command_type, 1, 0);
        return;
    }
    const CommandType *type = command_type_of(command->command_type);
    if (!type)
        return;
    leave_order();
    switch (type->click_kind) {
    case 0: {
        mouse_state = 0;
        click_command = 2;
        UnitCommand *given = (UnitCommand *)allocate_command(sizeof(UnitCommand));
        given = given ? given->construct(command->command_type) : 0;
        if (type->target_kind == 1) {
            // one that's on or off: turned round
            given->parameters[0] = command->units_differ ? 0 : 0xff;
            give_command(given, 0);
            if (!(g_turn_flags & TURNS_NETWORK))
                ticks_to_refresh_commands = 0;
        } else {
            if (type->target_kind == 2 && index < selection_commands.count)
                given->parameters[0] = (BYTE)selection_commands.elements[index].parameter;
            give_command(given, 0);
        }
        if (given)
            ((CountedObject *)given)->give_up();
        break;
    }
    case 1:
        mouse_state = 2;
        usual_cursor = type->cursor;
        click_command = command->command_type;
        break;
    case 2:
        mouse_state = 3;
        click_command = command->command_type;
        usual_cursor = type->cursor;
        break;
    case 3:
        BEGIN(0);
        order_marks.begin_tile(type->layers, type->mark, command->command_type);
        break;
    case 4:
        BEGIN(1);
        order_marks.begin_narrow_line(type->layers, command->command_type);
        break;
    case 5:
        BEGIN(1);
        order_marks.begin_wide_line(type->layers, command->command_type);
        break;
    case 6: {
        // a builder's: for one alone that can carry more
        CActive *builder = (CActive *)only_selected(this);
        if (builder && is_kind(builder, OBJECT_BUILDING)
            && !((Building *)builder)->carries_all_it_can()
            && ((Building *)builder)->has_room_to_carry()) {
            BEGIN(8);
            order_marks.begin_builder_building(builder, type->layers);
            order_cursor_shown = 0;
            choose_order_cursor(0);
            give_up_level();
        }
        break;
    }
    case 7:
        BEGIN(6);
        order_marks.begin_rectangle(type->layers, command->command_type);
        break;
    case 8:
        BEGIN(2);
        order_marks.begin_wide_bridge(type->layers);
        break;
    case 9:
        BEGIN(3);
        order_marks.begin_narrow_bridge(type->layers);
        break;
    case 10:
        BEGIN(4);
        order_marks.begin_wide_tunnel(type->layers);
        break;
    case 11:
        BEGIN(5);
        order_marks.begin_narrow_tunnel(type->layers);
        break;
    }
    give_up_level();
}
