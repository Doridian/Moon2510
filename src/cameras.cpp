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
extern "C" Class_0073ae70 *DAT_00a3d1bc;     // the compass' texture
extern "C" RECT DAT_00a3d240;           // the place of what's drawn
extern "C" Type_00752078 DAT_00752078;

// The null camera the slots are cleared with
static Class_0073c824 *const DAT_0073c734 = 0;

extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);  // its place told
extern "C" void __stdcall FUN_005fb990(int view, int camera);   // its camera told
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told it's shown or not
extern "C" int __stdcall FUN_005fba90(int view);    // the current one
extern "C" int __stdcall FUN_005fc5a0(int view);
extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int direction,
                                       Class_0073ae70 *texture);
extern "C" void FUN_00667f40();

__forceinline void clear_camera(Class_0073c824 *&slot)
{
    Class_0073c824 *none = DAT_0073c734;
    if (slot)
        slot->less();
    slot = none;
}

__forceinline void assign_camera(Class_0073c824 *&slot, Class_0073c824 *camera)
{
    Class_0073c824 *old = slot;
    slot = camera;
    ++camera->field_4;
    if (old)
        old->less();
}

extern "C" void FUN_00658430()
{
    if (DAT_00a3d21c < 4 && DAT_00752078.bits & 0x80000 && !(DAT_00752078.bits & 0xc0000000))
        FUN_005d9620(DAT_00a3d240.left, DAT_00a3d240.top, DAT_00a3d240.right, DAT_00a3d240.bottom,
                     FUN_005fc5a0(DAT_009dc90c), DAT_00a3d1bc);
    FUN_00667f40();
}

// The last mark in a text, a number in hexadecimal or a star between angle
// brackets (a doubled bracket isn't one): 0 without one. What it is goes to
// out, a star as the empty text
extern "C" int __stdcall FUN_0065a750(LSType_00715ff0 *text, LSType_00715ff0 *out)
{
    int end = -1;
    for (int i = text->field_0->field_8 - 1; i >= 0; i--) {
        if (text->field_0->field_c[i] == '>')
            end = i;
        if (text->field_0->field_c[i] == '<' && (i == 0 || text->field_0->field_c[i - 1] != '<')
            && end != -1
            && ((text->field_0->field_c[i + 1] == '0' && text->field_0->field_c[i + 2] == 'x')
                || text->field_0->field_c[i + 1] == '*')) {
            if (text->field_0->field_c[i + 1] == '*') {
                LSType_00715ff0 empty;
                empty.init();
                out->ref(&empty);
                empty.release();
            } else {
                LSType_00715ff0 part;
                out->ref(text->LS_00716c10(&part, i, end - i + 1));
                part.release();
            }
            return 1;
        }
    }
    return 0;
}

// --- the mouse over the views -------------------------------------------------------

extern "C" BYTE DAT_00a3d520;           // bits: the mouse's buttons down
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" int DAT_009dcd8c;            // the tile it's over: x, or -1,
extern "C" int DAT_009dcd90;            // y,
extern "C" int DAT_009dcd94;            // and the layer
extern "C" int DAT_00a3d1c4;            // the cursor: 0x24 for the views'
// Where each button was pressed on the map; field_4: 0xfffe while it isn't
extern "C" Type_004127b0 DAT_00a3d1d8;  // the left one,
extern "C" Type_004127b0 DAT_00a3d1d2;  // the third,
extern "C" Type_004127b0 DAT_00a3d1c8;  // the right one

// Two static positions, made the first time and the bit set (their
// destructors, for the program's end, do nothing)
extern "C" Type_004127b0 DAT_00a3d188;
extern "C" BYTE DAT_00a3d18e;
extern "C" Type_004127b0 DAT_00a3d180;
extern "C" BYTE DAT_00a3d186;
extern "C" void __cdecl FUN_006589b0();
extern "C" void __cdecl FUN_006589c0();
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

extern "C" Class_0073c8d0 *__stdcall FUN_00668100(int x, int y);
extern "C" int __stdcall FUN_00668260(int x, int y, BYTE keys);
// Whether the mouse has moved since a button was pressed, and where that was
extern "C" int __stdcall FUN_0066f670(unsigned button, int *x, int *y);

