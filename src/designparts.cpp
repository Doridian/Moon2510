// The dialog that makes and changes units (src/dialog.h's ConstructionDialog):
// its models listed and shown, the unit changed to the design, the design's
// parts listed with what they cost, its texts; and the records' pages.
// src/design.cpp and src/construction.cpp have the rest.
#include "dialog.h"
#include "dialogtext.h"
#include "found.h"
#include "game.h"
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "state.h"
#include "unit.h"
#include "unitbase.h"
#include "widgets.h"
#include "race.h"
#include "selectedtext.h"
#include "ninemeshes.h"

#pragma inline_depth(255)

// What it changes, kept while it's open
extern "C" MapObject *g_designed_object;

// How a model is turned, but for an entry's own
extern "C" float g_animbutton_speed_alpha;
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;

// The buildings of the player's that make units (src/itempages.cpp)
extern "C" void __stdcall find_unit_makers(ObjectArray *buildings);
extern "C" unsigned __stdcall kind_of_record(const ProductionRecord *record, int *weapon, int *flies);
extern "C" const MeshPose *__stdcall load_record_meshes(const ProductionRecord *record,
                                                        Mesh **meshes, int page);

// A function's own static text, let go of beside the others (src/design.cpp)
#define TEXT_ELSEWHERE(text, destroyed)                                         \
    extern "C" WideText text;                                                   \
    extern "C" void destroyed();

// An array of counted objects emptied, inline
static __forceinline void empty_objects(ObjectArray &array)
{
    if (array.count > 0) {
        CountedObject **element = array.elements;
        for (int count = array.count; count; count--, element++)
            ((ArrayElement *)element)->deleting_destructor(0);
        array.count = 0;
    }
}

// --- the models --------------------------------------------------------------------

TEXT_ELSEWHERE(g_building_state_upgrading_in_designparts_1_text,
               destruct_building_state_upgrading_in_designparts_1_text)
extern "C" BYTE g_refresh_model_statics;

