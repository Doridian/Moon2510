// The interface (GameInterface, src/game.h) made, destroyed, saved and
// loaded, with what's a game's own menu; and what's of a level it forgets
// when that one goes.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "interface.h"
#include "levels.h"
#include "lists.h"
#include "menu.h"
#include "mission.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "production.h"
#include "serial.h"
#include "stream.h"
#include "turnflags.h"
#include "playercontrol.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_frame_count;           // the tick
extern "C" const GUID g_no_guid;        // no id
extern "C" int *g_command_objects;      // the objects a command is for (src/orders.cpp),
extern "C" int g_command_objects_room;  // and how many there's room for
extern "C" const CursorTable::Values g_cursors_before_selection;
extern "C" const CursorTable::Values g_no_cursors;
extern "C" int is_command_before(const MenuCommand *a, const MenuCommand *b);
extern "C" void forget_gift_amount();   // the money given: the first amount again

// What the panel's pages show (src/pagestatics.cpp)
extern "C" CountedObject *g_selected_object;
extern "C" ObjectArray g_page_buildings;
const int VEHICLE_LISTS = 14;
extern "C" VehicleArray g_vehicles_by_sort[VEHICLE_LISTS];
extern "C" PageArray<PagePlace, PagePlaceArray> g_page_places;
extern "C" Building *g_production_building;
extern "C" CountedObject *g_page_builder;
extern "C" ObjectArray g_models_shown;
extern "C" MapObject *g_designed_object;
extern "C" ObjectArray g_dialog_objects;

const int LEVELS = 4;
const int PLAYERS = 16;
const int NOT_SHOWN = 0x80000000;

// The menus in the executable's resources
const int MENU_LEVELS = 0x2000;         // of a game in more than one level
const int MENU_ALONE = 0x2001;
const int MENU_MACHINES = 0x2002;
const int MENU_CAMPAIGN = 0x2003;

const int MENU_SAVE = 0x2002;           // an item of theirs (src/gamepanel.cpp)

// A counted object let go of, its variable emptied
template <class T>
static inline void let_go_slot(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

template <class T>
static inline void let_go_shown(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

// A list emptied, its room kept: its elements let go of by their deleting
// destructor, inline, or by their destructor
template <class A>
static inline void empty_deleting(A &list)
{
    if (list.count > 0) {
        ArrayElement *gone = (ArrayElement *)list.elements;
        for (int count = list.count; count; count--, gone++)
            gone->deleting_destructor(0);
        list.count = 0;
    }
}

template <class A>
static inline void empty(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            let_go(*gone);
        list.count = 0;
    }
}

template <class A>
static inline void empty_calling(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            FUN_004048d0(gone);
        list.count = 0;
    }
}

static inline void construct(NumberBlock *numbers)
{
    numbers->room = 0;
    numbers->number_count = 0;
    numbers->numbers = 0;
}

static inline void destroy(NumberBlock *numbers)
{
    if (numbers->numbers)
        deallocate(numbers->numbers);
}

// The players' files as none has come
static inline void forget_files(FilesOfPlayer *files)
{
    files->is_awaited = 0;
    files->has_come = 0;
    if (files->file_ids.count > 0)
        files->file_ids.count = 0;
    files->first_id = g_no_guid;
    files->second_id = g_no_guid;
}

// The tip closed and let go of
static inline void close_tip(GameInterface *game)
{
    game->building_tip_shown = 0;
    let_go_slot(game->tip_building);
    if (game->building_tip && game->building_tip->is_window_open())
        game->building_tip->close_tip();
    if (game->building_tip)
        game->building_tip->release_reference();
    game->building_tip = 0;
}

static inline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (g_levels[i])
            open++;
    return open;
}

// Whether a level but the first is open
static inline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (g_levels[i])
            return 1;
    return 0;
}

static inline MenuWindow *make_menu(int id)
{
    MenuWindow *menu = (MenuWindow *)allocate_cleared(sizeof(MenuWindow));
    return menu ? menu->construct(LoadMenuA(0, MAKEINTRESOURCE(id))) : 0;
}

