// The pictures behind the menus, which are made for a screen of 4 by 3, on a wider
// one: in their own shape, as wide as the screen, and cut off above and below what
// matters in each. The menus' pages, which don't grow with the width (src/wide.h),
// stay at the pole in the picture that they hang on.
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

// Where a picture of 480 rows begins to be shown, so that what matters in it is seen:
// on a screen of 16 by 9, which shows 360 rows, and of 21 by 9 with 267
struct Focus {
    int picture;                        // its number, which its files' names have
    int top_wide;
    int top_widest;
};

enum { ROWS = 480, ROWS_WIDE = 360, ROWS_WIDEST = 267 };

static const Focus FOCUSES[] = {
    {0x00, 0, 95},                      // the game's name and the machine, then only the machine
    {0x08, 115, 110}, {0xa1, 115, 110}, // the machine
    {0x22, 115, 190},                   // the machine and the emblem
    {0x23, 80, 65}, {0x28, 80, 65},     // both machines
    {0x29, 60, 105},                    // the emblem
    {0x2f, 30, 85},                     // the explosion
    {0x41, 25, 200},                    // the emblem and the tank, then only the tank
    {0x42, 110, 190},                   // the tanks and the emblem
    {0x49, 75, 120},                    // the emblem
    {0x61, 80, 90},                     // the ship
    {0x63, 35, 205}, {0x68, 35, 205},   // the emblem and the ship, then only the ship
    {0x69, 60, 108},                    // the emblem
    {0x81, 90, 85}, {0x84, 90, 85}, {0x85, 90, 85}, {0xa3, 90, 85},     // the planet
    {0x86, 100, 90}, {0x87, 100, 90}, {0x8c, 100, 90},                  // it and the sun
};                                      // the others from their top

static int between(int from, int to, int part, int whole) { return from + (to - from) * part / whole; }

static int first_row(int picture, int rows)
{
    for (const Focus &focus : FOCUSES) {
        if (focus.picture != picture)
            continue;
        if (rows >= ROWS_WIDE)
            return between(0, focus.top_wide, ROWS - rows, ROWS - ROWS_WIDE);
        if (rows >= ROWS_WIDEST)
            return between(focus.top_wide, focus.top_widest, ROWS_WIDE - rows, ROWS_WIDE - ROWS_WIDEST);
        return focus.top_widest + (ROWS_WIDEST - rows) / 2;
    }
    return 0;
}

// The part shown of a picture is a number: its left, top, right and bottom edge, a
// byte each, 255 for the whole
int moon_background_part(int part, const RECT &screen, int picture)
{
    int wide = screen.right - screen.left, high = screen.bottom - screen.top;
    if (wide * 3 <= high * 4 || original_pixels())
        return part;
    int whole = part & 0xff;
    int shown = (whole * high * 4 + wide * 3 / 2) / (wide * 3);
    int top = first_row(picture, ROWS * high * 4 / (wide * 3)) * whole / ROWS;
    return (part & ~0x00ff00ff) | top << 16 | (top + shown);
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
