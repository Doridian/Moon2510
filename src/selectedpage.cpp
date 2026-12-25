// The page of what's selected made, let go of, and shown again
// (SelectionPage, src/pages.h; its smaller functions are in src/pages.cpp)
#include <windows.h>
#include <stdlib.h>
#include "objectkind.h"
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "pagestrings.h"
#include "game.h"
#include "params.h"
#include "part.h"
#include "player.h"
#include "vehicle.h"
#include "vehicle731b44.h"
#include "level.h"
#include "terrain.h"
#include "command.h"
#include "keys.h"
#include "selectedtext.h"

extern "C" int __stdcall resources_of_field(int x, int y, const RECT *edges);  // src/terrain.cpp's

// One of three parts of a rectangle, side by side or one above another
extern "C" void __stdcall place_of_four(const RECT *all, int width, int height, int index,
                                        int down, RECT *part)
{
    if (down) {
        int step = ((all->bottom - 4 * height - all->top) / 3 + height) * index;
        part->left = all->left;
        part->right = all->right;
        part->top = all->top + step;
        part->bottom = all->top + step + height;
    } else {
        int step = ((all->right - 4 * width - all->left) / 3 + width) * index;
        part->left = all->left + step;
        part->right = all->left + step + width;
        part->top = all->top;
        part->bottom = all->bottom;
    }
}

SelectionPage *SelectionPage::construct()
{
    construct_called();
    picture_tip_text.buffer = 0;
    picture_tip_text.init();
    field_d8 = 0;
    picture_tip = 0;
    for (int i = 0; i < 4; i++)
        other_tips[i] = 0;
    tab_tips.construct();
    command_buttons.construct();
    command_tips.construct();
    commands_with_tip.construct();
    command_tip_texts.construct();
    command_indices.construct();
    memset(&commands_room, 0, sizeof commands_room);
    memset(&building_commands_room, 0, sizeof building_commands_room);
    memset(&texts_room, 0, sizeof texts_room);
    set_vftable(this, &vftable);
    clear(g_selected_object, 0);
    picture = 0;
    selected_list = 0;
    order_list = 0;
    commands = 0;
    record_button = 0;
    quick_record_button = 0;
    repeat_button = 0;
    carry_out_button = 0;
    g_page_poses = g_parameters.special_entry_id(3);
    g_dialog_poses = g_parameters.special_entry_id(4);
    return this;
}

static __forceinline void release_called(ControlTip **tip)
{
    ((HeldReference *)tip)->let_go_called();
}

// close_tip_called for a tip in a list, which is looked up again after each call
static __forceinline void close_tip_at(Tips &tips, int at)
{
    if (tips.elements[at] && tips.elements[at]->is_window_open())
        tips.elements[at]->close_tip();
    ControlTip *&tip = tips.elements[at];
    if (tip)
        tip->release_reference();
    tip = 0;
}

void SelectionPage::destruct()
{
    set_vftable(this, &vftable);
    int i, count = command_tips.count;
    for (i = 0; i < count; i++)
        close_tip_at(command_tips, i);
    count = command_tips.count;
    if (count > 0) {
        for (ControlTip **tip = command_tips.elements; count; count--, tip++)
            release_called(tip);
        command_tips.count = 0;
    }
    close_tip_called(picture_tip);
    empty_text(picture_tip_text);
    for (i = 0; i < 4; i++)
        close_tip_called(other_tips[i]);
    count = tab_tips.count;
    for (i = 0; i < count; i++)
        close_tip_at(tab_tips, i);
    count = tab_tips.count;
    if (count > 0) {
        for (ControlTip **tip = tab_tips.elements; count; count--, tip++)
            ((HeldReference *)tip)->deleting_destructor(0);
        tab_tips.count = 0;
    }
    command_indices.destroy();
    set_vftable(&command_tip_texts, &WideTextList::vftable);
    if (command_tip_texts.elements) {
        destruct_strings(command_tip_texts.elements, command_tip_texts.count);
        deallocate(command_tip_texts.elements);
        command_tip_texts.elements = 0;
    }
    set_vftable(&command_tip_texts, &ArrayRoot::vftable);
    commands_with_tip.destroy();
    set_vftable(&command_tips, &TipArray::vftable);
    if (command_tips.elements) {
        ControlTip **tip = command_tips.elements;
        for (count = command_tips.count; count; count--, tip++)
            ((HeldReference *)tip)->deleting_destructor(0);
        deallocate(command_tips.elements);
        command_tips.elements = 0;
    }
    set_vftable(&command_tips, &ArrayRoot::vftable);
    command_buttons.destruct_controls();
    tab_tips.destruct_tips();
    ControlTip **tip = &other_tips[4];
    for (i = 5; --i >= 0;)
        release_called(--tip);
    release_called(&field_d8);
    picture_tip_text.destroy();
    Dialog::destruct();
}

