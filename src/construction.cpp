// The insides of the dialog that builds, changes and makes units
// (src/dialog.h's ConstructionDialog; its smallest functions are in
// src/gamedialogs.cpp): its two rows of buttons, parts and models, that
// scroll, and what's chosen in them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"
#include "port.h"
#include "turnflags.h"
#include "objectkind.h"
#include "constructionids.h"

static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata
extern "C" int g_screen_width;          // the screen's width, where the dialogs go
extern "C" int g_screen_height;         // and its height
extern "C" unsigned g_turn_flags;

extern "C" int is_paused();             // whether the game is paused
extern "C" int get_pauses_in_construction();
extern "C" int get_pauses_in_building_upgrade();
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall show_panel_tips(int shown);
extern "C" int __stdcall construction_dialog_message(Dialog *dialog, unsigned message, int control_id,
                                                     int param);

// What it changes, kept while it's open
extern "C" MapObject *g_designed_object;
extern "C" BYTE g_show_cost_statics;

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

static __forceinline int is_in(const RECT *rect, int x, int y)
{
    POINT at;
    at.x = x;
    at.y = y;
    return PtInRect(rect, at);
}

static __forceinline void SetRect_(RECT *rect, int left, int top, int right, int bottom)
{
    rect->left = left;
    rect->top = top;
    rect->right = right;
    rect->bottom = bottom;
}

int ConstructionDialog::open_construction(int made, MapObject *building)
{
    RECT place = {0, 0, 0, 0};
    if (!(g_turn_flags & TURNS_NETWORK) && !is_paused()
        && (made == 0 ? get_pauses_in_construction() : get_pauses_in_building_upgrade())) {
        pause_game(1);
        paused_game = 1;
    } else
        paused_game = 0;
    is_for_buildings = made;
    MapObject *old = g_designed_object;
    g_designed_object = building;
    if (building)
        building->references++;
    release(old);
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++) {
            if (*element)
                (*element)->give_up();
        }
        g_dialog_objects.count = 0;
    }
    SetRect_(&place, 0, 0, g_screen_width, g_screen_height);
    int border = g_looks[0]->width;
    int width = size_of(border) / 2;
    int height = size_of(border) / 2;
    place.left += width;
    place.top += height;
    place.right -= width;
    place.bottom -= height;
    g_statistics_open = 1;
    show_panel_tips(0);
    make_dialog(0x10000001, &place, 0);
    set_procedure(construction_dialog_message, 0, 1, 1);
    make_controls();
    return 1;
}

// --- dragged ---------------------------------------------------------------------

int ConstructionDialog::own_mouse_moved(int x, int y, unsigned keys)
{
    if (is_in(&parts_place, x, y))
        return drag_scroll(x, y, keys, 1);
    if (is_for_buildings == 1 && is_in(&models_place, x, y))
        return drag_scroll(x, y, keys, 0);
    if (is_for_buildings == 0 && kind_tabs && kind_tabs->current()) {
        if (is_in(TEMPORARY(kind_tabs->inner_place()), x, y))
            return kind_tabs->current()->mouse_moved(x, y, keys);
    }
    return Dialog::own_mouse_moved(x, y, keys);
}

int ConstructionDialog::drag_scroll(int x, int y, unsigned keys, int parts)
{
    if (keys & MK_RBUTTON) {
        if (!right_button_down) {
            right_button_down = 1;
            press_x = x;
            press_y = y;
        } else if (!is_dragging) {
            if (distance(size_of(press_x - x), size_of(press_y - y))
                >= (int)(g_screen_scale * 5.0f))
                is_dragging = 1;
        }
        if (is_dragging && size_of(x - press_x) >= part_height / 2) {
            if (x < press_x) {
                if (parts)
                    scroll_parts_forward(0);
                else
                    scroll_models_forward(0);
            } else {
                if (parts)
                    scroll_parts_back(0);
                else
                    scroll_models_back(0);
            }
            press_x = x;
            press_y = y;
        }
        return -1;
    }
    right_button_down = 0;
    is_dragging = 0;
    return -1;
}

