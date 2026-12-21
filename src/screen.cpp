#include <windows.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "screen.h"
#include "terrain.h"

extern "C" void FUN_006193b0()
{
    set_texture(DAT_00a308cc, DAT_0073b0d8);
    set_texture(DAT_00a308c4, DAT_0073b0d8);
}

extern "C" void FUN_00619740(const char *format, ...)
{
    char text[256];
    int rows = (int)DAT_009dcfc4 / 16 > SCREEN_ROWS ? SCREEN_ROWS : (int)DAT_009dcfc4 / 16;
    va_list args;
    va_start(args, format);
    _vsnprintf(text, sizeof text, format, args);
    va_end(args);
    const char *next = text;
    while (*next) {
        if (*next == '\n')
            DAT_00a3c8d0 = (DAT_00a3c8d0 / SCREEN_COLUMNS + 1) * SCREEN_COLUMNS;
        else if (*next == '\t')
            DAT_00a3c8d0 = (DAT_00a3c8d0 / 8 + 1) * 8;
        else
            DAT_00a308d0[0][DAT_00a3c8d0++] = *next;
        next++;
        if (DAT_00a3c8d0 >= rows * SCREEN_COLUMNS) {
            DAT_00a3c8d0 -= SCREEN_COLUMNS;
            memcpy(DAT_00a308d0[0], DAT_00a308d0[1], sizeof DAT_00a308d0 - SCREEN_COLUMNS);
        }
    }
}

extern "C" void FUN_00619810(int column, int row, const char *format, ...)
{
    char text[256];
    va_list args;
    va_start(args, format);
    _vsnprintf(text, sizeof text, format, args);
    va_end(args);
    int length = strlen(text);
    int room = (int)sizeof DAT_00a308d0 - 1 - row * SCREEN_COLUMNS - length - column;
    text[room < length ? room : length] = 0;
    memcpy(&DAT_00a308d0[row][column], text, strlen(text));
}

extern "C" void FUN_006198a0()
{
    memset(DAT_00a308d0, 0, sizeof DAT_00a308d0);
}