// Made as a page of the tabs; the page they showed has its tips turned off
int SelectionPage::make_selection_page(TabControl *tabs, int index)
{
    RECT rect = { 0, 0, 0, 0 };
    WideText name;
    name.init();
    tabs->place_inside_frame(&rect);
    make_inner_dialog(0x10000001, &rect, 0);
    if (rect.right - rect.left > rect.bottom - rect.top)
        is_wide = 1;
    else
        is_wide = 0;
    if (is_wide) {
        START_STATIC(g_tab_units_long_text, g_make_selection_page_statics, 1, destruct_tab_units_long_text)
        look_up_once(g_tab_units_long_text, "translateTabUnitsLong");
        name.ref(&g_tab_units_long_text);
    } else {
        START_STATIC(g_tab_units_short_text, g_make_selection_page_statics, 2, destruct_tab_units_short_text)
        look_up_once(g_tab_units_short_text, "translateTabUnitsShort");
        name.ref(&g_tab_units_short_text);
    }
    if (tabs->page_index >= 0) {
        InnerDialog *shown = (InnerDialog *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            if (shown->class_bits() == 1)
                ((SelectionPage *)tabs->current())->turn_all_tips(0);
            else
                ((ItemPage *)tabs->current())->keep_tips_shown(1, 0);
        }
    }
    if (!tabs->insert_page(index, this, name.buffer->text, 0)) {
        name.release();
        return 0;
    }
    make_controls();
    name.release();
    return 1;
}

void SelectionPage::show_nothing()
{
    shown_kind = 0;
    picture->set_shown(0);
    picture_text->set_shown(0);
    if (hit_point_bar)
        hit_point_bar->set_shown(0);
    if (short_hit_point_bar)
        short_hit_point_bar->set_shown(0);
    if (shield_bar)
        shield_bar->set_shown(0);
    close_tip_called(picture_tip);
    empty_text(picture_tip_text);
    name_text->set_shown(0);
    int i;
    for (i = 0; i < 6; i++)
        value_texts[i]->set_shown(0);
    selected_list->set_shown(0);
    if (g_orders_shown) {
        order_list->set_shown(0);
        for (i = 0; i < 4; i++)
            (&record_button)[i]->set_shown(0);
        for (i = 0; i < 4; i++)
            close_tip(other_tips[i]);
    }
    back_button->set_shown(0);
    forward_button->set_shown(0);
    commands_frame->set_shown(0);
    building_commands_frame->set_shown(0);
    close_command_buttons();
    Control *control = (Control *)this->control(0x600f);
    if (control)
        control->close();
}

// Shows the one object selected: its picture, its texts and, the player's
// own, its orders and commands
void SelectionPage::show_one()
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    int i = -1;
    if (*selected && !((ListSlot *)selected)->next(&i))
        delete_object_array(selected);
    if (!*selected)
        return;
    i = -1;
    List<ByDestructor>::next_live(*selected, i);
    MapObject *object = (MapObject *)(*selected)->elements[i];
    CountedObject *old = g_selected_object;
    g_selected_object = object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    if (own(object))
        is_own = 1;
    else
        is_own = 0;
    if (IS_A(object, OBJECT_UNIT_LIST))
        is_unit_list = 1;
    else
        is_unit_list = 0;
    show_picture(g_selected_object);
    show_object_texts(g_selected_object);
    if (is_own) {
        if (g_orders_shown)
            fill_order_list();
        show_commands();
    }
}

// Shows several: their names in the list, the first of them held
void SelectionPage::show_several()
{
    START_STATIC(g_selected_object_name_text, g_show_several_statics, 1, destruct_selected_object_name_text)
    selected_list->clear();
    ObjectArray *&selected = g_interface->selected_here()->array;
    int i = -1;
    clear(g_selected_object, 0);
    while (List<Inline>::next_live(selected, i)) {
        CountedObject *object = selected->elements[i];
        if (!g_selected_object) {
            g_selected_object = object;
            if (object)
                object->references++;
        }
        name_of_object(object, &g_selected_object_name_text);
        selected_list->add_last(g_selected_object_name_text.buffer->text);
    }
    if (g_orders_shown)
        fill_order_list();
    show_commands();
}

// The first of the selected, whatever was before it let go of
static __forceinline MapObject *first_of(ObjectArray *&selected)
{
    int i = -1;
    List<ByDestructor>::next_live(selected, i);
    return (MapObject *)selected->elements[i];
}

// Nothing left of a list whose objects are all gone
static __forceinline void drop_dead(ObjectArray **selected)
{
    int i = -1;
    if (*selected && !((ListSlot *)selected)->next(&i))
        delete_object_array(selected);
}

