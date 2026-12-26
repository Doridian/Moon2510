// The map editor's state and its small functions: its
// console commands, its slots and its brushes. What it does to the ground is
// in src/editorland.cpp.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "console.h"
#include "counted.h"
#include "string.h"
#include "controls.h"
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "gamestate.h"
#include "objectkind.h"
#include "windowmessages.h"

extern "C" int __stdcall redraw_level(Level *level, int what);          // a level drawn again
extern "C" int __stdcall editor_load_bmp_command(const char *text);
extern "C" int __stdcall editor_update_command();
extern "C" void __stdcall editor_clear_tunnels_command();
extern "C" void __stdcall editor_repair_buildings_command();
extern "C" void __stdcall editor_create_margins_command(const char *text);

// --- the console's commands -------------------------------------------------

#define REGISTER(function, done, record, name, handler)                         \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)->add();                          \
    }

REGISTER(add_editor_load_bmp_command, g_editor_load_bmp_added, set_int_text_function, g_editor_load_bmp_name,
         editor_load_bmp_command)

extern "C" int g_game_state;            // the game's state: 3 the editor

// The object put with the mouse given to a player, by number
extern "C" int __stdcall set_held_object_player(int number)
{
    if (number < 0 || number >= 16 || !g_players[number] || g_game_state != GAME_EDITOR)
        return 0;
    MapObject *object = (MapObject *)((MapEditor *)g_interface)->held_object;
    if (!object || !IS_A(object, OBJECT_ACTIVE))
        return 0;
    object = (MapObject *)((MapEditor *)g_interface)->held_object;
    object->set_player_part(g_players[number]->part_in(0));
    g_interface->select_alone(0);
    MapEditor *editor = (MapEditor *)g_interface;
    let_go(editor->held_object);
    editor->held_object = 0;
    editor = (MapEditor *)g_interface;
    let_go(editor->last_joined_building);
    editor->last_joined_building = 0;
    return 1;
}

extern "C" int DAT_00a89a38;
extern "C" void add_set_object_player_command()
{
    DAT_00a89a38 = Command().set_int_int_function("Editor.SetObjectPlayer", set_held_object_player)->add();
}

extern "C" int g_editor_singleplayer_command_added;
extern "C" const char g_editor_singleplayer_name[];
extern "C" void add_editor_singleplayer_command()
{
    g_editor_singleplayer_command_added = Command().add_int(g_editor_singleplayer_name, g_editor_singleplayer)
                       ->limits(0, 1)->add();
}

REGISTER(add_editor_update_command, g_editor_update_added, add_int_function, g_editor_update_name,
         editor_update_command)
REGISTER(add_editor_clear_tunnels_command, g_editor_clear_tunnels_added, set_function,
         g_editor_clear_tunnels_name, editor_clear_tunnels_command)
REGISTER(add_editor_repair_buildings_command, g_editor_repair_buildings_added, set_function,
         g_editor_repair_buildings_name, editor_repair_buildings_command)
REGISTER(add_editor_create_margins_command, g_editor_create_margins_added, set_text_function,
         g_editor_create_margins_name, editor_create_margins_command)

// The level drawn again
extern "C" int __stdcall editor_update_command()
{
    return redraw_level(g_current_level, 0);
}

// --- what's there from the program's start to its end -----------------------

extern "C" BYTE g_ended_editor_commands;  // those already ended, by bit
extern "C" BYTE g_ended_editor_windows;

extern "C" void release_editor_commands()
{
    if (!(g_ended_editor_commands & 1)) {
        g_ended_editor_commands |= 1;
        CountedObject **slot = g_editor_commands + 5;
        int count = 5;
        do {
            let_go(*--slot);
        } while (--count);
    }
}

extern "C" void clear_editor_commands()
{
    for (int i = 0; i < 5; i++)
        g_editor_commands[i] = 0;
    atexit(release_editor_commands);
}

