// The designs of the dialog that makes and changes units (src/dialog.h's
// ConstructionDialog): one put together from parts, shown with its cost, its time
// and what its equipment adds up to, and added to the player's records or put
// in the place of one. Its rows of parts and models are in
// src/construction.cpp.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "state.h"
#include "unit.h"
#include "unitbase.h"
#include "widgets.h"
#include "designstart.h"
#include "objectkind.h"
#include "ninemeshes.h"

static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata

// What it changes, kept while it's open
extern "C" MapObject *g_designed_object;

extern "C" const MeshPose *__stdcall load_record_meshes(const ProductionRecord *record,
                                                        Mesh **meshes, int page);
// The scripts of a kind of unit: their ids and their names
extern "C" void __stdcall sort_scripts(unsigned kind, int weapon, int flies, IdArray *ids,
                                       WideTextArrayInUse *names);

// A mesh held: let go of
struct HeldModelMesh {
    void let_go();

    Mesh *mesh;
};

// An array's elements made, and unmade (the compiler's helpers)
extern "C" void __stdcall call_for_elements(void *elements, unsigned size, int count,
                                            void (HeldCounted::*make)());
extern "C" void __stdcall destruct_elements_by(void *elements, unsigned size, int count,
                                               void (HeldModelMesh::*unmake)());

// The second, from the last down
extern "C" void __stdcall destruct_elements_by(void *elements, unsigned size, int count,
                                               void (HeldModelMesh::*unmake)())
{
    BYTE *element = (BYTE *)elements + size * count;
    while (--count >= 0) {
        element -= size;
        (((HeldModelMesh *)element)->*unmake)();
    }
}

void HeldModelMesh::let_go()
{
    if (mesh)
        mesh->release_reference();
}

// The guards of the functions' own static strings, and arrays
extern "C" BYTE g_list_scripts_statics, g_refresh_change_buttons_statics, g_show_time_statics;

static __forceinline const ParameterValue *values_of(int id)
{
    return g_parameters.values(id);
}

// --- the texts let go of at exit ---------------------------------------------------
//
// The strings of functions that aren't ours yet; the others are beside theirs
STATIC_TEXT(DAT_00780dc4, FUN_004fde30)
STATIC_TEXT(DAT_00780dc8, FUN_004fde60)
STATIC_TEXT(g_building_state_upgrading_in_designparts_2_text,
            destruct_building_state_upgrading_in_designparts_2_text)
STATIC_TEXT(g_interface_our_base_prefix_in_designparts_text,
            destruct_interface_our_base_prefix_in_designparts_text)
STATIC_TEXT(g_building_disabled_in_designparts_1_text, destruct_building_disabled_in_designparts_1_text)
STATIC_TEXT(g_building_no_power_in_designparts_1_text, destruct_building_no_power_in_designparts_1_text)
STATIC_TEXT(g_building_disabled_in_designparts_2_text, destruct_building_disabled_in_designparts_2_text)
STATIC_TEXT(g_building_no_power_in_designparts_2_text, destruct_building_no_power_in_designparts_2_text)
STATIC_TEXT(g_model_tip_text, destruct_model_tip_text)
STATIC_TEXT(g_model_name_text, destruct_model_name_text)
STATIC_TEXT(g_building_state_upgrading_in_designparts_1_text,
            destruct_building_state_upgrading_in_designparts_1_text)
STATIC_TEXT(g_part_name_text, destruct_part_name_text)
STATIC_TEXT(g_part_tip_text, destruct_part_tip_text)
STATIC_TEXT(g_constructor_empty_sub_slot_in_designparts_3_text,
            destruct_constructor_empty_sub_slot_in_designparts_3_text)
STATIC_TEXT(g_third_sub_slot_text, destruct_third_sub_slot_text)
STATIC_TEXT(g_constructor_empty_sub_slot_in_designparts_2_text,
            destruct_constructor_empty_sub_slot_in_designparts_2_text)
STATIC_TEXT(g_second_sub_slot_text, destruct_second_sub_slot_text)
STATIC_TEXT(g_constructor_empty_slot_in_designparts_2_text,
            destruct_constructor_empty_slot_in_designparts_2_text)
