// What the mouse and the keys do in the map editor.
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include "editor.h"
#include "points.h"
#include "params.h"
#include "marks.h"
#include "string.h"
#include "mission.h"
#include "keys.h"
#include "window.h"
#include "commandnumbers.h"
#include "objectkind.h"
#include "windowmessages.h"

// The menu's commands, for the keys that give them (src/editordialogs.cpp)
enum {
    MENU_SAVE = 0x9d84,
    MENU_NEW = 0x9da0,
    MENU_OPEN = 0x9da1,
    MENU_PROPERTIES = 0x9da3,
    MENU_SAVE_AS = 0x9da7,
};

extern "C" const char g_number_format[];  // %d
extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down
extern "C" void __stdcall clear_things(int left, int top, int right, int bottom);
extern "C" void __stdcall remove_scenery_at(int x, int y);

extern "C" int __stdcall dig_tunnel(WORD x, WORD y, WORD to_x, WORD to_y, int look);
extern "C" int __stdcall dig_narrow_tunnel(WORD x, WORD y, WORD to_x, WORD to_y, int look);

extern "C" int __stdcall redraw_level(Level *level, int what);
extern "C" void __stdcall show_map(int shown);
extern "C" void __stdcall show_selection_panel(int shown);
extern "C" void __stdcall show_other_views(int shown);

extern "C" unsigned g_panels_shown;     // bits: what of the interface is shown

const BYTE KEY_DOWN = 0x80;

// Whether the key held down with a command's is: none of the six if it has none
static __forceinline int held_with(int key)
{
    return key ? g_keyboard[key] & KEY_DOWN : !dialog_command_key();
}

// The panel's page of a mode shown
__forceinline void MapEditor::show_page(int page)
{
    ((TabControl *)child(g_selection_panel, 0x210d))->show_page(page);
    show_page_called(pages[page], page);
}

