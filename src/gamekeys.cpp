// What the keys of a game do (GameInterface, src/game.h): each command, by
// its number (GameInterface::do_interface_command); the dialogs opened; where
// the view goes; the groups; and what's forgotten of a level.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "buildingkind.h"
#include "command.h"
#include "commandnumbers.h"
#include "dialog.h"
#include "interface.h"
#include "keys.h"
#include "levels.h"
#include "lists.h"
#include "marks.h"
#include "messages.h"
#include "mission.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "string.h"
#include "transporter.h"
#include "view.h"
#include "views.h"
#include "turnflags.h"
#include "race.h"
#include "gamestate.h"
#include "objectkind.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_game_state;            // 3 and up: no game is shown
extern "C" unsigned g_panels_shown;     // bits: the panels shown
extern "C" int g_restart_answer_action;  // while the question to start again is shown: what's to
                                        // be done as it closes
extern "C" int g_research_tree_first;   // the research shown last: 1 as the tree, 0 as lists

extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0
extern "C" int __stdcall find_building_entry(NumberArray *entries, int kind, int second);
extern "C" int save_quick_game();       // the game saved quickly
extern "C" int load_restart_game();     // the game begun again
extern "C" void __stdcall follow_with_camera(int camera, CountedObject *object);
extern "C" void __stdcall get_camera_values(float *x, float *y, float *distance, float *angle,
                                            float *slope, int view);
extern "C" int __stdcall is_camera_on_surface(int view);  // whether a view shows the surface
extern "C" int __stdcall show_surface_in_view(int surface, int view, int again);
extern "C" int __stdcall show_level_in_view(int level, int view, int again);
extern "C" void __stdcall show_map(int shown);
extern "C" void __stdcall show_selection_panel(int shown);
extern "C" void __stdcall show_other_views(int shown);
extern "C" void show_next_level();
extern "C" int __stdcall open_level_bits();         // the levels there are, a bit each
extern "C" void scroll_panel_back();
extern "C" void scroll_panel_forward();
extern "C" void scroll_panel_vertical_back();
extern "C" void scroll_panel_vertical_forward();

const int LEVELS = 4;

// --- the pieces -------------------------------------------------------------------

template <class T>
static __forceinline void let_go_shown(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

// The tip closed and let go of
static __forceinline void close_tip(GameInterface *game)
{
    if (game->building_tip_shown > 0) {
        game->building_tip_shown = 0;
        let_go_shown(game->tip_building);
        if (game->building_tip && game->building_tip->is_window_open())
            game->building_tip->close_tip();
        let_go_shown(game->building_tip);
    }
}

// Whether a dialog is open
static __forceinline int dialog_open(GameInterface *game)
{
    return game->dialog && game->dialog->is_window_open();
}

// A dialog of a class made
template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *dialog = (T *)allocate_cleared(sizeof(T));
    return dialog ? (dialog->*constructor)() : 0;
}

// The dialog shown closed and let go of
static __forceinline void close_dialog(GameInterface *game)
{
    game->dialog->close(-1);
    let_go_shown(game->dialog);
}

// Set to a new one, whose reference it takes over
static __forceinline void take_dialog(GameInterface *game, Dialog *dialog)
{
    if (game->dialog)
        game->dialog->give_up();
    game->dialog = dialog;
}

static __forceinline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (g_levels[i])
            open++;
    return open;
}

static __forceinline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (g_levels[i])
            return 1;
    return 0;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
    return 0;
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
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

