// The interface (GameInterface, src/game.h), which shows one part of a
// player: what the part tells it of what it holds, passed on to the panel's
// pages and the dialog shown (src/window.h); the console's text; what's
// selected; the notices of diplomacy; and the settings and small functions
// around them. The commands it gives are in src/orders.cpp.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "keys.h"
#include "looks.h"
#include "lists.h"
#include "params.h"
#include "mission.h"
#include "view.h"
#include "pages.h"
#include "dialog.h"
#include "spans.h"
#include "buildingkind.h"
#include "turnflags.h"
#include "gamestate.h"
#include "objectkind.h"

extern "C" int redraw_whole_map();     // the minimap drawn anew (src/mapview.cpp)
extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_game_state;            // 3 and up: no game is shown
extern "C" int g_frame_count;           // the tick
extern "C" unsigned g_panels_shown;     // bits: the panels shown

extern "C" int is_paused();             // whether the game is paused
extern "C" int __stdcall show_lasting_text(const WCHAR *text, int lasting);  // the console's text shown
extern "C" int __stdcall show_message(const WCHAR *text);
extern "C" void __stdcall colour_text_called(WideText *text, int colour);     // in a colour,
extern "C" void __stdcall name_by_race(WideText *text, int race);             // or a race's
extern "C" Dialog *__stdcall open_statistics(int paused);   // a dialog made
extern "C" void __stdcall switch_later_record(int index, const ProductionRecord *record);

static inline int player_number(const PlayerPart *part)
{
    return part->player_number;
}

// A string set to another (src/production.h's share) for a function's own
// static string, whose count is read again
// after it's written
static __forceinline void share_static(WideText &to, const WideText &from)
{
    WideText::Buffer *buffer = to.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
    to.buffer = from.buffer;
    to.buffer->references++;
}

// And to a text, or emptied without one
static __forceinline void set_text(WideText &to, const WCHAR *text)
{
    if (text)
        to.assign(text);
    else {
        WideText empty;
        empty.init();
        share(to, empty);
        empty.release();
    }
}

// --- its fields -------------------------------------------------------------

PlayerPart *GameInterface::get_part()
{
    return part;
}

ListSlot *GameInterface::selected_here()
{
    return &selected[level_index];
}

void GameInterface::mark_level_of(MapObject *object)
{
    levels_to_refresh = 1;
    changed_levels |= 1 << object->player_part()->get_level_index();
}

SelectionCommandArray *GameInterface::get_commands()
{
    return &selection_commands;
}

Level *GameInterface::get_shown_level()
{
    return later_orders.get_level();
}

int GameInterface::is_later_record(const ProductionRecord *record)
{
    PlayerPart *part = this->part;
    return is_record_kept(part->player->race, record);
}

void GameInterface::switch_later_record_of_race(const ProductionRecord *record)
{
    switch_later_record(part->player->race, record);
}

BuildingGroupsArray *GameInterface::get_building_groups()
{
    return &building_groups;
}

int GameInterface::index_in_building_groups(CountedObject *building)
{
    for (int i = 0; i < building_groups.count; i++)
        if (building == *&building_groups.elements[i].building)
            return i;
    return -1;
}

int GameInterface::index_of_group_button(int group, BuildingGroups *building)
{
    for (int i = 0; i < building->group_buttons.count; i++) {
        GroupButton entry = building->group_buttons.elements[i];
        if (group == entry.vehicle_kind)
            return i;
    }
    return -1;
}

int SelectionCommandArray::index_of(int command)
{
    for (int i = 0; i < count; i++)
        if (elements[i].command_type == command)
            return i;
    return -1;
}

int GameInterface::ticks_since_click()
{
    return g_frame_count - clicked_frame;
}

void GameInterface::give_up_level()
{
    choose_cursors();
}

// --- the settings of what it shows ------------------------------------------

extern "C" int g_drag_follows_camera;
extern "C" int g_shows_temperature;     // one or the other, of these two
extern "C" int g_shows_time;
extern "C" int g_pauses_in_construction;
extern "C" int g_pauses_in_research;
extern "C" int g_pauses_in_building_upgrade;
extern "C" int g_building_tips_shown;

extern "C" void __stdcall set_drag_follows_camera(int value)
{
    g_drag_follows_camera = value;
}

extern "C" int drag_follows_camera()
{
    return g_drag_follows_camera;
}

// What the panel shows of the weather, the time and the console, unknown
static __forceinline void show_again()
{
    if (g_game_state < GAME_NONE && g_interface) {
        g_interface->shown_temperature = 0x80000000;
        g_interface->shown_wind_x = 0x80000000;
        g_interface->shown_hour = 0xff;
        g_interface->shown_minute = 0xff;
        WideText empty;
        empty.init();
        share(g_interface->shown_console_text, empty);
        empty.release();
    }
}

extern "C" void __stdcall show_temperature(int value)
{
    g_shows_temperature = value;
    if (value)
        g_shows_time = 0;
    show_again();
}

extern "C" int get_shows_temperature()
{
    return g_shows_temperature;
}

extern "C" void __stdcall show_time(int value)
{
    g_shows_time = value;
    if (value)
        g_shows_temperature = 0;
    show_again();
}

extern "C" int get_shows_time()
{
    return g_shows_time;
}

extern "C" void __stdcall set_pauses_in_construction(int value)
{
    g_pauses_in_construction = value;
}

extern "C" int get_pauses_in_construction()
{
    return g_pauses_in_construction;
}

extern "C" void __stdcall set_pauses_in_research(int value)
{
    g_pauses_in_research = value;
}

extern "C" int get_pauses_in_research()
{
    return g_pauses_in_research;
}

extern "C" void __stdcall set_pauses_in_building_upgrade(int value)
{
    g_pauses_in_building_upgrade = value;
}

