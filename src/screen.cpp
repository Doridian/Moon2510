// The text over the picture (src/screen.h): what the console and the scripts
// print, put into a page of characters, scrolled, and drawn with two textures
// that have a picture for each character
#include <windows.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "screen.h"
#include "terrain.h"

extern "C" void drop_console_textures()
{
    set_texture(g_screen_texture_1, g_null_texture_screen);
    set_texture(g_screen_texture_2, g_null_texture_screen);
}

extern "C" void print_console(const char *format, ...)
{
    char text[256];
    int rows = (int)g_screen_height_float / 16 > SCREEN_ROWS ? SCREEN_ROWS : (int)g_screen_height_float / 16;
    va_list args;
    va_start(args, format);
    _vsnprintf(text, sizeof text, format, args);
    va_end(args);
    const char *next = text;
    while (*next) {
        if (*next == '\n')
            g_next_character_x = (g_next_character_x / SCREEN_COLUMNS + 1) * SCREEN_COLUMNS;
        else if (*next == '\t')
            g_next_character_x = (g_next_character_x / 8 + 1) * 8;
        else
            g_console_screen[0][g_next_character_x++] = *next;
        next++;
        if (g_next_character_x >= rows * SCREEN_COLUMNS) {
            g_next_character_x -= SCREEN_COLUMNS;
            memcpy(g_console_screen[0], g_console_screen[1], sizeof g_console_screen - SCREEN_COLUMNS);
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
    int room = (int)sizeof g_console_screen - 1 - row * SCREEN_COLUMNS - length - column;
    text[room < length ? room : length] = 0;
    memcpy(&g_console_screen[row][column], text, strlen(text));
}

extern "C" void clear_console()
{
    memset(g_console_screen, 0, sizeof g_console_screen);
}

extern "C" int g_console_shown;         // Display.Show

// A dot of Windows' picture of the characters, 128 by 256
static __forceinline DWORD dot(const char *bits, int x, int y)
{
    return 1 << (7 - x % 8) & bits[y * 16 + x / 8] ? 0xffffffff : 0;
}

extern "C" int make_console_textures()
{
    memset(g_console_screen, 0, sizeof g_console_screen);
    g_console_shown = 0;
    g_next_character_x = 0;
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

    set_texture(g_screen_texture_1, make_texture(128, 128, 1, 0x80, 0));
    set_texture(g_screen_texture_2, make_texture(128, 128, 1, 0x80, 0));
    g_screen_texture_1->writers++;
    DWORD *upper = image(g_screen_texture_1, 0, 0, 0)->pixels;
    g_screen_texture_2->writers++;
    DWORD *lower = image(g_screen_texture_2, 0, 0, 0)->pixels;
    int y;
    for (y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++)
            *upper++ = dot(bits, x, y);
    for (y = 128; y < 256; y++)
        for (int x = 0; x < 128; x++)
            *lower++ = dot(bits, x, y);
    let_go_pixels(g_screen_texture_1);
    let_go_pixels(g_screen_texture_2);
    return 1;
}

// A character drawn at its place; c is less than 128
static __forceinline void draw_character(int column, int row, BYTE character)
{
    float x = (float)(column * 8);
    float y = (float)(row * 16);
    float left = character % 16 * (1 / 16.0f);
    float top = (float)(character >> 4) * (1 / 8.0f);
    float edge = g_texture_far_edge_offset[0] * 0.25f;
    float start = g_texture_edge_offset[0] * 0.25f;
    g_draw_rectangle(g_picture_edge_offset[0] + x, g_picture_far_edge_offset[0] + x + 8.0f,
                     g_picture_edge_offset[0] + y,
                     g_picture_far_edge_offset[0] + y + 16.0f, start + left, edge + left + 1 / 16.0f, start + top,
                     edge + top + 1 / 8.0f, 0xffffffff, 0.001f);
}

extern "C" void draw_console()
{
    if (!g_console_shown)
        return;
    g_screen_texture_1->use(0, 0x1000);
    g_set_texture_filter(0, 0);
    int columns = (int)g_screen_width_float / 8 > SCREEN_COLUMNS ? SCREEN_COLUMNS : (int)g_screen_width_float
        / 8;
    int rows = (int)g_screen_height_float / 16 > SCREEN_ROWS ? SCREEN_ROWS : (int)g_screen_height_float / 16;
    int row;
    for (row = 0; row < rows; row++)
        for (int column = 0; column < columns; column++) {
            BYTE character = g_console_screen[row][column];
            if (character && character < 128)
                draw_character(column, row, character);
        }
    g_set_texture_filter(1, 0);
    g_screen_texture_2->use(0, 0x1000);
    g_set_texture_filter(0, 0);
    for (row = 0; row < rows; row++)
        for (int column = 0; column < columns; column++) {
            BYTE character = g_console_screen[row][column];
            if (character >= 128)
                draw_character(column, row, character & 0x7f);
        }
    g_set_texture_filter(1, 0);
}