extern "C" void destruct_editor_level_name()
{
    if (!(g_ended_editor_windows & 1)) {
        g_ended_editor_windows |= 1;
        g_editor_level_name.destroy();
    }
}

extern "C" void construct_editor_level_name()
{
    g_editor_level_name.init();
    atexit(destruct_editor_level_name);
}

extern "C" void destruct_editor_file_name()
{
    if (!(g_ended_editor_windows & 2)) {
        g_ended_editor_windows |= 2;
        g_editor_file_name.destroy();
    }
}

extern "C" void construct_editor_file_name()
{
    g_editor_file_name.init();
    atexit(destruct_editor_file_name);
}

extern "C" void clear_flooded_area()
{
    g_flooded_area.left = 0;
    g_flooded_area.top = 0;
    g_flooded_area.right = 0;
    g_flooded_area.bottom = 0;
}

extern "C" void release_editor_preview()
{
    if (!(g_ended_editor_windows & 4)) {
        g_ended_editor_windows |= 4;
        if (g_editor_preview)
            g_editor_preview->give_up();
    }
}

extern "C" void clear_editor_preview()
{
    g_editor_preview = 0;
    atexit(release_editor_preview);
}

// An array of strings given back
template <class Array>
static __forceinline void end(Array *array)
{
    set_vftable(array, &Array::vftable);
    if (array->elements) {
        destruct_strings(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// --- its state --------------------------------------------------------------

template <class STRING> static __forceinline void set_empty(STRING &string)
{
    STRING empty;
    empty.init();
    string.ref(&empty);
    empty.release();
}

// Its two strings
static __forceinline void clear_names()
{
    set_empty(g_editor_level_name);
    set_empty(g_editor_file_name);
}

// The editor's defaults, before a game or the editor is started
extern "C" void set_editor_defaults()
{
    g_editor_bits = 0;
    for (int i = 0; i < 5; i++)
        clear(g_editor_commands[i], g_null_object_editor);
    for (int kind = 0; kind < 8; kind++)
        g_paint_over_kinds[kind] = 1;
    g_brush_size = 2;
    g_paints_blocked_ground = 0;
    g_editor_mouse_is_off_map = 0;
    g_edited_player = 0;
    g_brush_is_corner = 0;
    g_editor_singleplayer = 0;
    g_editor_switch = 1;
    g_editor_kinds_set = 0;
    clear_names();
    RECT none;
    none.left = 0;
    none.top = 0;
    none.right = 0;
    none.bottom = 0;
    g_flooded_area = none;
    set_window(g_editor_preview, (Dialog *)g_null_object_editor);
}

MapEditor *MapEditor::construct()
{
    int i;
    GameInterface::construct();
    memset(&preview_place, 0, sizeof preview_place);
    chosen = 0;
    last_joined_building = 0;
    held_object = 0;
    race_1_buildings.construct_called();
    race_2_buildings.construct_called();
    race_3_buildings.construct_called();
    race_1_units.construct_called();
    race_2_units.construct_called();
    race_3_units.construct_called();
    neutral_objects.construct_called();
    artefacts.construct_called();
    memset(point_objects, 0, sizeof point_objects);
    memset(&field_1118, 0, sizeof field_1118);
    memset(&marked_tiles, 0, sizeof marked_tiles);
    memset(&field_1138, 0, sizeof field_1138);
    memset(pages, 0, sizeof pages);
    set_vftable(this, &vftable);
    g_resource_load = 8;
    g_money_per_load = 250;
    last_x = 0;
    last_y = 0;
    buttons = 0;
    g_editor_bits = EDIT_MIDDLE | 0x100;
    memset(brush_shape, 0, sizeof brush_shape);
    height_shape = 0;
    kind_button = 4;
    ground_kind = 4;
    heights_brush_tiles = 8;
    object_line = -1;
    unit_line = -1;
    g_brush_size = 2;
    for (i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)g_null_object_editor);
    change_brush_size(2);
    change_brush_force(2);
    for (i = 0; i < 5; i++)
        clear(g_editor_commands[i], g_null_object_editor);
    marked_tiles.bottom = 0;
    marked_tiles.top = 0;
    marked_tiles.right = 0;
    marked_tiles.left = 0;
    clear(held_object, g_null_object_editor);
    footprint = 0;
    facing = 0;
    field_870 = 1;
    can_put = 1;
    srand(GetTickCount());
    menu = 0;
    g_editor_switch = 1;
    g_editor_mouse_is_off_map = 0;
    g_brush_is_corner = 0;
    clear_names();
    return this;
}

MapEditor *MapEditor::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" float g_greatest_camera_distance;  // four of the camera's settings
extern "C" float g_distance_share;
extern "C" float g_slope_share;
extern "C" float g_distance_slope_limit;

void MapEditor::destruct()
{
    int i;
    set_vftable(this, &vftable);
    for (i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)g_null_object_editor);
    if (chosen)
        clear(chosen, g_null_object_editor);
    if (is_marking || g_editor_bits & 0x400 && race > 0 && object_line >= 0)
        is_marking = 0;
    if (menu) {
        menu->close_menu();
        menu = 0;
    }
    g_greatest_camera_distance = 16.0f;
    g_distance_share = 1e-4f;
    g_slope_share = 1e-4f;
    g_distance_slope_limit = 10.0f;
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)g_null_object_editor);
    }
    for (i = 9; --i >= 0;)
        if (pages[i])
            pages[i]->give_up();
    let_go_all(point_objects, 16);
    artefacts.destruct_called();
    neutral_objects.destruct_called();
    race_3_units.destruct_called();
    race_2_units.destruct_called();
    end((ByteTextList *)&race_1_units);
    end((ByteTextList *)&race_3_buildings);
    end((ByteTextList *)&race_2_buildings);
    end((ByteTextList *)&race_1_buildings);
    let_go(held_object);
    let_go(last_joined_building);
    let_go(chosen);
    GameInterface::destruct();
}

