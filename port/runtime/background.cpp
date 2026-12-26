// The pictures behind the menus, which are made for a screen of 4 by 3, on a wider
// one: in their own shape, as wide as the screen, and cut off at the bottom. (The
// game's name is at the top of the main menu's.)
#include <windows.h>
#include "../../src/port.h"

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