// A model's picture and its state's text shown again
void ConstructionDialog::refresh_model(MapObject *object)
{
    WideText state;
    state.init();
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    if (!object) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    int model = place_of(g_models_shown, (CountedObject *)object);
    if (model == -1 || !model_shown(model)) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    if (model - first_model >= model_button_list.count) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    MeshButton *button = (MeshButton *)model_button_list.elements[model - first_model];
    const MeshPose *look = object_meshes(object, meshes, 1);
    if (g_animbutton_useconsole)
        button->set_meshes(meshes, g_interface->get_part()->player->colour, g_animbutton_z,
                           g_animbutton_x, g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
    else {
        int colour = g_interface->get_part()->player->colour;
        button->set_meshes(meshes, colour, look ? look->numbers[2] : 2.0f,
                           look ? look->numbers[0] : 0.0f, look ? look->numbers[1] : 0.0f,
                           look ? look->numbers[3] : 0.0f, look ? look->numbers[4] : 1.0f);
    }
    if (g_animbutton_useconsole)
        button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        button->set_turning(0.1f, 0.0f, 0.0f);
    if (((CActive *)object)->is_changing_weapon()) {
        START_STATIC(g_building_state_upgrading_in_designparts_1_text, g_refresh_model_statics, 1,
                     destruct_building_state_upgrading_in_designparts_1_text)
        look_up(g_building_state_upgrading_in_designparts_1_text, "translateBuildingStateUpgrading");
        state.ref(&g_building_state_upgrading_in_designparts_1_text);
    } else
        empty_text(state);
    if (model - first_model < model_state_texts.count)
        model_state_texts.elements[model - first_model]->set_text(&state);
    drop_meshes(&meshes[9]);
    state.release();
}

// The player's buildings that can make units, by their entries, and the
// vehicles of a race
extern "C" void __stdcall list_changeable_models(ObjectArray *models)
{
    find_unit_makers(models);
    if (g_interface->get_part()->player->research->best_entries[6].count <= 0)
        return;
    ObjectArray **list = g_interface->get_part()->get_carried_buildings();
    int first = models->count;
    CountedObject *object = 0;
    int index = -1;
    while (List<ByDeleting>::next_live(*list, index)) {
        hold(object, (*list)->elements[index]);
        int count = models->count;
        int i;
        for (i = first; i < count; i++) {
            if (((MapObject *)models->elements[i])->entry_id
                > ((MapObject *)object)->entry_id) {
                insert_at(models, i, object);
                break;
            }
        }
        if (i == count)
            add(models, object);
    }
    if (g_interface->get_part()->player->race == RACE_LC) {
        list = g_interface->get_part()->get_laser_walls();
        index = -1;
        while (List<Inline>::next_live(*list, index))
            add(models, (*list)->elements[index]);
    }
    release(object);
}

void ConstructionDialog::list_models_again(int keep)
{
    empty_objects(g_models_shown);
    if (shown_hit_points.count > 0)
        shown_hit_points.count = 0;
    if (shown_shields.count > 0)
        shown_shields.count = 0;
    list_changeable_models(&g_models_shown);
    int i, count = g_models_shown.count;
    for (i = 0; i < count;) {
        if (((Building *)g_models_shown.elements[i])->FUN_00434710())
            i++;
        else {
            List<ByDestructor>::remove_at(&g_models_shown, i);
            count--;
        }
    }
    shown_hit_points.set_size_called(count, -1, 1);
    shown_shields.set_size_called(count, -1, 1);
    for (i = 0; i < count; i++) {
        // Where each goes is worked out before the model is asked
        int &hit_points = shown_hit_points.elements[i];
        hit_points = ((MapObject *)g_models_shown.elements[i])->GetHP();
        int &shield = shown_shields.elements[i];
        shield = ((MapObject *)g_models_shown.elements[i])->GetShield();
    }
    show_models_from(first_model);
    if (g_dialog_objects.count > 0) {
        if (!g_designed_object)
            empty_objects(g_dialog_objects);
        else if (!keep)
            mark_same_make(g_designed_object);
        else {
            count = g_dialog_objects.count;
            for (i = 0; i < count;) {
                CountedObject *object = g_dialog_objects.elements[i];
                if (place_of(g_models_shown, object) != -1)
                    i++;
                else {
                    List<ByDestructor>::remove_at(&g_dialog_objects, i);
                    count--;
                }
            }
        }
    }
    press_same(1);
    refresh_models_scrolling();
}

// Every control of an array closed, and the array emptied
#define CLOSE_CONTROLS(controls)                                                \
    count = controls.count;                                                     \
    for (i = 0; i < count; i++)                                                 \
        controls.elements[i]->close();                                          \
    if (controls.count > 0)                                                     \
        controls.count = 0;

void ConstructionDialog::close_model_controls()
{
    int i, count;
    CLOSE_CONTROLS(model_name_texts)
    CLOSE_CONTROLS(model_number_texts)
    CLOSE_CONTROLS(model_condition_texts)
    CLOSE_CONTROLS(model_state_texts)
    CLOSE_CONTROLS(model_hit_point_bars)
    CLOSE_CONTROLS(model_lone_hit_point_bars)
    CLOSE_CONTROLS(model_shield_bars)
    CLOSE_TIPS(model_tips)
    CLOSE_CONTROLS(model_button_list)
    set_button(0x6039, 0);
    set_button(0x603a, 0);
}

TEXT_ELSEWHERE(g_shown_model_name_text, destruct_shown_model_name_text)
extern "C" BYTE g_show_models_from_statics;

void ConstructionDialog::show_models_from(int model)
{
    START_STATIC(g_shown_model_name_text, g_show_models_from_statics, 1, destruct_shown_model_name_text)
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    first_model = model;
    close_model_controls();
    int last = g_models_shown.count - 1;
    if (models_across + first_model <= last) {
        last = models_across + first_model - 1;
        if (last >= g_models_shown.count)
            last = g_models_shown.count - 1;
    }
    for (int i = first_model; i <= last; i++) {
        name_of(((MapObject *)g_models_shown.elements[i])->entry_id, g_shown_model_name_text);
        const MeshPose *look = object_meshes((MapObject *)g_models_shown.elements[i], meshes,
                                             1);
        Building *building = (Building *)g_models_shown.elements[i];
        int number = building->number;
        if (number == -1 && building->carrier)
            number = building->carrier->number;
        int shield = building->get_max_shield()
                         ? shown_shields.elements[i] * 100
                               / ((MapObject *)g_models_shown.elements[i])->get_max_shield()
                         : -1;
        building = (Building *)g_models_shown.elements[i];
        int unpowered = building->is_on == 0;
        int unmanned = building->is_to_be_on == 0;
        unsigned kept = building->flags & 8;
        int base = g_interface->get_part()->is_base == 1;
        show_model(i - first_model, &g_shown_model_name_text, number, base, unmanned, unpowered,
                   kept, building->is_changing_weapon(),
                   shown_hit_points.elements[i] * 100 / building->max_hp(), shield, meshes,
                   look);
    }
    drop_meshes(&meshes[9]);
}

// --- the parts ------------------------------------------------------------------------

#define LOOK_BUTTON 5                   // the kinds' buttons: it says their text's look,
#define LOOK_KIND 7                     // and the bar beside them
#define LOOK_TIP 19
#define LOOK_NAME 52
#define LOOK_SHIELD_BAR 68              // the bars' looks: of shields
#define LOOK_BAR 69                     // and of hit points

template <class T>
static __forceinline T *made(T *memory, T *(T::*construct)())
{
    return memory ? (memory->*construct)() : 0;
}

template <class T, class Array>
static __forceinline void add_control(Array &controls, T *control)
{
    int index = controls.count;
    SET_SIZE_BY(WordArray, &controls, index + 1, -1, 1);
    controls.elements[index] = control;
}

// A text over a button
static __forceinline TextControl *new_text()
{
    TextControl *control = (TextControl *)allocate_cleared(sizeof(TextControl));
    return control ? control->construct() : 0;
}

static __forceinline TextControl *put_text(const WCHAR *text, unsigned flags, const RECT *place,
                                           MeshButton *button, int id)
{
    TextControl *control = new_text();
    control->make_text(text, flags, place, button->mesh_window, id, g_looks[LOOK_NAME]);
    return control;
}

// A button's meshes as they're looked at, or as the player turned them
static __forceinline void look_at(MeshButton *button, Mesh **meshes,
                                  const MeshPose *look)
{
    if (g_animbutton_useconsole)
        button->set_meshes(meshes, g_interface->get_part()->player->colour, g_animbutton_z,
                           g_animbutton_x, g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
    else {
        Player *player = g_interface->get_part()->player;
        if (look)
            button->set_meshes(meshes, player->colour, look->numbers[2], look->numbers[0],
                               look->numbers[1], look->numbers[3], look->numbers[4]);
        else
            button->set_meshes(meshes, player->colour, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// What a look's first state says of a kind, or 0 without the state
static __forceinline const int *values_or_none(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held) {
        found.let_go_called();
        return 0;
    }
    const int *values = found.held->values.of_kind(kind);
    found.let_go_called();
    return values;
}

TEXT_ELSEWHERE(g_part_name_text, destruct_part_name_text)
TEXT_ELSEWHERE(g_part_tip_text, destruct_part_tip_text)
extern "C" BYTE g_show_part_statics;

void ConstructionDialog::show_part(int column, unsigned row, WideText *name,
                                   WideText *cost, Mesh **meshes,
                                   const MeshPose *look)
{
    RECT place;
    place.left = (part_width - scaled(-4.0f)) * column + parts_place.left;
    place.right = part_width + place.left;
    place.top = (part_height - scaled(-8.0f)) * row + parts_place.top;
    place.bottom = part_height + place.top;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    button = button ? button->construct() : 0;
    button->make_mesh_button(0x90001003, &place, this, part_columns * row + column + 0x6980, 0);
    look_at(button, meshes, look);
    if (g_animbutton_useconsole)
        button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        button->set_turning(0.125f, 0.0f, 0.0f);
    add_control(part_buttons, (Button *)button);
    RECT text = { 0, 0, 0, 0 };
    button->place_inside_frame(&text);
    if (!parts_have_tips) {
        int line = g_looks[LOOK_NAME]->found_font(0)->line();
        text.bottom = text.top + line * 3;
        START_STATIC(g_part_name_text, g_show_part_statics, 2, destruct_part_name_text)
        g_part_name_text.ref(name);
        wrap_text(&g_part_name_text, text.right - text.left, g_looks[LOOK_NAME], -1, 0);
        TextControl *shown = new_text();
        shown->make_text(g_part_name_text.chars(), 0x9000000c, &text, button->mesh_window,
                         part_columns * row + 0x6a00 + column, g_looks[LOOK_NAME]);
        add_control(part_name_texts, (Control *)shown);
        RECT under = { 0, 0, 0, 0 };
        button->place_inside_frame(&under);
        under.top = under.bottom - line;
        TextControl *price = new_text();
        price->make_text(cost->chars(), 0x9000000c, &under, button->mesh_window,
                         part_columns * row + 0x6a80 + column, g_looks[LOOK_NAME]);
        part_cost_texts.add((Control *)price);
        return;
    }
    START_STATIC(g_part_tip_text, g_show_part_statics, 1, destruct_part_tip_text)
    g_part_tip_text.ref(name);
    wrap_text(&g_part_tip_text, (text.right - text.left) * 2, g_looks[LOOK_TIP], -1, 0);
    if (cost->buffer->length) {
        g_part_tip_text.append(L'\n');
        g_part_tip_text.append(cost->chars());
    }
    ControlTip *tip = (ControlTip *)allocate_cleared(sizeof(ControlTip));
    tip = tip ? tip->construct() : 0;
    tip->make_for_control(g_part_tip_text.chars(), button, 0, 0, 0);
    part_tips.add_window(tip);
}

TEXT_ELSEWHERE(g_shown_part_name_text, destruct_shown_part_name_text)
TEXT_ELSEWHERE(g_shown_part_count_text, destruct_shown_part_count_text)
extern "C" BYTE g_show_parts_from_statics;

void ConstructionDialog::show_parts_from(int column)
{
    START_STATIC(g_shown_part_name_text, g_show_parts_from_statics, 1, destruct_shown_part_name_text)
    START_STATIC(g_shown_part_count_text, g_show_parts_from_statics, 2, destruct_shown_part_count_text)
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    first_part_column = column;
    close_part_controls();
    int count = parts.count;
    int kind = part_kinds.elements[chosen_part_kind];
    for (int row = 0; row < 2; row++) {
        int i;
        if (part_columns * 2 < count) {
            if (!row)
                i = first_part_column;
            else {
                i = count / 2;
                if (count % 2)
                    i++;
                i += first_part_column;
            }
        } else
            i = part_columns * row;
        int last = part_columns - 1 + i;
        if (last >= count)
            last = count - 1;
        for (int at = 0; i <= last; i++, at++) {
            const MeshPose *look;
            if (kind == -1) {
                if (parts.elements[i] == -1) {
                    empty_text(g_shown_part_name_text);
                    look = 0;
                } else {
                    name_of(parts.elements[i], g_shown_part_name_text);
                    look = icon_meshes(parts.elements[i], meshes, 1);
                }
            } else {
                name_of(parts.elements[i], g_shown_part_name_text);
                look = entry_meshes(parts.elements[i], meshes, 1);
            }
            if (part_costs.elements[i] >= 0)
                format_wide(&g_shown_part_count_text, L"%d", part_costs.elements[i]);
            else
                empty_text(g_shown_part_count_text);
            show_part(at, row, &g_shown_part_name_text, &g_shown_part_count_text, meshes, look);
        }
    }
    drop_meshes(&meshes[9]);
}

void ConstructionDialog::make_kind_button(int index, WideText *name, int kind)
{
    RECT place = { 0, 0, 0, 0 };
    int height = g_looks[*values_or_none(g_looks[LOOK_BUTTON], 2)]->found_font_first(0)->line();
    place.left = kinds_place.left;
    if (kind >= 4 && kind <= 7)
        place.left += scaled(10.0f);
    int width = g_looks[LOOK_KIND]->width;
    place.right = kinds_place.right - (width < 0 ? -width : width) / 2;
    place.top = (height - scaled(-3.0f)) * index + kinds_place.top;
    place.bottom = place.top + height;
    Button *button = (Button *)allocate_cleared(sizeof(Button));
    button = button ? button->construct() : 0;
    button->make_by_text(name->chars(), 0x90000c09, &place, this, index + 0x6900, 0);
    add_control(kind_buttons, button);
    part_kinds.add_sized(kind);
}

TEXT_ELSEWHERE(g_part_kind_text, destruct_part_kind_text)
TEXT_ELSEWHERE(g_constructor_radio_chassis_in_designparts_text,
               destruct_constructor_radio_chassis_in_designparts_text)
TEXT_ELSEWHERE(g_constructor_radio_shield_in_designparts_1_text,
               destruct_constructor_radio_shield_in_designparts_1_text)
TEXT_ELSEWHERE(g_constructor_empty_slot_in_designparts_1_text,
               destruct_constructor_empty_slot_in_designparts_1_text)
TEXT_ELSEWHERE(g_constructor_empty_sub_slot_in_designparts_1_text,
               destruct_constructor_empty_sub_slot_in_designparts_1_text)
extern "C" BYTE g_list_part_kinds_statics;

void ConstructionDialog::list_part_kinds(const VehicleDesign *design)
{
    START_STATIC(g_part_kind_text, g_list_part_kinds_statics, 1, destruct_part_kind_text)
    int shown = 0;
    kind_buttons.close_all();
    if (part_kinds.count > 0)
        part_kinds.count = 0;
    if (shown_source == 2) {
        if (design->chassis != -1)
            name_of(design->chassis, g_part_kind_text);
        else {
            START_STATIC(g_constructor_radio_chassis_in_designparts_text, g_list_part_kinds_statics, 2,
                         destruct_constructor_radio_chassis_in_designparts_text)
            look_up(g_constructor_radio_chassis_in_designparts_text, "translateConstructorRadioChassis");
            g_part_kind_text.ref(&g_constructor_radio_chassis_in_designparts_text);
        }
        make_kind_button(shown++, &g_part_kind_text, -2);
    }
    if (design->chassis == -1)
        return;
    const ParameterValue *values = values_of(design->chassis);
    if (values[0x64 / 4].word != -1
        && (g_interface->get_part()->player->research->best_shield(values[0x64 / 4].word) != -1
            || design->shield != -1)) {
        if (design->shield != -1)
            name_of(values[0x64 / 4].word + design->shield, g_part_kind_text);
        else {
            START_STATIC(g_constructor_radio_shield_in_designparts_1_text, g_list_part_kinds_statics, 4,
                         destruct_constructor_radio_shield_in_designparts_1_text)
            look_up(g_constructor_radio_shield_in_designparts_1_text, "translateConstructorRadioShield");
            g_part_kind_text.ref(&g_constructor_radio_shield_in_designparts_1_text);
        }
        make_kind_button(shown++, &g_part_kind_text, -1);
    }
    for (int i = 0; i < 4; i++) {
        const VehicleDesign::Place *place = &design->places[i];
        if (!(place->place_flags & 1) || place->fitting & 0x40000000)
            continue;
        if (place->place_flags & 4)
            name_of(place->equipment, g_part_kind_text);
        else {
            START_STATIC(g_constructor_empty_slot_in_designparts_1_text, g_list_part_kinds_statics, 8,
                         destruct_constructor_empty_slot_in_designparts_1_text)
            look_up(g_constructor_empty_slot_in_designparts_1_text, "translateConstructorEmptySlot");
            format_wide(&g_part_kind_text, g_constructor_empty_slot_in_designparts_1_text.chars(), i + 1);
        }
        make_kind_button(shown++, &g_part_kind_text, i);
        if (place->place_flags & 2) {
            if (place->place_flags & 8)
                name_of(place->entry_in_equipment, g_part_kind_text);
            else {
                START_STATIC(g_constructor_empty_sub_slot_in_designparts_1_text, g_list_part_kinds_statics,
                             0x10, destruct_constructor_empty_sub_slot_in_designparts_1_text)
                look_up(g_constructor_empty_sub_slot_in_designparts_1_text,
                        "translateConstructorEmptySubSlot");
                format_wide(&g_part_kind_text, g_constructor_empty_sub_slot_in_designparts_1_text.chars(), i
                            + 1);
            }
            make_kind_button(shown++, &g_part_kind_text, i + 4);
        }
    }
}

TEXT_ELSEWHERE(g_changed_part_name_text, destruct_changed_part_name_text)
TEXT_ELSEWHERE(g_constructor_radio_shield_in_designparts_2_text,
               destruct_constructor_radio_shield_in_designparts_2_text)
TEXT_ELSEWHERE(g_empty_slot_text, destruct_empty_slot_text)
TEXT_ELSEWHERE(g_constructor_empty_slot_in_designparts_2_text,
               destruct_constructor_empty_slot_in_designparts_2_text)
TEXT_ELSEWHERE(g_second_sub_slot_text, destruct_second_sub_slot_text)
TEXT_ELSEWHERE(g_constructor_empty_sub_slot_in_designparts_2_text,
               destruct_constructor_empty_sub_slot_in_designparts_2_text)
TEXT_ELSEWHERE(g_third_sub_slot_text, destruct_third_sub_slot_text)
TEXT_ELSEWHERE(g_constructor_empty_sub_slot_in_designparts_3_text,
               destruct_constructor_empty_sub_slot_in_designparts_3_text)
extern "C" BYTE g_design_changed_statics;

// Whether something is in every place a design has
static __forceinline int whole(const VehicleDesign &design)
{
    if (design.chassis == -1)
        return 0;
    for (int i = 0; i < 4; i++)
        if (design.places[i].place_flags & 1 && !(design.places[i].place_flags & 4))
            return 0;
    return 1;
}

// places: the kinds of parts are others now; dropped: what was in the
// equipment's own place is out
void ConstructionDialog::design_changed(int kind, int places, int dropped)
{
    START_STATIC(g_changed_part_name_text, g_design_changed_statics, 1, destruct_changed_part_name_text)
    if (places) {
        list_part_kinds(&shown_design);
        chosen_part_kind = place_of(part_kinds, kind);
        if (chosen_part_kind >= 0 && chosen_part_kind <= kind_buttons.count)
            kind_buttons.elements[chosen_part_kind]->set_checked(1);
    } else if (kind == -1) {
        if (shown_design.shield != -1) {
            name_of((values_of(shown_design.chassis)[0x64 / 4].word & 0xffff0000) + shown_design.shield,
                    g_changed_part_name_text);
            kind_buttons.elements[chosen_part_kind]->set_text(&g_changed_part_name_text);
        } else {
            START_STATIC(g_constructor_radio_shield_in_designparts_2_text, g_design_changed_statics, 2,
                         destruct_constructor_radio_shield_in_designparts_2_text)
            look_up(g_constructor_radio_shield_in_designparts_2_text, "translateConstructorRadioShield");
            kind_buttons.elements[chosen_part_kind]->set_text(&g_constructor_radio_shield_in_designparts_2_text);
        }
    } else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].equipment != -1) {
            name_of(shown_design.places[kind].equipment, g_changed_part_name_text);
            kind_buttons.elements[chosen_part_kind]->set_text(&g_changed_part_name_text);
        } else {
            START_STATIC(g_empty_slot_text, g_design_changed_statics, 4, destruct_empty_slot_text)
            START_STATIC(g_constructor_empty_slot_in_designparts_2_text, g_design_changed_statics, 8,
                         destruct_constructor_empty_slot_in_designparts_2_text)
            look_up(g_constructor_empty_slot_in_designparts_2_text, "translateConstructorEmptySlot");
            format_wide(&g_empty_slot_text, g_constructor_empty_slot_in_designparts_2_text.chars(), kind + 1);
            kind_buttons.elements[chosen_part_kind]->set_text(&g_empty_slot_text);
        }
        if (dropped) {
            START_STATIC(g_second_sub_slot_text, g_design_changed_statics, 0x10,
                         destruct_second_sub_slot_text)
            START_STATIC(g_constructor_empty_sub_slot_in_designparts_2_text, g_design_changed_statics, 0x20,
                         destruct_constructor_empty_sub_slot_in_designparts_2_text)
            look_up(g_constructor_empty_sub_slot_in_designparts_2_text, "translateConstructorEmptySubSlot");
            format_wide(&g_second_sub_slot_text, g_constructor_empty_sub_slot_in_designparts_2_text.chars(),
                        kind + 1);
            kind_buttons.elements[chosen_part_kind + 1]->set_text(&g_second_sub_slot_text);
        }
    } else {
        if (shown_design.places[kind - 4].entry_in_equipment != -1) {
            name_of(shown_design.places[kind - 4].entry_in_equipment, g_changed_part_name_text);
            kind_buttons.elements[chosen_part_kind]->set_text(&g_changed_part_name_text);
        } else {
            START_STATIC(g_third_sub_slot_text, g_design_changed_statics, 0x40, destruct_third_sub_slot_text)
            START_STATIC(g_constructor_empty_sub_slot_in_designparts_3_text, g_design_changed_statics, 0x80,
                         destruct_constructor_empty_sub_slot_in_designparts_3_text)
            look_up(g_constructor_empty_sub_slot_in_designparts_3_text, "translateConstructorEmptySubSlot");
            format_wide(&g_third_sub_slot_text, g_constructor_empty_sub_slot_in_designparts_3_text.chars(),
                        kind - 3);
            kind_buttons.elements[chosen_part_kind]->set_text(&g_third_sub_slot_text);
        }
    }
    if (kind == -2) {
        if (shown_design.chassis != -1) {
            name_of(shown_design.chassis, g_changed_part_name_text);
            Control *name = (Control *)control(0x6029);
            if (name)
                name->set_text(&g_changed_part_name_text);
        } else {
            WideText none;
            none.init();
            Control *name = (Control *)control(0x6029);
            if (name)
                name->set_text(&none);
            none.release();
        }
    } else if (!kind && !is_for_buildings) {
        PlayerResearch::make_design_name(&shown_design);
        Control *name = (Control *)control(0x6029);
        if (name)
            name->set_text(&shown_design.design_name);
    }
    show_design(kind != -1);
    can_add = 0;
    can_change = 0;
    int makes_unit = 0;
    add_button->set_shown(0);
    change_button->set_shown(0);
    if (is_for_buildings) {
        if (!makes(&changed_object_record, shown_design)) {
            can_change = 1;
            refresh_change_buttons();
        }
    } else if (shown_source == 2) {
        if (whole(shown_design)) {
            makes_unit = 1;
            can_add = 1;
            refresh_change_buttons();
        }
    } else if (whole(shown_design)) {
        makes_unit = 1;
        Control *name = (Control *)control(0x6029);
        if (name)
            name->get_text(&shown_design.design_name);
        int script = ((ComboBox *)control(0x602a))->list->chosen_line();
        if (script != -1)
            shown_design.script_id = scripts.elements[script];
        else
            shown_design.script_id = g_no_guid;
        ProductionRecord *record =
            g_interface->get_part()->player->research->record_by_id(chosen_record_id);
        if (record && !makes(record, shown_design)) {
            can_add = 1;
            refresh_change_buttons();
            can_change = 1;
            refresh_change_buttons();
        }
    }
    if (is_for_buildings)
        return;
    if (makes_unit) {
        ProductionRecord record;
        record.construct_from_design(&shown_design);
        int weapon, b;
        int unit = kind_of_record(&record, &weapon, &b);
        if (unit != script_unit_kind || weapon != script_has_weapon || b != script_flies) {
            script_unit_kind = unit;
            script_has_weapon = weapon;
            script_flies = b;
            list_scripts(g_no_guid);
        }
        record.destruct_called();
        return;
    }
    script_has_weapon = 13;
    script_flies = 13;
    script_unit_kind = -1;
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->edit->set_text_called(g_empty_wide_text);
    }
    if (scripts.count > 0)
        scripts.count = 0;
}