MenuWindow *MapEditor::own_get_menu_window()
{
    return menu;
}

void MapEditor::close_windows()
{
    TabControl *tabs = (TabControl *)child(g_selection_panel, 0x210d);
    for (int page = tabs->labels.count; --page >= 0;)
        tabs->remove_page(page);
    if (menu) {
        menu->close_menu();
        menu = 0;
    }
    if (is_marking) {
        order_marks.hide_place();
        is_marking = 0;
    }
    for (int i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)g_null_object_editor);
}

void MapEditor::drop_chosen_and_marks()
{
    if (g_editor_bits & 0x800) {
        if (is_marking)
            order_marks.hide_place();
        can_put = 0;
        if (laid_brush == 1)
            order_marks.begin_narrow_bridge(1);
        else
            order_marks.begin_wide_bridge(1);
        is_marking = 1;
    } else if (g_editor_bits & 0x80) {
        if (is_marking) {
            order_marks.hide_place();
            can_put = 0;
            if (tunnel_size <= 1)
                order_marks.begin_narrow_tunnel(2);
            else
                order_marks.begin_wide_tunnel(2);
        }
    } else if (held_object) {
        select_only(0, 1);
        clear(held_object, g_null_object_editor);
        clear(last_joined_building, g_null_object_editor);
    }
}

int MapEditor::own_left_dragged(int x, int y, int keys)
{
    return 1;
}

int MapEditor::own_right_released_on_map(const Position *position, int keys)
{
    if (right_button_down) {
        right_button_down = 0;
        select_only(0, 1);
        clear(held_object, g_null_object_editor);
    }
    return 1;
}

// --- its brushes ------------------------------------------------------------

