// The dialog that builds, changes and makes units (src/dialog.h's
// ConstructionDialog) made and destroyed, laid out, and kept up with the
// buildings, the units and the records
#include <windows.h>
#include <commctrl.h>
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"
#include "pagetools.h"
#include "port.h"
#include "controlflags.h"
#include "windowmessages.h"
#include "constructionids.h"

static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata

// What it changes, kept while it's open
extern "C" MapObject *g_designed_object;

// An array of held objects emptied
template <class A>
static __forceinline void empty(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            let_go(*gone);
        list.count = 0;
    }
}

// --- made and destroyed ------------------------------------------------------

ConstructionDialog *ConstructionDialog::construct()
{
    Dialog::construct();
    original_design.construct();
    changed_object_record.construct();
    start_array(scripts);
    start_array(part_kinds);
    shown_design.construct();
    start_array(parts);
    start_array(part_costs);
    kinds_place.left = 0;
    kinds_place.top = 0;
    kinds_place.right = 0;
    kinds_place.bottom = 0;
    parts_place.left = 0;
    parts_place.top = 0;
    parts_place.right = 0;
    parts_place.bottom = 0;
    models_place.left = 0;
    models_place.top = 0;
    models_place.right = 0;
    models_place.bottom = 0;
    start_empty(kind_tips, &TipArray::vftable);
    start_empty(kind_buttons, &WordArray::vftable);
    start_empty(part_buttons, &WordArray::vftable);
    start_empty(part_tips, &TipArray::vftable);
    start_empty(part_name_texts, &WordArray::vftable);
    start_empty(part_cost_texts, &WordArray::vftable);
    start_empty(model_button_list, &WordArray::vftable);
    start_empty(model_tips, &TipArray::vftable);
    start_empty(model_name_texts, &WordArray::vftable);
    start_empty(model_number_texts, &WordArray::vftable);
    start_empty(model_condition_texts, &WordArray::vftable);
    start_empty(model_state_texts, &WordArray::vftable);
    start_empty(model_hit_point_bars, &WordArray::vftable);
    start_empty(model_lone_hit_point_bars, &WordArray::vftable);
    start_empty(model_shield_bars, &WordArray::vftable);
    start_array(shown_hit_points, &NumberArray::vftable);
    start_array(shown_shields, &NumberArray::vftable);
    set_vftable(this, &vftable);
    paused_game = 0;
    shown_money = 0;
    money_text = 0;
    kind_tabs = 0;
    design_picture = 0;
    change_button = 0;
    add_button = 0;
    time_text = 0;
    cost_text = 0;
    weapon_text = 0;
    protection_text = 0;
    can_add = 0;
    can_change = 0;
    hides_scroll_buttons = g_hide_unusable_arrows;
    parts_have_tips = g_items_have_tips;
    right_button_down = 0;
    is_dragging = 0;
    empty(g_models_shown);
    clear(g_designed_object, g_null_object_pages);
    empty(g_dialog_objects);
    shows_hit_points = g_hit_point_bars_shown;
    shows_shields = g_shield_bars_shown;
    production_waits = 0;
    return this;
}

ConstructionDialog *ConstructionDialog::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void ConstructionDialog::destruct()
{
    set_vftable(this, &vftable);
    CLOSE_TIPS_CALLED(kind_tips)
    CLOSE_TIPS_CALLED(part_tips)
    CLOSE_TIPS_CALLED(model_tips)
    shown_shields.destruct_words();
    shown_hit_points.destruct_words();
    model_shield_bars.destroy();
    model_lone_hit_point_bars.destroy();
    model_hit_point_bars.destroy();
    model_state_texts.destroy();
    model_condition_texts.destroy();
    model_number_texts.destruct_controls();
    model_name_texts.destruct_controls();
    model_tips.destruct_tips();
    model_button_list.destruct_controls();
    part_cost_texts.destruct_controls();
    part_name_texts.destruct_controls();
    part_tips.destruct_tips();
    part_buttons.destruct_controls();
    kind_buttons.destruct_controls();
    kind_tips.destruct_tips();
    part_costs.destruct();
    parts.destruct();
    shown_design.design_name.release();
    shown_design.design_name.buffer = 0;
    part_kinds.destruct();
    scripts.destruct();
    changed_object_record.destruct_called();
    original_design.design_name.release();
    original_design.design_name.buffer = 0;
    Dialog::destruct();
}

// --- laid out ----------------------------------------------------------------

static __forceinline int magnitude(int number)
{
    return number < 0 ? -number : number;
}

// What a look says of a kind, or 0 if it has no such state
static __forceinline const int *found_values(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    if (!found.held) {
        found.let_go_called();
        return 0;
    }
    const int *values = found.held->values.of_kind(kind);
    found.let_go_called();
    return values;
}