// The tile the mouse is over, z 0xffff without one
static __forceinline void put_mouse_tile()
{
    if (DAT_009dcd8c == -1) {
        DAT_00a3d188.field_4 = 0xffff;
    } else {
        DAT_00a3d188.field_0 = DAT_009dcd8c << 8;
        DAT_00a3d188.field_2 = DAT_009dcd90 << 8;
        DAT_00a3d188.field_4 = DAT_009dcd94 << 13;
    }
}

// The view at a point with no window over it, or -1
static __forceinline int view_at(int x, int y)
{
    int i;
    for (i = 2; i >= 0; i--) {
        if (DAT_00a3d22c[i] && DAT_00a3d22c[i]->field_18) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&DAT_00a3d22c[i]->field_8, point))
                break;
        }
    }
    if (i >= 0 && FUN_00668100(x, y))
        i = -1;
    return i;
}

// The mouse moved: the game told of it over a view, or while a button pressed
// on one is down, and the cursor
extern "C" int FUN_00658490()
{
    BYTE buttons = DAT_00a3d520;
    if (DAT_00752078.bits & 0x800000)
        return 0;
    if (DAT_00a3d1c4 != 0x24)
        return DAT_00a3d1c4;
    if (DAT_00a3d21c < 4) {
        int view = view_at(DAT_00a3d530 / 8, DAT_00a3d534 / 8);
        if (buttons & 1 && DAT_00a3d1d8.field_4 != 0xfffe)
            view = 3;
        if (buttons & 0x10 && DAT_00a3d1d2.field_4 != 0xfffe)
            view = 3;
        if (((buttons & 2 && DAT_00a3d1c8.field_4 != 0xfffe) || view >= 0)
            && (!DAT_00a3d2c4 || !DAT_00a3d2a8)) {
            if (buttons & 1) {
                if (!(DAT_00a3d18e & 1)) {
                    DAT_00a3d18e |= 1;
                    DAT_00a3d188.clear();
                    FUN_0071e4c5(FUN_006589b0);
                }
                put_mouse_tile();
                DAT_00767a68->FUN_00487c60(&DAT_00a3d188, buttons);
            } else
                DAT_00767a68->FUN_004891f0(buttons);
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
                    new (&DAT_00a3d188) Type_004127b0();
#else
                    DAT_00a3d188.Type_004127b0::Type_004127b0();
#endif
                    FUN_0071e4c5(FUN_006589b0);
                }
                put_mouse_tile();
                DAT_00a3d180.FUN_00413220(&DAT_00a3d188);
                if (DAT_00a3d180.field_0 != DAT_00a3d1d8.field_0
                    || DAT_00a3d180.field_2 != DAT_00a3d1d8.field_2)
                    DAT_00767a68->FUN_00487c80(&DAT_00a3d1d8, &DAT_00a3d180, DAT_00a3d520);
            }
            return 0x24;
        }
    }
    int cursor = FUN_00668260(DAT_00a3d530 / 8, DAT_00a3d534 / 8, buttons);
    return cursor == 0x24 ? 0 : cursor;
}

// A view's current camera, and the level that looks at
// The cursor over an object, or over a tile: 0x19 for neither in the current
// view's level
extern "C" int __stdcall FUN_00658780(Class_00730aec *object, int x, int y)
{
    __try {
        if (object && FUN_00403080(-1) && FUN_00403080(-1)->FUN_004030c0(-1)) {
            int row = object->field_24.field_2;
            int column = object->field_24.field_0;
            if (FUN_00403080(-1)->FUN_004030c0(-1)->LS_006693b0()
                == FUN_00469320(column >> 8, row >> 8))
                return DAT_00767a68->FUN_00482ac0(object);
        }
        if (x >= 0 && y >= 0 && FUN_00403080(-1) && FUN_00403080(-1)->FUN_004030c0(-1)
            && DAT_00767a68
            && FUN_00403080(-1)->FUN_004030c0(-1)->LS_006693b0() == FUN_00469320(x, y))
            return DAT_00767a68->FUN_004827c0(x, y);
    } __except (1) {
    }
    return 0x19;
}

// Its record's level
Class_0073a940 *Class_0073c824::LS_006693b0()
{
    return DAT_00767aac[DAT_009dc7e0.field_4[field_8].field_88];
}

// --- a camera --------------------------------------------------------------------------

