// The views and their cameras (src/view.h): made, given a camera, and let go
// of; the current one drawn, with the windows over it.
#include <windows.h>
#include "game.h"
#include "globals.h"
#include "levels.h"
#include "looks.h"
#include "string.h"
#include "terrain.h"
#include "view.h"
#include "views.h"

extern "C" int g_view_layout;           // how the views share the screen: 4 and up for none
extern "C" Texture *g_compass_texture;       // the compass' texture
extern "C" RECT g_compass_place;        // the compass' place
extern "C" ScreenState g_panels_shown;

// The null camera the slots are cleared with
static Camera *const g_null_object_interface = 0;

extern "C" void __stdcall move_camera(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall place_view_called(int view, int *place, int camera);  // its place told
extern "C" void __stdcall FUN_005fb990(int view, int camera);   // its camera told
extern "C" int __stdcall set_view_shown(int view, int shown);   // told it's shown or not
extern "C" int __stdcall use_view(int view);        // the current one
extern "C" int __stdcall FUN_005fc5a0(int view);
extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int direction,
                                       Texture *texture);
extern "C" void FUN_00667f40();

__forceinline void clear_camera(Camera *&slot)
{
    Camera *none = g_null_object_interface;
    if (slot)
        slot->less();
    slot = none;
}

__forceinline void assign_camera(Camera *&slot, Camera *camera)
{
    Camera *old = slot;
    slot = camera;
    ++camera->references;
    if (old)
        old->less();
}

extern "C" void draw_interface()
{
    if (g_view_layout < 4 && g_panels_shown.bits & 0x80000 && !(g_panels_shown.bits & 0xc0000000))
        FUN_005d9620(g_compass_place.left, g_compass_place.top, g_compass_place.right, g_compass_place.bottom,
                     FUN_005fc5a0(g_view_index), g_compass_texture);
    FUN_00667f40();
}

// The last mark in a text, a number in hexadecimal or a star between angle
// brackets (a doubled bracket isn't one): 0 without one. What it is goes to
// out, a star as the empty text
extern "C" int __stdcall find_last_mark(WideText *text, WideText *out)
{
    int end = -1;
    for (int i = text->buffer->length - 1; i >= 0; i--) {
        if (text->buffer->text[i] == '>')
            end = i;
        if (text->buffer->text[i] == '<' && (i == 0 || text->buffer->text[i - 1] != '<')
            && end != -1
            && ((text->buffer->text[i + 1] == '0' && text->buffer->text[i + 2] == 'x')
                || text->buffer->text[i + 1] == '*')) {
            if (text->buffer->text[i + 1] == '*') {
                WideText empty;
                empty.init();
                out->ref(&empty);
                empty.release();
            } else {
                WideText part;
                out->ref(text->middle(&part, i, end - i + 1));
                part.release();
            }
            return 1;
        }
    }
    return 0;
}

// --- the mouse over the views -------------------------------------------------------

extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;
extern "C" int g_tile_under_mouse_x;    // the tile it's over: x, or -1,
extern "C" int g_tile_under_mouse_y;    // y,
extern "C" int g_tile_under_mouse_layer;  // and the layer
extern "C" int g_view_cursor;           // the cursor: 0x24 for the views'
// Where each button was pressed on the map; field_4: 0xfffe while it isn't
extern "C" Position g_left_pressed_tile;  // the left one,
extern "C" Position DAT_00a3d1d2;       // the third,
extern "C" Position g_right_pressed_tile;  // the right one

// Two static positions, made the first time and the bit set (their
// destructors, for the program's end, do nothing)
extern "C" Position g_mouse_tile;
extern "C" BYTE DAT_00a3d18e;
extern "C" Position g_last_mouse_tile;
extern "C" BYTE DAT_00a3d186;
extern "C" void __cdecl end_mouse_tiles();
extern "C" void __cdecl FUN_006589c0();
extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

extern "C" Window *__stdcall window_at(int x, int y);
extern "C" int __stdcall FUN_00668260(int x, int y, BYTE keys);
// Whether the mouse has moved since a button was pressed, and where that was
extern "C" int __stdcall mouse_dragged(unsigned button, int *x, int *y);