// Its places, from the top: the picture's and what's beside it, the parts',
// and the models' with a square picture left of them; and how high the kinds
// of parts' row is
void ConstructionDialog::find_places(RECT *picture, RECT *beside, RECT *parts, RECT *corner,
                                     RECT *models, int *row)
{
    RECT all = { 0, 0, 0, 0 };
    place_inside_frame(&all);
    GameFont *font = g_looks[61]->called_font_first(0);
    all.top += font->size(font->shadow_y) + (font->line_height - scaled(-4.0f));
    int margin = scaled(-8.0f);
    all.top -= margin;
    all.left -= margin;
    margin = scaled(8.0f);
    all.right -= margin;
    all.bottom -= margin;
    int frame = g_looks[7]->height;
    font = g_looks[*found_values(g_looks[5], 2)]->called_font_first(0);
    int shadow = font->size(font->shadow_y);
    frame = magnitude(frame);
    margin = scaled(-8.0f);
    int height = ((font->line_height - scaled(-3.0f) + shadow) * 5 - margin) * 2 - scaled(3.0f)
        + frame;
    int fits = (margin * 3 - magnitude(g_looks[7]->height) + height) / 2;
    *row = fits;
    int least = scaled(80.0f);
    if (fits < least) {
        *row = least;
        frame = magnitude(g_looks[7]->height);
        height = least * 2 - scaled(-8.0f) * 3 + frame;
    }
    picture->left = all.left;
    int width = (all.right - all.left) * 2 / 7;
    picture->right = width - -(scaled(-8.0f) / 2) + all.left;
    picture->top = all.top;
    picture->bottom = height + all.top;
    beside->left = picture->right - scaled(-8.0f);
    beside->right = all.right;
    beside->top = picture->top;
    beside->bottom = picture->bottom;
    if (is_for_buildings == 0) {
        Look *tabs = g_looks[8];
        Look *tab = g_looks[*found_values(tabs, 2)];
        models->left = all.left;
        models->right = all.right;
        models->bottom = all.bottom;
        int around = g_looks[7]->height;
        int border = tabs->height;
        int edge = tab->height;
        const RECT &piece = tab->held_piece(0, 2);
        int high = piece.bottom - piece.top;
        int other = g_looks[21]->height;
        models->top = models->bottom - magnitude(other) - magnitude(edge) - magnitude(border)
            - magnitude(around) - *row + magnitude(high);
        models->left += models->bottom - models->top;
        corner->left = all.left;
        corner->right = models->left;
        corner->top = models->top;
        corner->bottom = models->bottom;
    } else {
        models->left = all.left;
        models->right = all.right;
        models->bottom = all.bottom;
        frame = magnitude(g_looks[7]->height);
        models->top = all.bottom - -scaled(-8.0f) * 2 - frame - *row;
    }
    parts->left = all.left;
    parts->right = all.right;
    parts->top = picture->bottom - scaled(-8.0f);
    parts->bottom = models->top - scaled(8.0f);
}

// --- kept up -----------------------------------------------------------------

// A page scrolled so that an item shows, the arrows on from it by a call or not
static __forceinline void show_item(ProductionItemPage *page, int item, int called)
{
    if (!(item >= page->first_item && item < page->items_shown + page->first_item)) {
        if (item >= page->first_item) {
            page->start_from(item - page->items_shown + 1);
            if (called)
                page->refresh_arrows();
            else
                page->arrows();
        } else {
            page->start_from(item);
            page->arrows();
        }
    }
}

void ConstructionDialog::press_change()
{
    if (can_add) {
        add_design_to_records();
        return;
    }
    if (can_change) {
        if (is_for_buildings)
            change_unit_to_design();
        else
            change_record_to_design();
        return;
    }
    if (is_for_buildings == 1) {
        if (chosen_model != -1)
            scroll_models_to(chosen_model);
        return;
    }
    if (shown_source != 3 || chosen_model == -1)
        return;
    if (kind_tabs->page_index != record_page)
        show_chosen_page();
    ProductionItemPage *page = (ProductionItemPage *)kind_tabs->page(record_page);
    show_item(page, chosen_model, 1);
    if (page->item_count <= page->items_shown) {
        page->enable_back(0);
        page->enable_forward_called(0);
        return;
    }
    if (page->first_item > 0)
        page->enable_back_called(1);
    else
        page->enable_back_called(0);
    page->arrow_forward();
}

// A record changed: the pages filled again, and the one chosen, whose line
// may be another
void ConstructionDialog::record_changed(int id, int other, BYTE)
{
    if (is_for_buildings)
        return;
    int visible = 0;
    if (shown_source == 3 && chosen_model != -1) {
        ProductionItemPage *page = (ProductionItemPage *)kind_tabs->page(record_page);
        visible = chosen_model >= page->first_item && chosen_model < page->items_shown + page->first_item;
        if (id == chosen_record_id || other == chosen_record_id)
            visible = 1;
    }
    ProductionItemPage *page;
    int i;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->refill();
    if (changes_record) {
        int record = changed_record_id;
        if (record == -1) {
            ProductionRecord *made = g_interface->get_part()->player->research->record_by_id(id);
            if (!made || !made->makes_design(&original_design))
                return;
            record = id;
        } else if (id != record)
            return;
        changes_record = 0;
        if (record != -1)
            choose_record_in_pages(record);
        return;
    }
    if (shown_source != 3 || chosen_model == -1)
        return;
    int current = kind_tabs->page_index == record_page;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++) {
        int line = page->record_ids.index_of(chosen_record_id);
        if (line == -1)
            continue;
        chosen_model = line;
        record_page = i;
        ((ProductionItemPage *)kind_tabs->page(i))->press_item(line, 1);
        if (current)
            show_chosen_page();
        if (visible) {
            show_item(page, chosen_model, 0);
            page->arrows();
        }
        return;
    }
    chosen_model = -1;
    record_page = -1;
    clear_design_shown();
}

