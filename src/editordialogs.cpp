// The map editor's dialogs and its menu's commands (MapEditor::menu_command, MapEditor::open_preview).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"
#include "windowmessages.h"

extern "C" const char g_terrain_name_format[];  // teren%d
extern "C" const char g_teren8_name[];  // teren8
extern "C" const char g_editor_noname_key[];  // "translateEditorNoname"
extern "C" UnitCommand *g_kinds_command;    // the command a dialog gives as it's closed: the
extern "C" UnitCommand *g_new_map_command;  // kinds' dialog, and the new map's
extern "C" const GUID *__cdecl file_id_in_directory(unsigned id, const char *format, ...);
extern "C" int __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall ground_changed_in(Level *level, RECT tiles, int layer);
extern "C" void show_level_name();

extern "C" int g_screen_width;          // the screen's width
extern "C" unsigned g_panels_shown;     // bit 4: its place is found again each time
extern "C" const char g_editor_invalid_name_key[];  // "translateEditorInvalidName"

// The controls of the dialogs of a new map and of the level's properties
enum {
    SIZE_160_160_ID = 0x418,            // the sizes of a new map, in tiles
    SIZE_96_96_ID = 0x46d,
    SIZE_192_256_ID = 0x46e,
    SIZE_256_256_ID = 0x46f,
    SIZE_64_80_ID = 0x479,              // (none of them: 64 by 64)
    LEVEL_NAME_ID = 0x46b,              // the level's name, and its file's
    FILE_NAME_ID = 0x46c,
    NEW_FILE_NAME_ID = 0x47e,           // the file's in the dialog of a new map
    KINDS_ID = 0x471,                   // the first of the eight sets of the ground's kinds
    EIGHTH_KINDS_ID = 0x478,
    LAVA_ID = 0x47b,                    // what is under the ground: lava (liquid 2)
    WATER_ID = 0x47d,                   // or water (liquid 0),
    OTHER_WATER_ID = 0x55b,             // with this one checked liquid 1
    HEIGHT_ID = 0x492,                  // the slider with the ground's height
};

// What the editor's menu gives, by id (src/editorinput.cpp gives the same for the keys)
enum {
    MENU_SAVE = 0x9d84,
    MENU_NEW = 0x9da0,
    MENU_OPEN = 0x9da1,
    MENU_PROPERTIES = 0x9da3,
    MENU_SAVE_AS = 0x9da7,
};

typedef int(__stdcall *DialogProcedure)(Dialog *dialog, unsigned message, int id, int param);

extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int version);
extern "C" int __stdcall statistics_dialog_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall open_map_dialog(Dialog *dialog, unsigned message, int id, int param);
extern "C" int __stdcall save_dialog(Dialog *dialog, unsigned message, int id, int param);

// A dialog of the resources opened, for its procedure to keep
static __forceinline void open_dialog(int resource, DialogProcedure procedure)
{
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->construct_from_resource(MAKEINTRESOURCE(resource), 0) : 0;
    dialog->set_procedure(procedure, 0, 1, 0);
    dialog->give_up();
}

static __forceinline void press(Dialog *dialog, int id, int pressed)
{
    ((Button *)dialog->control(id))->set_checked(pressed);
}

static __forceinline int is_pressed(Dialog *dialog, int id)
{
    return ((Button *)dialog->control(id))->is_checked();
}

// Which of the eight sets of the ground's kinds is chosen: the first if none is
static __forceinline int chosen_kinds(Dialog *dialog)
{
    int kinds;
    for (kinds = 0; kinds < 8; kinds++)
        if (is_pressed(dialog, kinds + KINDS_ID))
            break;
    return kinds < 8 ? kinds : 0;
}

// The eighth set's button, shown only if the game's files have it
static __forceinline void show_eighth(Dialog *dialog)
{
    GUID id = *file_id_in_directory(0x1104, g_empty_text, g_teren8_name);
    int there = memcmp(&id, &g_no_guid, sizeof(GUID));
    ((Button *)dialog->control(EIGHTH_KINDS_ID))->set_shown(there ? 5 : 0);
}