// The brush's force: its bit, and what it adds to heights and resources
__forceinline void MapEditor::set_force(unsigned bit, int heights, int resources)
{
    g_editor_bits = g_editor_bits & ~(EDIT_SMALL | EDIT_MIDDLE | EDIT_LARGE) | bit;
    height_step = heights;
    resource_step = resources;
}

void MapEditor::change_brush_force(int change)
{
    switch (change) {
    case 0:
        if (g_editor_bits & EDIT_SMALL)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_LARGE, 20, 15);
        else if (g_editor_bits & EDIT_LARGE)
            return;
        break;
    case 1:
        if (g_editor_bits & EDIT_SMALL)
            return;
        if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_SMALL, 10, 5);
        else if (g_editor_bits & EDIT_LARGE)
            set_force(EDIT_MIDDLE, 15, 10);
        break;
    case 2:
        if (g_editor_bits & EDIT_SMALL)
            set_force(EDIT_SMALL, 10, 5);
        else if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (g_editor_bits & EDIT_LARGE)
            set_force(EDIT_LARGE, 20, 15);
        break;
    }
    shape_brush();
}

// The button of the terrain's kind (kind_button) pressed or not
#define PRESS(pressed)                                                          \
    ((Button *)pages[0]->control(kind_button + 0x4d8))->set_checked(pressed)

void MapEditor::step_ground_kind(int key)
{
    if (!(g_editor_bits & 0x100))
        return;
    switch (key) {
    case 0x17a:
        if (ground_kind < 7) {
            PRESS(0);
            kind_button = ++ground_kind;
            PRESS(1);
        }
        break;
    case 0x17b:
        if (ground_kind > 0) {
            PRESS(0);
            kind_button = --ground_kind;
            PRESS(1);
        }
        break;
    }
}


void MapEditor::choose_ground_kind(int kind)
{
    if (!(g_editor_bits & 0x100))
        set_mode(0x100);
    PRESS(0);
    int tile = 0;
    ground_kind = kind;
    kind_button = kind;
    switch (kind) {
    case 0: tile = 31; break;
    case 1: tile = 28; break;
    case 2: tile = 29; break;
    case 3: tile = 30; break;
    case 4: tile = 32; break;
    case 5: tile = 34; break;
    case 6: tile = 35; break;
    case 7: tile = 33; break;
    }
    g_mark_pictures[0] = tile;
    PRESS(1);
}

// --- its screen -------------------------------------------------------------

// The screen made again for the mode it's in
static __forceinline void show_mode(MapEditor *editor)
{
    editor->open_preview(0x10000000);
    if (g_editor_bits & 0x400)
        editor->make_chosen();
    else if (g_editor_bits & 0x1000)
        editor->show_chosen();
    else
        editor->button_pressed(0, 0);
}

extern "C" unsigned g_panels_shown;

// The screen's size changed: the dialog closed, and the panel again
void GameInterface::screen_size_changed()
{
    MapEditor *editor = (MapEditor *)this;
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)g_null_object_editor);
    }
    if (g_panels_shown & 0x10
        && (editor->page == 2 || editor->page == 3 && g_editor_bits & 0x1a800))
        show_mode(editor);
}

void MapEditor::show_preview(int show)
{
    if (page == 2 || page == 3 && g_editor_bits & 0x1a800) {
        if (g_editor_preview)
            g_editor_preview->set_shown(show ? 5 : 0);
        else if (show)
            show_mode(this);
    }
}

// --- its dialogs ------------------------------------------------------------

extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int version);
extern "C" const WCHAR g_invalid_name_format[];  // "!%s"
extern "C" const char g_editor_invalid_name_key[];  // "translateEditorInvalidName"

