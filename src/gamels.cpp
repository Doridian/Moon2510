// The interface's smaller functions the game (GameInterface, src/game.h)
// calls: commands given to what's selected, the pages' tabs, the views, the
// commands' texts and the arrays it keeps.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "pages.h"
#include "interface.h"
#include "command.h"
#include "view.h"
#include "params.h"
#include "array.h"
#include "building.h"
#include "buildingkind.h"
#include "lists.h"
#include "serial.h"
#include "state.h"
#include "commandnumbers.h"

extern "C" int g_panels_shown;          // bits; 4: a tab is chosen as the selection changes

// --- commands given ---------------------------------------------------------

void GameInterface::pause_research(BYTE paused)
{
    UnitCommand *command = make_command(0x163);
    command->parameters[0] = paused;
    give_command(command, 0);
    if (ticks_to_first_refresh < 0)
        ticks_to_refresh_pages = 0;
    command->give_up();
}

void GameInterface::pause_production(BYTE paused)
{
    UnitCommand *command = make_command(0x164);
    command->parameters[0] = paused;
    give_command(command, 0);
    if (ticks_to_first_refresh < 0)
        ticks_to_refresh_pages = 0;
    command->give_up();
}

void GameInterface::buy_better_shields()
{
    UnitCommand *command = make_command(0x165);
    give_command(command, 0);
    release(command);
}

void GameInterface::record_orders(int on)
{
    if (!on) {
        UnitCommand *command = make_command(COMMAND_END_RECORD);
        give_command(command, 0);
        release(command);
        recording_state = 0;
    } else if (can_order_selected()) {
        UnitCommand *command = make_command(COMMAND_BEGIN_RECORD);
        give_command(command, 0);
        release(command);
        recording_state = 1;
    } else if (selection_page) {
        selection_page->check_record_button(0);
    }
}

void GameInterface::record_orders_quickly(int on)
{
    if (!on) {
        UnitCommand *command = make_command(COMMAND_END_QUICK_RECORD);
        give_command(command, 0);
        release(command);
        recording_state = 0;
    } else if (can_order_selected()) {
        UnitCommand *command = make_command(COMMAND_BEGIN_QUICK_RECORD);
        give_command(command, 0);
        release(command);
        recording_state = 2;
    } else if (selection_page) {
        selection_page->check_quick_record_button(0);
    }
}

// --- the pages' tabs --------------------------------------------------------

void GameInterface::show_buildings_tab()
{
    if (buildings_page && g_panels_shown & 0x10)
        show_tab(page_tabs[2]);
}

void GameInterface::show_platoons_tab()
{
    if (platoons_page && g_panels_shown & 0x10)
        show_tab(page_tabs[3]);
}

void GameInterface::show_vehicles_tab()
{
    if (vehicles_page && g_panels_shown & 0x10)
        show_tab(page_tabs[4]);
}

MenuWindow *GameInterface::get_menu_window()
{
    return menu_window;
}

// --- the views --------------------------------------------------------------

extern "C" int __stdcall show_level_in_view(int level, int view, int again)
{
    if (!g_levels[level])
        return 0;
    if (view < -1)
        return 0;
    if (view > 2)
        return 0;
    if (!view_by_index(view))
        return 0;
    return bring_view_to(g_levels[level], view_by_index(view), again);
}

extern "C" int __stdcall show_surface_in_view(int surface, int view, int again)
{
    if (view < -1)
        return 0;
    if (view > 2)
        return 0;
    if (!view_by_index(view))
        return 0;
    return show_surface_or_tunnels(surface, view_by_index(view), again);
}

// --- a command and its texts ------------------------------------------------

void MenuCommand::destruct()
{
    description.release();
    description.buffer = 0;
    second_name.release();
    second_name.buffer = 0;
    command_name.release();
    command_name.buffer = 0;
}

MenuCommand *MenuCommand::assign(const MenuCommand *other)
{
    command_type = other->command_type;
    has_second_name = other->has_second_name;
    units_differ = other->units_differ;
    is_hidden = other->is_hidden;
    works_by_key = other->works_by_key;
    command_name.ref(&other->command_name);
    parameter = other->parameter;
    second_name.ref(&other->second_name);
    key = other->key;
    description.ref(&other->description);
    return this;
}