TEXT_ELSEWHERE(g_unit_design_name_text, destruct_unit_design_name_text)
extern "C" BYTE g_show_unit_design_statics;

// The unit to change shown: what it has, and its design
void ConstructionDialog::show_unit_design(MapObject *object)
{
    START_STATIC(g_unit_design_name_text, g_show_unit_design_statics, 1, destruct_unit_design_name_text)
    if (!object)
        return;
    shown_source = 1;
    hold(g_designed_object, object);
    {
        ProductionRecord record;
        changed_object_record = *record.construct_from_unit((CActive *)object);
        record.destruct_called();
    }
    {
        VehicleDesign design;
        design.construct_from_record(&changed_object_record);
        shown_design = design;
        design.design_name.release();
    }
    list_part_kinds(&shown_design);
    chosen_part_kind = -1;
    show_design_picture(&shown_design);
    int cost, time, hit_points, shield, armour, speed;
    get_record_values(&changed_object_record, &cost, &time, &hit_points, &shield, &armour, &speed);
    int damage, range, shoots_at_air, ammunition, mines;
    g_interface->get_part()->player->research->get_record_weapon_values(&changed_object_record, &damage, &range, &shoots_at_air, &ammunition, &mines);
    show_protection_text(1, hit_points, shield, armour, speed);
    show_weapon_text(1, damage, range, shoots_at_air, ammunition, mines);
    show_cost(1, 0);
    show_time(0, -1);
    name_of(g_designed_object->entry_id, g_unit_design_name_text);
    Control *name = (Control *)control(0x6028);
    if (name) {
        name->set_shown(5);
        name->set_text(&g_unit_design_name_text);
    }
    can_add = 0;
    can_change = 0;
    add_button->set_shown(0);
    change_button->set_shown(0);
    close_part_controls();
    changes_record = 0;
    changed_record_id = -1;
    {
        VehicleDesign empty;
        original_design.assign(empty.construct());
        empty.design_name.release();
    }
    if (part_kinds.count > 0)
        choose_kind(part_kinds.elements[0]);
}