STATIC_TEXT(g_empty_slot_text, destruct_empty_slot_text)
STATIC_TEXT(g_constructor_radio_shield_in_designparts_2_text,
            destruct_constructor_radio_shield_in_designparts_2_text)
STATIC_TEXT(g_changed_part_name_text, destruct_changed_part_name_text)
STATIC_TEXT(g_unit_design_name_text, destruct_unit_design_name_text)
STATIC_TEXT(g_shown_model_name_text, destruct_shown_model_name_text)
STATIC_TEXT(g_shown_part_count_text, destruct_shown_part_count_text)
STATIC_TEXT(g_shown_part_name_text, destruct_shown_part_name_text)
STATIC_TEXT(g_constructor_empty_sub_slot_in_designparts_1_text,
            destruct_constructor_empty_sub_slot_in_designparts_1_text)
STATIC_TEXT(g_constructor_empty_slot_in_designparts_1_text,
            destruct_constructor_empty_slot_in_designparts_1_text)
STATIC_TEXT(g_constructor_radio_shield_in_designparts_1_text,
            destruct_constructor_radio_shield_in_designparts_1_text)
STATIC_TEXT(g_constructor_radio_chassis_in_designparts_text,
            destruct_constructor_radio_chassis_in_designparts_text)
STATIC_TEXT(g_part_kind_text, destruct_part_kind_text)
STATIC_TEXT(g_constructor_speed_text, destruct_constructor_speed_text)
STATIC_TEXT(g_constructor_armour_text, destruct_constructor_armour_text)
STATIC_TEXT(g_constructor_shield_text, destruct_constructor_shield_text)
STATIC_TEXT(g_constructor_hp_text, destruct_constructor_hp_text)
STATIC_TEXT(g_protection_line_text, destruct_protection_line_text)
STATIC_TEXT(g_protection_text, destruct_protection_text)
STATIC_TEXT(g_constructor_ammo_text, destruct_constructor_ammo_text)
STATIC_TEXT(g_constructor_to_air_text, destruct_constructor_to_air_text)
STATIC_TEXT(g_constructor_shoot_to_air_no_text, destruct_constructor_shoot_to_air_no_text)
STATIC_TEXT(g_constructor_shoot_to_air_yes_text, destruct_constructor_shoot_to_air_yes_text)
STATIC_TEXT(g_constructor_range_text, destruct_constructor_range_text)
STATIC_TEXT(g_constructor_damage_text, destruct_constructor_damage_text)
STATIC_TEXT(g_shoot_to_air_text, destruct_shoot_to_air_text)
STATIC_TEXT(g_weapon_line_text, destruct_weapon_line_text)
STATIC_TEXT(g_weapon_text, destruct_weapon_text)
STATIC_TEXT(g_tab_production_civil_short_in_designparts_text,
            destruct_tab_production_civil_short_in_designparts_text)
STATIC_TEXT(g_tab_production_civil_long_in_designparts_text,
            destruct_tab_production_civil_long_in_designparts_text)
STATIC_TEXT(g_tab_production_military_short_in_designparts_text,
            destruct_tab_production_military_short_in_designparts_text)
STATIC_TEXT(g_tab_production_military_long_in_designparts_text,
            destruct_tab_production_military_long_in_designparts_text)
STATIC_TEXT(g_tab_production_air_short_in_designparts_text,
            destruct_tab_production_air_short_in_designparts_text)
STATIC_TEXT(g_tab_production_air_long_in_designparts_text,
            destruct_tab_production_air_long_in_designparts_text)
STATIC_TEXT(g_tab_production_water_short_in_designparts_text,
            destruct_tab_production_water_short_in_designparts_text)
STATIC_TEXT(g_tab_production_water_long_in_designparts_text,
            destruct_tab_production_water_long_in_designparts_text)
STATIC_TEXT(g_tab_production_land_short_in_designparts_text,
            destruct_tab_production_land_short_in_designparts_text)
STATIC_TEXT(g_tab_production_land_long_in_designparts_text,
            destruct_tab_production_land_long_in_designparts_text)

// --- a design ----------------------------------------------------------------------

VehicleDesign *VehicleDesign::assign(const VehicleDesign *other)
{
    *this = *other;
    return this;
}