// The design there is, before it's made again
static __forceinline void keep_design(VehicleDesign &old, const VehicleDesign &design)
{
    old.chassis = design.chassis;
    old.shield = design.shield;
    old.script_id = design.script_id;
    memcpy(old.places, design.places, sizeof old.places);
    old.design_name.buffer = design.design_name.buffer;
    old.design_name.buffer->references++;
    old.field_6c = design.field_6c;
}

// It made again by way of a record: what fits in its places set right
static __forceinline void remake_design(ConstructionDialog *dialog)
{
    ProductionRecord record;
    VehicleDesign design;
    dialog->shown_design = *design.construct_from_record(record.construct_from_design(&dialog->shown_design));
    design.design_name.release();
    record.destruct_called();
}

// The kind of parts there was shown again, and its part chosen: 0 if it's gone
static __forceinline int choose_again(ConstructionDialog *dialog, int chosen, int kind, int part)
{
    int found = -1;
    if (chosen != -1) {
        int place = place_of(dialog->part_kinds, kind);
        if (place != -1) {
            if (dialog->chosen_part_kind >= 0 && dialog->chosen_part_kind < dialog->kind_buttons.count)
                dialog->kind_buttons.elements[dialog->chosen_part_kind]->set_checked(0);
            if (place >= 0 && place < dialog->kind_buttons.count)
                dialog->kind_buttons.elements[place]->set_checked(1);
            dialog->chosen_part_kind = place;
            dialog->show_parts();
            if (part != -1) {
                if (kind == -1)
                    found = place_of(dialog->parts, part);
                else {
                    for (int j = 0; j < dialog->parts.count; j++) {
                        if ((dialog->parts.elements[j] & 0xffff0000) == (part & 0xffff0000)) {
                            found = j;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (found == -1)
        return 0;
    int button = dialog->button_of_part(dialog->chosen_part);
    if (button >= 0 && button < dialog->part_buttons.count)
        dialog->part_buttons.elements[button]->set_checked(0);
    button = dialog->button_of_part(found);
    if (button >= 0 && button < dialog->part_buttons.count)
        dialog->part_buttons.elements[button]->set_checked(1);
    dialog->choose_part(found);
    return 1;
}

// A building changed, or added: the models listed again. If the one it
// changes is gone, the next of the same make takes its place, and the design
// with what was changed in it
void ConstructionDialog::building_changed(Building *building, int added)
{
    if (is_for_buildings != 1)
        return;
    int visible = chosen_model != -1 && model_shown(chosen_model);
    list_models_again(1);
    if (shown_source != 1 || !g_designed_object)
        return;
    chosen_model = place_of(g_models_shown, (CountedObject *)g_designed_object);
    if (chosen_model != -1) {
        if (visible)
            scroll_models_to(chosen_model);
        if (model_shown(chosen_model)) {
            if (chosen_model - first_model >= model_button_list.count)
                return;
            model_button_list.elements[chosen_model - first_model]->set_checked(1);
        }
        if (!added && is_same_make(g_designed_object, (MapObject *)building))
            show_design(0);
        return;
    }
    if (g_designed_object && (g_designed_object->flags & 2))
        return;
    if (g_dialog_objects.count <= 0) {
        record_page = -1;
        clear_design_shown();
        return;
    }
    hold(g_designed_object, (MapObject *)g_dialog_objects.elements[0]);
    int move = g_dialog_objects.count - 1;
    if (g_dialog_objects.elements[0])
        g_dialog_objects.elements[0]->give_up();
    if (move)
        memcpy(g_dialog_objects.elements, g_dialog_objects.elements + 1, move * sizeof *g_dialog_objects.elements);
    g_dialog_objects.count--;
    chosen_model = place_of(g_models_shown, (CountedObject *)g_designed_object);
    int chosen = chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = part_kinds.elements[chosen];
    int part = -1;
    if (chosen_part != -1)
        part = parts.elements[chosen_part];
    VehicleDesign old;
    keep_design(old, shown_design);
    show_unit_design(g_designed_object);
    int changed = 0;
    if (old.shield != changed_object_record.shield) {
        changed = 1;
        shown_design.shield = old.shield;
    }
    for (int i = 0; i < 4; i++) {
        int item = old.places[i].equipment;
        if (item != -1 && item != changed_object_record.places[i].equipment) {
            item = g_interface->get_part()->player->research->best_part(item);
            if (item != -1) {
                changed = 1;
                shown_design.places[i].equipment = item;
            }
        }
        item = old.places[i].entry_in_equipment;
        if (item != -1 && item != changed_object_record.places[i].entry_in_equipment) {
            item = g_interface->get_part()->player->research->best_part(item);
            if (item != -1) {
                changed = 1;
                shown_design.places[i].entry_in_equipment = item;
            }
        }
    }
    remake_design(this);
    if (changed)
        list_part_kinds(&shown_design);
    if (!choose_again(this, chosen, kind, part) && changed)
        show_design(0);
    old.design_name.release();
}

// A record's design made again, with what was chosen, typed and picked before
static __forceinline void remake_record(ConstructionDialog *dialog)
{
    int i;
    int item;
    if (dialog->chosen_model != -1)
        ((ProductionItemPage *)dialog->kind_tabs->page(dialog->record_page))->press_item(dialog->chosen_model, 1);
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->part_kinds.elements[chosen];
    int part = -1;
    if (dialog->chosen_part != -1)
        part = dialog->parts.elements[dialog->chosen_part];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    Control *name = (Control *)dialog->control(CONSTRUCTION_NAME);
    if (name)
        name->get_text(&old.design_name);
    int script = -1;
    ComboBox *scripts = (ComboBox *)dialog->control(CONSTRUCTION_SCRIPT);
    if (scripts)
        script = scripts->list->selection();
    dialog->show_record(dialog->chosen_record_id);
    Player *player = g_interface->get_part()->player;
    ProductionRecord *record = player->research->record_by_id(dialog->chosen_record_id);
    int changed = 0;
    if (record) {
        if (old.shield != record->shield) {
            changed = 1;
            dialog->shown_design.shield = old.shield;
        }
        for (i = 0; i < 4; i++) {
            if (old.places[i].equipment != -1
                && (record->places[i].equipment ^ old.places[i].equipment) & 0xffff0000) {
                item = g_interface->get_part()->player->research->best_part(
                    old.places[i].equipment);
                if (item != -1) {
                    changed = 1;
                    dialog->shown_design.places[i].equipment = item;
                }
            }
            if (old.places[i].entry_in_equipment != -1
                && (record->places[i].entry_in_equipment ^ old.places[i].entry_in_equipment) & 0xffff0000) {
                item = g_interface->get_part()->player->research->best_part(
                    old.places[i].entry_in_equipment);
                if (item != -1) {
                    changed = 1;
                    dialog->shown_design.places[i].entry_in_equipment = item;
                }
            }
        }
        remake_design(dialog);
        if (changed)
            dialog->list_part_kinds(&dialog->shown_design);
    }
    if (scripts && script != -1 && script < scripts->list->texts.count)
        scripts->select_line(script);
    if (choose_again(dialog, chosen, kind, part))
        changed = 0;
    name = (Control *)dialog->control(CONSTRUCTION_NAME);
    if (name)
        name->set_text(&old.design_name);
    if (changed)
        dialog->show_design(0);
    old.design_name.release();
}

// The same of a new one, that is in no record yet
static __forceinline void remake_new_design(ConstructionDialog *dialog)
{
    int i;
    int item;
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->part_kinds.elements[chosen];
    int part = -1;
    if (dialog->chosen_part != -1)
        part = dialog->parts.elements[dialog->chosen_part];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    Control *name = (Control *)dialog->control(CONSTRUCTION_NAME);
    if (name)
        name->get_text(&old.design_name);
    int script = -1;
    ComboBox *scripts = (ComboBox *)dialog->control(CONSTRUCTION_SCRIPT);
    if (scripts)
        script = scripts->list->selection();
    dialog->start_empty_design();
    int changed = 0;
    if (old.chassis != -1)
        dialog->shown_design.chassis =
            g_interface->get_part()->player->research->best_chassis(old.chassis);
    if (old.shield != -1) {
        changed = 1;
        dialog->shown_design.shield = old.shield;
    }
    for (i = 0; i < 4; i++) {
        if (old.places[i].equipment != -1) {
            item = g_interface->get_part()->player->research->best_part(
                old.places[i].equipment);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].equipment = item;
            }
        }
        if (old.places[i].entry_in_equipment != -1) {
            item = g_interface->get_part()->player->research->best_part(
                old.places[i].entry_in_equipment);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].entry_in_equipment = item;
            }
        }
    }
    remake_design(dialog);
    if (changed)
        dialog->list_part_kinds(&dialog->shown_design);
    if (chosen != -1) {
        if (choose_again(dialog, chosen, kind, part))
            changed = 0;
        name = (Control *)dialog->control(CONSTRUCTION_NAME);
        if (name)
            name->set_text(&old.design_name);
        if (scripts && script != -1 && script < scripts->list->texts.count)
            scripts->select_line(script);
    }
    if (changed)
        dialog->show_design(0);
    old.design_name.release();
}

// The same of a building's, or of the model chosen
static __forceinline void remake_model(ConstructionDialog *dialog)
{
    int i;
    int item;
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->part_kinds.elements[chosen];
    int part = -1;
    if (dialog->chosen_part != -1)
        part = dialog->parts.elements[dialog->chosen_part];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    if (dialog->chosen_model == -1)
        dialog->show_unit_design(g_designed_object);
    else
        dialog->press_model(dialog->chosen_model - dialog->first_model, 0, 1);
    int changed = 0;
    if (old.shield != dialog->changed_object_record.shield) {
        changed = 1;
        dialog->shown_design.shield = old.shield;
    }
    for (i = 0; i < 4; i++) {
        item = old.places[i].equipment;
        if (item != -1 && item != dialog->changed_object_record.places[i].equipment) {
            item = g_interface->get_part()->player->research->best_part(item);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].equipment = item;
            }
        }
        item = old.places[i].entry_in_equipment;
        if (item != -1 && item != dialog->changed_object_record.places[i].entry_in_equipment) {
            item = g_interface->get_part()->player->research->best_part(item);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].entry_in_equipment = item;
            }
        }
    }
    remake_design(dialog);
    if (changed)
        dialog->list_part_kinds(&dialog->shown_design);
    if (!choose_again(dialog, chosen, kind, part) && changed)
        dialog->show_design(0);
    old.design_name.release();
}