// --- the models' buttons -----------------------------------------------------------------

extern "C" int g_shows_building_numbers;  // whether the models' numbers are shown

TEXT_ELSEWHERE(g_model_name_text, destruct_model_name_text)
TEXT_ELSEWHERE(g_model_tip_text, destruct_model_tip_text)
TEXT_ELSEWHERE(g_building_no_power_in_designparts_2_text, destruct_building_no_power_in_designparts_2_text)
TEXT_ELSEWHERE(g_building_disabled_in_designparts_2_text, destruct_building_disabled_in_designparts_2_text)
TEXT_ELSEWHERE(g_building_no_power_in_designparts_1_text, destruct_building_no_power_in_designparts_1_text)
TEXT_ELSEWHERE(g_building_disabled_in_designparts_1_text, destruct_building_disabled_in_designparts_1_text)
TEXT_ELSEWHERE(g_interface_our_base_prefix_in_designparts_text,
               destruct_interface_our_base_prefix_in_designparts_text)
TEXT_ELSEWHERE(g_building_state_upgrading_in_designparts_2_text,
               destruct_building_state_upgrading_in_designparts_2_text)
extern "C" BYTE g_show_model_statics;

// How whole it is, as a bar: two of them, with a shield's bar over it, and alone
static __forceinline void add_life_bars(ConstructionDialog *dialog, int index, int hp,
                                        int shield, const RECT &place, MeshButton *button,
                                        RECT &text, ProgressBar *&bar)
{
    bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
    bar = bar ? bar->construct() : 0;
    int inset = scaled(-2.0f);
    text.left = place.left - inset;
    if (dialog->parts_have_tips)
        text.top = place.top - inset;
    else
        text.top = inset - g_looks[LOOK_BAR]->height + place.bottom;
    text.right = (place.right - place.left) * 2 / 3 + text.left;
    text.bottom = g_looks[LOOK_BAR]->height + text.top;
    bar->make_progress_bar(shield >= 0 ? 0x80800000 : 0x90800000, &text, button->mesh_window,
                           index + 0x6d80, g_looks[LOOK_BAR]);
    bar->set_range(0, 100);
    bar->set_value(hp);
    add_control(dialog->model_hit_point_bars, bar);

    bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
    bar = bar ? bar->construct() : 0;
    inset = scaled(-2.0f);
    text.left = place.left - inset;
    if (!dialog->parts_have_tips)
        text.top = inset - g_looks[LOOK_BAR]->height + place.bottom;
    else if (dialog->shows_shields)
        text.top = g_looks[LOOK_SHIELD_BAR]->height - inset * 2 + place.top;
    else
        text.top = place.top - inset;
    text.right = (place.right - place.left) * 2 / 3 + text.left;
    text.bottom = g_looks[LOOK_BAR]->height + text.top;
    bar->make_progress_bar(shield < 0 ? 0x80800000 : 0x90800000, &text, button->mesh_window,
                           dialog->models_across + 0x6d80 + index, g_looks[LOOK_BAR]);
    bar->set_range(0, 100);
    bar->set_value(hp);
    add_control(dialog->model_lone_hit_point_bars, bar);
}