// The tile the mouse is over, z 0xffff without one
static __forceinline void put_mouse_tile()
{
    if (g_tile_under_mouse_x == -1) {
        g_mouse_tile.z = 0xffff;
    } else {
        g_mouse_tile.x = g_tile_under_mouse_x << 8;
        g_mouse_tile.y = g_tile_under_mouse_y << 8;
        g_mouse_tile.z = g_tile_under_mouse_layer << 13;
    }
}

// The view at a point with no window over it, or -1
static __forceinline int view_at(int x, int y)
{
    int i;
    for (i = 2; i >= 0; i--) {
        if (g_views[i] && g_views[i]->is_shown) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&g_views[i]->left, point))
                break;
        }
    }
    if (i >= 0 && window_at(x, y))
        i = -1;
    return i;
}

// The mouse moved: the game told of it over a view, or while a button pressed
// on one is down, and the cursor
extern "C" int mouse_over_map()
{
    BYTE buttons = g_mouse_buttons;
    if (g_panels_shown.bits & 0x800000)
        return 0;
    if (g_view_cursor != 0x24)
        return g_view_cursor;
    if (g_view_layout < 4) {
        int view = view_at(g_mouse_position / 8, g_mouse_position_y / 8);
        if (buttons & 1 && g_left_pressed_tile.z != 0xfffe)
            view = 3;
        if (buttons & 0x10 && DAT_00a3d1d2.z != 0xfffe)
            view = 3;
        if (((buttons & 2 && g_right_pressed_tile.z != 0xfffe) || view >= 0)
            && (!g_focus_window || !g_focus_has_mouse)) {
            if (buttons & 1) {
                if (!(DAT_00a3d18e & 1)) {
                    DAT_00a3d18e |= 1;
                    g_mouse_tile.clear();
                    register_exit(end_mouse_tiles);
                }
                put_mouse_tile();
                g_interface->mouse_moved_over_map(&g_mouse_tile, buttons);
            } else
                g_interface->choose_order_cursor(buttons);
            if (!(DAT_00a3d186 & 1)) {
                DAT_00a3d186 |= 1;
                g_last_mouse_tile.clear();
                register_exit(FUN_006589c0);
            }
            int y;
            int x;
            if (mouse_dragged(1, &x, &y)) {
                if (!(DAT_00a3d18e & 1)) {
                    DAT_00a3d18e |= 1;
#ifdef PORT
                    new (&g_mouse_tile) Position();
#else
                    g_mouse_tile.Position::Position();
#endif
                    register_exit(end_mouse_tiles);
                }
                put_mouse_tile();
                g_last_mouse_tile.assign(&g_mouse_tile);
                if (g_last_mouse_tile.x != g_left_pressed_tile.x
                    || g_last_mouse_tile.y != g_left_pressed_tile.y)
                    g_interface->left_dragged(&g_left_pressed_tile, &g_last_mouse_tile, g_mouse_buttons);
            }
            return 0x24;
        }
    }
    int cursor = FUN_00668260(g_mouse_position / 8, g_mouse_position_y / 8, buttons);
    return cursor == 0x24 ? 0 : cursor;
}

// A view's current camera, and the level that looks at
// The cursor over an object, or over a tile: 0x19 for neither in the current
// view's level
extern "C" int __stdcall FUN_00658780(MapObject *object, int x, int y)
{
    __try {
        if (object && get_view(-1) && get_view(-1)->get_camera(-1)) {
            int row = object->position.y;
            int column = object->position.x;
            if (get_view(-1)->get_camera(-1)->get_level()
                == level_at_tile(column >> 8, row >> 8))
                return g_interface->cursor_over_object(object);
        }
        if (x >= 0 && y >= 0 && get_view(-1) && get_view(-1)->get_camera(-1)
            && g_interface
            && get_view(-1)->get_camera(-1)->get_level() == level_at_tile(x, y))
            return g_interface->cursor_over_tile(x, y);
    } __except (1) {
    }
    return 0x19;
}