void SelectionPage::refresh_selection(int force)
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    drop_dead(selected);
    if (!*selected) {
        clear(g_selected_object, 0);
        show_nothing();
        return;
    }
    int i = -1;
    List<ByDestructor>::next_live(*selected, i);
    int single = !List<ByDestructor>::next_live(*selected, i);
    MapObject *object = first_of(*selected);
    int mine = own(object);
    if (!single) {
        place_for_several(mine);
        show_several();
    } else if (object != g_selected_object || shown_kind == 2 || force) {
        if (IS_A(object, OBJECT_BUILDING)) {
            place_for_building(mine);
            show_building();
        } else if (IS_A(object, OBJECT_TRANSPORT)) {
            place_for_transporter(mine);
            show_transporter();
        } else {
            place_for_unit(mine, object);
            show_one();
        }
    }
}

// One object held as what's shown, its picture and its texts; whether it's
// the player's
static __forceinline int show_one(SelectionPage *page)
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    drop_dead(selected);
    if (!*selected)
        return 0;
    MapObject *object = first_of(*selected);
    CountedObject *old = g_selected_object;
    g_selected_object = object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    if (own(object))
        page->is_own = 1;
    else
        page->is_own = 0;
    page->is_unit_list = 0;
    page->show_picture(g_selected_object);
    page->show_object_texts(g_selected_object);
    if (!page->is_own)
        return 0;
    page->show_commands();
    // Values no object has, for the texts to be made anew
    page->shown_values[0] = 0xabcdefab;
    page->shown_values[1] = 0xbcdefabc;
    page->shown_values[2] = 0xcdefabcd;
    page->shown_values[3] = 0xdefabcde;
    page->shown_values[4] = 0xefabcdef;
    page->shown_values[5] = 0xfabcdefa;
    page->shown_values[6] = 0xabcdefab;
    page->shown_values[7] = 0xbcdefabc;
    page->shown_values[8] = 0xcdefabcd;
    page->shown_values[9] = 0xdefabcde;
    Control *control = (Control *)page->control(0x600f);
    if (control)
        control->close();
    return 1;
}

void SelectionPage::show_building()
{
    if (::show_one(this))
        refresh_building_text();
}

void SelectionPage::show_transporter()
{
    if (::show_one(this))
        refresh_transporter_text();
}

void SelectionPage::show_object_values(MapObject *object)
{
    shown_state = 0xabcdefab;
    field_220 = 0xbcdefabc;
    field_224 = 0xcdefabcd;
    shown_hit_points = 0xdefabcde;
    shown_shield = 0xefabcdef;
    shown_most_shield = 0xfabcdefa;
    shown_armour = 0xabcdefab;
    shown_damage = 0xbcdefabc;
    shown_range = 0xcdefabcd;
    shown_ammunition = 0xdefabcde;
    shown_mines = 0xefabcdef;
    shown_resources = 0xfabcdefa;
    get_object_values(object, &shown_state, &shown_hit_points, &shown_shield, &shown_most_shield,
                      &shown_armour,
                      &shown_damage,
                      &shown_range, &shown_ammunition, &shown_mines, &shown_resources);
    show_values(shown_state, shown_hit_points, shown_shield, shown_most_shield, shown_armour, shown_damage,
                shown_range,
                shown_ammunition, shown_mines, shown_resources);
}

void SelectionPage::get_object_values(MapObject *object, int *state, int *hp, int *shield, int *max_shield,
                                      int *armour, int *damage, int *range, int *ammo, int *mines,
                                      int *resources)
{
    CActive *unit = (CActive *)object;
    if (!unit)
        return;
    if (unit->electronics == 0x400)
        *state = 2;
    else
        *state = (unit->flags & 8) >> 3;
    *hp = unit->GetHP();
    *shield = unit->GetShield();
    *max_shield = unit->get_max_shield();
    *armour = unit->entry_values[16];
    *damage = unit->harm_in_20_ticks();
    *range = unit->longest_weapon_range();
    if ((WORD)unit->max_ammo() > 0)
        *ammo = unit->GetAmmo();
    else
        *ammo = -1;
    if (IS_A(unit, OBJECT_MINELAYER))
        *mines = ((MineLayer *)unit)->ammunition;
    else
        *mines = -1;
    if ((unit->class_bits() & 0x4c00101) == 0x4c00101 &&
        ((HarvesterVehicle *)unit)->has_source_tile()) {
        Position tile;
        tile.x = tile.y = tile.z = 0;
        ((HarvesterVehicle *)unit)->get_source_tile(&tile);
        *resources = resources_of_field(tile.x, tile.y,
                                 &unit->player_part()->get_level()->edges);
    } else
        *resources = -1;
}

// The controls that show the object's values shown, for its picture, or not
static __forceinline void show_control(Control *control, int show)
{
    if (control)
        control->set_shown(show);
}