// An item researched: the design with the best there is now of what it had,
// as the pages, the models and what was chosen are shown again
void ConstructionDialog::research_done(int)
{
    int i;
    if (is_for_buildings == 1) {
        if (chosen_model == -1 && !g_designed_object)
            return;
        remake_model(this);
        return;
    }
    ProductionItemPage *page;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->refill();
    if (shown_source == 2) {
        remake_new_design(this);
    } else if (shown_source == 3) {
        remake_record(this);
    }
}

// --- every frame -------------------------------------------------------------

extern "C" int g_old_pause_button;      // the button that stops the production has a look
                                        // for each state, not two texts
extern "C" int g_upgrade_shields_button_shown;  // there's a button for all the buildings' shields
extern "C" int g_old_upgrade_shields_button;  // with a look, not a text
extern "C" BYTE g_refresh_statics_2;

STATIC_TEXT(g_construction_count_text, destruct_construction_count_text)
STATIC_TEXT(g_upgrade_all_shields_in_buildings_in_constructionmade_text,
            destruct_upgrade_all_shields_in_buildings_in_constructionmade_text)
STATIC_TEXT(g_pause_production_in_constructionmade_text, destruct_pause_production_in_constructionmade_text)
STATIC_TEXT(g_resume_production_in_constructionmade_text, destruct_resume_production_in_constructionmade_text)

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// A model's control in an array of theirs, if it's shown and has one
#define MODEL_CONTROL(array, model)                                            \
    if (model_shown(model) && model - first_model < array.count)               \
        array.elements[model - first_model]

