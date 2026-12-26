// The pictures behind the menus, which are made for a screen of 4 by 3, on a wider
// one: in their own shape, as wide as the screen, and cut off at the bottom. (The
// game's name is at the top of the main menu's.) The menus' pages, which don't grow
// with the width (src/wide.h), stay at the pole in the picture that they hang on.
#include <windows.h>
#include "../../src/looks.h"
#include "../../src/port.h"
#include "../../src/views.h"
#include "../../src/wide.h"
#include "../../src/window.h"

extern "C" Dialog *g_main_menu_window;
extern "C" int g_screen_width;
extern "C" int g_screen_height;

// Where the pole's middle is, across a picture of 640, and where the pages that hang on
// it have their left edge in the resources. No other window begins there
enum { POLE = 68, PICTURE_WIDTH = 640, LEFT_AT_POLE = 90 };

// The part shown of a picture is a number: its left, top, right and bottom edge, a
// byte each, 255 for the whole
int moon_background_part(int part, const RECT &screen)
{
    int wide = screen.right - screen.left, high = screen.bottom - screen.top;
    int bottom = part & 0xff;
    if (wide * 3 > high * 4 && !original_pixels())
        bottom = (bottom * high * 4 + wide * 3 / 2) / (wide * 3);
    return (part & ~0xff) | bottom;
}

static bool is_menu_picture_shown()
{
    if (g_main_menu_window && g_main_menu_window->is_window_open())
        return true;
    for (int i = 0; i < g_shown_windows.count; i++)
        if (*(const Vftable *const *)g_shown_windows.elements[i] == &BackgroundWindow::vftable)
            return true;
    return false;
}

void moon_hang_on_pole(int left, RECT *place)
{
    if (left != LEFT_AT_POLE || original_pixels() || !is_menu_picture_shown())
        return;
    int further = g_screen_width - (int)interface_width((float)g_screen_width, (float)g_screen_height);
    OffsetRect(place, further * POLE / PICTURE_WIDTH, 0);
}