void ConstructionDialog::show_design_picture(const VehicleDesign *design)
{
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    ProductionRecord record;
    const MeshPose *look = load_record_meshes(record.construct_from_design(design), meshes, 0);
    record.destruct_called();
    if (g_animbutton_useconsole) {
        PlayerPart *part = g_interface->get_part();
        design_picture->set_meshes(meshes, part->player->colour, g_animbutton_z, g_animbutton_x,
                                   g_animbutton_y,
                                   g_animbutton_alpha, g_animbutton_beta);
    } else if (look) {
        PlayerPart *part = g_interface->get_part();
        design_picture->set_meshes(meshes, part->player->colour, look->numbers[2], look->numbers[0],
                                   look->numbers[1], look->numbers[3], look->numbers[4]);
    } else {
        PlayerPart *part = g_interface->get_part();
        design_picture->set_meshes(meshes, part->player->colour, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    drop_meshes(&meshes[9]);
}

// 256 over one of its values, which by the three bits its kind of weapon has
int ConstructionDialog::repair_rate(const ParameterValue *values)
{
    switch (values[0x98 / 4].word >> 3 & 7) {
    case 0:
    case 1:
        if (values[0x7c / 4].word > 0)
            return 0x100 / values[0x7c / 4].word;
        return 0;
    case 2:
        if (values[0x90 / 4].word > 0)
            return 0x100 / values[0x90 / 4].word;
        if (values[0x8c / 4].word > 0)
            return 0x100 / values[0x8c / 4].word;
        return 0;
    case 3:
    case 4:
    case 5:
        if (values[0x94 / 4].word > 0)
            return 0x100 / values[0x94 / 4].word;
        return 0;
    }
    return 0;
}

void ConstructionDialog::get_record_values(ProductionRecord *record, int *cost, int *time, int *hit_points, int *shield,
                                           int *armour, int *speed)
{
    PlayerResearch::add_up_costs(record);
    *cost = record->cost;
    *time = record->build_ticks;
    if (record->product != -1) {
        const ParameterValue *values = values_of(record->product);
        *hit_points = values[0x38 / 4].word;
        if (values[0x64 / 4].word != -1) {
            if (record->shield != -1)
                *shield = values_of((values[0x64 / 4].word & 0xffff0000) + record->shield)[1].word;
            else
                *shield = 0;
        } else
            *shield = -1;
        *armour = values[0x40 / 4].word;
        if ((values[0].word & OBJECT_VEHICLE) == OBJECT_VEHICLE)
            *speed = repair_rate(values);
        else
            *speed = -1;
    } else {
        *hit_points = 0;
        *shield = -1;
        *armour = 0;
        *speed = is_for_buildings ? -1 : 0;
    }
}

int ConstructionDialog::chosen_part_of_kind(int kind)
{
    if (kind == -2) {
        if (shown_design.chassis != -1)
            return place_of(parts, shown_design.chassis);
    } else if (kind == -1) {
        if (shown_design.shield != -1) {
            int shield = (values_of(shown_design.chassis)[0x64 / 4].word & 0xffff0000)
                + shown_design.shield;
            return place_of(parts, shield);
        }
    } else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].equipment != -1)
            return place_of(parts, shown_design.places[kind].equipment);
    } else {
        if (shown_design.places[kind - 4].entry_in_equipment != -1)
            return place_of(parts, shown_design.places[kind - 4].entry_in_equipment);
    }
    return -1;
}

// The design shown: its picture, what it costs, how long it takes, and what
// its equipment adds up to
void ConstructionDialog::show_design(int picture)
{
    if (picture) {
        if (shown_design.chassis != -1)
            show_design_picture(&shown_design);
        else {
            Mesh *meshes[9];
            memset(meshes, 0, sizeof meshes);
            PlayerPart *part = g_interface->get_part();
            design_picture->set_meshes(meshes, part->player->colour, g_animbutton_z, g_animbutton_x,
                                       g_animbutton_y,
                                       g_animbutton_alpha, g_animbutton_beta);
            drop_meshes(&meshes[9]);
        }
    }
    ProductionRecord record;
    record.construct_from_design(&shown_design);
    int cost, time;
    int hit_points, shield, armour, speed;
    get_record_values(&record, &cost, &time, &hit_points, &shield, &armour, &speed);
    int damage, range, shoots_at_air, ammunition, mines;
    PlayerPart *part = g_interface->get_part();
    part->player->research->get_record_weapon_values(&record, &damage, &range, &shoots_at_air, &ammunition,
                                                     &mines);
    if (is_for_buildings == 0) {
        show_protection_text(1, hit_points, shield, armour, speed);
        show_weapon_text(1, damage, range, shoots_at_air, ammunition, mines);
        show_cost(1, cost);
        show_time(1, time);
    } else {
        cost = change_cost();
        show_protection_text(1, hit_points, shield, armour, speed);
        show_weapon_text(1, damage, range, shoots_at_air, ammunition, mines);
        show_cost(1, cost);
        show_time(0, -1);
    }
    record.destruct_called();
}