void SelectionPage::switch_picture_and_texts()
{
    g_picture_replaces_texts = !g_picture_replaces_texts;
    if (shown_kind != 1 && shown_kind != 3 && shown_kind != 4)
        return;
    int i;
    if (g_picture_replaces_texts) {
        picture_text->set_shown(5);
        if (!is_unit_list) {
            if (shield_bar && g_selected_object && ((CActive *)g_selected_object)->is_shield_on) {
                show_control(hit_point_bar, 0);
                show_control(short_hit_point_bar, 5);
            } else {
                show_control(hit_point_bar, 5);
                show_control(short_hit_point_bar, 0);
            }
            if (shield_bar) {
                if (g_selected_object && ((CActive *)g_selected_object)->is_shield_on)
                    shield_bar->set_shown(5);
                else
                    shield_bar->set_shown(0);
            }
        } else {
            show_control(hit_point_bar, 0);
            show_control(short_hit_point_bar, 0);
            show_control(shield_bar, 0);
        }
        close_tip_called(picture_tip);
        empty_text(picture_tip_text);
        name_text->set_shown(5);
        for (i = 0; i < 6; i++)
            value_texts[i]->set_shown(0);
    } else {
        picture_text->set_shown(0);
        show_control(hit_point_bar, 0);
        show_control(short_hit_point_bar, 0);
        show_control(shield_bar, 0);
        close_tip_called(picture_tip);
        empty_text(picture_tip_text);
        name_text->set_shown(0);
        for (i = 0; i < 6; i++)
            value_texts[i]->set_shown(5);
    }
    if (g_selected_object) {
        show_picture(g_selected_object);
        show_object_texts(g_selected_object);
    }
}

// The commands with no button of their own
// Which panels are shown, by bit (src/pages.cpp)
extern "C" unsigned g_panels_shown;
extern "C" WORD g_later_commands[8];
extern "C" const float g_command_space;

// The commands counted, and their buttons shown from the first
void SelectionPage::show_commands()
{
    int height = g_looks[3]->height;
    RECT room;
    if (shown_kind == 3 || shown_kind == 4)
        room = building_commands_room;
    else
        room = commands_room;
    if (is_wide) {
        int space = (int)(g_screen_scale * g_command_space);
        commands_at_once = (room.bottom + (space / 2 - room.top)) / (height - space / 2);
    }
    SelectionCommandArray *commands = this->commands;
    command_count = 0;
    for (int i = 0; i < commands->count; i++) {
        MenuCommand *command = &commands->elements[i];
        int j;
        for (j = 0; j < 8; j++)
            if (g_later_commands[j] == *(WORD *)command)
                break;
        if (j == 8 && !command->is_hidden)
            command_count++;
    }
    show_commands_from(0);
    if (first_command == 0)
        enable_back(0);
    else
        enable_back(1);
    if (last_command >= command_count - 1)
        enable_forward(0);
    else
        enable_forward(1);
}

void SelectionPage::refresh_tips()
{
    if (g_panels_shown & 0x10) {
        make_tips();
        make_tab_tips();
        return;
    }
    CLOSE_TIPS(command_tips)
    close_tip(picture_tip);
    for (int i = 0; i < 4; i++)
        close_tip(other_tips[i]);
    make_tab_tips();
}

// --- its texts --------------------------------------------------------------

extern "C" int g_resource_load;             // how many resources a load is,
extern "C" int g_money_per_load;            // and its worth

// The texts of several objects: how many they are, their hit points, and
// their damage unless it's -1
void SelectionPage::show_group_texts(int count, int hp, int, int damage)
{
    WideText line;
    line.init();
    for (int i = 0; i < 6; i++)
        value_texts[i]->set_byte_text("");
    FORMAT(g_units_count_format_text, g_show_group_texts_statics, 1, destruct_units_count_format_text,
           "translateUnitsCountFormat")
    format_wide(&line, g_units_count_format_text.buffer->text, count);
    value_texts[0]->set_text(&line);
    FORMAT(g_units_total_hp_format_text, g_show_group_texts_statics, 2, destruct_units_total_hp_format_text,
           "translateUnitsTotalHPFormat")
    format_wide(&line, g_units_total_hp_format_text.buffer->text, hp);
    value_texts[1]->set_text(&line);
    if (damage != -1) {
        FORMAT(g_units_total_damage_format_text, g_show_group_texts_statics, 4,
               destruct_units_total_damage_format_text, "translateUnitsTotalDamageFormat")
        format_wide(&line, g_units_total_damage_format_text.buffer->text, damage);
        value_texts[2]->set_text(&line);
    }
    line.release();
}

