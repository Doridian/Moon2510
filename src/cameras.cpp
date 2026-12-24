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

extern "C" int DAT_00a3d21c;            // how the views share the screen: 4 and up for none
extern "C" Texture *DAT_00a3d1bc;            // the compass' texture
extern "C" RECT DAT_00a3d240;           // the place of what's drawn
extern "C" Type_00752078 g_panels_shown;

// The null camera the slots are cleared with
static Camera *const DAT_0073c734 = 0;

extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);  // its place told
extern "C" void __stdcall FUN_005fb990(int view, int camera);   // its camera told
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told it's shown or not
extern "C" int __stdcall FUN_005fba90(int view);    // the current one
extern "C" int __stdcall FUN_005fc5a0(int view);
extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int direction,
                                       Texture *texture);
extern "C" void FUN_00667f40();

__forceinline void clear_camera(Camera *&slot)
{
    Camera *none = DAT_0073c734;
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

extern "C" void FUN_00658430()
{
    if (DAT_00a3d21c < 4 && g_panels_shown.bits & 0x80000 && !(g_panels_shown.bits & 0xc0000000))
        FUN_005d9620(DAT_00a3d240.left, DAT_00a3d240.top, DAT_00a3d240.right, DAT_00a3d240.bottom,
                     FUN_005fc5a0(g_view_index), DAT_00a3d1bc);
    FUN_00667f40();
}

// The last mark in a text, a number in hexadecimal or a star between angle
// brackets (a doubled bracket isn't one): 0 without one. What it is goes to
// out, a star as the empty text
extern "C" int __stdcall FUN_0065a750(WideText *text, WideText *out)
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
extern "C" int DAT_00a3d534;
extern "C" int DAT_009dcd8c;            // the tile it's over: x, or -1,
extern "C" int DAT_009dcd90;            // y,
extern "C" int DAT_009dcd94;            // and the layer
extern "C" int DAT_00a3d1c4;            // the cursor: 0x24 for the views'
// Where each button was pressed on the map; field_4: 0xfffe while it isn't
extern "C" Position DAT_00a3d1d8;       // the left one,
extern "C" Position DAT_00a3d1d2;       // the third,
extern "C" Position DAT_00a3d1c8;       // the right one

// Two static positions, made the first time and the bit set (their
// destructors, for the program's end, do nothing)
extern "C" Position DAT_00a3d188;
extern "C" BYTE DAT_00a3d18e;
extern "C" Position DAT_00a3d180;
extern "C" BYTE DAT_00a3d186;
extern "C" void __cdecl FUN_006589b0();
extern "C" void __cdecl FUN_006589c0();
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

extern "C" Window *__stdcall FUN_00668100(int x, int y);
extern "C" int __stdcall FUN_00668260(int x, int y, BYTE keys);
// Whether the mouse has moved since a button was pressed, and where that was
extern "C" int __stdcall FUN_0066f670(unsigned button, int *x, int *y);

// The tile the mouse is over, z 0xffff without one
static __forceinline void put_mouse_tile()
{
    if (DAT_009dcd8c == -1) {
        DAT_00a3d188.z = 0xffff;
    } else {
        DAT_00a3d188.x = DAT_009dcd8c << 8;
        DAT_00a3d188.y = DAT_009dcd90 << 8;
        DAT_00a3d188.z = DAT_009dcd94 << 13;
    }
}

// The view at a point with no window over it, or -1
static __forceinline int view_at(int x, int y)
{
    int i;
    for (i = 2; i >= 0; i--) {
        if (g_views[i] && g_views[i]->field_18) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&g_views[i]->field_8, point))
                break;
        }
    }
    if (i >= 0 && FUN_00668100(x, y))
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
    if (DAT_00a3d1c4 != 0x24)
        return DAT_00a3d1c4;
    if (DAT_00a3d21c < 4) {
        int view = view_at(g_mouse_position / 8, DAT_00a3d534 / 8);
        if (buttons & 1 && DAT_00a3d1d8.z != 0xfffe)
            view = 3;
        if (buttons & 0x10 && DAT_00a3d1d2.z != 0xfffe)
            view = 3;
        if (((buttons & 2 && DAT_00a3d1c8.z != 0xfffe) || view >= 0)
            && (!DAT_00a3d2c4 || !DAT_00a3d2a8)) {
            if (buttons & 1) {
                if (!(DAT_00a3d18e & 1)) {
                    DAT_00a3d18e |= 1;
                    DAT_00a3d188.clear();
                    FUN_0071e4c5(FUN_006589b0);
                }
                put_mouse_tile();
                g_interface->FUN_00487c60(&DAT_00a3d188, buttons);
            } else
                g_interface->FUN_004891f0(buttons);
            if (!(DAT_00a3d186 & 1)) {
                DAT_00a3d186 |= 1;
                DAT_00a3d180.clear();
                FUN_0071e4c5(FUN_006589c0);
            }
            int y;
            int x;
            if (FUN_0066f670(1, &x, &y)) {
                if (!(DAT_00a3d18e & 1)) {
                    DAT_00a3d18e |= 1;
#ifdef PORT
                    new (&DAT_00a3d188) Position();
#else
                    DAT_00a3d188.Position::Position();
#endif
                    FUN_0071e4c5(FUN_006589b0);
                }
                put_mouse_tile();
                DAT_00a3d180.assign(&DAT_00a3d188);
                if (DAT_00a3d180.x != DAT_00a3d1d8.x
                    || DAT_00a3d180.y != DAT_00a3d1d8.y)
                    g_interface->FUN_00487c80(&DAT_00a3d1d8, &DAT_00a3d180, g_mouse_buttons);
            }
            return 0x24;
        }
    }
    int cursor = FUN_00668260(g_mouse_position / 8, DAT_00a3d534 / 8, buttons);
    return cursor == 0x24 ? 0 : cursor;
}