// The dialog of a new map: its size, its ground's kinds and height, its kind
// and its names. The command that makes it is given as it closes
extern "C" int __stdcall new_map_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_USED:
        switch ((unsigned)id) {
        case 1: {
            New_map *map = (New_map *)allocate_cleared(sizeof(New_map));
            int kinds = chosen_kinds(dialog);
            sprintf(map->tiles, g_terrain_name_format, kinds + 1);
            g_editor_kinds_set = kinds;
            if (is_pressed(dialog, WATER_ID))
                map->kind = is_pressed(dialog, OTHER_WATER_ID) ? 1 : 0;
            else if (is_pressed(dialog, LAVA_ID))
                map->kind = 2;
            map->base = ((Slider *)dialog->control(HEIGHT_ID))->slider_value;
            if (is_pressed(dialog, SIZE_96_96_ID)) {
                map->width = 0x60;
                map->height = 0x60;
            } else if (is_pressed(dialog, SIZE_160_160_ID)) {
                map->width = 0xa0;
                map->height = 0xa0;
            } else if (is_pressed(dialog, SIZE_192_256_ID)) {
                map->width = 0xc0;
                map->height = 0x100;
            } else if (is_pressed(dialog, SIZE_256_256_ID)) {
                map->width = 0x100;
                map->height = 0x100;
            } else if (is_pressed(dialog, SIZE_64_80_ID)) {
                map->width = 0x40;
                map->height = 0x50;
            } else {
                map->width = 0x40;
                map->height = 0x40;
            }
            dialog->get_byte_text(NEW_FILE_NAME_ID, &g_editor_file_name);
            dialog->get_wide_text(LEVEL_NAME_ID, &g_editor_level_name);
            if (!g_editor_level_name.buffer->length) {
                WideText name;
                g_editor_file_name.to_wide(&name);
                g_editor_level_name.ref(&name);
                name.release();
            }
            g_new_map_command = new_command();
            g_new_map_command->type = COMMAND_NEW_MAP;
            g_new_map_command->parameter = ADDRESS_WORD(map);
            dialog->close(-1);
            break;
        }
        case 2:
            dialog->close(-1);
            break;
        case OTHER_WATER_ID:
            if (is_pressed(dialog, LAVA_ID))
                press(dialog, OTHER_WATER_ID, 0);
            break;
        case LAVA_ID:
            press(dialog, OTHER_WATER_ID, 0);
            break;
        }
        break;
    case TOLD_OPENED: {
        Slider *height = (Slider *)dialog->control(HEIGHT_ID);
        height->set_range(0, 0x3200, 0);
        height->field_88 = 0x100;
        height->field_8c = 0x100;
        height->set_value(0x800);
        for (int i = 0; i < 8; i++)
            press(dialog, i + KINDS_ID, 0);
        press(dialog, g_editor_kinds_set + KINDS_ID, 1);
        press(dialog, SIZE_96_96_ID, 1);
        press(dialog, WATER_ID, 1);
        press(dialog, LAVA_ID, 0);
        press(dialog, OTHER_WATER_ID, 1);
        WideText name;
        name.init();
        look_up_text(&name, g_editor_noname_key);
        dialog->set_wide_text(LEVEL_NAME_ID, &name);
        show_eighth(dialog);
        g_new_map_command = 0;
        dialog->set_shown(5);
        name.release();
        break;
    }
    case TOLD_CLOSED:
        if (g_new_map_command)
            queue_command(g_new_map_command);
        break;
    }
    return default_dialog_procedure(dialog, message, id, param);
}

