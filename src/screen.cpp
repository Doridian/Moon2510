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

extern "C" void print_console(const char *format, ...)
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

extern "C" void print_console_at(int column, int row, const char *format, ...)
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

extern "C" int DAT_00a308c0;            // Display.Show

// A dot of Windows' picture of the characters, 128 by 256
static __forceinline DWORD dot(const char *bits, int x, int y)
{
    return 1 << (7 - x % 8) & bits[y * 16 + x / 8] ? 0xffffffff : 0;
}

extern "C" int FUN_00619000()
{
    memset(DAT_00a308d0, 0, sizeof DAT_00a308d0);
    DAT_00a308c0 = 0;
    DAT_00a3c8d0 = 0;
    HDC dc = CreateCompatibleDC(0);
    HBITMAP bitmap = CreateBitmap(128, 256, 1, 1, 0);
    HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
    HGDIOBJ old_font = SelectObject(dc, CreateFontA(-16, -8, 0, 0, 0, 0, 0, 0, EASTEUROPE_CHARSET, 0,
                                                    0, 0, FIXED_PITCH, "FIXEDSYS"));
    RECT whole = {0, 0, 128, 256};
    FillRect(dc, &whole, CreateSolidBrush(0));
    HGDIOBJ old_brush = SelectObject(dc, CreateSolidBrush(0xffffff));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, 0xffffff);
    for (int column = 0; column < 16; column++)
        for (int row = 0; row < 16; row++) {
            char c = (row << 4) + column;
            TextOutA(dc, column * 8, row * 16, &c, 1);
        }
    char bits[128 / 8 * 256];
    GetBitmapBits(bitmap, sizeof(bits), bits);
    SelectObject(dc, old_font);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_bitmap);
    DeleteDC(dc);

    set_texture(DAT_00a308cc, FUN_005ecb00(128, 128, 1, 0x80, 0));
    set_texture(DAT_00a308c4, FUN_005ecb00(128, 128, 1, 0x80, 0));
    DAT_00a308cc->field_8++;
    DWORD *upper = image(DAT_00a308cc, 0, 0, 0)->field_2c;
    DAT_00a308c4->field_8++;
    DWORD *lower = image(DAT_00a308c4, 0, 0, 0)->field_2c;
    int y;
    for (y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++)
            *upper++ = dot(bits, x, y);
    for (y = 128; y < 256; y++)
        for (int x = 0; x < 128; x++)
            *lower++ = dot(bits, x, y);
    let_go_pixels(DAT_00a308cc);
    let_go_pixels(DAT_00a308c4);
    return 1;
}

// A character drawn at its place; c is less than 128
static __forceinline void draw_character(int column, int row, BYTE c)
{
    float x = (float)(column * 8);
    float y = (float)(row * 16);
    float u = c % 16 * (1 / 16.0f);
    float v = (float)(c >> 4) * (1 / 8.0f);
    float edge = DAT_009dd0f4[0] * 0.25f;
    float start = DAT_009dd0ec[0] * 0.25f;
    DAT_009dd064(DAT_009dd0dc[0] + x, DAT_009dd0e4[0] + x + 8.0f, DAT_009dd0dc[0] + y,
                 DAT_009dd0e4[0] + y + 16.0f, start + u, edge + u + 1 / 16.0f, start + v,
                 edge + v + 1 / 8.0f, 0xffffffff, 0.001f);
}

extern "C" void FUN_006193f0()
{
    if (!DAT_00a308c0)
        return;
    DAT_00a308cc->use(0, 0x1000);
    DAT_009dd150(0, 0);
    int columns = (int)DAT_009dcfc8 / 8 > SCREEN_COLUMNS ? SCREEN_COLUMNS : (int)DAT_009dcfc8 / 8;
    int rows = (int)DAT_009dcfc4 / 16 > SCREEN_ROWS ? SCREEN_ROWS : (int)DAT_009dcfc4 / 16;
    int row;
    for (row = 0; row < rows; row++)
        for (int column = 0; column < columns; column++) {
            BYTE c = DAT_00a308d0[row][column];
            if (c && c < 128)
                draw_character(column, row, c);
        }
    DAT_009dd150(1, 0);
    DAT_00a308c4->use(0, 0x1000);
    DAT_009dd150(0, 0);
    for (row = 0; row < rows; row++)
        for (int column = 0; column < columns; column++) {
            BYTE c = DAT_00a308d0[row][column];
            if (c >= 128)
                draw_character(column, row, c & 0x7f);
        }
    DAT_009dd150(1, 0);
}