// A view's current camera, and the level that looks at
// The cursor over an object, or over a tile: 0x19 for neither in the current
// view's level
extern "C" int __stdcall FUN_00658780(MapObject *object, int x, int y)
{
    __try {
        if (object && get_view(-1) && get_view(-1)->FUN_004030c0(-1)) {
            int row = object->position.y;
            int column = object->position.x;
            if (get_view(-1)->FUN_004030c0(-1)->LS_006693b0()
                == FUN_00469320(column >> 8, row >> 8))
                return g_interface->FUN_00482ac0(object);
        }
        if (x >= 0 && y >= 0 && get_view(-1) && get_view(-1)->FUN_004030c0(-1)
            && g_interface
            && get_view(-1)->FUN_004030c0(-1)->LS_006693b0() == FUN_00469320(x, y))
            return g_interface->FUN_004827c0(x, y);
    } __except (1) {
    }
    return 0x19;
}

// Its record's level
Level *Camera::LS_006693b0()
{
    return g_levels[g_camera_records.elements[record_index].field_88];
}

// --- a camera --------------------------------------------------------------------------

// Its record taken away: those after it are one down, and so are the cameras'
// and the views' indices of them
Camera *Camera::FUN_0065adb0(unsigned flags)
{
    set_vftable(this, &vftable);
    int record = record_index;
    for (int i = 0; i < DAT_00a3d1a0.count; i++) {
        Camera *camera = DAT_00a3d1a0.elements[i];
        if (camera->record_index > record)
            camera->record_index--;
    }
    for (int k = 0; k < 3; k++)
        if (g_views[k])
            g_views[k]->FUN_0065b300(record);
    g_camera_records.remove_at(record_index);
    field_c.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Camera::FUN_0065af10(Level *level, const char *name)
{
    int index = g_camera_records.count;
    record_index = index;
    g_camera_records.FUN_005fcc20(index + 1, -1, 1);
    int top = level->edges.top;
    int bottom = level->edges.bottom;
    int left = level->edges.left;
    int right = level->edges.right;
    FUN_005fb9b0(record_index, level_index(level), (right + left) / 2, (bottom + top) / 2, 0, 1);
    field_c.assign(name);
    return 1;
}

View *View::construct(int index, Camera **cameras, int current,
                      int shown, int chosen)
{
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    memset(this->cameras, 0, sizeof this->cameras);
    field_4 = index;
    set_vftable(this, &View::vftable);
    camera_index = current;
    for (int i = 0; i < 4; i++) {
        if (cameras[i])
            assign_camera(this->cameras[i], cameras[i]);
        else
            clear_camera(this->cameras[i]);
    }
    if (index >= DAT_009dcd68.count) {
        int size = index + 1;
        if (size == 0)
            g_view_index = -1;
        DAT_009dcd68.FUN_0065b380(size, -1, 1);
    }
    FUN_005fb990(field_4, this->cameras[camera_index]->record_index);
    field_18 = shown;
    FUN_005fbd40(field_4, shown);
    if (chosen)
        FUN_005fba90(field_4);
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
void View::FUN_0065b1f0(Camera *camera, int current, int slot)
{
    if (slot == -1) {
        if (!camera)
            return;
        slot = level_index(g_levels[g_camera_records.elements[camera->record_index].field_88]);
    }
    if (camera) {
        assign_camera(cameras[slot], camera);
        int record = cameras[slot]->record_index;
        FUN_005fb9b0(record, -1, -1, -1, g_camera_records.elements[record].field_84 != 0, 1);
        if (current)
            camera_index = slot;
        if (slot == camera_index)
            FUN_005fb960(field_4, &field_8, cameras[camera_index]->record_index);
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
                    FUN_005fb960(field_4, &field_8, cameras[i]->record_index);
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

Class_0073c748 *Class_0073c748::deleting_destructor(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// What ends the two places above: there's nothing to end
extern "C" void __cdecl FUN_006589b0()
{
}

extern "C" void __cdecl FUN_006589c0()
{
}