// The money, the buildings' hit points and shields and the two buttons
// brought up to date
void ConstructionDialog::refresh()
{
    if (is_for_buildings == 1) {
        PlayerPart *part = g_interface->get_part();
        if (part->money != shown_money) {
            shown_money = part->money;
            START_STATIC(g_construction_count_text, g_refresh_statics_2, 1, destruct_construction_count_text)
            format_wide(&g_construction_count_text, L"%d", shown_money);
            if (money_text)
                money_text->set_text(&g_construction_count_text);
        }
        if (shows_hit_points || shows_shields) {
            int count = g_models_shown.count;
            for (int i = 0; i < count; i++) {
                if (shows_hit_points) {
                    int hp = ((MapObject *)g_models_shown.elements[i])->GetHP();
                    if (hp != shown_hit_points.elements[i]) {
                        shown_hit_points.elements[i] = hp;
                        if (model_shown(i) && i - first_model < model_hit_point_bars.count) {
                            // (Its place first: the building's method comes after)
                            ProgressBar **bar = &model_hit_point_bars.elements[i - first_model];
                            (*bar)->set_value(
                                hp * 100
                                / ((MapObject *)g_models_shown.elements[i])->max_hp());
                        }
                        if (model_shown(i) && i - first_model < model_lone_hit_point_bars.count) {
                            // (Its place first: the building's method comes after)
                            ProgressBar **bar = &model_lone_hit_point_bars.elements[i - first_model];
                            (*bar)->set_value(
                                hp * 100
                                / ((MapObject *)g_models_shown.elements[i])->max_hp());
                        }
                    }
                }
                if (shows_shields) {
                    int shield = ((MapObject *)g_models_shown.elements[i])->GetShield();
                    if (shield != shown_shields.elements[i]) {
                        shown_shields.elements[i] = shield;
                        if (model_shown(i) && i - first_model < model_shield_bars.count) {
                            if (((MapObject *)g_models_shown.elements[i])->get_max_shield()) {
                                ProgressBar *bar = model_shield_bars.elements[i - first_model];
                                if (bar->control_flags & CONTROL_HIDDEN) {
                                    bar->set_shown(5);
                                    MODEL_CONTROL(model_hit_point_bars, i)->set_shown(0);
                                    MODEL_CONTROL(model_lone_hit_point_bars, i)->set_shown(5);
                                    if (!parts_have_tips && i - first_model < model_state_texts.count)
                                        model_state_texts.elements[i - first_model]->move_by(
                                            0, -(g_looks[68]->height + scaled(2.0f)));
                                }
                                ProgressBar **shown_bar = &model_shield_bars.elements[i - first_model];
                                (*shown_bar)->set_value(
                                    shield * 100
                                    / ((MapObject *)g_models_shown.elements[i])->get_max_shield());
                            } else {
                                ProgressBar *bar = model_shield_bars.elements[i - first_model];
                                if (!(bar->control_flags & CONTROL_HIDDEN)) {
                                    bar->set_shown(0);
                                    MODEL_CONTROL(model_hit_point_bars, i)->set_shown(5);
                                    MODEL_CONTROL(model_lone_hit_point_bars, i)->set_shown(0);
                                    if (!parts_have_tips && i - first_model < model_state_texts.count)
                                        model_state_texts.elements[i - first_model]->move_by(
                                            0, g_looks[68]->height + scaled(2.0f));
                                }
                            }
                        }
                    }
                }
            }
        }
        if (g_upgrade_shields_button_shown && !control(CONSTRUCTION_SHIELDS)
            && g_interface->get_part()->player->research->best_entries[6].count > 0) {
            if (is_for_buildings == 1)
                building_changed(0, 1);
            RECT place = { 0, 0, 0, 0 };
            int width;
            if (g_old_upgrade_shields_button) {
                place_inside_frame(&place);
                width = g_looks[37]->width;
                place.right -= g_looks[45]->width;
                place.left = place.right - width;
                place.bottom = g_looks[37]->height + place.top;
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, CONSTRUCTION_SHIELDS,
                                          g_looks[production_waits ? 39 : 37]);
            } else {
                FORMAT(g_upgrade_all_shields_in_buildings_in_constructionmade_text, g_refresh_statics_2, 2,
                       destruct_upgrade_all_shields_in_buildings_in_constructionmade_text,
                       "translateUpgradeAllShieldsInBuildings")
                place_inside_frame(&place);
                SIZE size = measure_text(g_upgrade_all_shields_in_buildings_in_constructionmade_text.buffer->text, 0,
                                         g_looks[3]->found_font(0), -1, 0);
                width = magnitude(g_looks[3]->width) + size.cx;
                place.right += scaled(-2.0f) - g_looks[45]->width;
                place.left = place.right - width;
                place.bottom = g_looks[3]->height + place.top;
                new_button()->make_by_text(g_upgrade_all_shields_in_buildings_in_constructionmade_text.buffer->text, 0x90000000, &place, this,
                                           CONSTRUCTION_SHIELDS, g_looks[3]);
                width += scaled(2.0f);
            }
            // The texts beside it make room
            Window *control = this->control(CONSTRUCTION_MONEY_LABEL);
            if (control)
                control->move_by(-width, 0);
            control = this->control(CONSTRUCTION_MONEY);
            if (control)
                control->move_by(-width, 0);
            control = this->control(CONSTRUCTION_PAUSED);
            if (control)
                control->move_by(-width, 0);
        }
        return;
    }
    if (production_waits == g_interface->get_part()->player->is_production_paused)
        return;
    production_waits = g_interface->get_part()->player->is_production_paused;
    Control *button = (Control *)control(CONSTRUCTION_PAUSE);
    if (!button)
        return;
    if (g_old_pause_button) {
        RECT place = button->screen_place;
        button->close();
        new_button()->make_button(g_empty_text, 0x90000000, &place, this, CONSTRUCTION_PAUSE,
                                  g_looks[production_waits ? 39 : 37]);
        return;
    }
    START_STATIC(g_pause_production_in_constructionmade_text, g_refresh_statics_2, 4,
                 destruct_pause_production_in_constructionmade_text)
    START_STATIC(g_resume_production_in_constructionmade_text, g_refresh_statics_2, 8,
                 destruct_resume_production_in_constructionmade_text)
    if (!g_pause_production_in_constructionmade_text.buffer->length) {
        look_up_text(&g_pause_production_in_constructionmade_text, "translatePauseProduction");
        look_up_text(&g_resume_production_in_constructionmade_text, "translateResumeProduction");
    }
    WideText text;
    text.init();
    if (g_interface->get_part()->player->is_production_paused)
        share_text(text, g_resume_production_in_constructionmade_text);
    else
        share_text(text, g_pause_production_in_constructionmade_text);
    button->set_text(&text);
    drop_text(text);
}