// --- a unit or building changed --------------------------------------------------

void ConstructionDialog::object_changed(MapObject *object, int what)
{
    if (object && IS_A(object, OBJECT_BUILDING) && is_for_buildings == 1) {
        if (IS_A(object, OBJECT_BUILDING)) {
            refresh_model(object);
            if (shown_source == 1) {
                if (g_designed_object == object) {
                    int model = place_of(g_models_shown, object);
                    if (model != -1) {
                        scroll_models_to(model);
                        press_model(model - first_model, 0, 1);
                    } else {
                        chosen_model = -1;
                        show_unit_design(object);
                    }
                } else {
                    int count = g_dialog_objects.count;
                    int i;
                    for (i = 0; i < count; i++) {
                        if (object == g_dialog_objects.elements[i])
                            break;
                    }
                    if (i < count)
                        show_cost(1, change_cost());
                }
            }
        }
    }
}

int ConstructionDialog::is_same_make(MapObject *first, MapObject *second)
{
    if (!first || !second || first->entry_id != second->entry_id)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (first->child(i) && !second->child(i))
            return 0;
        if (!first->child(i) && second->child(i))
            return 0;
        if (first->child(i) && second->child(i)) {
            unsigned kind = first->child(i)->entry_id;
            if ((kind ^ second->child(i)->entry_id) & 0xffff0000)
                return 0;
            if (first->child(i)->child(0) && !second->child(i)->child(0))
                return 0;
            if (!first->child(i)->child(0) && second->child(i)->child(0))
                return 0;
            if (first->child(i)->child(0) && second->child(i)->child(0)) {
                kind = first->child(i)->child(0)->entry_id;
                if ((kind ^ second->child(i)->child(0)->entry_id) & 0xffff0000)
                    return 0;
            }
        }
    }
    return 1;
}

void ConstructionDialog::mark_same_make(MapObject *object)
{
    if (!object)
        return;
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++)
            FUN_004048d0(element);
        g_dialog_objects.count = 0;
    }
    for (int i = 0; i < g_models_shown.count; i++) {
        MapObject *other = (MapObject *)g_models_shown.elements[i];
        if (other == object || !is_same_make(object, other))
            continue;
        CountedObject *added = g_models_shown.elements[i];
        int index = g_dialog_objects.count;
        if (index >= g_dialog_objects.count)
            g_dialog_objects.set_size(index + 1, -1, 1);
        CountedObject *&slot = g_dialog_objects.elements[index];
        CountedObject *old = slot;
        slot = added;
        if (added)
            added->references++;
        release(old);
        if (i >= first_model && i < models_across + first_model && i - first_model < model_button_list.count)
            model_button_list.elements[i - first_model]->set_checked(1);
    }
}

// --- the models ------------------------------------------------------------------

