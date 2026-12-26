// The pictures behind the menus, which are made for a screen of 4 by 3, on a wider
// one: in their own shape, as wide as the screen, and cut off above and below what
// matters in each. The menus' pages, which don't grow with the width (src/wide.h),
// stay at the pole in the picture that they hang on. The game's name is painted into the
// first picture: where it's cut off, it's shown by itself.
#include <string>
#include <vector>
#include "../platform/error.h"
#include "../platform/files.h"
#include "../platform/png.h"
#include <windows.h>
#include "../../src/looks.h"
#include "../../src/mesh.h"
#include "../../src/port.h"
#include "../../src/renderer.h"
#include "../../src/views.h"
#include "../../src/wide.h"
#include "../../src/widgets.h"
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

// The first picture has the game's name in its upper right corner, and below it the
// machine: the name is seen whole, or not at all
enum { NAMED_PICTURE = 0, ROWS_WITH_NAME = 320, BELOW_NAME = 95, NAME_ROWS = 108 };

static int first_row(int picture, int rows)
{
    if (picture == NAMED_PICTURE)
        return rows >= ROWS_WITH_NAME ? 0 : BELOW_NAME;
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

// How many of a picture's 480 rows a screen shows
static int rows_shown(const RECT &screen)
{
    int wide = screen.right - screen.left, high = screen.bottom - screen.top;
    return wide > 0 ? ROWS * high * 4 / (wide * 3) : ROWS;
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
    int top = first_row(picture, rows_shown(screen)) * whole / ROWS;
    return (part & ~0x00ff00ff) | top << 16 | (top + shown);
}

// On a square, as an image control takes its textures: in its upper part, which has so
// many 255ths of its rows
static Texture *read_name(int *part)
{
    platform::File file;
    if (!file.open("P:\\pictures\\Menu\\GameTitle.png", platform::File::Read))
        return nullptr;
    std::vector<uint8_t> data((size_t)file.size());
    platform::Pixels picture;
    std::string why = "it can't be read";
    if (file.read(data.data(), (int64_t)data.size()) != (int64_t)data.size()
        || !platform::read_png(data.data(), data.size(), &picture, &why)) {
        platform::log_line("the picture of the game's name isn't shown: %s", why.c_str());
        return nullptr;
    }
    if (picture.height > picture.width)
        return nullptr;
    *part = 255 * picture.height / picture.width;
    Texture *texture = make_texture(picture.width, picture.width, 1, 0x80, 0);
    TextureImage &image = texture->texture_images.elements[0];
    for (size_t i = 0; i < picture.pixels.size(); i++)
        image.pixels[i] = picture.pixels[i];
    return texture;
}

// In the upper right corner, as large as it is in the picture on a screen of 16 by 9
void moon_show_name(Window *window, const RECT &screen, int picture)
{
    if (picture != NAMED_PICTURE || original_pixels() || rows_shown(screen) >= ROWS_WITH_NAME)
        return;
    HeldTexture name;
    int part = 0;
    name.texture = read_name(&part);
    if (!name.texture || !part)
        return;
    int high = (screen.bottom - screen.top) * NAME_ROWS / ROWS_WIDE;
    int wide = high * 255 / part;
    RECT place = {screen.right - wide, screen.top, screen.right, screen.top + high};
    ImageControl *shown = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    if (shown)
        shown->construct()->make_image(name, 0x90000032, 0xff00 | part, &place, window, 0xffff);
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