STATIC_TEXT(g_constructor_radio_chassis_in_designstart_text,
            destruct_constructor_radio_chassis_in_designstart_text)

void ConstructionDialog::start_empty_design()
{
    start_design();
}

// --- a part chosen, and taken out ---------------------------------------------------

void ConstructionDialog::choose_part(int part)
{
    chosen_part = part;
    NumberArray *kinds = &part_kinds;
    int kind = kinds->elements[chosen_part_kind];
    int id = parts.elements[part];
    int places = 0;
    int dropped = 0;
    if (kind == -2) {
        places = 1;
        ProductionRecord record;
        record.construct();
        record.product = id;
        VehicleDesign design;
        shown_design = *design.construct_from_record(&record);
        design.design_name.release();
        record.destruct_called();
    } else if (kind == -1)
        shown_design.shield = id & 0xffff;
    else if (kind >= 0 && kind <= 3) {
        shown_design.places[kind].equipment = id;
        shown_design.places[kind].place_flags |= 4;
        const ParameterValue *values = values_of(id);
        shown_design.places[kind].fitting_in_equipment = values[0x40 / 4].word;
        if (!values[0x40 / 4].word) {
            if (shown_design.places[kind].place_flags & 2) {
                shown_design.places[kind].place_flags &= ~0xa;
                shown_design.places[kind].entry_in_equipment = -1;
                places = 1;
            }
        } else if (!(shown_design.places[kind].place_flags & 2)) {
            shown_design.places[kind].place_flags |= 2;
            places = 1;
        } else if (shown_design.places[kind].place_flags & 8
                   && !masks_match(values[0x40 / 4].word,
                                   values_of(shown_design.places[kind].entry_in_equipment)[0x3c / 4].word)) {
            dropped = 1;
            shown_design.places[kind].place_flags &= ~8;
            shown_design.places[kind].entry_in_equipment = -1;
        }
    } else {
        int place = kind - 4;
        shown_design.places[place].entry_in_equipment = id;
        shown_design.places[place].place_flags |= 8;
    }
    design_changed(kind, places, dropped);
}

void ConstructionDialog::take_part_out()
{
    if (chosen_part == -1)
        return;
    int kind = part_kinds.elements[chosen_part_kind];
    int places = 0;
    if (kind == -2) {
        places = 1;
        ProductionRecord record;
        record.construct();
        VehicleDesign design;
        shown_design = *design.construct_from_record(&record);
        design.design_name.release();
        record.destruct_called();
    } else if (kind == -1)
        shown_design.shield = -1;
    else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].fitting & 0x80000000)
            return;
        shown_design.places[kind].equipment = -1;
        shown_design.places[kind].place_flags &= ~4;
        shown_design.places[kind].fitting_in_equipment = 0;
        if (shown_design.places[kind].place_flags & 2) {
            places = 1;
            shown_design.places[kind].place_flags &= ~0xa;
            shown_design.places[kind].entry_in_equipment = -1;
        }
    } else {
        int place = kind - 4;
        shown_design.places[place].entry_in_equipment = -1;
        shown_design.places[place].place_flags &= ~8;
    }
    design_changed(kind, places, 0);
    if (chosen_part != -1) {
        int button = button_of_part(chosen_part);
        if (button != -1)
            part_buttons.elements[button]->set_checked(0);
        chosen_part = -1;
    }
}

// --- the records ---------------------------------------------------------------------

