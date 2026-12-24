// What the mouse and the keys do in the map editor (0x6a56b0 to 0x6a5fe0,
// 0x6b22c0 to 0x6b27e0).
#include <windows.h>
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

extern "C" const char DAT_00740cb0[];    // %d
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down
extern "C" int __stdcall FUN_006544c0(int a, View *view, int b);
extern "C" void __stdcall clear_things(int left, int top, int right, int bottom);
extern "C" void __stdcall FUN_006b1500(int x, int y);

extern "C" int __stdcall FUN_00443e00(WORD x, WORD y, WORD to_x, WORD to_y, int look);
extern "C" int __stdcall FUN_00444140(WORD x, WORD y, WORD to_x, WORD to_y, int look);

extern "C" int __stdcall FUN_004692a0(Level *level, int a);
extern "C" void __stdcall FUN_00652810(int shown);
extern "C" void __stdcall FUN_00652910(int shown);
extern "C" void __stdcall FUN_00652b50(int shown);

extern "C" unsigned g_panels_shown;     // bits: what of the interface is shown

const BYTE KEY_DOWN = 0x80;

// Whether the key held down with a command's is: none of the six if it has none
static __forceinline int held_with(int key)
{
    return key ? g_keyboard[key] & KEY_DOWN : !FUN_00459290();
}

