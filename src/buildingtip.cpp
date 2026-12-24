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
extern "C" int g_mouse_position;
extern "C" int DAT_00a3d534;
extern "C" int g_screen_width;
extern "C" int g_screen_height;
extern "C" int DAT_0074571c;            // whether the tips show the money

Class_007310a8 *Class_007310a8::FUN_00494a40(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_80.release();
    field_80.buffer = 0;
    field_5c.release();
    field_5c.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The building the mouse is on
static __forceinline Building *building()
{
    return (Building *)g_interface->field_320;
}

STATIC_TEXT(DAT_0076bfa8, FUN_00494ea0)
STATIC_TEXT(DAT_0076bfa4, FUN_00494e70)
extern "C" BYTE DAT_0076bfac;

int Class_007310a8::FUN_00494ab0(const WCHAR *text, int wide)
{
    RECT rect = { 0, 0, 0, 0 };
    Look *look = g_looks[19];
    field_80.assign(text);
    field_84 = wide && DAT_0074571c;
    Building *lacking;
    if (field_84 && (lacking = building()) != 0) {
        field_88 = lacking->field_1f0 - lacking->field_1ec;
        START_STATIC(DAT_0076bfa8, DAT_0076bfac, 1, FUN_00494ea0)
        START_STATIC(DAT_0076bfa4, DAT_0076bfac, 2, FUN_00494e70)
        if (!DAT_0076bfa8.buffer->length)
            look_up_text(&DAT_0076bfa8, "translateBuildingCopulaMoneyShort");
        format_wide(&DAT_0076bfa4, DAT_0076bfa8.buffer->text, field_88);
        WideText line, both;
        share(field_5c, *LS_00716de0(&both, LS_00716ea0(&line, &field_80, L"\n"), &DAT_0076bfa4));
        both.release();
        both.buffer = 0;
        line.release();
    } else
        share(field_5c, field_80);
    field_70 = 0;
    field_7c = -1;
    SIZE size = measure_text(field_5c.buffer->text, 0, look->found_font_first(0), -1, 0);
    // Over the mouse, within the screen
    rect.left = g_mouse_position / 8 - size.cx / 2;
    if (rect.left < 0)
        rect.left = 0;
    if (size.cx + rect.left > g_screen_width)
        rect.left = look->width - size.cx + g_screen_width;
    rect.top = DAT_00a3d534 / 8 - size.cy + look->height;
    if (rect.top < 0)
        rect.top = 0;
    if (size.cy + rect.top > g_screen_height)
        rect.top = look->height - size.cy + g_screen_height;
    rect.right = size.cx - look->width + rect.left;
    rect.bottom = size.cy - look->height + rect.top;
    field_58 = 0x8000;
    if (!Window::FUN_0065f100(&rect, look))
        return 0;
    int last = DAT_00a3d2b0.count;
    if (last >= DAT_00a3d2b0.count)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.elements[last], this);
    give_up();
    update();
    return 1;
}

STATIC_TEXT(DAT_0076bf9c, FUN_004951c0)
STATIC_TEXT(DAT_0076bf98, FUN_00495190)
extern "C" BYTE DAT_0076bfa0;

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

int Class_007310a8::FUN_00494ed0(DWORD ticks)
{
    const Building *lacking;
    int money;
    if (field_84 && (lacking = building()) != 0
        && (money = lacking->field_1f0 - lacking->field_1ec) != field_88) {
        field_88 = money;
        START_STATIC(DAT_0076bf9c, DAT_0076bfa0, 1, FUN_004951c0)
        START_STATIC(DAT_0076bf98, DAT_0076bfa0, 2, FUN_00495190)
        if (!DAT_0076bf9c.buffer->length)
            look_up_text(&DAT_0076bf9c, "translateBuildingCopulaMoneyShort");
        format_wide(&DAT_0076bf98, DAT_0076bf9c.buffer->text, field_88);
        share(field_5c, field_80);
        field_5c.append('\n');
        field_5c.append(DAT_0076bf98.buffer->text);
        SIZE size = measure_text(field_5c.buffer->text, 0,
                                 g_looks[19]->found_font_called(0), -1, 0);
        // Sized again unless it's as wide and as high within ten pixels
        if (size.cx > screen_place.right - screen_place.left
            || screen_place.right - size.cx - screen_place.left > 10) {
            screen_place.right = screen_place.left + magnitude(g_looks[19]->width) + size.cx;
            images.FUN_0063b4f0(0, -1, 1);
        }
        if (size.cy > screen_place.bottom - screen_place.top
            || screen_place.bottom - screen_place.top - size.cy > 10) {
            screen_place.bottom = screen_place.top + magnitude(g_looks[19]->height) + size.cy;
            images.FUN_0063b4f0(0, -1, 1);
        }
        update();
        return 1;
    }
    return 1;
}
