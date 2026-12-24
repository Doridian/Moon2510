// The map editor's dialogs and its menu's commands (0x6c0e80, 0x6c5070).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"

extern "C" const char DAT_00754418[];   // teren%d
extern "C" const char g_empty_text[];   // no text
extern "C" const char DAT_007544c0[];   // teren8
extern "C" const char DAT_007544c8[];   // "translateEditorNoname"
extern "C" UnitCommand *g_kinds_command;    // the command a dialog gives as it's closed: the
extern "C" UnitCommand *g_new_map_command;  // kinds' dialog, and the new map's
extern "C" const GUID DAT_0091c8a8;     // the level's tiles, in the index
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);
extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall FUN_006abd00(Level *level, RECT tiles, int layer);
extern "C" void FUN_006545c0();

extern "C" int g_screen_width;          // the screen's width
extern "C" unsigned g_panels_shown;     // bit 4: its place is found again each time
extern "C" const char DAT_007544e4[];   // "translateEditorInvalidName"
extern "C" const GUID g_no_guid;        // no id

typedef int(__stdcall *DialogProcedure)(Dialog *dialog, unsigned message, int id, int param);

extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int a);
extern "C" int __stdcall FUN_0051a020(Dialog *window, unsigned message, int a, int b);
extern "C" int __stdcall FUN_006b37e0(Dialog *dialog, unsigned message, int id, int param);
extern "C" int __stdcall save_dialog(Dialog *dialog, unsigned message, int id, int param);

// A dialog of the resources opened, for its procedure to keep
static __forceinline void open_dialog(int resource, DialogProcedure procedure)
{
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCE(resource), 0) : 0;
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
        if (is_pressed(dialog, kinds + 0x471))
            break;
    return kinds < 8 ? kinds : 0;
}

// The eighth set's button, shown only if the game's files have it
static __forceinline void show_eighth(Dialog *dialog)
{
    GUID id = *FUN_00465e80(0x1104, g_empty_text, DAT_007544c0);
    int there = memcmp(&id, &g_no_guid, sizeof(GUID));
    ((Button *)dialog->control(0x478))->set_shown(there ? 5 : 0);
}