// The network games' has nothing to save by in the executable: it was made for games that can't be
static MenuWindow *network_menu()
{
    MenuWindow *menu = make_menu(MENU_MACHINES);
    if (menu && menu->items.count > 0) {
        MenuWindow *main = (MenuWindow *)menu->items.elements[0];
        main->insert_item(0, MF_BYPOSITION | MF_SEPARATOR, 0, 0);
        main->insert_item(0, MF_BYPOSITION, MENU_SAVE, L"translateMenuSave");
    }
    return menu;
}

static inline MenuWindow *game_menu()
{
    if (levels_open() >= 2 || other_levels())
        return make_menu(MENU_LEVELS);
    if (g_turn_flags & TURNS_NETWORK)
        return network_menu();
    if (g_campaign_script)
        return make_menu(MENU_CAMPAIGN);
    return make_menu(MENU_ALONE);
}

GameInterface *GameInterface::construct()
{
    int i;
    SavedObject::construct();
    for (i = 0; i < LEVELS; i++)
        selected[i].array = 0;
    construct_array(&groups);
    order_marks.construct();
    construct_array(&building_groups);
    cursors.construct();
    drag_from.x = 0;
    drag_from.y = 0;
    drag_from.z = 0;
    drag_to.x = 0;
    drag_to.y = 0;
    drag_to.z = 0;
    selection_commands.construct(is_command_before);
    set_vftable(&selection_commands, &SelectionCommandArray::vftable);
    construct_array(&kept_views);
    last_event_place.x = 0;
    last_event_place.y = 0;
    last_event_place.z = 0;
    later_orders.construct();
    for (i = 0; i < LEVELS; i++)
        console_texts[i].init();
    level_music.construct();
    tip_building = 0;
    dialog = 0;
    selection_page = 0;
    build_page = 0;
    buildings_page = 0;
    platoons_page = 0;
    vehicles_page = 0;
    shown_console_text.init();
    building_tip = 0;
    construct_array(&voices);
    ::construct(&last_sent_numbers);
    ::construct(&changed_numbers);
    ::construct(&last_own_numbers);
    for (i = 0; i < PLAYERS; i++)
        ::construct(&last_objects_by_player[i]);
    message_objects.array = 0;
    for (i = 0; i < PLAYERS; i++) {
        files_by_player[i].is_awaited = 0;
        files_by_player[i].has_come = 0;
        construct_array(&files_by_player[i].file_ids);
        files_by_player[i].first_id = g_no_guid;
        files_by_player[i].second_id = g_no_guid;
    }
    set_vftable(this, &GameInterface::vftable);

    chosen_group = -1;
    ticks_to_first_refresh = -1;
    building_to_order = -1;
    part = 0;
    is_first_update = 1;
    mouse_state = 0;
    drag_keys = 0;
    click_command = 2;
    let_go_shown(selection_page);
    let_go_shown(build_page);
    let_go_shown(buildings_page);
    let_go_shown(platoons_page);
    let_go_shown(vehicles_page);
    menu_window = 0;
    recording_state = 0;
    shown_tab = 0;
    vehicles_sort = -1;
    last_event_place.z = 0xffff;
    last_event = -1;
    let_go_shown(dialog);
    shown_temperature = NOT_SHOWN;
    shown_wind_y = NOT_SHOWN;
    shown_wind_x = NOT_SHOWN;
    pressed_x = -1;
    pressed_y = -1;
    ticks_to_refresh_pages = 0;
    offer_ticks_left = 0;
    shown_money = -1;
    shown_source_power = -1;
    shown_minute = 0xff;
    shown_hour = 0xff;
    ticks_to_refresh_commands = 15;
    field_288 = 0;
    is_putting_building = 0;
    has_building_to_order = 0;
    right_button_down = 0;
    clicked_frame = g_frame_count - 10000;
    clicked_cursor = 0;
    building_tip_shown = 0;
    let_go_slot(tip_building);
    let_go_shown(building_tip);
    tip_mouse_y = 0;
    tip_mouse_x = 0;
    waiting_bytes = 0;
    waiting_size = 0;
    encoded = 0;
    encoded_room = 0;
    own_pause_count = 0;
    paused_by_own = 0;
    levels_to_refresh = 0;
    changed_levels = 0;
    reach_ticks_left = -1;
    changed_reaches = 0;
    is_defeated = 0;
    next_unit_indices[0] = -1;
    next_unit_indices[1] = -1;
    next_unit_indices[2] = -1;
    next_unit_indices[3] = -1;
    for (i = 0; i < PLAYERS; i++)
        last_objects_by_player[i].number_count = 0;
    for (i = 0; i < PLAYERS; i++)
        forget_files(&files_by_player[i]);
    sends_commands = 0;
    return this;
}