void ConstructionDialog::scroll_models_back(int page)
{
    if (first_model) {
        if (page) {
            if (first_model > models_across)
                first_model -= models_across;
            else
                first_model = 0;
        } else
            first_model--;
        show_models_from(first_model);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::scroll_models_forward(int page)
{
    if (g_models_shown.count - first_model > models_across) {
        if (page) {
            if (g_models_shown.count - first_model - models_across <= models_across) {
                first_model = g_models_shown.count - models_across;
                if (first_model < 0)
                    first_model = 0;
            } else
                first_model += models_across;
        } else
            first_model++;
        show_models_from(first_model);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::scroll_models_to(int model)
{
    if (!model_shown(model)) {
        if (model < first_model)
            show_models_from(model);
        else
            show_models_from(model - models_across + 1);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::press_model(int button, int same, int keep)
{
    int model = first_model + button;
    if (chosen_model != -1 && model_shown(chosen_model))
        model_button_list.elements[chosen_model - first_model]->set_checked(0);
    press_same(0);
    if (model_shown(model))
        model_button_list.elements[model - first_model]->set_checked(1);
    if (model >= g_models_shown.count)
        return;
    chosen_model = model;
    if (same)
        mark_same_make((MapObject *)g_models_shown.elements[model]);
    else if (keep)
        press_same(1);
    else if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++) {
            if (*element)
                (*element)->give_up();
        }
        g_dialog_objects.count = 0;
    }
    show_unit_design((MapObject *)g_models_shown.elements[chosen_model]);
}

// --- the parts -------------------------------------------------------------------

void ConstructionDialog::scroll_parts_back(int page)
{
    if (first_part_column) {
        if (page) {
            if (first_part_column > part_columns)
                first_part_column -= part_columns;
            else
                first_part_column = 0;
        } else
            first_part_column--;
        show_parts_from(first_part_column);
        press_chosen();
    }
    refresh_parts_scrolling();
}

void ConstructionDialog::scroll_parts_forward(int page)
{
    if (parts.count > part_columns * 2) {
        int count = columns();
        if (count - first_part_column > part_columns) {
            if (page) {
                count -= part_columns;
                if (count - first_part_column <= part_columns) {
                    first_part_column = count;
                    if (first_part_column < 0)
                        first_part_column = 0;
                } else
                    first_part_column += part_columns;
            } else
                first_part_column++;
            show_parts_from(first_part_column);
            press_chosen();
        }
    }
    refresh_parts_scrolling();
}

void ConstructionDialog::scroll_parts_to(int part)
{
    if (button_of_part(part) == -1) {
        int count = columns();
        if (part < count) {
            if (part < first_part_column)
                show_parts_from(part);
            else
                show_parts_from(part - part_columns + 1);
        } else {
            if (part - count < first_part_column)
                show_parts_from(part - count);
            else
                show_parts_from(part - part_columns - count + 1);
        }
        press_chosen();
    }
    refresh_parts_scrolling();
}

void ConstructionDialog::press_part(int button, int next)
{
    if (chosen_part != -1) {
        int old = button_of_part(chosen_part);
        if (old != -1)
            part_buttons.elements[old]->set_checked(0);
    }
    if (button >= part_buttons.count)
        return;
    part_buttons.elements[button]->set_checked(1);
    int part;
    if (parts.count <= part_columns * 2)
        part = button;
    else {
        int count = columns();
        if (button < part_columns)
            part = first_part_column + button;
        else
            part = first_part_column - part_columns + count + button;
    }
    if (part != chosen_part)
        choose_part(part);
    if (next == 1 && chosen_part_kind != -1 && chosen_part_kind < kind_buttons.count - 1
        && chosen_part_kind < kind_buttons.count) {
        kind_buttons.elements[chosen_part_kind]->set_checked(0);
        kind_buttons.elements[chosen_part_kind + 1]->set_checked(1);
        chosen_part_kind++;
        show_parts();
    }
}

void ConstructionDialog::show_parts()
{
    if (parts.count > 0)
        parts.count = 0;
    if (part_costs.count > 0)
        part_costs.count = 0;
    if (chosen_part_kind != -1) {
        list_parts_of_kind(part_kinds.elements[chosen_part_kind]);
        chosen_part = chosen_part_of_kind(part_kinds.elements[chosen_part_kind]);
        if (chosen_part != -1) {
            first_part_column = 0;
            int button = button_of_part(chosen_part);
            if (button != -1) {
                show_parts_from(0);
                part_buttons.elements[button]->set_checked(1);
            } else
                scroll_parts_to(chosen_part);
            refresh_parts_scrolling();
            return;
        }
    } else
        chosen_part = -1;
    show_parts_from(0);
    refresh_parts_scrolling();
}

int ConstructionDialog::button_of_part(int part)
{
    int button = -1;
    if (parts.count <= part_columns * 2)
        return part;
    int count = columns();
    if (part < count) {
        if (part >= first_part_column && part < first_part_column + part_columns)
            button = part - first_part_column;
    } else {
        if (part >= first_part_column + count && part < first_part_column + part_columns + count)
            button = part_columns - first_part_column - count + part;
    }
    return button;
}

void ConstructionDialog::close_part_controls()
{
    int i;
    int count = part_name_texts.count;
    for (i = 0; i < count; i++)
        part_name_texts.elements[i]->close();
    if (part_name_texts.count > 0)
        part_name_texts.count = 0;
    count = part_cost_texts.count;
    for (i = 0; i < count; i++)
        part_cost_texts.elements[i]->close();
    if (part_cost_texts.count > 0)
        part_cost_texts.count = 0;
    count = part_tips.count;
    for (i = 0; i < count; i++) {
        if (part_tips.elements[i] && part_tips.elements[i]->is_window_open())
            part_tips.elements[i]->close_tip();
        ControlTip *none = 0;
        set_window(part_tips.elements[i], none);
    }
    if (part_tips.count > 0) {
        ControlTip **tip = part_tips.elements;
        for (int n = part_tips.count; n; n--, tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        part_tips.count = 0;
    }
    count = part_buttons.count;
    for (i = 0; i < count; i++)
        part_buttons.elements[i]->close();
    if (part_buttons.count > 0)
        part_buttons.count = 0;
    set_button(CONSTRUCTION_PARTS_BACK, 0);
    set_button(CONSTRUCTION_PARTS_FORWARD, 0);
}

// --- the cost --------------------------------------------------------------------

STATIC_TEXT(g_construction_cost_text, destruct_construction_cost_text)
STATIC_TEXT(g_constructor_cost_text, destruct_constructor_cost_text)

void ConstructionDialog::show_cost(int shown, int cost)
{
    if (!shown) {
        cost_text->set_shown(0);
        return;
    }
    cost_text->set_shown(5);
    START_STATIC(g_construction_cost_text, g_show_cost_statics, 1, destruct_construction_cost_text)
    g_construction_cost_text.assign(g_empty_wide_text);
    if (cost != -1) {
        START_STATIC(g_constructor_cost_text, g_show_cost_statics, 2, destruct_constructor_cost_text)
        look_up(g_constructor_cost_text, "translateConstructorCost");
        format_wide(&g_construction_cost_text, g_constructor_cost_text.buffer->text, cost);
    }
    cost_text->set_text(&g_construction_cost_text);
}

// --- the buttons that scroll -----------------------------------------------------

void ConstructionDialog::enable_parts_back(int on)
{
    set_button(CONSTRUCTION_PARTS_BACK, on);
}

void ConstructionDialog::enable_parts_forward(int on)
{
    set_button(CONSTRUCTION_PARTS_FORWARD, on);
}

void ConstructionDialog::refresh_parts_scrolling()
{
    int parts = this->parts.count;
    if (parts <= part_columns * 2) {
        set_button(CONSTRUCTION_PARTS_BACK, 0);
        enable_parts_forward(0);
        return;
    }
    if (first_part_column > 0)
        set_button(CONSTRUCTION_PARTS_BACK, 1);
    else
        set_button(CONSTRUCTION_PARTS_BACK, 0);
    int count = parts / 2;
    if (parts % 2)
        count++;
    if (count - first_part_column <= part_columns)
        set_button(CONSTRUCTION_PARTS_FORWARD, 0);
    else
        set_button(CONSTRUCTION_PARTS_FORWARD, 1);
}

void ConstructionDialog::enable_models_back(int on)
{
    set_button(CONSTRUCTION_MODELS_BACK, on);
}

void ConstructionDialog::enable_models_forward(int on)
{
    set_button(CONSTRUCTION_MODELS_FORWARD, on);
}

void ConstructionDialog::refresh_models_scrolling()
{
    if (g_models_shown.count <= models_across) {
        set_button(CONSTRUCTION_MODELS_BACK, 0);
        enable_models_forward(0);
        return;
    }
    if (first_model > 0)
        set_button(CONSTRUCTION_MODELS_BACK, 1);
    else
        set_button(CONSTRUCTION_MODELS_BACK, 0);
    if (g_models_shown.count - first_model <= models_across)
        set_button(CONSTRUCTION_MODELS_FORWARD, 0);
    else
        set_button(CONSTRUCTION_MODELS_FORWARD, 1);
}