// The number of the group it's in
static __forceinline void add_number(ConstructionDialog *dialog, int index, int number, int base,
                                     MeshButton *button, RECT &text)
{
    if (number != -1 && g_shows_building_numbers) {
        if (base) {
            START_STATIC(g_interface_our_base_prefix_in_designparts_text, g_show_model_statics, 0x40,
                         destruct_interface_our_base_prefix_in_designparts_text)
            look_up(g_interface_our_base_prefix_in_designparts_text, "translateInterfaceOurBasePrefix");
            format_wide(&g_model_name_text, L"%s%d", g_interface_our_base_prefix_in_designparts_text.chars(),
                        number);
        } else
            format_wide(&g_model_name_text, L"%d", number);
    } else
        empty_text(g_model_name_text);
    add_control(dialog->model_number_texts, (Control *)put_text(g_model_name_text.chars(), 0x90000002, &text,
                                               button, index + 0x6c00));
}

void ConstructionDialog::show_model(int index, WideText *name, int number, int base, int a,
                                    int b, unsigned kept, int changed, int hp, int shield,
                                    Mesh **meshes, const MeshPose *look)
{
    RECT place;
    place.left = (model_width - scaled(-4.0f)) * index + models_place.left;
    place.top = models_place.top;
    place.right = model_width + place.left;
    place.bottom = models_place.bottom;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    button = button ? button->construct() : 0;
    button->make_mesh_button(0x90001003, &place, this, index + 0x6b00, 0);
    look_at(button, meshes, look);
    if (g_animbutton_useconsole)
        button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        button->set_turning(is_for_buildings ? 0.1f : 0.125f, 0.0f, 0.0f);
    add_control(model_button_list, (Button *)button);
    button->place_inside_frame(&place);
    int line = g_looks[LOOK_NAME]->found_font_called(0)->line();
    RECT text = { 0, 0, 0, 0 };
    START_STATIC(g_model_name_text, g_show_model_statics, 1, destruct_model_name_text)
    if (!parts_have_tips) {
        g_model_name_text.ref(name);
        int lines = wrap_text(&g_model_name_text, text.right - text.left, g_looks[LOOK_NAME], -1,
                              0);
        if (lines > 2)
            lines = 3;
        text.left = place.left;
        text.right = place.right;
        text.top = place.top;
        text.bottom = place.top + lines * line;
        add_control(model_name_texts, (Control *)put_text(g_model_name_text.chars(), 0x9000000c, &text,
                                                          button, index + 0x6b80));
        text.left = place.left;
        text.right = place.right;
        text.top = place.top + lines * line;
        text.bottom = text.top + line;
        if (a || b) {
            START_STATIC(g_building_no_power_in_designparts_1_text, g_show_model_statics, 0x10,
                         destruct_building_no_power_in_designparts_1_text)
            look_up(g_building_no_power_in_designparts_1_text, "translateBuildingNoPower");
            g_model_name_text.ref(&g_building_no_power_in_designparts_1_text);
        } else if (kept) {
            START_STATIC(g_building_disabled_in_designparts_1_text, g_show_model_statics, 0x20,
                         destruct_building_disabled_in_designparts_1_text)
            look_up(g_building_disabled_in_designparts_1_text, "translateBuildingDisabled");
            g_model_name_text.ref(&g_building_disabled_in_designparts_1_text);
        } else
            empty_text(g_model_name_text);
        add_control(model_condition_texts, (Control *)put_text(g_model_name_text.chars(), 0x9000000c, &text,
                                                               button, index + 0x6c80));
    } else {
        START_STATIC(g_model_tip_text, g_show_model_statics, 2, destruct_model_tip_text)
        g_model_tip_text.ref(name);
        wrap_text(&g_model_tip_text, (place.right - place.left) * 2, g_looks[LOOK_TIP], -1, 0);
        WideText state;
        state.init();
        if (a || b) {
            START_STATIC(g_building_no_power_in_designparts_2_text, g_show_model_statics, 4,
                         destruct_building_no_power_in_designparts_2_text)
            look_up(g_building_no_power_in_designparts_2_text, "translateBuildingNoPower");
            state.ref(&g_building_no_power_in_designparts_2_text);
        } else if (kept) {
            START_STATIC(g_building_disabled_in_designparts_2_text, g_show_model_statics, 8,
                         destruct_building_disabled_in_designparts_2_text)
            look_up(g_building_disabled_in_designparts_2_text, "translateBuildingDisabled");
            state.ref(&g_building_disabled_in_designparts_2_text);
        }
        if (state.buffer->length) {
            g_model_tip_text.append(L'\n');
            g_model_tip_text.append(state.chars());
        }
        ControlTip *tip = (ControlTip *)allocate_cleared(sizeof(ControlTip));
        tip = tip ? tip->construct() : 0;
        tip->make_for_control(g_model_tip_text.chars(), button, 0, 0, 0);
        model_tips.add_window(tip);
        state.release();
    }
    text.right = place.right;
    text.left = place.right - (place.right - place.left) / 4;
    text.bottom = place.bottom;
    text.top = place.bottom - line;
    add_number(this, index, number, base, button, text);
    text.left = place.left;
    text.top = place.top;
    text.right = (place.right - place.left) * 3 / 4 + place.left;
    text.bottom = place.bottom;
    if (!parts_have_tips) {
        if (shows_hit_points && g_looks[LOOK_BAR])
            text.bottom += scaled(-2.0f) - g_looks[LOOK_BAR]->height;
        if (shows_shields && g_looks[LOOK_SHIELD_BAR] && shield >= 0)
            text.bottom = text.bottom - g_looks[LOOK_SHIELD_BAR]->height + scaled(-2.0f);
    }
    text.top = text.bottom - line;
    if (changed) {
        START_STATIC(g_building_state_upgrading_in_designparts_2_text, g_show_model_statics, 0x80,
                     destruct_building_state_upgrading_in_designparts_2_text)
        look_up(g_building_state_upgrading_in_designparts_2_text, "translateBuildingStateUpgrading");
        g_model_name_text.ref(&g_building_state_upgrading_in_designparts_2_text);
    } else
        empty_text(g_model_name_text);
    add_control(model_state_texts, (Control *)put_text(g_model_name_text.chars(), 0x9000000c, &text,
                                                       button, index + 0x6d00));
    ProgressBar *bar;
    if (shows_hit_points && g_looks[LOOK_BAR]) {
        add_life_bars(this, index, hp, shield, place, button, text, bar);
    }
    if (shows_shields && g_looks[LOOK_SHIELD_BAR]
        && (!shows_hit_points || g_looks[LOOK_BAR])) {
        bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
        bar = bar ? bar->construct() : 0;
        int inset = scaled(-2.0f);
        text.left = place.left - inset;
        if (parts_have_tips)
            text.top = place.top - inset;
        else {
            int under = shows_hit_points ? g_looks[LOOK_BAR]->height - inset : 0;
            text.top = inset - g_looks[LOOK_SHIELD_BAR]->height - under + place.bottom;
        }
        text.right = (place.right - place.left) * 2 / 3 + text.left;
        text.bottom = g_looks[LOOK_SHIELD_BAR]->height + text.top;
        bar->make_progress_bar(shield < 0 ? 0x80800000 : 0x90800000, &text, button->mesh_window,
                               index + 0x6e00, g_looks[LOOK_SHIELD_BAR]);
        bar->set_range(0, 100);
        if (shield >= 0)
            bar->set_value(shield);
        model_shield_bars.add(bar);
    }
}

// --- a record shown -------------------------------------------------------------------