// The texts of one, by what get_object_values gives: -1 is a value it hasn't. The
// player's own has them all
void SelectionPage::show_values(int state, int hp, int shield, int most_shield, int armour,
                                int damage, int range, int ammo, int mines, int resources)
{
    START_STATIC(g_shown_value_text, g_show_values_statics, 1, destruct_shown_value_text)
    for (int i = 0; i < 6; i++)
        value_texts[i]->set_byte_text("");
    int line = 0;
    if (state == 2) {
        FORMAT(g_interface_unit_complitely_disabled_text, g_show_values_statics, 2,
               destruct_interface_unit_complitely_disabled_text,
               "translateInterfaceUnitComplitelyDisabled")
        g_shown_value_text.ref(&g_interface_unit_complitely_disabled_text);
        value_texts[line++]->set_text(&g_shown_value_text);
    } else if (state == 1) {
        FORMAT(g_interface_unit_disabled_text, g_show_values_statics, 4,
               destruct_interface_unit_disabled_text, "translateInterfaceUnitDisabled")
        g_shown_value_text.ref(&g_interface_unit_disabled_text);
        value_texts[line++]->set_text(&g_shown_value_text);
    }
    FORMAT(g_units_hp_format_text, g_show_values_statics, 8, destruct_units_hp_format_text,
           "translateUnitsHPFormat")
    format_wide(&g_shown_value_text, g_units_hp_format_text.buffer->text, hp);
    value_texts[line++]->set_text(&g_shown_value_text);
    if (most_shield > 0 && (state == 0 || damage == -1 || range == -1 || ammo == -1)) {
        FORMAT(g_units_shield_format_text, g_show_values_statics, 0x10, destruct_units_shield_format_text,
               "translateUnitsShieldFormat")
        format_wide(&g_shown_value_text, g_units_shield_format_text.buffer->text, shield);
        value_texts[line++]->set_text(&g_shown_value_text);
    }
    if (!is_own)
        return;
    FORMAT(g_units_armour_format_text, g_show_values_statics, 0x20, destruct_units_armour_format_text,
           "translateUnitsArmourFormat")
    format_wide(&g_shown_value_text, g_units_armour_format_text.buffer->text, armour);
    value_texts[line++]->set_text(&g_shown_value_text);
    if (damage != -1) {
        FORMAT(g_units_damage_format_text, g_show_values_statics, 0x40, destruct_units_damage_format_text,
               "translateUnitsDamageFormat")
        format_wide(&g_shown_value_text, g_units_damage_format_text.buffer->text, damage);
        value_texts[line++]->set_text(&g_shown_value_text);
    }
    if (ammo != -1 && mines != -1) {
        FORMAT(g_units_ammo_miner_format_text, g_show_values_statics, 0x80,
               destruct_units_ammo_miner_format_text, "translateUnitsAmmoMinerFormat")
        format_wide(&g_shown_value_text, g_units_ammo_miner_format_text.buffer->text, ammo, mines);
        value_texts[line++]->set_text(&g_shown_value_text);
    } else if (ammo != -1 || mines != -1) {
        FORMAT(g_units_ammo_format_text, g_show_values_statics_2, 1, destruct_units_ammo_format_text,
               "translateUnitsAmmoFormat")
        format_wide(&g_shown_value_text, g_units_ammo_format_text.buffer->text, ammo != -1 ? ammo : mines);
        value_texts[line++]->set_text(&g_shown_value_text);
    }
    if (range != -1) {
        FORMAT(g_units_range_format_text, g_show_values_statics_2, 2, destruct_units_range_format_text,
               "translateUnitsRangeFormat")
        format_wide(&g_shown_value_text, g_units_range_format_text.buffer->text, range);
        value_texts[line++]->set_text(&g_shown_value_text);
    }
    if (resources != -1 && line < 6) {
        FORMAT(g_units_resources_format_text, g_show_values_statics_2, 4,
               destruct_units_resources_format_text, "translateUnitsResourcesFormat")
        int loads = resources / g_resource_load;
        if (resources % g_resource_load)
            loads++;
        format_wide(&g_shown_value_text, g_units_resources_format_text.buffer->text, loads
                    * g_money_per_load);
        value_texts[line]->set_text(&g_shown_value_text);
    }
}

// --- its controls, by what it shows -----------------------------------------

// The bars as they are with the texts: the first two of the object's life,
// one or the other by whether it has a shield, and the shield's
static __forceinline void show_bars(SelectionPage *page)
{
    if (page->shield_bar && g_selected_object && ((CActive *)g_selected_object)->is_shield_on) {
        if (page->hit_point_bar)
            page->hit_point_bar->set_shown(0);
        if (page->short_hit_point_bar)
            page->short_hit_point_bar->set_shown(5);
    } else {
        if (page->hit_point_bar)
            page->hit_point_bar->set_shown(5);
        if (page->short_hit_point_bar)
            page->short_hit_point_bar->set_shown(0);
    }
    if (page->shield_bar) {
        if (g_selected_object && ((CActive *)g_selected_object)->is_shield_on)
            page->shield_bar->set_shown(5);
        else
            page->shield_bar->set_shown(0);
    }
}
static __forceinline void hide_bars(SelectionPage *page)
{
    if (page->hit_point_bar)
        page->hit_point_bar->set_shown(0);
    if (page->short_hit_point_bar)
        page->short_hit_point_bar->set_shown(0);
    if (page->shield_bar)
        page->shield_bar->set_shown(0);
}