extern "C" int get_pauses_in_building_upgrade()
{
    return g_pauses_in_building_upgrade;
}

extern "C" void __stdcall set_building_tips_shown(int value)
{
    g_building_tips_shown = value;
}

extern "C" int get_building_tips_shown()
{
    return g_building_tips_shown;
}

// Whether a game of several machines is paused
static __forceinline int stopped()
{
    if (is_paused() && g_turn_flags & TURNS_NETWORK)
        return 1;
    return 0;
}

extern "C" int commands_are_blocked()
{
    return stopped();
}

// --- what the part shown tells it -------------------------------------------

// The dialog shown while it's open, if it's of a kind

void GameInterface::building_added(Building *building)
{
    if (buildings_page)
        buildings_page->refill();
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->building_added(building);
}

void GameInterface::object_added(CountedObject *object)
{
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->object_added(object);
}

void GameInterface::object_removed(CountedObject *object)
{
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->object_removed(object);
}

void GameInterface::show_reach_change(Building *building, int by_change)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER) {
        if (reach_ticks_left >= 0) {
            if (!by_change)
                changed_reaches = 0;
        } else {
            changed_reaches = by_change;
            reach_ticks_left = 0;
        }
    }
}

void GameInterface::ask_for_third_music()
{
    level_music.ask_for_third_kind();
}

void GameInterface::unit_list_added(UnitList *unit)
{
    if (platoons_page)
        platoons_page->refill();
    give_up_mouse_action(0);
    unselect(0);
    if (unit)
        select(unit, 0, level_index);
    show_selection_again(1, 0, 0);
}

void GameInterface::unit_list_removed(CountedObject *unit)
{
    if (platoons_page)
        platoons_page->refill();
}

void GameInterface::vehicle_added(CActive *vehicle, int kind, CountedObject *building)
{
    if (vehicle && vehicle->player_part()->get_level_index() == level_index && vehicles_page)
        vehicles_page->vehicle_added(vehicle);
    if (kind == 1 && vehicle && building)
        put_in_building_group(vehicle, (Building *)building);
}

void GameInterface::vehicle_removed(CActive *vehicle)
{
    if (vehicles_page)
        vehicles_page->vehicle_removed(vehicle);
}

// A file of the kind 0x1701 found by a name: its number, or 0
extern "C" __int64 __cdecl find_file_stamp(int kind, const char *directory, const char *name);
extern "C" int __stdcall add_seen_film(const ByteText *name);
class FilmNameQueue;
extern "C" FilmNameQueue g_film_names;
extern "C" void __stdcall show_films(FilmNameQueue *queue, int film);

static __forceinline void tell(const ByteText &name)
{
    if (find_file_stamp(0x1701, g_empty_text, name.buffer->text))
        show_films(&g_film_names, add_seen_film(&name));
}

void GameInterface::research_item_done(int item, int silent)
{
    if (build_page)
        build_page->refill();
    if (g_production_panel)
        g_production_panel->research_done(item);
    if (!silent) {
        const char *text = g_parameters.items.elements[item].field_20;
        if (text) {
            ByteText name;
            name.make(text);
            tell(name);
            name.release();
        }
    }
    later_orders.research_done(item);
    if (OPEN()) {
        if (DIALOG(10))
            ((ConstructionDialog *)dialog)->research_done(item);
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->research_done(item);
    }
}

void GameInterface::show_text(const ByteText &text)
{
    tell(text);
}

void GameInterface::record_changed(int id, int other, BYTE change)
{
    if (g_production_panel)
        g_production_panel->record_changed(id, other, change);
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->record_changed(id, other, change);
}

void GameInterface::record_added(int id)
{
    if (g_production_panel)
        g_production_panel->record_added(id);
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->record_added(id);
}

// Something of an object changed: 1 and 2 a building's
void GameInterface::object_changed(CActive *unit, int change)
{
    if (selection_page)
        selection_page->object_changed(unit, change);
    if (buildings_page && IS_A(unit, OBJECT_BUILDING)
        && ((BYTE)change == 1 || (BYTE)change == 2))
        buildings_page->refill();
    if (OPEN() && DIALOG(10) && ((ConstructionDialog *)dialog)->changes_buildings()
        && IS_A(unit, OBJECT_BUILDING))
        ((ConstructionDialog *)dialog)->object_changed(unit, change);
}

void GameInterface::labs_changed()
{
    if (OPEN()) {
        if (DIALOG(12))
            ((ResearchesDialog *)dialog)->labs_changed();
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->refresh_queue_called();
    }
}

void GameInterface::building_enabled(int entry, int enabled)
{
    if (build_page)
        build_page->refill();
    if (g_production_panel)
        g_production_panel->building_enabled(entry, enabled);
}

// --- the console's text -----------------------------------------------------

// The window at +0x334 closed and what it was for let go of, inline
__forceinline void GameInterface::close_window()
{
    if (building_tip_shown > 0) {
        building_tip_shown = 0;
        clear_window(tip_building);
        if (building_tip && building_tip->is_window_open())
            building_tip->close_tip();
        clear_window(building_tip);
    }
}

void GameInterface::close_building_tip()
{
    close_window();
}

// A mission ends: the dialog open_statistics makes is shown in place of any other
void GameInterface::show_mission_end()
{
    if (dialog && dialog->is_window_open())
        dialog->close_window();
    close_window();
    set_window(dialog, open_statistics(1));
}

// Its text is UTF-16 in Lost Souls: the cast goes when the players' names are too
static __forceinline void colour_text(WideText *text, int colour)
{
    colour_text_called((WideText *)text, colour);
}