// Its record taken away: those after it are one down, and so are the cameras'
// and the views' indices of them
Class_0073c824 *Class_0073c824::FUN_0065adb0(unsigned flags)
{
    set_vftable(this, &vftable);
    int record = field_8;
    for (int i = 0; i < DAT_00a3d1a0.field_8; i++) {
        Class_0073c824 *camera = DAT_00a3d1a0.field_4[i];
        if (camera->field_8 > record)
            camera->field_8--;
    }
    for (int k = 0; k < 3; k++)
        if (DAT_00a3d22c[k])
            DAT_00a3d22c[k]->FUN_0065b300(record);
    DAT_009dc7e0.remove_at(field_8);
    field_c.destroy();
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073c824::FUN_0065af10(Class_0073a940 *level, const char *name)
{
    int index = DAT_009dc7e0.field_8;
    field_8 = index;
    DAT_009dc7e0.FUN_005fcc20(index + 1, -1, 1);
    int top = level->field_8.top;
    int bottom = level->field_8.bottom;
    int left = level->field_8.left;
    int right = level->field_8.right;
    FUN_005fb9b0(field_8, level_index(level), (right + left) / 2, (bottom + top) / 2, 0, 1);
    field_c.assign(name);
    return 1;
}

Class_0073c828 *Class_0073c828::FUN_0065b080(int index, Class_0073c824 **cameras, int current,
                                             int shown, int chosen)
{
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    memset(field_20, 0, sizeof field_20);
    field_4 = index;
    set_vftable(this, &Class_0073c828::vftable);
    field_1c = current;
    for (int i = 0; i < 4; i++) {
        if (cameras[i])
            assign_camera(field_20[i], cameras[i]);
        else
            clear_camera(field_20[i]);
    }
    if (index >= DAT_009dcd68.field_8) {
        int size = index + 1;
        if (size == 0)
            DAT_009dc90c = -1;
        DAT_009dcd68.FUN_0065b380(size, -1, 1);
    }
    FUN_005fb990(field_4, field_20[field_1c]->field_8);
    field_18 = shown;
    FUN_005fbd40(field_4, shown);
    if (chosen)
        FUN_005fba90(field_4);
    return this;
}

Class_0073c828 *Class_0073c828::FUN_0065b1a0(unsigned flags)
{
    set_vftable(this, &Class_0073c828::vftable);
    Class_0073c824 **slot = &field_20[4];
    for (int i = 4; i > 0; i--) {
        --slot;
        if (*slot)
            (*slot)->less();
    }
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A camera put in its slot (-1: that of the level it looks at), or taken from
// it; current: made the one the view looks through
void Class_0073c828::FUN_0065b1f0(Class_0073c824 *camera, int current, int slot)
{
    if (slot == -1) {
        if (!camera)
            return;
        slot = level_index(DAT_00767aac[DAT_009dc7e0.field_4[camera->field_8].field_88]);
    }
    if (camera) {
        assign_camera(field_20[slot], camera);
        int record = field_20[slot]->field_8;
        FUN_005fb9b0(record, -1, -1, -1, DAT_009dc7e0.field_4[record].field_84 != 0, 1);
        if (current)
            field_1c = slot;
        if (slot == field_1c)
            FUN_005fb960(field_4, &field_8, field_20[field_1c]->field_8);
    } else {
        clear_camera(field_20[slot]);
    }
}

__forceinline void record_gone(Class_0073c824 *camera, int record)
{
    int mine = camera->field_8;
    if (mine > record)
        camera->field_8 = mine - 1;
}

// A camera's record taken from DAT_009dc7e0: those after it are one down
void Class_0073c828::FUN_0065b300(int record)
{
    for (int i = 0; i < 4; i++) {
        if (field_20[i] && field_20[i]->field_4) {
            int before = field_20[i]->field_8;
            if (before != record) {
                record_gone(field_20[i], record);
                if (before != field_20[i]->field_8 && i == field_1c)
                    FUN_005fb960(field_4, &field_8, field_20[i]->field_8);
            }
        }
    }
}

// --- the arrays ------------------------------------------------------------------------

__forceinline void destroy_elements(Class_0073c824 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

Class_0073c748 *Class_0073c748::FUN_0065b8f0(unsigned flags)
{
    destroy_array(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// What ends the two places above: there's nothing to end
extern "C" void __cdecl FUN_006589b0()
{
}

extern "C" void __cdecl FUN_006589c0()
{
}