// The page of a record's bits shown
void ConstructionDialog::show_page_of_record(ProductionRecord *record)
{
    int index = 0;
    unsigned kind = PlayerResearch::list_flags_of_record(record);
    ProductionItemPage *page;
    for (; (page = (ProductionItemPage *)kind_tabs->page(index)) != 0; index++) {
        if (page->record_kinds & 0x10 && kind & 0x10 && (kind & 0xf) != 2
            || page->record_kinds & 0x20 && kind & 0x20 && (kind & 0xf) != 2
            || page->record_kinds & 2 && (kind & 0xf) == 2) {
            show_page(index);
            return;
        }
    }
}

// A script's id copied, word by word
struct IdWords {
    DWORD field_0, field_4, field_8, field_c;

    __forceinline IdWords &operator=(const IdWords &other)
    {
        field_0 = other.field_0;
        field_4 = other.field_4;
        field_8 = other.field_8;
        field_c = other.field_c;
        return *this;
    }
};

// Whether the design is still the record's: if not, it can be added or
// change it
void ConstructionDialog::check_design_changed()
{
    if (is_for_buildings != 0 || shown_source != 3 || can_change && can_add || shown_design.chassis == -1)
        return;
    for (int i = 0; i < 4; i++)
        if (shown_design.places[i].place_flags & 1 && !(shown_design.places[i].place_flags & 4))
            return;
    Control *name = (Control *)control(0x6029);
    if (name)
        name->get_text(&shown_design.design_name);
    int script = ((ComboBox *)control(0x602a))->list->selection();
    if (script != -1)
        shown_design.script_id = scripts.elements[script];
    else
        shown_design.script_id = g_no_guid;
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->record_by_id(chosen_record_id);
    if (!record)
        return;
    if (!makes(record, shown_design)) {
        can_add = 1;
        refresh_change_buttons();
        can_change = 1;
        refresh_change_buttons();
    }
}

// The design made a record: added, or the one that's the same but for its
// name changed
void ConstructionDialog::add_design_to_records()
{
    Control *control = (Control *)this->control(0x6029);
    if (control)
        control->get_text(&shown_design.design_name);
    int script = ((ComboBox *)this->control(0x602a))->list->chosen_line();
    if (script != -1)
        *(IdWords *)&shown_design.script_id = *(const IdWords *)&scripts.elements[script];
    else
        *(IdWords *)&shown_design.script_id = *(const IdWords *)&g_no_guid;
    if (shown_source == 3 && chosen_record_id != -1) {
        PlayerPart *part = g_interface->get_part();
        ProductionRecord *old = part->player->research->record_by_id(chosen_record_id);
        if (old) {
            WideText name;
            int same = name_of_record(&name, old)->is(shown_design.design_name.chars());
            name.release();
            if (same)
                PlayerResearch::make_design_name(&shown_design);
        }
    }
    ProductionRecord record;
    ProductionRecord *known = g_interface->get_part()->player->get_research()->record_like_design(
        &shown_design);
    record.construct_from_design(&shown_design);
    if (known) {
        record.record_id = known->record_id;
        WideText name;
        int same = name_of_record(&name, &record)->is(record.record_name.chars());
        name.release();
        if (!same) {
            g_interface->send_record_changed(&record);
            changes_record = 1;
            changed_record_id = known->record_id;
            VehicleDesign empty;
            original_design = *empty.construct();
            empty.design_name.release();
            control = (Control *)this->control(0x6029);
            if (control)
                control->set_text(&record.record_name);
        }
    } else
        g_interface->send_record_added(&record);
    show_page_of_record(&record);
    record.destruct_called();
    start_design();
}

// The record chosen changed to the design, which is new from then on
void ConstructionDialog::change_record_to_design()
{
    Control *control = (Control *)this->control(0x6029);
    if (control)
        control->get_text(&shown_design.design_name);
    int script = ((ComboBox *)this->control(0x602a))->list->chosen_line();
    if (script != -1)
        *(IdWords *)&shown_design.script_id = *(const IdWords *)&scripts.elements[script];
    else
        *(IdWords *)&shown_design.script_id = *(const IdWords *)&g_no_guid;
    if (chosen_record_id != -1) {
        PlayerPart *part = g_interface->get_part();
        ProductionRecord *old = part->player->research->record_by_id(chosen_record_id);
        if (old) {
            WideText name;
            int same = name_of_record(&name, old)->is(shown_design.design_name.chars());
            name.release();
            if (same)
                PlayerResearch::make_design_name(&shown_design);
        }
    }
    ProductionRecord record;
    record.construct_from_design(&shown_design);
    record.record_id = chosen_record_id;
    g_interface->send_record_changed(&record);
    changes_record = 1;
    changed_record_id = chosen_record_id;
    VehicleDesign empty;
    original_design = *empty.construct();
    empty.design_name.release();
    record.destruct_called();
}