STATIC_TEXT(g_former_console_text, destruct_former_console_text)
STATIC_TEXT(g_former_wide_console_text, destruct_former_wide_console_text)
STATIC_TEXT(g_coloured_new_console_text, destruct_coloured_new_console_text)
STATIC_TEXT(g_coloured_console_text, destruct_coloured_console_text)
extern "C" BYTE g_set_console_text_statics;
extern "C" BYTE g_set_console_wide_text_statics;
extern "C" BYTE g_set_coloured_console_text_statics;
extern "C" BYTE g_set_coloured_console_wide_text_statics;

void GameInterface::set_console_text(Level *level, const WCHAR *text)
{
    int index = ::level_index(level);
    START_STATIC(g_former_console_text, g_set_console_text_statics, 1, destruct_former_console_text)
    share_static(g_former_console_text, console_texts[index]);
    if (!text) {
        WideText empty;
        empty.init();
        share(console_texts[index], empty);
        empty.release();
    } else
        console_texts[index].assign(text);
    if (!same(console_texts[index], g_former_console_text.buffer->text) && level == part->get_level()
        && !is_paused()) {
        share(shown_console_text, console_texts[index]);
        show_lasting_text(shown_console_text.buffer->text, 1);
    }
}

void GameInterface::set_console_wide_text(Level *level, const WideText &text)
{
    int index = ::level_index(level);
    START_STATIC(g_former_wide_console_text, g_set_console_wide_text_statics, 1,
                 destruct_former_wide_console_text)
    share_static(g_former_wide_console_text, console_texts[index]);
    share(console_texts[index], text);
    if (!same(console_texts[index], g_former_wide_console_text.buffer->text) && level == part->get_level()
        && !is_paused()) {
        share(shown_console_text, console_texts[index]);
        show_lasting_text(shown_console_text.buffer->text, 1);
    }
}

void GameInterface::set_coloured_console_text(Level *level, int colour, const WCHAR *text)
{
    START_STATIC(g_coloured_new_console_text, g_set_coloured_console_text_statics, 1,
                 destruct_coloured_new_console_text)
    if (text)
        g_coloured_new_console_text.assign(text);
    else {
        WideText empty;
        empty.init();
        share_static(g_coloured_new_console_text, empty);
        empty.release();
    }
    colour_text(&g_coloured_new_console_text, colour);
    set_console_wide_text(level, g_coloured_new_console_text);
}

void GameInterface::set_coloured_console_wide_text(Level *level, int colour, const WideText &text)
{
    START_STATIC(g_coloured_console_text, g_set_coloured_console_wide_text_statics, 1,
                 destruct_coloured_console_text)
    share_static(g_coloured_console_text, text);
    colour_text(&g_coloured_console_text, colour);
    set_console_wide_text(level, g_coloured_console_text);
}

// --- the time, the money, the pause -----------------------------------------

STATIC_TEXT(g_clock_time_am_text, destruct_clock_time_am_text)
STATIC_TEXT(g_clock_time_pm_text, destruct_clock_time_pm_text)
STATIC_TEXT(g_money_text, destruct_money_text)
STATIC_TEXT(g_pause_mode_in_interface_1_text, destruct_pause_mode_in_interface_1_text)
extern "C" BYTE g_format_time_statics;
extern "C" BYTE g_refresh_money_statics;
extern "C" BYTE g_show_pause_statics;

// Before noon and after, by the language table's formats
void GameInterface::format_time(int hour, int minute, WideText *out)
{
    START_STATIC(g_clock_time_am_text, g_format_time_statics, 1, destruct_clock_time_am_text)
    START_STATIC(g_clock_time_pm_text, g_format_time_statics, 2, destruct_clock_time_pm_text)
    if (!g_clock_time_am_text.buffer->length) {
        look_up_text(&g_clock_time_am_text, "translateClockTimeAM");
        look_up_text(&g_clock_time_pm_text, "translateClockTimePM");
    }
    if (hour >= 12) {
        if (hour > 12)
            hour -= 12;
        format_wide(out, g_clock_time_pm_text.buffer->text, hour, minute);
    } else
        format_wide(out, g_clock_time_am_text.buffer->text, hour, minute);
}

void GameInterface::forget_shown_money()
{
    shown_money = -1;
    shown_source_power = -1;
}

void GameInterface::refresh_money()
{
    if (g_game_state != GAME_EDITOR && child(g_top_bar, 0x2110) && child(g_top_bar, 0x2111)) {
        START_STATIC(g_money_text, g_refresh_money_statics, 1, destruct_money_text)
        shown_money = part->money;
        format_wide(&g_money_text, L"%d", shown_money);
        ((Control *)child(g_top_bar, 0x2110))->set_text(&g_money_text);
        shown_source_power = part->sum_of_sources();
        format_wide(&g_money_text, L"%d", shown_source_power);
        ((Control *)child(g_top_bar, 0x2111))->set_text(&g_money_text);
    }
}

void GameInterface::resume_or_refresh(int resumed)
{
    if (resumed) {
        paused_by_own = 0;
        show_pause(0, 0);
    }
    if (OPEN()) {
        if (DIALOG(10))
            ((ConstructionDialog *)dialog)->say_paused();
        else if (DIALOG(12))
            ((ResearchesDialog *)dialog)->say_paused();
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->say_paused();
    }
}