// The procedure of the dialog a level is saved with, by the name in its
// child 0x46c: its .lnd and its .mis. A name that begins with '!' (the
// game's own levels') isn't taken, unless the console's variable allows it
extern "C" int __stdcall save_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    if (message == TOLD_USED) {
        if (id == 2) {
            dialog->close(-1);
            return default_dialog_procedure(dialog, message, id, param);
        }
        if (id != 1)
            return default_dialog_procedure(dialog, message, id, param);
    } else if (message != EN_MAXTEXT || id != 0x46c || param != 1)
        return default_dialog_procedure(dialog, message, id, param);
    WideText name;
    name.init();
    dialog->get_wide_text(0x46c, &name);
    if (!g_editor_singleplayer && name.own_char(0) == '!') {
        WideText invalid;
        invalid.init();
        look_up_text(&invalid, g_editor_invalid_name_key);
        format_wide(&name, g_invalid_name_format, invalid.buffer->text);
        dialog->set_wide_text(0x46c, &name);
        invalid.release();
    }
    if (name.buffer->length) {
#ifdef PORT
        ByteText map;
        save_map(name.to_bytes(&map)->buffer->text);
        map.release();
#else
        ByteText land;
        g_current_level->SaveLnd(name.to_bytes(&land)->buffer->text, &g_no_guid, 0);
        land.release();
        ByteText mission;
        SaveMisAndLnd(name.to_bytes(&mission)->buffer->text, &g_no_guid, 0);
        mission.release();
#endif
    }
    dialog->close(-1);
    name.release();
    return default_dialog_procedure(dialog, message, id, param);
}

// A window's procedure that does what every dialog's does
extern "C" int __stdcall pass_to_default_procedure(Dialog *window, unsigned message, int id, int param)
{
    return default_dialog_procedure(window, message, id, param);
}

extern "C" int g_screen_width;          // the screen's width, where the dialogs go
extern "C" int g_screen_height;         // and its height

extern "C" int __stdcall players_window_procedure(Dialog *window, unsigned message, int id, int param);

// The players' window opened: wider with more than 8 of them. Its places are
// for a screen of 640 by 480
extern "C" void open_players_window()
{
    RECT place;
    place.left = 0;
    place.top = 0;
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    int width = 200;
    if (players > 8)
        width = 400;
    place.right = (int)(g_screen_width * width * (float)(1.0f / 640));
    place.bottom = (int)(g_screen_height * 250 * (float)(1.0f / 480));
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    window = window ? window->construct_made(0x10400801, &place, 0) : 0;
    window->set_procedure(players_window_procedure, players, 1, 0);
    window->give_up();
}

// --- the level's objects ----------------------------------------------------

// The buildings of a player's part that seek a source (seeks_source), brought up
// to date
void MapEditor::refresh_buildings(PlayerPart *part)
{
    if (part) {
        ObjectArray **list = part->buildings_slot();
        int index = -1;
        while (List<ByDestructor>::next_live(*list, index)) {
            Building *building = (Building *)(*list)->elements[index];
            if (building->seeks_source)
                building->look_for_source_now();
        }
        list = part->get_carried_buildings();
        index = -1;
        while (List<Inline>::next_live(*list, index)) {
            Building *building = (Building *)(*list)->elements[index];
            if (building->seeks_source)
                building->look_for_source_now();
        }
    }
}

// What's held, the part shown and the players let go of, as a level goes
void MapEditor::level_left(Level *level, int how)
{
    if (object_line >= 0 && race > 0 && chosen
        && IS_A(chosen, OBJECT_BUILDING))
        order_marks.hide_place();
    select_only(0, 1);
    clear(held_object, g_null_object_editor);
    show_part(0);
    clear(chosen, g_null_object_editor);
    clear(last_joined_building, g_null_object_editor);
    for (int i = 0; i < 16; i++) {
        clear(point_objects[i], g_null_object_editor);
        if (g_players[i])
            destroy_player(g_players[i]);
    }
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)g_null_object_editor);
    }
}

// --- its functions' statics, ended ------------------------------------------


extern "C" void end_map_titles()
{
    g_map_titles.destruct();
}

extern "C" void end_map_files()
{
    end((ByteTextList *)&g_map_files);
}