// The picture's tip closed and its text emptied, the name and the texts
// shown (5) or hidden (0)
static __forceinline void show_texts(SelectionPage *page, int name, int texts)
{
    close_tip_called(page->picture_tip);
    empty_text(page->picture_tip_text);
    page->name_text->set_shown(name);
    for (int i = 0; i < 6; i++)
        page->value_texts[i]->set_shown(texts);
}

// The orders' list and its four buttons, if there's one
static __forceinline void show_orders(SelectionPage *page, int how)
{
    page->order_list->set_shown(how);
    for (int i = 0; i < 4; i++)
        (&page->record_button)[i]->set_shown(how);
}
static __forceinline void hide_orders(SelectionPage *page)
{
    show_orders(page, 0);
    for (int i = 0; i < 4; i++)
        close_tip(page->other_tips[i]);
}

// The arrows moved to where they are with the orders' list, or back
static __forceinline void move_arrows(SelectionPage *page, int moved)
{
    if (page->arrows_moved == moved)
        return;
    if (moved) {
        page->back_button->move_by(page->arrows_move_x, page->arrows_move_y);
        page->forward_button->move_by(page->arrows_move_x, page->arrows_move_y);
    } else {
        page->back_button->move_by(-page->arrows_move_x, -page->arrows_move_y);
        page->forward_button->move_by(-page->arrows_move_x, -page->arrows_move_y);
    }
    page->arrows_moved = moved;
}

// The arrows and what's beside them
static __forceinline void show_arrows(SelectionPage *page, int arrows, int first, int second)
{
    page->back_button->set_shown(arrows);
    page->forward_button->set_shown(arrows);
    page->commands_frame->set_shown(first);
    page->building_commands_frame->set_shown(second);
}

static __forceinline void close_600f(SelectionPage *page)
{
    Control *control = (Control *)page->control(0x600f);
    if (control)
        control->close();
}

// For a unit, the player's own or not: a list of its orders too
void SelectionPage::place_for_unit(int own, MapObject *object)
{
    shown_kind = 1;
    picture->set_shown(5);
    if (g_picture_replaces_texts) {
        picture_text->set_shown(5);
        if (object && IS_A(object, OBJECT_UNIT_LIST))
            hide_bars(this);
        else
            show_bars(this);
        show_texts(this, 5, 0);
    } else {
        picture_text->set_shown(0);
        hide_bars(this);
        show_texts(this, 0, 5);
    }
    if (own) {
        selected_list->set_shown(0);
        if (g_orders_shown) {
            show_orders(this, 5);
            make_order_tips();
        }
        move_arrows(this, 0);
        show_arrows(this, 5, 5, 0);
    } else {
        selected_list->set_shown(0);
        if (g_orders_shown)
            hide_orders(this);
        show_arrows(this, 0, 0, 0);
        close_command_buttons();
    }
    close_600f(this);
}

// For several: the list of them, without texts
void SelectionPage::place_for_several(int own)
{
    shown_kind = 2;
    selected_list->set_shown(5);
    picture->set_shown(0);
    picture_text->set_shown(0);
    hide_bars(this);
    show_texts(this, 0, 0);
    if (own) {
        if (g_orders_shown) {
            show_orders(this, 5);
            make_order_tips();
        }
        move_arrows(this, 0);
        show_arrows(this, 5, 5, 0);
    } else {
        if (g_orders_shown)
            hide_orders(this);
        show_arrows(this, 0, 0, 0);
        close_command_buttons();
    }
    close_600f(this);
}

// For a building or a transporter: no orders
static __forceinline void show_place(SelectionPage *page, int own)
{
    page->picture->set_shown(5);
    if (g_picture_replaces_texts) {
        page->picture_text->set_shown(5);
        show_bars(page);
        show_texts(page, 5, 0);
    } else {
        page->picture_text->set_shown(0);
        hide_bars(page);
        show_texts(page, 0, 5);
    }
    page->selected_list->set_shown(0);
    if (g_orders_shown)
        hide_orders(page);
    if (own) {
        move_arrows(page, 1);
        show_arrows(page, 5, 0, 5);
    } else {
        show_arrows(page, 0, 0, 0);
        page->close_command_buttons();
    }
    close_600f(page);
}

void SelectionPage::place_for_building(int own)
{
    shown_kind = 3;
    show_place(this, own);
}

void SelectionPage::place_for_transporter(int own)
{
    shown_kind = 4;
    show_place(this, own);
}

// --- its tips and its orders ------------------------------------------------