void GameInterface::show_pause(int paused, int always_marked)
{
    if (!child(g_text_panel, 0x2112))
        return;
    if (paused) {
        START_STATIC(g_pause_mode_in_interface_1_text, g_show_pause_statics, 1,
                     destruct_pause_mode_in_interface_1_text)
        if (g_pause_mode_in_interface_1_text.buffer->length == 0)
            look_up_text(&g_pause_mode_in_interface_1_text, "translatePauseMode");
        WideText text;
        text.buffer = g_pause_mode_in_interface_1_text.buffer;
        text.buffer->references++;
        int bits = g_turn_flags;
        if (bits & 4 && (~bits & 1 || paused_by_own || always_marked)) {
            text.assign(L"<l4>");
            text.append(g_pause_mode_in_interface_1_text.buffer->text);
        }
        show_lasting_text(text.buffer->text, 1);
        text.release();
    } else {
        share(shown_console_text, console_texts[level_index]);
        show_lasting_text(shown_console_text.buffer->text, 1);
    }
}

void GameInterface::show_pause_if_paused(int always_marked)
{
    if (is_paused())
        show_pause(1, always_marked);
}

// --- what's selected --------------------------------------------------------

int GameInterface::select_alone(CountedObject *object)
{
    give_up_mouse_action(0);
    unselect(0);
    int selected;
    if (!object)
        selected = 1;
    else
        selected = select((CActive *)object, 1, level_index);
    show_selection_again(1, 0, 0);
    return selected;
}

int GameInterface::select_too(CountedObject *object)
{
    give_up_mouse_action(0);
    int selected = select((CActive *)object, 1, level_index);
    show_selection_again(1, 0, 0);
    return selected;
}

int GameInterface::select_only(CountedObject *object, int told)
{
    unselect(0);
    if (!object)
        return 1;
    return select((CActive *)object, told, level_index);
}

// --- the panel's tabs -------------------------------------------------------

// The tabs of the panel's pages, or 0 without the panel
static __forceinline TabControl *tabs()
{
    return (TabControl *)child(g_selection_panel, 0x210d);
}

void GameInterface::show_next_tab()
{
    if (g_panels_shown & 0x10 && g_selection_panel && g_selection_panel->control(0x210d)
        && tabs()->page_index != -1) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->show_next_tab();
        else
            ((ItemPage *)tabs()->current())->show_next_tab();
    }
}

void GameInterface::show_next_production_tab()
{
    if (g_panels_shown & 0x20 && g_production_panel && g_production_panel->page_tabs
        && g_production_panel->page_tabs->page_index != -1)
        ((ItemPage *)g_production_panel->page_tabs->current())->show_next_tab();
}

// The items of the page shown by the panel (its bit of g_panels_shown 0x10) or
// by the window (0x20) moved
static __forceinline SelectionPage *shown_page()
{
    return (SelectionPage *)tabs()->current();
}

#define MOVE_ITEMS(in_panel, move_commands, move_items)                         \
    if (in_panel) {                                                             \
        if (g_panels_shown & 0x10 && g_selection_panel && g_selection_panel->control(0x210d) \
            && tabs()->page_index != -1) {                                      \
            if (shown_page()->class_bits() == 1) {                              \
                SelectionPage *page = shown_page();                             \
                if (page->shown_kind && page->is_own)                           \
                    shown_page()->move_commands();                              \
            } else {                                                            \
                ((ItemPage *)tabs()->current())->move_items(0);                 \
            }                                                                   \
        }                                                                       \
    } else if (g_panels_shown & 0x20 && g_production_panel && g_production_panel->page_tabs \
               && g_production_panel->page_tabs->page_index != -1) {            \
        ((ItemPage *)g_production_panel->page_tabs->current())->move_items(0);  \
    }

// The forms 0 and 1 of g_panels_shown have the panel move by the first two and
// the window by the others; in the forms 2 and 3 it's the other way round
extern "C" void scroll_panel_back()
{
    MOVE_ITEMS((g_panels_shown & 3) == 0 || (g_panels_shown & 3) == 1, scroll_commands_back, scroll_back)
}

extern "C" void scroll_panel_forward()
{
    MOVE_ITEMS((g_panels_shown & 3) == 0 || (g_panels_shown & 3) == 1, scroll_commands_forward,
               scroll_forward)
}

extern "C" void scroll_panel_vertical_back()
{
    MOVE_ITEMS((g_panels_shown & 3) == 2 || (g_panels_shown & 3) == 3, scroll_commands_back, scroll_back)
}

extern "C" void scroll_panel_vertical_forward()
{
    MOVE_ITEMS((g_panels_shown & 3) == 2 || (g_panels_shown & 3) == 3, scroll_commands_forward,
               scroll_forward)
}

void GameInterface::show_first_tab()
{
    if (selection_page && g_panels_shown & 0x10)
        show_tab(page_tabs[0]);
}

void GameInterface::show_tab(int tab)
{
    if (tabs()->page_index != -1 && tabs()->page_index != tab) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->tab_changed(1, 0);
        else
            ((ItemPage *)tabs()->current())->keep_tips_shown(1, 0);
        if (tabs()->pages.get(tab)) {
            if (tabs()->pages.get(tab)->class_bits() == 1)
                ((SelectionPage *)tabs()->pages.get(tab))->tab_changed(0, 1);
            else
                ((ItemPage *)tabs()->pages.get(tab))->keep_tips_shown(0, 1);
        }
    }
    shown_tab = tab;
    tabs()->show_page(tab);
}

// --- the part shown ---------------------------------------------------------

static __forceinline PlayerPart *part_in(Player *player, int level)
{
    return player->part_in(level);
}

void GameInterface::show_level_if_none(Level *level)
{
    if (!part && level)
        show_part(part_in(g_players[0], ::level_index(level)));
}

