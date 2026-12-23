// The text over the picture: a page of characters the console and the
// scripts' prints write to, drawn when Display.Show is set (0x619000)
#ifndef E2150_SCREEN_H
#define E2150_SCREEN_H

#include "mesh.h"
#include "renderer.h"

#define SCREEN_ROWS 192
#define SCREEN_COLUMNS 256

extern "C" char DAT_00a308d0[SCREEN_ROWS][SCREEN_COLUMNS];
extern "C" int DAT_00a3c8d0;            // where the next character goes
extern "C" Class_0073ae70 *DAT_00a308cc;    // its two textures
extern "C" Class_0073ae70 *DAT_00a308c4;
static Class_0073ae70 *const DAT_0073b0d8 = 0;  // no texture

// Printed at the end, a new line at \n and a stop every 8 columns at \t; the
// page moves up a row when the screen's are full (16 pixels each)
extern "C" void FUN_00619740(const char *format, ...);
// Printed at a place, without wrapping past the page's end
extern "C" void FUN_00619810(int column, int row, const char *format, ...);
extern "C" void FUN_006198a0();         // the page cleared
extern "C" void FUN_006193b0();         // the textures let go of
extern "C" int FUN_00619000();          // and made, from Windows' Fixedsys. Always 1
extern "C" void FUN_006193f0();         // the page drawn, if it's shown

#endif
