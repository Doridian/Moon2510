// The tip of a building the mouse stays on (Class_007310a8, src/window.h):
// its name, and for one that's still lacking money, how much.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "building.h"
#include "looks.h"
#include "widgets.h"
#include "stream.h"

// The mouse, in eighths of a pixel, and the screen's size
extern "C" int DAT_00a3d530;
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d238;
extern "C" int DAT_00a3d23c;
extern "C" int DAT_0074571c;            // whether the tips show the money

Class_007310a8 *Class_007310a8::FUN_00494a40(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_80.release();
    field_80.field_0 = 0;
    field_5c.release();
    field_5c.field_0 = 0;
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The building the mouse is on
static __forceinline Class_0072c744 *building()
{
    return (Class_0072c744 *)DAT_00767a68->field_2cc;
}

STATIC_STRING(DAT_0076bfa8, FUN_00494ea0)
STATIC_STRING(DAT_0076bfa4, FUN_00494e70)
extern "C" BYTE DAT_0076bfac;

int Class_007310a8::FUN_00494ab0(const char *text, int wide)
{
    RECT rect = { 0, 0, 0, 0 };
    Class_0073c898 *look = DAT_00a3d2ec[19];
    field_80.assign(text);
    field_84 = wide && DAT_0074571c;
    Class_0072c744 *lacking;
    if (field_84 && (lacking = building()) != 0) {
        field_88 = lacking->field_1ec - lacking->field_1e8;
        START_STATIC(DAT_0076bfa8, DAT_0076bfac, 1, FUN_00494ea0)
        START_STATIC(DAT_0076bfa4, DAT_0076bfac, 2, FUN_00494e70)
        if (!DAT_0076bfa8.field_0->field_8)
            DAT_00757544(&DAT_0076bfa8, "translateBuildingCopulaMoneyShort");
        FUN_00408c50(&DAT_0076bfa4, DAT_0076bfa8.field_0->field_c, field_88);
        Type_006fe590 line, both;
        share(field_5c, *FUN_006ff5c0(&both, FUN_006ff6a0(&line, &field_80, "\n"), &DAT_0076bfa4));
        both.release();
        both.field_0 = 0;
        line.release();
    } else
        share(field_5c, field_80);
    field_70 = 0;
    field_7c = -1;
    SIZE size = FUN_00665980(field_5c.field_0->field_c, 0, look->found_font_first(0), -1, 0);
    // Over the mouse, within the screen
    rect.left = DAT_00a3d530 / 8 - size.cx / 2;
    if (rect.left < 0)
        rect.left = 0;
    if (size.cx + rect.left > DAT_00a3d238)
        rect.left = look->field_8 - size.cx + DAT_00a3d238;
    rect.top = DAT_00a3d534 / 8 - size.cy + look->field_c;
    if (rect.top < 0)
        rect.top = 0;
    if (size.cy + rect.top > DAT_00a3d23c)
        rect.top = look->field_c - size.cy + DAT_00a3d23c;
    rect.right = size.cx - look->field_8 + rect.left;
    rect.bottom = size.cy - look->field_c + rect.top;
    field_58 = 0x8000;
    if (!Class_0073c8d0::FUN_0065f100(&rect, look))
        return 0;
    int last = DAT_00a3d2b0.field_8;
    if (last >= DAT_00a3d2b0.field_8)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.field_4[last], this);
    give_up();
    FUN_0065f2c0();
    return 1;
}

STATIC_STRING(DAT_0076bf9c, FUN_004951c0)
STATIC_STRING(DAT_0076bf98, FUN_00495190)
extern "C" BYTE DAT_0076bfa0;

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

int Class_007310a8::FUN_00494ed0(DWORD ticks)
{
    const Class_0072c744 *lacking;
    int money;
    if (field_84 && (lacking = building()) != 0
        && (money = lacking->field_1ec - lacking->field_1e8) != field_88) {
        field_88 = money;
        START_STATIC(DAT_0076bf9c, DAT_0076bfa0, 1, FUN_004951c0)
        START_STATIC(DAT_0076bf98, DAT_0076bfa0, 2, FUN_00495190)
        if (!DAT_0076bf9c.field_0->field_8)
            DAT_00757544(&DAT_0076bf9c, "translateBuildingCopulaMoneyShort");
        FUN_00408c50(&DAT_0076bf98, DAT_0076bf9c.field_0->field_c, field_88);
        share(field_5c, field_80);
        field_5c.append('\n');
        field_5c.append(DAT_0076bf98.field_0->field_c);
        SIZE size = FUN_00665980(field_5c.field_0->field_c, 0,
                                 DAT_00a3d2ec[19]->found_font_called(0), -1, 0);
        // Sized again unless it's as wide and as high within ten pixels
        if (size.cx > field_20.right - field_20.left
            || field_20.right - size.cx - field_20.left > 10) {
            field_20.right = field_20.left + magnitude(DAT_00a3d2ec[19]->field_8) + size.cx;
            field_8.FUN_0063b4f0(0, -1, 1);
        }
        if (size.cy > field_20.bottom - field_20.top
            || field_20.bottom - field_20.top - size.cy > 10) {
            field_20.bottom = field_20.top + magnitude(DAT_00a3d2ec[19]->field_c) + size.cy;
            field_8.FUN_0063b4f0(0, -1, 1);
        }
        FUN_0065f2c0();
        return 1;
    }
    return 1;
}