// A key: Escape gives up what's held, the editor's others are commands
int MapEditor::key_pressed(unsigned key, BYTE state)
{
    if (state & KEY_DOWN)               // held down already
        return 1;
    key &= 0xff;
    if (key == 1) {
        drop_chosen_and_marks();
        return 1;
    }
    int place;
    for (place = 0;; place++) {
        if (place == 210)
            return 0;
        DWORD bits = g_command_table[place].command_bits;
        if (g_command_keys[place].key == (int)key && bits & 0x40
            && (bits & 8 || held_with(g_command_keys[place].held_key)) && g_command_table[place].command_bits
            & 1)
            break;
    }
    UnitCommand *command = new_command();
    int number = g_command_table[place].command_number;
    int time;
    switch (number) {
    case COMMAND_ROTATE_BUILDING:                          // what's chosen turned a quarter
        if (held_object && is_kind(held_object, OBJECT_VEHICLE)) {
            MapObject *object = (MapObject *)held_object;
            Position at = object->position;
            int angle = ((object->heading >> 6) + 1 & 3) << 6;
            object->leave_map(0);
            object = (MapObject *)held_object;
            object->put_at_tile(at.x >> 8, at.y >> 8, !shown_surface(), angle, 1);
        } else if (g_editor_bits & 0x3400) {
            facing = facing + 1 & 3;
            if (g_editor_bits & 0x400 && race > 0) {
                if (object_line >= 0)
                    order_marks.turn_building();
            } else
                show_chosen();
        }
        break;
    case COMMAND_SHOW_NORTH:
        put_camera(-1, -1, -1, 0, -1, -1);
        break;
    case COMMAND_TOGGLE_MAP:
        show_map(!(g_panels_shown >> 6 & 1));
        break;
    case COMMAND_TOGGLE_PANEL:
        show_selection_panel(!(g_panels_shown >> 4 & 1));
        break;
    case COMMAND_TOGGLE_TUNNELS: {                        // the other layer
        int surface_now = 0;
        if (current_view())
            surface_now = surface(camera(get_view(-1)));
        if (current_view())
            show_surface_or_tunnels(!surface_now, get_view(-1), 0);
        break;
    }
    case COMMAND_VIEW_MODE:
        show_other_views(!(g_panels_shown >> 7 & 1));
        break;
    case COMMAND_EDITOR_TRASH_ON_OFF: case COMMAND_EDITOR_NEXT_BRUSH:
    case COMMAND_EDITOR_PREV_BRUSH: case COMMAND_EDITOR_RANGE_UP: case COMMAND_EDITOR_RANGE_DOWN:
        command->type = g_command_table[place].command_number;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_FLAT_AVERAGE:
        command->type = COMMAND_TOOL;
        command->parameter = 8;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_RANDOM_SIN:
        command->type = COMMAND_TOOL;
        command->parameter = 2;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_CONE:
        command->type = COMMAND_TOOL;
        command->parameter = 1;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_FLAT: case COMMAND_EDITOR_SELECT_BRUSH_MIN_MAX:
    case COMMAND_EDITOR_SELECT_BRUSH_AVERAGE: case COMMAND_EDITOR_SELECT_BRUSH_ENLARGE_DIFFERENCES:
        command->type = COMMAND_TOOL;
        command->parameter = number - 0x180;
        queue_command(command);
        return 1;
    // the heights, the kinds and the noise, each with its page
    case COMMAND_EDITOR_SELECT_MODE_ALTITUDES:
        command->type = COMMAND_MODE;
        command->parameter = 0x200;
        show_page(1);
        g_brush_size = heights_brush;
        change_brush_size(-1);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_MODE_TERRAIN:
        command->type = COMMAND_MODE;
        command->parameter = 0x100;
        show_page(0);
        g_brush_size = kinds_brush;
        change_brush_size(-1);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_MODE_RESOURCE:
        command->type = COMMAND_MODE;
        command->parameter = 0x40;
        show_page(5);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_NORMALIZE:
        limit_slopes(g_current_level->edges, 0, 0x200);
        break;
    case COMMAND_EDITOR_UPDATE_ALL:
        redraw_level(g_current_level, 0);
        break;
    case COMMAND_EDITOR_ZERO_LEVEL:
        bound_heights(0);
        break;
    // a time of the day
    case COMMAND_EDITOR_TIME_MIDDAY: case COMMAND_EDITOR_TIME_EVENING:
    case COMMAND_EDITOR_PREV_MIDNIGHT: case COMMAND_EDITOR_PREV_MORNING:
        time = number == 0x18d ? 0x80 : number == 0x18e ? 0xc1 : number == 0x18f ? 0 : 0x41;
        set_time_of_day(time);
        let_go(command);
        forget_shown_status();
        return 1;
    case COMMAND_EDITOR_NEW:                         // the menu's
        menu_command(MENU_NEW);
        break;
    case COMMAND_EDITOR_SAVE:
        menu_command(MENU_SAVE);
        break;
    case COMMAND_EDITOR_SAVE_AS:
        menu_command(MENU_SAVE_AS);
        break;
    case COMMAND_EDITOR_OPEN:
        menu_command(MENU_OPEN);
        break;
    case COMMAND_EDITOR_PROPERTIES:
        menu_command(MENU_PROPERTIES);
        break;
    }
    let_go(command);
    return 1;
}