void ConstructionDialog::press_add()
{
    if (chosen_model == -1)
        return;
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->record_by_id(chosen_record_id);
    if (!record)
        return;
    g_interface->switch_later_record_of_race(record);
    ProductionItemPage *page;
    for (int i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->refill();
    page = (ProductionItemPage *)kind_tabs->page(record_page);
    page->press_item(chosen_model, 1);
    show_chosen_page();
    page = (ProductionItemPage *)kind_tabs->page(record_page);
    int item = chosen_model;
    if (!page->shown(item)) {
        if (item < page->first_item) {
            page->start_from(item);
            page->refresh_arrows();
        } else {
            page->start_from(item - page->items_shown + 1);
            page->refresh_arrows();
        }
    }
    page->arrows();
}

// A record found in the pages, its page shown and it chosen
void ConstructionDialog::choose_record_in_pages(int id)
{
    ProductionItemPage *page;
    for (int i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++) {
        int item = place_of(*(const NumberArray *)&page->record_ids, id);
        if (item == -1)
            continue;
        if (chosen_model != -1) {
            if (is_for_buildings == 0 && record_page != -1
                && chosen_model < ((ProductionItemPage *)kind_tabs->page(record_page))->record_ids.count) {
                ((ProductionItemPage *)kind_tabs->page(record_page))->press_item(chosen_model, 0);
            }
            chosen_model = -1;
            record_page = -1;
        }
        chosen_model = item;
        record_page = i;
        show_chosen_page();
        page->press_item(chosen_model, 1);
        if (!page->shown(chosen_model)) {
            if (chosen_model < page->first_item) {
                page->start_from(chosen_model);
                page->refresh_arrows();
            } else
                page->scroll_to_item(chosen_model - page->items_shown + 1);
        }
        page->refresh_arrows();
        show_record(id);
        return;
    }
}

// --- emptied -------------------------------------------------------------------------

void ConstructionDialog::clear_design_shown()
{
    kind_buttons.close_all();
    if (part_kinds.count > 0)
        part_kinds.count = 0;
    chosen_part_kind = -1;
    close_part_controls();
    chosen_part = -1;
    first_part_column = 0;
    if (chosen_model != -1) {
        if (is_for_buildings == 0)
            ((ProductionItemPage *)kind_tabs->page(record_page))->press_item(chosen_model, 0);
        else if (model_shown(chosen_model))
            model_button_list.elements[chosen_model - first_model]->set_checked(0);
        chosen_model = -1;
        record_page = -1;
    }
    chosen_record_id = -1;
    script_unit_kind = -1;
    script_has_weapon = 13;
    script_flies = 13;
    show_protection_text(1, 0, 0, 0, is_for_buildings ? -1 : 0);
    show_weapon_text(0, -1, -1, -1, -1, -1);
    show_cost(1, 0);
    show_time(is_for_buildings ? -1 : 1, -1);
    can_add = 0;
    can_change = 0;
    add_button->set_shown(0);
    change_button->set_shown(0);
    {
        WideText text;
        text.init();
        show_state(0, text);
        drop_text(text);
    }
    {
        WideText text;
        text.init();
        Control *control = (Control *)this->control(0x6029);
        if (control)
            control->set_text(&text);
        drop_text(text);
    }
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->edit->set_text_called(g_empty_wide_text);
    }
    if (scripts.count > 0)
        scripts.count = 0;
    {
        Mesh *meshes[9];
        call_for_elements(meshes, sizeof *meshes, 9, &HeldCounted::construct);
        PlayerPart *part = g_interface->get_part();
        design_picture->set_meshes(meshes, part->player->colour, g_animbutton_z, g_animbutton_x,
                                   g_animbutton_y,
                                   g_animbutton_alpha, g_animbutton_beta);
        destruct_elements_by(meshes, sizeof *meshes, 9, &HeldModelMesh::let_go);
    }
    clear(g_designed_object, g_null_object_pages);
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++)
            FUN_00497010(element);
        g_dialog_objects.count = 0;
    }
    {
        ProductionRecord record;
        changed_object_record = *record.construct();
        record.destruct_called();
    }
    shown_source = 0;
    {
        VehicleDesign empty;
        shown_design.assign(empty.construct());
        empty.design_name.release();
    }
    changes_record = 0;
    changed_record_id = -1;
    {
        VehicleDesign empty;
        original_design.assign(empty.construct());
        empty.design_name.release();
    }
}

