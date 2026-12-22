// The views and their cameras (src/view.h): made, given a camera, and let go
// of; the current one drawn, with the windows over it.
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "string.h"
#include "terrain.h"
#include "view.h"
#include "views.h"

extern "C" int DAT_00a3d21c;            // how the views share the screen: 4 and up for none
extern "C" int DAT_00a3d1bc;
extern "C" RECT DAT_00a3d240;           // the place of what's drawn
extern "C" Type_00752078 DAT_00752078;

// The null camera the slots are cleared with
extern "C" Class_0073c824 *const DAT_0073c734;

extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);  // its place told
extern "C" void __stdcall FUN_005fb990(int view, int camera);   // its camera told
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told it's shown or not
extern "C" int __stdcall FUN_005fba90(int view);    // the current one
extern "C" int __stdcall FUN_005fc5a0(int view);
extern "C" void __stdcall FUN_005d9620(int left, int top, int right, int bottom, int a, int b);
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
extern "C" int __stdcall FUN_0065a750(Type_006fe590 *text, Type_006fe590 *out)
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
                Type_006fe590 empty;
                empty.init();
                out->ref(&empty);
                empty.release();
            } else {
                Type_006fe590 part;
                out->ref(text->FUN_006ff3b0(&part, i, end - i + 1));
                part.release();
            }
            return 1;
        }
    }
    return 0;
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
    for (; count--; elements++)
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