void GameInterface::destruct()
{
    int i;
    set_vftable(this, &GameInterface::vftable);
    if (menu_window) {
        menu_window->close_menu();
        menu_window = 0;
    }
    if (building_tip_shown > 0)
        close_tip(this);
    let_go_slot(g_selected_object);
    empty_deleting(g_page_buildings);
    for (i = 0; i < VEHICLE_LISTS; i++)
        empty_deleting(g_vehicles_by_sort[i]);
    if (g_page_places.count > 0) {
        PagePlace *gone = g_page_places.elements;
        for (int count = g_page_places.count; count; count--, gone++)
            gone->deleting_destructor(0);
        g_page_places.count = 0;
    }
    let_go_slot(g_production_building);
    let_go_slot(g_page_builder);
    empty_deleting(g_models_shown);
    let_go_slot(g_designed_object);
    empty_deleting(g_dialog_objects);
    let_go_slot(tip_building);
    forget_gift_amount();
    voices.set_size(0, -1, 1);
    if (waiting_bytes)
        deallocate(waiting_bytes);
    if (encoded)
        deallocate(encoded);
    if (g_command_objects)
        deallocate(g_command_objects);
    g_command_objects = 0;
    g_command_objects_room = 0;

    for (i = PLAYERS - 1; i >= 0; i--)
        files_by_player[i].file_ids.destruct();
    if (message_objects.array)
        delete_object_array(&message_objects.array);
    for (i = PLAYERS - 1; i >= 0; i--)
        last_objects_by_player[i].destruct();
    destroy(&last_own_numbers);
    destroy(&changed_numbers);
    destroy(&last_sent_numbers);
    set_vftable(&voices, &VoiceArray::vftable);
    if (voices.elements) {
        WaitingVoice *gone = voices.elements;
        for (int count = voices.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(voices.elements);
        voices.elements = 0;
    }
    set_vftable(&voices, &ArrayRoot::vftable);
    if (building_tip)
        building_tip->release_reference();
    shown_console_text.release();
    shown_console_text.buffer = 0;
    if (vehicles_page)
        vehicles_page->release_reference();
    if (platoons_page)
        platoons_page->release_reference();
    if (buildings_page)
        buildings_page->release_reference();
    if (build_page)
        build_page->release_reference();
    if (selection_page)
        selection_page->release_reference();
    if (dialog)
        dialog->release_reference();
    if (tip_building)
        tip_building->give_up();
    level_music.destruct();
    for (i = LEVELS - 1; i >= 0; i--) {
        console_texts[i].release();
        console_texts[i].buffer = 0;
    }
    later_orders.destruct();
    kept_views.destruct();
    selection_commands.destruct();
    cursors.destruct();
    building_groups.destruct();
    order_marks.destruct();
    groups.destruct();
    for (i = LEVELS - 1; i >= 0; i--)
        if (selected[i].array)
            delete_object_array(&selected[i].array);
    set_vftable(this, &ArrayRoot::vftable);
}

void GameInterface::game_loaded()
{
    if (part)
        make_selection_tabs();
    if (!menu_window)
        menu_window = game_menu();
    if (levels_open() < 2)
        find_voices();
    if (g_turn_flags & TURNS_NETWORK) {
        for (int i = 0; i < PLAYERS; i++) {
            forget_files(&files_by_player[i]);
            if (g_players[i] && g_players[i]->control == PLAYER_PERSON)
                files_by_player[i].is_awaited = 1;
        }
        sends_commands = 0;
    }
}

// --- saved games ----------------------------------------------------------------

template <class T>
static inline T *part_of(T *part)
{
    return part;                        // so that its slot is called through its table
}

#define STREAM_PART(part, slot) \
    if (!part_of(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int GameInterface::own_read(Stream *stream)
{
    int i;
    if (!SavedObject::read(stream))
        return 0;
    stream->read_object((CountedObject **)&part);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(selected[i], read_orders);
    read_value(stream, level_index);
    read_value(stream, is_first_update);
    STREAM_PART(groups, read);
    read_value(stream, chosen_group);
    read_order_marks(stream, &order_marks);
    STREAM_PART((SavedObject &)cursors, read);
    read_value(stream, clicked_frame);
    read_value(stream, clicked_cursor);
    read_value(stream, mouse_state);
    read_value(stream, drag_keys);
    read_value(stream, usual_cursor);
    read_value(stream, order_cursor_shown);
    read_value(stream, click_place_kind);
    read_value(stream, click_command);
    read_value(stream, is_putting_building);
    read_value(stream, has_building_to_order);
    read_entry_id(stream, &building_to_order);
    read_value(stream, pressed_x);
    read_value(stream, pressed_y);
    STREAM_PART(drag_from, read);
    STREAM_PART(drag_to, read);
    read_value(stream, drag_camera_direction);
    read_value(stream, right_button_down);
    STREAM_PART(selection_commands, read);
    STREAM_PART(kept_views, read);
    for (i = 0; i < 4; i++)
        read_value(stream, next_unit_indices[i]);
    read_value(stream, ticks_to_refresh_pages);
    read_value(stream, offer_ticks_left);
    read_value(stream, ticks_to_refresh_commands);
    read_value(stream, field_288);
    read_value(stream, recording_state);
    read_value(stream, shown_tab);
    read_value(stream, vehicles_sort);
    STREAM_PART(last_event_place, read);
    read_value(stream, last_event);
    STREAM_PART(later_orders, read_orders);
    for (i = 0; i < LEVELS; i++)
        read_wide_string(stream, &console_texts[i]);
    STREAM_PART((SavedObject &)level_music, read);
    read_object(stream, g_selected_object);
    STREAM_PART(g_page_buildings, read);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(g_vehicles_by_sort[i], read);
    STREAM_PART(*(PagePlaceArray *)&g_page_places, read);
    read_object(stream, g_production_building);
    read_object(stream, g_page_builder);
    STREAM_PART(g_models_shown, read);
    read_object(stream, g_designed_object);
    STREAM_PART(g_dialog_objects, read);
    read_object(stream, tip_building);
    STREAM_PART(building_groups, read);
    read_value(stream, levels_to_refresh);
    read_value(stream, changed_levels);
    read_value(stream, reach_ticks_left);
    read_value(stream, changed_reaches);
    read_value(stream, is_defeated);
    return 1;
}

int GameInterface::own_write(Stream *stream)
{
    int i;
    if (!SavedObject::write(stream))
        return 0;
    stream->write_object((CountedObject *)part);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(selected[i], write);
    write_value(stream, level_index);
    write_value(stream, is_first_update);
    STREAM_PART(groups, write);
    write_value(stream, chosen_group);
    write_order_marks(stream, &order_marks);
    STREAM_PART((SavedObject &)cursors, write);
    write_value(stream, clicked_frame);
    write_value(stream, clicked_cursor);
    write_value(stream, mouse_state);
    write_value(stream, drag_keys);
    write_value(stream, usual_cursor);
    write_value(stream, order_cursor_shown);
    write_value(stream, click_place_kind);
    write_value(stream, click_command);
    write_value(stream, is_putting_building);
    write_value(stream, has_building_to_order);
    write_entry_id(stream, building_to_order);
    write_value(stream, pressed_x);
    write_value(stream, pressed_y);
    STREAM_PART(drag_from, write);
    STREAM_PART(drag_to, write);
    write_value(stream, drag_camera_direction);
    write_value(stream, right_button_down);
    STREAM_PART(selection_commands, write_commands);
    STREAM_PART(kept_views, write);
    for (i = 0; i < 4; i++)
        write_value(stream, next_unit_indices[i]);
    write_value(stream, ticks_to_refresh_pages);
    write_value(stream, offer_ticks_left);
    write_value(stream, ticks_to_refresh_commands);
    write_value(stream, field_288);
    write_value(stream, recording_state);
    write_value(stream, shown_tab);
    write_value(stream, vehicles_sort);
    STREAM_PART(last_event_place, write);
    write_value(stream, last_event);
    STREAM_PART(later_orders, write_orders);
    for (i = 0; i < LEVELS; i++)
        write_text(stream, console_texts[i].buffer->text);
    STREAM_PART((SavedObject &)level_music, write);
    stream->write_object(g_selected_object);
    STREAM_PART(g_page_buildings, write);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(g_vehicles_by_sort[i], write);
    STREAM_PART(*(PagePlaceArray *)&g_page_places, write);
    stream->write_object(g_production_building);
    stream->write_object(g_page_builder);
    STREAM_PART(g_models_shown, write);
    stream->write_object(g_designed_object);
    STREAM_PART(g_dialog_objects, write);
    stream->write_object(tip_building);
    STREAM_PART(building_groups, write);
    write_value(stream, levels_to_refresh);
    write_value(stream, changed_levels);
    write_value(stream, reach_ticks_left);
    write_value(stream, changed_reaches);
    write_value(stream, is_defeated);
    return 1;
}

// One of the buildings' pages let go of
void PagePlace::destruct()
{
    set_vftable(&first_items, &NumberArrayBase::vftable);
    if (first_items.elements) {
        deallocate(first_items.elements);
        first_items.elements = 0;
    }
    set_vftable(&first_items, &ArrayRoot::vftable);
    if (object)
        object->give_up();
}

GameInterface *GameInterface::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a game begins, and a level goes ----------------------------------------------

void GameInterface::begin_game()
{
    order_marks.remake();
    menu_window = game_menu();
    if (levels_open() < 2)
        find_voices();
    clicked_frame = g_frame_count - 10000;
    let_go_slot(g_selected_object);
    empty(g_page_buildings);
    for (int i = 0; i < VEHICLE_LISTS; i++)
        empty(g_vehicles_by_sort[i]);
    if (g_page_places.count > 0) {
        PagePlace *gone = g_page_places.elements;
        for (int count = g_page_places.count; count; count--, gone++) {
            gone->first_items.destruct_words();
            FUN_004048d0(&gone->object);
        }
        g_page_places.count = 0;
    }
    let_go_slot(g_production_building);
    let_go_slot(g_page_builder);
    empty(g_models_shown);
    let_go_slot(g_designed_object);
    empty(g_dialog_objects);
    let_go_slot(tip_building);
}

static inline int is_in(CountedObject *object, Level *level)
{
    return ((MapObject *)object)->player_part()->get_level() == level;
}

void GameInterface::level_destroyed(Level *level, int all)
{
    int i;
    if (!level) {
        if (part) {
            unselect(0);
            show_selection_again(1, 0, 0);
            forget_level(-1, 1);
        }
    } else {
        int index;
        for (index = 0; index < LEVELS; index++)
            if (g_levels[index] == level)
                goto found;
        index = -1;
found:
        if (part && part->get_level() == level) {
            unselect(0);
            show_selection_again(1, 1, 0);
            forget_level(index, 1);
            show_part(0);
        } else
            forget_level(index, 0);
    }
    if (building_tip_shown > 0)
        close_tip(this);
    if (!all) {
        order_marks.let_go_of_level(level);
        int count = groups.count;
        for (i = 0; i < count; i++) {
            int left = groups.elements[i].objects.count;
            for (int j = 0; j < left; )
                if (is_in(groups.elements[i].objects.elements[j], level)) {
                    List<ByDestructor>::remove_at(&groups.elements[i].objects, j);
                    left--;
                } else
                    j++;
        }
        count = building_groups.count;
        for (i = 0; i < count; )
            if (is_in(building_groups.elements[i].building, level)) {
                building_groups.remove_at_out(i);
                count--;
            } else
                i++;
        if (g_selected_object && is_in(g_selected_object, level)) {
            let_go_slot(g_selected_object);
            if (selection_page)
                selection_page->shown_kind = 0;
        }
        if (g_page_buildings.count > 0 && is_in(g_page_buildings.elements[0], level))
            empty_calling(g_page_buildings);
        for (i = 0; i < VEHICLE_LISTS; i++)
            if (g_vehicles_by_sort[i].count > 0 && is_in(g_vehicles_by_sort[i].elements[0], level))
                empty_calling(g_vehicles_by_sort[i]);
        count = g_page_places.count;
        for (i = 0; i < count; ) {
            if (g_page_places.elements[i].object
                && is_in(g_page_places.elements[i].object, level)) {
                int move = g_page_places.count - i - 1;
                g_page_places.elements[i].destruct();
                if (move)
                    memcpy(&g_page_places.elements[i], &g_page_places.elements[i + 1],
                           move * sizeof *g_page_places.elements);
                g_page_places.count--;
                count--;
            } else
                i++;
        }
        int gone = 0;
        if (g_production_building && is_in(g_production_building, level)) {
            let_go_slot(g_production_building);
            gone = 1;
        }
        if (g_page_builder && is_in(g_page_builder, level)) {
            let_go_slot(g_page_builder);
            gone = 1;
        }
        if (gone && g_production_panel)
            g_production_panel->object_gone();
        if (g_models_shown.count > 0 && is_in(g_models_shown.elements[0], level))
            g_models_shown.set_size(0, -1, 1);
        if (g_designed_object && is_in(g_designed_object, level))
            let_go_slot(g_designed_object);
        if (g_dialog_objects.count > 0 && is_in(g_dialog_objects.elements[0], level))
            g_dialog_objects.set_size(0, -1, 1);
        for (i = 0; i < kept_views.count; i++) {
            KeptView *found = &kept_views.elements[i];
            if (found->is_kept && level_at_tile(found->tile.x, found->tile.y) == level)
                kept_views.elements[i].is_kept = 0;
        }
        next_unit_indices[0] = -1;
        next_unit_indices[1] = -1;
        next_unit_indices[2] = -1;
        next_unit_indices[3] = -1;
    }
    forget_gift_amount();
}

CActive *GameInterface::single_selected_vehicle()
{
    int index = -1;
    ListSlot *selected = &this->selected[level_index];
    if (selected->array) {
        if (!selected->next(&index) && selected->array) {
            selected->array->deleting_destructor(1);
            selected->array = 0;
        }
        if (selected->array) {
            index = -1;
            List<Inline>::next_live(this->selected[level_index].array, index);
            ListSlot *list = &this->selected[level_index];
            CActive *vehicle = (CActive *)list->array->elements[index];
            if (!List<Inline>::next_live(list->array, index))
                return vehicle;
        }
    }
    return 0;
}

// The cursors' numbers, by what's selected and what the mouse is doing: the
// highest each of the vehicles has
void GameInterface::choose_cursors()
{
    CursorTable cursors;
    cursors.construct();
    switch (mouse_state) {
    case 0: {
        selected[level_index].drop_dead();
        if (selected[level_index].array) {
            int index = -1;
            selected[level_index].next(&index);
            CActive *vehicle = (CActive *)selected[level_index].array->elements[index];
            if (vehicle->player_part()
                && vehicle->player_part()->player->player_bit == part->player->player_bit) {
                this->cursors.cursors = g_cursors_before_selection;
                index = -1;
                while (List<Inline>::next_live(selected[level_index].array, index)) {
                    cursors.cursors = g_cursors_before_selection;
                    ((CActive *)selected[level_index].array->elements[index])
                        ->set_cursors(&cursors);
                    this->cursors.take_higher_ranked(&cursors);
                }
                break;
            }
        }
        this->cursors.cursors = g_no_cursors;
        break;
    }
    case 1:
        this->cursors.set_all(2);
        break;
    case 2:
    case 3:
        this->cursors.set_all(usual_cursor);
        break;
    case 4:
        this->cursors.set_all(order_cursor_shown ? usual_cursor : 1);
        break;
    }
    cursors.destruct();
}