// Its record's level
Level *Camera::get_level()
{
    return g_levels[g_camera_records.elements[record_index].level_index];
}

// --- a camera --------------------------------------------------------------------------

// Its record taken away: those after it are one down, and so are the cameras'
// and the views' indices of them
Camera *Camera::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    int record = record_index;
    for (int i = 0; i < g_cameras.count; i++) {
        Camera *camera = g_cameras.elements[i];
        if (camera->record_index > record)
            camera->record_index--;
    }
    for (int k = 0; k < 3; k++)
        if (g_views[k])
            g_views[k]->FUN_0065b300(record);
    g_camera_records.remove_at(record_index);
    name.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Camera::set_up(Level *level, const char *name)
{
    int index = g_camera_records.count;
    record_index = index;
    g_camera_records.set_size(index + 1, -1, 1);
    int top = level->edges.top;
    int bottom = level->edges.bottom;
    int left = level->edges.left;
    int right = level->edges.right;
    move_camera(record_index, level_index(level), (right + left) / 2, (bottom + top) / 2, 0, 1);
    this->name.assign(name);
    return 1;
}

View *View::construct(int index, Camera **cameras, int current,
                      int shown, int chosen)
{
    left = 0;
    top = 0;
    right = 0;
    bottom = 0;
    memset(this->cameras, 0, sizeof this->cameras);
    view_number = index;
    set_vftable(this, &View::vftable);
    camera_index = current;
    for (int i = 0; i < 4; i++) {
        if (cameras[i])
            assign_camera(this->cameras[i], cameras[i]);
        else
            clear_camera(this->cameras[i]);
    }
    if (index >= g_drawn_views.count) {
        int size = index + 1;
        if (size == 0)
            g_view_index = -1;
        g_drawn_views.set_size(size, -1, 1);
    }
    FUN_005fb990(view_number, this->cameras[camera_index]->record_index);
    is_shown = shown;
    set_view_shown(view_number, shown);
    if (chosen)
        use_view(view_number);
    return this;
}

View *View::deleting_destructor(unsigned flags)
{
    set_vftable(this, &View::vftable);
    Camera **slot = &cameras[4];
    for (int i = 4; i > 0; i--) {
        --slot;
        if (*slot)
            (*slot)->less();
    }
    if (flags & 1)
        deallocate(this);
    return this;
}

// A camera put in its slot (-1: that of the level it looks at), or taken from
// it; current: made the one the view looks through
void View::set_camera(Camera *camera, int current, int slot)
{
    if (slot == -1) {
        if (!camera)
            return;
        slot = level_index(g_levels[g_camera_records.elements[camera->record_index].level_index]);
    }
    if (camera) {
        assign_camera(cameras[slot], camera);
        int record = cameras[slot]->record_index;
        move_camera(record, -1, -1, -1, g_camera_records.elements[record].layer != 0, 1);
        if (current)
            camera_index = slot;
        if (slot == camera_index)
            place_view_called(view_number, &left, cameras[camera_index]->record_index);
    } else {
        clear_camera(cameras[slot]);
    }
}

__forceinline void record_gone(Camera *camera, int record)
{
    int mine = camera->record_index;
    if (mine > record)
        camera->record_index = mine - 1;
}

// A camera's record taken from g_camera_records: those after it are one down
void View::FUN_0065b300(int record)
{
    for (int i = 0; i < 4; i++) {
        if (cameras[i] && cameras[i]->references) {
            int before = cameras[i]->record_index;
            if (before != record) {
                record_gone(cameras[i], record);
                if (before != cameras[i]->record_index && i == camera_index)
                    place_view_called(view_number, &left, cameras[i]->record_index);
            }
        }
    }
}

// --- the arrays ------------------------------------------------------------------------

__forceinline void destroy_elements(Camera **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

CameraArray *CameraArray::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// What ends the two places above: there's nothing to end
extern "C" void __cdecl end_mouse_tiles()
{
}

extern "C" void __cdecl FUN_006589c0()
{
}