// Another part shown: what's kept for the race and the level is made again,
// and a dialog that's of the old one's closed
void GameInterface::show_part(PlayerPart *part)
{
    if (this->part) {
        give_up_mouse_action(1);
        this->part->set_game_interface(0);
    }
    this->part = part;
    if (!part)
        return;
    part->set_game_interface(this);
    if (!later_orders.records_taken)
        later_orders.take_records(this->part->player->race, 1);
    level_music.set_race(this->part->player->race);
    int shown = 0;
    if (!order_marks.marked_part) {
        shown = 1;
        order_marks.set_part(this->part);
    }
    if (this->part->get_level()) {
        int level = this->part->get_level_index();
        if (level != -1) {
            level_index = level;
            if (!shown) {
                shown = 1;
                order_marks.set_part(this->part);
            }
            show_selection_again(1, 1, 0);
            if (child(g_text_panel, 0x2112) && !is_paused()) {
                share(shown_console_text, console_texts[level]);
                show_lasting_text(shown_console_text.buffer->text, 1);
            }
        }
    } else
        level_index = 0;
    if (!shown)
        order_marks.set_part(this->part);
    if (build_page)
        build_page->refill();
    if (buildings_page)
        buildings_page->refill();
    if (platoons_page)
        platoons_page->refill();
    if (vehicles_page)
        vehicles_page->refill_sorts();
    if (dialog) {
        if (dialog->is_window_open()) {
            if (DIALOG(16) || DIALOG(17) || DIALOG(20) || DIALOG(22)
                || DIALOG(10) && ((ConstructionDialog *)dialog)->makes_records()
                || DIALOG(12) || DIALOG(14) || DIALOG(20)
                || DIALOG(18) && ((GiftDialog *)dialog)->get_is_money() == 1)
                return;
            dialog->close(-1);
            clear_window(dialog);
        } else
            clear_window(dialog);
    }
}

// Whether a list has a live element; if not, it's given back
static __forceinline int any(ListSlot *slot)
{
    int i = -1;
    if (!slot->array)
        return 0;
    if (!slot->next(&i) && slot->array) {
        slot->array->deleting_destructor(1);
        slot->array = 0;
    }
    if (!slot->array)
        return 0;
    return 1;
}

// Whether what's selected takes the player's orders: its first live object
// is the player's, and of one of two kinds
int GameInterface::can_order_selected()
{
    if (any(&selected[level_index])) {
        int i = -1;
        List<Inline>::next_live(selected[level_index].array, i);
        MapObject *object = (MapObject *)selected[level_index].array->elements[i];
        if (object->player_part()
            && bit_of(object->player_part()) == bit_of(part)
            && (IS_A(object, OBJECT_VEHICLE)
                || IS_A(object, OBJECT_UNIT_LIST)))
            return 1;
    }
    return 0;
}

void GameInterface::building_removed(Building *building)
{
    if (buildings_page)
        buildings_page->refill();
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->building_changed(building, 0);
    if (building && building->get_makes_units()) {
        for (int i = 0; i < building_groups.count; i++)
            if (building == *&building_groups.elements[i].building) {
                if (i != -1)
                    building_groups.remove_at(i);
                return;
            }
    }
}

// --- the keys ---------------------------------------------------------------

// Whether the key a command's key is held with is down: with none, that no
// such key is
static __forceinline int held(int key)
{
    return key ? g_keyboard[key] & 0x80 : !dialog_command_key();
}

// Whether there's more than the one level
static __forceinline int several_levels()
{
    int levels = 0;
    int i;
    for (i = 0; i < 4; i++)
        if (g_levels[i])
            levels++;
    if (levels > 1 || g_campaign_script)
        return 1;
    for (i = 1; i < 4; i++)
        if (g_levels[i])
            return 1;
    return g_campaign_script != 0;
}

// Whether a key is a command's, by its place: one that's for games with one
// level or for those with more (bits 5 and 4)
static __forceinline int gives(int place, int key, int more)
{
    return g_command_keys[place].key == key
           && g_command_table[place].command_bits & (more ? 0x10 : 0x20)
           && (g_command_table[place].command_bits & 8 || held(g_command_keys[place].held_key));
}

extern "C" int __stdcall key_gives_command(int place, int key)
{
    int more = several_levels();
    if (gives(place, key, more))
        return 1;
    return 0;
}

// Whether a command's key is down, by its number
extern "C" BYTE __stdcall is_command_key_down(int number)
{
    if (!g_focus_window && g_game_state < GAME_NONE && g_command_places[number] != -1
        && g_command_keys[g_command_places[number]].key)
        return g_keyboard[g_command_keys[g_command_places[number]].key] >> 7;
    return 0;
}

// Whether command 234's key is held
extern "C" int are_arrow_keys_down()
{
    int place = g_command_places[234];
    if (place != -1 && g_keyboard[g_command_keys[place].key] & 0x80
        && held(g_command_keys[place].held_key))
        return 1;
    return 0;
}

int GameInterface::dialog_key_pressed(int key, int *paused)
{
    *paused = 0;
    if (g_command_places[152] != -1 && key_gives_command(g_command_places[152], key)) {
        if (!(g_forbidden_commands & 2))
            switch_construction_dialog();
        return 1;
    }
    if (g_command_places[153] != -1 && key_gives_command(g_command_places[153], key)) {
        if (!(g_forbidden_commands & 1))
            switch_research_dialog(0);
        return 1;
    }
    if (g_command_places[154] != -1 && key_gives_command(g_command_places[154], key)) {
        if (!(g_forbidden_commands & 4))
            switch_upgrade_dialog();
        return 1;
    }
    if (g_command_places[168] != -1 && key_gives_command(g_command_places[168], key)
        && !(g_turn_flags & TURNS_NETWORK)) {
        switch_pause();
        *paused = 1;
        return 1;
    }
    return 0;
}

int GameInterface::interface_key_pressed(unsigned key, BYTE state)
{
    if (state & 0x80)
        return 0;
    key &= 0xff;
    if (key == 1) {
        cancel_mouse_action();
        return 1;
    }
    if (is_paused() && g_turn_flags & TURNS_NETWORK
        && !(g_command_places[168] != -1 && key_gives_command(g_command_places[168], key)))
        return 1;
    return press_command_key(key, 1);
}