void ConstructionDialog::show_record(int id)
{
    ProductionRecord *record = g_interface->get_part()->player->research->record_by_id(id);
    if (!record)
        return;
    shown_source = 3;
    chosen_record_id = id;
    {
        VehicleDesign design;
        design.construct_from_record(record);
        shown_design = design;
        design.design_name.release();
    }
    list_part_kinds(&shown_design);
    chosen_part_kind = -1;
    show_design_picture(&shown_design);
    int cost, time, hit_points, shield, armour, speed;
    get_record_values(record, &cost, &time, &hit_points, &shield, &armour, &speed);
    int damage, range, shoots_at_air, ammunition, mines;
    g_interface->get_part()->player->research->get_record_weapon_values(record, &damage, &range, &shoots_at_air, &ammunition, &mines);
    show_protection_text(1, hit_points, shield, armour, speed);
    show_weapon_text(1, damage, range, shoots_at_air, ammunition, mines);
    show_cost(1, cost);
    show_time(1, time);
    Control *name = (Control *)control(0x6029);
    if (name)
        name->set_text(&shown_design.design_name);
    can_add = 0;
    can_change = 0;
    add_button->set_shown(0);
    change_button->set_shown(0);
    script_unit_kind = kind_of_record(record, &script_has_weapon, &script_flies);
    list_scripts(shown_design.script_id);
    close_part_controls();
    changes_record = 0;
    changed_record_id = -1;
    {
        VehicleDesign empty;
        original_design = *empty.construct();
        empty.design_name.release();
    }
    if (part_kinds.count > 0)
        choose_kind(part_kinds.elements[0]);
}

// --- the unit changed --------------------------------------------------------------------

extern "C" CommandArray g_design_commands; // the orders to change
extern "C" void destruct_design_commands();
extern "C" BYTE g_change_unit_to_design_statics;

static __forceinline void empty_orders()
{
    if (g_design_commands.count > 0) {
        CountedObject **element = (CountedObject **)g_design_commands.elements;
        for (int count = g_design_commands.count; count; count--, element++)
            ((ArrayElement *)element)->deleting_destructor(0);
        g_design_commands.count = 0;
    }
}

// An order to change what's in a place: what it does is in bits, 1 the
// equipment, 2 what's in the equipment's own place
// What's put there is looked up once the command is made
static __forceinline UnitCommand *change_place(int bits, int place, const int &equipment,
                                               const int &upper, CountedObject *unit)
{
    UnitCommand *command = make_command(0x157);
    command->parameters[0] = bits;
    command->parameters[1] = place;
    command->entry = equipment;
    command->second_entry = upper;
    hold(command->target_object, unit);
    return command;
}

// The unit, and those of the same make that are marked with it, ordered to
// become what the design is
void ConstructionDialog::change_unit_to_design()
{
    ProductionRecord record;
    record.construct();
    CountedObject *unit = 0;
    if (!(g_change_unit_to_design_statics & 1)) {
        g_change_unit_to_design_statics |= 1;
        start_array(g_design_commands);
        atexit(destruct_design_commands);
    }
    empty_orders();
    if (g_designed_object) {
        int count = g_dialog_objects.count + 1;
        for (int i = 0; i < count; i++) {
            if (i == 0) {
                hold(unit, (CountedObject *)g_designed_object);
                record = changed_object_record;
            } else {
                hold(unit, g_dialog_objects.elements[i - 1]);
                ProductionRecord made;
                record = *made.construct_from_unit((CActive *)g_dialog_objects.elements[i - 1]);
                made.destruct_called();
            }
            if (shown_design.shield != record.shield) {
                UnitCommand *command = make_command(0x158);
                command->parameter = shown_design.shield;
                hold(command->target_object, unit);
                add(&g_design_commands, command);
                release(command);
            }
            for (int place = 0; place < 4; place++) {
                const VehicleDesign::Place &wanted = shown_design.places[place];
                UnitCommand *command;
                if (wanted.equipment == record.places[place].equipment) {
                    if (wanted.entry_in_equipment == record.places[place].entry_in_equipment)
                        continue;
                    command = change_place(2, place, wanted.entry_in_equipment, -1, unit);
                } else if (wanted.equipment == -1)
                    command = change_place(0, place, -1, -1, unit);
                else if (wanted.entry_in_equipment != record.places[place].entry_in_equipment
                         && wanted.entry_in_equipment != -1)
                    command = change_place(3, place, wanted.equipment, wanted.entry_in_equipment, unit);
                else
                    command = change_place(1, place, wanted.equipment, -1, unit);
                add(&g_design_commands, command);
                release(command);
            }
        }
        g_interface->give_commands(&g_design_commands);
        empty_orders();
        release(unit);
    }
    record.destruct_called();
}

// What an entry costs in the place of another: half if they're of one group
static __forceinline unsigned price(int id, int instead)
{
    unsigned cost = values_of(id)[0x10 / 4].word;
    return (id ^ instead) & 0xffff0000 ? cost : cost >> 1;
}

int ConstructionDialog::change_cost()
{
    int cost = 0;
    ProductionRecord record;
    record.construct();
    int count = g_dialog_objects.count + 1;
    for (int i = 0; i < count; i++) {
        if (i == 0)
            record = changed_object_record;
        else {
            // The others cost nothing if the first doesn't
            if (cost == 0) {
                record.destruct_called();
                return 0;
            }
            ProductionRecord made;
            record = *made.construct_from_unit((CActive *)g_dialog_objects.elements[i - 1]);
            made.destruct_called();
        }
        if (record.shield != shown_design.shield && shown_design.shield != -1) {
            unsigned group = values_of(record.product)[0x64 / 4].word;
            int had = record.shield != -1
                          ? values_of((group & 0xffff0000) + record.shield)[0].word : 0;
            cost += values_of((group & 0xffff0000) + shown_design.shield)[0].word - had;
        }
        for (int place = 0; place < 4; place++) {
            int id = shown_design.places[place].equipment;
            if (record.places[place].equipment != id && id != -1)
                cost += price(id, record.places[place].equipment);
            id = shown_design.places[place].entry_in_equipment;
            if (record.places[place].entry_in_equipment != id && id != -1)
                cost += price(id, record.places[place].entry_in_equipment);
        }
    }
    record.destruct_called();
    return cost;
}

// Numbers added at another array's end (MFC's Append)
static __forceinline void append_words(NumberArray &to, const SortedNumberArray &from)
{
    int index = to.count;
    to.set_size_called(index + from.count, -1, 1);
    int *word = &to.elements[index];
    const int *other = (const int *)from.elements;
    for (int count = from.count; count; count--)
        *word++ = *other++;
}

void ConstructionDialog::list_parts_of_kind(int kind)
{
    PlayerResearch *research = g_interface->get_part()->player->research;
    NumberArray &parts = this->parts;
    if (parts.count > 0)
        parts.count = 0;
    NumberArray &costs = part_costs;
    if (costs.count > 0)
        costs.count = 0;
    if (kind == -2) {
        // The chassis, the ships only if there's water to sail on
        append_words(parts, research->best_entries[0]);
        append_words(parts, research->best_entries[2]);
        for (int level = 0; level < 4; level++) {
            if (g_levels[level] && g_levels[level]->header.liquid == 1) {
                append_words(parts, research->best_entries[1]);
                break;
            }
        }
        int count = parts.count;
        for (int i = 0; i < count; i++)
            costs.add_sized(values_of(parts.elements[i])[0x10 / 4].word);
    } else if (kind == -1) {
        const ParameterValue *values = values_of(shown_design.chassis);
        unsigned shields = values[0x64 / 4].word;
        int best = research->best_shield(shields);
        if (best != -1) {
            best &= 0xffff;
            if ((unsigned)best > (unsigned)values[0x68 / 4].word)
                best = values[0x68 / 4].word;
        }
        int first;
        if (is_for_buildings == 1) {
            if (best < changed_object_record.shield)
                best = changed_object_record.shield;
            first = changed_object_record.shield != -1 ? changed_object_record.shield : 0;
        } else
            first = 0;
        int had = 0;
        if (is_for_buildings == 1 && changed_object_record.shield != -1)
            had = values_of((shields & 0xffff0000) + changed_object_record.shield)[0].word;
        for (int i = first; i <= best; i++) {
            int id = (shields & 0xffff0000) + i;
            parts.add_sized(id);
            int cost = values_of(id)[0].word - had;
            if (cost == 0)
                cost = -1;
            costs.add_sized(cost);
        }
    } else {
        int now = -1;
        unsigned fits;
        if (kind >= 0 && kind <= 3) {
            fits = shown_design.places[kind].fitting;
            if (is_for_buildings == 1)
                now = changed_object_record.places[kind].equipment;
        } else {
            fits = shown_design.places[kind - 4].fitting_in_equipment;
            if (is_for_buildings == 1)
                now = changed_object_record.places[kind - 4].entry_in_equipment;
        }
        research->list_fitting_equipment(fits, &parts);
        int count = parts.count;
        for (int i = 0; i < count; i++) {
            int id = parts.elements[i];
            unsigned cost = values_of(id)[0x10 / 4].word;
            if (id == now)
                costs.add_sized(-1);
            else if (!((id ^ now) & 0xffff0000))
                costs.add_sized(cost >> 1);
            else
                costs.add_sized(cost);
        }
    }
}