// --- its procedure -----------------------------------------------------------

extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down,
extern "C" BYTE g_right_shift_key;      // and the right one
extern "C" BYTE g_left_control_key;     // control,
extern "C" BYTE g_right_control_key;    // the right one
extern "C" BYTE g_window_key;           // the key pressed or released, by its place
extern "C" int g_scroll_items_back_key;  // the keys that scroll it back
extern "C" int g_scroll_items_forward_key;  // and on
extern "C" int __stdcall key_gives_command(int place, int key);
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall show_panel_tips(int shown);
extern "C" int is_paused();             // whether the game is paused

extern "C" WideText g_full_dialog_info_game_paused_in_constructionmade_text;  // src/gamedialogs.cpp
extern "C" void destruct_full_dialog_info_game_paused_in_constructionmade_text();
extern "C" BYTE g_construction_dialog_message_statics;

static __forceinline int shift() { return (g_left_shift_key & 0x80) || (g_right_shift_key & 0x80); }

static __forceinline int is_at(const RECT *rect, DWORD position)
{
    POINT at;
    at.x = LOWORD(position);
    at.y = HIWORD(position);
    return PtInRect(rect, at);
}

template <class A>
static __forceinline void empty_calling(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            FUN_00497010(gone);
        list.count = 0;
    }
}