extern "C" int g_shortcuts_in_tips;         // interface.ShowShortcutsInToolTips,
extern "C" int g_controls_have_tips;        // and ShowOtherToolTips
extern "C" const char *g_order_tip_keys[4];  // the keys of its orders' buttons' tips,
extern "C" int g_order_tip_commands[4];     // and their commands
extern "C" WideText g_order_tip_texts[4]; // those tips' texts
extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0

extern "C" void destruct_order_tip_texts()
{
    for (int i = 4; --i >= 0;) {
        g_order_tip_texts[i].release();
        g_order_tip_texts[i].buffer = 0;
    }
}

// The four tips of its orders' buttons, made once
void SelectionPage::make_order_tips()
{
    int on = tabs()->current() && tabs()->current() == this && !g_statistics_open;
    if (!g_controls_have_tips || !g_orders_shown || (shown_kind != 1 && shown_kind != 2))
        return;
    int i;
    if (!(g_make_order_tips_statics & 1)) {
        g_make_order_tips_statics |= 1;
        for (i = 0; i < 4; i++) {
            g_order_tip_texts[i].buffer = 0;
            g_order_tip_texts[i].init();
        }
        atexit(destruct_order_tip_texts);
    }
    if (other_tips[0])
        return;
    START_STATIC(g_order_tip_text, g_make_order_tips_statics, 2, destruct_order_tip_text)
    START_STATIC(g_order_tip_keys_text, g_make_order_tips_statics, 4, destruct_order_tip_keys_text)
    for (i = 0; i < 4; i++) {
        if (!(&record_button)[i])
            continue;
        look_up_once(g_order_tip_texts[i], g_order_tip_keys[i]);
        g_order_tip_text.ref(&g_order_tip_texts[i]);
        if (g_shortcuts_in_tips) {
            int place = g_command_places[g_order_tip_commands[i]];
            if (place != -1 && g_command_keys[place].command_number && g_command_keys[place].key) {
                format_command_keys(place, g_command_keys[place].key, g_command_keys[place].held_key,
                                    &g_order_tip_keys_text, 1);
                g_order_tip_text.append(L"\n");
                g_order_tip_text.append(g_order_tip_keys_text.buffer->text);
            }
        }
        ControlTip *tip = new_tip();
        tip->make_for_control(g_order_tip_text.buffer->text, (&record_button)[i], 0, 0, 0);
        if (!on)
            tip->set_on(0);
        assign_window(other_tips[i], tip);
    }
}

// Its tips made again: the commands', and the picture's while the texts
// aren't shown
void SelectionPage::make_tips()
{
    int i;
    CLOSE_TIPS_CALLED(command_tips)
    close_tip_called(picture_tip);
    for (i = 0; i < 4; i++)
        close_tip_called(other_tips[i]);
    int on = tabs()->current() && tabs()->current()->class_bits() == 1 && !g_statistics_open;
    int count = commands_with_tip.count;
    for (i = 0; i < count; i++) {
        ControlTip *tip;
        if (commands_with_tip.elements[i]) {
            tip = new_tip();
            tip->make_for_control(command_tip_texts.elements[i].buffer->text, command_buttons.elements[i], 0,
                                  0, 0);
            if (!on)
                tip->set_on(0);
            int index = command_tips.count;
            command_tips.set_window_count(index + 1, -1, 1);
            ControlTip *&slot = command_tips.elements[index];
            ControlTip *old = slot;
            slot = tip;
            if (tip)
                tip->references++;
            if (old)
                old->release_reference();
        } else {
            int index = command_tips.count;
            command_tips.set_window_count(index + 1, -1, 1);
            ControlTip *&slot = command_tips.elements[index];
            ControlTip *old = slot;
            slot = 0;
            if (old)
                old->release_reference();
        }
    }
    if (g_items_have_tips && picture && picture_tip_text.buffer->length) {
        WideText empty;
        empty.init();
        picture_text->set_text(&empty);
        empty.release();
        RECT rect = { 0, 0, 0, 0 };
        picture->place_inside_frame(&rect);
        ControlTip *tip = new_tip();
        tip->make_for_control(picture_tip_text.buffer->text, picture, 1, 0, 0);
        if (!on)
            tip->set_on(0);
        assign_window(picture_tip, tip);
    }
    make_order_tips();
}

// The list of the object's orders filled, and the one it carries out chosen
void SelectionPage::fill_order_list()
{
    START_STATIC(g_order_line_text, g_fill_order_list_statics, 1, destruct_order_line_text)
    order_list->clear();
    if (!g_selected_object)
        return;
    CommandArray &orders = ((CActive *)g_selected_object)->commands;
    order_count = orders.count;
    current_order = ((CActive *)g_selected_object)->command_index;
    orders_repeat = ((CActive *)g_selected_object)->command_flags & 8;
    for (int i = 0; i < order_count; i++) {
        format_order((MapObject *)g_selected_object, orders.elements[i], &g_order_line_text);
        order_list->add_last(g_order_line_text.buffer->text);
    }
    if (order_count > 0 && orders_repeat) {
        FORMAT(g_interface_order_list_repeat_text, g_fill_order_list_statics, 2,
               destruct_interface_order_list_repeat_text, "translateInterfaceOrderListRepeat")
        g_order_line_text.ref(&g_interface_order_list_repeat_text);
        order_list->add_last(g_order_line_text.buffer->text);
    }
    if (current_order >= 0)
        order_list->select_line(current_order);
}