// --- its texts ------------------------------------------------------------------------

TEXT_ELSEWHERE(g_protection_text, destruct_protection_text)
TEXT_ELSEWHERE(g_protection_line_text, destruct_protection_line_text)
TEXT_ELSEWHERE(g_constructor_hp_text, destruct_constructor_hp_text)
TEXT_ELSEWHERE(g_constructor_shield_text, destruct_constructor_shield_text)
TEXT_ELSEWHERE(g_constructor_armour_text, destruct_constructor_armour_text)
TEXT_ELSEWHERE(g_constructor_speed_text, destruct_constructor_speed_text)
extern "C" BYTE g_show_protection_text_statics;

// A line with a number added to a text, unless the number is -1
#define ADD_LINE(whole, line, form, guard, bit, destroyed, key, value)          \
    if (value != -1) {                                                          \
        if (!first)                                                             \
            whole.append(L'\n');                                                \
        first = 0;                                                              \
        START_STATIC(form, guard, bit, destroyed)                               \
        look_up(form, key);                                                     \
        format_wide(&line, form.buffer->text, value);                          \
        whole.append(line.buffer->text);                                        \
    }

void ConstructionDialog::show_protection_text(int shown, int hit_points, int shield, int armour, int speed)
{
    if (!shown) {
        protection_text->set_shown(0);
        return;
    }
    protection_text->set_shown(5);
    START_STATIC(g_protection_text, g_show_protection_text_statics, 1, destruct_protection_text)
    START_STATIC(g_protection_line_text, g_show_protection_text_statics, 2, destruct_protection_line_text)
    g_protection_text.assign(g_empty_wide_text);
    int first = 1;
    ADD_LINE(g_protection_text, g_protection_line_text, g_constructor_hp_text, g_show_protection_text_statics,
             4, destruct_constructor_hp_text,
             "translateConstructorHP", hit_points)
    ADD_LINE(g_protection_text, g_protection_line_text, g_constructor_shield_text,
             g_show_protection_text_statics, 8, destruct_constructor_shield_text,
             "translateConstructorShield", shield)
    ADD_LINE(g_protection_text, g_protection_line_text, g_constructor_armour_text,
             g_show_protection_text_statics, 0x10, destruct_constructor_armour_text,
             "translateConstructorArmour", armour)
    ADD_LINE(g_protection_text, g_protection_line_text, g_constructor_speed_text,
             g_show_protection_text_statics, 0x20, destruct_constructor_speed_text,
             "translateConstructorSpeed", speed)
    protection_text->set_text(&g_protection_text);
}

TEXT_ELSEWHERE(g_weapon_text, destruct_weapon_text)
TEXT_ELSEWHERE(g_weapon_line_text, destruct_weapon_line_text)
TEXT_ELSEWHERE(g_shoot_to_air_text, destruct_shoot_to_air_text)
TEXT_ELSEWHERE(g_constructor_damage_text, destruct_constructor_damage_text)
TEXT_ELSEWHERE(g_constructor_range_text, destruct_constructor_range_text)
TEXT_ELSEWHERE(g_constructor_shoot_to_air_yes_text, destruct_constructor_shoot_to_air_yes_text)
TEXT_ELSEWHERE(g_constructor_shoot_to_air_no_text, destruct_constructor_shoot_to_air_no_text)
TEXT_ELSEWHERE(g_constructor_to_air_text, destruct_constructor_to_air_text)
TEXT_ELSEWHERE(g_constructor_ammo_text, destruct_constructor_ammo_text)
STATIC_TEXT(g_constructor_ammo_miner_text, destruct_constructor_ammo_miner_text)
extern "C" BYTE g_show_weapon_text_statics, g_show_weapon_text_statics_2;

void ConstructionDialog::show_weapon_text(int shown, int damage, int range, int shoots_at_air, int ammunition, int mines)
{
    if (!shown) {
        weapon_text->set_shown(0);
        return;
    }
    weapon_text->set_shown(5);
    START_STATIC(g_weapon_text, g_show_weapon_text_statics, 1, destruct_weapon_text)
    START_STATIC(g_weapon_line_text, g_show_weapon_text_statics, 2, destruct_weapon_line_text)
    START_STATIC(g_shoot_to_air_text, g_show_weapon_text_statics, 4, destruct_shoot_to_air_text)
    g_weapon_text.assign(g_empty_wide_text);
    int first = 1;
    ADD_LINE(g_weapon_text, g_weapon_line_text, g_constructor_damage_text, g_show_weapon_text_statics, 8,
             destruct_constructor_damage_text,
             "translateConstructorDamage", damage)
    ADD_LINE(g_weapon_text, g_weapon_line_text, g_constructor_range_text, g_show_weapon_text_statics, 0x10,
             destruct_constructor_range_text,
             "translateConstructorRange", range)
    if (shoots_at_air != -1) {
        if (!first)
            g_weapon_text.append(L'\n');
        first = 0;
        if (shoots_at_air) {
            START_STATIC(g_constructor_shoot_to_air_yes_text, g_show_weapon_text_statics, 0x20,
                         destruct_constructor_shoot_to_air_yes_text)
            look_up(g_constructor_shoot_to_air_yes_text, "translateConstructorShootToAirYes");
            g_shoot_to_air_text.ref(&g_constructor_shoot_to_air_yes_text);
        } else {
            START_STATIC(g_constructor_shoot_to_air_no_text, g_show_weapon_text_statics, 0x40,
                         destruct_constructor_shoot_to_air_no_text)
            look_up(g_constructor_shoot_to_air_no_text, "translateConstructorShootToAirNo");
            g_shoot_to_air_text.ref(&g_constructor_shoot_to_air_no_text);
        }
        START_STATIC(g_constructor_to_air_text, g_show_weapon_text_statics, 0x80,
                     destruct_constructor_to_air_text)
        look_up(g_constructor_to_air_text, "translateConstructorToAir");
        format_wide(&g_weapon_line_text, g_constructor_to_air_text.buffer->text,
                    g_shoot_to_air_text.buffer->text);
        g_weapon_text.append(g_weapon_line_text.buffer->text);
    }
    if (ammunition != -1 && mines != -1) {
        if (!first)
            g_weapon_text.append(L'\n');
        START_STATIC(g_constructor_ammo_miner_text, g_show_weapon_text_statics_2, 1,
                     destruct_constructor_ammo_miner_text)
        look_up(g_constructor_ammo_miner_text, "translateConstructorAmmoMiner");
        format_wide(&g_weapon_line_text, g_constructor_ammo_miner_text.buffer->text, ammunition, mines);
        g_weapon_text.append(g_weapon_line_text.buffer->text);
    } else if (ammunition != -1 || mines != -1) {
        if (!first)
            g_weapon_text.append(L'\n');
        START_STATIC(g_constructor_ammo_text, g_show_weapon_text_statics_2, 2, destruct_constructor_ammo_text)
        look_up(g_constructor_ammo_text, "translateConstructorAmmo");
        format_wide(&g_weapon_line_text, g_constructor_ammo_text.buffer->text, ammunition != -1 ? ammunition : mines);
        g_weapon_text.append(g_weapon_line_text.buffer->text);
    }
    weapon_text->set_text(&g_weapon_text);
}

// --- the panels' tips ------------------------------------------------------------------