// The left button on a tile: what water has run over drawn again, and then
// what the mode puts there
void MapEditor::tile_clicked(int x, int y)
{
    last_x = x;
    last_y = y;
    if (g_flooded_area.left < g_flooded_area.right && g_flooded_area.top < g_flooded_area.bottom) {
        bound_heights(0);
        if (g_editor_bits & 0x200) {
            if (!limit_slopes(g_flooded_area, 1, 0x200))
                redraw_tiles(g_flooded_area, 0xffff);
            heights_changed = 0;
        } else
            redraw_tiles(g_flooded_area, 0xffff);
        RECT none = {1000, 1000, 0, 0};
        g_flooded_area = none;
    }
    int keys = buttons;
    if (!keys || keys == 2 || g_editor_mouse_is_off_map || x < 0 || y < 0)
        return;
    if (can_put && g_editor_bits & 0x3400) {
        unsigned put = g_editor_bits & 0x400;
        Position tile(x, y, !shown_surface());
        if (put && race > 0 && chosen && is_kind(chosen, OBJECT_BUILDING)) {
            order_marks.give_place(x, y, !shown_surface());
            int entry;
            order_marks.get_building_place(&entry, &tile, &facing);
            order_marks.begin_building(entry, 3);
        }
        put_chosen(tile);
        return;
    }
    if (g_editor_bits & 0x100 && g_editor_bits & 0x10) {
        Level *level = g_current_level;
        RECT tiles;
        tiles.left = x - (brush_tiles >> 1);
        tiles.top = y - (brush_tiles >> 1);
        tiles.right = tiles.left + brush_tiles;
        tiles.bottom = tiles.top + brush_tiles;
        if (tiles.left <= level->edges.left)
            tiles.left = level->edges.left;
        if (tiles.right >= level->edges.right)
            tiles.right = level->edges.right;
        if (tiles.top <= level->edges.top)
            tiles.top = level->edges.top;
        if (tiles.bottom >= level->edges.bottom)
            tiles.bottom = level->edges.bottom;
        paint_kinds(tiles, keys);
        redraw_tiles(tiles, 2);
        return;
    }
    if (g_editor_bits & 0x800 && can_put) {
        if (order_marks.give_place(x, y, !shown_surface())) {
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.get_ends(&from, &to);
            const char *name = laid_entry_names[laid];
            if (laid_brush == 1)
                make_narrow_bridge((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                                   (BYTE)to.y, g_parameters.find_entry(name));
            else
                make_wide_bridge((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                                 (BYTE)to.y, g_parameters.find_entry(name));
            if (laid_brush == 1)
                order_marks.begin_narrow_bridge(1);
            else
                order_marks.begin_wide_bridge(1);
            is_marking = 1;
            can_put = 0;
        }
        return;
    }
    if (g_editor_bits & 0x80 && is_marking) {
        if (order_marks.give_place(x, y, !shown_surface())) {
            // A tunnel dug from one tile to the other
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.get_ends(&from, &to);
            if (!tunnel_looks) {
                land_random();
                return;
            }
            int look = random_bit(tunnel_looks) + tunnel_set * 16;
            if (tunnel_size <= 1)
                dig_narrow_tunnel((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                                  (BYTE)to.y, look);
            else
                dig_tunnel((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                           (BYTE)to.y, look);
            if (tunnel_size > 1)
                order_marks.begin_wide_tunnel(2);
            else
                order_marks.begin_narrow_tunnel(2);
            is_marking = 1;
            can_put = 0;
        }
    }
}

// --- its windows' procedure -------------------------------------------------

int MapEditor::window_message(Dialog *window, unsigned message, int id, int param)
{
    char text[8];
    switch (message) {
    case TOLD_USED:                     // a button
        button_pressed(window, id);
        break;
    case TOLD_COMBO_CHOSEN:
        combo_chosen(window, id);
        break;
    case TOLD_LINE_CHOSEN:              // a line of a list
        if (id != 0x528)
            break;
        if (g_editor_bits & 0x400) {
            View *view = g_views[0];
            if (g_editor_bits & 1) {    // the starting points: the view goes to one
                Level *level = g_current_level;
                int left = param + 1, number;
                for (number = 0; number < 16; number++) {
                    if (starting_x(level, number) >= 0)
                        left--;
                    if (!left)
                        break;
                }
                player = number;
                sprintf(text, g_number_format, number);
                window->set_byte_characters(0x500, text);
                if (view) {
                    level = g_current_level;
                    int y = starting_y(level, number);
                    camera(view)->look_at(starting_x(level, number), y, 1);
                }
            } else if (g_editor_bits & 4) {  // or the level's points
                int left = param + 1, number;
                int x = -1, y = -1;
                unsigned z = -1;
                WORD w;
                for (number = 0; number < 0x400; number++) {
                    if (g_current_level->numbered_point(number, &x, &y, &z, &w))
                        left--;
                    if (!left)
                        break;
                }
                marker = number;
                sprintf(text, g_number_format, number);
                window->set_byte_characters(0x500, text);
                if (view) {
                    if (current_view())
                        show_surface_or_tunnels(z == 0, current_view(), 0);
                    camera(view)->look_at(x, y, 1);
                }
            } else {
                if (object_line >= 0 && race > 0 && chosen && is_kind(chosen, OBJECT_BUILDING))
                    order_marks.hide_place();
                object_line = param;
                make_chosen();
                show_chosen();
            }
        } else if (g_editor_bits & 0x1000) {
            brush_tiles = 1;
            unit_line = param;
            show_chosen();
        }
        break;
    case WM_INITDIALOG:
        if (param == 1)
            fill_panel();
        break;
    case WM_COMMAND:                    // the menu
        menu_command(id);
        break;
    case WM_HSCROLL:                    // a slider: a brush's size or force
    case WM_VSCROLL: {
        RECT none = {0, 0, 0, 0};
        move_marks(none);
        switch (id) {
        case 0x420:
            kinds_brush = param;
            g_brush_size = param;
            change_brush_size(-1);
            break;
        case 0x421:
            noise_force = param;
            shape_brush();
            break;
        case 0x449:
            heights_brush = param;
            g_brush_size = param;
            change_brush_size(-1);
            break;
        case 0x48e:
            g_brush_size = param;
            laid_brush = param;
            change_brush_size(-1);
            if (g_editor_bits & 0x800)
                drop_chosen_and_marks();
            break;
        }
        break;
    }
    case TCN_SELCHANGING:               // the panel's tabs
        if (id == 0x210d)
            show_page_called(window, param);
        break;
    }
    return 1;
}

// --- the mouse over a tile --------------------------------------------------

int MapEditor::mouse_over_tile(const Position *position, BYTE keys)
{
    int x = position->tile_x(), y = position->tile_y();
    int pressed = 0;                    // 1 the left button, 2 the right, or shift and the left
    if (g_mouse_buttons & 2)
        pressed = 0;
    else if (g_mouse_buttons & 1)
        pressed = (g_left_shift_key & 0x80 ? 1 : 0) + 1;
    int changed = 0;
    if (x < 0 || y < 0) {
        g_editor_mouse_is_off_map = 1;
        return 1;
    }
    g_editor_mouse_is_off_map = 0;
    if (pressed == 2)
        remove_scenery_at(x, y);
    if (last_x != x || last_y != y)
        field_870 = 1;
    int beside = g_editor_bits & 0x200 ? (brush_tiles - 1) >> 1 : brush_tiles >> 1;
    RECT tiles;
    tiles.left = x - beside;
    tiles.top = y - beside;
    tiles.right = tiles.left + brush_tiles;
    tiles.bottom = tiles.top + brush_tiles;
    if (shown_surface()) {
        unsigned bits = g_editor_bits;
        if (bits & 0x100 && (!(bits & 0x10) || pressed != 1)) {
            keep_within(tiles);
            paint_kinds(tiles, pressed);
            changed = 1;
        } else if (bits & 0x4000) {
            tiles = change_water(x, y, pressed);
            changed = 1;
        } else if (bits & 0x40)
            change_resources(tiles.left, tiles.top, tiles.right, tiles.bottom, pressed);
        else if (bits & 0x200) {
            change_heights(tiles, pressed);
            heights_changed += height_step;
            if (heights_changed > 0x200) {
                limit_slopes(g_flooded_area, 1, 0x200);
                heights_changed = 0;
            }
            tiles.left--;
            changed = 1;
        } else if (bits & 0x18000) {
            if (pressed & 1) {
                keep_within(tiles);
                sow_things(tiles);
                changed = 1;
            } else if (pressed & 2) {
                keep_within(tiles);
                clear_things(tiles.left, tiles.top, tiles.right, tiles.bottom);
                changed = 1;
            }
        }
    }
    if (g_editor_bits & 0x80 && !is_marking)
        dig_tunnels(tiles, pressed);
    if (changed) {
        if (g_flooded_area.left >= tiles.left - 1)
            g_flooded_area.left = tiles.left - 1;
        if (g_flooded_area.top >= tiles.top - 1)
            g_flooded_area.top = tiles.top - 1;
        if (g_flooded_area.right <= tiles.right)
            g_flooded_area.right = tiles.right;
        if (g_flooded_area.bottom <= tiles.bottom)
            g_flooded_area.bottom = tiles.bottom;
        keep_within(g_flooded_area);
    }
    buttons = pressed;
    field_870 = 1;
    last_x = x;
    last_y = y;
    return 1;
}