int GameInterface::interface_key_released(BYTE key)
{
    if (!stopped())
        return press_command_key(key, 0);
    return 1;
}

int GameInterface::press_command_key(int key, int pressed)
{
    int more = several_levels();
    for (int i = 0; i < 210; i++) {
        if (gives(i, key, more)
            && (pressed ? g_command_table[i].command_bits & 1 : g_command_table[i].command_bits & 2)) {
            int command = g_command_table[i].command_number;
            if (command >= 134 && command <= 281) {
                do_interface_command(g_command_table[i].command_number, pressed, 1);
                return 1;
            }
            int button = selection_commands.index_of(command);
            if (button != -1 && selection_commands.elements[button].works_by_key) {
                if (selection_page)
                    selection_page->press_command(button);
                return 1;
            }
        }
    }
    return 0;
}

// --- the mouse --------------------------------------------------------------

int GameInterface::mouse_moved_over_map(const Position *position, BYTE keys)
{
    choose_order_cursor(keys);
    return 1;
}

int GameInterface::right_pressed_on_map(const Position *position, int keys)
{
    right_button_down = 1;
    return 1;
}

int GameInterface::right_let_go_on_map(const Position *position, int keys)
{
    return 1;
}

int GameInterface::right_released_on_map(const Position *position, int keys)
{
    if (right_button_down) {
        right_button_down = 0;
        cancel_mouse_action();
    }
    return 1;
}

// Whether the current view shows the surface
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
    return 0;
}

// The cursor for what an order would do on the tile the mouse is over
void GameInterface::choose_order_cursor(int keys)
{
    if (mouse_state == 4) {
        int x = g_tile_under_mouse_x;
        int y = g_tile_under_mouse_y;
        RECT edges = part->get_level()->edges;
        if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
            int cursor = order_marks.place_over_tile(x, y, !view_surface(), keys, 0, -1);
            if (cursor != order_cursor_shown) {
                order_cursor_shown = cursor;
                give_up_level();
            }
        }
    }
}

// The tiles in sight
void GameInterface::get_shown_tiles(RECT *out)
{
    int x1 = g_drawn_left;
    int x2 = g_drawn_right;
    int y1 = g_drawn_top;
    int y2 = g_drawn_bottom;
    if (x1 < part->get_level()->edges.left)
        x1 = part->get_level()->edges.left;
    if (x1 >= part->get_level()->edges.right)
        x1 = part->get_level()->edges.right - 1;
    if (x2 < part->get_level()->edges.left)
        x2 = part->get_level()->edges.left;
    if (x2 >= part->get_level()->edges.right)
        x2 = part->get_level()->edges.right - 1;
    if (y1 < part->get_level()->edges.top)
        y1 = part->get_level()->edges.top;
    if (y1 >= part->get_level()->edges.bottom)
        y1 = part->get_level()->edges.bottom - 1;
    if (y2 < part->get_level()->edges.top)
        y2 = part->get_level()->edges.top;
    if (y2 >= part->get_level()->edges.bottom)
        y2 = part->get_level()->edges.bottom - 1;
    if (x1 < x2) {
        out->left = x1;
        out->right = x2;
    } else {
        out->left = x2;
        out->right = x1;
    }
    if (y1 < y2) {
        out->top = y1;
        out->bottom = y2;
    } else {
        out->top = y2;
        out->bottom = y1;
    }
}

void GameInterface::get_shown_cells(RECT *out)
{
    get_shown_tiles(out);
    out->left >>= 2;
    out->right >>= 2;
    out->top >>= 2;
    out->bottom >>= 2;
}

// 256 points of a shape, -1 for none, by fours: each four's least x and
// greatest y, in the grid's cells
extern "C" void __stdcall cell_spans_of(const Span *points, Span *out)
{
    memset(out, 0xff, 64 * sizeof *out);
    for (int i = 0; i < 256; i++)
        if (points[i].first != -1) {
            int cell = i >> 2;
            int x = points[i].first >> 2;
            int y = points[i].last >> 2;
            if (out[cell].first == -1) {
                out[cell].first = x;
                out[cell].last = y;
            } else {
                if (x < out[cell].first)
                    out[cell].first = x;
                if (y > out[cell].last)
                    out[cell].last = y;
            }
        }
}

extern "C" int __stdcall cell_corner_bits(int x, int y)
{
    return corners(x, y);
}

// Whether any tile of a cell has them
extern "C" int __stdcall cell_has_corners(int x, int y)
{
    int left = x * 4;
    int right = left + 3;
    int top = y * 4;
    int bottom = top + 3;
    for (int j = top; j <= bottom; j++)
        for (int i = left; i <= right; i++)
            if (corners(i, j))
                return 1;
    return 0;
}

// --- the notices of diplomacy -----------------------------------------------

STATIC_TEXT(g_dialog_player_become_ally_in_interface_1_text,
            destruct_dialog_player_become_ally_in_interface_1_text)
STATIC_TEXT(g_dialog2_players_neutral_text, destruct_dialog2_players_neutral_text)
STATIC_TEXT(g_dialog_player_become_enemy_text, destruct_dialog_player_become_enemy_text)
STATIC_TEXT(g_dialog2_players_enemies_text, destruct_dialog2_players_enemies_text)
STATIC_TEXT(g_dialog_alliance_request_text, destruct_dialog_alliance_request_text)
STATIC_TEXT(g_dialog_alliance_rejected_text, destruct_dialog_alliance_rejected_text)
STATIC_TEXT(g_dialog_player_become_ally_in_interface_2_text,
            destruct_dialog_player_become_ally_in_interface_2_text)