static __forceinline void change_model(ConstructionDialog *dialog)
{
    if (dialog->can_add && dialog->can_change)
        dialog->change_record_to_design();
    else if (dialog->can_add)
        dialog->add_design_to_records();
    else if (dialog->can_change) {
        if (dialog->is_for_buildings == 0)
            dialog->change_record_to_design();
        else
            dialog->change_unit_to_design();
    }
}

static __forceinline void show_whether_paused(Control *control)
{
    FORMAT(g_full_dialog_info_game_paused_in_constructionmade_text, g_construction_dialog_message_statics, 1,
           destruct_full_dialog_info_game_paused_in_constructionmade_text,
           "translateFullDialogInfoGamePaused")
    WideText text;
    text.init();
    if (is_paused())
        share_text(text, g_full_dialog_info_game_paused_in_constructionmade_text);
    control->set_text(&text);
    drop_text(text);
}

// A line up
static __forceinline void scroll_up(ConstructionDialog *dialog)
{
    if (dialog->is_for_buildings)
        dialog->scroll_models_back(0);
    else if (dialog->kind_tabs && dialog->kind_tabs->current()) {
        ItemPage *page = (ItemPage *)dialog->kind_tabs->current();
        if (page->first_item) {
            page->first_item--;
            page->show_from_first();
        }
        page->refresh_arrows();
    }
}

static __forceinline void take_last_part_out(ConstructionDialog *dialog)
{
    dialog->take_part_out();
    if (dialog->chosen_part_kind > 0) {
        dialog->kind_buttons.elements[dialog->chosen_part_kind]->set_checked(0);
        dialog->kind_buttons.elements[dialog->chosen_part_kind - 1]->set_checked(1);
        dialog->chosen_part_kind--;
        dialog->show_parts();
    }
}

// The record changes places with the next
static __forceinline void change_with_next(ConstructionDialog *dialog)
{
    int line = dialog->chosen_model;
    if (line == -1)
        return;
    int page = dialog->record_page;
    if (line >= ((ProductionItemPage *)dialog->kind_tabs->page(page))->record_ids.count - 1)
        return;
    GameInterface *game = g_interface;
    game->move_design(
        dialog->chosen_record_id,
        ((ProductionItemPage *)dialog->kind_tabs->page_called(page))->record_at(line + 1));
}

// And with the one before
static __forceinline void change_with_one_before(ConstructionDialog *dialog)
{
    int line = dialog->chosen_model;
    if (line == -1 || line <= 0)
        return;
    ProductionItemPage *page = (ProductionItemPage *)dialog->kind_tabs->page(dialog->record_page);
    int id = dialog->chosen_record_id;
    GameInterface *game = g_interface;
    game->move_design(page->record_at(line - 1), id);
}

static __forceinline void closed(ConstructionDialog *dialog, int id, int param)
{
    int i;
    if (dialog->kind_tabs) {
        ItemPage *page;
        for (i = 0; (page = (ItemPage *)dialog->kind_tabs->page(i)) != 0; i++)
            page->page_message(TOLD_CLOSED, id, param);
    }
    empty_calling(g_models_shown);
    dialog->shown_hit_points.clear();
    dialog->shown_shields.clear();
    clear(g_designed_object, g_null_object_pages);
    empty_calling(g_dialog_objects);
    if (dialog->paused_game)
        pause_game(0);
    g_statistics_open = 0;
    show_panel_tips(1);
}

// A double click: a part, and the next kind
static __forceinline void choose_part_at(ConstructionDialog *dialog, int position)
{
    int i;
    if (commands_are_blocked())
        return;
    int count = dialog->part_buttons.count;
    for (i = 0; i < count; i++) {
        Window *control = dialog->control(i + CONSTRUCTION_PART_BUTTONS);
        if (control && is_at(&control->screen_place, position)) {
            dialog->press_part(i, 1);
            return;
        }
    }
}

// The right button released, not after a drag
static __forceinline void release_right(ConstructionDialog *dialog, int id, int position)
{
    if (commands_are_blocked())
        return;
    if (dialog->is_dragging) {
        dialog->right_button_down = 0;
        dialog->is_dragging = 0;
        return;
    }
    if (is_at(&dialog->parts_place, position)) {  // the last part taken out
        if (!dialog->shown_source)
            return;
        take_last_part_out(dialog);
        return;
    }
    if (dialog->kind_tabs && dialog->kind_tabs->current()
        && is_at(TEMPORARY(dialog->kind_tabs->inner_place()), position))
        ((ItemPage *)dialog->kind_tabs->current())->page_message(WM_RBUTTONUP, id, position);
}

