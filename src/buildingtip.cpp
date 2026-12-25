// The tip of a building the mouse stays on (BuildingTip, src/window.h):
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
extern "C" int g_mouse_position_y;
extern "C" int g_screen_width;
extern "C" int g_screen_height;
extern "C" int g_interface_rest_money_in_building_tooltip;  // whether the tips show the money

BuildingTip *BuildingTip::own_deleting_destructor(unsigned flags)
{
    keep_vftable(this, &vftable);
    building_name.release();
    building_name.buffer = 0;
    tip_text.release();
    tip_text.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The building the mouse is on
static __forceinline Building *building()
{
    return (Building *)g_interface->tip_building;
}

STATIC_TEXT(g_building_copula_money_short_in_buildingtip_1_text,
            destruct_building_copula_money_short_in_buildingtip_1_text)
STATIC_TEXT(g_building_tip_money_line, destruct_building_tip_money_line)
extern "C" BYTE g_make_building_tip_statics;

int BuildingTip::make_building_tip(const WCHAR *text, int wide)
{
    RECT rect = { 0, 0, 0, 0 };
    Look *look = g_looks[19];
    building_name.assign(text);
    shows_money = wide && g_interface_rest_money_in_building_tooltip;
    Building *lacking;
    if (shows_money && (lacking = building()) != 0) {
        shown_money = lacking->money_in_all - lacking->money_so_far;
        START_STATIC(g_building_copula_money_short_in_buildingtip_1_text, g_make_building_tip_statics, 1,
                     destruct_building_copula_money_short_in_buildingtip_1_text)
        START_STATIC(g_building_tip_money_line, g_make_building_tip_statics, 2,
                     destruct_building_tip_money_line)
        if (!g_building_copula_money_short_in_buildingtip_1_text.buffer->length)
            look_up_text(&g_building_copula_money_short_in_buildingtip_1_text,
                         "translateBuildingCopulaMoneyShort");
        format_wide(&g_building_tip_money_line,
                    g_building_copula_money_short_in_buildingtip_1_text.buffer->text,
                    shown_money);
        WideText line, both;
        share(tip_text,
              *join_wide_texts(&both, join_wide_text_and_characters(&line, &building_name, L"\n"),
                               &g_building_tip_money_line));
        both.release();
        both.buffer = 0;
        line.release();
    } else
        share(tip_text, building_name);
    control = 0;
    show_tick = -1;
    SIZE size = measure_text(tip_text.buffer->text, 0, look->found_font_first(0), -1, 0);
    // Over the mouse, within the screen
    rect.left = g_mouse_position / 8 - size.cx / 2;
    if (rect.left < 0)
        rect.left = 0;
    if (size.cx + rect.left > g_screen_width)
        rect.left = look->width - size.cx + g_screen_width;
    rect.top = g_mouse_position_y / 8 - size.cy + look->height;
    if (rect.top < 0)
        rect.top = 0;
    if (size.cy + rect.top > g_screen_height)
        rect.top = look->height - size.cy + g_screen_height;
    rect.right = size.cx - look->width + rect.left;
    rect.bottom = size.cy - look->height + rect.top;
    tip_flags = 0x8000;
    if (!Window::open_window(&rect, look))
        return 0;
    int last = g_shown_windows.count;
    if (last >= g_shown_windows.count)
        g_shown_windows.set_size_called(last + 1, -1, 1);
    assign_window(g_shown_windows.elements[last], this);
    give_up();
    update();
    return 1;
}

STATIC_TEXT(g_building_copula_money_short_in_buildingtip_2_text,
            destruct_building_copula_money_short_in_buildingtip_2_text)
STATIC_TEXT(g_building_tip_changed_money_line, destruct_building_tip_changed_money_line)
extern "C" BYTE g_own_frame_passed_statics;

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

int BuildingTip::own_frame_passed(DWORD ticks)
{
    const Building *lacking;
    int money;
    if (shows_money && (lacking = building()) != 0
        && (money = lacking->money_in_all - lacking->money_so_far) != shown_money) {
        shown_money = money;
        START_STATIC(g_building_copula_money_short_in_buildingtip_2_text, g_own_frame_passed_statics, 1,
                     destruct_building_copula_money_short_in_buildingtip_2_text)
        START_STATIC(g_building_tip_changed_money_line, g_own_frame_passed_statics, 2,
                     destruct_building_tip_changed_money_line)
        if (!g_building_copula_money_short_in_buildingtip_2_text.buffer->length)
            look_up_text(&g_building_copula_money_short_in_buildingtip_2_text,
                         "translateBuildingCopulaMoneyShort");
        format_wide(&g_building_tip_changed_money_line,
                    g_building_copula_money_short_in_buildingtip_2_text.buffer->text,
                    shown_money);
        share(tip_text, building_name);
        tip_text.append('\n');
        tip_text.append(g_building_tip_changed_money_line.buffer->text);
        SIZE size = measure_text(tip_text.buffer->text, 0,
                                 g_looks[19]->found_font_called(0), -1, 0);
        // Sized again unless it's as wide and as high within ten pixels
        if (size.cx > screen_place.right - screen_place.left
            || screen_place.right - size.cx - screen_place.left > 10) {
            screen_place.right = screen_place.left + magnitude(g_looks[19]->width) + size.cx;
            images.set_size_called(0, -1, 1);
        }
        if (size.cy > screen_place.bottom - screen_place.top
            || screen_place.bottom - screen_place.top - size.cy > 10) {
            screen_place.bottom = screen_place.top + magnitude(g_looks[19]->height) + size.cy;
            images.set_size_called(0, -1, 1);
        }
        update();
        return 1;
    }
    return 1;
}