// The dialog of a new map: its size, its ground's kinds and height, its kind
// and its names. The command that makes it is given as it closes
extern "C" int __stdcall new_map_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case 0:
        switch ((unsigned)id) {
        case 1: {
            New_map *map = (New_map *)allocate_cleared(sizeof(New_map));
            int kinds = chosen_kinds(dialog);
            sprintf(map->tiles, DAT_00754418, kinds + 1);
            g_editor_kinds_set = kinds;
            if (is_pressed(dialog, 0x47d))
                map->kind = is_pressed(dialog, 0x55b) ? 1 : 0;
            else if (is_pressed(dialog, 0x47b))
                map->kind = 2;
            map->base = ((Class_0073b690 *)dialog->control(0x492))->field_98;
            if (is_pressed(dialog, 0x46d)) {
                map->width = 0x60;
                map->height = 0x60;
            } else if (is_pressed(dialog, 0x418)) {
                map->width = 0xa0;
                map->height = 0xa0;
            } else if (is_pressed(dialog, 0x46e)) {
                map->width = 0xc0;
                map->height = 0x100;
            } else if (is_pressed(dialog, 0x46f)) {
                map->width = 0x100;
                map->height = 0x100;
            } else if (is_pressed(dialog, 0x479)) {
                map->width = 0x40;
                map->height = 0x50;
            } else {
                map->width = 0x40;
                map->height = 0x40;
            }
            dialog->FUN_0062aec0(0x47e, &g_editor_file_name);
            dialog->LS_006374c0(0x46b, &g_editor_level_name);
            if (!g_editor_level_name.buffer->length) {
                WideText name;
                g_editor_file_name.to_wide(&name);
                g_editor_level_name.ref(&name);
                name.release();
            }
            g_new_map_command = new_command();
            g_new_map_command->type = COMMAND_NEW_MAP;
            g_new_map_command->field_18 = ADDRESS_WORD(map);
            dialog->close(-1);
            break;
        }
        case 2:
            dialog->close(-1);
            break;
        case 0x55b:
            if (is_pressed(dialog, 0x47b))
                press(dialog, 0x55b, 0);
            break;
        case 0x47b:
            press(dialog, 0x55b, 0);
            break;
        }
        break;
    case 1: {
        Class_0073b690 *height = (Class_0073b690 *)dialog->control(0x492);
        height->set_range(0, 0x3200, 0);
        height->field_88 = 0x100;
        height->field_8c = 0x100;
        height->set_value(0x800);
        for (int i = 0; i < 8; i++)
            press(dialog, i + 0x471, 0);
        press(dialog, g_editor_kinds_set + 0x471, 1);
        press(dialog, 0x46d, 1);
        press(dialog, 0x47d, 1);
        press(dialog, 0x47b, 0);
        press(dialog, 0x55b, 1);
        WideText name;
        name.init();
        look_up_text(&name, DAT_007544c8);
        dialog->FUN_0062afc0(0x46b, &name);
        show_eighth(dialog);
        g_new_map_command = 0;
        dialog->set_shown(5);
        name.release();
        break;
    }
    case 2:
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
    case 0:
        switch ((unsigned)id) {
        case 1: {
            int kinds = chosen_kinds(dialog);
            g_kinds_command = new_command();
            g_kinds_command->type = COMMAND_KINDS;
            g_kinds_command->field_18 = kinds;
            int is_set = 1;
            if (is_pressed(dialog, 0x47d))
                g_current_level->header.field_14 = is_pressed(dialog, 0x55b) ? 1 : 0;
            else if (is_pressed(dialog, 0x47b))
                g_current_level->header.field_14 = 2;
            else
                is_set = 0;
            if (is_set && g_map_level == g_current_level)
                FUN_0056b430(-1, -1, -1, -1, -1, 1);
            dialog->LS_006374c0(0x46b, &g_editor_level_name);
            dialog->FUN_0062aec0(0x46c, &g_editor_file_name);
            if (!g_editor_level_name.buffer->length) {
                WideText name, copy;
                g_editor_file_name.to_wide(&name);
                copy.copy(&name);
                g_editor_level_name.ref(&copy);
                copy.release();
                name.release();
            }
            ByteText bytes, name;
            g_editor_level_name.to_bytes(&bytes);
            name.copy(&bytes);
            Level *level = g_current_level;
            level->field_18.assign(name.buffer->text);
            look_up_text(&level->field_1c, level->field_18.buffer->text);
            name.release();
            bytes.release();
            FUN_006545c0();
            dialog->close(-1);
            break;
        }
        case 2:
            dialog->close(-1);
            break;
        case 0x55b:
            if (is_pressed(dialog, 0x47b))
                press(dialog, 0x55b, 0);
            break;
        case 0x47b:
            press(dialog, 0x55b, 0);
            break;
        }
        break;
    case 1: {
        Class_0073b690 *height = (Class_0073b690 *)dialog->control(0x492);
        height->set_range(0, 0x1ffe, 0);
        height->field_88 = 0x1ff;
        height->field_8c = 0x1ff;
        height->set_value(g_current_level->field_2c);
        ByteText tiles;                 // the set, by the number at the file's name's end
        g_index.name_of_id(&tiles, &DAT_0091c8a8);
        int dot = tiles.find_last('.', -1);
        g_editor_kinds_set = atoi(&tiles.own_char(dot - 1)) - 1;
        press(dialog, g_editor_kinds_set + 0x471, 1);
        switch (g_current_level->header.field_14) {
        case 0:
            press(dialog, 0x47d, 1);
            press(dialog, 0x55b, 0);
            break;
        case 1:
            press(dialog, 0x47d, 1);
            press(dialog, 0x55b, 1);
            break;
        case 2:
            press(dialog, 0x47b, 1);
            press(dialog, 0x55b, 0);
            break;
        }
        dialog->FUN_0062afc0(0x46b, &g_editor_level_name);
        dialog->LS_00637670(0x46c, &g_editor_file_name);
        show_eighth(dialog);
        g_kinds_command = 0;
        dialog->set_shown(5);
        tiles.release();
        break;
    }
    case 2:
        if (g_kinds_command)
            queue_command(g_kinds_command);
        else
            FUN_006abd00(g_current_level, g_current_level->edges, 0);
        break;
    case 0x114:
        g_current_level->field_2c = param;
        if (g_map_level == g_current_level)
            FUN_0056b430(-1, -1, -1, -1, -1, 1);
        return 1;
    }
    return default_dialog_procedure(dialog, message, id, param);
}

void MapEditor::menu_command(int id)
{
    switch ((unsigned)id) {
    case 0x9d84:                        // saved, under the name it has
        bound_heights(0);
        if (!check_starting_points(1) || !check_objects(0))
            break;
        if (g_editor_file_name.buffer->length) {
            if (!DAT_00a66a2c && g_editor_file_name.own_char(0) == '!') {
                WideText text;
                text.init();
                look_up_text(&text, DAT_007544e4);
                show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 0);
                text.release();
                break;
            }
            g_current_level->SaveLnd(g_editor_file_name.buffer->text, &g_no_guid, 0);
            SaveMisAndLnd(g_editor_file_name.buffer->text, &g_no_guid, 0);
            break;
        }
        open_dialog(0x3c9d, save_dialog);
        break;
    case 0x9da0:
        open_dialog(0x80, new_map_dialog);
        break;
    case 0x9da1:
        open_dialog(0x7f, FUN_006b37e0);
        break;
    case 0x9da3:
        open_dialog(0x81, level_properties_dialog);
        break;
    case 0x9da7:                        // saved under another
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
        set_window(g_editor_preview, (Dialog *)DAT_0073cd98);
    }
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->FUN_00626e10(style | 0x400101, &preview_place, 0) : 0;
    if (g_editor_preview)
        g_editor_preview->give_up();
    g_editor_preview = dialog;
    dialog->set_procedure(FUN_0051a020, 0, 0, 0);
    place = g_editor_preview->FUN_00629fb0();
    RECT edge = (*g_looks)->found_piece_freed(0, 1);        // the frame's sides left out
    place.top += edge.bottom - edge.top;
    edge = (*g_looks)->found_piece_freed(0, 2);
    place.bottom += edge.top - edge.bottom;
    edge = (*g_looks)->found_piece_freed(0, 4);
    place.right += edge.left - edge.right;
    place.left = place.right - place.bottom + place.top;
    MeshButton *view = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    view = view ? view->construct() : 0;
    view->FUN_0062e490(0x90000000, &place, g_editor_preview, 0x3e8, g_looks[20]);
}