// The panel's page of a mode shown
__forceinline void MapEditor::show_page(int page)
{
    ((TabControl *)child(g_selection_panel, 0x210d))->FUN_00639e80(page);
    FUN_006c1190(pages[page], page);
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
        DWORD bits = DAT_007422a8[place].field_4;
        if (DAT_0075eb70[place].field_4 == (int)key && bits & 0x40
            && (bits & 8 || held_with(DAT_0075eb70[place].field_8)) && DAT_007422a8[place].field_4 & 1)
            break;
    }
    UnitCommand *command = new_command();
    int number = DAT_007422a8[place].field_0;
    int time;
    switch (number) {
    case COMMAND_ROTATE_BUILDING:                          // what's chosen turned a quarter
        if (held_object && is_kind(held_object, OBJECT_VEHICLE)) {
            MapObject *object = (MapObject *)held_object;
            Position at = object->position;
            int angle = ((object->heading >> 6) + 1 & 3) << 6;
            object->FUN_00476a20(0);
            object = (MapObject *)held_object;
            object->FUN_0049bd80(at.x >> 8, at.y >> 8, !shown_surface(), angle, 1);
        } else if (g_editor_bits & 0x3400) {
            facing = facing + 1 & 3;
            if (g_editor_bits & 0x400 && race > 0) {
                if (object_line >= 0)
                    order_marks.FUN_0053b390();
            } else
                show_chosen();
        }
        break;
    case COMMAND_SHOW_NORTH:
        FUN_005fc1e0(-1, -1, -1, 0, -1, -1);
        break;
    case COMMAND_TOGGLE_MAP:
        FUN_00652810(!(g_panels_shown >> 6 & 1));
        break;
    case COMMAND_TOGGLE_PANEL:
        FUN_00652910(!(g_panels_shown >> 4 & 1));
        break;
    case COMMAND_TOGGLE_TUNNELS: {                        // the other layer
        int surface_now = 0;
        if (current_view())
            surface_now = surface(camera(get_view(-1)));
        if (current_view())
            FUN_006544c0(!surface_now, get_view(-1), 0);
        break;
    }
    case COMMAND_VIEW_MODE:
        FUN_00652b50(!(g_panels_shown >> 7 & 1));
        break;
    case COMMAND_EDITOR_TRASH_ON_OFF: case COMMAND_EDITOR_NEXT_BRUSH:
    case COMMAND_EDITOR_PREV_BRUSH: case COMMAND_EDITOR_RANGE_UP: case COMMAND_EDITOR_RANGE_DOWN:
        command->type = DAT_007422a8[place].field_0;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_FLAT_AVERAGE:
        command->type = COMMAND_TOOL;
        command->field_18 = 8;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_RANDOM_SIN:
        command->type = COMMAND_TOOL;
        command->field_18 = 2;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_CONE:
        command->type = COMMAND_TOOL;
        command->field_18 = 1;
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_BRUSH_FLAT: case COMMAND_EDITOR_SELECT_BRUSH_MIN_MAX:
    case COMMAND_EDITOR_SELECT_BRUSH_AVERAGE: case COMMAND_EDITOR_SELECT_BRUSH_ENLARGE_DIFFERENCES:
        command->type = COMMAND_TOOL;
        command->field_18 = number - 0x180;
        queue_command(command);
        return 1;
    // the heights, the kinds and the noise, each with its page
    case COMMAND_EDITOR_SELECT_MODE_ALTITUDES:
        command->type = COMMAND_MODE;
        command->field_18 = 0x200;
        show_page(1);
        g_brush_size = heights_brush;
        change_brush_size(-1);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_MODE_TERRAIN:
        command->type = COMMAND_MODE;
        command->field_18 = 0x100;
        show_page(0);
        g_brush_size = kinds_brush;
        change_brush_size(-1);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_SELECT_MODE_RESOURCE:
        command->type = COMMAND_MODE;
        command->field_18 = 0x40;
        show_page(5);
        queue_command(command);
        return 1;
    case COMMAND_EDITOR_NORMALIZE:
        FUN_006c3d80(g_current_level->edges, 0, 0x200);
        break;
    case COMMAND_EDITOR_UPDATE_ALL:
        FUN_004692a0(g_current_level, 0);
        break;
    case COMMAND_EDITOR_ZERO_LEVEL:
        bound_heights(0);
        break;
    // a time of the day
    case COMMAND_EDITOR_TIME_MIDDAY: case COMMAND_EDITOR_TIME_EVENING:
    case COMMAND_EDITOR_PREV_MIDNIGHT: case COMMAND_EDITOR_PREV_MORNING:
        time = number == 0x18d ? 0x80 : number == 0x18e ? 0xc1 : number == 0x18f ? 0 : 0x41;
        FUN_00469930(time);
        let_go(command);
        FUN_00490d60();
        return 1;
    case COMMAND_EDITOR_NEW:                         // the menu's
        menu_command(0x9da0);
        break;
    case COMMAND_EDITOR_SAVE:
        menu_command(0x9d84);
        break;
    case COMMAND_EDITOR_SAVE_AS:
        menu_command(0x9da7);
        break;
    case COMMAND_EDITOR_OPEN:
        menu_command(0x9da1);
        break;
    case COMMAND_EDITOR_PROPERTIES:
        menu_command(0x9da3);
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
    if (DAT_00a469c8.left < DAT_00a469c8.right && DAT_00a469c8.top < DAT_00a469c8.bottom) {
        bound_heights(0);
        if (g_editor_bits & 0x200) {
            if (!FUN_006c3d80(DAT_00a469c8, 1, 0x200))
                redraw_tiles(DAT_00a469c8, 0xffff);
            heights_changed = 0;
        } else
            redraw_tiles(DAT_00a469c8, 0xffff);
        RECT none = {1000, 1000, 0, 0};
        DAT_00a469c8 = none;
    }
    int keys = buttons;
    if (!keys || keys == 2 || DAT_00a66a24 || x < 0 || y < 0)
        return;
    if (can_put && g_editor_bits & 0x3400) {
        unsigned put = g_editor_bits & 0x400;
        Position tile(x, y, !shown_surface());
        if (put && race > 0 && chosen && is_kind(chosen, OBJECT_BUILDING)) {
            order_marks.FUN_0053ae20(x, y, !shown_surface());
            int entry;
            order_marks.FUN_0053b9d0(&entry, &tile, &facing);
            order_marks.FUN_00539510(entry, 3);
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
        if (order_marks.FUN_0053ae20(x, y, !shown_surface())) {
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.FUN_0053ba90(&from, &to);
            const char *name = field_f98[laid];
            if (laid_brush == 1)
                FUN_004432b0((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, g_parameters.find_entry(name));
            else
                FUN_004421a0((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, g_parameters.find_entry(name));
            if (laid_brush == 1)
                order_marks.FUN_005393b0(1);
            else
                order_marks.FUN_00539310(1);
            is_marking = 1;
            can_put = 0;
        }
        return;
    }
    if (g_editor_bits & 0x80 && is_marking) {
        if (order_marks.FUN_0053ae20(x, y, !shown_surface())) {
            // A tunnel dug from one tile to the other
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.FUN_0053ba90(&from, &to);
            if (!tunnel_looks) {
                land_random();
                return;
            }
            int look = random_bit(tunnel_looks) + tunnel_set * 16;
            if (tunnel_size <= 1)
                FUN_00444140((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, look);
            else
                FUN_00443e00((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, look);
            if (tunnel_size > 1)
                order_marks.FUN_00539450(2);
            else
                order_marks.FUN_00539490(2);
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
    case 0:                             // a button
        button_pressed(window, id);
        break;
    case 5:
        combo_chosen(window, id);
        break;
    case 0x11:                          // a line of a list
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
                sprintf(text, DAT_00740cb0, number);
                window->LS_00637590(0x500, text);
                if (view) {
                    level = g_current_level;
                    int y = starting_y(level, number);
                    camera(view)->FUN_0065b060(starting_x(level, number), y, 1);
                }
            } else if (g_editor_bits & 4) {  // or the level's points
                int left = param + 1, number;
                int x = -1, y = -1;
                unsigned z = -1;
                WORD w;
                for (number = 0; number < 0x400; number++) {
                    if (g_current_level->FUN_00562890(number, &x, &y, &z, &w))
                        left--;
                    if (!left)
                        break;
                }
                marker = number;
                sprintf(text, DAT_00740cb0, number);
                window->LS_00637590(0x500, text);
                if (view) {
                    if (current_view())
                        FUN_006544c0(z == 0, current_view(), 0);
                    camera(view)->FUN_0065b060(x, y, 1);
                }
            } else {
                if (object_line >= 0 && race > 0 && chosen && is_kind(chosen, OBJECT_BUILDING))
                    order_marks.FUN_0053b500();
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
    case 0x110:
        if (param == 1)
            fill_panel();
        break;
    case 0x111:                         // the menu
        menu_command(id);
        break;
    case 0x114:                         // a slider: a brush's size or force
    case 0x115: {
        RECT none = {0, 0, 0, 0};
        FUN_006aa750(none);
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
    case (unsigned)-0x228:              // the panel's tabs
        if (id == 0x210d)
            FUN_006c1190(window, param);
        break;
    }
    return 1;
}

// --- the mouse over a tile --------------------------------------------------

// Tiles brought within the level's edges
static __forceinline void keep_within(RECT &tiles)
{
    Level *level = g_current_level;
    if (tiles.left <= level->edges.left)
        tiles.left = level->edges.left;
    if (tiles.right >= level->edges.right)
        tiles.right = level->edges.right;
    if (tiles.top <= level->edges.top)
        tiles.top = level->edges.top;
    if (tiles.bottom >= level->edges.bottom)
        tiles.bottom = level->edges.bottom;
}

int MapEditor::mouse_over_tile(const Position *position, BYTE keys)
{
    int x = position->tile_x(), y = position->tile_y();
    int pressed = 0;                    // 1 the left button, 2 the right, or shift and the left
    if (g_mouse_buttons & 2)
        pressed = 0;
    else if (g_mouse_buttons & 1)
        pressed = (DAT_00a3d44a & 0x80 ? 1 : 0) + 1;
    int changed = 0;
    if (x < 0 || y < 0) {
        DAT_00a66a24 = 1;
        return 1;
    }
    DAT_00a66a24 = 0;
    if (pressed == 2)
        FUN_006b1500(x, y);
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
                FUN_006c3d80(DAT_00a469c8, 1, 0x200);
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
        if (DAT_00a469c8.left >= tiles.left - 1)
            DAT_00a469c8.left = tiles.left - 1;
        if (DAT_00a469c8.top >= tiles.top - 1)
            DAT_00a469c8.top = tiles.top - 1;
        if (DAT_00a469c8.right <= tiles.right)
            DAT_00a469c8.right = tiles.right;
        if (DAT_00a469c8.bottom <= tiles.bottom)
            DAT_00a469c8.bottom = tiles.bottom;
        keep_within(DAT_00a469c8);
    }
    buttons = pressed;
    field_870 = 1;
    last_x = x;
    last_y = y;
    return 1;
}