// The dialog of the level's properties: its ground's kinds, its kind, its
// names and the height its colours on the map start from
extern "C" int __stdcall level_properties_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_USED:
        switch ((unsigned)id) {
        case 1: {
            int kinds = chosen_kinds(dialog);
            g_kinds_command = new_command();
            g_kinds_command->type = COMMAND_KINDS;
            g_kinds_command->parameter = kinds;
            int is_set = 1;
            if (is_pressed(dialog, WATER_ID))
                g_current_level->header.liquid = is_pressed(dialog, OTHER_WATER_ID) ? 1 : 0;
            else if (is_pressed(dialog, LAVA_ID))
                g_current_level->header.liquid = 2;
            else
                is_set = 0;
            if (is_set && g_map_level == g_current_level)
                redraw_map_area(-1, -1, -1, -1, -1, 1);
            dialog->get_wide_text(LEVEL_NAME_ID, &g_editor_level_name);
            dialog->get_byte_text(FILE_NAME_ID, &g_editor_file_name);
            if (!g_editor_level_name.buffer->length) {
                WideText name, copy;
                g_editor_file_name.to_wide(&name);
                copy.copy(&name);
                g_editor_level_name.ref(&copy);
                copy.release();
                name.release();
            }
            name_level();
            show_level_name();
            dialog->close(-1);
            break;
        }
        case 2:
            dialog->close(-1);
            break;
        case OTHER_WATER_ID:
            if (is_pressed(dialog, LAVA_ID))
                press(dialog, OTHER_WATER_ID, 0);
            break;
        case LAVA_ID:
            press(dialog, OTHER_WATER_ID, 0);
            break;
        }
        break;
    case TOLD_OPENED: {
        Slider *height = (Slider *)dialog->control(HEIGHT_ID);
        height->set_range(0, 0x1ffe, 0);
        height->field_88 = 0x1ff;
        height->field_8c = 0x1ff;
        height->set_value(g_current_level->map_base_height);
        ByteText tiles;
        g_editor_kinds_set = kinds_set_in_use(tiles);
        press(dialog, g_editor_kinds_set + KINDS_ID, 1);
        switch (g_current_level->header.liquid) {
        case 0:
            press(dialog, WATER_ID, 1);
            press(dialog, OTHER_WATER_ID, 0);
            break;
        case 1:
            press(dialog, WATER_ID, 1);
            press(dialog, OTHER_WATER_ID, 1);
            break;
        case 2:
            press(dialog, LAVA_ID, 1);
            press(dialog, OTHER_WATER_ID, 0);
            break;
        }
        dialog->set_wide_text(LEVEL_NAME_ID, &g_editor_level_name);
        dialog->set_byte_text(FILE_NAME_ID, &g_editor_file_name);
        show_eighth(dialog);
        g_kinds_command = 0;
        dialog->set_shown(5);
        tiles.release();
        break;
    }
    case TOLD_CLOSED:
        if (g_kinds_command)
            queue_command(g_kinds_command);
        else
            ground_changed_in(g_current_level, g_current_level->edges, 0);
        break;
    case WM_HSCROLL:
        g_current_level->map_base_height = param;
        if (g_map_level == g_current_level)
            redraw_map_area(-1, -1, -1, -1, -1, 1);
        return 1;
    }
    return default_dialog_procedure(dialog, message, id, param);
}

void MapEditor::menu_command(int id)
{
    switch ((unsigned)id) {
    case MENU_SAVE:                     // saved, under the name it has
        bound_heights(0);
        if (!check_starting_points(1) || !check_objects(0))
            break;
        if (g_editor_file_name.buffer->length) {
            if (!g_editor_singleplayer && g_editor_file_name.own_char(0) == '!') {
                WideText text;
                text.init();
                look_up_text(&text, g_editor_invalid_name_key);
                show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 0);
                text.release();
                break;
            }
#ifdef PORT
            save_map(g_editor_file_name.buffer->text);
#else
            g_current_level->SaveLnd(g_editor_file_name.buffer->text, &g_no_guid, 0);
            SaveMisAndLnd(g_editor_file_name.buffer->text, &g_no_guid, 0);
#endif
            break;
        }
        open_dialog(0x3c9d, save_dialog);
        break;
    case MENU_NEW:
        open_dialog(0x80, new_map_dialog);
        break;
    case MENU_OPEN:
        open_dialog(0x7f, open_map_dialog);
        break;
    case MENU_PROPERTIES:
        open_dialog(0x81, level_properties_dialog);
        break;
    case MENU_SAVE_AS:                  // saved under another
        if (check_starting_points(1) && check_objects(0))
            open_dialog(0x3c9d, save_dialog);
        break;
    }
}

// The window beside the panel opened, with a list in it (its child 0x3e8), in
// the place of the one before. Its place is right of the panel's, a square of
// 0.171875 of the screen's width
void MapEditor::open_preview(int style)
{
    int width = (int)(g_screen_width * 0.171875f);
    RECT place = {0, 0, 0, 0};
    if (g_panels_shown & 0x10
        || preview_place.left == preview_place.right && preview_place.top == preview_place.bottom) {
        preview_place = g_selection_panel->screen_place;
        preview_place.right = g_screen_width;
        preview_place.left = g_screen_width - width;
        preview_place.top -= width;
        preview_place.bottom = preview_place.top + width;
    }
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)g_null_object_editor);
    }
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->construct_made(style | 0x400101, &preview_place, 0) : 0;
    if (g_editor_preview)
        g_editor_preview->give_up();
    g_editor_preview = dialog;
    dialog->set_procedure(statistics_dialog_message, 0, 0, 0);
    place = g_editor_preview->shown_place_called();
    RECT edge = (*g_looks)->found_piece_freed(0, 1);        // the frame's sides left out
    place.top += edge.bottom - edge.top;
    edge = (*g_looks)->found_piece_freed(0, 2);
    place.bottom += edge.top - edge.bottom;
    edge = (*g_looks)->found_piece_freed(0, 4);
    place.right += edge.left - edge.right;
    place.left = place.right - place.bottom + place.top;
    MeshButton *view = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    view = view ? view->construct() : 0;
    view->make_mesh_button(0x90000000, &place, g_editor_preview, 0x3e8, g_looks[20]);
}