// An order's text: its name, and by its type its target or its places,
// counted from the level's corner
void SelectionPage::format_order(MapObject *object, UnitCommand *order,
                                 WideText *text)
{
    START_STATIC(g_order_first_part_text, g_format_order_statics, 1, destruct_order_first_part_text)
    START_STATIC(g_order_target_text, g_format_order_statics, 2, destruct_order_target_text)
    RECT level = object->player_part()->get_level()->edges;
    empty_text(*text);
    int index = commands->index_of(order->type);
    if (index != -1) {
        MenuCommand *command = &commands->elements[index];
        if (command->second_name.buffer->length)
            text->ref(&command->second_name);
        else
            text->ref(&command->command_name);
    } else
        look_up_text(text, "translateCommandDefault");
    CommandType *type = command_type_of(order->type);
    if (!type) {
        look_up_text(text, "translateCommandDefault");
        return;
    }
    switch (type->target_kind) {
    case 3:
        if (!order->target_object)
            return;
        if (IS_A(order->target_object, OBJECT_ACTIVE)) {
            if ((order->target_object->class_bits() & 0x400101) == 0x400101)
                g_order_target_text.ref(&((ScriptedUnit *)order->target_object)->unit_name);
            else
                name_of(((MapObject *)order->target_object)->entry_id, g_order_target_text);
            g_order_first_part_text.ref(text);
            FORMAT(g_command_format_object_text, g_format_order_statics, 4,
                   destruct_command_format_object_text, "translateCommandFormatObject")
            format_wide(text, g_command_format_object_text.buffer->text, g_order_first_part_text.buffer->text,
                         g_order_target_text.buffer->text);
        } else {
            int x = HIBYTE(((MapObject *)order->target_object)->position.x);
            int y = HIBYTE(((MapObject *)order->target_object)->position.y);
            g_order_first_part_text.ref(text);
            FORMAT(g_command_format_point_in_selectedpage_1_text, g_format_order_statics, 8,
                   destruct_command_format_point_in_selectedpage_1_text, "translateCommandFormatPoint")
            format_wide(text, g_command_format_point_in_selectedpage_1_text.buffer->text,
                        g_order_first_part_text.buffer->text,
                         x - level.left, y - level.top);
        }
        return;
    case 4: {
        g_order_first_part_text.ref(text);
        FORMAT(g_command_format_point_in_selectedpage_2_text, g_format_order_statics, 0x10,
               destruct_command_format_point_in_selectedpage_2_text, "translateCommandFormatPoint")
        format_wide(text, g_command_format_point_in_selectedpage_2_text.buffer->text,
                    g_order_first_part_text.buffer->text,
                     order->parameters[0] - level.left, order->parameters[1] - level.top);
        return;
    }
    case 5: {
        int id = order->entry;
        if (id != -1 && id >> 16 < g_parameters.groups.count
            && (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
            g_order_first_part_text.ref(text);
            name_of(order->entry, g_order_target_text);
            FORMAT(g_command_format_object_at_point_text, g_format_order_statics, 0x20,
                   destruct_command_format_object_at_point_text,
                   "translateCommandFormatObjectAtPoint")
            format_wide(text, g_command_format_object_at_point_text.buffer->text,
                        g_order_first_part_text.buffer->text,
                         g_order_target_text.buffer->text, order->parameters[0] - level.left,
                         order->parameters[1] - level.top);
        } else {
            g_order_first_part_text.ref(text);
            FORMAT(g_command_format_point_in_selectedpage_3_text, g_format_order_statics, 0x40,
                   destruct_command_format_point_in_selectedpage_3_text, "translateCommandFormatPoint")
            format_wide(text, g_command_format_point_in_selectedpage_3_text.buffer->text,
                        g_order_first_part_text.buffer->text,
                         order->parameters[0] - level.left, order->parameters[1] - level.top);
        }
        return;
    }
    case 6: {
        g_order_first_part_text.ref(text);
        FORMAT(g_command_format_two_points_text, g_format_order_statics, 0x80,
               destruct_command_format_two_points_text, "translateCommandFormatTwoPoints")
        format_wide(text, g_command_format_two_points_text.buffer->text, g_order_first_part_text.buffer->text,
                     order->parameters[0] - level.left, order->parameters[1] - level.top,
                     order->parameters[3] - level.left, order->parameters[4] - level.top);
        return;
    }
    }
}