// --- entries ----------------------------------------------------------------

// The place in a list of entries of a building of a kind, or of one that does
// for it: of the kind 0, by its second value
extern "C" int __stdcall find_building_entry(NumberArray *entries, int kind, int second)
{
    for (int i = 0; i < entries->count; i++) {
        const ParameterValue *values = g_parameters.values(entries->elements[i]);
        int other = values[0x7c / 4].word;
        if (kind == BUILDING_DEFENCE) {
            if (other == BUILDING_DEFENCE && (int)values[0x80 / 4].word == second)
                return i;
        } else if (kind == other
                   || kind == BUILDING_POWER_PLANT && other == BUILDING_SOLAR_POWER_PLANT
                   || kind == BUILDING_MINE && other == BUILDING_MINE_LC
                   || kind == BUILDING_RESOURCE_TRANSPORT_BASE
                      && other == BUILDING_MINE_TRANSPORT_LC
                   || kind == BUILDING_BASE && other == BUILDING_FACTORY_LC
                   || kind == BUILDING_FACTORY && other == BUILDING_FACTORY_LC)
            return i;
    }
    return -1;
}

// --- the arrays -------------------------------------------------------------

static __forceinline void construct_elements(KeptView *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) KeptView;
}

void KeptViewArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

class LSClass_0074c9b4 { public: static const Vftable vftable; };

static __forceinline void destruct(KeptViewArray *array)
{
    set_vftable(array, &LSClass_0074c9b4::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

KeptViewArray *KeptViewArray::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

void KeptViewArray::destruct()
{
    ::destruct(this);
}

int KeptViewArray::read(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    array_remove_all(this);
    for (int i = 0; i < size; i++) {
        KeptView value;
        value.is_kept = 0;
        read_value(stream, value.is_kept);
        read_position(stream, value.tile);
        read_value(stream, value.distance);
        read_value(stream, value.angle);
        read_value(stream, value.slope);
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = value;
    }
    return 1;
}

int KeptViewArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        KeptView *value = &elements[i];
        write_value(stream, value->is_kept);
        write_position(stream, value->tile);
        write_value(stream, value->distance);
        write_value(stream, value->angle);
        write_value(stream, value->slope);
    }
    return 1;
}

// --- arrays of words let go of as the game ends --------------------------------


extern "C" NumberArray g_script_sorts;
extern "C" PositionArray g_side_points;

void __cdecl destruct_script_sorts()
{
    set_vftable(&g_script_sorts, &NumberArrayBase::vftable);
    if (g_script_sorts.elements) {
        deallocate(g_script_sorts.elements);
        g_script_sorts.elements = 0;
    }
    set_vftable(&g_script_sorts, &ArrayRoot::vftable);
}

void __cdecl destruct_side_points()
{
    set_vftable(&g_side_points, &PositionArrayBase::vftable);
    if (g_side_points.elements) {
        deallocate(g_side_points.elements);
        g_side_points.elements = 0;
    }
    set_vftable(&g_side_points, &ArrayRoot::vftable);
}

// --- the texts kept from their first use to the game's end ------------------

STATIC_STRING(g_command_remove_unit_from_special_tab_description_text,
              destruct_command_remove_unit_from_special_tab_description_text)
STATIC_STRING(g_command_remove_unit_from_special_tab_text, destruct_command_remove_unit_from_special_tab_text)
STATIC_STRING(g_command_add_unit_to_special_tab_description_text,
              destruct_command_add_unit_to_special_tab_description_text)
STATIC_STRING(g_command_add_unit_to_special_tab_text, destruct_command_add_unit_to_special_tab_text)
STATIC_STRING(g_command_form_platoon_description_text, destruct_command_form_platoon_description_text)
STATIC_STRING(g_command_form_platoon_text, destruct_command_form_platoon_text)
STATIC_STRING(g_console_quick_save_message_text, destruct_console_quick_save_message_text)
STATIC_STRING(g_restart_base_message_text, destruct_restart_base_message_text)
STATIC_STRING(g_restart_mission_message_text, destruct_restart_mission_message_text)
STATIC_STRING(g_restart_game_single_message_text, destruct_restart_game_single_message_text)
STATIC_STRING(g_top_bar_number_text, destruct_top_bar_number_text)