// --- the picture's place, and an array ------------------------------------------------

// A picture's square in the middle of a room, and what's left and right of it
void ConstructionDialog::split_picture_room(const RECT *room, RECT *left, RECT *middle, RECT *right)
{
    int size = room->bottom - 2 * -(int)(g_screen_scale * -8.0f) - room->top;
    middle->left = room->left + (room->right - room->left) / 2 - size / 2;
    middle->right = middle->left + size;
    middle->top = room->top - (int)(g_screen_scale * -8.0f);
    middle->bottom = room->bottom - (int)(g_screen_scale * 8.0f);
    left->left = room->left - (int)(g_screen_scale * -8.0f);
    left->right = middle->left - (int)(g_screen_scale * 15.0f);
    left->top = middle->top;
    left->bottom = middle->bottom;
    right->left = middle->right - (int)(g_screen_scale * -15.0f);
    right->right = room->right - (int)(g_screen_scale * 8.0f);
    right->top = middle->top;
    right->bottom = middle->bottom;
}

extern "C" CommandArray g_design_commands;  // let go of when the game ends

extern "C" void destruct_design_commands()
{
    set_vftable(&g_design_commands, &CommandArrayBase::vftable);
    if (g_design_commands.elements) {
        Reference *gone = (Reference *)g_design_commands.elements;
        int count = g_design_commands.count;
        if (count)
            for (; count; count--, gone++)
                gone->destroy();
        deallocate(g_design_commands.elements);
        g_design_commands.elements = 0;
    }
    set_vftable(&g_design_commands, &ArrayRoot::vftable);
}

// --- the scripts ---------------------------------------------------------------------

extern "C" WideTextArrayInUse g_design_command_names;  // their names

extern "C" void destruct_design_command_names()
{
    g_design_command_names.destruct();
}

static __forceinline void empty_names()
{
    if (g_design_command_names.count > 0) {
        destruct_strings(g_design_command_names.elements, g_design_command_names.count);
        g_design_command_names.count = 0;
    }
}

void ConstructionDialog::list_scripts(GUID script)
{
    if (!(g_list_scripts_statics & 1)) {
        g_list_scripts_statics |= 1;
        g_design_command_names.elements = 0;
        g_design_command_names.count = g_design_command_names.room = g_design_command_names.grow_by = 0;
        set_vftable(&g_design_command_names, &WideTextArrayInUse::vftable);
        atexit(destruct_design_command_names);
    }
    empty_names();
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->edit->set_text_called(g_empty_wide_text);
    }
    IdArray *scripts = &this->scripts;
    if (scripts->count > 0)
        scripts->count = 0;
    sort_scripts(script_unit_kind, script_has_weapon, script_flies, scripts, &g_design_command_names);
    g_interface->ignore_script_names(scripts, &g_design_command_names);
    ComboBox *shown = (ComboBox *)control(0x602a);
    int count = g_design_command_names.count;
    for (int n = 0; n < count; n++) {
        ComboList *lines = shown->list;
        lines->add_line(lines->texts.count, g_design_command_names.elements[n].chars(), 0);
    }
    if (count > 0) {
        if (script == g_no_guid)
            shown->select_line(0);
        else {
            int i;
            for (i = 0; i < count; i++)
                if (this->scripts.elements[i] == script)
                    break;
            if (i < count)
                shown->select_line(i);
            else
                shown->select_line(-1);
        }
    }
    empty_names();
}