// A key pressed
static __forceinline void press_key(ConstructionDialog *dialog, int id, int key)
{
    if ((BYTE)key == 0x1b) {
        dialog->close(-1);
        return;
    }
    if (commands_are_blocked())
        return;
    int paused = 0;
    if (g_interface->dialog_key_pressed(g_window_key, &paused)) {
        if (!paused)
            return;
        Control *control = (Control *)dialog->control(CONSTRUCTION_PAUSED);
        if (control) {
            show_whether_paused(control);
        }
        return;
    }
    if (g_scroll_items_back_key != -1 && key_gives_command(g_scroll_items_back_key, g_window_key)) {
        scroll_up(dialog);
        return;
    }
    if (g_scroll_items_forward_key != -1 && key_gives_command(g_scroll_items_forward_key, g_window_key)) {
        if (dialog->is_for_buildings)
            dialog->scroll_models_forward(0);
        else if (dialog->kind_tabs && dialog->kind_tabs->current())
            ((ItemPage *)dialog->kind_tabs->current())->scroll_forward(0);
        return;
    }
    default_dialog_procedure(dialog, WM_KEYUP, id, key);
}

extern "C" int __stdcall construction_dialog_message(Dialog *window, unsigned message, int control_id,
                                                     int param)
{
    ConstructionDialog *dialog = (ConstructionDialog *)window;
    int i;
    switch (message) {
    case TOLD_USED:                     // a control
        if (commands_are_blocked() && control_id != CONSTRUCTION_CLOSE)
            return 1;
        switch (control_id) {
        case CONSTRUCTION_PICTURE:
            dialog->press_change();
            return 1;
        case CONSTRUCTION_ADD:
            if (dialog->can_add && dialog->can_change)
                dialog->add_design_to_records();
            return 1;
        case CONSTRUCTION_CHANGE:
            change_model(dialog);
            return 1;
        case CONSTRUCTION_NEW:
            dialog->start_empty_design();
            return 1;
        case CONSTRUCTION_NEXT:
            change_with_next(dialog);
            return 1;
        case CONSTRUCTION_PREVIOUS:
            change_with_one_before(dialog);
            return 1;
        case CONSTRUCTION_REMOVE:
            if (dialog->chosen_model == -1)
                return 1;
            g_interface->remove_design(dialog->chosen_record_id);
            dialog->clear_design_shown();
            return 1;
        case CONSTRUCTION_SAVE:
            dialog->press_add();
            return 1;
        case CONSTRUCTION_PARTS_BACK:
            dialog->scroll_parts_back(shift());
            return 1;
        case CONSTRUCTION_PARTS_FORWARD:
            dialog->scroll_parts_forward(shift());
            return 1;
        case CONSTRUCTION_MODELS_BACK:
            dialog->scroll_models_back(shift());
            return 1;
        case CONSTRUCTION_MODELS_FORWARD:
            dialog->scroll_models_forward(shift());
            return 1;
        case CONSTRUCTION_PAUSE:
            g_interface->pause_production(!g_interface->get_part()->player->is_production_paused);
            return 1;
        case CONSTRUCTION_SHIELDS:
            g_interface->buy_better_shields();
            return 1;
        case CONSTRUCTION_CLOSE:
            dialog->close(-1);
            return 1;
        default: {
            unsigned id = control_id;
            if (dialog->kind_tabs && (id == ITEMS_BACK || id == ITEMS_FORWARD
                                      || (id >= ITEMS_BUTTONS && id < ITEMS_NAMES)))
                ((ItemPage *)dialog->kind_tabs->current())->page_message(TOLD_USED, id, param);
            else if (id >= CONSTRUCTION_KIND_BUTTONS
                     && control_id < dialog->kind_buttons.count + CONSTRUCTION_KIND_BUTTONS) {
                dialog->chosen_part_kind = control_id - CONSTRUCTION_KIND_BUTTONS;
                dialog->show_parts();
            } else if (id >= CONSTRUCTION_PART_BUTTONS
                       && control_id < dialog->part_buttons.count + CONSTRUCTION_PART_BUTTONS)
                dialog->press_part(control_id - CONSTRUCTION_PART_BUTTONS, 0);
            else if (id >= CONSTRUCTION_MODEL_BUTTONS
                     && control_id < dialog->model_button_list.count + CONSTRUCTION_MODEL_BUTTONS)
                dialog->press_model(control_id - CONSTRUCTION_MODEL_BUTTONS,
                                    (g_left_control_key & 0x80) || (g_right_control_key & 0x80), 0);
            return 1;
        }
        }
    case TOLD_CLOSED:
        closed(dialog, control_id, param);
        return 1;
    case WM_KEYUP:
        press_key(dialog, control_id, param);
        return 1;
    case WM_LBUTTONDBLCLK:
        choose_part_at(dialog, param);
        return 1;
    case TOLD_COMBO_CHOSEN:
    case EN_CHANGE:                     // the name edited
        if (!commands_are_blocked())
            dialog->check_design_changed();
        return 1;
    case WM_RBUTTONUP:
        release_right(dialog, control_id, param);
        return 1;
    case TCN_SELCHANGING: {             // another tab
        if (dialog->kind_tabs) {
            ItemPage *page;
            for (i = 0; (page = (ItemPage *)dialog->kind_tabs->page(i)) != 0; i++)
                page->keep_tips_shown(dialog->kind_tabs->current() == page, i == param);
        }
        return 1;
    }
    }
    return 1;
}