// And to an object, or the one that holds the unit
static __forceinline void show_object(CountedObject *object)
{
    if (!object)
        return;
    if (is_kind(object, OBJECT_UNIT_LIST))
        object = ((UnitList *)object)->get_given_unit();
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    show_tile(place->x >> 8, place->y >> 8, place->z >> 13);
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

// Whether an object is of the player shown
static __forceinline int is_own(GameInterface *game, CountedObject *object)
{
    return game->part->player->player_bit
        == ((MapObject *)object)->player_part()->player->player_bit;
}

// --- a level forgotten ----------------------------------------------------------------

static __forceinline void empty_text(WideText &to)
{
    WideText empty;
    empty.init();
    share(to, empty);
    empty.release();
}

static __forceinline void forget_selected(ListSlot *list)
{
    if (list->array) {
        list->array->set_size(0, -1, 1);
        if (list->array)
            list->array->deleting_destructor(1);
        list->array = 0;
    }
}

void GameInterface::forget_level(int index, int pages)
{
    int i;
    if (pages) {
        order_marks.let_go();
        if (selection_page)
            selection_page->forget_selection();
        if (build_page)
            build_page->forget_meshes_called();
        if (buildings_page)
            buildings_page->empty_page();
        if (platoons_page)
            platoons_page->forget_meshes_called();
        if (vehicles_page)
            vehicles_page->empty_page();
        if (g_production_panel)
            g_production_panel->empty_panel();
    }
    if (index == -1) {
        for (i = 0; i < LEVELS; i++) {
            forget_selected(&selected[i]);
            empty_text(console_texts[i]);
        }
        empty_text(shown_console_text);
    } else {
        forget_selected(&selected[index]);
        empty_text(console_texts[index]);
        empty_text(shown_console_text);
    }

    int left = groups.count;
    for (i = 0; i < left; )
        if (index == -1 || groups.elements[i].level_index == index) {
            OrderArray *group = &groups.elements[i].objects;
            if (group->count > 0) {
                CountedObject **gone = group->elements;
                for (int count = group->count; count; count--, gone++)
                    let_go(*gone);
                group->count = 0;
            }
            left--;
            groups.elements[i].level_index = -1;
        } else
            i++;

    if (index == -1)
        building_groups.set_size(0, -1, 1);
    else {
        left = building_groups.count;
        for (i = 0; i < left; )
            if (((MapObject *)building_groups.elements[i].building)->player_part()->get_level_index()
                == index) {
                building_groups.remove_at(i);
                left--;
            } else
                i++;
    }
    close_tip(this);
}

// --- the dialogs ------------------------------------------------------------------------

// The construction dialog, for what's to be built
void GameInterface::switch_construction_dialog()
{
    if (g_turn_flags & TURNS_NETWORK && !sends_commands)
        return;
    if (dialog_open(this)
        && ((dialog->class_bits() == 10
             && ((ConstructionDialog *)dialog)->changes_buildings())
            || dialog->class_bits() == 12 || dialog->class_bits() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(dialog);
    ConstructionDialog *dialog = make(&ConstructionDialog::construct);
    dialog->open_construction(0, 0);
    take_dialog(this, dialog);
}

// The research, as the tree or as lists, whichever was shown last; with one of
// them open, the other
void GameInterface::switch_research_dialog(int item)
{
    if (dialog_open(this) && dialog->class_bits() == 10)
        close_dialog(this);
    if (!dialog_open(this)) {
        BOOL no_tree = g_research_tree_first == 0;
        close_tip(this);
        let_go_shown(dialog);
        if (no_tree) {
            ResearchesDialog *lists = make(&ResearchesDialog::construct);
            lists->open_researches(0, 0, item);
            take_dialog(this, lists);
        } else {
            ResearchTree *tree = make(&ResearchTree::construct);
            tree->open_tree(0, 0, item);
            take_dialog(this, tree);
        }
    } else if (dialog->class_bits() == 12) {
        if (((ResearchesDialog *)dialog)->take_first_item())
            return;
        close_tip(this);
        int page = ((ResearchesDialog *)dialog)->take_paused();
        close_dialog(this);
        ResearchTree *tree = make(&ResearchTree::construct);
        tree->open_tree(1, page, 0);
        take_dialog(this, tree);
    } else if (dialog->class_bits() == 14) {
        if (((ResearchTree *)dialog)->take_first_item())
            return;
        close_tip(this);
        int page = ((ResearchTree *)dialog)->take_paused();
        close_dialog(this);
        ResearchesDialog *lists = make(&ResearchesDialog::construct);
        lists->open_researches(1, page, 0);
        take_dialog(this, lists);
    }
}

// The construction dialog, for what's built already: the building selected first
void GameInterface::switch_upgrade_dialog()
{
    if (dialog_open(this)
        && ((dialog->class_bits() == 10
             && ((ConstructionDialog *)dialog)->makes_records())
            || dialog->class_bits() == 12 || dialog->class_bits() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    Building *building = (Building *)only_selected(this);
    if (!(building && is_kind(building, OBJECT_BUILDING) && is_own(this, building)
          && building->building_kind != 0x22 && building->FUN_00434a40()))
        building = 0;
    close_tip(this);
    let_go_shown(dialog);
    ConstructionDialog *dialog = make(&ConstructionDialog::construct);
    dialog->open_construction(1, building);
    take_dialog(this, dialog);
}

void GameInterface::switch_alliances_dialog()
{
    if (levels_open() >= 2 || other_levels())
        return;
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(dialog);
    AlliancesDialog *dialog = make(&AlliancesDialog::construct);
    dialog->open_alliances();
    take_dialog(this, dialog);
}

void GameInterface::give_money_to_owner_allies()
{
    if (dialog_open(this))
        return;
    if (part->player->can_give_units && part->has_ally_with_ai() && can_order_selected()) {
        close_tip(this);
        let_go_shown(dialog);
        GiftDialog *dialog = make(&GiftDialog::construct);
        dialog->open_gift(0);
        take_dialog(this, dialog);
    }
}

void GameInterface::show_give_money()
{
    if (part->has_ally_with_ai() && levels_open() < 2 && !dialog_open(this)
        && part->player->can_give_money) {
        close_tip(this);
        let_go_shown(dialog);
        GiftDialog *dialog = make(&GiftDialog::construct);
        dialog->open_gift(1);
        take_dialog(this, dialog);
    }
}

// --- where the view goes ----------------------------------------------------------------

void GameInterface::look_at_production_target()
{
    Building *building = (Building *)only_selected(this);
    if (building && is_kind(building, OBJECT_BUILDING) && is_own(this, building)
        && (building->get_makes_units() || building->building_kind == BUILDING_SUPPLY_CENTER
        || building->building_kind == BUILDING_TRANSPORT_CENTER
        || building->building_kind == BUILDING_TELEPORT
        || building->building_kind == BUILDING_TUNNEL_ENTRANCE)) {
        Position place(0, 0, 0);
        building->get_exit_target(&place);
        ::show_tile(place.x, place.y, place.z);
    }
}

// The one before in the three last places
static __forceinline int before(int index)
{
    return index > 0 ? index - 1 : 2;
}

void GameInterface::look_at_last_event()
{
    PlayerPart *part = this->part;
    int last = before(part->player->next_event_position);
    if (part->player->event_positions[last].z == 0xffff)
        return;
    Position place(part->player->event_positions[last].x,
                   part->player->event_positions[last].y,
                   part->player->event_positions[last].z);
    if (place.x == last_event_place.x && place.y == last_event_place.y
        && place.z == last_event_place.z) {
        // the last one again: the one before the one shown
        if (last_event < 0)
            last_event = before(part->player->next_event_position);
        else
            last_event = before(last_event);
        if (part->player->event_positions[last_event].z != 0xffff)
            place.copy(part->player->event_positions[last_event]);
        else
            for (int i = 0; i < 3; i++) {
                last_event = before(last_event);
                if (part->player->event_positions[last_event].z != 0xffff) {
                    place.copy(part->player->event_positions[last_event]);
                    break;
                }
            }
    } else {
        last_event = before(part->player->next_event_position);
        last_event_place.copy(place);
    }
    if (place.z == 0xffff)
        return;
    int x = place.x >> 8;
    int y = place.y >> 8;
    Level *level = level_at_tile(x, y);
    if (!level)
        return;
    if (level != this->part->get_level() && current_view())
        bring_view_to(level, current_view(), 0);
    ::show_tile(x, y, place.z >> 13);
}

void GameInterface::switch_following()
{
    View *view = current_view();
    if (g_camera_records.elements[view->cameras[view->camera_index]->record_index].followed) {
        view = current_view();
        follow_with_camera(view->cameras[view->camera_index]->record_index, 0);
        return;
    }
    int index = -1;
    if (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[0];
        if (!is_kind(object, OBJECT_BUILDING) && !is_kind(object, OBJECT_TRANSPORT)) {
            view = current_view();
            follow_with_camera(view->cameras[view->camera_index]->record_index, object);
        }
    }
}

void GameInterface::show_object_called(CountedObject *object)
{
    show_object(object);
}

void GameInterface::show_tile(int x, int y, int layer)
{
    ::show_tile(x, y, layer);
}

static __forceinline void construct_elements(KeptView *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) KeptView;
}

void GameInterface::keep_view(int number)
{
    float x, y, distance, angle, slope;
    get_camera_values(&x, &y, &distance, &angle, &slope, -1);
    WORD left = (WORD)x;
    WORD top = (WORD)y;
    Position place(left, top, !view_surface());
    if (number >= kept_views.count)
        array_set_size(&kept_views, number + 1);
    KeptView *to = &kept_views.elements[number];
    to->is_kept = 1;
    to->tile.copy(place);
    to->distance = distance;
    to->angle = angle;
    to->slope = slope;
}

void GameInterface::go_back_to_view(int number)
{
    if (number < 0 || number >= kept_views.count)
        return;
    KeptView *kept = &kept_views.elements[number];
    if (!kept->is_kept)
        return;
    Level *level = level_at_tile(kept->tile.x, kept->tile.y);
    if (!level)
        return;
    if (level != part->get_level() && current_view())
        bring_view_to(level, current_view(), 0);
    if (kept_views.elements[number].tile.z != !view_surface()) {
        int surface = view_surface();
        if (current_view())
            show_surface_or_tunnels(!surface, current_view(), 0);
    }
    kept = &kept_views.elements[number];
    put_camera(kept->tile.x, kept->tile.y, kept->distance, kept->angle,
               kept->slope, -1);
}

void GameInterface::select_next_unit()
{
    VehicleArray **units = part->vehicles_slot();
    if (!List<Inline>::next_live(*units, next_unit_indices[level_index])) {
        next_unit_indices[level_index] = -1;
        if (!List<Inline>::next_live(*units, next_unit_indices[level_index]))
            return;
    }
    CountedObject *unit = (*units)->elements[next_unit_indices[level_index]];
    if (unit && unit->flags & 2
        && ((MapObject *)unit)->player_part()->get_level() == part->get_level())
        show_object(unit);
}

void GameInterface::look_at_transport_source()
{
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[index];
        if (is_kind(object, OBJECT_TRANSPORTER)) {
            Transporter *transporter = (Transporter *)object;
            if (transporter->has_source_tile()) {
                Position place(0, 0, 0);
                transporter->get_source_tile(&place);
                ::show_tile(place.x, place.y, place.z);
                return;
            }
        }
    }
}

void GameInterface::look_at_transport_target()
{
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[index];
        if (is_kind(object, OBJECT_TRANSPORTER)) {
            Transporter *transporter = (Transporter *)object;
            if (transporter->has_target_tile()) {
                Position place(0, 0, 0);
                transporter->get_target_tile(&place);
                ::show_tile(place.x, place.y, place.z);
                return;
            }
        }
    }
}

// --- the groups ---------------------------------------------------------------------------

static __forceinline void construct_elements(UnitGroup *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->objects.construct_called();
            elements->level_index = -1;
        }
}

static __forceinline void destruct_elements(UnitGroup *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

void GameInterface::make_group(int group)
{
    if (set_group_for_made(group))
        return;
    selected[level_index].drop_dead();
    if (!selected[level_index].array)
        return;
    int index = -1;
    selected[level_index].next(&index);
    MapObject *object = (MapObject *)selected[level_index].array->elements[index];
    if (!object->player_part() || !is_own(this, object))
        return;
    if (group >= groups.count)
        array_set_size(&groups, group + 1);
    groups.elements[group].level_index = level_index;
    OrderArray *selected = (OrderArray *)this->selected[level_index].array;
    if (selected) {
        OrderArray *to = &groups.elements[group].objects;
        to->set_size(selected->count, -1, 1);
        CountedObject **slot = to->elements;
        CountedObject **from = selected->elements;
        for (int count = selected->count; count; count--, slot++, from++) {
            CountedObject *old = *slot;
            *slot = *from;
            if (*slot)
                (*slot)->references++;
            if (old)
                old->give_up();
        }
    } else {
        OrderArray *to = &groups.elements[group].objects;
        if (to->count > 0) {
            CountedObject **gone = to->elements;
            for (int count = to->count; count; count--, gone++)
                let_go(*gone);
            to->count = 0;
        }
    }
    chosen_group = group - 0x10000;
}

void GameInterface::select_group(int group)
{
    if (group >= groups.count)
        return;
    if (groups.elements[group].level_index == -1 || groups.elements[group].objects.count == 0)
        return;
    // a flying one alone may have gone to another level
    if (is_kind(groups.elements[group].objects.elements[0], OBJECT_TRANSPORT)) {
        MapObject *first = (MapObject *)groups.elements[group].objects.elements[0];
        if (!(first->flags & 4))
            return;
        if (first->player_part()->get_level_index() != groups.elements[group].level_index)
            groups.elements[group].level_index
                = ((MapObject *)groups.elements[group].objects.elements[0])
                      ->player_part()->get_level_index();
    }
    int elsewhere = 0;
    if (groups.elements[group].level_index != level_index) {
        Level *level = g_levels[groups.elements[group].level_index];
        if (!level || !current_view() || !bring_view_to(level, current_view(), 0))
            return;
        elsewhere = 1;
    }
    if ((chosen_group & 0xffff) != group) {
        int count = groups.elements[group].objects.count;
        give_up_mouse_action(0);
        unselect(0);
        for (int i = 0; i < count; i++)
            if (((MapObject *)groups.elements[group].objects.elements[i])->player_part()
                == part)
                select((CActive *)groups.elements[group].objects.elements[i], 1,
                       level_index);
        show_selection_again(1, 0, 0);
        if (!elsewhere) {
            chosen_group = group - 0x10000;
            return;
        }
    }
    show_object(groups.elements[group].objects.elements[0]);
    chosen_group = group - 0x10000;
}

// --- a building chosen to be put somewhere ----------------------------------------------------

void GameInterface::choose_building_of_kind(int kind, int second)
{
    if (part->player->race == RACE_LC) {
        if (build_page) {
            NumberArray *entries = (NumberArray *)&build_page->building_ids;
            int index = find_building_entry(entries, kind, second);
            if (index != -1)
                choose_building(build_page->building_ids.elements[index]);
        }
        return;
    }
    if (!g_production_panel || g_production_panel->shown_kind != 1 || !g_production_panel->page_tabs)
        return;
    TabControl *tabs = g_production_panel->page_tabs;
    for (int i = 0;; i++) {
        Dialog *page = i < tabs->pages.count ? tabs->pages.elements[i] : 0;
        if (!page)
            return;
        if (page->class_bits() != 9)
            continue;
        BuilderPage *buildings = (BuilderPage *)page;
        int index = find_building_entry((NumberArray *)&buildings->building_ids, kind, second);
        if (index != -1) {
            int entry = buildings->building_ids.elements[index];
            is_putting_building = 0;
            has_building_to_order = 0;
            if (mouse_state == 1) {
                pressed_x = -1;
                pressed_y = -1;
                order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
            } else if (mouse_state == 4)
                order_marks.hide_place();
            const CommandType *type = command_type_of(COMMAND_BUILD);
            order_marks.begin_building(entry, type ? type->layers : 3);
            mouse_state = 4;
            click_place_kind = 7;
            click_command = COMMAND_BUILD;
            usual_cursor = 0x15;
            order_cursor_shown = 0;
            choose_order_cursor(0);
            give_up_level();
            return;
        }
    }
}

// --- the question to start again
// ------------------------------------------------------------------

extern "C" int __stdcall message_box_procedure(Dialog *window, unsigned message, int id, int param);

// Its procedure: as it closes after yes, the game begins again
extern "C" int __stdcall restart_question_procedure(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case 0:
        g_restart_answer_action = id;
        break;
    case 1:
        g_restart_answer_action = 7;
        break;
    case 2:
        if (g_restart_answer_action == 6) {
            g_restart_answer_action = 7;
            if (g_interface)
                load_restart_game();
        }
        break;
    }
    return message_box_procedure(window, message, id, param);
}

extern "C" WideText g_restart_base_message_text;
extern "C" WideText g_restart_mission_message_text;
extern "C" WideText g_restart_game_single_message_text;
extern "C" BYTE g_restart_game_statics;
extern "C" void destruct_restart_base_message_text();
extern "C" void destruct_restart_mission_message_text();
extern "C" void destruct_restart_game_single_message_text();

extern "C" void restart_game()
{
    if (g_turn_flags & TURNS_NETWORK)
        return;
    WideText text;
    text.init();
    if (g_game_state == 1 || (g_game_state == GAME_CAMPAIGN && levels_open() == 1)) {
        START_STATIC(g_restart_game_single_message_text, g_restart_game_statics, 1,
                     destruct_restart_game_single_message_text)
        if (g_restart_game_single_message_text.buffer->length == 0)
            look_up_text(&g_restart_game_single_message_text, "translateRestartGameSingleMessage");
        share(text, g_restart_game_single_message_text);
    } else if (!g_levels[0]) {
        START_STATIC(g_restart_base_message_text, g_restart_game_statics, 4,
                     destruct_restart_base_message_text)
        if (g_restart_base_message_text.buffer->length == 0)
            look_up_text(&g_restart_base_message_text, "translateRestartBaseMessage");
        share(text, g_restart_base_message_text);
    } else {
        START_STATIC(g_restart_mission_message_text, g_restart_game_statics, 2,
                     destruct_restart_mission_message_text)
        if (g_restart_mission_message_text.buffer->length == 0)
            look_up_text(&g_restart_mission_message_text, "translateRestartMissionMessage");
        share(text, g_restart_mission_message_text);
    }
    show_message_box(text.buffer->text, 0x1004, restart_question_procedure, 0, 0, 0, 0);
    text.release();
}

// --- a command, by its number
// ----------------------------------------------------------------------

extern "C" WideText g_console_quick_save_message_text;
extern "C" BYTE g_do_interface_command_statics;
extern "C" void destruct_console_quick_save_message_text();

// DirectInput's keys, by g_keyboard's place
const int KEY_CONTROL = 0x1d;
const int KEY_CONTROL_RIGHT = 0x9d;
const int KEY_ALT = 0x38;
const int KEY_ALT_RIGHT = 0xb8;

static __forceinline int key_down(int key)
{
    return g_keyboard[key] & 0x80;
}

// How what's selected changes: 1 with control, 2 with alt, or 0
static __forceinline BYTE keys_down()
{
    if (key_down(KEY_CONTROL) || key_down(KEY_CONTROL_RIGHT))
        return 1;
    if (key_down(KEY_ALT) || key_down(KEY_ALT_RIGHT))
        return 2;
    return 0;
}

static __forceinline void select_all(GameInterface *game, BYTE by)
{
    BYTE how = keys_down();
    game->give_up_mouse_action(0);
    game->select_like(by, how, 0);
    game->show_selection_again(1, 0, 0);
}

// The first level whose part is of a kind, or as many as there's room for
static __forceinline int level_of_kind(GameInterface *game, int kind)
{
    int i;
    for (i = 0; i < LEVELS; i++)
        if (game->part->player->part_in(i)
            && game->part->player->part_in(i)->is_base == kind)
            break;
    return i;
}

static __forceinline void show_level(int level)
{
    if (level < LEVELS && g_levels[level] && open_level_bits() & 1 << level)
        show_level_in_view(level, -1, 0);
}

// The dialog that's shown let go of, before another is made
static __forceinline void drop_dialog(GameInterface *game)
{
    if (game->dialog)
        game->dialog->release_reference();
    game->dialog = 0;
}

static __forceinline void show_dialog(GameInterface *game, Dialog *dialog)
{
    if (game->dialog)
        game->dialog->release_reference();
    game->dialog = dialog;
}

static __forceinline void open_dialog_0x87(GameInterface *game)
{
    if (!dialog_open(game) && game->has_painting_vehicle()) {
        game->close_building_tip();
        drop_dialog(game);
        PlayerChoiceDialog *dialog = make(&PlayerChoiceDialog::construct);
        dialog->open_player_choice();
        show_dialog(game, dialog);
    }
}

static __forceinline void open_units_script(GameInterface *game)
{
    if ((!(g_turn_flags & TURNS_NETWORK) || game->sends_commands) && !dialog_open(game)
        && game->can_order_selected()) {
        game->close_building_tip();
        drop_dialog(game);
        ScriptChoiceDialog *dialog = make(&ScriptChoiceDialog::construct);
        dialog->open_script_choice();
        show_dialog(game, dialog);
    }
}

static __forceinline void open_save_dialog(GameInterface *game, int loads)
{
    if (!(g_turn_flags & TURNS_NETWORK) && !dialog_open(game)) {
        game->close_building_tip();
        show_dialog(game, open_files_dialog(loads, -1, 0));
    }
}

static __forceinline void save_quickly()
{
    if (!(g_turn_flags & TURNS_NETWORK) && save_quick_game()) {
        START_STATIC(g_console_quick_save_message_text, g_do_interface_command_statics, 1,
                     destruct_console_quick_save_message_text)
        if (g_console_quick_save_message_text.buffer->length == 0)
            look_up_text(&g_console_quick_save_message_text, "translateConsoleQuickSaveMessage");
        show_message(g_console_quick_save_message_text.buffer->text);
    }
}

// The view to where the selected teleport leads
static __forceinline void show_teleport_destination(GameInterface *game)
{
    Building *building = (Building *)game->single_selected_vehicle();
    if (building && is_kind(building, OBJECT_BUILDING)
        && building->building_kind == BUILDING_TELEPORT && building->get_linked_building()) {
        Position place(0, 0, 0);
        Building *other = building->get_linked_building();
        if (other) {
            Position tile(0, 0, 0);
            Position found(0, 0, 0);
            tile.assign_called(&other->position);
            tile.z >>= 13;
            tile.x = tile.x >> 8;
            tile.y = tile.y >> 8;
            found.assign_called(&tile);
            place.assign(&found);
            game->show_tile(place.x, place.y, place.z);
        }
    }
}

static __forceinline void show_selected_unit(GameInterface *game)
{
    int index = -1;
    if (game->selected[game->level_index].next(&index))
        game->show_object_called(game->selected[game->level_index].array->elements[index]);
}

// What's told to the units recorded, to be done again: whether it is, in
// field_28c (1, or 2 while the quick one's key is held), and on the page
static __forceinline void show_recording(GameInterface *game, int on)
{
    if (game->selection_page)
        game->selection_page->check_record_button(on);
}

static __forceinline void show_quick_recording(GameInterface *game, int on)
{
    if (game->selection_page)
        game->selection_page->check_quick_record_button(on);
}

static __forceinline void show_no_recording(GameInterface *game)
{
    if (game->selection_page) {
        game->selection_page->check_quick_record_button(0);
        game->selection_page->check_record_button(0);
    }
}

static __forceinline void record(GameInterface *game)
{
    if (game->recording_state) {
        game->give_record_end_command();
        game->recording_state = 0;
        show_recording(game, 0);
    } else if (game->can_order_selected()) {
        game->give_record_command();
        game->recording_state = 1;
        show_recording(game, 1);
    }
}

static __forceinline void record_quickly(GameInterface *game, int pressed)
{
    if (!pressed) {
        if (game->recording_state) {
            game->give_quick_record_end_command();
            game->recording_state = 0;
            show_quick_recording(game, 0);
        }
    } else if (game->can_order_selected()) {
        game->give_quick_record_command();
        game->recording_state = 2;
        show_quick_recording(game, 1);
    }
}

static __forceinline void repeat_recorded(GameInterface *game)
{
    if (game->recording_state) {
        game->give_repeat_command();
        show_no_recording(game);
        game->recording_state = 0;
    }
}

static __forceinline void carry_out_recorded(GameInterface *game)
{
    game->give_carry_out_command();
    show_no_recording(game);
    game->recording_state = 0;
}

// The platoon of a number selected, and shown once it's asked for again
static __forceinline void select_platoon(GameInterface *game, int index)
{
    if ((short)(game->chosen_group >> 16) == index)
        game->look_at_unit_list(index);
    else
        game->press_unit_list(index, 0, 0);
    game->chosen_group = (index << 16) + 0xffff;
}

static __forceinline void show_second_base(GameInterface *game)
{
    int found = 0;
    int i;
    for (i = 0; i < LEVELS; i++)
        if (game->part->player->part_in(i)
            && game->part->player->part_in(i)->is_base == 2) {
            if (found == 1)
                break;
            found++;
        }
    show_level(i);
}

// The first and the last of ten commands, and those between them
#define TEN(first)                                                              \
    case first: case first + 1: case first + 2: case first + 3: case first + 4: \
    case first + 5: case first + 6: case first + 7: case first + 8: case first + 9

void GameInterface::do_interface_command(int command, int pressed, int a)
{
    switch (command) {
    case COMMAND_ROTATE_BUILDING: order_marks.turn_building(); return;
    case 0x87: open_dialog_0x87(this); return;
    case COMMAND_CHANGE_UNITS_SCRIPT: open_units_script(this); return;
    case COMMAND_TRANSPORTER_SHOW_GET_POINT: look_at_transport_source(); return;
    case COMMAND_TRANSPORTER_SHOW_PUT_POINT: look_at_transport_target(); return;
    case COMMAND_SAVE:
    case COMMAND_LOAD: open_save_dialog(this, command == COMMAND_LOAD); return;
    case COMMAND_QUICK_SAVE: save_quickly(); return;
    case COMMAND_CONSTRUCTION:
        if (!(g_forbidden_commands & 2))
            switch_construction_dialog();
        return;
    case COMMAND_RESEARCH:
        if (!(g_forbidden_commands & 1))
            switch_research_dialog(a);
        return;
    case COMMAND_CHANGE_WEAPON:
        if (!(g_forbidden_commands & 4))
            switch_upgrade_dialog();
        return;
    case COMMAND_ALLIANCES: switch_alliances_dialog(); return;
    case 0x9c: give_money_to_owner_allies(); return;
    case COMMAND_GIVE_MONEY: show_give_money(); return;
    case COMMAND_SHOW_ASSEMBLY_POINT: look_at_production_target(); return;
    case COMMAND_SHOW_TELEPORT_DESTINATION: show_teleport_destination(this); return;
    case COMMAND_POWER_NETWORK: order_marks.show_reaches(); return;
    case COMMAND_COMMAND_SELECTION: order_marks.switch_orders(); return;
    case COMMAND_EXTENDED_COMMAND_SELECTION: order_marks.switch_all_orders(); return;
    case COMMAND_TUNNEL_SELECTION: order_marks.toggle_ground_marks(); return;
    case COMMAND_SHOW_LAST_TALK_EVENT: look_at_last_event(); return;
    case COMMAND_FOLLOW: switch_following(); return;
    case COMMAND_SHOW_SELECTED_UNIT: show_selected_unit(this); return;
    case COMMAND_SHOW_NORTH: put_camera(-1, -1, -1, 0, -1, -1); return;
    case COMMAND_PAUSE: switch_pause(); return;
    case COMMAND_INCREASE_SPEED: make_game_faster(); return;
    case COMMAND_DECREASE_SPEED: make_game_slower(); return;
    case COMMAND_DEFAULT_SPEED: make_game_normal_speed(); return;
    case COMMAND_RECORD: record(this); return;
    case COMMAND_QUICK_RECORD: record_quickly(this, pressed); return;
    case COMMAND_REPEAT: repeat_recorded(this); return;
    case COMMAND_EXECUTE: carry_out_recorded(this); return;
    TEN(COMMAND_CREATE_GROUP_1): make_group(command - COMMAND_CREATE_GROUP_1); return;
    TEN(COMMAND_SELECT_GROUP_1): select_group(command - COMMAND_SELECT_GROUP_1); return;
    TEN(COMMAND_SELECT_PLATOON_1): select_platoon(this, command - COMMAND_SELECT_PLATOON_1); return;
    case COMMAND_SELECT_VISIBLE: select_all(this, 0); return;
    case COMMAND_SELECT_AIR_VISIBLE: select_all(this, 2); return;
    case COMMAND_SELECT_GROUND_VISIBLE: select_all(this, 1); return;
    case COMMAND_SELECT_MILITARY_VISIBLE: select_all(this, 3); return;
    case COMMAND_SELECT_CIVIL_VISIBLE: select_all(this, 4); return;
    case COMMAND_TOGGLE_MAP: show_map(~g_panels_shown >> 6 & 1); return;
    case COMMAND_TOGGLE_PANEL: show_selection_panel(~g_panels_shown >> 4 & 1); return;
    case COMMAND_TOGGLE_TUNNELS: show_surface_in_view(!is_camera_on_surface(-1), -1, 0); return;
    case COMMAND_NEXT_WORLD: show_next_level(); return;
    case COMMAND_GO_TO_MISSION: show_level(level_of_kind(this, 0)); return;
    case COMMAND_GO_TO_MAIN_BASE: show_level(level_of_kind(this, 1)); return;
    case COMMAND_GO_TO_BASE_1: show_level(level_of_kind(this, 2)); return;
    case COMMAND_GO_TO_BASE_2: show_second_base(this); return;
    case COMMAND_VIEW_MODE: show_other_views(~g_panels_shown >> 7 & 1); return;
    case COMMAND_SELECT_SELECTED_TAB:
        if (selection_page && g_panels_shown & 0x10)
            show_tab(page_tabs[0]);
        return;
    case COMMAND_SELECT_BUILD_TAB:
        if (build_page && g_panels_shown & 0x10)
            show_tab(page_tabs[1]);
        return;
    case COMMAND_SELECT_BUILDINGS_TAB: show_buildings_tab(); return;
    case COMMAND_SELECT_PLATOONS_TAB: show_platoons_tab(); return;
    case COMMAND_SELECT_UNITS_TAB: show_vehicles_tab(); return;
    case COMMAND_NEXT_PANEL_TAB: show_next_tab(); return;
    case COMMAND_NEXT_BUILDER_TAB: show_next_production_tab(); return;
    case COMMAND_SCROLL_HORZ_PREV: scroll_panel_back(); return;
    case COMMAND_SCROLL_HORZ_NEXT: scroll_panel_forward(); return;
    case COMMAND_SCROLL_VERT_PREV: scroll_panel_vertical_back(); return;
    case COMMAND_SCROLL_VERT_NEXT: scroll_panel_vertical_forward(); return;
    case COMMAND_GO_TO_NEXT_UNIT: select_next_unit(); return;
    TEN(COMMAND_CREATE_MARKER_1): keep_view(command - COMMAND_CREATE_MARKER_1); return;
    TEN(COMMAND_SELECT_MARKER_1): go_back_to_view(command - COMMAND_SELECT_MARKER_1); return;
    // a building by its kind
    case COMMAND_BUILD_POWER_PLANT: choose_building_of_kind(BUILDING_POWER_PLANT, 0); return;
    case COMMAND_BUILD_ENERGY_TRANSMITTER: choose_building_of_kind(BUILDING_ENERGY_TRANSMITTER, 0); return;
    case COMMAND_BUILD_ENERGY_BATTERY: choose_building_of_kind(BUILDING_ENERGY_BATTERY, 0); return;
    case COMMAND_BUILD_BASE: choose_building_of_kind(BUILDING_BASE, 0); return;
    case COMMAND_BUILD_FACTORY: choose_building_of_kind(BUILDING_FACTORY, 0); return;
    case COMMAND_BUILD_WATER_BASE: choose_building_of_kind(BUILDING_WATER_BASE, 0); return;
    case COMMAND_BUILD_SUPPLY_CENTER: choose_building_of_kind(BUILDING_SUPPLY_CENTER, 0); return;
    case COMMAND_BUILD_MINE: choose_building_of_kind(BUILDING_MINE, 0); return;
    case COMMAND_BUILD_REFINERY: choose_building_of_kind(BUILDING_REFINERY, 0); return;
    case COMMAND_BUILD_RESOURCE_TRANSPORT_BASE:
        choose_building_of_kind(BUILDING_RESOURCE_TRANSPORT_BASE, 0);
        return;
    case COMMAND_BUILD_RESEARCH_CENTER: choose_building_of_kind(BUILDING_RESEARCH_CENTER, 0); return;
    case COMMAND_BUILD_HEADQUARTERS: choose_building_of_kind(BUILDING_HEADQUARTERS, 0); return;
    case COMMAND_BUILD_BALLISTIC_CONTROL: choose_building_of_kind(BUILDING_BALLISTIC_CONTROL, 0); return;
    case COMMAND_BUILD_PLASMA_CONTROL: choose_building_of_kind(BUILDING_PLASMA_CONTROL, 0); return;
    case COMMAND_BUILD_TELEPORT: choose_building_of_kind(BUILDING_TELEPORT, 0); return;
    case COMMAND_BUILD_SDI_DEFENCE: choose_building_of_kind(BUILDING_SDI_DEFENCE, 0); return;
    case COMMAND_BUILD_SHADOW_TOWER: choose_building_of_kind(BUILDING_SHADOW_TOWER, 0); return;
    case COMMAND_BUILD_RADAR: choose_building_of_kind(BUILDING_RADAR, 0); return;
    case COMMAND_BUILD_WEATHER_CONTROL: choose_building_of_kind(BUILDING_WEATHER_CONTROL, 0); return;
    case COMMAND_BUILD_TUNNEL_ENTRANCE: choose_building_of_kind(BUILDING_TUNNEL_ENTRANCE, 0); return;
    case COMMAND_BUILD_TRANSPORT_CENTER: choose_building_of_kind(BUILDING_TRANSPORT_CENTER, 0); return;
    case COMMAND_BUILD_RECYCLE_CENTER: choose_building_of_kind(BUILDING_RECYCLE_CENTER, 0); return;
    case COMMAND_BUILD_SMALL_TOWER: choose_building_of_kind(BUILDING_DEFENCE, 0); return;
    case COMMAND_BUILD_MEDIUM_TOWER: choose_building_of_kind(BUILDING_DEFENCE, 1); return;
    case COMMAND_BUILD_BIG_TOWER: choose_building_of_kind(BUILDING_DEFENCE, 2); return;
    case COMMAND_BUILD_LASER_WALL: choose_building_of_kind(BUILDING_LASER_WALL, 0); return;
    }
}