STATIC_TEXT(g_dialog2_players_allies_text, destruct_dialog2_players_allies_text)
STATIC_TEXT(g_dialog_player_become_neutral_text, destruct_dialog_player_become_neutral_text)
extern "C" BYTE g_diplomacy_changed_statics;
extern "C" BYTE g_diplomacy_changed_statics_2;

#define NOTICE(string, guard, bit, destroyed, key)                              \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (!string.buffer->length)                                                 \
        look_up_text(&string, key);

// Whether a player's part in level 0 has an AI that isn't on (feature 0)
static __forceinline int idle(int number)
{
    return g_players[number]->part_in(0)
        && g_players[number]->part_in(0)->get_ai()
        && !(g_players[number]->part_in(0)->get_ai()->features & 1);
}

// Only in a skirmish: one level, and no script of its own
void GameInterface::diplomacy_changed(int number, int other, int change)
{
    WideText text;
    text.init();
    WideText name;
    name.init();
    int mission = 0;
    WideText other_name;
    other_name.init();
    int own = player_number(part);
    if (g_players[number] && g_players[other]) {
        redraw_whole_map();
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels > 1)
            goto done;
        for (int j = 1; j < 4; j++)
            if (g_levels[j]) {
                mission = 1;
                break;
            }
        if (g_campaign_script || mission
            || g_players[number]->control == 2 && g_players[other]->control == 2
            || number != own && other != own || idle(number) || idle(other))
            goto done;
        g_players[number]->copy_name((WideText *)&name);
        name_by_race(&name, g_players[number]->race);
        colour_text_called(&name, g_players[number]->colour);
        g_players[other]->copy_name((WideText *)&other_name);
        name_by_race(&other_name, g_players[other]->race);
        colour_text_called(&other_name, g_players[other]->colour);
        switch (change) {
        case 0:
            if (own == number) {
                if (OPEN() && DIALOG(16))
                    break;
                NOTICE(g_dialog_player_become_ally_in_interface_1_text, g_diplomacy_changed_statics, 1,
                       destruct_dialog_player_become_ally_in_interface_1_text,
                       "translateDialogPlayerBecomeAlly")
                format_wide(&text, g_dialog_player_become_ally_in_interface_1_text.buffer->text,
                            other_name.buffer->text);
                show_message(text.buffer->text);
            } else if (own == other) {
                NOTICE(g_dialog_player_become_ally_in_interface_2_text, g_diplomacy_changed_statics, 2,
                       destruct_dialog_player_become_ally_in_interface_2_text,
                       "translateDialogPlayerBecomeAlly")
                format_wide(&text, g_dialog_player_become_ally_in_interface_2_text.buffer->text,
                            name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(g_dialog2_players_allies_text, g_diplomacy_changed_statics, 4,
                       destruct_dialog2_players_allies_text,
                       "translateDialog2PlayersAllies")
                format_wide(&text, g_dialog2_players_allies_text.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 1:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(g_dialog_player_become_neutral_text, g_diplomacy_changed_statics, 8,
                       destruct_dialog_player_become_neutral_text,
                       "translateDialogPlayerBecomeNeutral")
                format_wide(&text, g_dialog_player_become_neutral_text.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(g_dialog2_players_neutral_text, g_diplomacy_changed_statics, 0x10,
                       destruct_dialog2_players_neutral_text,
                       "translateDialog2PlayersNeutral")
                format_wide(&text, g_dialog2_players_neutral_text.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 2:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(g_dialog_player_become_enemy_text, g_diplomacy_changed_statics, 0x20,
                       destruct_dialog_player_become_enemy_text,
                       "translateDialogPlayerBecomeEnemy")
                format_wide(&text, g_dialog_player_become_enemy_text.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(g_dialog2_players_enemies_text, g_diplomacy_changed_statics, 0x40,
                       destruct_dialog2_players_enemies_text,
                       "translateDialog2PlayersEnemies")
                format_wide(&text, g_dialog2_players_enemies_text.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 3:
            if (own == other) {
                NOTICE(g_dialog_alliance_request_text, g_diplomacy_changed_statics, 0x80,
                       destruct_dialog_alliance_request_text,
                       "translateDialogAllianceRequest")
                format_wide(&text, g_dialog_alliance_request_text.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 4:
            if (own == number) {
                NOTICE(g_dialog_alliance_rejected_text, g_diplomacy_changed_statics_2, 1,
                       destruct_dialog_alliance_rejected_text,
                       "translateDialogAllianceRejected")
                format_wide(&text, g_dialog_alliance_rejected_text.buffer->text, other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        }
    }
done:
    other_name.release();
    other_name.buffer = 0;
    name.release();
    name.buffer = 0;
    text.release();
}

// --- the end of a mission ---------------------------------------------------

STATIC_TEXT(g_end_mission_question_text, destruct_end_mission_question_text)
STATIC_TEXT(g_end_mission_question_good_resources_text, destruct_end_mission_question_good_resources_text)
STATIC_TEXT(g_end_mission_question_resources_not_secure_text,
            destruct_end_mission_question_resources_not_secure_text)
extern "C" BYTE g_get_end_question_statics;

// The same as share, the count reached through the string shared
static __forceinline void share_from(WideText &to, const WideText &from)
{
    to.release();
    to.buffer = from.buffer;
    from.buffer->references++;
}

// What's asked before a mission is left: with the money the player's part in
// the base has to send, and whether anyone there can take it
void GameInterface::get_end_question(WideText *out)
{
    PlayerPart *base = part->player->part_in(0);
    START_STATIC(g_end_mission_question_text, g_get_end_question_statics, 1,
                 destruct_end_mission_question_text)
    START_STATIC(g_end_mission_question_good_resources_text, g_get_end_question_statics, 2,
                 destruct_end_mission_question_good_resources_text)
    START_STATIC(g_end_mission_question_resources_not_secure_text, g_get_end_question_statics, 4,
                 destruct_end_mission_question_resources_not_secure_text)
    if (!g_end_mission_question_text.buffer->length) {
        look_up_text(&g_end_mission_question_text, "translateEndMissionQuestion");
        look_up_text(&g_end_mission_question_good_resources_text, "translateEndMissionQuestionGoodResources");
        look_up_text(&g_end_mission_question_resources_not_secure_text,
                     "translateEndMissionQuestionResourcesNotSecure");
    }
    int money;
    if (!base) {
        share_from(*out, g_end_mission_question_text);
        return;
    }
    if (base->has_money_to_send(&money)) {
        if (base->has_no_enemy_left())
            format_wide(out, g_end_mission_question_good_resources_text.buffer->text, money);
        else
            format_wide(out, g_end_mission_question_resources_not_secure_text.buffer->text, money);
    } else
        share_from(*out, g_end_mission_question_text);
}

// --- shown again ------------------------------------------------------------

// A text added at the end, its length read again for each use
static __forceinline void append_again(WideText &to, const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    if (!to.buffer)
        to.reserve(length);
    else if (to.buffer->references > 1 || to.buffer->room < to.buffer->length + length)
        to.reserve(to.buffer->length + length);
    WideText::Buffer *buffer = to.buffer;
    memcpy(buffer->text + buffer->length, text, length * sizeof(WCHAR));
    buffer->text[buffer->length + length] = 0;
    buffer->length += length;
}

STATIC_TEXT(g_pause_mode_in_interface_2_text, destruct_pause_mode_in_interface_2_text)
extern "C" BYTE g_forget_shown_status_statics;

// The weather, the time and the console's text unknown, and shown again;
// while the game is paused, the pause in the console's place
void GameInterface::forget_shown_status()
{
    shown_temperature = 0x80000000;
    shown_wind_x = 0x80000000;
    shown_hour = 0xff;
    shown_minute = 0xff;
    WideText empty;
    empty.init();
    share(shown_console_text, empty);
    empty.release();
    refresh_status_line();
    if (is_paused()) {
        START_STATIC(g_pause_mode_in_interface_2_text, g_forget_shown_status_statics, 1,
                     destruct_pause_mode_in_interface_2_text)
        if (g_pause_mode_in_interface_2_text.buffer->length == 0)
            look_up_text(&g_pause_mode_in_interface_2_text, "translatePauseMode");
        WideText text;
        text.buffer = g_pause_mode_in_interface_2_text.buffer;
        text.buffer->references++;
        int bits = g_turn_flags;
        if (bits & 4 && (~bits & 1 || paused_by_own)) {
            text.assign(L"<l4>");
            append_again(text, g_pause_mode_in_interface_2_text.buffer->text);
        }
        show_lasting_text(text.buffer->text, 1);
        text.release();
    }
}

// --- the voices -------------------------------------------------------------

extern "C" WordArray g_voices_found;
extern "C" BYTE g_voices_found_made;

extern "C" void destruct_voices_found()
{
    destruct_array(&g_voices_found, &WordArray::vftable, (unsigned *)0);
}

// Whether an entry is for an item no one can research: it needs itself
static __forceinline int never(const ParameterEntry *entry)
{
    if (!entry->needed_item_count)
        return 0;
    unsigned item = *entry->needed_items;
    return g_parameters.items.elements[item].needed_item_count
        && *(unsigned *)g_parameters.items.elements[item].needed_items == item;
}

// The voices of the race's vehicles, each once, held: those of the groups of
// the type 1, by each one's first entry, but for the flying ones and those
// that can't be had
void GameInterface::find_voices()
{
    if (!(g_voices_found_made & 1)) {
        g_voices_found_made |= 1;
        set_vftable(&g_voices_found, &WordArray::vftable);
        g_voices_found.elements = 0;
        g_voices_found.grow_by = 0;
        g_voices_found.room = 0;
        g_voices_found.count = 0;
        atexit(destruct_voices_found);
    }
    if (g_voices_found.count > 0)
        g_voices_found.count = 0;
    VoiceArray *voices = &this->voices;
    if (voices->count > 0) {
        WaitingVoice *gone = voices->elements;
        for (int count = voices->count; count; count--, gone++)
            gone->deleting_destructor(0);
        voices->count = 0;
    }
    int race = part->player->race;
    int groups = g_parameters.groups.count;
    for (int i = 0; i < groups; i++) {
        int id = i << 16;
        const ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
        if (group->side != race || group->entry_type != 1)
            continue;
        const ParameterEntry *entry = &group->entries[id & 0xffff];
        if (never(entry))
            continue;
        const ParameterValue *values = entry->values;
        if ((values[0x98 / 4].word >> 3 & 7) == 2)
            continue;
        unsigned voice = values[0x5c / 4].word;
        if (voice == -1)
            continue;
        int found;
        for (found = 0; found < g_voices_found.count; found++)
            if (g_voices_found.elements[found] == voice)
                break;
        if (found != g_voices_found.count)
            continue;
        int index = g_voices_found.count;
        g_voices_found.set_size(index + 1, -1, 1);
        g_voices_found.elements[index] = voice;
        MessageSoundArray *made = load_message_sounds(values[0x5c / 4].word);
        if (made) {
            int last = voices->count;
            voices->set_size(last + 1, -1, 1);
            MessageSoundArray *old = voices->elements[last].voice;
            voices->elements[last].voice = made;
            made->references++;
            if (old)
                old->release_reference();
            made->release_reference();
        }
    }
}