// The tips of the panels' pages turned on, the page shown's only, or off and
// closed: while a dialog is over them
extern "C" void __stdcall show_panel_tips(int shown)
{
    for (int panel = 0; panel < 2; panel++) {
        TabControl *tabs;
        if (panel == 0) {
            if (!g_selection_panel)
                continue;
            tabs = (TabControl *)g_selection_panel->control(0x210d);
        } else {
            ProductionPanel *other = g_production_panel;
            if (!other)
                continue;
            tabs = other->page_tabs;
            if (shown)
                other->make_page_tips();
            else
                CLOSE_TIPS(other->tab_tips)
        }
        if (!tabs)
            continue;
        Dialog *page;
        for (int i = 0; (page = tabs->page(i)) != 0; i++) {
            int on = shown ? tabs->current() == page : 0;
            if (page->class_bits() == 1) {
                SelectionPage *selected = (SelectionPage *)page;
                selected->turn_tips(on);
                selected->turn_picture_tip(on);
                selected->turn_bars_tips(on);
                if (shown)
                    selected->make_tab_tips();
                else
                    CLOSE_TIPS(selected->tab_tips)
            } else
                ((ItemPage *)page)->turn_tips(on);
        }
    }
}

// --- the records' pages -------------------------------------------------------------------

TEXT_ELSEWHERE(g_tab_production_land_long_in_designparts_text,
               destruct_tab_production_land_long_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_land_short_in_designparts_text,
               destruct_tab_production_land_short_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_water_long_in_designparts_text,
               destruct_tab_production_water_long_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_water_short_in_designparts_text,
               destruct_tab_production_water_short_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_air_long_in_designparts_text,
               destruct_tab_production_air_long_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_air_short_in_designparts_text,
               destruct_tab_production_air_short_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_military_long_in_designparts_text,
               destruct_tab_production_military_long_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_military_short_in_designparts_text,
               destruct_tab_production_military_short_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_civil_long_in_designparts_text,
               destruct_tab_production_civil_long_in_designparts_text)
TEXT_ELSEWHERE(g_tab_production_civil_short_in_designparts_text,
               destruct_tab_production_civil_short_in_designparts_text)
extern "C" BYTE g_make_production_page_in_designparts_statics,
g_make_production_page_in_designparts_statics_2;

// A kind's two names
#define NAMES(a, bit_a, destroyed_a, key_a, b, bit_b, destroyed_b, key_b, guard) \
    START_STATIC(a, guard, bit_a, destroyed_a)                                  \
    START_STATIC(b, guard, bit_b, destroyed_b)                                  \
    if (!a.buffer->length) {                                                    \
        look_up_text(&a, key_a);                                                \
        look_up_text(&b, key_b);                                                \
    }                                                                           \
    name.ref(&a);                                                               \
    name_short.ref(&b);

int ProductionItemPage::make_production_page(TabControl *tabs, int index, unsigned kinds)
{
    WideText name, name_short;
    name.init();
    name_short.init();
    switch (kinds) {
    case 1:
        NAMES(g_tab_production_land_long_in_designparts_text, 1,
              destruct_tab_production_land_long_in_designparts_text, "translateTabProductionLandLong",
              g_tab_production_land_short_in_designparts_text, 2,
              destruct_tab_production_land_short_in_designparts_text, "translateTabProductionLandShort",
              g_make_production_page_in_designparts_statics)
        break;
    case 2:
        NAMES(g_tab_production_water_long_in_designparts_text, 4,
              destruct_tab_production_water_long_in_designparts_text, "translateTabProductionWaterLong",
              g_tab_production_water_short_in_designparts_text, 8,
              destruct_tab_production_water_short_in_designparts_text, "translateTabProductionWaterShort",
              g_make_production_page_in_designparts_statics)
        break;
    case 4:
        NAMES(g_tab_production_air_long_in_designparts_text, 0x10,
              destruct_tab_production_air_long_in_designparts_text, "translateTabProductionAirLong",
              g_tab_production_air_short_in_designparts_text, 0x20,
              destruct_tab_production_air_short_in_designparts_text, "translateTabProductionAirShort",
              g_make_production_page_in_designparts_statics)
        break;
    case 0x10:
        NAMES(g_tab_production_military_long_in_designparts_text, 0x40,
              destruct_tab_production_military_long_in_designparts_text, "translateTabProductionMilitaryLong",
              g_tab_production_military_short_in_designparts_text,
              0x80, destruct_tab_production_military_short_in_designparts_text,
              "translateTabProductionMilitaryShort", g_make_production_page_in_designparts_statics)
        break;
    case 0x20:
        NAMES(g_tab_production_civil_long_in_designparts_text, 1,
              destruct_tab_production_civil_long_in_designparts_text, "translateTabProductionCivilLong",
              g_tab_production_civil_short_in_designparts_text, 2,
              destruct_tab_production_civil_short_in_designparts_text, "translateTabProductionCivilShort",
              g_make_production_page_in_designparts_statics_2)
        break;
    }
    int made = make_item_page(tabs, index, &name, &name_short);
    record_kinds = kinds;
    refill();
    name_short.release();
    name.release();
    return made;
}

STATIC_TEXT(g_production_record_text, destruct_production_record_text)
STATIC_TEXT(g_constructor_predefined_sign_text, destruct_constructor_predefined_sign_text)
extern "C" BYTE g_refill_statics;

void ProductionItemPage::refill()
{
    START_STATIC(g_production_record_text, g_refill_statics, 1, destruct_production_record_text)
    START_STATIC(g_constructor_predefined_sign_text, g_refill_statics, 2,
                 destruct_constructor_predefined_sign_text)
    first_after_filling = first_item;
    begin_filling();
    if (record_ids.count > 0)
        record_ids.count = 0;
    look_up(g_constructor_predefined_sign_text, "translateConstructorPredefinedSign");
    Level *level = g_interface->get_shown_level();
    // The records by their kinds
    ProductionRecordArray *military = record_kinds & 0x10
        ? &g_interface->get_part()->player->research->records[0] : 0;
    ProductionRecordArray *civil = record_kinds & 0x20
        ? &g_interface->get_part()->player->research->records[1] : 0;
    ProductionRecordArray *ships = record_kinds & 2
        ? &g_interface->get_part()->player->research->records[2] : 0;
    for (int list = 0; list < 3; list++) {
        ProductionRecordArray *records = list == 0 ? military : list == 1 ? civil : ships;
        if (!records)
            continue;
        int count = records->count;
        for (int i = 0; i < count; i++) {
            if (!(record_kinds & records->elements[i].kind_flags))
                continue;
            record_ids.add(records->elements[i].record_id);
            g_production_record_text.ref(&records->elements[i].record_name);
            if (level) {
                if (g_interface->is_later_record(&records->elements[i])) {
                    WideText tip, second;
                    tip.init();
                    second.init();
                    add_item(&g_production_record_text, &second, &g_constructor_predefined_sign_text, &tip,
                             -1, -1);
                    second.destroy();
                    tip.release();
                } else {
                    WideText tip, third, second;
                    tip.init();
                    third.init();
                    second.init();
                    add_item(&g_production_record_text, &second, &third, &tip, -1, -1);
                    second.destroy();
                    third.destroy();
                    tip.release();
                }
            } else {
                WideText tip, third, second;
                tip.init();
                third.init();
                second.init();
                add_item(&g_production_record_text, &second, &third, &tip, -1, -1);
                second.destroy();
                third.destroy();
                tip.release();
            }
        }
    }
    finish_filling();
}

int ProductionItemPage::own_has_third_text()
{
    return g_interface->get_shown_level() != 0;
}

int ProductionItemPage::own_item_pressed(int index, int twice)
{
    ConstructionDialog *dialog = (ConstructionDialog *)(parent() ? parent()->outermost_called()
                                                                : this);
    int id = record_ids.elements[index];
    if (dialog->chosen_model != -1)
        ((ProductionItemPage *)dialog->kind_tabs->page(dialog->record_page))
            ->press_item(dialog->chosen_model, 0);
    int page;
    Dialog *other;
    for (page = 0; (other = dialog->kind_tabs->page(page)) != 0; page++)
        if (other == this)
            break;
    if (!other)
        page = -1;
    ((ProductionItemPage *)dialog->kind_tabs->page(page))->press_item(index, 1);
    dialog->chosen_model = index;
    dialog->record_page = page;
    dialog->show_record(id);
    return 1;
}

float ProductionItemPage::own_turning_speed(int index)
{
    return g_production_turning_speed;
}

const MeshPose *ProductionItemPage::own_get_item_meshes(int index, Mesh **meshes)
{
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->record_by_id(record_ids.elements[index]);
    if (record)
        return load_record_meshes(record, meshes, 1);
    return 0;
}

int ProductionItemPage::record_at(int index)
{
    return index < record_ids.count ? record_ids.elements[index] : -1;
}