STATIC_TEXT(g_constructor_add_to_list_in_design_1_text, destruct_constructor_add_to_list_in_design_1_text)
STATIC_TEXT(g_constructor_update_in_design_1_text, destruct_constructor_update_in_design_1_text)
STATIC_TEXT(g_constructor_add_to_list_in_design_2_text, destruct_constructor_add_to_list_in_design_2_text)
STATIC_TEXT(g_constructor_update_in_design_2_text, destruct_constructor_update_in_design_2_text)

void ConstructionDialog::refresh_change_buttons()
{
    add_button->set_shown(0);
    change_button->set_shown(0);
    if (can_add && can_change) {
        add_button->set_shown(5);
        START_STATIC(g_constructor_add_to_list_in_design_1_text, g_refresh_change_buttons_statics, 1,
                     destruct_constructor_add_to_list_in_design_1_text)
        look_up(g_constructor_add_to_list_in_design_1_text, "translateConstructorAddToList");
        add_button->set_text(&g_constructor_add_to_list_in_design_1_text);
        change_button->set_shown(5);
        START_STATIC(g_constructor_update_in_design_1_text, g_refresh_change_buttons_statics, 2,
                     destruct_constructor_update_in_design_1_text)
        look_up(g_constructor_update_in_design_1_text, "translateConstructorUpdate");
        change_button->set_text(&g_constructor_update_in_design_1_text);
    } else if (can_add) {
        change_button->set_shown(5);
        START_STATIC(g_constructor_add_to_list_in_design_2_text, g_refresh_change_buttons_statics, 4,
                     destruct_constructor_add_to_list_in_design_2_text)
        look_up(g_constructor_add_to_list_in_design_2_text, "translateConstructorAddToList");
        change_button->set_text(&g_constructor_add_to_list_in_design_2_text);
    } else if (can_change) {
        change_button->set_shown(5);
        START_STATIC(g_constructor_update_in_design_2_text, g_refresh_change_buttons_statics, 8,
                     destruct_constructor_update_in_design_2_text)
        look_up(g_constructor_update_in_design_2_text, "translateConstructorUpdate");
        change_button->set_text(&g_constructor_update_in_design_2_text);
    }
}

// --- the time ------------------------------------------------------------------------

STATIC_TEXT(g_construction_time_text, destruct_construction_time_text)
STATIC_TEXT(g_constructor_time_sec_text, destruct_constructor_time_sec_text)
STATIC_TEXT(g_constructor_time_min_sec_text, destruct_constructor_time_min_sec_text)
STATIC_TEXT(g_constructor_time_min_text, destruct_constructor_time_min_text)

void ConstructionDialog::show_time(int shown, int time)
{
    if (!shown) {
        time_text->set_shown(0);
        return;
    }
    time_text->set_shown(5);
    START_STATIC(g_construction_time_text, g_show_time_statics, 1, destruct_construction_time_text)
    g_construction_time_text.assign(g_empty_wide_text);
    if (time != -1) {
        int seconds = time / g_ticks_a_second;
        if (seconds < 60) {
            START_STATIC(g_constructor_time_sec_text, g_show_time_statics, 2,
                         destruct_constructor_time_sec_text)
            look_up(g_constructor_time_sec_text, "translateConstructorTimeSec");
            format_wide(&g_construction_time_text, g_constructor_time_sec_text.buffer->text, seconds);
        } else if (seconds % 60) {
            START_STATIC(g_constructor_time_min_sec_text, g_show_time_statics, 4,
                         destruct_constructor_time_min_sec_text)
            look_up(g_constructor_time_min_sec_text, "translateConstructorTimeMinSec");
            format_wide(&g_construction_time_text, g_constructor_time_min_sec_text.buffer->text, seconds / 60,
                         seconds % 60);
        } else {
            START_STATIC(g_constructor_time_min_text, g_show_time_statics, 8,
                         destruct_constructor_time_min_text)
            look_up(g_constructor_time_min_text, "translateConstructorTimeMin");
            format_wide(&g_construction_time_text, g_constructor_time_min_text.buffer->text, seconds / 60);
        }
    }
    time_text->set_text(&g_construction_time_text);
}

// --- its pages ---------------------------------------------------------------------

ProductionItemPage *ProductionItemPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    record_ids.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
